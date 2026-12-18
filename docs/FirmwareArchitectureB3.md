<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B3 – Gerätekennung auf ESP32 Classic

Die Baseline ist der B2-Commit `688dd9a`. Die neue Funktion
[`deviceMac48()`](../firmware/lib/EnvNodePlatform/include/DeviceIdentity.h)
liefert die unteren 48 Bit von `ESP.getEfuseMac()` in der bisherigen numerischen
Reihenfolge. Home Assistant Discovery und UDP-Logging formatieren diesen Wert
weiterhin selbst mit `%012llx`. Der Quelltextvergleich bestätigt, dass die
Erzeugung der zufälligen UDP-Boot-ID mit `esp_fill_random` unverändert blieb.

## Speichervergleich

Alle Angaben in Byte. Beide Läufe verwendeten espressif32 7.0.1, Board esp32dev
und dasselbe Partitionslayout. Die lokalen Build-Protokolle im Firmware-Verzeichnis
führten in beiden Läufen zur Build-Kennung mit dem Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline | B3 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683569 | 1683569 | 0 |
| EnvNode | OTA-Datei | 1690160 | 1690160 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

Die OTA-Dateien wurden separat gemessen. Gleiche Größen belegen keine
Binäridentität. Laufzeit-Heap und reale Geräte wurden nicht geprüft.

## Prüfung der Kennungen

Der native Arduino-Mock liefert jetzt `0xFACE001122334455`. Der neue Test in
`test_system_info` erwartet `0x001122334455`. Damit wird das Entfernen der
oberen Bits geprüft. Die bestehenden Discovery-Tests erwarten weiterhin
Kennungen mit dem Präfix `weatherstation_001122334455`.

Die native UDP-Suite verwendet eine vorgegebene Kennung. Ergänzend wurde die
originale `snprintf`-Zeile aus `NetworkLoggingService.cpp` vor und nach B3
in einem separaten C++11-Hosttest mit simuliertem eFuse-Zugriff und einem
13-Byte-Zielpuffer ausgeführt. Alle vier Ergebnisse stimmten in beiden Läufen.

| eFuse-Testwert | UDP-Gerätekennung |
| --- | --- |
| `0xFACE001122334455` | `001122334455` |
| `0x1234ABCDEF123456` | `abcdef123456` |
| `0xFFFF000000000000` | `000000000000` |
| `0xFFFFFFFFFFFFFFFF` | `ffffffffffff` |

## Regressionstests

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) wurden vor und
nach dem Umbau ausgeführt. Der zusätzliche UDP-Hosttest war eine einmalige
Prüfung außerhalb der PlatformIO-Suiten.

| Prüfung | Baseline | B3 |
| --- | ---: | ---: |
| EnvNode native | 677/677 | 678/678 |
| Tester native | 119/119 | 119/119 |
| Native Suiten | 69/69 | 69/69 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |

Es gab keinen Flashvorgang und kein Release.
