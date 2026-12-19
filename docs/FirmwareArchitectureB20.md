<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B20 – GPIO-Reservierungen des Classic-Hardwareziels

Ausgangspunkt ist B19 (`5a11a17`). Die [Plattform](../firmware/lib/EnvNodePlatform/include/GpioCapabilities.h)
beschreibt die Fähigkeiten des Prozessors. Das [Hardwareziel](../firmware/include/TargetGpio.h)
zieht von den physisch vorhandenen GPIOs die folgenden Reservierungen ab.
Das Boardprofil weist den verbleibenden Pins ihre konkreten Rollen zu.

| GPIO | Grund | Einordnung |
|---|---|---|
| 1, 3 | UART0 TX/RX | EnvNode hält die serielle Schnittstelle frei. |
| 6–11 | SPI-Flash | Die sechs Leitungen D0–D3, CMD und CLK dienen dem Speicherzugriff. |
| 37, 38 | Nicht herausgeführt | Auf den beiden 19-poligen Stiftleisten fehlen diese Chip-Eingänge. |

Das Ziel entspricht dem [38-poligen DevKitC](site/mainboards/flex-duo/assembly.md)
mit [WROOM-Pinout laut Espressif, J2 und J3](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html).
GPIO16 und 17 bleiben verfügbar. Für WROVER wären diese beiden Pins intern
belegt. Die Zuordnung beschreibt die bestehende EnvNode-Konfiguration.
Sie belegt keine historische Entscheidung für jede einzelne Sperre.

[PlatformIO](../firmware/platformio.ini) wählt `ENVNODE_TARGET_CLASSIC_DEVKITC`
für EnvNode und seine nativen Tests einschließlich der alternativen I²C-Belegung.
Ein fehlendes Ziel löst einen Compilerfehler aus. Die Identitätsbusprüfung
und die Prüfung von EEPROM-PortMaps nutzen dieselbe Zielfreigabe. Der
[Generator](../firmware/scripts/gpio_platforms.py) berechnet die Freigabe mit
austauschbaren Reservierungen. Das Matrixlabel B9 bezeichnet weiter die
Vergleichsbasis. Es gibt keine zweite manuell gepflegte Positivliste im Produktivcode.

GPIO20 fehlt bereits auf Prozessorebene. GPIO0, 2, 12 und 15 bleiben auf
Zielebene zulässig. Die NC-Prüfung der einzelnen Platinen bleibt unabhängig.
Die effektiven 24 Eingänge, 20 Ausgänge, 20 Pull-ups und sechs Analogpins
sind unverändert. Es gibt keine Änderung an Profilen oder EEPROM-Daten.

## Vergleich von Firmware und Generator

Aus `firmware/` ersetzt diese Compilerprobe die frühere Probe aus B17.
Sie prüft die vier Fähigkeiten und die Freigabe für alle 256 Werte sowie
die drei Reservierungsmasken.

```sh
python3 -B - <<'PY'
from scripts.gpio_platforms import CLASSIC as c
import subprocess
src = ['#include "TargetGpio.h"', 'using namespace EnvNode;']
for fn, pins in [('supportsDigitalInput', c.inputs), ('supportsDigitalOutput', c.outputs),
                 ('supportsInternalPullup', c.pullups), ('supportsAnalogInput', c.analog),
                 ('isTargetGpioAllowed', c.allowed)]:
    for pin in range(256):
        src.append(f'static_assert({fn}({pin}) == {int(pin in pins)}, "{fn} {pin}");')
for name, pins in [('Uart0', c.target.uart0), ('SpiFlash', c.target.spi_flash),
                   ('NotExposed', c.target.not_exposed)]:
    mask = sum(1 << pin for pin in pins)
    src.append(f'static_assert(TargetGpio::{name} == {mask}ULL, "{name}");')
subprocess.run(['c++', '-std=c++11', '-Iinclude', '-Ilib/EnvNodePlatform/include',
                '-DENVNODE_TARGET_CLASSIC_DEVKITC', '-x', 'c++', '-fsyntax-only', '-'],
               input='\n'.join(src), text=True, check=True)
PY
```

## Regression

Die 1.280 Vergleiche und alle drei Maskenprüfungen bestanden. Die Pinwerte,
GPIO- und NC-Matrizen sowie die Ergebnisse der sechs Browser-Skripte sind
bytegleich zur Baseline. Mit SDA 21 akzeptierte die Compilerprobe SCL 22.
Die Testwerte 1, 3, 6, 11, 37 und 38 wurden abgelehnt.

Die Python-Tests stiegen von 30 auf 31 bestandene Fälle. Beim simulierten
Wechsel des Pinouts werden 37 und 38 bei unveränderten Chipfähigkeiten
verfügbar. DMA-Fehlerinjektion sowie Slot- und NC-Prüfung für neun Profile
bestanden in beiden Läufen. Die 89 Generatorausgaben entsprechen weiterhin
den SHA-256-Werten aus B15. Unter `docs/site/assets/testboard/v1` bestehen
die fünf bekannten Abweichungen fort.

Die nativen Tests (`native`, `testboard_native`, `native_identity_alt`)
bestanden vor B20 alle 815 und danach alle 816 Testausführungen. Der neue
Test prüft die Reservierungen unabhängig von den Chipfähigkeiten. Alle
65.536 Kombinationen aus Pin und Fähigkeitsbyte entsprechen im PortMap-Test
weiterhin dem bisherigen Classic-Verhalten.

## Speichervergleich der beiden erfolgreichen Classic-Builds in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683589 | 1683549 | −40 |
| | OTA-Datei | 1690176 | 1690144 | −32 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

Keine Laufzeit-Heapmessung, kein S3-Build, kein Flashen und kein Release.
