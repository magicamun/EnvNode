# EnvNode – Kit-Varianten und modulare Stromversorgung

**Entscheidung vom 31.12.2026** · SMD-vorbestückte Kits sind der Standard.
ORing Power 0.3 bleibt ein eigenständiges, vorbestücktes Modul für Flex Duo,
Sense Uno und Sense Uno S3.

## Was der Kunde noch montiert

Der Fertiger bestückt die elektronischen SMD-Bauteile. Der Kunde montiert
üblicherweise THT-Teile, mechanische Komponenten und separate Module.
Ausnahmen wie die Qwiic-Buchsen der Mainboards und der JST-PH auf ORing
Power werden mitbestückt und je Kit in der `Manufacturing.md` festgehalten.
Maßgeblich ist der [Bestückungsplan je Kit und Revision](Hardware_Revision_Convention.md#4-bestückungsplan-je-kit-und-revision).

Die vollständige Handbestückung bleibt bei der Entwicklung berücksichtigt.
Ein Selbstlötkit kann separat angeboten werden. Einzelne elektronische
SMD-Teile werden nur bei fehlender Verfügbarkeit oder erheblichem
Preisunterschied zur Handmontage vorgesehen. Die Anleitung muss dann
die zusätzlich erforderlichen Lötarbeiten benennen.

## Warum SMD-Vorbestückung der Standard ist

Die Vorbestückung spart das Sortieren und Verpacken vieler Kleinteile.
Kunden müssen auch fein gerasterte ICs nicht selbst ausrichten und löten.
Das reduziert Aufwand und Fehlerquellen beim Aufbau. Dafür halten wir
auch einen Mehrpreis von 2–3 € je Kit für vertretbar. Das ist eine
Orientierung für die Variantenwahl, keine feste Preisgrenze.

### Kosten je Platine bei 20 Stück

| Platine | Selbstlöten, geschätzt | JLCPCB inkl. Bestückung | Mehrkosten der Vorbestückung |
| --- | ---: | ---: | ---: |
| Flex Duo 0.12.0 ohne ORing | 4,70 € | 3,60 € | −1,10 € |
| Sense Uno S3 0.1 ohne ORing | 6,35 € | 4,45 € | −1,90 € |
| ORing Power 0.3 | 4,07 € | 5,40 € | +1,33 € |
| **Sense Uno S3 mit separatem ORing** | **10,42 €** | **9,85 €** | **−0,57 €** |
| RainDetectorHead 0.2 | 0,90 € | 1,35 € | +0,45 € |

Verglichen werden die unbestückte Platine und die entsprechenden losen
Bauteile mit der bestückten Platine. Die Schätzungen für Selbstlöten
beruhen auf den damaligen InvenTree- und DigiKey-Preisen, teils mit
Platinenpreisen früherer Revisionen. Die JLCPCB-Werte stammen aus den
Pilotkalkulationen vom Dezember 2026. Beim RainDetectorHead entfallen
für 0,45 € Mehrkosten beispielsweise 20 von Hand zu lötende Widerstände.

Die Vergleiche lassen identische Kit-Bestandteile, Versand, Verpackung
und Arbeitszeit außen vor. Die Steuerbasis der Preisquellen wurde nicht
vereinheitlicht. Die Zahlen dienen der Variantenwahl bei kleinen Losen
und sind keine vollständige Verkaufspreiskalkulation.

## Warum ORing Power separat bleibt

Beim [Sense Uno S3](MainBoards/EnvNode%20Sense%20Uno%20S3/production/Manufacturing.md)
wurden die modulare Ausführung und ein Testlayout mit integrierter
Stromversorgung verglichen. Beim [ORing Power 0.3](Power/ORing%20Power%200.3/production/Manufacturing.md)
sind die Halblochkontakte und der bestückte SMD-JST-PH J1 im Preis
enthalten. Beim Testlayout kommt der lose THT-JST-PH J8 hinzu
(ENP-00012, B2B-PH-K-S, 0,16 € je Stück laut damaligem Reichelt-Preis).

| Variante | JLCPCB | Loser JST-PH | Gesamt | Je Einheit |
| --- | ---: | ---: | ---: | ---: |
| Modular, 20 Stück angeboten | 89,00 € + 108,00 € | entfällt | 197,00 € | 9,85 € |
| Integriert, 15 Stück angeboten | 131,77 € | 2,40 € | 134,17 € | 8,94 € |
| Integriert, 20 Stück hochgerechnet | 175,69 € | 3,20 € | 178,89 € | 8,94 € |

Für 20 integrierte Platinen fehlten bei JLCPCB 17 JST-SH-Buchsen für
Qwiic. Daher lag nur ein Angebot für 15 Platinen vor. Die Hochrechnung
verwendet 131,77 € × 20 / 15 zuzüglich 20 × 0,16 € und rundet erst am
Ende. Fixkosten und Mengenstaffeln können den tatsächlichen Preis verändern.

**Die Modularität kostet rechnerisch rund 0,91 € je Einheit** oder
18,11 € je 20 Stück. Dafür können alle drei Mainboards denselben
Modulbestand nutzen. Wir können Lose bündeln und die Stromversorgung
unabhängig vom Mainboard prüfen und weiterentwickeln. Der Kunde lötet
fünf Halblochkontakte anstelle der zwei JST-PH-Pins des Testlayouts.

Der [ORing-Designblock](Libraries/EnvNodeDesignBlocks.kicad_blocks/ORing%20Power%200.3.kicad_block/)
bleibt für spätere Vergleiche erhalten. Bei deutlich anderen Losgrößen,
Preisen oder Montageanforderungen prüfen wir die Integration erneut.
Der Vergleich ändert keine Hardware-Revision oder Fertigungsfreigabe.

Es gilt die [Projektlizenz](../../LICENSE).
