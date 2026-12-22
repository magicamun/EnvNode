# Identity, Pairing und Austausch · R0.3, R0.11, R0.13

[Architektur](RemoteArchitecture.md) · [Sicherheitsgrenzen](RemoteSecurity.md)

1. **Provisionierung** über Tester oder lokalen Selbstbauweg. Die physische Identität bleibt im bestehenden [BoardIdentityRecord](../../BoardIdentityRecord.md) nach [ADR-0014](../../adr/0014-board-identity-and-provisioning.md). Die ersten 32 Bytes sind reserviert. [Hardwareprofile](../../RemoteHardwareProfiles.md) bestimmen die Ressourcen. Keine Umdeutung des Classic-Boards durch die Remote-Anwendung.
2. **Pairing** ordnet die physische DeviceID einem Gateway und einer Installation zu. NetworkID und NodeID dienen der Adressierung. Die logische Identität im Gateway bleibt unabhängig von der aktuellen Funkadresse und vom physischen Ersatzgerät.
3. **Konfiguration** legt Sensoren und Betrieb fest. Änderungen erfordern kein erneutes Pairing. Anwendernamen, Standorte und HA-Zuordnungen gehören ins Gateway.

## Lokaler Ablauf

Gateway öffnet zeitlich begrenztes Fenster (Vorschlag 120 s). Anwender betätigt den lokalen Taster, wählt das angezeigte Gerät und bestätigt. Vor erfolgreichem Abschluss gelten gemeldete Identitäten als unbestätigt. Beide Seiten prüfen Kompatibilität, Kapazität und Schlüsselbestätigung. Erst dann aktivieren sie die Zuordnung und synchronisieren die Konfiguration. Abbruch, Timeout oder Stromausfall dürfen keine bestehende gültige Bindung zerstören. Für widersprüchliche Zwischenstände ist ein wiederholbarer Abschluss zu spezifizieren.

## Lebenszyklus

| Ereignis | Erwartetes Ergebnis |
| --- | --- |
| Batterie- oder Firmwarewechsel | Zuordnung und Konfiguration bleiben bei kompatibler Speicherung erhalten |
| Konfiguration zurücksetzen | Standardprofil laden, Zuordnung und Hardwareidentität bleiben |
| Lokaler Werksreset | Netzwerkbindung und Kommunikationsschlüssel löschen, Hardwareidentität erhalten |
| Entfernen am Gateway | Gerät sofort sperren, lokale Löschung am Node erst nach erreichbarem Auftrag oder Reset |
| Defektes Gerät ersetzen | Neu koppeln, alte Schlüssel sperren, kompatible logische Quellen und Zuordnungen übernehmen |
| Gateway ersetzen | Geschützte Sicherung nur mit sicherem Kommunikationszustand übernehmen, sonst neu koppeln |

Offen sind DeviceID-Kodierung, Speicheraufteilung außerhalb des Identitätsdatensatzes, lokale Reset-Geste und Wiederherstellung nach teilweise abgeschlossenem Pairing. Hardware-Neuprovisionierung bleibt ein eigener kontrollierter Vorgang.
