<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B19 – GPIO20 aus der Classic-Pinmaske entfernen

Ausgangspunkt ist B17 (`4a2d39b`). B18 war eine reine Analyse.
Die [GPIO-Übersicht von Espressif](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html)
führt für den ESP32 Classic 34 physische GPIOs auf. GPIO20 fehlt in dieser
Liste. Im installierten SDK schließt `SOC_GPIO_VALID_GPIO_MASK` nur die
Nummern 24 und 28 bis 31 innerhalb von 0 bis 39 aus. Dadurch war Bit 20
auch in der Ausgangsmaske gesetzt.

[GpioCapabilities.h](../firmware/lib/EnvNodePlatform/include/GpioCapabilities.h)
entfernt Bit 20 beim ESP32 Classic und im nativen Classic-Modell aus der
Eingangsmaske. Die Ausgangsmaske ist auf vorhandene Pins beschränkt.
Der interne Pull-up folgt auf Classic weiterhin der Ausgangsmaske.
Der [Generator](../firmware/scripts/gpio_platforms.py) verwendet dieselbe
korrigierte Pinmenge. Die getrennte B9-Freigabeliste bleibt unverändert.

## Vergleich aller 256 Pinwerte

| Fähigkeit | Technisch vorher | Technisch nachher | Nach B9 vorher / nachher |
|---|---:|---:|---:|
| Digitaleingang | 35 | 34 | 24 / 24 |
| Digitalausgang | 29 | 28 | 20 / 20 |
| Interner Pull-up | 29 | 28 | 20 / 20 |
| Analogbereich der PortMap | 8 | 8 | 6 / 6 |

Der Vergleich vor und nach B19 zeigt ausschließlich bei GPIO20 abweichende
technische Fähigkeiten. Die GPIO- und NC-Matrizen verlieren jeweils die
Zeile für GPIO20. Alle übrigen Zeilen bleiben bytegleich. Die wirksamen
Freigaben vor der Boardbelegung sind für jeden Pin unverändert.

## Regression

Die [Compilerprobe aus B17](FirmwareArchitectureB17.md) bestätigte vor und
nach B19 alle 1.280 Vergleiche zwischen nativer C++-Plattform und Generator.
Die Python-Tests stiegen von 29 auf 30. Der neue Test erlaubt GPIO20
probeweise in der Freigabeliste und prüft die Ablehnung durch die technische
Maske. Sechs Browser-Skripte, DMA-Fehlerinjektion und die Slot- und NC-Prüfung
aller neun Profile bestanden in beiden Läufen. Alle 89 Generatorausgaben
stimmen mit den Prüfsummen aus B15 überein. Die fünf bekannten Abweichungen
unter `docs/site/assets/testboard/v1` bestehen weiterhin.

Beide Läufe bestanden alle 815 Testausführungen mit `native`,
`testboard_native` und `native_identity_alt`, einschließlich aller 65.536
Kombinationen im PortMap-Test aus B17. Beide Builds (`esp32dev` und
`testboard`) waren jeweils erfolgreich.

## Speichervergleich in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683585 | 1683589 | +4 |
| | OTA-Datei | 1690176 | 1690176 | 0 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

Keine Laufzeit-Heapmessung, kein Flashen und kein Release.
