# EnvNode – KiCad-Values und Artikelfelder

Dieser Standard gilt für alle EnvNode-Platinen, Baugruppen, Projektvorlagen
und Designblöcke. Neue Konstruktionen verwenden ihn von Anfang an. Bestehende
Projekte werden bei einer geplanten Überarbeitung nach Artikelabgleich migriert.
Freigegebene Fertigungsstände bleiben unverändert. RemoteNode Rev. 0.1 ist
das Pilotprojekt.

## 1. Zuständigkeiten und Artikelidentität

**InvenTree führt den Artikelstamm.** Die bestehende interne Artikelnummer
(`IPN`) verbindet KiCad mit InvenTree. IPNs werden ausschließlich in InvenTree
vergeben. Vor einer Neuanlage sind vorhandene Artikel auf Eignung zu prüfen.

**KiCad führt die Konstruktion.** Dazu gehören Schaltplan, Referenzen, Symbole,
Footprints, Funktion und Bestückung je Fertigungsvariante. Der `Value` zeigt
die konstruktiv erforderlichen Eigenschaften in lesbarer Kurzform.

Eine IPN kann mehrere qualifizierte Herstellerartikel umfassen. Zu einem
Herstellerartikel aus Hersteller und MPN können mehrere Lieferantenartikel
gehören. KiCad hält die konkrete Auswahl für den jeweiligen Fertigungsstand
fest. Alternativen und Qualifikationshistorie bleiben in InvenTree.

| Änderung | Umgang mit der IPN |
| --- | --- |
| Anderer Lieferant, andere Lieferantenartikelnummer oder reine Verpackungsänderung | IPN beibehalten, wenn der Artikel technisch identisch bleibt |
| Anderer Hersteller oder andere MPN | IPN erst nach bestätigter Austauschbarkeit in allen Anwendungen beibehalten |
| Andere Bauform, Pinbelegung, elektrische Funktion oder nicht austauschbare Revision | Eigene IPN verwenden |
| Andere erforderliche Toleranz | Getrennte Anforderungsklassen und IPNs führen |
| Andere Spannungsfestigkeit | Eigene IPN verwenden, wenn die Austauschbarkeit entfällt |

Technische Eignung hat Vorrang vor Verfügbarkeit, Preis und Bestückungskosten.
Ein automatischer Treffer beim Bestücker ist ein Vorschlag. Die Freigabe
erfordert den Abgleich von Funktion, Betriebsbedingungen, Gehäuse und Pinbelegung.

## 2. Felder in KiCad

Die Feldnamen einschließlich Großschreibung, Leerzeichen und Sonderzeichen
sind verbindlich. Die Pflichtangaben gelten zur Fertigungsfreigabe. Fehlende
Zuordnungen bleiben während der Entwicklung leer. Keine Platzhalter als
Artikelnummern eintragen.

| Feld | Inhalt und Pflicht | Sichtbarkeit |
| --- | --- | --- |
| `Reference` | Eindeutige Referenz, z. B. `R12` | Sichtbar |
| `Value` | Technische Kurzbezeichnung nach Abschnitt 3 | Sichtbar |
| `Footprint` | Passender Bibliotheksfootprint für physische PCB-Positionen | Versteckt |
| `Datasheet` | Herstellerdatenblatt aus InvenTree, sofern vorhanden | Versteckt |
| `Description` | Optionale technische Kurzbeschreibung | Versteckt |
| `IPN` | InvenTree-Artikelnummer für jedes beschaffte Bauteil und jede zugeordnete Baugruppe | Versteckt |
| `Manufacturer` | Hersteller des ausgewählten Herstellerartikels, bei Herstellerzuordnung erforderlich | Versteckt |
| `MPN` | Vollständige Herstellerartikelnummer in Originalschreibweise, sofern vergeben | Versteckt |
| `LCSC Part #` | Vollständige Lieferantenartikelnummer mit `C`, bei JLCPCB-Bestückung erforderlich, außer bei dokumentierter Beschaffungsausnahme | Versteckt |
| `Function` | Optionale Funktion im Gerät, z. B. `QWIIC0`, `PAIR` oder `RESET` | Bei Bedarf sichtbar |
| `AssemblyNote` | Optionaler Montagehinweis, z. B. `Customer installed` | Versteckt |

Projektvorlagen sehen die vier Artikelfelder `IPN`, `Manufacturer`, `MPN`
und `LCSC Part #` vor. Generische Symbole wie R und C erhalten ihre Zuordnung
an der Schaltplaninstanz. Eindeutige Bauteile in EnvNode-Bibliotheken und
Designblöcken dürfen geprüfte Zuordnungen mitführen. Footprint-Bibliotheken
beschreiben Mechanik und Fertigungsgeometrie.

