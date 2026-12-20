<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B-Abschluss 3.3 – EEPROM-Diagnose auf EnvNode und Tester

Ausgangspunkt ist `8ce1d71` auf `feature/firmware-architecture`.
In der Platinenidentität stand bisher für jede gültige Identität fest
„EEPROM-Format 1“. Die Anzeige konnte weder ENID v1 von v2 unterscheiden
noch die PortMap-Version angeben.

## Welche Werte angezeigt werden

| Feld | Quelle |
|---|---|
| Identitätsstatus | Ergebnis des Identitätslesers einschließlich UUID-Prüfung |
| Identitätsformat (ENID) | Versionsbyte an Offset 4 des geprüften ENID-Datensatzes. v1 enthält eine numerische Seriennummer, v2 eine Zeichenfolge. |
| PortMap-Status | Ergebnis der ENPM-Bankauswahl und der Prüfung der PortMap |
| PortMap-Format | Erstes Element des dekodierten CBOR-Arrays der ausgewählten Bank. Die Version der Bankhülle ist davon unabhängig. |
| Hardwareziel | Numerische Ziel-ID in der PortMap v3. Bekannte IDs erhalten ihren Anzeigenamen aus der generierten Zieltabelle. |

Die Platinenidentität des EnvNode zeigt den Stand beim Start. Im
Provisionierungsdialog lesen EnvNode und Tester den EEPROM-Inhalt erneut.
Der Tester zeigt dort die Daten des externen Prüflings. Nach einer
Neuprovisionierung können die Werte des laufenden Systems und die aktuellen
EEPROM-Daten bis zum Neustart voneinander abweichen.

Bei älteren PortMaps v1/v2 stehen im Dialog „Neuprovisionierung erforderlich“
und „Nicht hinterlegt“. Bei v3 bezeichnet ID 1 das Hardwareziel
[ESP32 DevKitC WROOM 38](../firmware/hardware-targets/classic-devkitc-wroom-38.json).
Eine unbekannte ID erscheint als Zahl. Fehlt ein lesbares Format, zeigt die
Oberfläche einen Strich. Auch beim Start ohne EEPROM erscheint das Ziel
des laufenden Builds nicht als gespeicherte Kennung.

Der Endpunkt `/hardware/eeprom?kind=board` ergänzt die Felder
`identityStatus`, `identityFormat`, `portMapStatus`, `portMapFormat`,
`hardwareTargetId` und `hardwareTarget`. Fehlende Zahlen sind JSON-`null`.
Modulabfragen bleiben unverändert. Die Diagnose erfordert weder eine neue
EEPROM-Version noch eine erneute Provisionierung.

## Prüfungen und Speicher

Alle Werte in Byte. Die Baseline stammt vom sauberen Stand. Für die
Kontrollmessung änderte sich nur ein nativer Test. Kontrolle und Abschluss
tragen jeweils `+691.g8ce1d71.dirty`. Bereits die Kontrolle enthielt bei
beiden Produkten je 16 Byte mehr Flash und BIN als die Baseline.

| Classic-Ziel | Messwert | Baseline | Kontrolle | Abschluss | Δ zur Kontrolle |
|---|---|---:|---:|---:|---:|
| EnvNode 0.10.0 | Statisches RAM | 106288 | 106288 | 106296 | +8 |
| | Flash | 1687181 | 1687197 | 1689609 | +2412 |
| | OTA-BIN | 1693792 | 1693808 | 1696224 | +2416 |
| Tester 0.21.0 | Statisches RAM | 82120 | 82120 | 82120 | 0 |
| | Flash | 1453541 | 1453557 | 1455841 | +2284 |
| | OTA-BIN | 1460144 | 1460160 | 1462448 | +2288 |

Bei 1835008 Byte je OTA-Partition verbleiben 138784 Byte für EnvNode
und 372560 Byte für Tester. Die Abschlussimages vom 20.12.2026 tragen
die UTC-Zeitstempel 08:34:24 und 08:36:15. Beide enthalten den geprüften
Dialog und entsprechen byteweise den jeweiligen Build-Artefakten.

- `pio test -e native -e native_identity_alt -e testboard_native` bestand
  mit 823/823 vor und 825/825 nach der Änderung. Tests prüfen ENID v1/v2,
  ungültige CRC, leeren Speicher, PortMap v1/v2/v3, den Unterschied zwischen
  Bootzustand und erneutem Lesen sowie die fremde Ziel-ID 513 beim Tester.
- Die sechs Browser-Skripte, 58 Python-Unittests, PCNT-, DMA-, Timer- und
  Treiber-Ausfalltests bestanden. Die Browserprüfung deckt auch die Trennung
  zwischen Board und Modul ab. Die fünf bekannten Abweichungen des alten
  Tester-v1-Katalogs wurden wie zuvor ausgenommen.
- GPIO- und NC-Matrizen, Modulslots, ADC-Routen und PCNT-Spur blieben
  unverändert. Der Hostversuch v2 → v3 → v2 mit dem Stand `054989f`
  prüfte den Erhalt der Identität und der gesicherten Fertigungsdaten.
- `pio run -e esp32dev -e testboard` bestand bei allen drei Messungen.
  Beide OTA-Wechselrichtungen wurden am Host geprüft.

Keine Messung von Laufzeit-Heap oder Stackreserve. Die Anzeige am realen
Gerät ist noch zu prüfen. Kein S3-Firmwarebuild, kein Flashen und kein Release.
