# EnvNode: see repository LICENSE.
import json
from html import escape
from urllib.parse import urlencode

VERDICTS = ("Ungeprüft", "Bestanden", "Fehler", "Unvollständig")
RESULTS = (
    "Ungeprüft", "Getrennt", "Durchgang", "Unerwarteter Durchgang", "Durchgang fehlt",
    "Messfehler", "Gerichteter Pfad unbestätigt", "Vorwärtsdurchgang bestätigt", "Sperrrichtung getrennt", "ORing-Querpfad erkannt",
)
SYMBOLS = ("·", "○", "●", "!", "×", "E", "D?", "D", "S", "O")
REASONS = ("Keiner", "Nicht verfügbar", "Auswahl fehlgeschlagen", "Zeitüberschreitung", "LOW zu hoch", "HIGH mehrdeutig")


def e(value):
    return escape(str(value if value is not None else "–"))


def page(title, content):
    return f"""<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{e(title)} · EnvNode</title><link rel="stylesheet" href="/assets/archive.css">
<script src="/assets/import.js" defer></script></head><body>
<header><nav><a href="/">EnvNode Prüfarchiv</a><a href="/labels">QR-Etiketten</a></nav></header>
<main><h1>{e(title)}</h1>{content}</main></body></html>"""


def table(headers, rows, css=""):
    headings = "".join(f'<th scope="col">{e(title)}</th>' for title in headers)
    return f'<div class="scroll"><table class="{css}"><thead><tr>{headings}</tr></thead><tbody>{"".join(rows)}</tbody></table></div>'


def cells(values):
    return "<tr>" + "".join(f"<td>{value}</td>" for value in values) + "</tr>"


def verdict(value):
    return f'<span class="verdict v{value}">{VERDICTS[value]}</span>'


def timestamp(value):
    return value.replace("T", " ", 1).replace("+00:00", " UTC")


def runs_table(rows):
    if not rows:
        return "<p>Keine passenden Prüfläufe.</p>"
    body = []
    for row in rows:
        link = f'<a href="/runs/{row["id"]}">{e(row["name"])}</a><br><small>{e(row["profile"])}</small>'
        uuid = row["uuid"]
        identity = f'<a href="/boards/{uuid}">{uuid}</a>' if uuid else "Unzugeordnet"
        body.append(cells((
            e(timestamp(row["captured"])), link, e(row["run_id"]), identity,
            e(row["batch"] or "–"), e(row["serial"] or "–"), e(row["manufactured"] or "–"),
            "Simulation" if row["simulation"] else "Real", verdict(row["verdict"]),
        )))
    return table(("Erfasst", "Prüfprofil", "Prüflauf-ID", "Platine", "Charge", "Seriennummer", "Fertigungsdatum", "Modus", "Ergebnis"), body)


def pagination(path, filters, offset, more):
    links = []
    for target, label, show in ((max(0, offset - 50), "Zurück", offset > 0),
                                (offset + 50, "Weiter", more)):
        if show:
            params = {**filters, "offset": target}
            links.append(f'<a href="{path}?{e(urlencode(params))}">{label}</a>')
    return '<nav class="pagination">' + " ".join(links) + "</nav>" if links else ""


