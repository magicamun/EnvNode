<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B16 – Pinbelegung des Identitätsbusses pro Build-Ziel

Das Board-EEPROM bleibt auf I²C0 an Adresse `0x50`. Beim Einschalten muss
die Firmware SDA und SCL kennen, bevor sie die PortMap lesen kann. Daher
legt das Build-Ziel die beiden Pins fest. Eine abweichende PortMap darf die
bereits verwendeten Leitungen nicht umkonfigurieren.

In [platformio.ini](../firmware/platformio.ini) teilen sich `esp32dev` und
`native` die Einstellungen `ENVNODE_IDENTITY_SDA=21` und
`ENVNODE_IDENTITY_SCL=22` aus `classic_identity`. Die serielle Diagnose
erbt diese Werte von `esp32dev`. Ein neues Ziel muss beide Pins definieren.

[EnvNodeIdentityI2C](../firmware/include/EnvNodeI2CConfiguration.h) bindet
die Pins an I²C0. Sie müssen verschieden, freigegeben und ausgabefähig sein.
Der [Startcode](../firmware/src/EnvNodeFirmware.cpp) und die
[PortMap-Prüfung](../firmware/src/BoardProfile.cpp) verwenden dieselbe
Konfiguration. Die Reihenfolge der Busse in der PortMap ist beliebig.
Profile, EEPROM-Format und Tester bleiben unverändert.

## Regression gegen 3e9a518

Aus dem Verzeichnis `firmware/` lassen sich die Tests und Builds wiederholen.

```sh
pio test -e native -e testboard_native
pio test -e native_identity_alt
pio run -e esp32dev -e testboard
```

[Zwei Tests](../firmware/test/test_identity_i2c/test_main.cpp) prüfen den
simulierten EEPROM-Zugriff und die PortMap. Das zusätzliche native Testziel
verwendet GPIO 16/17 ausschließlich als synthetisches Beispiel. Es prüft
auch einen an zweiter Stelle gelisteten I²C0, vertauschte Pins, die richtigen
Pins am falschen Bus und fehlenden I²C0. Es legt keine S3-Belegung fest.

Separate Compilerproben mit SDA 21 akzeptierten SCL 22. Die statischen
Prüfungen wiesen SCL 21 (identisch), 34 (nur Eingang), 6 (gesperrt)
und 24 (ungültig) zurück.

Vor und nach B16 bestanden die 29 Python-Tests, sechs Browser-Skripte,
DMA-Fehlerinjektion sowie Slot- und NC-Prüfung für neun Profile.
Alle 89 Generatorausgaben entsprechen den SHA-256-Werten aus B15.
Die fünf bekannten Abweichungen unter `docs/site/assets/testboard/v1`
bestehen weiter.

Die Baseline bestand 810 von 810 nativen Tests. Nach dem Umbau bestanden
812 von 812 Tests auf den regulären Zielen sowie beide Wiederholungen mit
GPIO 16/17. Beide Firmware-Builds waren vor und nach B16 erfolgreich.

## Speichervergleich in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683573 | 1683573 | 0 |
| | OTA-Datei | 1690160 | 1690160 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

Keine Messung des Laufzeit-Heaps, kein Flashen und kein Release.
