<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B-Abschluss 3 – SCT, EEPROM und OTA

Basis ist `5b765ed` auf `feature/firmware-architecture`. Beide Classic-Produkte
verwenden das [Hardwareziel DevKitC WROOM 38](../firmware/hardware-targets/classic-devkitc-wroom-38.json).
Die numerische ID 1 bezeichnet das Pinout. Sie bleibt über Profilrevisionen und
Produktwechsel stabil. Neue inkompatible Pinouts brauchen eine eigene ID.
Der Generator prüft Eindeutigkeit und den Bereich 1 bis 65534.

## SCT

Ein Anschluss braucht `AnalogInput` und `SctInput` (Bit 5). Die Firmware
prüft zusätzlich den aktiven Treiber und die ADC1-Route. Die
[Classic-Routen](../firmware/lib/EnvNodePlatform/include/esp32/SctChannels.h)
geben die vom Treiber unterstützten Eingänge vor. Anzeigenamen sind beliebig.
Der Anschluss muss elektrisch für das aufbereitete Signal des SCT013Head
geeignet und zur Laufzeit frei sein. Die Begrenzung auf einen aktiven SCT bleibt.

| Classic-Profil | SCT-GPIO | ADC1-Kanal in gleicher Reihenfolge |
|---|---|---|
| Mainboard 0.3, Mini 0.8 bis 0.10, Flex Duo 0.11 | 34, 35 | 6, 7 |
| Weather 0.2 bis 0.4, Sense Uno 0.5 | 34, 35, 36, 39 | 6, 7, 0, 3 |

GPIO32 und 33 bleiben analoge Eingänge ohne SCT-Freigabe. Alle bisherigen
Pinzuordnungen, Modulslots und NC-Einträge bleiben erhalten.

## Boot und Provisionierung

| Befund an I²C0, Adresse 0x50 | Verhalten von EnvNode |
|---|---|
| EEPROM leer (00 oder FF) | Nur Verwaltung, Startseite leitet auf /hardware |
| Gültige ENID ohne PortMap oder mit alter v1/v2 | Verwaltung zur erneuten Provisionierung |
| Passende ENID und gültige v3 | Normalbetrieb nach Prüfung von Ziel, Ressourcen und Mindestversion |
| Falsches Ziel, widersprüchliche Daten, beschädigter Datensatz ohne gültige Bank | Kein Normalbetrieb und kein automatisches Überschreiben |
| ENID und PortMap beide nicht erreichbar | Bestehender DevKitC-Fallback mit geprüftem eingebautem Profil |

Im Verwaltungsmodus startet WLAN mit den gespeicherten Einstellungen oder
dem Setup-AP. Boardprofil und Seriennummer prüfen, Schreiben bestätigen und
nach verifiziertem Schreiben neu starten. Es gibt keinen automatischen
Migrationsschritt. Bei alten PortMaps stammen angezeigte Identitätsdaten aus
der ENID. Charge und Datum aus alten PortMaps bei Bedarf erneut eintragen.
Sensoren, Aktoren, Modulscan, Spannungsversorgung für Sonden und MQTT starten
in diesem Modus nicht. Firmwarewechsel und Neustart bleiben möglich.
Ein vollständiger Busausfall lässt sich per Leseversuch allein nicht von
einem DevKitC ohne EEPROM unterscheiden.

Das ENPM-Bankformat und die ENID bleiben unverändert. Das CBOR-Array der
PortMap v3 enthält zwölf Felder, einschließlich des immer vorhandenen Paars
aus Charge und Datum und der abschließenden numerischen Hardwareziel-ID.
Profile unbekannter Familien bleiben mit kompatibler v3 nutzbar.
Neue Kataloge und Firmware gemeinsam bereitstellen. Die Entwicklungskennung
0.10.0 allein garantiert keinen v3-Leser. Ältere Builds können v3 nicht lesen.
Der Tester provisioniert den externen Prüfling über SDA16/SCL5. Seine
eigene OTA-Kennung ist unabhängig von dessen EEPROM.

## OTA