def index(rows, filters, offset, more, suggestions):
    fields = {
        "name": "Boardname", "profile": "Prüfprofil-ID", "run_id": "Prüflauf-ID",
        "uuid": "Platinen-UUID", "batch": "Charge / Fertiger-Auftragsnummer",
        "serial": "Seriennummer", "manufactured": "Fertigungsdatum",
    }
    inputs = ""
    for key, label in fields.items():
        values = suggestions.get(key, ())
        source = f' list="suggest-{key}"' if values else ""
        inputs += f'<label>{label}<input name="{key}" value="{e(filters.get(key, ""))}" maxlength="250"{source}></label>'
        if values:
            options = "".join(f'<option value="{e(value)}"></option>' for value in values)
            inputs += f'<datalist id="suggest-{key}">{options}</datalist>'
    for key, label, options in (
        ("assignment", "Zuordnung", (("", "Alle"), ("unassigned", "Unzugeordnet"))),
        ("mode", "Messmodus", (("", "Alle"), ("physical", "Real"), ("simulation", "Simulation"))),
    ):
        choices = "".join(
            f'<option value="{value}" {"selected" if filters.get(key) == value else ""}>{name}</option>'
            for value, name in options
        )
        inputs += f'<label>{label}<select name="{key}">{choices}</select></label>'
    return page("Prüfläufe", f"""
<section><h2>JSON importieren</h2><form id="import" action="/import" method="post">
<label>Prüfprotokolle <input id="reports" type="file" accept=".json,application/json" required multiple></label>
<button>Importieren</button></form><ul id="import-status" aria-live="polite"></ul></section>
<section><h2>Suche</h2><form class="filters" action="/">{inputs}
<div class="actions"><button>Suchen</button><a href="/">Zurücksetzen</a></div></form></section>
<section><h2>Ergebnisse</h2>{runs_table(rows)}{pagination("/", filters, offset, more)}</section>""")


def history(uuid, url, rows, offset, more):
    path = f"/boards/{uuid}"
    return page("Platinenhistorie", f"""<section>
<label>Feste Historienadresse für InvenTree <input class="url" readonly value="{e(url)}"></label>
<p><a class="button" href="/labels?ids={uuid}">Etikett auf Avery-Bogen drucken</a>
<a href="{path}/label.pdf">Einzeletikett 30 × 20 mm als PDF</a></p></section>
<section><h2>Prüfläufe</h2>{runs_table(rows)}{pagination(path, {}, offset, more)}</section>""")


def label_form(ids, rows, columns):
    row_options = "".join(f"<option>{index}</option>" for index in range(1, rows + 1))
    column_options = "".join(f"<option>{index}</option>" for index in range(1, columns + 1))
    return page("QR-Etiketten", f"""<section>
<form action="/labels.pdf" method="post">
<label>Platinen-UUIDs, eine pro Zeile
<textarea name="ids" rows="3" maxlength="40000" required>{e(ids)}</textarea></label>
<fieldset><legend>Startetikett auf dem ersten Bogen</legend>
<div class="actions">
<label>Zeile von oben<select name="row">{row_options}</select></label>
<label>Spalte von links<select name="column">{column_options}</select></label>
</div></fieldset>
<p>Avery Zweckform 30x20-R, A4, 55 Etiketten à 30 × 20 mm.
Weitere Etiketten folgen zeilenweise. Mit 100 % Skalierung drucken.</p>
<button>PDF-Bogen erstellen</button></form></section>""")


def pin_label(board, connector, pin):
    net = pin.get("net", "")
    if not isinstance(net, str):
        return net
    if connector.get("pigtail") != "module":
        return net.removeprefix("/ADC/")
    net = net.removeprefix("/ESP32Core/")
    if board["id"].startswith("mini-") and connector["id"] == "J2" and pin["number"] == 14 and net == "GPIO27":
        return "CS1 (GPIO27)"
    return net


def diagram(board, entries, selected, image, selected_input, anchor):
    x, y, width, height = board["bounds"]
    shape = f'<rect x="{x}" y="{y}" width="{width}" height="{height}" class="board-base"/>'
    if image:
        shape += f'<image href="{image}" x="{x}" y="{y}" width="{width}" height="{height}"/>'
    for index, pin in enumerate(board["socket"]):
        result = selected_input[index] if selected_input else "0"
        shape += (f'<circle cx="{pin["x"]}" cy="{pin["y"]}" r=".8" class="socket r{result}">'
                  f'<title>{e(pin.get("label") or pin.get("number", index + 1))} · {e(pin.get("net"))}</title></circle>')
    for index, (connector, entry) in enumerate(zip(board["connectors"], entries)):
        for pin, contact in zip(connector["pins"], entry["contacts"]):
            color = contact["verdict"]
            if not pin.get("covered", True) and color != 2:
                color = 3
            href = anchor(index, pin["number"])
            name = e(f'{connector["id"]}/{pin["number"]} · {pin_label(board, connector, pin)} · {VERDICTS[color]}')
            shape += (f'<a href="{href}" aria-label="{name}"><rect class="pin v{color}" '
                      f'x="{pin["x"] - .65}" y="{pin["y"] - .65}" width="1.3" height="1.3">'
                      f"<title>{name}</title></rect></a>")
        if selected == index:
            xs = [pin["x"] for pin in connector["pins"]]
            ys = [pin["y"] for pin in connector["pins"]]
            shape += (f'<rect class="marker" x="{min(xs)-2}" y="{min(ys)-2}" '
                      f'width="{max(xs)-min(xs)+4}" height="{max(ys)-min(ys)+4}"/>')
    fallback = "<p>Zu diesem Profilbild liegt lokal keine passende SVG-Datei vor.</p>" if not image else ""
    legend = " ".join(verdict(index) for index in range(4))
    return (f'<svg class="board" viewBox="{x} {y} {width} {height}" aria-label="Platinenansicht">'
            f"{shape}</svg>{fallback}<p class=\"legend\">{legend}</p>")


