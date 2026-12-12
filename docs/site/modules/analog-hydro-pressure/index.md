# AnalogHydroPressure

AnalogHydroPressure verbindet eine 4–20-mA-Drucksonde mit einem ADS1115 und stellt
über einen lokalen Boost-Wandler die Sondenversorgung bereit. Damit lassen sich
Druck und – mit passender Sonde und Umrechnung – Füllstand erfassen.

## Was möchtest du tun?

| Dein Ausgangspunkt | Hier geht es weiter |
| --- | --- |
| Modul selbst aufbauen oder elektrisch prüfen | [Bring-up Rev. 0.8](revisions/0.8.md) |
| Bus, Adresse oder Sondenanschluss nachsehen | [Anschlüsse und Konfiguration Rev. 0.8](revisions/0.8.md#2-modul-und-adc-am-mainboard-in-betrieb-nehmen) |
| Rev. 0.8 in EnvNode einrichten | [ADS1115, Füllstand und lokale Kalibrierung](../../firmware/derived-measurements.md#zisternenvolumen-und-fullstand) |
| Eine andere Messaufgabe umsetzen | [Unterstützte Sensoren auswählen](../../applications/measurements.md) |

## Firmwareunterstützung

Für Rev. 0.8 wählst du im ADS1115-Sensorplatz den Bus und die Adresse passend
zur Jumperstellung. Das Modulprofil des belegten Steckplatzes legt AIN0 fest.
In einem zweiten Sensorplatz berechnet **Zisternenvolumen (berechnet)** aus
der gemessenen Spannung das Volumen in Litern und den Füllstand in Prozent.
Die vier Kalibrierwerte werden lokal auf EnvNode gespeichert. Der lokale
Hysterese-Controller kann das Volumen in Litern als Eingang verwenden.

[Kompatibilität und Firmwarezuordnung](../../compatibility.md) · [Alte Revisionen](old-revisions.md)
