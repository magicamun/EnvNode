<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B30–B33 – OTA-Ziele nach Firmwaretyp und Prozessor prüfen

Die gemeinsame Baseline ist B29 (`8305975`). Beide Classic-Images behalten
ihre Dateinamen und ihre Kennungen. Das Gerät vergleicht die Prozessor-ID
des Images mit der vom SDK für die laufende Firmware vorgegebenen ID.
Erst danach kann eine Bestätigung einen Wechsel des Firmwaretyps erlauben.

| Gewählte Datei | Upload auf Classic |
|---|---|
| Gleicher Typ, ESP32 Classic | Ohne Wechselbestätigung zulässig |
| EnvNode ↔ Tester, ESP32 Classic | Exakte Bestätigung des Zieltyps über `switchTo` erforderlich |
| Andere Prozessor-ID, auch bei gleichem Firmwaretyp | Immer abweisen |
| Erster Block unter 304 Byte, falsches Startbyte oder unbekannte Kennung | Immer abweisen |

Diese Prüfung unterscheidet Prozessor und Firmwaretyp. Sie prüft weder die
Verdrahtung einer Boardrevision noch die Echtheit des Images. Bereits
installierte ältere Firmware erhält die neue Uploadprüfung erst durch ein
Update. Die bestehende SDK-Prüfung beim Abschluss des Uploads bleibt erhalten.

## Schritte und gezielte Prüfungen

### B30 – Kennungen und Bestätigung

[FirmwareTarget.h](../firmware/lib/EnvNodeWebAdmin/include/FirmwareTarget.h)
bündelt die Marker und die Entscheidung für den Upload. Die 16 Byte ab
Offset 288 enthalten weiterhin `EnvNode:Device1` oder `EnvNode:Tester1`
mit abschließendem Nullbyte. Eine C++11-Hostprobe las die gesicherten
Classic-Dateien beider Anwendungen und prüfte den Typwechsel, alle Längen
von 0 bis 303 und ein verändertes Abschlussbyte.

### B31 – Prozessor unabhängig vom Typ

Die [ESP-Image-Spezifikation](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/firmware-image-format.html)
legt die Chip-ID in Byte 4 und 5 des erweiterten Headers ab. Das entspricht
Byte 12 und 13 der Datei, niederwertiges Byte zuerst. Der Build prüft den
Offset gegen `esp_image_header_t`. Die lokale Ziel-ID stammt aus
`CONFIG_IDF_FIRMWARE_CHIP_ID`. Im Classic-Build ist sie 0.

Eine zusätzliche Hostprobe variierte die beiden ID-Bytes in den Headern
beider Baseline-Dateien und beider Abschlussdateien. Alle 65535 von Classic
abweichenden IDs ergaben mit beiden Typbestätigungen `WrongChip`.

### B32 – Browser und Gerät

[FirmwareWebRoutes.cpp](../firmware/lib/EnvNodeWebAdmin/src/FirmwareWebRoutes.cpp)
übergibt die installierte Chip-ID und die Marker an das Uploadskript.
Der Browser sperrt fremde Ziele vor dem Senden. Das Gerät prüft den ersten
Multipart-Datenblock unabhängig vom Browser vor dem ersten `writeChunk`.
Der bestehende Aufruf von `beginUpload` beim Start der Anfrage bleibt erhalten.

Die Tests decken unter anderem die synthetischen IDs 9, 256 und 65535,
ungültige Kennungen, umbenannte Dateien sowie beide Wechselrichtungen ab.
Die Browserprobe wurde zusätzlich mit den vier echten Classic-Headern
aus Baseline und Abschlusslauf wiederholt. Beim ersten gezielten Testlauf
führte ein kombinierter Filter die EnvNode-Suite zusätzlich unter
`testboard_native` aus. Die vier Fehler dieser falschen Zuordnung traten
bei getrenntem Aufruf der vorgesehenen Ziele nicht auf.

### B33 – Lokaler Export

[ota_artifacts.py](../firmware/scripts/ota_artifacts.py) definiert die
exportierenden Umgebungen. [generate_build_info.py](../firmware/scripts/generate_build_info.py)
gleicht die MCU mit der PlatformIO-Boardkonfiguration ab. Vor dem Kopieren
prüft der Export Startbyte, Mindestlänge, Chip-ID und Produktkennung.
Die Classic-Dateinamen bleiben `envnode-0.10.0.bin` und `tester-0.21.0.bin`.
Der Namenszusatz für andere Prozessoren wurde nur mit einem synthetischen
Header getestet. Es gibt kein neues Build- oder Veröffentlichungsziel.

Alle vier Exporttests bestanden. Für beide Anwendungen sind die tatsächlich
exportierten Dateien bytegleich mit ihren jeweiligen PlatformIO-Builds.
Ein synthetischer Header mit falscher ID überschreibt keine Classic-Datei.

## Wiederholbare Tests

Die gezielten Tests aus `firmware/` bestanden mit 13 EnvNode- und acht
Tester-Fällen sowie den Browser- und Exportprüfungen.

```sh
pio test -e native -f test_firmware_web
pio test -e testboard_native -f test_testboard_base
node test/browser/firmware_upload_test.cjs
python3 -B test/tools/test_ota_artifacts.py
```

Vor und nach B30–B33 bestanden alle 817 nativen Testausführungen
(`native`, `native_identity_alt`, `testboard_native`), sechs Browser-Skripte,
31 Python-Profiltests, beide SCT-Hosttests, PCNT-Test, GPIO-Compilerprobe
und Slot- und NC-Prüfungen für neun Profile. Beide GPIO-Matrizen,
ADC-Zuordnungen und der PCNT-Ablauf blieben bytegleich. Die 89
Generatorausgaben entsprechen weiterhin den SHA-256-Werten aus B15.
Die fünf bekannten Abweichungen unter `docs/site/assets/testboard/v1`
bestehen fort. Beide Classic-Builds waren in beiden Läufen erfolgreich.

## Gemeinsamer Speichervergleich in Byte

| Ziel | Messwert | B29 | B33 | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683661 | 1684317 | +656 |
| | OTA-Datei | 1690256 | 1690912 | +656 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1452209 | +660 |
| | OTA-Datei | 1458144 | 1458800 | +656 |

Keine Laufzeit-Heapmessung oder physische OTA-Prüfung. Kein S3-Build,
kein Flashen und kein Release.