def matrix(board, connector, entry, selected_pin, href):
    socket = board["socket"]
    labels = [pin.get("label") or pin.get("number", index + 1) for index, pin in enumerate(socket)]
    rows = []
    for pin, contact in zip(connector["pins"], entry["contacts"]):
        number = pin["number"]
        label = f"{number} · {pin_label(board, connector, pin)}"
        if not pin.get("covered", True):
            label += " ⚠"
        aria = ' aria-current="true"' if number == selected_pin else ""
        row = f'<tr><th scope="row"><a href="{href(number)}"{aria}>{e(label)}</a></th>'
        for index, (result, raw_result) in enumerate(zip(contact["results"], contact["rawResults"])):
            expected = "Durchgang erwartet" if index + 1 in pin.get("expected", []) else "Trennung erwartet"
            title = f"{expected} · {RESULTS[int(result)]} · Rohstatus: {RESULTS[int(raw_result)]}"
            row += f'<td class="r{result}" title="{e(title)}">{SYMBOLS[int(result)]}</td>'
        rows.append(row + "</tr>")
    legend = " · ".join(f"{symbol} {name}" for symbol, name in zip(SYMBOLS, RESULTS))
    return table(["Kontakt / Netz", *labels], rows, "matrix") + f'<p class="legend">{legend}</p>'


def code_name(values, index):
    return values[index] if type(index) is int and 0 <= index < len(values) else index


def sample_text(samples):
    return " · ".join(map(str, samples)) if isinstance(samples, list) and samples else "–"


def measurement_details(entry, selected_pin, socket):
    contacts = [item for item in entry["contacts"] if selected_pin is None or item["contact"] == selected_pin]
    panels = []
    for contact in contacts:
        rows = []
        for sample in contact.get("diagnostics", []):
            if not isinstance(sample, dict):
                continue
            index = sample.get("input")
            label = socket[index-1].get("label") or index if type(index) is int and 1 <= index <= len(socket) else index
            rows.append(cells(map(e, (
                label, sample.get("attempt"), sample.get("atUptimeMs"),
                code_name(RESULTS, sample.get("observedResult")), code_name(REASONS, sample.get("reason")),
                sample_text(sample.get("low")), sample_text(sample.get("high")),
            ))))
        if not rows and selected_pin is None:
            continue
        heading = ("Eingang", "Versuch", "Laufzeit (ms)", "Beobachtung", "Grund", "ADC LOW", "ADC HIGH")
        diagnostics = table(heading, rows) if rows else "<p>Für diesen Kontakt sind keine ADC-Diagnoseproben gespeichert.</p>"
        panels.append(f'<h3>Kontakt {contact["contact"]} · {verdict(contact["verdict"])}</h3>{diagnostics}')
    return "".join(panels) or "<p>Für diesen Anschluss sind keine ADC-Diagnoseproben gespeichert.</p>"


