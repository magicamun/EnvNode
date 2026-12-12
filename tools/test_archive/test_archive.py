# EnvNode: see repository LICENSE.
import hashlib
import json
import tempfile
import unittest
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
from pathlib import Path
from urllib.parse import urlencode, urlsplit
from wsgiref.util import setup_testing_defaults
from wsgiref.validate import validator

from app import Application, PROFILE_DIR
from storage import Archive, InvalidReport, RunConflict

BOARD_A = "cfb5b4b1-29d3-4f84-8435-8336ef718811"
BOARD_B = "702fba14-c88e-4313-a0c9-cb23b83afbd1"
PROFILE = "mini-0.10-pcb0.10.0"


def report(run_id=None, uuid=None, day=1, **identity_fields):
    board = json.loads((PROFILE_DIR / f"{PROFILE}.json").read_text())
    width = len(board["socket"])
    entries = []
    for connector in board["connectors"]:
        contacts = []
        for pin in connector["pins"]:
            results = "".join("2" if position + 1 in pin["expected"] else "1" for position in range(width))
            contacts.append({
                "contact": pin["number"], "verdict": 1 if pin["covered"] else 3,
                "completed": width, "results": results, "rawResults": results, "diagnostics": [],
            })
        entries.append({"id": connector["id"], "verdict": 1, "completed": width * len(contacts), "contacts": contacts})
    entries[0]["contacts"][0]["diagnostics"].append({
        "attempt": 2, "input": 1, "atUptimeMs": 1000, "observedResult": 5, "reason": 4,
        "low": [210, 220], "high": [1222, 1233],
    })
    document = {
        "schema": 1, "kind": "envnode-board-test", "capturedAtBrowser": f"2026-12-{day:02d}T12:00:00.015Z",
        "board": board, "state": {"board": PROFILE, "overall": 1, "simulation": False}, "connectors": entries,
        "thresholds": {"lowMaximum": 200}, "diagnostics": {"capacity": 128, "dropped": 0},
    }
    if run_id:
        document["runId"] = run_id
        document["boardIdentity"] = {"uuid": uuid, **identity_fields} if uuid else None
    return json.dumps(document, indent=2).encode() + b"\r\n"


class ArchiveTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.archive = Archive(Path(directory.name) / "archive.sqlite3")
        self.base = "https://pruefarchiv.example.test"
        self.app = validator(Application(self.archive, self.base))

    def request(self, target, method="GET", body=b"", content_type=""):
        url = urlsplit(target)
        env = {}
        setup_testing_defaults(env)
        env.update(PATH_INFO=url.path, QUERY_STRING=url.query, REQUEST_METHOD=method,
                   CONTENT_TYPE=content_type, CONTENT_LENGTH=str(len(body)))
        env["wsgi.input"] = BytesIO(body)
        status = []
        response = self.app(env, lambda value, headers, exc_info=None: status.append(value))
        try:
            return int(status[0].split()[0]), b"".join(response)
        finally:
            response.close()

    def upload(self, raw):
        status, response = self.request("/import", "POST", raw, "application/json")
        return status, json.loads(response)

    def test_import_original_and_tester_view(self):
        raw = report()
        status, response = self.upload(raw)
        self.assertEqual(status, 201)
        run_url = response["url"]
        self.assertEqual(self.upload(raw)[0], 200)
        digest = hashlib.sha256(raw).hexdigest()
        self.assertEqual(self.request(f"{run_url}/original/{digest}.json"), (200, raw))
        status, page = self.request(run_url + "?connector=0&pin=1")
        self.assertEqual(status, 200)
        for expected in ("Unzugeordnet", "Kontakt / Netz", "ADC HIGH", "1222", "Grenzwerte", 'class="pin v'):
            self.assertIn(expected.encode(), page)
        image = f"/assets/profiles/{PROFILE}.svg"
        self.assertIn(image.encode(), page)
        self.assertEqual(self.request(image)[0], 200)
        self.assertIn(run_url.encode(), self.request("/?assignment=unassigned")[1])
        self.assertEqual(self.request(run_url + "?connector=999")[0], 400)

    def test_binding_versions_search_and_replacement(self):
        preliminary = report("test-run")
        confirmed = report("test-run", BOARD_A.upper(), 2, batch="Auftrag-42",
                           serialNumber="00123", manufacturingDate="2026-11-28")
        self.assertEqual(self.archive.import_report(preliminary), (1, "new"))
        self.assertEqual(self.archive.import_report(confirmed), (1, "version"))
        self.assertEqual(self.archive.import_report(report("test-run", day=3)), (1, "version"))
        with self.assertRaises(RunConflict):
            self.archive.import_report(report("test-run", BOARD_B, 4))
        self.assertEqual(self.archive.import_report(report("replacement-run", BOARD_B, 4)), (2, "new"))
        self.assertEqual(self.archive.detail(1)[1], confirmed)
        history_url = f"/boards/{BOARD_A}"
        _, history = self.request(history_url)
        self.assertIn((self.base + history_url).encode(), history)
        self.assertIn(b"test-run", history)
        self.assertNotIn(b"replacement-run", history)
        self.assertIn(b"replacement-run", self.request(f"/boards/{BOARD_B}")[1])
        query = urlencode({"batch": "Auftrag", "serial": "00123", "manufactured": "2026-11-28"})
        self.assertIn(b"/runs/1", self.request("/?" + query)[1])
        preliminary_version = hashlib.sha256(preliminary).hexdigest()
        self.assertIn(b"Unzugeordnet", self.request(f"/runs/1?version={preliminary_version}")[1])
        self.assertEqual(self.request(f"/runs/1/original/{preliminary_version}.json")[1], preliminary)

    def test_concurrent_duplicate_import(self):
        raw = report("test-run", BOARD_A)
        with ThreadPoolExecutor(max_workers=4) as executor:
            outcomes = list(executor.map(self.archive.import_report, [raw] * 8))
        self.assertEqual(outcomes.count((1, "new")), 1)
        self.assertEqual(outcomes.count((1, "duplicate")), 7)

    def test_confirmed_delete_removes_versions_and_preserves_other_runs(self):
        first = report("test-run", BOARD_A)
        second = report("test-run", BOARD_A, day=2)
        kept = report("keep-run", BOARD_A)
        for raw in (kept, first, second):
            self.archive.import_report(raw)
        # Simulate opening a database from before the ID counter existed.
        with self.archive.connect() as db:
            db.execute("DROP TABLE run_counter")
        self.archive = Archive(self.archive.path)
        self.app = validator(Application(self.archive, self.base))
        target = "/runs/2/delete"
        self.assertIn(b"Originale (2)", self.request(target)[1])
        self.assertEqual(self.request(target, "POST", b"confirm=true", "application/x-www-form-urlencoded")[0], 415)
        self.assertEqual(self.request(target, "POST", b"{}", "application/json")[0], 400)
        self.assertEqual(self.request("/runs/2")[0], 200)
        self.assertEqual(self.request(target, "POST", b'{"confirm":true}', "application/json")[0], 303)
        self.assertEqual(self.request("/runs/2")[0], 404)
        with self.archive.connect() as db:
            self.assertEqual(db.execute("SELECT count(*) FROM originals WHERE run=2").fetchone()[0], 0)
        self.assertEqual(self.archive.detail(1)[1], kept)
        self.assertEqual(self.archive.import_report(first), (3, "new"))

    def test_search_suggestions_come_from_all_runs(self):
        self.archive.import_report(report())
        self.archive.import_report(report("suggested-run", BOARD_A, batch='Auftrag "42"'))
        self.assertEqual(self.archive.search_options()["profile"], [PROFILE])
        _, page = self.request("/?profile=nicht-vorhanden")
        self.assertIn(b"Keine passenden", page)
        self.assertIn(b'list="suggest-profile"', page)
        self.assertIn(f'<option value="{PROFILE}"></option>'.encode(), page)
        self.assertIn(b'<option value="Auftrag &quot;42&quot;"></option>', page)
        self.assertNotIn(b'list="suggest-serial"', page)

    def test_invalid_upload_does_not_create_run(self):
        self.assertEqual(self.upload(b"{}")[0], 400)
        self.assertEqual(self.upload(b'{"kind":1,"kind":2}')[0], 400)
        broken = json.loads(report())
        broken["connectors"][0]["contacts"][0]["results"] = "9"
        with self.assertRaises(InvalidReport):
            self.archive.import_report(json.dumps(broken).encode())
        self.assertEqual(self.archive.search({}), [])

    def test_label_routes(self):
        self.assertIn(b"Keine passenden", self.request(f"/boards/{BOARD_A}")[1])
        _, form = self.request(f"/labels?ids={BOARD_A}")
        self.assertIn(b'<select name="row">', form)
        self.assertIn(b'<select name="column">', form)
        self.assertIn(BOARD_A.encode(), form)
        for status, pdf in (
            self.request(f"/boards/{BOARD_A}/label.pdf"),
            self.request("/labels.pdf", "POST", urlencode({"ids": "\n".join([BOARD_A, BOARD_B]),
                                                           "row": 11, "column": 5}).encode(),
                         "application/x-www-form-urlencoded"),
        ):
            self.assertEqual(status, 200)
            self.assertTrue(pdf.startswith(b"%PDF-"))
        status, _ = self.request("/labels.pdf", "POST", urlencode({"ids": BOARD_A, "row": 12}).encode(),
                                 "application/x-www-form-urlencoded")
        self.assertEqual(status, 400)


if __name__ == "__main__":
    unittest.main()
