<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B-Abschluss 3.2 – Eingebaute Boardprofile bei Onlinezugriff erhalten

Der öffentliche [Profilkatalog](https://docs.envnode.de/assets/hardware/v1/provisioning-catalog.cbor)
entsprach beim Test am 19.12.2026 bytegenau dem Stand `054989f`.
Sein Weather-0.4-Eintrag hat eine PortMap v1. Der Browser ersetzte damit
beim Laden die lokale v3. Die Firmware wies das Onlineprofil vor dem
EEPROM-Schreiben mit `InvalidProfileData` zurück.

Der [Dialogtest](../firmware/test/browser/provisioning_dialog_test.cjs) verwendet
eine Kopie dieses Katalogs. Vor der Korrektur wechselte der ausgewählte
Schlüssel von `board:1:0.4` auf das Onlineprofil. Jetzt bleiben der Schlüssel
und der lokale Schreibweg `/hardware/board-identity/write` erhalten.
Zusätzliche Online-Boardprofile ab Mindestversion 0.10.0 bleiben verfügbar.
Das genaue Format prüft die Firmware beim Upload. Das Verfahren für Module
und die veröffentlichten Dateien bleiben unverändert.

## Classic-Builds

Verglichen mit den unmittelbar vorherigen Abschlussimages von B-Abschluss 3.1.
Beide Stände tragen die Kennung `+689.g983b306.dirty`. Alle Größen in Byte.

| Produkt | UTC am 19.12.2026 | Statisches RAM | Flash | Δ Flash | OTA-BIN | Δ BIN |
|---|---|---:|---:|---:|---:|---:|
| EnvNode 0.10.0 | 16:42:43 | 106288 | 1687197 | +304 | 1693808 | +304 |
| Tester 0.21.0 | 16:43:18 | 82120 | 1453557 | +288 | 1460160 | +288 |

Das statische RAM blieb unverändert. Beide BIN-Dateien enthalten bytegenau
den korrigierten Dialog. Die OTA-Prüfungen in beiden Richtungen bestanden.
Kein S3-Firmwarebuild, kein Flashen und kein Release. Die physische
Provisionierung auf dem Weather-Board bleibt zu prüfen.

Alle 823 nativen Testfälle, sechs Browser-Skripte, 58 Python-Unittests und
die PCNT-, DMA- und Timer-Prüfungen bestanden.
