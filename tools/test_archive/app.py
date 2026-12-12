# EnvNode: see repository LICENSE.
import argparse
import json
import math
import os
import re
from pathlib import Path
from urllib.parse import parse_qs, urlsplit
from wsgiref.simple_server import make_server

import views
from labels import SHEET_COLUMNS, SHEET_ROWS, label_pdf
from storage import Archive, InvalidReport, MAX_BYTES, RunConflict, TOKEN, board_uuid

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
PROFILE_DIR = REPO / "firmware/testboard/boards"
IMAGE_DIR = REPO / "firmware/hardware-profiles/images"
IMAGE_ARCHIVE = REPO / "docs/site/assets/testboard/v1"
HASH = r"[0-9a-f]{64}"
RUN_PATH = re.compile(r"/runs/([1-9][0-9]{0,17})(?:/original/(" + HASH + r")\.json)?")
DELETE_PATH = re.compile(r"/runs/([1-9][0-9]{0,17})/delete")
BOARD_PATH = re.compile(r"/boards/([0-9A-Fa-f-]{36})(/label\.pdf)?")
ERRORS = {
    400: "Bad Request", 404: "Not Found", 405: "Method Not Allowed", 409: "Conflict",
    413: "Payload Too Large", 415: "Unsupported Media Type",
}


class HTTPError(ValueError):
    def __init__(self, status, message):
        super().__init__(message)
        self.status = status


def respond(start, status, body, mime="text/html; charset=utf-8", headers=()):
    if isinstance(body, str):
        body = body.encode("utf-8", errors="replace")
    styles = "; style-src 'unsafe-inline'" if mime == "image/svg+xml" else ""
    start(f"{status} {ERRORS.get(status, {200: 'OK', 201: 'Created', 303: 'See Other'}.get(status))}", [
        ("Content-Type", mime), ("Content-Length", str(len(body))), ("Cache-Control", "no-store"),
        ("X-Content-Type-Options", "nosniff"), ("Referrer-Policy", "no-referrer"),
        ("Content-Security-Policy", "default-src 'self'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'; form-action 'self'" + styles),
        *headers,
    ])
    return [body]


def parameters(query):
    try:
        return {key: values[-1].strip() for key, values in parse_qs(query, max_num_fields=20).items()}
    except ValueError as error:
        raise HTTPError(400, "Zu viele Formularfelder.") from error


def integer(params, name, default, minimum, maximum):
    if name not in params:
        return default
    value = params[name]
    if not re.fullmatch(r"-?[0-9]{1,9}", value) or not minimum <= int(value) <= maximum:
        raise HTTPError(400, f"Ungültiger Parameter: {name}.")
    return int(value)


def read_body(env, limit, content_type):
    if env.get("CONTENT_TYPE", "").split(";", 1)[0].strip().lower() != content_type:
        raise HTTPError(415, "Unerwarteter Inhaltstyp.")
    size = integer({"size": env.get("CONTENT_LENGTH", "")}, "size", 0, 0, 999999999)
    if size > limit:
        raise HTTPError(413, "Die Anfrage ist zu groß.")
    data = env["wsgi.input"].read(size)
    if len(data) != size:
        raise HTTPError(400, "Unvollständige Anfrage.")
    return data


def image_url(board):
    value = board.get("imageUrl")
    if isinstance(value, str):
        name = value.rsplit("/", 1)[-1]
        if re.fullmatch(HASH + r"\.svg", name) and (IMAGE_ARCHIVE / name).is_file():
            return "/assets/revisions/" + name
    profile = board["id"]
    definition = PROFILE_DIR / f"{profile}.json"
    image = IMAGE_DIR / f"{profile}.svg"
    if definition.is_file() and image.is_file():
        local = json.loads(definition.read_text())
        bounds_match = all(math.isclose(a, b, rel_tol=0, abs_tol=.0001) for a, b in zip(local["bounds"], board["bounds"]))
        if local["sha256"] == board.get("sha256") and bounds_match:
            return f"/assets/profiles/{profile}.svg"
    return None


