# EnvNode – Fertigungsdaten in Git

Für jedes KiCad-Projekt mit SMD-Vorbestückung liegt der aktuelle geprüfte
Export in `production/` neben der Projektdatei. Git hält Konstruktion und
Bestelldaten zusammen. InvenTree führt Artikel, Lieferanten, Kit-Stücklisten,
Bestände und Fertigungslose. Ein geprüfter Export kann vor der technischen
Freigabe eingecheckt werden. Der Prüfstatus muss dabei erkennbar sein.

## 1. Vier Dateien pro Fertigungsstand

| Datei in `production/` | Inhalt |
| --- | --- |
| `<Board>_<Revision>.zip` | Ein Gerber-ZIP einschließlich Bohrdaten, Lötstoppmaske, Pastenlagen und Kontur |
| `bom.csv` | Bestückungsstückliste mit Referenzen, Mengen und LCSC-Nummern |
| `positions.csv` | CPL mit Mittelpunkten, Bestückungsseiten und Rotationen |
| `Manufacturing.md` | Bestellparameter, Montageumfang, Prüfergebnisse und offene Punkte gemäß Vorlage unten |

Bei ORing Power 0.3 heißt das ZIP `ORing_Power_0.3.zip`. Die drei
Upload-Dateien direkt aus demselben Export übernehmen. Die Beschreibung
separat pflegen und bei erneuten Exporten erhalten. Die PCBA-BOM enthält
nur die zu bestückenden Teile. Sie ersetzt die vollständige Kit-BOM nicht.

Die Git-Regeln gelten unter `hardware/kicad/` auch in tieferen Verzeichnissen.
Sie lassen ZIP-Dateien direkt unter `production/` zu. Vor dem Commit prüfen,
dass dort nur das aktuelle Gerber-ZIP ausgewählt ist. Entpackte Gerber,
`designators.csv`, `netlist.ipc`, Plugin-Backups, lokale Archive, Matching-
und Preisexporte, Angebote und Auftragsdaten bleiben außerhalb des Commits.
Die vorhandenen Regeln für `Gerber/` und `hardware/Orders/` bleiben bestehen.

## 2. Vom Export zur Freigabe

1. **Stand festlegen.** PCB-Revision, Kit-Variante und Bestückungsplan nach der
   [Revisionskonvention](Hardware_Revision_Convention.md) festlegen.
   [Artikelfelder](KiCad_Part_Convention.md) gegen InvenTree prüfen.
2. **KiCad prüfen.** Schaltplan und Layout synchronisieren, Kupferflächen
   neu füllen und ERC sowie DRC mit Schaltplanabgleich ausführen. Offene
   Verbindungen und Fehler beheben. Verbleibende Warnungen einzeln begründen.
3. **Export prüfen.** ZIP öffnen und Kontur, Bohrungen, Lagen sowie
   Pastenöffnungen kontrollieren. Die aufgefächerten BOM-Referenzen müssen
   genau einmal in der CPL vorkommen. Mengen, Seiten und Koordinaten mit
   dem PCB vergleichen. Kundenmontage, DNP, Net-Ties, Bohrungen und reine
   PCB-Strukturen auf unbeabsichtigte Platzierungen oder Paste prüfen.
4. **Beim Bestücker prüfen.** Die drei Dateien gemeinsam hochladen.
   MPN, Gehäuse, Pin 1, Polarität und Steckrichtung in der Vorschau gegen
   die tatsächlichen Pads prüfen. Auf der Rückseite die Blickrichtung
   beachten. Abweichende Nullwinkel allein belegen keinen Fehler.
   Bei bestätigter Fehlrotation das Feld `FT Rotation Offset` in Grad am
   betroffenen Bauteil pflegen. Die globale Plugin-Konfiguration bleibt
   unverändert. Nach Korrekturen und Teilewechseln neu exportieren und
   die betroffenen Prüfungen einschließlich Vorschau wiederholen.
5. **Pro Board committen.** Geänderte KiCad-Quellen, zugehörige Bibliotheks-
   und Projektdateien sowie die vier Fertigungsdateien gemeinsam prüfen.
   Nur zugehörige Dateien auswählen. Beim Revisionswechsel das alte ZIP
   im aktuellen Verzeichnis ersetzen. Reine Zeitstempeländerungen im ZIP
   vermeiden. Bei einer Nachbestellung die Dateien des gewünschten Commits
   verwenden und die aktuelle Lieferbarkeit erneut prüfen.
6. **Freigeben.** Erst nach tatsächlicher Fertigung, mechanischer Abnahme
   und bestandener Funktionsprüfung den freigegebenen Stand mit einem
   annotierten Tag `hardware/<board>/v<revision>` kennzeichnen, etwa
   `hardware/oring-power/v0.3`. Bestehende Tags nicht verschieben.
   Den verwendeten Git-Stand und die tatsächlich verbauten Herstellerartikel
   beim Fertigungslos hinterlegen. Ein Angebot oder ein erfolgreiches
   Matching allein ist keine Freigabe.

### Übernahme vorhandener Altstände

Git enthält nur zuvor eingecheckte Daten. Vor dem ersten Board-Commit von
SCT013Head 0.2.1 und RainDetectorController 0.4.1 die lokalen Exporte unter
`production/archive/0.2/` bzw. `production/archive/0.4/` separat sichern.
Wenn passende Quellen und Export eindeutig zugeordnet sind, den Vorgänger
zuerst mit den vier Dateien am regulären Pfad in einem eigenen Commit
erfassen. Fehlende Nachweise offen kennzeichnen. Keinen Altstand mit
neueren KiCad-Quellen kombinieren. Die ignorierten Archive bis zur
geprüften Sicherung aufbewahren. Anschließend bildet Git die Historie ab.

## 3. Vorlage für production/Manufacturing.md

Die Vorlage je Board ausfüllen. Ungeprüfte Angaben ausdrücklich als offen
kennzeichnen. Nur zutreffende Zeilen übernehmen.

```markdown
# <Board> – Fertigungsstand <Revision>

| Merkmal | Festlegung |
| --- | --- |
| PCB-IPN, Kit-IPN und Variante | … |
| Bestücker, KiCad- und Toolkit-Version | … |
| ZIP-Dateiname, Abmessungen, Kupferlagen | … |
| Material, Dicke, Kupferauflage, Oberfläche, Lötstoppmaske | … |
| Halblochkontakte, Sonderoptionen | … |
| Einzelplatine oder Nutzen, Fertigungsränder, Lieferform | … |
| Bestückungsseite, Positionen, unterschiedliche Artikel | … |
| Kundenmontage, DNP, Ausschlüsse und Pastenbesonderheiten | … |
| Automatische Rotation und weitere Exportoptionen | … |

## Orientierung in der Vorschau

| Referenz | Seite und Blickrichtung | FT Rotation Offset | CPL-Winkel | Sollposition von Pin 1, Pluspol oder Kathode |
| --- | --- | --- | --- | --- |
| … | … | … | … | … |

## Prüfstatus

| Prüfung | Datum, Ergebnis und offene Punkte |
| --- | --- |
| ERC, DRC, Schaltplanabgleich und begründete Warnungen | … |
| Gerber, Bohrdaten, Pastenlagen, BOM und CPL | … |
| Matching und Platzierungsvorschau des letzten Exports | … |
| Fertigung, Passprobe und Funktionsprüfung | … |
```

Es gilt die [Projektlizenz](../../LICENSE).
