# Sicherheit · R0.6 und R0.20

[Architektur](RemoteArchitecture.md) · [Pairing und Reset](RemoteIdentityAndPairing.md)

**Verbindlich:** Keine Cloud-Abhängigkeit, kein hinterlegter gemeinsamer Werksschlüssel, kein verpflichtender QR-Code oder Einrichtungscode. Eine Seriennummer ist öffentlich. Jedes Gerät hat eine eigene Bindung. Reguläre Nachrichten erfordern Vertraulichkeit, Authentizität und Replay-Schutz in beiden Richtungen, auch nach Stromverlust.

**Vertrauensgrenze:** Taster, zeitlich begrenztes Fenster und Bestätigung zeigen die lokale Absicht. Beim codefreien Erstkontakt ohne unabhängigen Vertrauensanker ist die Identität des Funkgegenübers gegen einen aktiven Angreifer nicht zweifelsfrei belegt. Eine nachfolgende Schlüsselbestätigung allein beseitigt dieses Risiko nicht. Vor Produkteinsatz Restrisiko und optionalen abgesicherten Weg (etwa lokaler USB-Abgleich) bewerten. Messwerte können reale Controller beeinflussen.

## Vor Implementierung zu entscheiden

- Geprüfte Protokolle und gepflegte Embedded-Bibliotheken für Schlüsselaustausch und authentifizierte Verschlüsselung auswählen. Aufwand auf beiden MCUs messen. Kein selbst entwickeltes Kryptoverfahren.
- Sicheren Zufall, getrennte Bindungen, Schlüsselwechsel, Sperrung und Wiederanlauf spezifizieren. Keine Wiederverwendung sicherheitskritischer Zustände nach Reset oder Rückspielen einer alten Sicherung.
- Langfristige Geheimnisse nicht ungeschützt im externen 24LC32 ablegen. Internen Schutz, DFU, Debugzugriff und Wiederherstellung zusammen prüfen. Keine Geheimnisse in Logs oder ungeschützten Sicherungen.
- Ungültige, fremde, alte oder doppelte Nachrichten dürfen weder Konfiguration noch Messwertalter verändern. Begrenzung von Pairing-Versuchen, Verlust der Gegenstelle und Speicherabbruch testen.

Die konkrete Auswahl und die Sicherheitsabnahme sind offen. Aus dem R0-Konzept folgt keine Produktfreigabe.
