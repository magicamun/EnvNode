<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B6 – Zufallsbytes für Instanz-UUID und UDP-Boot-ID

Ausgangspunkt ist der B5-Commit `14ff726`.
[RandomBytes.h](../firmware/lib/EnvNodePlatform/include/RandomBytes.h)
kapselt `esp_fill_random` auf dem ESP32 und `std::random_device` im nativen
Build. Bei einer Länge von null kehrt `fillRandomBytes` sofort zurück.
EnvNodeIdentity deklariert die Abhängigkeit von EnvNodePlatform.

`InstanceUuid::generate` fordert 16 Byte an und setzt anschließend wie bisher
die Versions- und Variantenbits. `beginNetworkLogging` formatiert 16 unveränderte
Zufallsbytes als 32 kleine Hexadezimalzeichen. Die Änderungen führen keine
neuen Flash- oder NVS-Schreibzugriffe ein.

## Speichervergleich

Alle Angaben in Byte. Beide Läufe verwendeten espressif32 7.0.1, Board
esp32dev und dasselbe Partitionslayout. Lokale Protokolle im Firmware-Verzeichnis
führten in beiden Läufen zur Build-Kennung mit dem Zusatz `.dirty`.

| Anwendung | Messgröße | Baseline 14ff726 | B6 | Differenz |
| --- | --- | ---: | ---: | ---: |
| EnvNode 0.10.0 mit SCT-DMA | Statisches RAM | 106288 | 106288 | 0 |
| EnvNode | Flash laut PlatformIO | 1683585 | 1683585 | 0 |
| EnvNode | OTA-Datei | 1690176 | 1690176 | 0 |
| Tester 0.21.0 | Statisches RAM | 82112 | 82112 | 0 |
| Tester | Flash laut PlatformIO | 1451565 | 1451565 | 0 |
| Tester | OTA-Datei | 1458160 | 1458160 | 0 |

Die aktuellen EnvNode-Werte für Flash und OTA-Datei lagen bereits vor B6
jeweils 16 Byte über den im B5-Protokoll festgehaltenen Werten. Die Tabelle
vergleicht die beiden aktuellen Läufe. Der Laufzeit-Heap wurde nicht gemessen.

## Regressionstests

Die [Build- und Testbefehle aus B1](FirmwareArchitectureB1.md) wurden vor und
nach B6 ausgeführt. Zwei neue Fälle in `test_system_info` prüfen die
Puffergrenzen für 0, 1, 3, 16 und 33 Byte sowie die Versions- und Variantenbits
einer erzeugten UUID.

Ergänzende einmalige C++11-Hosttests mit simulierten Zufallsquellen prüften
die folgenden Eigenschaften.

- Vor und nach B6 lief die originale UUID-Implementierung zusammen mit dem
  extrahierten Boot-ID-Abschnitt aus `NetworkLoggingService.cpp`. Beide forderten
  jeweils genau 16 Byte an. Für die Eingabe `00112233445566778899aabbccddeeff`
  entstand die UUID `00112233-4455-4677-8899-aabbccddeeff`. Die Boot-ID entsprach
  der Eingabe in Hexadezimaldarstellung.
- Nach B6 wurden für den ESP32- und den nativen Codepfad alle Längen von 0 bis
  33 Byte mit bekannten Ausgabebytes geprüft. In allen 68 Fällen stimmten
  Pufferinhalt und unveränderte Randbereiche.

Die Tests prüfen die Verarbeitung der Bytes. Die Qualität der Hardware-Zufallsquelle
wurde nicht gemessen.

| Prüfung | Baseline | B6 |
| --- | ---: | ---: |
| EnvNode native einschließlich Provisionierung und UDP | 682/682 | 684/684 |
| Tester native einschließlich Provisionierung | 119/119 | 119/119 |
| Native Suiten | 69/69 | 69/69 |
| Browser-Skripte | 6/6 | 6/6 |
| SCT-DMA-Fehlersimulation | bestanden | bestanden |
| Classic-Builds | 2/2 | 2/2 |

Es gab keinen Flashvorgang und kein Release.
