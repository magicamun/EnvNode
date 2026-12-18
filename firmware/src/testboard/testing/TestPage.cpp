// EnvNode: see repository LICENSE.
#include "TestPage.h"
namespace EnvNode { namespace Testing {
String buildTestPage(Locale locale, bool physicalAvailable) {
    const bool de = locale == Locale::GermanGermany;
    String html("<div id='test-app' data-language='"); html += de ? "de" : "en";
    html += "'><div class='notice'><strong id='test-mode-label'>";
    html += de ? "Messmodus wird geladen" : "Loading measurement mode";
    html += "</strong><p id='test-mode-note'></p></div><section class='card'><h2>";
    html += de?"Testhardware":"Test hardware";
    html += "</h2><label>Controller<select id='fixture-controller'><option value='controller-0.1'>Test-Controller 0.1 (Legacy)</option><option value='controller-0.2'>Test-Controller 0.2 (TP2)</option></select></label><label>Adapter<select id='fixture-adapter'><option value='input-0.1'>Input-Adapter 0.1 (Legacy)</option><option value='esp32-devkitc-0.3'>ESP32 DevKitC Adapter 0.3</option><option value='esp32-s3-devkitc-0.1'>ESP32-S3 DevKitC Adapter 0.1</option></select></label><label><input type='checkbox' id='fixture-confirm'>";
    html += de?"Prüfling getrennt; tatsächlichen Controller und Adapter ausgewählt. Wechsel verwirft Prüf- und Selbsttestergebnisse.":"Target disconnected; actual controller and adapter selected. Changing clears test and self-test results.";
    html += "</label><button id='fixture-apply'>";html += de?"Hardware übernehmen":"Apply hardware";
    html += "</button><p id='fixture-current' class='help'></p><a href='/selftest'>";
    html += de?"Zum Hardware-Selbsttest":"Open hardware self-test";
    html += "</a></section><section class='card'><label>";
    html += de ? "Betriebsart (Wechsel verwirft Ergebnisse)" : "Mode (changing clears results)";
    html += "<select id='test-mode'><option value='physical'";
    if(!physicalAvailable)html += " disabled";
    html += ">";
    html += de ? "Reale Messung · ausgewählte Testhardware" : "Physical measurement · selected test hardware";
    html += "</option><option value='simulation'>SIMULATION</option></select></label><label>";
    html += de ? "Zielboard und Revision" : "Target board and revision";
    html += "<select id='test-board'></select></label><button id='test-load'>";
    html += de ? "Board laden / neuer Testlauf" : "Load board / new session";
    html += "</button><button id='test-refresh'>";
    html += de ? "Remote-Profile aktualisieren" : "Refresh remote profiles";
    html += "</button><div id='test-identity-wrap' class='test-export-status' hidden><strong id='test-identity' role='status'></strong><p id='test-run-id'></p><p id='test-board-uuid' hidden></p><button id='test-bind' type='button'>";
    html += de ? "EEPROM lesen und Platine zuordnen" : "Read EEPROM and link board";
    html += "</button><button id='test-export' aria-describedby='test-identity' disabled>";
    html += de ? "Prüfprotokoll herunterladen (JSON)" : "Download test report (JSON)";
    html += "</button></div><p id='test-profile-status' role='status'></p><p id='test-reference' class='help'></p><p id='test-directed' class='help'></p><details><summary>";
    html += de ? "Quelle der Prüfdaten" : "Test data source";
    html += "</summary><p id='test-source' class='help'></p></details></section><section class='card'><h2 id='test-instruction'></h2><p id='test-summary' role='status' aria-live='polite'></p><label id='test-fault-wrap'>";
    html += de ? "Simulierter Zustand" : "Simulated condition";
    html += "<select id='test-fault'><option value='none'>OK</option><option value='open'>";
    html += de ? "Kontakt 1 unterbrochen" : "Contact 1 open";
    html += "</option><option value='short'>";
    html += de ? "Kontakt 1 mit Zusatzverbindung" : "Contact 1 with extra connection";
    html += "</option><option value='diode-short'>";
    html += de ? "Gerichtete Sperrpfade überbrückt" : "Directed blocking paths bridged";
    html += "</option></select></label><label id='test-confirm-wrap'><input type='checkbox' id='test-confirm'>";
    html += de ? "Prüfling ohne Versorgung und ohne ESP32; Provisioning-Kabel getrennt, richtiger Pigtail verbunden. Hardwareauswahl entspricht dem angeschlossenen Adapter. Es ist dieselbe Platine wie bei den bisherigen Schritten dieses Prüflaufs." : "Target unpowered, ESP32 removed, provisioning cable disconnected, correct pigtail connected. Selected hardware matches the connected adapter. This is the same board as in the previous steps of this run.";
    html += "</label><div class='actions'><button id='test-start'>";
    html += de ? "Verbunden – Prüfung starten" : "Connected – start test";
    html += "</button><button id='test-next'>";
    html += de ? "Nächster Anschluss" : "Next connector";
    html += "</button><button id='test-abort' class='danger'>";
    html += de ? "Abbrechen" : "Abort";
    html += "</button></div><progress id='test-progress' value='0' max='1' style='width:100%;margin-top:16px'></progress><p id='test-error' class='error' role='alert'></p></section>";
    html += "<div class='test-layout'><section class='card'><div id='test-drawing'></div><p class='help'>";
    html += de ? "KiCad-Ansicht von oben. Runde LEDs: Sockel- und Referenzkontakte. Quadratische LEDs: Anschlusskontakte. Orange = nicht vollständig prüfbar, rot = Fehler, grün = erwarteter Zustand, grau = noch nicht geprüft." : "KiCad top view. Round LEDs: socket and reference contacts. Square LEDs: connector contacts. Amber = incomplete coverage, red = fault, green = expected state, gray = pending.";
    html += "</p></section><section class='card'><h2>";
    html += de ? "Anschlussliste" : "Connector list";
    html += "</h2><p class='help'>";
    html += de ? "Anschluss direkt auswählen oder erneut prüfen. Während einer Prüfung ist die Auswahl gesperrt." : "Select any connector to inspect or retest. Selection is locked while a test is running.";
    html += "</p><ol id='test-connectors'></ol></section></div><section class='card'><h2>";
    html += de ? "Einzelprüfungen: Kontakt gegen Prüfeingang" : "Individual checks: contact against measurement input";
    html += "</h2><p class='help'>";
    html += de ? "● Durchgang erwartet · ○ Trennung erwartet · ! unerwarteter Durchgang · × fehlender Durchgang · E Messfehler · D? gerichteter Pfad, Gegenprüfung fehlt · D gerichteter Pfad bestätigt · S Sperrrichtung getrennt. Kontakte ohne positiven Prüfpfad bleiben unvollständig." : "● Expected continuity · ○ Expected isolation · ! Unexpected continuity · × Missing continuity · E Measurement error · D? directed path awaiting reverse check · D directed path verified · S reverse direction isolated. Contacts without a positive test path remain incomplete.";
    html += "</p><div class='table-scroll'><table id='test-matrix'></table></div></section></div><style>#test-app [hidden]{display:none!important}.test-export-status{margin:16px 0;padding:12px 16px;border:1px solid var(--ink);border-inline-start:5px solid #a36314;border-radius:6px}.test-export-status[data-bound=true]{border-inline-start-color:#20805c}.test-export-status p{margin:6px 0;overflow-wrap:anywhere}.test-export-status button{margin-top:8px}.test-layout{display:grid;grid-template-columns:minmax(0,2fr) minmax(220px,1fr);gap:16px}.test-layout svg{width:100%;max-height:700px;background:#17483e;border-radius:8px}.test-layout ol{padding-left:24px}.test-layout li{padding:4px}.test-layout li.current{font-weight:750;background:#fff0d7}.test-layout li button{display:block;width:100%;text-align:left;background:transparent;color:var(--ink);padding:5px 3px;white-space:normal}.test-layout li button:hover:not(:disabled){background:#fff0d7}.test-layout li.current button{font-weight:750}#test-matrix td,#test-matrix th{padding:4px;min-width:22px;text-align:center}#test-matrix th:first-child{min-width:160px;text-align:left}button:disabled{opacity:.45;cursor:default}@media(max-width:850px){.test-layout{grid-template-columns:1fr}}</style><script src='/test/ui.js'></script>";
    return html;
}
} }