def confirm_delete(run, versions):
    path = f'/runs/{run["id"]}'
    return page("Prüflauf endgültig löschen", f"""<section>
<p>{e(run["name"])} · {e(timestamp(run["captured"]))} · Prüflauf #{run["id"]}</p>
<p>Der Prüflauf und alle zugehörigen Originale ({versions}) werden dauerhaft aus dem Archiv gelöscht.</p>
<div class="actions"><button type="button" id="delete-run" data-url="{path}/delete">Endgültig löschen</button>
<a href="{path}">Abbrechen</a></div>
<p id="delete-status" role="status"></p></section>""")


def detail(run, report, versions, digest, connector_index, pin_number, image):
    board, state, entries = report["board"], report["state"], report["connectors"]
    connector, entry = board["connectors"][connector_index], entries[connector_index]
    path = f'/runs/{run["id"]}'
    version = {"version": digest} if digest else {}

    def anchor(index, pin=None):
        params = {**version, "connector": index}
        if pin is not None:
            params["pin"] = pin
        return path + "?" + e(urlencode(params))

    ports = "".join(
        f'<li><a href="{anchor(index)}" {"aria-current=true" if index == connector_index else ""}>'
        f'{e(port.get("label") or port["id"])}</a> {verdict(entries[index]["verdict"])}</li>'
        for index, port in enumerate(board["connectors"])
    )
    selected_input = next((contact["results"] for contact in entry["contacts"] if contact["contact"] == pin_number), None)
    board_identity = report.get("boardIdentity") or {}
    identity = run["uuid"] if board_identity else None
    identity_link = f'<a href="/boards/{identity}">{identity}</a>' if identity else "Unzugeordnet"
    export = f'{path}/original/{digest or run["current_digest"]}.json'
    versions_list = "".join(
        f'<li><a href="{path}?version={item["digest"]}">{e(timestamp(item["captured"]))}</a> '
        f'<code>{item["digest"][:12]}</code></li>' for item in versions
    )
    metadata = {
        "Erfasst": report["capturedAtBrowser"], "Prüfprofil": board["id"], "Platinenrevision": board.get("pcbRevision"),
        "Prüflauf-ID": run["run_id"], "Firmware": report.get("firmware"), "Git-Commit": report.get("gitCommit"),
        "Build": report.get("buildNumber"), "Prüfaufbau": state.get("fixture"), "Controller": state.get("controllerProfile"),
        "Adapter": state.get("adapterProfile"), "Messregeln": state.get("measurementPolicy"),
        "ORing montiert": {True: "Ja", False: "Nein"}.get(state.get("oringMounted")),
        "Charge": board_identity.get("batch"),
        "Seriennummer": board_identity.get("serialNumber"),
        "Fertigungsdatum": board_identity.get("manufacturingDate"),
    }
    facts = "".join(f"<dt>{key}</dt><dd>{e(value or '–')}</dd>" for key, value in metadata.items())
    details = {
        "Grenzwerte": report.get("thresholds"),
        "Gerichtete Prüfungen": state.get("directionChecks"),
        "Diagnosepuffer": report.get("diagnostics"),
    }
    details_html = "".join(
        f"<details><summary>{key}</summary><pre>{e(json.dumps(value, ensure_ascii=False, indent=2))}</pre></details>"
        for key, value in details.items() if value
    )
    return page(board["name"], f"""
<section><p>{verdict(state["overall"])} · {"Simulation" if state["simulation"] else "Reale Messung"} · {identity_link}</p>
<dl>{facts}</dl><p><a class="button" href="{export}">Original-JSON herunterladen</a></p>
<details><summary>Originale dieses Prüflaufs ({len(versions)})</summary><ul>{versions_list}</ul></details></section>
<section><h2>Platine und Anschlüsse</h2><div class="layout">
<div>{diagram(board, entries, connector_index, image, selected_input, anchor)}</div>
<ul class="ports">{ports}</ul></div></section>
<section><h2>Matrix · {e(connector.get("label") or connector["id"])}</h2>
{matrix(board, connector, entry, pin_number, lambda pin: anchor(connector_index, pin))}</section>
<section><h2>Messdetails</h2>{measurement_details(entry, pin_number, board["socket"])}{details_html}</section>
<p><a href="{path}/delete">Prüflauf löschen …</a></p>""")
