# LGB-DCC-Steuereinheit

Handregler für die Gartenbahn (LGB, Spur G) mit ESP32-S3 und Farbdisplay. Er sendet seine Befehle per ESP-NOW an die [LGB-DCC-Zentrale](https://github.com/johnnygame3/LGB-DCC-Zentrale).

## Inhaltsverzeichnis

- [Funktionen](#funktionen)
- [Bauteile](#bauteile)
- [Pinbelegung](#pinbelegung)
- [Schaltplan](#schaltplan)
- [Installation](#installation)
- [SD-Karte](#sd-karte)
- [Bedienung](#bedienung)
- [Fehlersuche](#fehlersuche)
- [Zugehörige Projekte](#zugehörige-projekte)

## Funktionen

- Zwei Loks mit je zwei Favoriten-Funktionen und einer Zusatzfunktion
- Zwei Weichen oder Signale
- Geschwindigkeit und Richtung über ein Poti mit Mittelstellung
- 28 oder 126 Fahrstufen
- Lok- und Weichenlisten von der SD-Karte
- Schlafmodus nach 30 Minuten ohne Bedienung

## Bauteile

- ESP32-S3 (PlatformIO-Board `esp32-s3-devkitm-1`)
- TFT-Display ST7789, 320 × 170
- SD-Kartenleser (SPI)
- Drehencoder mit Taster
- Potentiometer
- 10 Taster

## Pinbelegung

| GPIO | Funktion |
|---|---|
| 4 / 5 | Weiche/Signal 1 / 2 |
| 6 / 7 / 8 | Lok 1: Favorit 1, Favorit 2, Zusatz |
| 14 / 15 / 16 | Lok 2: Favorit 1, Favorit 2, Zusatz |
| 17 / 47 | Lok 1 / Lok 2 aktivieren |
| 18 | Poti Geschwindigkeit |
| 10 / 9 | Encoder A / B |
| 48 | Encoder-Taster |
| 11 / 12 / 13 | SPI MOSI / SCK / MISO |
| 37 / 38 / 36 | Display CS / DC / RST |
| 3 | SD-Karte CS |

Die Taster schalten nach GND, die internen Pullups werden benutzt.

## Schaltplan

![Schaltplan der Steuereinheit](docs/schaltplan.svg)

## Installation

1. Repository klonen und in PlatformIO öffnen.
2. Per USB flashen: `pio run -t upload`
3. Im Menü **Einstellungen → Ziel-MAC aendern** die MAC-Adresse der Zentrale eintragen.
4. In der Zentrale `WLAN_KANAL` auf `1` stellen und den Router fest auf Kanal 1 einstellen.

## SD-Karte

Zwei CSV-Dateien mit `;` als Trennzeichen im Hauptverzeichnis. Die erste Zeile wird jeweils übersprungen.

`Excel Lok Test CSV.csv`: eine Zeile pro Lok, immer Name und Zahl als Paar (Lok und Adresse, dann Funktionen und ihre Nummern). Die ersten beiden Funktionen sind die Favoriten.

```
Lok;Adresse;Fav 1;Nr;Fav 2;Nr;Zusatz;Nr
BR 99;3;Licht;0;Sound;1;Pfeife;2
Stainz;10;Licht;0;Dampf;4;Glocke;3
```

`Excel Weichen Test CSV.csv`: alle Weichen **nebeneinander in der zweiten Zeile**, als Name und Adresse. Beginnt ein Name mit `Signal`, zeigt das Display Ein / Aus.

```
Name;Adresse
Weiche 1;1;Weiche 2;2;Signal 1;3
```

## Bedienung

| Element | Wirkung |
|---|---|
| Lok-Aktiv-Taster | Poti steuert diese Lok (erneut drücken: abwählen) |
| Poti | Mitte = Halt, zu den Seiten vorwärts bzw. rückwärts |
| Favorit / Zusatz | Funktion ein / aus |
| Weichen-Taster | Weiche oder Signal umschalten |
| Encoder drehen und drücken | Lok, Weiche, Zusatzfunktion oder Einstellungen wählen und ändern |

Im Menü **Einstellungen** wählst du 28 oder 126 Fahrstufen und die Ziel-MAC. Beides bleibt gespeichert. Nach 30 Minuten ohne Bedienung, mit beiden Loks im Stand, schläft das Gerät. Jeder Taster weckt es.

## Fehlersuche

| Problem | Prüfen |
|---|---|
| Display zeigt „SD-Fehler“ | SD-Karte, Dateinamen, Verdrahtung |
| Zentrale reagiert nicht | Ziel-MAC, WLAN-Kanal 1 |
| Lok fährt nicht | Lok-Aktiv-Taster gedrückt, Adresse in der CSV-Datei |

## Zugehörige Projekte

- [LGB-DCC-Lok-Decoder](https://github.com/johnnygame3/LGB-DCC-Lok-Decoder): Lokdecoder mit ESP32-S3
- [LGB-DCC-Zentrale](https://github.com/johnnygame3/LGB-DCC-Zentrale): DCC-Zentrale mit ESP32-S3
- [HomeAssistant-DCC-Oberfläche](https://github.com/johnnygame3/HomeAssistant-DCC-Oberfl-che): Fahrpult, Gleisplan und CV-Programmierung in Home Assistant