Preise, Bestände, Lieferzeiten, Mindestbestellmengen, Basic-/Extended-Status,
Lieferantenbewertungen und interne Datenbank-IDs werden nicht in KiCad gepflegt.

## 3. Schreibweise der Values

Technische Bezeichnungen auf Englisch schreiben. Dezimalpunkt und
ASCII-Präfixe `p`, `n`, `u`, `k` und `M` verwenden. Zwischen Zahl und Einheit
steht kein Leerzeichen, zwischen Parametern genau eines. Die Gehäusegröße
gehört grundsätzlich in den Footprint. Funktionsnamen und Lieferantenartikel
haben eigene Felder. Gleiche Values allein belegen keine Austauschbarkeit.

| Bauteilklasse | Regel | Beispiele |
| --- | --- | --- |
| Widerstände | Wert mit `R`, `k` oder `M` und Toleranz. Null-Ohm-Brücken ohne Toleranz | `0R`, `4.7R 1%`, `4.7k 1%`, `100k 0.1%`, `4.42M 1%` |
| Widerstände mit besonderen Anforderungen | Funktionsrelevante Leistung oder Temperaturkoeffizient ergänzen | `0.1R 1% 1W`, `100k 0.1% 10ppm` |
| Kondensatoren | Kapazität mit `F`, danach bei Bedarf Mindestspannung, Dielektrikum und Toleranz in dieser Reihenfolge | `100nF`, `4.7uF 10V`, `560pF C0G`, `100pF C0G 1%` |
| Induktivitäten | Induktivität mit `H`, bei Bedarf funktionsbestimmende Zusatzanforderung | `4.7uH` |
| Integrierte Schaltungen | Technisch eindeutige Typbezeichnung | `STM32U073CBT6`, `TPS2116DRL` |
| Transistoren und Dioden | Typ einschließlich erforderlicher Varianten oder Verstärkungsgruppen | `BC817-40`, `DMG2305UX`, `SS14` |
| LEDs | Farbe oder eindeutiger Typ bei besonderen optischen Anforderungen | `LED RED`, `KP-3216SURC` |
| Steckverbinder | Herstellertyp oder Bauart, Kontaktanordnung und Raster | `BM04B-SRSS-TB`, `IDC 2x05 2.54mm`, `PinSocket 1x04 2.54mm` |
| Schalter und Taster | Physischer Typ, bei Bedarf Abmessungen | `Pushbutton 6x6mm` |
| Eigene Baugruppen | Baugruppenname und Hardware-Revision | `E22 Carrier Rev. 0.2` |

### Technische Anforderungen und Herstellerdaten

- **Widerstände.** Fehlende Toleranzen bei der Migration erst nach Prüfung
  ergänzen. `100k 1%` und `100k 0.1%` bleiben getrennt. Technologie, Leistung,
  Temperaturkoeffizient und gegebenenfalls Brückenstrom in InvenTree pflegen.
- **Kondensatoren.** `4.7uF 10V` fordert mindestens 10 V. Ein qualifizierter
  50-V-Artikel ändert diesen Value nicht. Die tatsächliche Nennspannung,
  Bauform, Toleranz, das Dielektrikum und der Temperaturbereich stehen in
  InvenTree. Auch ohne Spannungsangabe im Value ist die Eignung zu prüfen.
  Bei kritischen Anwendungen die effektive Kapazität unter Betriebsspannung
  dokumentieren.
- **Induktivitäten.** InvenTree führt zusätzlich Toleranz, Gleichstromwiderstand,
  Sättigungsstrom, thermischen Nennstrom, Baugröße, Höhe und Schirmung.
- **ICs.** Nur nach Prüfung der Herstellerangaben dürfen reine
  Verpackungssuffixe im Value entfallen. Gehäuse, Temperaturklasse und
  elektrische Variante müssen eindeutig bleiben. Im Zweifel die vollständige
  MPN verwenden. Suffixe niemals pauschal per Skript entfernen.

### Beispiel für die Feldaufteilung

Bei fünf identischen QWIIC-Buchsen verwenden alle Positionen denselben
`Value` und dieselbe Artikelzuordnung. Die individuelle Beschriftung bleibt
über `Function` sichtbar.

| Feld | Beispiel für eine Buchse |
| --- | --- |
| `Reference` | `J7` |
| `Value` | `BM04B-SRSS-TB` |
| `Function` | `QWIIC0` |
| `IPN` | Aus dem geprüften InvenTree-Artikel übernehmen |
| `Manufacturer` | `JST` |
| `MPN` | `BM04B-SRSS-TB(LF)(SN)` |
| `LCSC Part #` | `C160390` |

Das Beispiel zeigt die Schreibweise und ersetzt keine Artikelfreigabe.

