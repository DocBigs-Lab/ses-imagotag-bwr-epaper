# SES-imagotag 7,4" BWRY (Schwarz/Weiß/Rot/Gelb)

![Demo auf dem 7,4"-BWRY-Panel](epd74y.jpg)

Stand: 19.12.2026. Vollflächen in allen vier Farben, ein Testbild mit Einzelpixeln und die Demo laufen sauber. Der Treiber `Epd74Y` folgt seit 2.4.0 dem Ablauf, den Pervasive für dieses Panel vorsieht, und zeichnet seit 2.5.0 mit dem Flexkabel unten wie das 7,4" BWR. Mit diesem Ablauf läuft er am Waveshare E-Paper Driver HAT, am Waveshare e-Paper ESP32 Driver Board und am Seengreat ESP32-C6. Bis 2.3.0 war der Ablauf vom 4,37" übernommen.

## Kurzfassung

Das Panel ist ein Pervasive **E2741QS0B3** aus der Reihe Spectra 4 (Film `Q`) mit internem Timing-Controller. Es ist ein anderer Typ als das dreifarbige 7,4" E2741ES083 aus [panel-7.4-zoll.md](panel-7.4-zoll.md), mit gleicher Auflösung, aber eigenem Befehlssatz. Alle Einstellungen für den Bildaufbau stehen im OTP des Panels. Pervasive führt das Panel in der Treiber-Bibliothek [Pervasive_BWRY_Medium](https://github.com/PervasiveDisplays/Pervasive_BWRY_Medium) als `741-QS-0B` (zusammen mit dem 5,8"). `Epd74Y` folgt diesem Ablauf, der Code ist neu geschrieben.

## Hardware

| Teil | Angabe |
|---|---|
| Preisschild | SES-imagotag E300 7.4 BWRY BU131, Modell `EDB2-0740-A` (FCC-ID `2ACQM-EDB2-0740-A`), gefertigt in Vietnam |
| Panel | 7,4", Schwarz/Weiß/Rot/Gelb, 800 × 480, laut Hersteller 0–40 °C |
| Etikett auf dem Panel | `SE2741QS0B3`, `SPQ1ZR2`, `B5MFAJ07UW`, `24116-01134 A01` |
| Flexkabel | 24 Pin, gleiche Belegung wie die anderen Panels ([boards.md](boards.md)), Aufdruck `A1 360094-001 01`, `E528827 MBHT01`, Datumscode `2535` |
| Chip-ID | Antwort auf `0x70`: `0D 04 01` |
| Getestet an | eigene Prüfstation (ESP32-S3 mit Waveshare E-Paper Driver HAT, 0,47 Ω). Waveshare e-Paper ESP32 Driver Board und Seengreat ESP32-C6: Demo am Panel geprüft |

BUSY: **LOW = beschäftigt**, HIGH = bereit.

**Nach dem Reset hält das Panel BUSY etwa 50 ms tief** (die anderen SES-Panels unter 1 ms) und antwortet in dieser Zeit auf keinen Befehl. Wer zu früh liest, bekommt nur Nullen und hält das Panel für nicht angeschlossen.

## OTP

Gelesen wie bei Pervasive für Chip-ID `0D 04`: Befehl `90`, dann `A2` mit `00 15 00 00 E0`, dann `92`. Danach ein Blindbyte und 112 Byte, jedes mit eigenem CS-Puls. Das erste Byte muss `A5` sein, sonst steht das OTP ab Offset `0x70`. Keiner der Befehle schaltet Hochspannung ein.

Inhalt am Testpanel (Bank 0):

```
00: A5 1D 87 07 01 53 50 51 31 5A 52 04 FF FF FF FF   "SPQ1ZR" wie auf dem Etikett
10: 07 07 2B 01 E0 03 20 40 40 40 0B AB FF FF 00 00
20: 00 3C 00 00 00 00 08 37 03 03 00 01 1E 06 0A 0F
30: 19 0F 09 01 3F 05 0B 0F 19 1A 0F 01 04 01 01 3F
40: FF … (bis 5F)
60: 53 32 32 37 34 31 51 53 30 42 33 31 5A 52 FF FF   "S22741QS0B31ZR"
```

