# ORing Power

ORing Power versorgt das Mainboard mit 5 V und stellt die gemeinsame 3,3-V-Versorgung
über Regler und Dioden-ORing bereit. Das Modul hat keine eigene Firmware-Konfiguration.

## Was möchtest du tun?

| Dein Ausgangspunkt | Hier geht es weiter |
| --- | --- |
| Versorgungsmodul aufbauen und prüfen | [Aufbau und elektrische Prüfung, Revision 0.1.2](assembly.md) |
| Ein versorgtes Mainboard einrichten | [Erste Software-Inbetriebnahme](../../firmware/configuration.md) |
| Versorgung und Anschlüsse nachvollziehen | [Technische Anschlüsse und Prüfungen](assembly.md) |

USB-C am ORing dient der Stromversorgung. Für das Aufspielen der Firmware wird
der Datenanschluss des ESP32-DevKit verwendet. J1 und USB-C liegen parallel;
die Auswahl der 5-V-Quelle und die Rückspeiseprüfung beschreibt die Aufbauanleitung.

## Geplant für Revision 0.2

Die USB-C-Buchse entfällt. Der freie Platz ist für zwei getrennte Jumper
vorgesehen. Einer unterbricht den `+5V`-Ausgang zum Mainboard, der andere den
`+3V3_SYS`-Ausgang. GND bleibt verbunden.

| Betriebszustand | +5-V-Jumper | 3V3_SYS-Jumper |
| --- | --- | --- |
| Passive Anschlussprüfung am spannungslosen Mainboard | Offen | Offen |
| Versorgungstest und Normalbetrieb | Gesteckt | Gesteckt |

Jumper nur spannungsfrei umstecken. Beim Prototyp prüfen, ob bei offenen
Jumpern über die übrigen Modulpins noch Versorgungspfade auf die zu prüfenden
Schienen führen. Die passive Prüfung mit montiertem ORing anschließend mit
dem Lauf vor der Montage vergleichen. Nach dem Stecken beider Jumper die
Spannungen am Mainboard und den Start des ESP32 prüfen.

[Kompatibilität](../../compatibility.md) · [Alte Revisionen](old-revisions.md)