class Application:
    def __init__(self, archive, base_url):
        self.archive = archive
        url = urlsplit(base_url)
        if (url.scheme not in ("http", "https") or not url.hostname or url.path not in ("", "/")
                or url.username is not None or url.query or url.fragment or not base_url.isascii()
                or len(url.netloc) > 160 or not re.fullmatch(r"[a-zA-Z0-9.\[\]:-]+", url.netloc)):
            raise ValueError("ARCHIVE_BASE_URL benötigt einen HTTP(S)-Ursprung ohne Pfad.")
        self.base_url = base_url.rstrip("/")

    def history_url(self, uuid):
        return f"{self.base_url}/boards/{uuid}"

    def pdf(self, start, ids, single=False, start_slot=0):
        body = label_pdf([(uuid, self.history_url(uuid)) for uuid in ids], single=single, start_slot=start_slot)
        name = f"envnode-{ids[0]}.pdf" if single else "envnode-etiketten-a4.pdf"
        return respond(start, 200, body, "application/pdf", [("Content-Disposition", f'attachment; filename="{name}"')])

    def __call__(self, env, start):
        path = env["PATH_INFO"]
        try:
            return self.dispatch(env, start, path)
        except (HTTPError, InvalidReport) as error:
            status = error.status if isinstance(error, HTTPError) else 409 if isinstance(error, RunConflict) else 400
            if path == "/import":
                return respond(start, status, json.dumps({"message": str(error)}), "application/json")
            return respond(start, status, views.page("Anfrage fehlgeschlagen", f'<p class="error">{views.e(error)}</p>'))

    def dispatch(self, env, start, path):
        method = env["REQUEST_METHOD"]
        if match := DELETE_PATH.fullmatch(path):
            return self.delete(env, start, int(match[1]))
        if method != ("POST" if path in ("/import", "/labels.pdf") else "GET"):
            raise HTTPError(405, "Diese HTTP-Methode ist hier nicht verfügbar.")
        query = parameters(env.get("QUERY_STRING", ""))
        if path == "/import":
            raw = read_body(env, MAX_BYTES, "application/json")
            row, outcome = self.archive.import_report(raw)
            message = {"new": "Importiert", "duplicate": "Bereits archiviert", "version": "Weiteres Original archiviert"}[outcome]
            return respond(start, 201 if outcome == "new" else 200,
                           json.dumps({"message": message, "url": f"/runs/{row}"}), "application/json")
        if path == "/":
            filters = {k: v[:250] for k, v in query.items() if k != "offset" and v}
            uuid = board_uuid(filters["uuid"]) if filters.get("uuid") else None
            offset = integer(query, "offset", 0, 0, 999999999)
            rows = self.archive.search(filters, uuid, offset)
            return respond(start, 200, views.index(rows[:50], filters, offset, len(rows) > 50,
                                                  self.archive.search_options()))
        if path == "/labels":
            return respond(start, 200, views.label_form(query.get("ids", "")[:40000], SHEET_ROWS, SHEET_COLUMNS))
        if path == "/labels.pdf":
            raw = read_body(env, 120000, "application/x-www-form-urlencoded")
            form = parameters(raw.decode("ascii", errors="replace"))
            lines = form.get("ids", "").splitlines()
            ids = [board_uuid(line.strip()) for line in lines if line.strip()]
            if not 1 <= len(ids) <= 1000:
                raise HTTPError(400, "Bitte 1 bis 1000 Platinen-UUIDs angeben.")
            row = integer(form, "row", 1, 1, SHEET_ROWS)
            column = integer(form, "column", 1, 1, SHEET_COLUMNS)
            return self.pdf(start, ids, start_slot=(row - 1) * SHEET_COLUMNS + column - 1)
        if match := BOARD_PATH.fullmatch(path):
            uuid = board_uuid(match[1])
            if match[2]:
                return self.pdf(start, [uuid], single=True)
            offset = integer(query, "offset", 0, 0, 999999999)
            rows = self.archive.search({}, uuid, offset)
            return respond(start, 200, views.history(uuid, self.history_url(uuid), rows[:50], offset, len(rows) > 50))
        if match := RUN_PATH.fullmatch(path):
            return self.run(start, int(match[1]), match[2], query)
        if path == "/assets/archive.css":
            return respond(start, 200, (HERE / "archive.css").read_bytes(), "text/css; charset=utf-8")
        if path == "/assets/import.js":
            return respond(start, 200, (HERE / "import.js").read_bytes(), "text/javascript; charset=utf-8")
        for prefix, root, pattern in (("/assets/profiles/", IMAGE_DIR, TOKEN.pattern + r"\.svg"),
                                      ("/assets/revisions/", IMAGE_ARCHIVE, HASH + r"\.svg")):
            name = path.removeprefix(prefix)
            if name != path and re.fullmatch(pattern, name) and (root / name).is_file():
                return respond(start, 200, (root / name).read_bytes(), "image/svg+xml")
        raise HTTPError(404, "Seite nicht gefunden.")

    def delete(self, env, start, row_id):
        if env["REQUEST_METHOD"] == "GET":
            run, _, versions = self.archive.detail(row_id)
            if run is None:
                raise HTTPError(404, "Prüflauf nicht gefunden.")
            return respond(start, 200, views.confirm_delete(run, len(versions)))
        if env["REQUEST_METHOD"] != "POST":
            raise HTTPError(405, "Diese HTTP-Methode ist hier nicht verfügbar.")
        if read_body(env, 64, "application/json") != b'{"confirm":true}':
            raise HTTPError(400, "Die Löschbestätigung fehlt.")
        run = self.archive.delete_run(row_id)
        if run is None:
            raise HTTPError(404, "Prüflauf nicht gefunden.")
        location = f'/boards/{run["uuid"]}' if run["uuid"] else "/"
        return respond(start, 303, b"", headers=[("Location", location)])

    def run(self, start, row_id, download, query):
        digest = download or query.get("version")
        if digest and not re.fullmatch(HASH, digest):
            raise HTTPError(400, "Ungültige Originalversion.")
        run, raw, versions = self.archive.detail(row_id, digest)
        if raw is None:
            raise HTTPError(404, "Prüflauf oder Originalversion nicht gefunden.")
        if download:
            return respond(start, 200, raw, "application/json", [
                ("Content-Disposition", f'attachment; filename="envnode-prueflauf-{row_id}-{download[:12]}.json"')
            ])
        # The archive already validated this immutable original at import.
        report = json.loads(raw.decode("utf-8-sig"))
        board = report["board"]
        connector = integer(query, "connector", 0, 0, len(board["connectors"]) - 1)
        pin = integer(query, "pin", None, -999999999, 999999999)
        if pin is not None and pin not in {item["number"] for item in board["connectors"][connector]["pins"]}:
            raise HTTPError(404, "Kontakt nicht gefunden.")
        return respond(start, 200, views.detail(run, report, versions, digest, connector, pin, image_url(board)))


