# SES-imagotag 2,66" BWRY (Schwarz/Weiß/Rot/Gelb), experimentell

![Demo auf dem 2,66"-BWRY-Panel](epd266y.jpg)

Stand: 19.12.2026. An der eigenen Prüfstation laufen Vollflächen in allen vier Farben, ein Testbild und die Demo (`examples/Demo266Y`) sauber. Die Demo läuft auch am Waveshare e-Paper ESP32 Driver Board und am Seengreat ESP32-C6 (Refresh jeweils 22,5 s).

## Kurzfassung

Das Panel ist ein Pervasive **E2266QS0F9** aus der Reihe Spectra 4 (Film `Q`), 152 × 296 Pixel. Wie beim [7,4" BWRY](panel-7.4-zoll-bwry.md) stehen alle Einstellungen im OTP des Panels, der Befehlssatz zum Lesen des OTP und die Init-Folge sind aber andere. Pervasive führt das Panel in [Pervasive_BWRY_Small](https://github.com/PervasiveDisplays/Pervasive_BWRY_Small) als `266-QS-0F`. `Epd266Y` folgt diesem Ablauf, der Code ist neu geschrieben.

## Hardware

| Teil | Angabe |
|---|---|
| Preisschild | SES-imagotag V300 2.6 BWRY GL440, Modell `EDG5-0260-A` (VUSION 2.6, FCC-ID `2ACQM-EDG5-0260-A`) |
| Panel | 2,66", Schwarz/Weiß/Rot/Gelb, 296 × 152, außen etwa 70 × 35 mm, sichtbar etwa 60 × 30 mm |
| Etikett auf dem Panel | `SE2266QS0F9`, `SPQ2F91`, `UMMG5716CU`, `24116-01232 A01` |
| Flexkabel | 24 Pin, gleiche Belegung wie die anderen Panels ([boards.md](boards.md)), Aufdruck `A1360061-00 01`, `E528827 MBHT01`, Datumscode `2610` |
| Chip-ID | Antwort auf `0x70`: `83 02 01` |
| Getestet an | eigene Prüfstation (ESP32-S3 mit Waveshare E-Paper Driver HAT), Waveshare e-Paper ESP32 Driver Board, Seengreat ESP32-C6: Demo am Panel geprüft |

BUSY: **LOW = beschäftigt**, HIGH = bereit. Pervasive nennt für das 1,54" und das 2,13" BWRY dieselbe Chip-ID. `Epd266Y` schaltet die Hochspannung deshalb erst ein, wenn auch die Auflösung im OTP passt.

## OTP

Gelesen wie bei Pervasive für Chip-ID `83 02`: Reset, `70` und zwei Byte lesen, dann `A4` mit `15 00 01`, warten bis BUSY frei ist, `A1`. Danach ein Blindbyte und 48 Byte, jedes mit eigenem CS-Puls. Das erste Byte muss `A5` sein, eine zweite Bank gibt es nicht. Keiner der Befehle schaltet Hochspannung ein.

Inhalt am Testpanel:

```
00: A5 18 BB 07 01 53 50 51 32 46 39 04 00 00 00 00   "SPQ2F9" wie auf dem Etikett
10: 07 2F 29 00 98 01 28 0F 00 3F 0A 25 15 1A 10 54
20: 44 1C 00 00 00 00 00 37 02 02 22 78 D0 02 0F 00
```

| Register | OTP | Wert |
|---|---|---|
| `01` | 16 | `07` |
| `00` | 17–18 | `2F 29` |
| `61` Auflösung | 19–22 | `00 98 01 28` = 152 × 296 |
| `06` | 23–29 | `0F 00 3F 0A 25 15 1A` |
| `03` | 30–32 | `10 54 44` |
| `E7` | 33 | `1C` |
| `50` | 39 | `37` |
| `60` | 40–41 | `02 02` |
| `E3`, `4D`, `B4`, `B5` | 42–45 | `22`, `78`, `D0`, `02` |

Beim Lesen muss der Takt nach jedem Byte wieder auf LOW gehen, bevor CS hochgeht. Bleibt er HIGH, sieht der Chip im nächsten CS-Rahmen eine zusätzliche Flanke und liefert manche Bytes um ein Bit nach links verschoben (`2F` → `5E`, `28` → `50`, Chip-ID `83 04` statt `83 02`). So ist es in der Diagnose der Prüfstation zuerst passiert.

## Bildaufbau

1. Reset (20/10/20/10/10 ms), warten bis BUSY frei ist
2. `E0 02`, `E6` Temperatur (0–50 °C, Standard 25), `A5`, warten bis BUSY frei ist
3. Register aus dem OTP in dieser Reihenfolge: `01`, `00`, `03`, `06` (7 Byte), `50`, `60`, `61`, `E7`, `E3`, `4D`, `B4`, `B5`
4. `E9 01`, `30 08`
5. `10` mit dem ganzen Bild, 11 248 Byte
6. `04` Power on, warten bis BUSY frei ist
7. `12 00` Refresh, warten bis BUSY frei ist (bei 23 °C 22,4 s)
8. `02 00` Power off, warten bis BUSY frei ist

Hängt BUSY vor Power on, bricht `display()` ohne Hochspannung ab. Eine Wartezeit nach dem Abschalten wie beim 7,4" gibt es bei Pervasive für dieses Panel nicht.

## Bildformat

2 Bit je Pixel, Farbcodes wie beim 7,4" BWRY: 0 Schwarz, 1 Weiß, 2 Gelb, 3 Rot. Nativ 296 Zeilen zu 152 Pixeln, 38 Byte je Zeile, erstes Pixel in den oberen Bits. `Epd266Y` zeichnet im Querformat 296 × 152 mit **Flexkabel rechts**: Zeile = x, Pixel in der Zeile = 151 − y.

## ESPHome

![ESPHome-Demo auf dem 2,66" BWRY](esphome-266y.jpg)

`model: 2.66in-bwry` in der Komponente `ses_epaper`, Beispiel [examples/ESPHome266Y](../examples/ESPHome266Y). Ablauf und Prüfungen wie bei `Epd266Y`: Chip-ID, dann OTP, ohne passende Werte keine Hochspannung. Farben wie beim 7,4" BWRY, Gelb ist z. B. `hex: "FFFF00"`. Der Bildpuffer liegt in zwei Hälften zu 5624 Byte. `temperature` 0 bis 50 °C. Am Waveshare e-Paper ESP32 Driver Board mit ESPHome 2026.11.1 geprüft: Chip-ID `0x830201`, OTP gültig, Refresh 22,5 s, gesamt 23,5 s, Bild sauber.

## Offen

- Refresh bei anderen Temperaturen

## Quellen

- [Pervasive_BWRY_Small](https://github.com/PervasiveDisplays/Pervasive_BWRY_Small), `eScreen_EPD_266_QS_0F`: Chip-ID, OTP-Lesefolge, Init, Update und Abschalten
