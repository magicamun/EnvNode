# EnvNode Prüfarchiv

Eigenständige interne Webanwendung für exportierte Board-Prüfberichte des EnvNode-Testers. Der Import funktioniert ohne Verbindung zum Tester oder zu InvenTree.

## Lokal starten

Am Repository-Stamm mit Python 3.9 oder neuer:

```sh
python3 -m venv tools/test_archive/.venv
source tools/test_archive/.venv/bin/activate
pip install -r tools/test_archive/requirements.txt
python tools/test_archive/app.py serve
```

[Prüfarchiv öffnen](http://127.0.0.1:8088) und eine oder mehrere JSON-Dateien auswählen. Alternativ:

```sh
python tools/test_archive/app.py import ~/Downloads/envnode-pruefergebnis-mini-0.10-pcb0.10.0.json
python -m unittest discover -s tools/test_archive -v
```

Die Suche filtert nach Prüfprofil, Boardname, Prüflauf-ID, exakter Platinen-UUID, Charge, Seriennummer, Fertigungsdatum, Messmodus und unzugeordneten Läufen. In der Detailansicht öffnen die Anschlussliste und die farbigen Kontaktmarkierungen die zugehörige Matrix. Die Matrix zeigt bewertete Ergebnisse und Rohstatus. Über den Kontakt ruft man die gespeicherten ADC-Diagnosen auf. Die Tester-SVGs kommen aus dem Repository. Für unbekannte Bildrevisionen bleibt die exportierte Kontaktgeometrie sichtbar.

Über **Prüflauf löschen …** am Ende der Detailseite lässt sich ein Prüflauf nach
Bestätigung mitsamt allen zugehörigen Originalen aus der Archivdatenbank entfernen.

## JSON-Vertrag und Archivierung

| Feld | Bedeutung |
| --- | --- |
| `kind: "envnode-board-test"`, `schema: 1` | Board-Prüfprotokoll des Testers |
| `board.id` | ID des eingesetzten Prüfprofils |
| `runId` | Stabile, opake Prüflauf-ID. Bei älteren Exporten kann das Feld fehlen |
| `boardIdentity.uuid` | Vom Tester bestätigte EEPROM-UUID in kanonischer Bindestrich-Schreibweise. Ohne Zuordnung ist `boardIdentity` null oder bei älteren Exporten nicht vorhanden |
| `boardIdentity.batch` | Optionale Fertiger-Auftragsnummer als String |
| `boardIdentity.serialNumber` | Optionale Seriennummer als String, einschließlich führender Nullen |
| `boardIdentity.manufacturingDate` | Optionales Fertigungsdatum als `YYYY-MM-DD` |

Die Anwendung liest die drei optionalen Suchattribute aus den Exporten, sobald sie enthalten sind. Archivierte Dateien bleiben bytegenau erhalten. Die SQLite-Datei speichert Originale als BLOBs mit SHA-256 und den Suchindex in derselben Transaktion. Bytegleiche Dateien werden einmal gespeichert. Mehrere Exporte derselben Prüflauf-ID sind auf der Detailseite abrufbar. Die Standardansicht bevorzugt bestätigte Exporte und daraus den neuesten Erfassungszeitpunkt. Ein bestätigter Export darf denselben bislang ungebundenen Prüflauf erstmals zuordnen. Weitere Originale mit anderer UUID, anderem Prüfprofil oder anderem Messmodus werden als Konflikt abgewiesen. Historische Exporte ohne Prüflauf-ID behalten ihre unzugeordnete Einzelansicht.

Bei einem EEPROM-Tausch wird eine neue UUID provisioniert. Die Webanwendung führt die beiden Historien unter ihren jeweiligen UUIDs. Frühere Läufe behalten ihre ursprüngliche Zuordnung.

## Historienadresse, Druck und InvenTree

- Die feste Adresse lautet `https://<archiv-host>/boards/<uuid>`. Die Seite ist bereits vor dem ersten Import aufrufbar. Die UUID stammt aus einem bestätigten EEPROM-Lesevorgang oder der kontrollierten Provisionierung.
- Auf der Historienseite öffnet **Etikett auf Avery-Bogen drucken** die vorausgefüllte Druckmaske. Zeile (von oben) und Spalte (von links) bestimmen das erste Etikett auf dem A4-Bogen Avery Zweckform 30x20-R (55 Etiketten à 30 × 20 mm). Weitere UUIDs folgen zeilenweise. Alternativ gibt es ein PDF im Einzelformat 30 × 20 mm. Auf dem Etikett stehen „Platinen-ID“ und die ersten acht Zeichen der UUID. Der QR-Code enthält die vollständige Historienadresse der Platine. Mit 100 % Skalierung drucken. [Avery-Vorlage](https://www.avery-zweckform.com/vorlage-30x20-r)
- Die auf der Historienseite angezeigte Adresse im **External Link** des konkreten InvenTree-Lagerartikels hinterlegen. Für eine spätere Automatisierung unterstützt InvenTree `PATCH /api/stock/<id>/` mit `{"link":"https://<archiv-host>/boards/<uuid>"}`. Dabei bezeichnet `<id>` den Lagerartikel. [InvenTree-API für Lagerartikel](https://docs.inventree.org/en/stable/api/schema/stock/#patch-apistockid)

## Betrieb auf der InvenTree-VM

Das Archiv läuft als separates Compose-Projekt neben InvenTree. Aus dem
Repository-Stamm auf der VM:

```sh
docker compose -f tools/test_archive/compose.yaml up -d --build --wait
```

Der Container verwendet Gunicorn und enthält die benötigten Tester-SVGs. Die
SQLite-Datenbank einschließlich Originalen liegt im Docker-Volume
`envnode-test-archive_archive-data`. Dieses Volume mit der SQLite-Backup-Funktion
sichern und Wiederherstellungen prüfen. Lokale Datenbanken und echte Prüfprotokolle
gehören außerhalb von Git.

Compose veröffentlicht den Dienst standardmäßig auf dem Loopback-Interface der VM. Über
den SSH-Alias der VM erreicht man ihn beispielsweise mit:

```sh
ssh -N -L 18088:127.0.0.1:8088 inventree
```

Danach [das Prüfarchiv über den Tunnel öffnen](http://127.0.0.1:18088/). Für den
dauerhaften Betrieb einen eigenen internen HTTPS-Host am Reverse Proxy einrichten
und dort den Zugriff auf Berechtigte beschränken. Die App hat keine eigene
Benutzerverwaltung. Den Proxy für JSON-Uploads bis 8 MiB konfigurieren.
`ARCHIVE_PORT` steuert den lokalen VM-Port und `ARCHIVE_BASE_URL` den
kanonischen Ursprung der Historienadressen. Für einen direkten internen Test
setzt `ARCHIVE_BIND=0.0.0.0` die Portfreigabe auf alle IPv4-Interfaces.
Konfiguration aus einer separaten Datei lässt sich mit
`docker compose --env-file .env -f tools/test_archive/compose.yaml up -d --wait`
übernehmen. Docker startet den Container mit `restart: unless-stopped` nach dem
VM-Neustart, wenn der Docker-Dienst aktiviert ist und der Container zuvor lief.
Vor dem produktiven Etikettendruck
und dem Eintragen in InvenTree muss `ARCHIVE_BASE_URL` auf die dauerhaft
erreichbare HTTPS-Adresse zeigen.

EnvNode-Lizenz siehe [LICENSE](../../LICENSE).
