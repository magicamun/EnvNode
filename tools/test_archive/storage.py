# EnvNode: see repository LICENSE.
import hashlib
import json
import re
import sqlite3
from contextlib import contextmanager
from datetime import datetime, timezone
from uuid import UUID

MAX_BYTES = 8 * 1024 * 1024
TOKEN = re.compile(r"[A-Za-z0-9][A-Za-z0-9._:-]{0,127}")
SEARCH_FIELDS = ("name", "profile", "run_id", "uuid", "batch", "serial", "manufactured")


class InvalidReport(ValueError):
    pass


class RunConflict(InvalidReport):
    pass


def board_uuid(value):
    if not isinstance(value, str) or not re.fullmatch(
        r"[0-9a-fA-F]{8}(?:-[0-9a-fA-F]{4}){3}-[0-9a-fA-F]{12}", value
    ):
        raise InvalidReport("Ungültige Platinen-UUID.")
    parsed = UUID(value)
    if parsed.int in (0, (1 << 128) - 1):
        raise InvalidReport("Ungültige Platinen-UUID.")
    return str(parsed)


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise InvalidReport("Doppelte JSON-Feldnamen sind mehrdeutig.")
        result[key] = value
    return result


def code(value, limit):
    return type(value) is int and 0 <= value < limit


def geometry(pin):
    return all(type(pin[key]) in (int, float) and abs(pin[key]) < 1e6 for key in ("x", "y"))


def validate_layout(board, reports):
    bounds = board["bounds"]
    if not isinstance(bounds, list) or len(bounds) != 4 or not all(
        type(v) in (int, float) and abs(v) < 1e6 for v in bounds
    ) or min(bounds[2:]) <= 0:
        raise ValueError
    socket = board["socket"]
    connectors = board["connectors"]
    if not isinstance(socket, list) or not 1 <= len(socket) <= 128 or not all(geometry(pin) for pin in socket):
        raise ValueError
    if not isinstance(connectors, list) or not isinstance(reports, list) or not 1 <= len(connectors) == len(reports) <= 128:
        raise ValueError
    ids = set()
    for connector, entry in zip(connectors, reports):
        cid = connector["id"]
        pins, contacts = connector["pins"], entry["contacts"]
        if not isinstance(cid, str) or cid in ids or cid != entry["id"] or not code(entry["verdict"], 4):
            raise ValueError
        ids.add(cid)
        if not isinstance(pins, list) or not isinstance(contacts, list) or not 1 <= len(pins) == len(contacts) <= 128:
            raise ValueError
        pin_numbers = set()
        for pin, contact in zip(pins, contacts):
            number = pin["number"]
            if not geometry(pin) or type(number) is not int or number in pin_numbers or contact["contact"] != number:
                raise ValueError
            pin_numbers.add(number)
            if not code(contact["verdict"], 4) or not isinstance(contact.get("diagnostics", []), list):
                raise ValueError
            for key in ("results", "rawResults"):
                if not isinstance(contact[key], str) or not re.fullmatch(r"[0-9]{%d}" % len(socket), contact[key]):
                    raise ValueError
            if not isinstance(pin.get("expected", []), list):
                raise ValueError


def annotation(value):
    if value is None:
        return ""
    if not isinstance(value, str) or len(value) > 250 or any(ord(char) < 32 for char in value):
        raise ValueError
    return value


