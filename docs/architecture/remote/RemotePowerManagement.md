# Energie und Batterie · R0.16–17

[Architektur](RemoteArchitecture.md) · [Hardware](RemoteHardware.md)

## Zielschaltung

Zwei gleichartige AA-Zellen in Reihe. Unterstützte Zielprofile sind `AA_ALKALINE`, `AA_NIMH` und `AA_LIION_1V5` (geregelter 1,5-V-Ausgang). Akkus ausschließlich extern laden. Ungeregelte 3,6/3,7-V-Zellen sind ausgeschlossen. Für geregelte Akkus die Reihenschaltung je Modell qualifizieren und mit abruptem Abschalten ohne Vorwarnung rechnen. Siehe [H1-Entwurf und Prüfplan](../../../hardware/kicad/MainBoards/RemoteNode/H1-Energie.md).

Kein Ladepfad im Gerät. Das Gateway konfiguriert das Batterieprofil. Spannung allein identifiziert die Chemie nicht zuverlässig. Ein LTC3530EMS regelt im H1-Schaltplan auf 3,3 V und beherrscht Aufwärts- und Abwärtsbetrieb. USB erhält Vorrang über eine automatische Umschaltung mit Rückstromsperre. Weiterbetrieb bei USB-Ausfall ist ein möglicher Nebeneffekt, keine garantierte USV-Funktion.

H1 führt VDDUSB ausschließlich vom USB-Regler zu U1.36. PVM1 bleibt Kandidat für die Anwesenheitserkennung. USB_SEL an PC13 meldet die Auswahl des Multiplexers. Beide Signale am Prototyp prüfen. Ein Spannungsindikator belegt weder eine Datenverbindung noch eine gültige Serviceanforderung. Verhalten im Schlaf, bei Unterspannung und beim Umstecken messen. Alternativ einen geeigneten VBUS-Eingang prüfen.

## Betrieb

| Zustand | Verhalten |
| --- | --- |
| BATTERY | Zwischen Messungen schlafen, Sensorversorgung soweit möglich abschalten |
| EXTERNAL | Konfigurierbares Schlafverhalten, auch am USB-Netzteil |
| PAIRING | Befristete Empfangsbereitschaft nach lokaler Freigabe |
| SERVICE | Nur auf Anforderung wach bleiben, Messungen und Funk soweit möglich fortführen |

Versorgungsart und temporären Betriebsmodus getrennt halten. Nach Ende des Servicefensters oder Wegfall von USB zur passenden Energiepolitik zurückkehren. Der Classic-Adapter kann die Versorgung für Tests simulieren.

## Messung und Freigabe

Spannung vor dem Wandler über schaltbaren Messpfad vor und während TX erfassen. Spannungsabfall, Quelle und Warnstatus ans Gateway melden. Schwellen je Chemie einschließlich Hysterese, Schutz vor Tiefentladung und sicherem Wiederanlauf unter Last ermitteln. Eine Prozentanzeige setzt ein validiertes Modell voraus.

Ziel mindestens zwölf Monate. Beispielbudget bei 2.000 mAh in Reihe und 150 µA mittlerem Batteriestrom: 1.314 mAh pro Jahr. Nutzbare Kapazität unter Last, Temperatur, Selbstentladung und Reserve nachweisen. Den Strom am Batterieeingang über vollständige Zyklen einschließlich Regler, EEPROM, Sensoren, RX, TX und Wiederholungen integrieren. MCU-Ruhestrom allein reicht für die Abnahme nicht aus.
