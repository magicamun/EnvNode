<!-- SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0. See ../LICENSE. -->

# B17 – Analoge Eingänge und interne Pull-ups auf Classic

Ausgangspunkt ist B16 (`ed50fd0`). Die [PortMap-Prüfung](../firmware/src/BoardProfile.cpp)
fragt für digitale Ausgänge, interne Pull-ups und analoge Eingänge jeweils
die angeforderte Fähigkeit ab. Die [Plattform](../firmware/lib/EnvNodePlatform/include/GpioCapabilities.h)
legt die Classic-Regeln fest.

| Abfrage | Classic-Regel |
|---|---|
| `supportsAnalogInput` | GPIO 32 bis 39 gemäß bisheriger PortMap-Regel |
| `supportsInternalPullup` | Dieselben Pins wie bei der digitalen Ausgangsmaske |

Der Analogbereich beschreibt die für EnvNode vorgesehene Nutzung. Er ist
keine vollständige ADC-Kanalliste des Chips. Die Plattformfreigabe schließt
37 und 38 weiterhin aus. Damit kommen 32, 33, 34, 35, 36 und 39 für eine
Analogfreigabe im Boardprofil infrage. B17 ändert keine Profile oder EEPROM-Daten.

## Regression

Der [native PortMap-Test](../firmware/test/test_board_port_map/test_main.cpp)
vergleicht alle 256 Pinwerte und alle 256 Fähigkeitsbytes mit der bisherigen
Entscheidung. Die Testbelegung reserviert I²C0 auf 21/22 und enthält keine
Slotbelegung. Der separate Plattformtest prüft die Fähigkeiten vor der
Boardfreigabe.

Für den direkten Vergleich mit dem Generator lässt sich aus `firmware/`
folgende Compilerprobe ausführen. Alle 1.280 Vergleiche waren erfolgreich.

```sh
python3 -B - <<'PY'
from scripts.gpio_platforms import CLASSIC
import subprocess
src = ['#include "GpioCapabilities.h"', '#include "GpioRestrictions.h"', 'using namespace EnvNode;']
for fn, pins in [('supportsDigitalInput', CLASSIC.inputs),
                 ('supportsDigitalOutput', CLASSIC.outputs),
                 ('supportsAnalogInput', CLASSIC.analog),
                 ('supportsInternalPullup', CLASSIC.pullups),
                 ('isPlatformGpioAllowed', CLASSIC.allowed)]:
    for pin in range(256):
        src.append(f'static_assert({fn}({pin}) == {int(pin in pins)}, "{fn} {pin}");')
subprocess.run(['c++', '-std=c++11', '-Ilib/EnvNodePlatform/include', '-x', 'c++', '-fsyntax-only', '-'],
               input='\n'.join(src), text=True, check=True)
PY
```

Vor und nach B17 bestanden 29 Python-Tests, sechs Browser-Skripte, die
DMA-Fehlerinjektion und die Slot- und NC-Prüfung aller neun Profile.
Die 89 Generatorausgaben entsprechen weiterhin den SHA-256-Werten aus B15.
Die fünf bekannten Abweichungen unter `docs/site/assets/testboard/v1` bleiben bestehen.

Die nativen Läufe mit `native`, `testboard_native` und `native_identity_alt`
bestanden vor B17 alle 814 und danach alle 815 Testausführungen. Der neue
Test bestätigte die Gleichheit für alle 65.536 Kombinationen. Beide Builds
(`esp32dev`, `testboard`) waren jeweils erfolgreich.

## Speichervergleich in Byte

| Ziel | Messwert | Vorher | Nachher | Differenz |
|---|---|---:|---:|---:|
| EnvNode 0.10.0 | RAM statisch | 106288 | 106288 | 0 |
| | Flash | 1683573 | 1683585 | +12 |
| | OTA-Datei | 1690160 | 1690176 | +16 |
| Tester 0.21.0 | RAM statisch | 82112 | 82112 | 0 |
| | Flash | 1451549 | 1451549 | 0 |
| | OTA-Datei | 1458144 | 1458144 | 0 |

Die Flash-Belegung von EnvNode bleibt gerundet bei 91,7 Prozent.
Keine Messung des Laufzeit-Heaps, kein Flashen und kein Release.
