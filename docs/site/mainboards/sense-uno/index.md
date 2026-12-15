# EnvNode Sense Uno

**Aktuelle Revision** · [Aufbau und Prüfung 0.6](assembly-0.6.md) · ENK-00062 · ENP-00208

## Frühere Revisionen

Sense Uno verbindet ein ESP32-DevKitC mit einem Modulslot, acht I²C-Anschlüssen,
vier Analogeingängen und sechs GPIO-Anschlüssen. Die Vorgänger bis Revision 0.4
tragen den Namen **Weatherstation**.

![Sense Uno 0.5, Vorderseite](../../assets/product-boards/sense-uno-0.5/3d-assembled-front.png){ .hero-board-view }

[Aufbau und Prüfung 0.5 als PDF](../../assets/downloads/EnvNode_Sense_Uno_Rev0.5_Anleitung.pdf){ .md-button }

## Welche Platine liegt vor dir?

| Platine | Erkennungsmerkmal an TP1 | Anleitung |
| --- | --- | --- |
| Sense Uno 0.5 | Zweipoliger JST-PH, Raster 2,00 mm | [Aufbau und elektrische Prüfung](assembly.md) |
| Weatherstation 0.4 | Offene Stiftleiste, Raster 2,54 mm | [Aufbau und elektrische Prüfung 0.4](../weatherstation/assembly.md) |
| Weatherstation bis 0.3.0 | Revisionsaufdruck prüfen | [Frühere Revisionen](../weatherstation/old-revisions.md) |

Prüfe vor der Bestückung den Revisionsaufdruck. Bei Sense Uno 0.5 passen die
Stecker für Reset und Testreferenzen mechanisch an beide Anschlüsse.
[TP1 und RST1 unterscheiden](assembly.md#tp1-referenzen-fur-den-testadapter).

## Nächste Schritte

- [Änderungen und Prüfstand für Revision 0.5](revisions/0.5.md)
- [Schnittstellen und Pinbelegung](assembly.md#4-anschluss-und-adressbelegung)
- [Kompatibilität und Mindestfirmware](../../compatibility.md)
- [Sensoren für eine Messaufgabe auswählen](../../applications/measurements.md)

Das Anwendungsbeispiel [WeatherStation einrichten](../../firmware/example-weatherstation.md)
beschreibt den Aufbau mit Weatherstation 0.4. Seine Profilangaben gelten für diese Revision.
