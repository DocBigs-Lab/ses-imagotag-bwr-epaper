<p align="center">
  <a href="https://docbigs-lab.de">
    <img src="doc/docbigslab_logo.svg" alt="DocBigsLab Logo" width="200">
  </a>
</p>
<p align="center">
  <a href="https://docbigs-lab.de">https://docbigs-lab.de</a>
</p>


# ses-imagotag-bwr-epaper

Bibliothek `SesEpaper` für E-Paper-Panels in Schwarz/Weiß/Rot aus SES-imagotag-Preisschildern, für ESP32 und Adafruit GFX. Neu: das 7,4" mit Gelb als vierter Farbe (`Epd74Y`).

*Library for black/white/red e-paper panels from SES-imagotag shelf labels (Pervasive Displays E2741ES083 7.4", E2581JS061/E2581JS0G1 5.81", E2565JS0B1 5.65" and E2417JS0D1 4.2") on ESP32, based on Adafruit GFX. New: black/white/red/yellow 7.4" (E2741QS0B3, `Epd74Y`). Documentation is in German.*

Vorgestellt im [Adafruit-Blog](https://blog.adafruit.com/2026/11/20/esp32-drivers-for-tri-color-e-paper-panels-from-ses-imagotag-shelf-labels/) am 20.11.2026.

![Die vier Panels mit ihren Demos: 5,81" und 5,65" oben, 7,4" und 4,2" unten](doc/alle-panels.jpg)

| 7,4" mit `Epd74` | 5,81" mit `Epd581` | 5,65" mit `Epd565` | 4,2" mit `Epd42` |
|---|---|---|---|
| ![Demo auf dem 7,4"-Panel](doc/epd74.jpg) | ![Demo auf dem 5,81"-Panel](doc/epd581.jpg) | ![Demo auf dem 5,65"-Panel](doc/epd565.jpg) | ![Demo auf dem 4,2"-Panel](doc/epd42.jpg) |

7,4" BWRY mit `Epd74Y`, Details in [doc/panel-7.4-zoll-bwry.md](doc/panel-7.4-zoll-bwry.md):

<img src="doc/epd74y.jpg" alt="Demo auf dem 7,4-Zoll-BWRY-Panel in vier Farben" width="512">

Neu und noch experimentell: das 2,66" BWRY (SES-imagotag V300 2.6 BWRY, Pervasive E2266QS0F9) mit `Epd266Y`, an allen drei Boards getestet. Details in [doc/panel-2.66-zoll-bwry.md](doc/panel-2.66-zoll-bwry.md).

## Welches Panel habe ich?

| | 7,4" | 5,81" | 5,65" | 4,2" | 7,4" BWRY |
|---|---|---|---|---|---|
| Preisschild | SES-imagotag | SES-imagotag VUSION 5.9 BWR, Modell `EDG3-0590-A` | SES-imagotag VUSION 6.0 BWR, Modell `EDG3-0600-A` | SES-imagotag | SES-imagotag E300 7.4 BWRY BU131, Modell `EDB2-0740-A` |
| Etikett auf dem Panel | `VE2741ES083...` | `SE2581JS061...` oder `SE2581JS0G1...` | `SE2565JS0B1...` | `SE2417JS0D1...` | `SE2741QS0B3...` |
| Pervasive-Typ | E2741ES083 | E2581JS061 oder E2581JS0G1 | E2565JS0B1 | E2417JS0D1 | E2741QS0B3 (Spectra 4) |
| Flexkabel | 24 Pin, `A1360059-00` | 24 Pin, `A1360117-00` | 24 Pin, `A1360116-00` | 24 Pin, `A1360093-00` | 24 Pin, `A1 360094-001` |
| Auflösung | 800 × 480 | 720 × 256 | 600 × 448 | 400 × 300 | 800 × 480, Schwarz/Weiß/Rot/Gelb |
| Controller, Antwort auf `0x70` | IST7x32, `71 32 5A` | Generation 06, `16 87 05`; Generation 0G, `71 38 5A` | IST7136, `71 36 5A` | UC8176-kompatibel, `00 07 FF` | Spectra 4, `0D 04 01` |
| Klasse | `Epd74` | `Epd581` | `Epd565` | `Epd42` (oder GxEPD2 `GxEPD2_420c`) | `Epd74Y` |
| Refresh bei 25 °C | ca. 28 s | ca. 52 s (0G: ca. 46 s) | ca. 31 s | ca. 23 s (bei 5 °C ca. 55 s) | ca. 23 s (bei 23 °C) |
| Details | [doc/panel-7.4-zoll.md](doc/panel-7.4-zoll.md) | [doc/panel-5.81-zoll.md](doc/panel-5.81-zoll.md) | [doc/panel-5.65-zoll.md](doc/panel-5.65-zoll.md) | [doc/panel-4.2-zoll.md](doc/panel-4.2-zoll.md) | [doc/panel-7.4-zoll-bwry.md](doc/panel-7.4-zoll-bwry.md) |

Das 7,4"-, 5,81"- und 5,65"-Panel verstehen **keinen** der üblichen Befehlssätze (UC81xx, SSD16xx). GxEPD2 und ähnliche Bibliotheken funktionieren damit nicht. Das 4,2"-Panel läuft zwar auch mit GxEPD2, dort lässt sich aber die Temperatur nicht setzen. Davon hängt ab, ob Schwarz satt wird (siehe [Temperatur und Schwarz](doc/panel-4.2-zoll.md#temperatur-und-schwarz)).

Bei einem unbekannten Panel hilft die [Diagnosefirmware](extras/diagnose/): Taste `i` liest die Chip-ID und nennt das Panel, `o` gibt das OTP aus. Beide lesen nur. Sie liegt für beide Boards auch fertig als `.bin` bei und lässt sich ohne Entwicklungsumgebung im Browser flashen. Den ganzen Ablauf vom Flashen bis zur Beurteilung des Bildes beschreibt [doc/diagnose.md](doc/diagnose.md).

## Boards

| | Waveshare e-Paper ESP32 Driver Board | Seengreat ESP32-C6 E-Paper Driver Board | Waveshare E-Paper Driver HAT (Rev. 2.3) |
|---|---|---|---|
| Schalter | 1 = **B**, 2 = **ON** | S1 = **ON**, S2 = **ON** | Display Config = **B**, Interface Config = **0** |
| Pins im Code | `EpdPins` (Standard) | `epdPinsSeengreatC6()` | eigene `EpdPins`, PWR vor `begin()` auf HIGH |
| PlatformIO-Umgebung | `esp32dev` | `esp32c6` | je nach ESP32 |

Der HAT ist ein Aufsteckmodul ohne eigenen Controller, getestet an einem ESP32-S3 in der eigenen Prüfstation. Pins, Schalter und Flexkabel-Belegung: [doc/boards.md](doc/boards.md). Andere Boards gehen über eigene `EpdPins`.

### Getestet

| Panel | Waveshare ESP32 | Seengreat ESP32-C6 | Waveshare HAT an ESP32-S3 |
|---|---|---|---|
| 7,4" `Epd74` | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo |
| 5,81" `Epd581` E2581JS061 | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo | – |
| 5,81" `Epd581` E2581JS0G1 | ✓ Bibliothek und Demo | – | ✓ Bibliothek und Demo |
| 5,65" `Epd565` | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo |
| 4,2" `Epd42` | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo; GxEPD2 ✓ im Wetter-Kalender | ✓ Bibliothek und Demo |
| 7,4" BWRY `Epd74Y` | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo |
| 2,66" BWRY `Epd266Y` (experimentell) | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo | ✓ Bibliothek und Demo |

## Wichtig: Strom nicht während des Bildaufbaus trennen

Während eines Refresh liegt am Panel Hochspannung an, je nach Panel 23 bis 52 s lang. Am Ende schaltet der Treiber sie in einer festen Reihenfolge ab. Wird der Strom vorher getrennt, fehlt diese Abschaltfolge. Das kann das Panel dauerhaft beschädigen.

- USB oder Akku erst trennen, wenn das Bild fertig ist. Mit der Bibliothek kehrt `display()` dann zurück, die Demos melden `ok`, ESPHome meldet „Bild aktualisiert“ und löst `on_refresh_done` aus.
- Kein Reset, kein Flashen per USB und keinen Deep Sleep, solange ein Refresh läuft.
- ESPHome fängt OTA-Updates, Neustarts aus Home Assistant und Deep Sleep ab: Ist die Hochspannung schon an, führt die Komponente den Refresh erst zu Ende und schaltet sie normal ab. Der Neustart wartet dann bis zu etwa 50 s. Gegen Abziehen oder den Reset-Taster hilft das nicht.
- Deep Sleep erst nach `display()` bzw. in `on_refresh_done` auslösen.

Erfahrung aus diesem Projekt: Ein 5,81" fiel aus, nachdem ein Refresh mittendrin abgebrochen und die Hochspannung dabei abgeschaltet worden war (Fehler im Warten auf BUSY, behoben in 2.1.1). Ob der Abbruch die Ursache war, ist nicht bewiesen.

## Hochspannung nur bei erkanntem Panel

Bevor die Bibliothek oder ESPHome ein Panel einschaltet, lesen sie seine Chip-ID (Antwort auf `0x70`, siehe [Welches Panel habe ich?](#welches-panel-habe-ich)), beim 5,65" und 5,81" zusätzlich das OTP. Passt sie nicht zum gewählten Panel, gibt es keinen Bildaufbau, die Hochspannung bleibt aus. Das schützt vor einem falsch eingestellten Panel oder einem Wechsel des Panels ohne neue Firmware. Die Prüfung gibt es ab Version 2.2.0, ältere Versionen prüfen die Chip-ID nicht.

- Bibliothek: `begin()` liefert `false` und `idOk()` ist `false`. `display()` sendet dann nichts und liefert `false`.
- ESPHome: Die Komponente meldet „Panel passt nicht zum Modell“ und bleibt gesperrt (im Log als `FAILED`), bis ein passendes Panel dran ist und das Gerät neu startet.
- [Diagnosefirmware](doc/diagnose.md): Testbilder nur bei passender Chip-ID.

Notausgang für unbekannte Varianten, auf eigenes Risiko: `epd.skipIdCheck()` vor `begin()` bzw. `skip_id_check: true` in ESPHome. Das OTP muss beim 5,65" und 5,81" trotzdem passen, ohne seine Werte gibt es keinen Bildaufbau.

## Einbinden

**PlatformIO:**

```ini
lib_deps =
    docbigs-lab/SesEpaper@^2.5.0
```

Die Bibliothek steht in der [PlatformIO-Registry](https://registry.platformio.org/libraries/docbigs-lab/SesEpaper). Alternativ direkt von GitHub: `https://github.com/DocBigs-Lab/ses-imagotag-bwr-epaper#v2.5.0`

**Arduino IDE:** Unter *Werkzeuge → Bibliotheken verwalten* nach `SesEpaper` suchen und installieren. Adafruit GFX wird dabei mit angeboten. Die Demos stehen danach unter *Datei → Beispiele → SesEpaper*. Als Board ein ESP32 bzw. ESP32-C6 wählen (Boardpaket esp32 von Espressif).

### 7,4"

```cpp
#include <Epd74.h>

Epd74 epd;                          // Waveshare; Seengreat: Epd74 epd(epdPinsSeengreatC6());

void setup() {
    if (!epd.begin()) return;       // false: Panel nicht erkannt oder kein Speicher
    epd.fillScreen(EPD_WHITE);
    epd.setTextColor(EPD_RED);
    epd.setCursor(20, 40);
    epd.print("Hallo");
    epd.display();                  // Refresh dauert ca. 28 s
}

void loop() {}
```

### 5,65"

```cpp
#include <Epd565.h>

Epd565 epd(epdPinsSeengreatC6());   // Waveshare: Epd565 epd;

void setup() {
    if (!epd.begin()) return;       // false: kein Speicher, OTP nicht lesbar oder Chip-ID passt nicht
    epd.fillScreen(EPD_WHITE);
    epd.setTextColor(EPD_RED);
    epd.setCursor(20, 40);
    epd.print("Hallo");
    epd.display();                  // Refresh dauert ca. 31 s
}

void loop() {}
```

`Epd565` liest beim Start das OTP des Panels und nimmt alle Parameter von dort: Bildfenster, Timing und die Tabelle für den Hochlauf der Hochspannung.

### 5,81" (VUSION 5.9)

```cpp
#include <Epd581.h>

Epd581 epd;                         // Seengreat: Epd581 epd(epdPinsSeengreatC6());

void setup() {
    if (!epd.begin()) return;       // false: kein Speicher, OTP oder Chip-ID passt nicht
    epd.fillScreen(EPD_WHITE);
    epd.setTextColor(EPD_RED);
    epd.setCursor(20, 40);
    epd.print("Hallo");
    epd.display();                  // Refresh dauert ca. 52 s
}

void loop() {}
```

`Epd581` liest wie `Epd565` alle Parameter aus dem OTP. Es gibt zwei Varianten: Das E2581JS061 hat eine neuere Treiber-Generation (06), das E2581JS0G1 braucht den Ablauf des 5,65". `begin()` erkennt die Variante am OTP, `isGen06()` meldet sie. Bei beiden steht das Bild richtig, wenn das Flexkabel rechts liegt ([doc/panel-5.81-zoll.md](doc/panel-5.81-zoll.md)). E2581JS061 ab Version 2.1.0, E2581JS0G1 ab Version 2.2.0.

### 4,2"

```cpp
#include <Epd42.h>

Epd42 epd(epdPinsSeengreatC6());   // Waveshare: Epd42 epd;

void setup() {
    if (!epd.begin()) return;       // false: Panel nicht erkannt oder kein Speicher
    epd.setTemperature(25);         // Schwarz grau? Wert senken, z. B. 15 oder 5
    epd.fillScreen(EPD_WHITE);
    epd.setTextColor(EPD_RED);
    epd.setCursor(20, 40);
    epd.print("Hallo");
    epd.display();                  // Refresh dauert ca. 23 s, bei 5 °C ca. 55 s
}

void loop() {}
```

Die Temperatur wählt beim 4,2" die Ansteuerkurve. Nicht jedes Exemplar wird bei 25 °C satt schwarz, eines brauchte 5 °C.

### Für alle Klassen

- Farben: `EPD_WHITE`, `EPD_BLACK`, `EPD_RED`
- Querformat, Flexkabel unten (beim 5,81" und 2,66" BWRY: rechts), (0,0) oben links. `setRotation()` wie bei GFX.
- `setTemperature()` übergibt die Umgebungstemperatur an den Chip (Standard 25 °C, beim 5,81" −15 bis 60 °C).
- `begin()` liest die Chip-ID, `chipId()` liefert sie, `idOk()` meldet, ob sie passt. Ohne passende Chip-ID sendet `display()` nichts ([Hochspannung nur bei erkanntem Panel](#hochspannung-nur-bei-erkanntem-panel)). `skipIdCheck()` vor `begin()` schaltet die Prüfung ab, auf eigenes Risiko.
- `readChipId()` liest die Antwort auf `0x70` neu, `lastRefreshMs()` liefert die Dauer des letzten Refresh.
- `setBusyCallback(fn, ctx)` ersetzt das `delay(10)` beim Warten auf BUSY durch eine eigene Funktion, z. B. Light Sleep während des Refresh im Akkubetrieb. Sie sollte höchstens etwa 1 s warten, Timeout und BUSY prüft der Treiber weiter selbst. Ab Version 2.1.0.
- `EpdPins::busyPullup = true` schaltet den internen Pull-up an BUSY ein, für Boards ohne eigenen Pull-up (z. B. Seengreat mit ausgelötetem R2). Ab Version 2.1.0.
- Zwei Bildpuffer im RAM: 2 × 48 000 Byte (7,4"), 2 × 23 040 Byte (5,81"), 2 × 33 600 Byte (5,65"), 2 × 15 000 Byte (4,2").

## Demos

Jede Demo ist ein eigenes PlatformIO-Projekt mit beiden Board-Umgebungen:

```
cd examples/Demo74      # oder examples/Demo581, examples/Demo565, examples/Demo42
pio run -e esp32dev -t upload -t monitor    # Seengreat: -e esp32c6
```

Im seriellen Monitor (115200 Baud): `d` zeichnet die Demo neu, `c` reinigt das Panel. Demo581 gibt mit `o` zusätzlich das OTP aus.

## ESPHome (Vorschau)

Für Home Assistant gibt es alle Panels auch als ESPHome-Display.

| `model` | Panel | Getestet |
|---|---|---|
| `5.65in` | 5,65", 600 × 448 | Waveshare-Board, ESPHome 2026.11.1 |
| `7.4in` | 7,4", 800 × 480 | Waveshare-Board, ESPHome 2026.11.1 |
| `7.4in-bwry` | 7,4" BWRY, 800 × 480, Schwarz/Weiß/Rot/Gelb | Waveshare-Board, ESPHome 2026.11.1 |
| `2.66in-bwry` | 2,66" BWRY, 296 × 152, Schwarz/Weiß/Rot/Gelb (experimentell) | Waveshare-Board, ESPHome 2026.11.1 |
| `4.2in` | 4,2", 400 × 300 | Waveshare-Board und Seengreat ESP32-C6, ESPHome 2026.11.1 |
| `5.81in` | 5,81", 720 × 256, beide Varianten (erkannt am OTP) | E2581JS0G1 am Waveshare-Board, ESPHome 2026.11.1; E2581JS061 nur im Signalvergleich, weil kein Panel da ist |

| Demo | Home Assistant | LVGL |
|---|---|---|
| ![ESPHome-Demo auf dem 4,2"](doc/esphome-42.jpg) | ![Home-Assistant-Beispiel auf dem 4,2"](doc/esphome-42-ha.jpg) | ![LVGL-Beispiel auf dem 4,2"](doc/esphome-42-lvgl.jpg) |

![ESPHome-Demo auf dem 5,81"](doc/esphome-581.jpg)

![LVGL-Beispiel auf dem 5,81"](doc/esphome-581-lvgl.jpg)

![ESPHome-Demo auf dem 7,4" BWRY](doc/esphome-74y.jpg)

<img src="doc/esphome-266y.jpg" alt="ESPHome-Demo auf dem 2,66-Zoll-BWRY-Panel" width="512">

```yaml
external_components:
  - source: github://DocBigs-Lab/ses-imagotag-bwr-epaper
    components: [ses_epaper]

display:
  - platform: ses_epaper
    model: 5.65in
    clk_pin: GPIO13
    mosi_pin: GPIO14
    cs_pin: GPIO15
    dc_pin: GPIO27
    reset_pin: GPIO26
    busy_pin: GPIO25
    temperature: 25          # -40 bis 87 °C, beim 4,2", 7,4" BWRY und 2,66" BWRY 0 bis 50 °C, beim 5,81" E2581JS061 -15 bis 60 °C
    update_interval: 15min   # mindestens 60 s
    lambda: |-
      it.print(20, 20, id(font1), Color(255, 0, 0), "Hallo");
    on_refresh_done:         # z. B. für deep_sleep.enter
      - logger.log: "fertig"
```

Beispiele je Panel in `examples/ESPHome74/`, `examples/ESPHome74Y/`, `examples/ESPHome266Y/`, `examples/ESPHome565/`, `examples/ESPHome42/` und `examples/ESPHome581/`:

| Datei | Inhalt |
|---|---|
| `ses-epaper-…yaml` | Demo: Titelleiste, alle Farben des Panels, QR-Code zum Projekt, Laufzeit. Beim 5,81" mit eigenem Layout für das flache Format. Beim 7,4" BWRY und 2,66" BWRY gibt es nur diese Demo. |
| `ses-epaper-…-ha.yaml` | Nicht bei den BWRY-Panels. Wetter und Raumklima aus Home Assistant: Datum, Wettersymbol, Außentemperatur, Innentemperatur, Luftfeuchte. Rot markiert Werte außerhalb des Wohlfühlbereichs. Die Entity-IDs stehen oben unter `substitutions`. |
| `ha-aenderung.yaml` | Nicht bei den BWRY-Panels. Optionales Paket zum Home-Assistant-Beispiel: zeichnet zusätzlich neu, sobald sich der Wetterzustand ändert oder ein Wert über eine Schwelle hinaus abweicht (Standard 0,5 °C, 3 % Luftfeuchte, frühestens 5 Minuten nach dem letzten Bild). Einbinden mit `packages: aenderung: !include ha-aenderung.yaml`, die Zeilen stehen auskommentiert im Beispiel. |
| `ses-epaper-…-lvgl.yaml` | Nur 4,2", 5,65" und 5,81": dieselben Daten mit [LVGL](https://esphome.io/components/lvgl/) gezeichnet, Innentemperatur als Bogen, Luftfeuchte als Balken. |

Eigene Layouts lassen sich mit [extras/preview/](extras/preview/) am Rechner als Bild ansehen, ohne Panel. Das Home-Assistant-Beispiel nutzt dieselbe `lambda` für alle Panels, die Demo bei allen außer dem 5,81". Positionen sind relativ zur Panelgröße, nur die Schriftgrößen stehen je Panel in den `substitutions`. Das Home-Assistant-Beispiel baut das Bild neu auf, sobald Home Assistant verbunden ist, und danach alle 15 Minuten, mit `ha-aenderung.yaml` zusätzlich bei spürbaren Änderungen.

- Farben wie bei den ESPHome-eigenen E-Paper-Treibern (`epaper_spi`): hell wird weiß, dunkel schwarz, überwiegend rot wird rot. `COLOR_ON` ist also **weiß**. Schwarz und Rot am besten als `color:` anlegen. Beim 7,4" BWRY wird zusätzlich gelb, was hell in Rot und Grün und dunkel in Blau ist (`hex: "FFFF00"`).
- Der Bildaufbau blockiert nicht. ESPHome arbeitet ihn in kleinen Schritten in `loop()` ab, WLAN und API bleiben während der rund 30 s erreichbar. Ein `update()` während eines laufenden Refresh wird danach nachgeholt.
- CLK und DIN steuert die Komponente selbst (Bit-Bang), ein `spi:`-Block ist nicht nötig. Über DIN liest die Komponente beim Start die Chip-ID und beim 5,65" das OTP. Beides steht im Log.
- Ohne `lambda` und `pages` zeigt das Panel ein Testbild, außer LVGL zeichnet hinein.
- LVGL: Display ohne `lambda` und ohne `update_interval` anlegen (steht dann auf `never`), in `lvgl:` `update_when_display_idle: true` setzen. Jede sichtbare Änderung löst einen vollen Refresh aus, deshalb Werte gesammelt setzen und keine Animationen. Farben der LVGL-Themes wie Blau werden weiß, Farben also ausdrücklich setzen. LVGL braucht einen eigenen Zeichenpuffer, in ESPHome mindestens 1/8 des Bildes (`buffer_size` unter 19 % wird zu 12,5 %): 60 KB beim 4,2" (25 %), 46 KB beim 5,81", 67 KB beim 5,65", 96 KB beim 7,4". Zusammen mit den Bildebenen reicht ein ESP32 ohne PSRAM wie das Waveshare-Board beim 7,4" nicht mehr, der ESP32 stürzt beim Start ab (kein Speicher für WLAN). LVGL am 7,4" also nur mit PSRAM. Siehe `ses-epaper-…-lvgl.yaml`.
- Ohne PSRAM belegt der Bildpuffer 67 200 Byte (5,65"), 96 000 Byte (7,4") bzw. 30 000 Byte (4,2") RAM.
- Neustart oder Deep Sleep während eines Refresh: Die Komponente führt den Refresh erst zu Ende (siehe [Wichtig: Strom nicht während des Bildaufbaus trennen](#wichtig-strom-nicht-während-des-bildaufbaus-trennen)). Ein OTA-Update meldet dabei wie gewohnt Erfolg, das Gerät startet nur später neu.
- Ein- und Ausschalten der Hochspannung laufen am Stück mit den Wartezeiten des Arduino-Treibers. ESPHome meldet dabei „took a long time“ (etwa 1 s, beim 4,2" etwa 0,2 s). Das ist gewollt.
- Nur 4,2": `temperature` wählt die Ansteuerkurve. Bleibt Schwarz grau, einen niedrigeren Wert nehmen (siehe [Geisterbilder](#geisterbilder)).
- Nur 7,4": `dctl: 0x00` für Panels mit IST7232, Standard `0x08` (IST7236), wie `setDctl()`.
- Passt die Chip-ID nicht zu `model`, bleibt die Komponente gesperrt, ohne Bildaufbau. `skip_id_check: true` schaltet die Prüfung ab, auf eigenes Risiko ([Hochspannung nur bei erkanntem Panel](#hochspannung-nur-bei-erkanntem-panel)).

## Geisterbilder

Gebrauchte Panels zeigen nach dem ersten Bild oft noch einen Schatten des alten Etiketts. Mehrere Reinigungsrunden (ganze Fläche schwarz, rot, weiß) entfernen ihn so weit wie möglich. Die Demos machen das mit `c`.

Nicht jedes ausgebaute Panel ist in Ordnung. Ein 5,65" zeigte nur blasse Farben und wurde mit jedem Test schlechter, obwohl der Ablauf stimmte und ein zweites Exemplar am selben Board sauber lief. Beim 4,2" sah ein Exemplar zuerst ähnlich aus (Schwarz grau), wurde aber mit einer niedrigeren Temperatur satt schwarz. Deshalb bei blassen Farben zuerst die Temperatur senken, dann ein anderes Exemplar probieren. Beim Ausbau aus dem Preisschild das Flexkabel nicht knicken und das Panel am Glas halten. Ein beschädigter Übergang zwischen Flexkabel und Glas zeigt sich als blasse Farben, Streifen oder ein Bild, das sich nicht mehr ändert.

## Inhalt

| Ordner | Inhalt |
|---|---|
| [src/](src/) | Bibliothek: `EpdCommon.h` (Farben, Pins), `Epd74`, `Epd74Y`, `Epd266Y`, `Epd581`, `Epd565`, `Epd42`, `SesDemo.h` (Demobilder der Beispiele, Logo und QR-Code in `src/demo/`) |
| [examples/Demo74/](examples/Demo74/) | Demo 7,4" mit Logo und Reinigung |
| [examples/Demo74Y/](examples/Demo74Y/) | Demo 7,4" BWRY mit Logo und Reinigung in vier Farben |
| [examples/Demo266Y/](examples/Demo266Y/) | Demo 2,66" BWRY (experimentell) mit Reinigung in vier Farben |
| [examples/Demo581/](examples/Demo581/) | Demo 5,81" mit Logo, Reinigung und OTP-Ausgabe (`o`) |
| [examples/Demo565/](examples/Demo565/) | Demo 5,65" mit Logo und Reinigung |
| [examples/Demo42/](examples/Demo42/) | Demo 4,2" mit Logo, Reinigung und Temperaturwahl (`t`) |
| [components/ses_epaper/](components/ses_epaper/) | ESPHome-Komponente (Vorschau, alle Panels) |
| [examples/ESPHome565/](examples/ESPHome565/), [examples/ESPHome74/](examples/ESPHome74/), [examples/ESPHome74Y/](examples/ESPHome74Y/), [examples/ESPHome266Y/](examples/ESPHome266Y/), [examples/ESPHome42/](examples/ESPHome42/), [examples/ESPHome581/](examples/ESPHome581/) | ESPHome-Beispiele 5,65", 7,4", 7,4" BWRY, 2,66" BWRY, 4,2" und 5,81" |
| [extras/preview/](extras/preview/) | Vorschau für ESPHome-Layouts: rendert eine YAML am Rechner als Bild, ohne Panel |
| [extras/trace/](extras/trace/) | Signalvergleich Arduino-Treiber gegen ESPHome-Komponente am nachgebildeten Panel (läuft auf dem Rechner) |
| [extras/diagnose/](extras/diagnose/) | Diagnosefirmware: Panel erkennen, OTP lesen, Testbilder; fertige `.bin` in `bin/` |
| [CHANGELOG.md](CHANGELOG.md) | Änderungen je Version |
| [doc/](doc/) | Panels (7,4", 7,4" BWRY, 2,66" BWRY, 5,81", 5,65", 4,2"), Boards, Diagnose-Anleitung, Befehlsfolgen, Fehlersuche |

## Umstieg von 1.x

Bis Version 1.1.0 hießen Repo und Bibliothek `ses-imagotag-7in4-bwr-epaper` bzw. `Epd74`. Der Code ist kompatibel, `Epd74Pins` gibt es weiterhin. Anzupassen ist nur die URL in `lib_deps`.

## Anwendung

Referenzprojekt zur Bibliothek ist die Wetterstation [SES-imagotag-E-Paper-Weather](https://github.com/DocBigs-Lab/SES-imagotag-E-Paper-Weather). Sie läuft mit einer Firmware auf allen vier Panels, erkennt das Panel selbst und wird im Browser eingerichtet. Die Akku-Variante für den Seengreat C6 nutzt Deep Sleep und den Busy-Callback. Neue Funktionen der Bibliothek laufen dort zuerst im Dauerbetrieb.

Weitere Projekte:

- [esp32-epaper74-weather-station](https://github.com/DocBigs-Lab/esp32-epaper74-weather-station): Wetterstation mit Open-Meteo auf dem 7,4"-Panel
- [esp32c6-epaper-weather-calendar](https://github.com/DocBigs-Lab/esp32c6-epaper-weather-calendar): Wetter und Termine auf dem 4,2"-Panel, Seengreat C6 mit Akku

## Lizenz

MIT, siehe [LICENSE](LICENSE). Die Befehlsfolge des 7,4"-Panels stammt aus [PervasiveDisplays/EPD_Driver_GU_mid](https://github.com/PervasiveDisplays/EPD_Driver_GU_mid), die des 5,65"-Panels folgt [PervasiveDisplays/EPD_Driver_GU_large](https://github.com/PervasiveDisplays/EPD_Driver_GU_large) und der Pervasive-Doku (beide © Pervasive Displays Inc., BSD-Lizenz). Der Ablauf des 5,81"-Panels folgt der Pervasive-Doku, die Abweichungen der Treiber-Generation 06 sind mit [PervasiveDisplays/Pervasive_Wide_Medium](https://github.com/PervasiveDisplays/Pervasive_Wide_Medium) abgeglichen. Deren Hinweis steht ebenfalls in `LICENSE`.