def decode_report(raw):
    if not raw or len(raw) > MAX_BYTES:
        raise InvalidReport("Die JSON-Datei muss zwischen 1 Byte und 8 MiB groß sein.")
    try:
        # Reject Python's nonstandard NaN and Infinity JSON constants.
        def invalid_constant(_):
            raise ValueError

        report = json.loads(raw.decode("utf-8-sig"), object_pairs_hook=unique_object, parse_constant=invalid_constant)
        if report["kind"] != "envnode-board-test" or type(report["schema"]) is not int or report["schema"] != 1:
            raise InvalidReport("Erwartet wird ein EnvNode-Board-Prüfprotokoll mit Schema 1.")
        board, state = report["board"], report["state"]
        if not isinstance(board, dict) or not isinstance(state, dict):
            raise ValueError
        if not TOKEN.fullmatch(board["id"]) or not isinstance(board["name"], str):
            raise ValueError
        if state.get("board", board["id"]) != board["id"] or not code(state["overall"], 4) or type(state["simulation"]) is not bool:
            raise ValueError
        validate_layout(board, report["connectors"])
        timestamp = report["capturedAtBrowser"]
        if not isinstance(timestamp, str):
            raise ValueError
        if timestamp.endswith("Z"):
            timestamp = timestamp[:-1] + "+00:00"
        captured = datetime.fromisoformat(timestamp)
        if captured.tzinfo is None:
            raise ValueError
        identity = report.get("boardIdentity")
        uuid = board_uuid(identity["uuid"]) if identity is not None else None
        run_id = report.get("runId")
        if "runId" in report and (not isinstance(run_id, str) or not TOKEN.fullmatch(run_id)):
            raise InvalidReport("Ungültige Prüflauf-ID.")
        if uuid and not run_id:
            raise InvalidReport("Eine Platinenzuordnung erfordert eine Prüflauf-ID.")
        identity = identity or {}
        batch = annotation(identity.get("batch"))
        serial = annotation(identity.get("serialNumber"))
        manufactured = annotation(identity.get("manufacturingDate"))
        if manufactured and datetime.strptime(manufactured, "%Y-%m-%d").strftime("%Y-%m-%d") != manufactured:
            raise ValueError
        fields = (
            run_id, uuid, board["id"], board["name"], captured.astimezone(timezone.utc).isoformat(timespec="microseconds"),
            int(state["simulation"]), state["overall"], batch, serial, manufactured,
        )
        for value in (board["name"], batch, serial):
            value.encode("utf-8")
        return report, fields
    except InvalidReport:
        raise
    except (ValueError, KeyError, TypeError, OverflowError, RecursionError, IndexError) as error:
        raise InvalidReport("Ungültiges Prüfprotokoll: Struktur, Profil, Zeitstempel oder Messdaten prüfen.") from error


SCHEMA = """
CREATE TABLE IF NOT EXISTS runs (
    id INTEGER PRIMARY KEY,
    run_id TEXT UNIQUE,
    uuid TEXT,
    profile TEXT NOT NULL,
    name TEXT NOT NULL,
    captured TEXT NOT NULL,
    simulation INTEGER NOT NULL,
    verdict INTEGER NOT NULL,
    batch TEXT NOT NULL,
    serial TEXT NOT NULL,
    manufactured TEXT NOT NULL,
    current_digest TEXT NOT NULL
);
CREATE INDEX IF NOT EXISTS runs_uuid_date ON runs(uuid, captured DESC);
CREATE INDEX IF NOT EXISTS runs_date ON runs(captured DESC, id DESC);
CREATE TABLE IF NOT EXISTS originals (
    digest TEXT PRIMARY KEY,
    run INTEGER NOT NULL REFERENCES runs(id),
    captured TEXT NOT NULL,
    content BLOB NOT NULL
);
CREATE INDEX IF NOT EXISTS originals_run ON originals(run, captured DESC);
CREATE TABLE IF NOT EXISTS run_counter (
    singleton INTEGER PRIMARY KEY CHECK (singleton = 1),
    last_id INTEGER NOT NULL
);
INSERT OR IGNORE INTO run_counter SELECT 1, coalesce(max(id), 0) FROM runs;
"""