Bei beiden Produkten prüft der Export den Image-Header, die Chip-ID,
die bisherige Produktkennung ab Byte 288 und das acht Byte lange Feld
`HT:0001` einschließlich Nullbyte ab Offset 304. Browser und Gerät prüfen
dieselben Merkmale. Ein Wechsel zwischen EnvNode und Tester erfordert
zusätzlich die ausdrückliche Bestätigung des Zielprodukts. Fehlende oder
abweichende Zielkennungen sperren auch bestätigte Wechsel. Für die Rückkehr
per OTA daher ebenfalls ein neues Image mit Zielkennung verwenden.
Die Kennung prüft Kompatibilität und belegt keine Herkunft des Images.

## Prüfungen und Speicher

Baseline 817/817 und Abschluss 821/821 native Testfälle bestanden.
Der Lauf mit `pio test -e native -e native_identity_alt -e testboard_native`
umfasst die alternative I²C0-Belegung und die Tester-Anwendung.
Die sechs Browser-Skripte, 58 Python-Unittests (34 GPIO, 7 Hardwareziele,
13 Prozessor, 4 OTA-Export) und die zusätzlichen Treiberprüfungen bestanden.
`pio run -e esp32dev -e testboard` war für Baseline, Kontrolle und
Abschluss erfolgreich. Die exportierten BIN-Dateien stimmen byteweise
mit den jeweiligen Abschlussimages überein.

Alle Werte in Byte. Die Baseline stammt vom sauberen Stand. Für die
Kontrollmessung änderte sich nur ein Python-Test. Dadurch tragen Kontrolle
und Abschluss jeweils `+688.g5b765ed.dirty`. Bereits die geänderte
Build-Kennung vergrößerte beim Tester Flash und BIN um 16 Byte.

| Classic-Ziel | Messwert | Baseline | Kontrolle | Abschluss | Δ zur Kontrolle |
|---|---|---:|---:|---:|---:|
| EnvNode 0.10.0 | Statisches RAM | 106288 | 106288 | 106288 | 0 |
| | Flash | 1684489 | 1684489 | 1686649 | +2160 |
| | OTA-BIN | 1691088 | 1691088 | 1693264 | +2176 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 82120 | +8 |
| | Flash | 1452289 | 1452305 | 1453005 | +700 |
| | OTA-BIN | 1458880 | 1458896 | 1459616 | +720 |

Die OTA-Partition umfasst 1835008 Byte. Nach Abzug der BIN bleiben für
EnvNode 141744 und für Tester 375392 Byte. Die Buildwerte erlauben keine
Aussage zum freien Heap oder zur Stackreserve im laufenden Gerät.

- Die [PortMap-Tests](../firmware/test/test_board_port_map/test_main.cpp)
  prüfen unter anderem alle 65536 Kombinationen von Pin- und Fähigkeitsbyte,
  alle neun generierten Profile, fremde Ziele, alte Versionen, leere EEPROMs,
  unterbrochene Schreibvorgänge und unbekannte Profilfamilien.
- Der [Webtest](../firmware/test/test_provisioning_web/test_main.cpp) verbindet
  leeren Speicher, Formular, Snapshot, Bestätigung und erneute Bootentscheidung.
  Ohne Bestätigung werden null Bytes geschrieben.
- Sechs Browser-Skripte, GPIO-, Ziel-, Prozessor- und Exporttests sowie die
  PCNT-, DMA- und Timer-Prüfungen laufen aus dem Verzeichnis firmware.
  GPIO- und NC-Matrix stimmen abzüglich der SCT-Markierung mit der Basis überein.
  Die PCNT-Spur mit 1026 Ereignissen und alle Classic-SCT-Routen sind unverändert.
  Die ADC-Tabellen wurden am Host mit den SDK-Daten verglichen.
  Ein zusätzlicher Hosttest prüft den Erhalt der Konfiguration ohne Treiber.
- 85 von 90 Generatorausgaben stimmen mit dem Arbeitsbaum überein. Ausgenommen
  sind dieselben fünf bekannten Tester-v1-Abweichungen wie vor dem Umbau.
  Die neuen Dateien im lokalen Hardwarekatalog wurden nicht veröffentlicht.
- Für beide lokalen BIN-Dateien wurden beide Wechselrichtungen, alle kürzeren
  Header und je 65535 abweichende Chip- und Zielkennungen am Host geprüft.
  Die nativen Uploadtests prüfen auch null übernommene Bytes bei Ablehnung.

Kein S3-Firmwarebuild, kein Flashen und kein Release. Die physische Abnahme
von WLAN, EEPROM, SCT und OTA sowie die Heapmessung bleiben offen.