Zuordnung wie in Pervasive_BWRY_Medium:

| Register | OTP-Index | Wert | Bedeutung |
|---|---|---|---|
| 00 (erstes Schreiben) | 26–27 | `0B AB` | Panel-Einstellung, bei zwei anderen Panels `07 AB` |
| 00 (zweites Schreiben) | 17–18 | `07 2B` | Panel-Einstellung |
| 01 | 16 | `07` | Spannungen |
| 03 | 30–32 | `00 00 00` | |
| 06 | 23–25 | `40 40 40` | Booster |
| 30 | 38 | `08` | Takt |
| 50 | 39 | `37` | Rand und Abstand |
| 60 | 40–41 | `03 03` | Timing |
| 61 | 19–22 | `01 E0 03 20` | **480 × 800**, bestätigt die Zuordnung |
| 65 | 34–37 | `00 00 00 00` | |
| E7 | 33 | `3C` | |
| E3 | 42 | `00` | |
| EF | 43–50 | `01 1E 06 0A 0F 19 0F 09` | |
| DC, DD, DE | 59–61 | `01 04 01` | |
| E8 | 62 | `01` | |
| DA | 63 | `3F` | |

Index 51–58 (`01 3F 05 0B 0F 19 1A 0F`) und alles ab 64 nutzt Pervasive nicht. Ältere Panels haben bei 51–58 nur `FF`.

## Ablauf eines Bildaufbaus

1. Reset (20 ms, RST high 10 ms, low 20 ms, high 10 ms, 10 ms), warten bis BUSY frei
2. `E6` Temperatur in °C, `E0 02`, `A5`, warten
3. `01` (OTP 16), `00` (OTP 26–27), `61` (OTP 19–22), `00` (OTP 17–18), `06`, `03`, `E7`, `65`, `30`, `50`, `60`, `E3` aus dem OTP
4. `FF A5`, `EF` (OTP 43–50), `DC`, `DD`, `DE`, `E8`, `DA` (OTP 59–63), `FF E3`, `E9 01`
5. Bild: `10` mit 96 000 Byte
6. `04` (Power on), warten
7. `12 00` (Refresh), warten, bei 23 °C etwa **22,8 s**
8. Hochspannung abbauen: `02 00`, warten, `00 07 2B 01`, `FF A5`, 400 ms, `EE A0 1E`, 4 ms, `EE 00 00`, 3 ms, `FF E3`
9. **6 s warten**, erst dann darf die Panelversorgung weg oder der ESP schlafen gehen. `display()` wartet selbst.

`Epd74Y` schaltet die Hochspannung nur ein, wenn die Chip-ID `0D 04 01` passt, das OTP mit `A5` beginnt und 480 × 800 enthält. Hängt BUSY vor Schritt 6, bricht er ohne Hochspannung ab. Hängt es in Schritt 6, löst er keinen Refresh aus und baut die Hochspannung wie in Schritt 8 ab.

### Bildformat und Ausrichtung

2 Bit je Pixel, erstes Pixel in den oberen Bits, 800 Zeilen zu 480 Pixeln (120 Byte). Farbcodes: Schwarz `0`, Weiß `1`, Gelb `2`, Rot `3`, wie beim Solum 2,0" derselben Familie. Querformat mit **Flexkabel unten**, wie beim 7,4" BWR: Zeile = x, Pixel in der Zeile = 479 − y. Bis 2.4.0 lag das Kabel oben (Zeile = 799 − x, Pixel = y); wer das Panel so eingebaut hat, setzt `setRotation(2)` bzw. in ESPHome `rotation: 180`.

## Firmware