class Archive:
    def __init__(self, path):
        self.path = path
        with self.connect() as db:
            db.executescript(SCHEMA)

    @contextmanager
    def connect(self):
        db = sqlite3.connect(self.path, timeout=15)
        db.row_factory = sqlite3.Row
        db.execute("PRAGMA foreign_keys=ON")
        try:
            with db:
                yield db
        finally:
            db.close()

    def import_report(self, raw):
        _, fields = decode_report(raw)
        digest = hashlib.sha256(raw).hexdigest()
        run_id, uuid, profile, _, captured, simulation, *_ = fields
        with self.connect() as db:
            db.execute("BEGIN IMMEDIATE")
            existing = db.execute("SELECT run FROM originals WHERE digest=?", (digest,)).fetchone()
            if existing:
                return existing["run"], "duplicate"
            same = db.execute("SELECT * FROM runs WHERE run_id=?", (run_id,)).fetchone() if run_id else None
            if same and (
                (same["profile"], same["simulation"]) != (profile, simulation)
                or (same["uuid"] and uuid and same["uuid"] != uuid)
            ):
                raise RunConflict("Die Prüflauf-ID ist bereits mit anderer Zuordnung, anderem Profil oder Messmodus archiviert.")
            if same:
                row_id = same["id"]
                first_binding = uuid and same["uuid"] is None
                if first_binding or (uuid == same["uuid"] and captured >= same["captured"]):
                    db.execute(
                        "UPDATE runs SET uuid=?, name=?, captured=?, verdict=?, batch=?, serial=?, manufactured=?,"
                        " current_digest=? WHERE id=?",
                        (uuid, *fields[3:5], *fields[6:], digest, row_id),
                    )
            else:
                db.execute("UPDATE run_counter SET last_id=last_id+1")
                row_id = db.execute("SELECT last_id FROM run_counter").fetchone()[0]
                db.execute(
                    "INSERT INTO runs (id, run_id, uuid, profile, name, captured, simulation, verdict,"
                    " batch, serial, manufactured, current_digest) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                    (row_id, *fields, digest),
                )
            db.execute("INSERT INTO originals VALUES (?, ?, ?, ?)", (digest, row_id, captured, raw))
        return row_id, "version" if same else "new"

    def delete_run(self, row_id):
        with self.connect() as db:
            db.execute("PRAGMA secure_delete=ON")
            db.execute("BEGIN IMMEDIATE")
            run = db.execute("SELECT uuid FROM runs WHERE id=?", (row_id,)).fetchone()
            if run is not None:
                db.execute("DELETE FROM originals WHERE run=?", (row_id,))
                db.execute("DELETE FROM runs WHERE id=?", (row_id,))
            return run

    def search(self, filters, uuid=None, offset=0, limit=51):
        clauses, args = [], []
        for field in ("profile", "batch", "serial", "manufactured", "run_id", "name"):
            if value := filters.get(field):
                clauses.append(f"instr(lower({field}), lower(?)) > 0")
                args.append(value)
        if uuid:
            clauses.append("uuid=?")
            args.append(uuid)
        if filters.get("assignment") == "unassigned":
            clauses.append("uuid IS NULL")
        if filters.get("mode") in ("physical", "simulation"):
            clauses.append("simulation=?")
            args.append(int(filters["mode"] == "simulation"))
        where = " WHERE " + " AND ".join(clauses) if clauses else ""
        with self.connect() as db:
            return db.execute(
                "SELECT * FROM runs" + where + " ORDER BY captured DESC, id DESC LIMIT ? OFFSET ?", (*args, limit, offset)
            ).fetchall()

    def search_options(self):
        with self.connect() as db:
            return {
                field: [row[0] for row in db.execute(
                    f"SELECT DISTINCT {field} FROM runs WHERE {field} <> ''"
                    f" ORDER BY {field} COLLATE NOCASE, {field}"
                )]
                for field in SEARCH_FIELDS
            }

    def detail(self, row_id, digest=None):
        with self.connect() as db:
            run = db.execute("SELECT * FROM runs WHERE id=?", (row_id,)).fetchone()
            if not run:
                return None, None, []
            raw = db.execute(
                "SELECT content FROM originals WHERE run=? AND digest=?", (row_id, digest or run["current_digest"])
            ).fetchone()
            versions = db.execute(
                "SELECT digest, captured FROM originals WHERE run=? ORDER BY captured DESC, digest", (row_id,)
            ).fetchall()
            return run, raw["content"] if raw else None, versions
