# Hardware und Sensorprofile · R0.1–2, R0.9–10

[Architektur](RemoteArchitecture.md) · [Bring-up](../../bringup/SX1262-Remote-Rev0.3.md)

## Entwicklungsaufbau

Sense Uno S3 als Gateway und Sense Uno Classic als eigenständiger RemoteNode tragen jeweils eine [SX1262-Remote Rev. 0.3](../../../hardware/kicad/Modules/FullSize/SX1262-Remote/Integration.md) in Slot A und einen [E22-Carrier Rev. 0.2](../../../hardware/kicad/Adapter/EBYTE%20E22-Carrier/Integration.md). Vor dem Stecken stromlos machen, Grundplatine verschrauben, Stift 21 entfernen und Buchse 21 sperren. Antenne an IPEX anschließen.

| Signal | S3 | Classic |
| --- | --- | --- |
| MOSI / MISO / SCK | 11 / 13 / 12 | 23 / 19 / 18 |
| CS / DIO1 / BUSY | 10 / 5 / 8 | 5 / 33 / 13 |
| I²C0 SDA / SCL | 14 / 15 | 21 / 22 |

GPIO-Zuordnung am tatsächlich eingesetzten Boardstand überprüfen. Modul-EEPROM 0x52, Board-EEPROM 0x50, Reset über PCA9536 0x41 IO0 auf I²C0. DIO2 treibt TXEN, RXEN ist invertiert. Kein I²C1 für das Funkmodul.

## STM32-Zielhardware

STM32U073CBT, 24LC32 an 0x50 als Pflichtbestückung, USB-C mit DFU und CDC, SWD, lokaler Taster, Status-LED nur bei Bedarf. Der STM32 steuert NRST direkt. Die Übernahme des steckbaren Carriers in den [Entwurf](../../../hardware/kicad/MainBoards/RemoteNode/) ist offen.

Vor Layoutfreigabe klären: J2 und J3 teilen PB9/PB8 und VDD_MCU. Damit fehlen eine unabhängig schaltbare Sensorversorgung und eine Lösung für gleiche I²C-Adressen. Netzbezeichnung I2C1 gegen die ursprüngliche Busvorgabe prüfen. GPIO für DHT22, USB-Datenpfad, Bootzugang und [Versorgung](RemotePowerManagement.md) prüfen.

## Konfiguration

Das Hardwareprofil legt reale Ressourcen fest. Das Produktprofil liefert austauschbare Startwerte. Die Betriebskonfiguration bestimmt aktive Sensoren, Anschlüsse, Intervalle und Sendeschwellen. Die Firmware enthält einen statischen Treiberkatalog. Ein neuer unterstützter Sensor erfordert Konfiguration, ein unbekannter Treiber ein Firmwareupdate.

Start mit Climate (SHT40, Temperatur und relative Feuchte) und Weather (BME280 zusätzlich mit Luftdruck). AM2302/DHT22 über GPIO folgt optional. DS18B20 und Bodenfeuchte sind spätere Kandidaten. Ein I²C-Scan allein identifiziert keinen Sensortyp zuverlässig. Der Node meldet Fähigkeiten und prüft Anschluss, Adresse und Treiber. Das Gateway verwaltet Namen, Einheiten, Offset und abgeleitete Werte.

Beispiel: Ein BME280 belegt einen physischen Sensorplatz und drei Messgrößen. Eine zweite Temperaturquelle erhält eine eigene stabile Sensor-ID. Änderungen erst nach vollständiger [Ressourcenprüfung](RemoteGatewayIntegration.md) anwenden.
