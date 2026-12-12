# Mainboards und Versorgung

| Baustein | Einordnung | Dokumentierter Stand |
| --- | --- | --- |
| [EnvNode Mini](mini/index.md) | Kompaktes Mainboard mit zwei Modulslots | PCB 0.10.0; Reset, TP1 und steckbare Pull-ups |
| [EnvNode Weather / Weatherstation](weatherstation/index.md) | Mainboard mit einem Modulslot und zusätzlichen direkten Anschlüssen | PCB 0.4; Reset, TP1 und steckbare Pull-ups |
| [ORing Power](oring-power/index.md) | Aufgelöteter Versorgungsbaustein für Mainboards | Bestückung 0.1.2; C2 mit 47 µF |

Die Produktseiten enthalten Anschlüsse, Versorgung, Bestückung und erste Inbetriebnahme
sowie die zugehörigen PDF-Anleitungen. Revisionsangaben beziehen sich auf die
vorhandenen Unterlagen; gleiche sie mit deiner eingesetzten Platine ab.

## Vorgemerkt für kommende Mainboard-Subrevisionen

- Diodenrichtung im Bestückungsdruck eindeutig markieren, möglichst mit
  sichtbarer Kathodenmarkierung neben dem bestückten Bauteil. Die Markierung
  mit Schaltplan und Footprint abgleichen.
- TP1 als verpolungsgeschützten JST-PH-Anschluss ausführen und einen passenden
  Pigtail für den DevKit-Adapter vorsehen. Pinbelegung an beiden Enden
  dokumentieren und beim ersten Aufbau prüfen.

Beide Punkte sind unkritische Verbesserungen für die jeweils aktuellen
Mainboards.

## Testhardware

- [Test-Controller 0.1](../test-provisioning/hardware/test-controller/index.md)
- [Input-Adapter 0.1](../test-provisioning/hardware/input-adapter/index.md)
- [Modul-Adapter 0.1](../test-provisioning/hardware/module-adapter/index.md)

Die drei Testboards bilden gemeinsam den passiven Tester; die reale Test-Firmware und Schaltschwellen sind separat zu validieren.

[Alte Revisionen](../guides/old-revisions.md) · [Dokumentationsstand](../guides/status.md)