## 4. Bestückung und Stücklisten

Der Bestückungsplan je Kit und Revision folgt der
[Revisions- und Bestückungskonvention](Hardware_Revision_Convention.md).
Im vorbestückten Kit werden standardmäßig nur elektronische SMD-Bauteile
vorbestückt. Mechanische und elektromechanische SMD-Teile bleiben
standardmäßig zur Kundenmontage vorgesehen.

Die native KiCad-Eigenschaft **DNP** steuert die Nichtbestückung für den
jeweiligen Fertigungsstand. Kein zweites DNP-Textfeld pflegen. Die Auswahl
der Bestückungsseite ist davon unabhängig. Ein Test nur auf der Vorderseite
ändert keine dauerhaften Bestückungsentscheidungen für die Rückseite.

| Position | IPN | PCBA-BOM und Positionsdatei | Lieferumfang des Bausatzes |
| --- | --- | --- | --- |
| Maschinell bestücktes Bauteil | Ja | Enthalten | Auf der PCBA |
| THT- oder SMD-Bauteil zur Kundenmontage | Ja | DNP, ausgeschlossen | Separat beilegen |
| Optionale, nicht mitgelieferte Position | Falls definiert | DNP, ausgeschlossen | Entfällt |
| Lötjumper, reine Testfläche oder Befestigungsbohrung | Nein | Ausgeschlossen | Bestandteil der PCB |
| Separat geliefertes mechanisches Teil | Ja | Ausgeschlossen | Separat beilegen |
| Versorgungssymbol | Nein | Ausgeschlossen | Entfällt |

Die **Engineering-BOM** beschreibt die vollständige Konstruktion einschließlich
der vorgesehenen DNP-Positionen. Die **PCBA-BOM** enthält die maschinell zu
bestückenden Teile der gewählten Variante. Die **Kit-BOM** in InvenTree führt
die vorbestückte Leiterplatte und die separat mitgelieferten Komponenten.
Bereits auf der PCBA enthaltene Teile nicht doppelt zählen.

Bei der RemoteNode Rev. 0.1 sind die THT-Teile und der E22-Carrier U2 für
Kundenmontage vorgesehen. U2 erhält die IPN der passenden Baugruppe, nicht
die der unbestückten Carrier-Platine. Den Lotpastenausschnitt für U2 separat
anhand der Schablonendaten prüfen. DNP allein belegt keinen Pastenausschluss.

Bei teilbaren Stiftleisten und anderer Rohware kann eine KiCad-Referenz
mehrere Beschaffungseinheiten verbrauchen. Die Mengenregel in der
InvenTree-Baugruppenstückliste oder der Zuordnung dokumentieren.

## 5. Synchronisation und Freigabe

Der folgende Ablauf gilt für den manuellen Abgleich und als Vorgabe für
eine spätere Automatisierung.

1. KiCad-Referenzen und IPNs einlesen. Fehlende Zuordnungen im bestehenden
   Artikelstamm suchen und technisch prüfen.
2. Value und Footprint gegen die Anforderungen der IPN prüfen. Hersteller
   und MPN müssen zur IPN gehören, der LCSC-Artikel zur ausgewählten MPN.
3. Abweichungen zur gespeicherten Auswahl vorlegen. Erst nach Freigabe
   IPN, Hersteller, MPN, Lieferantenartikel und Datenblatt aus InvenTree
   übernehmen. Änderungen am bevorzugten Lieferantenartikel dürfen keine
   freigegebenen Hardwarestände automatisch überschreiben.
4. Referenzen und Mengen aus KiCad mit der InvenTree-BOM abgleichen.
   Varianten, Kundenmontage und abweichende Mengeneinheiten berücksichtigen.
5. Fertigungsexport für die gewählten Seiten prüfen. Referenzen, Mengen,
   Zuordnungen und DNP-Ausschlüsse in BOM und Positionsdatei abgleichen.
   Lotpastenschichten separat kontrollieren.

| Einstufung | Befund |
| --- | --- |
| Fehler, vor Freigabe beheben | Fehlende Pflichtangabe, unbekannte IPN, widersprüchliche Artikelzuordnung, ungeeigneter Footprint oder verletzte technische Anforderung |
| Fehler, vor Freigabe beheben | DNP-Position im Bestückungsexport oder unbeabsichtigte Abweichung zwischen BOM und Positionsdatei |
| Warnung, prüfen | Uneinheitliche Values für denselben technischen Artikel oder ungeklärte Pastenöffnung bei Kundenmontage |
| Hinweis | Abweichende, weiterhin qualifizierte Lieferantenauswahl |

---

Für dieses Dokument gilt die [EnvNode-Lizenz](../../LICENSE)
(`LicenseRef-EnvNode-Use-and-Redistribution-1.0`).