def open_archive(path):
    path = Path(path).expanduser()
    path.parent.mkdir(parents=True, exist_ok=True)
    return Archive(path)


def create_app():
    return Application(
        open_archive(os.environ.get("ARCHIVE_DB", HERE / "data/archive.sqlite3")),
        os.environ.get("ARCHIVE_BASE_URL", "http://127.0.0.1:8088"),
    )


def main():
    parser = argparse.ArgumentParser(description="EnvNode Prüfarchiv")
    commands = parser.add_subparsers(dest="command", required=True)
    serve = commands.add_parser("serve")
    serve.add_argument("--port", type=int, default=8088)
    importer = commands.add_parser("import")
    importer.add_argument("files", nargs="+", type=Path)
    args = parser.parse_args()
    app = create_app()
    if args.command == "serve":
        with make_server("127.0.0.1", args.port, app) as server:
            print(f"Prüfarchiv auf http://127.0.0.1:{args.port}", flush=True)
            server.serve_forever()
    else:
        failed = False
        for path in args.files:
            try:
                with path.open("rb") as source:
                    row, outcome = app.archive.import_report(source.read(MAX_BYTES + 1))
                print(f"{path.name}: {outcome} /runs/{row}")
            except (OSError, InvalidReport) as error:
                print(f"{path.name}: {error}")
                failed = True
        return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
