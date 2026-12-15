# ORing Power

**Aktuelle Revision** · [Aufbau und Prüfung 0.3](bringup-0.3.md) · ENK-00061 · ENP-00207

## Frühere Revisionen

Das Versorgungsmodul wird auf das Mainboard gelötet. Prüfe zuerst die Revision
am Aufdruck und die Ausführung von J3.

| Revision | Versorgung und Anschlüsse | Anleitung |
| --- | --- | --- |
| 0.2 · ENK-00058 · ENP-00204 | J1 als einziger externer 5-V-Eingang, J3 und J2 als Ausgangsbrücken | [Aufbau und Prüfung 0.2](bringup-0.2.md) |
| 0.1.2 | J1 und USB-C an J3 liegen parallel | [Aufbau und Prüfung 0.1.2](assembly.md) |

[Anleitung 0.2 als PDF](../../assets/downloads/ORing_Power_Rev0.2_Anleitung.pdf){ .md-button }

## Montage und Prüfung

Die praktische Verifikation von Revision 0.2 steht aus. Prüfe das Einzelmodul
vor dem Einlöten. J3 trennt den 5-V-Ausgang, J2 den Ausgang +3V3_SYS.
Beide Brücken nur spannungsfrei umstecken. Die [Prüfanleitung](bringup-0.2.md)
beschreibt die Stellungen für jeden Schritt.

Auf [Flex Duo](../flex-duo/assembly.md) sitzt das Modul an U2, auf
[Sense Uno](../sense-uno/assembly.md) an U1. ORing Power hat kein eigenes
EEPROM-Profil. Wähle im Tester die Revision des Mainboards.

[Frühere Revisionen](old-revisions.md) · [Kompatibilität](../../compatibility.md)
