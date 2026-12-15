# Mainboards und Versorgung

| Baustein | Einordnung | Dokumentierter Stand |
| --- | --- | --- |
| [EnvNode Flex Duo](flex-duo/index.md) | Kompaktes Mainboard mit zwei Modulslots | [Aufbau und Prüfung 0.12.0](flex-duo/assembly-0.12.0.md) |
| [EnvNode Sense Uno S3](sense-uno-s3/assembly.md) | ESP32-S3 mit einem Modulslot | PCB 0.1 |
| [EnvNode Sense Uno](sense-uno/index.md) | Mainboard mit einem Modulslot und zusätzlichen direkten Anschlüssen | [Aufbau und Prüfung 0.6](sense-uno/assembly-0.6.md) |
| [ORing Power](oring-power/index.md) | Aufgelöteter Versorgungsbaustein für Mainboards | [Aufbau und Prüfung 0.3](oring-power/bringup-0.3.md) |

Die Produktseiten enthalten Anschlüsse, Versorgung, Bestückung und erste Inbetriebnahme
sowie die zugehörigen PDF-Anleitungen. Revisionsangaben beziehen sich auf die
vorhandenen Unterlagen; gleiche sie mit deiner eingesetzten Platine ab.

## Platinen und Profile zuordnen

| Bausatz | Leerplatine | Aktuelle Anleitung | Vorgänger |
| --- | --- | --- | --- |
| ENK-00060 | ENP-00205 | [Flex Duo 0.11.0](flex-duo/assembly.md) | [Mini 0.10.0](mini/assembly.md) |
| ENK-00059 | ENP-00206 | [Sense Uno 0.5](sense-uno/assembly.md) | [Weatherstation 0.4](weatherstation/assembly.md) |
| ENK-00058 | ENP-00204 | [ORing Power Classic 0.2](oring-power/bringup-0.2.md) | [ORing Power 0.1.2](oring-power/assembly.md) |

Die neuen Mainboards haben an TP1 einen zweipoligen JST-PH. Die Messleitung
passt auch an RST1. Kontrolliere den Aufdruck vor dem Anschließen.
Die [Boardprofile](../firmware/provisioning.md) für EnvNode 0.9.0 und Tester
0.18.0 sind vorbereitet. Die Abnahme aller drei Baugruppen steht noch aus.

## Testhardware

- [Test-Controller 0.2](../test-provisioning/hardware/test-controller/index.md)
- [ESP32 DevKitC Adapter 0.3](../test-provisioning/hardware/input-adapter/index.md)
- [Modul-Adapter 0.2](../test-provisioning/hardware/module-adapter/index.md)

[Anschlussprüfung](../test-provisioning/operation/board-pruefung.md) · [Frühere Revisionen](../guides/old-revisions.md) · [Dokumentationsstand](../guides/status.md)
