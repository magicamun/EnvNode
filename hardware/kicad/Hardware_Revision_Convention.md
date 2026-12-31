# EnvNode – Hardware-Revisionen und Kit-Bestückung

Diese Konvention gilt für alle EnvNode-Platinen, Module und Bausätze.
Freigegebene Fertigungsstände bleiben unverändert. Änderungen werden gegen
den letzten freigegebenen Stand geprüft und mit ihrem Grund dokumentiert.
Für Dateiumfang, Prüfung und Freigabe gilt die
[Konvention für Fertigungsdaten](Manufacturing_Convention.md).

## 1. Was wird versioniert?

| Ebene | Was sie festlegt | Wo sie dokumentiert wird |
| --- | --- | --- |
| Hardware-Revision | Elektrische und mechanische Konstruktion der fertigen Baugruppe | KiCad, Revisionshinweise und Fertigungsdaten |
| Kit-Variante | Welche Teile vorbestückt sind und welche der Kunde montiert | Bestückungsplan des Kits, Stückliste und Aufbauanleitung |
| Fertigungslos | Welche freigegebenen Teile tatsächlich eingesetzt wurden | Fertigungsauftrag mit Bezug auf Revision, Kit-Variante und verwendete Herstellerartikel |

Ein Selbstlötkit und ein vorbestücktes Kit können dieselbe Hardware-Revision
verwenden. Maßgeblich ist die vollständig aufgebaute Baugruppe.

## 2. Entscheidung über eine neue Revision

| Änderung gegenüber dem freigegebenen Stand | Entscheidung |
| --- | --- |
| IPN, Hersteller, MPN oder Lieferantenartikel nachtragen, Schreibweise eines Values vereinheitlichen | Revision beibehalten, sofern die bisherige Spezifikation unverändert bleibt |
| Lieferant oder reine Verpackungsvariante wechseln | Revision beibehalten, technische Identität prüfen |
| Anderen Herstellerartikel für dieselbe IPN verwenden | Revision nur bei nachgewiesener Austauschbarkeit nach Abschnitt 3 beibehalten |
| Montage zwischen Bestücker und Kunde aufteilen oder neu zuordnen | Kit-Variante bzw. Fertigungslos dokumentieren, sofern der Endaufbau gleich bleibt |
| Bestückungsdruck oder Fertigungsausgabe eines freigegebenen PCB-Stands korrigieren, einschließlich zugehöriger Aufbauhinweise | PCB-Patch `major.minor.patch` |
| Bauteile versetzen, Bestückungsseite wechseln oder Leiterbahnen für die Fertigung optimieren | PCB-Patch bei unveränderter Funktion und bestätigter Kompatibilität |
| Kabel-Lötanschluss durch JST-PH ersetzen, einschließlich lokaler Änderungen an Pads, Bohrungen und Leiterbahnen | PCB-Patch unter den unten genannten Bedingungen |
| Elektrische Schaltung, geforderten Bauteilwert, geforderte Toleranz, externe Pinbelegung oder Firmware-Schnittstelle ändern | Neue Hardware-Revision `major.minor` |
| Sonstige Bauform- oder Bohrbildwechsel, geänderte Platinenkontur oder inkompatible Einbau- oder Steckgeometrie | Neue Hardware-Revision `major.minor` |

### Bedingungen für einen Fertigungspatch

Ein Patch erhält Schaltungsfunktion, elektrische Anforderungen, Anschlussbelegung,
Firmwareprofil und Einbaubarkeit der fertigen Baugruppe. Vor der Freigabe
Schaltplan und Netze vergleichen, ERC und DRC ausführen und die betroffenen
Funktionen und mechanischen Schnittstellen prüfen. Solange Nachweise fehlen,
den Stand als ungeprüft bzw. in Prüfung kennzeichnen. Bei Inkompatibilität
eine neue Hardware-Revision vergeben.

- **Einseitige Bestückung.** EEPROM und Abblockkondensator dürfen zusammen
  auf die Vorderseite wechseln. Versorgung, Busadresse, Entkopplung, Abstände,
  Bauhöhe, Handlötbarkeit und Freiraum zum Gegenstück prüfen.
- **Kabelanschluss.** Der Wechsel von direkt angelöteten Litzen auf eine
  vierpolige JST-PH-Stiftleiste ist als Patch zulässig, wenn Signalfolge,
  Spannungen und die Schnittstelle zum Mainboard erhalten bleiben. Das
  passende Kabel, die Steckrichtung und den Platz im Gehäuse prüfen.
  Dies gilt für SCT013Head 0.2.1 und RainDetectorController 0.4.1.
  Die alten und neuen Leiterplatten haben unterschiedliche Bohrbilder.
  Ein Wechsel zwischen inkompatiblen externen Stecksystemen bleibt eine
  neue Hardware-Revision.

Für geänderte physische Leiterplatten in InvenTree eine neue PCB-IPN
anlegen und als Revision des Vorgängers verknüpfen. Bei geänderter PCB-IPN
oder geändertem Lieferumfang das Kit mit eigener Stückliste fortschreiben.
Alte Kit-BOMs und Bestände bleiben ihrem ursprünglichen Stand zugeordnet.