```cpp
#include <Epd74Y.h>
#include <SesDemo.h>

Epd74Y epd;                          // Seengreat: Epd74Y epd(epdPinsSeengreatC6());

void setup() {
    if (!epd.begin()) return;        // Chip-ID oder OTP passt nicht: keine Hochspannung
    SesEpaper::drawDemo74Y(epd);     // oder eigene Grafik mit EPD_BLACK/RED/YELLOW/WHITE
    epd.display();
}
```

Der Bildpuffer belegt 96 000 Byte, das passt auch ohne PSRAM. Beispiel: [examples/Demo74Y](../examples/Demo74Y).

Gelbe Schrift auf Weiß ist kaum lesbar. Gelb eignet sich für Flächen und für Schrift auf Schwarz.

## ESPHome

![ESPHome-Demo auf dem 7,4" BWRY](esphome-74y.jpg)

`model: 7.4in-bwry` in der Komponente `ses_epaper`, Beispiel [examples/ESPHome74Y](../examples/ESPHome74Y). Ablauf und Prüfungen wie bei `Epd74Y`: Chip-ID, dann OTP, ohne passende Werte keine Hochspannung. Gelb wird, was hell in Rot und Grün und dunkel in Blau ist (`hex: "FFFF00"`). Der Bildpuffer liegt in zwei Hälften zu 48 000 Byte, die zweite geht ohne eigenes Befehlsbyte hinter `10` hinaus. `on_refresh_done` kommt erst nach den 6 s Wartezeit am Ende, danach darf das Gerät schlafen.

Am Waveshare ESP32 Driver Board mit ESPHome 2026.11.1 getestet: Bild sauber in allen vier Farben, Refresh 22,8 s, gesamt 32,2 s, WLAN und API blieben erreichbar. Ein Beispiel mit Daten aus Home Assistant und LVGL gibt es für dieses Panel noch nicht. LVGL passt ohne PSRAM wie beim 7,4" BWR nicht in den Speicher.

## Strombedarf mit WLAN

Beim Einschalten der Hochspannung zieht das BWRY mehr Strom als die dreifarbigen Panels. In der [Wetterstation](https://github.com/DocBigs-Lab/SES-imagotag-E-Paper-Weather) am Seengreat ESP32-C6 (Versorgung über USB) startete der ESP deshalb bei jedem Bildaufbau neu, solange das Einrichtungs-WLAN mit voller Leistung (20 dBm) sendete. Reset-Grund war meist USB, einmal Brownout. Der Refresh brach jedes Mal mit eingeschalteter Hochspannung ab. Ohne WLAN oder mit 2 dBm Sendeleistung während des Refresh lief er durch (22,9 s), die Wetterstation senkt die Sendeleistung deshalb beim BWRY für die Dauer des Refresh. Die Demos senden nicht und sind nicht betroffen. Am Waveshare ESP32 Driver Board mit WLAN ist das BWRY noch nicht geprüft.

## Offene Punkte

- Refresh bei anderen Temperaturen, Verbrauch im Akkubetrieb
- ESPHome: Beispiel mit Daten aus Home Assistant, Test am Seengreat C6

## Quellen

- [Pervasive Displays, 7,4" (E2741QS0B3)](https://www.pervasivedisplays.com/products/7-4-e-ink-displays/)
- [Pervasive_BWRY_Medium](https://github.com/PervasiveDisplays/Pervasive_BWRY_Medium): Ablauf und OTP-Zuordnung für `741-QS-0B`
- [imagotag-vusion-esl-reverse-engineering](https://github.com/tenofnine/imagotag-vusion-esl-reverse-engineering): dasselbe Panel in einem Vusion-Schild (Platine RFRTx026D), Mitschnitt des OTP-Lesens, Farbcodes und Lage
- [bb_epaper PR #44](https://github.com/bitbank2/bb_epaper/pull/44): Init-Tabelle für das E2741QS0B3
