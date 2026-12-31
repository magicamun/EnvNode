# RemoteNode-Service · Rev. 0.1

Passiver Adapter für den [RemoteNode](../../MainBoards/RemoteNode) und den [TestController Rev. 0.2](../../MainBoards/Test-Controller/README.md). Der [Schaltplan](RemoteNode-Service.kicad_sch) enthält die Bauteile und Footprints. Das PCB ist leer. Für die Platzierung in KiCad den Schaltplan mit F8 ins PCB übernehmen.

## Anschließen

**J1 TESTER und J2 REMOTE haben identische Wannenstecker mit unterschiedlicher Belegung.** Die Nase verhindert eine Drehung des passenden Steckers. Sie verhindert keine Portverwechslung. Niemals den Tester auf J2 stecken. Insbesondere könnte USB-VBUS mit der 3,3-V-Versorgung des Testers verbunden werden. Nur spannungsfrei umstecken. Es gibt keine automatische Umschaltung oder Trennung der Steuersignale.

| Betriebsart | Verbindungen | Versorgung |
|---|---|---|
| TEST | TestController J8 an Adapter J1, Adapter J2 an RemoteNode J1. Echter I²C-Port des TestControllers separat über Qwiic an RemoteNode J7. J3 und J4 abziehen. | Über J7 und MAX40200 |
| USB | Adapter J2 an RemoteNode J1, USB-C-Datenkabel an J3. Tester samt Qwiic abziehen. | J3 liefert VBUS für den USB-Regler des RemoteNode |
| SWD | Adapter J2 an RemoteNode J1, STLINK-V3MINIE an J4. Tester samt Qwiic abziehen. USB-C an J3 optional. | Ohne J3 separat am RemoteNode versorgen. J4.3 misst VTREF. |

Beide IDC-Verbindungen verwenden kurze zehnadrige 1:1-Kabel. Pin 1 durchmessen und die rote Ader markieren. SWD und USB am Serviceadapter dürfen gemeinsam verwendet werden. Die USB-C-Buchse des Debuggers versorgt den Debugger.

## Signalwege

| J2 zum RemoteNode | Signal | Anschlüsse am Adapter |
|---:|---|---|
| 1 | VBUS | J3 A4/A9/B4/B9, U1.5, C1, D1 über R5, TP2 |
| 2 | GND | J1.2, J3 Masse und Schirm, J4.5/7/11, TP1 |
| 3 | USB D− | J3 A7/B7, U1.1/6 |
| 4 | USB D+ | J3 A6/B6, U1.3/4 |
| 5 | SWDIO | J4.4 |
| 6 | SWCLK | J4.6 |
| 7 | BOOT0 | J1.10 über R4 (1 kΩ), SW1 nach VTREF, TP5 |
| 8 | NRST | J1.8 über R3 (470 Ω), J4.12, SW2 nach Masse, TP4 |
| 9 | VTREF | VDD_MCU vom Ziel, J4.3, TP3, SW1 und über JP1 die Ziel-LED |
| 10 | frei | kein Anschluss |

J1 führt nur GND, NRST und BOOT0. J1.1 (Tester 3V3_SYS), J1.3–7 und J1.9 bleiben offen. R3/R4 begrenzen den Strom bei Tasterbetätigung. Den TestController im dafür vorgesehenen Remote-Modus betreiben, GPIO25 als Open Drain für NRST und GPIO32 für BOOT0. Die Ansteuerung und der I²C-Programmierablauf erfordern eine separate Firmwareimplementierung. Keine Multiplexerdiagnose bei angeschlossenem RemoteNode starten.

## Bedienung und Inbetriebnahme

- D1 zeigt VBUS. D2 zeigt die Zielspannung nur mit gestecktem JP1. Für Ruhestrommessungen JP1 abziehen und die Versorgung am Messaufbau getrennt betrachten.
- DFU bei geeigneten STM32-Option-Bytes und angeschlossenem J3 aufrufen. BOOT halten, RESET drücken und loslassen, anschließend BOOT loslassen. Für den normalen Start RESET ohne BOOT betätigen.
- Vor Erstanschluss beide IDC-Kabel und die Orientierung von J4 prüfen. Am leeren Adapter zwischen J2.1, J2.9 und GND auf Kurzschluss prüfen. Bei USB-Betrieb VBUS an TP2 und mit angeschlossenem Ziel VTREF an TP3 messen. USB-Erkennung mit beiden Steckrichtungen, Reset und SWD am Prototyp prüfen.

## Hinweise zum Layout und zur Beschaffung

- J1 und J2 räumlich trennen, deutlich TESTER und REMOTE aufdrucken, Pin 1 kennzeichnen. Wenn möglich verschiedene Gehäusefarben wählen.
- J3 verwendet den KiCad-Footprint für GCT USB4105-xx-A. CC1 und CC2 erhalten getrennte 5,1-kΩ-Widerstände. Die beiden D+- und D−-Anschlüsse je Polarität direkt an der Buchse zusammenführen. [USBLC6-2SC6](https://www.st.com/resource/en/datasheet/usblc6-2.pdf) und C1 direkt bei J3 platzieren. D− über Pads 1/6 und D+ über 3/4 führen. Kurzer Masseanschluss an U1.2. Das Datenpaar ohne Stichleitungen bis J2 führen. Kabel kurz halten.
- J4 ist ein ungeschirmtes zweireihiges THT-Stiftfeld mit 1,27 mm Raster, z. B. [Samtec FTSH-107-01-L-D](https://www.samtec.com/products/ftsh-107-01-l-d). Ausreichend Raum für das STDC14-Kabel vorsehen. Pin 1 und Kabelorientierung ohne mechanischen Verpolschutz vor dem Einschalten prüfen. [ST UM2910, Tabelle 4](https://www.st.com/resource/en/user_manual/dm00813040-.pdf#page=11). SWO, JTAG-TDI und VCP sind nicht herausgeführt.
- SW1/SW2 sind 6-mm-THT-Taster. Für R, C und LEDs sind 1206-HandSolder-Pads vorgesehen. Beim Layout zwei Befestigungsbohrungen entsprechend der späteren Kontur vorsehen.