Bei mehreren Änderungen gilt die weitestgehende Entscheidung. Eine neue
Hardware-Revision erfordert eine ausdrückliche Prüfung der Kompatibilität
mit Gegenstücken, Gehäuse, Firmware, Prüfmitteln und Aufbauanleitung.
Eine geänderte Unterbaugruppe wird zuerst für sich bewertet. Für die
Trägerplatine ist gesondert zu prüfen, ob sich deren Konstruktion ändert.

PCB-Patches beginnen bei `.1` und werden fortlaufend vergeben. Patchstand
im PCB-Schriftfeld, im Fertigungsexport und in den Revisionshinweisen
festhalten. Für Boards mit EEPROM bleibt die Board Identity bei
`major.minor`. Ein Patch erfordert keine erneute Provisionierung.
Die Regeln für [Board Identity](../../docs/BoardIdentityRecord.md) gelten
weiterhin. Firmwareversionen werden unabhängig geführt.

**Beispiel ORing Power 0.3.** Eine ergänzte LCSC-Nummer und der Wechsel
vom Selbstlötkit zur SMD-Vorbestückung belassen die Revision bei 0.3.
Eine reine Korrektur des Bestückungsdrucks wäre 0.3.1. Ein Wechsel von
1210 auf 1206 mit geänderten Pads wäre eine neue Revision, etwa 0.4.

## 3. Austauschbare Herstellerartikel

Eine gemeinsame IPN setzt bestätigte Austauschbarkeit in allen Anwendungen
dieser IPN voraus. Vor der Freigabe elektrische Grenzwerte und Funktion im
Betrieb, Anschlussbelegung, vorhandene Lötflächen, Bauraum, Handlötbarkeit
und Fertigungsverfahren prüfen. Bei kritischen Bauteilen die erforderlichen
Messungen dokumentieren. Ein gleicher Nennwert oder ein automatischer
Bestückertreffer genügt nicht.

Qualifikation und Einsatzgrenzen im Artikelstamm festhalten. Solange die
Prüfung offen ist, bleibt der Kandidat für den regulären Austausch gesperrt.
Bei abweichenden Anforderungen die IPN nach der
[Artikelkonvention](KiCad_Part_Convention.md) und die Hardware-Revision
nach Abschnitt 2 getrennt bewerten. Je Fertigungslos die tatsächliche
Zuordnung von Referenz, IPN, Hersteller, MPN und Lieferantenartikel sichern.

## 4. Bestückungsplan je Kit und Revision

**Standardvariante für EnvNode ist das SMD-vorbestückte Kit.**
Das Selbstlötkit bleibt eine Option. Flex Duo, Sense Uno und Sense Uno S3
verwenden ORing Power weiterhin als separat vorbestücktes Modul.
Die [Entscheidung mit Kostenvergleich](Kit_Assembly_Decision.md) erläutert
den Lieferumfang und die Gründe für die modulare Stromversorgung.

Für jedes Kit und jede angebotene Variante festlegen, wer welche Teile
montiert. Im Selbstlötkit montiert der Kunde alle vorgesehenen Bauteile.
**Im vorbestückten Kit werden standardmäßig ausschließlich elektronische
SMD-Bauteile vorbestückt.** Die Montageart SMD allein genügt dafür nicht.

| Bauteilgruppe | Standard im vorbestückten Kit |
| --- | --- |
| Elektronische SMD-Bauteile wie Widerstände, Kondensatoren, Induktivitäten, Halbleiter und LEDs | Vorbestücken |
| Mechanische und elektromechanische Teile wie Steckverbinder, Buchsenleisten, Taster, Relais und Batteriehalter, auch in SMD-Ausführung | Lose beilegen, Kunde montiert |
| THT-Bauteile und separat gelieferte Module | Lose beilegen, Kunde montiert |
| Lötbrücken und reine Leiterplattenstrukturen | Kein loses Bauteil, erforderliche Einstellung in der Anleitung angeben |

Abweichungen je Kit ausdrücklich festlegen. Bei Lieferengpässen oder
erheblichem Preisunterschied kann die manuelle Nachbestückung einzelner
elektronischer SMD-Teile für ein Los sinnvoll sein. Zuständigkeit,
Lieferumfang und erforderliche Montage vor dem ersten Einschalten festhalten.
Die Möglichkeit zum vollständigen Aufbau von Hand bleibt Entwicklungskriterium.

### Vorlage für die Festlegung

Kit, Hardware-Revision und Variante angeben. Identische Positionen dürfen
zusammengefasst werden. Zubehör ohne eigene KiCad-Referenz separat erfassen.

| Referenz oder Zubehör | IPN | Menge je Kit | Montage | Hinweis oder begründete Ausnahme |
| --- | --- | ---: | --- | --- |
| U1 | … | 1 | Vorbestückt | … |
| J1 | … | 1 | Kunde, lose beigelegt | … |

Vor Freigabe den Plan mit Engineering-BOM, PCBA-BOM, Positionsdatei,
Pastenschablone, Kit-BOM und Aufbauanleitung abgleichen. Kundenmontage
und vollständig entfallende Optionen unterscheiden. Beide können im
PCBA-Export DNP sein. Nur die erste erfordert eine lose Beilage.
Vorbestückte Teile im Kit nicht erneut als Einzelteile zählen.

Es gilt die [Projektlizenz](../../LICENSE).
