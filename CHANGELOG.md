# Changelog

Änderungen an der Bibliothek `SesEpaper` (bis 1.x: `ses-imagotag-7in4-bwr-epaper`). Versionen nach [Semantic Versioning](https://semver.org/lang/de/).

## 2.5.0 – 2026-12-19

### Neu

- **`Epd266Y`** (experimentell) für das 2,66" in Schwarz/Weiß/Rot/Gelb aus dem SES-imagotag V300 2.6 BWRY, Pervasive **E2266QS0F9** (Spectra 4, Chip-ID `83 02 01`, 296 × 152). Ablauf nach Pervasive_BWRY_Small für `266-QS-0F`, alle Registerwerte aus dem OTP (48 Byte). Hochspannung nur bei passender Chip-ID, OTP-Prüfbyte `A5` und 152 × 296 im OTP. 2 Bit je Pixel, Bildpuffer 11 248 Byte, Flexkabel rechts. An der Prüfstation (ESP32-S3 mit Waveshare E-Paper Driver HAT) geprüft: Weiß, Schwarz, Rot, Gelb, Testbild und Demo sauber, Refresh 22,4 s bei 23 °C. Demobild `SesEpaper::drawDemo266Y()` in `SesDemo.h`, Beispiel `examples/Demo266Y/`, Demo auch am Waveshare e-Paper ESP32 Driver Board und am Seengreat ESP32-C6 sauber (Refresh 22,5 s). Doku: `doc/panel-2.66-zoll-bwry.md`.
- ESPHome: `model: 2.66in-bwry` für das 2,66" BWRY (experimentell), gleicher Ablauf wie `Epd266Y`, Farben wie `7.4in-bwry`, `temperature` 0 bis 50 °C. Beispiel: `examples/ESPHome266Y/`. Am Waveshare ESP32 Driver Board getestet (ESPHome 2026.11.1): Chip-ID `0x830201`, OTP gültig, Bild sauber in allen vier Farben, Refresh 22,5 s, gesamt 23,5 s.

### Geändert

- **`Epd74Y` und ESPHome `7.4in-bwry`: Flexkabel jetzt unten**, wie beim 7,4" BWR (`Epd74`, `7.4in`). Bisher stand das Bild mit dem Kabel oben richtig. Wer das Panel so eingebaut hat, setzt `setRotation(2)` bzw. in ESPHome `rotation: 180`.

## 2.4.0 – 2026-12-19

### Neu

- ESPHome: `model: 7.4in-bwry` für das 7,4" BWRY (Pervasive E2741QS0B3), vier Farben, gleicher Ablauf wie `Epd74Y`. Gelb wird, was hell in Rot und Grün und dunkel in Blau ist, z. B. `hex: "FFFF00"`. `temperature` 0 bis 50 °C. Der Bildpuffer liegt wie beim 7,4" BWR in zwei Hälften zu 48 000 Byte, damit er ohne PSRAM Platz findet. Hängt BUSY vor Power on, wird ohne Hochspannung abgebrochen; hängt Power on, folgt kein Refresh, die Hochspannung wird trotzdem kontrolliert abgebaut. `on_refresh_done` kommt erst nach den 6 s Wartezeit. Beispiel: `examples/ESPHome74Y/`. Am Waveshare ESP32 Driver Board getestet (ESPHome 2026.11.1): Chip-ID `0x0D0401`, OTP gültig, Bild sauber in allen vier Farben, Refresh 22,8 s, gesamt 32,2 s, WLAN und API blieben erreichbar.

### Geändert

- **`Epd74Y`** folgt jetzt dem Ablauf, den Pervasive in Pervasive_BWRY_Medium für genau dieses Panel (741-QS-0B) verwendet. Bisher war er vom 4,37" aus Pervasive_BWRY_Small übernommen. Neu: `E6` vor `E0`, PSR erst mit OTP 26–27 und nach `61` mit OTP 17–18, `FF A5`/`EF`/`DC`–`DA`/`FF E3` einmal in der Init, Power on direkt nach den Bilddaten, kein zweiter `EF`-Block. Danach wird die Hochspannung kontrolliert abgebaut (`02 00`, `00 07 2B 01`, `FF A5`, `EE A0 1E`, `EE 00 00`, `FF E3`) und 6 s gewartet (`Epd74Y::STOP_WAIT_MS`), bevor die Panelversorgung abgeschaltet werden darf. `display()` kehrt deshalb etwa 6,4 s später zurück. Reset-Zeiten wie bei Pervasive. Am Panel geprüft (Prüfstation, ESP32-S3 mit Waveshare E-Paper Driver HAT): Weiß, Schwarz, Rot, Gelb, Testbild und Demo sauber, Refresh 22,8 s wie vorher, ganzer Bildaufbau 30,4 s. Demo74Y auch am Waveshare e-Paper ESP32 Driver Board und am Seengreat ESP32-C6 sauber, Refresh dort ebenfalls 22,8 s.

## 2.3.0 – 2026-12-18

### Neu

- **`Epd74Y`** für das 7,4" in Schwarz/Weiß/Rot/Gelb, Pervasive **E2741QS0B3** (Spectra 4, Chip-ID `0D 04 01`, 800 × 480). Der Ablauf stammt aus Pervasive_BWRY_Small für das 4,37" E2437QS0B, alle Registerwerte kommen aus dem OTP des Panels. Register, deren OTP-Wert `FF` ist (C3, FD, A8, C9), werden nicht geschrieben. Hochspannung nur bei passender Chip-ID, OTP-Prüfbyte `A5` und 480 × 800 im OTP; hängt BUSY vor Power on, bricht `display()` ohne Hochspannung ab. 2 Bit je Pixel, Bildpuffer 96 000 Byte, Flexkabel oben. Am Panel geprüft an einem ESP32-S3 mit Waveshare E-Paper Driver HAT: Weiß, Schwarz, Rot, Gelb und ein Testbild richtig, Refresh 22,8 s bei 23 °C. Demo auch am Waveshare e-Paper ESP32 Driver Board und am Seengreat C6 geprüft. Doku: `doc/panel-7.4-zoll-bwry.md`.
- Doku zum 7,4" BWRY: Abschnitt „Strombedarf mit WLAN“. In der Wetterstation am Seengreat C6 startete der ESP beim Einschalten der Hochspannung neu, solange das WLAN mit voller Leistung sendete. Mit 2 dBm während des Refresh läuft er durch (22,9 s).
- `EPD_YELLOW` in `EpdCommon.h` (Wert 3, wie in SolumEpaper).
- `SesEpaper::drawDemo74Y()` und Beispiel `examples/Demo74Y` (mit Reinigung in vier Farben).
- Doku: Waveshare E-Paper Driver HAT (Rev. 2.3) als drittes Board in README und `doc/boards.md`, getestet an einem ESP32-S3 mit allen Panels außer dem E2581JS061. Die Bibliothek kennt den PWR-Pin des HAT nicht, er muss vor `begin()` auf HIGH.
- `SesDemo.h`: Die Demobilder der Beispiele liegen jetzt in der Bibliothek, `SesEpaper::drawDemo42()`, `drawDemo565()`, `drawDemo581()` und `drawDemo74()` zeichnen sie in jedes `Adafruit_GFX` der passenden Größe. Logo und QR-Code liegen unter `src/demo/`. Die Beispiele rufen diese Funktionen auf und zeichnen dasselbe Bild wie vorher (Zeichenbefehle unverändert übernommen). Grund: Andere Firmware, etwa eine Prüfstation, kann die Demos zeigen, ohne den Code zu kopieren.

### Geändert

- Die gemeinsamen Typen aus `EpdCommon.h` (`EpdPins`, `epdPinsSeengreatC6()`, `EpdBusyCallback`, `EPD_BUSY_STABLE_MS`, `EPD_WHITE`/`EPD_BLACK`/`EPD_RED`) liegen jetzt im Namespace `SesEpaper`. Die bisherigen Namen bleiben über `using` gültig, bestehender Code baut unverändert. Grund: `SolumEpaper` hat ein eigenes `EpdPins` mit anderem Inhalt. In einer Firmware mit beiden Bibliotheken behielt der Linker nur eine Fassung von Konstruktor und `epdPinsSeengreatC6()`, ohne Fehlermeldung. Beide Bibliotheken zusammen gehen jetzt, solange jede Quelldatei nur eine der beiden einbindet. `extras/trace` liefert vorher und nachher dieselbe Ausgabe.

## 2.2.0 – 2026-12-05

### Neu

- **Hochspannung nur bei erkanntem Panel.** Bibliothek, ESPHome-Komponente und Diagnosefirmware schalten ein Panel nur ein, wenn seine Chip-ID (Antwort auf `0x70`) zum gewählten Panel passt, beim 5,65" und 5,81" zusätzlich das OTP. Vorher meldeten 4,2" und 7,4" (Bibliothek und ESPHome) sowie 5,65" und 5,81" (ESPHome) eine falsche Chip-ID nur als Warnung und bauten das Bild trotzdem auf. Bibliothek: `begin()` liest die Chip-ID und liefert `false`, wenn sie nicht passt; `display()` sendet dann nichts. Neu: `chipId()`, `idOk()`, `skipIdCheck()` (Notausgang für unbekannte Varianten, vor `begin()`), Konstanten `CHIP_ID` bzw. beim 5,81" `ID70_GEN06`/`ID70_GEN0G`. Die Demos hören bei falscher Chip-ID auf. ESPHome: Die Komponente wird bei falscher Chip-ID gesperrt (`mark_failed`), neue Option `skip_id_check`. Diagnosefirmware: Testbilder nur bei passender Chip-ID, die Versuche aus der Fehlersuche nur nach `!`. `extras/trace` prüft für alle Panels, dass bei falscher Chip-ID kein Byte an das Panel geht, und dass der Notausgang wirkt. Der Test „Neustart nach 560 ms“ läuft jetzt immer mit 16 ms `loop()`-Takt (vorher schlug er bei `make run GAP=1` fehl).
- `Epd581` unterstützt eine zweite Variante des 5,81": **E2581JS0G1** (Chip-ID `0x71385A`, erstes OTP-Byte `0x17`). Sie gehört zur Treiber-Familie des 5,65" und läuft mit dessen Ablauf (Reset- und Wartezeiten, DCTL 1 Byte, kein VCOM_CTRL, Temperaturcode T × 2 + `0x50`, beide Formate der Hochlauf-Tabelle). `begin()` erkennt die Variante am OTP, `isGen06()` meldet sie. Bild richtig herum mit dem Flexkabel rechts, wie beim E2581JS061 und im Preisschild. Am Waveshare ESP32 mit Demo581 getestet: Bild sauber, Refresh 46,1 s. Das E2581JS061 läuft unverändert, im Signalvergleich (`extras/trace`) sind seine Befehle gleich geblieben. Demo581 gibt die erkannte Generation aus. Doku: `doc/panel-5.81-zoll.md`.
- ESPHome: `model: 5.81in` für beide Varianten des 5,81", erkannt am OTP. Am Waveshare ESP32 mit ESPHome 2026.11.1 am E2581JS0G1 getestet: Chip-ID `0x71385A`, Refresh 46,2 s, gesamt 49,0 s. Das E2581JS061 ist nur im Signalvergleich geprüft, weil das Testpanel defekt ist. Beispiele: `examples/ESPHome581/` mit Demo (eigenes Layout für 720 × 256) sowie Wetter und Raumklima aus Home Assistant (`ses-epaper-581-ha.yaml`, gleiche `lambda` wie bei den anderen Panels, Schriftgrößen für 720 × 256) und dem Paket `ha-aenderung.yaml`. Das Home-Assistant-Beispiel am E2581JS0G1 mit Home Assistant 2026.11.3 getestet: erstes Bild 10 s nach der Zeitsynchronisierung, Refresh 46,2 s. Dazu ein LVGL-Beispiel (`ses-epaper-581-lvgl.yaml`) mit eigenem Layout: Bogen für die Innentemperatur, Luftfeuchte als Wert mit Balken daneben. LVGL-Puffer 46 KB, läuft am Waveshare-Board ohne PSRAM. Am E2581JS0G1 getestet: ein Refresh beim Start (46,2 s), kein zweiter.
- Diagnosefirmware erkennt das E2581JS0G1 an der Chip-ID.
- ESPHome am Seengreat ESP32-C6 getestet: 4,2" mit der Demo, Chip-ID `0x0007FF`, Refresh 22,6 s. Pins wie `epdPinsSeengreatC6()`, BUSY mit internem Pull-up, `board: esp32-c6-devkitc-1`, `flash_size: 4MB`.
- README und Panel-Seiten: neue Fotos aller Demos (JPEG, 1024 px) und Fotos der ESPHome-Beispiele (4,2": Demo, Home Assistant, LVGL; 5,81": Demo, LVGL).
- README: neuer Abschnitt „Wichtig: Strom nicht während des Bildaufbaus trennen“.
- ESPHome: Neustart während eines Refresh bricht ihn nicht mehr ab (OTA-Update, Neustart aus Home Assistant, Deep Sleep; alle laufen über `on_shutdown()`). Ist die Hochspannung noch nicht an, endet der Bildaufbau sofort. Ist sie an, laufen Refresh und Abschaltfolge erst zu Ende, danach startet das Gerät neu. Am 5,81" mit OTA-Update mitten im Refresh getestet: Update nach 19,7 s fertig und vom Client als erfolgreich gemeldet, Refresh danach normal beendet (45,6 s), Neustart nach 54 s, neue Firmware zeichnet normal. `extras/trace` prüft beide Fälle (Neustart mit und ohne Hochspannung).
- ESPHome-Beispiele: Die Home-Assistant-Beispiele zeigen unten links groß „ESPHome“, die LVGL-Beispiele „ESPHome + LVGL“, jeweils mit „ESP“ in Rot. So ist auf Fotos zu sehen, womit das Bild entstanden ist. Der Wettertext steht dafür jetzt oben über der Außentemperatur.
- `extras/trace`: vergleicht auch das 5,81" (beide Varianten, Start und Bildaufbau) mit den echten OTP-Inhalten. `extras/preview`: kennt `5.81in`.
- ESPHome-Komponente `ses_epaper` (Vorschau) in `components/ses_epaper/`, bisher für das 5,65" (`model: 5.65in`). Bildaufbau ohne Blockieren, CLK und DIN per Bit-Bang, OTP und Chip-ID beim Start, Trigger `on_refresh_done`. Getestet am Waveshare ESP32 mit ESPHome 2026.11.1: Chip-ID `0x71365A`, Refresh 30,6 s, gesamt 34,3 s, WLAN blieb verbunden. Beispiel: `examples/ESPHome565/`
- ESPHome: `model: 7.4in` für das 7,4", mit Option `dctl` wie `setDctl()`. Beispiel: `examples/ESPHome74/`. Mit dem aktuellen Stand am Waveshare ESP32 getestet: Chip-ID `0x71325A`, Bild korrekt, Refresh 27,7 s, gesamt 31,9 s. Beim ersten Test mit der Vorversion fiel ein anderes Panel aus: Es meldet noch die Chip-ID, zeigt aber auch mit dem Arduino-Treiber kein Bild mehr. Ursache ungeklärt (siehe unten).
- ESPHome: Ein- und Ausschalten der Hochspannung laufen am Stück mit den Wartezeiten des Arduino-Treibers. Vorher wurden die Rampen (2 ms je Stufe) auf den `loop()`-Takt von etwa 16 ms gedehnt. Das war die einzige Abweichung vom Arduino-Treiber, die der Signalvergleich fand. Blockiert ESPHome je Refresh etwa 1 s. Am 5,65" erneut getestet: Bild korrekt, Refresh 30,5 s, Einschalten blockiert 961 ms, Bilddaten mit ca. 920 kHz.
- ESPHome: `model: 4.2in` für das 4,2", `temperature` direkt in °C (0 bis 50) wie `setTemperature()`. Am Waveshare ESP32 getestet: Chip-ID `0x0007FF`, Bild korrekt, Refresh 22,8 s, gesamt 23,9 s. Beispiel: `examples/ESPHome42/`
- ESPHome-Beispiele neu gestaltet: Demo mit Titelleiste, Farbfeldern und QR-Code; dazu je Panel ein Beispiel mit Wetter und Raumklima aus Home Assistant (`ses-epaper-…-ha.yaml`). Das erste Bild kommt nach der ersten Zeitsynchronisierung durch Home Assistant, danach alle 15 Minuten. Am 4,2" mit Home Assistant getestet.
- ESPHome: funktioniert mit LVGL. Zeichnet LVGL ins Display, gibt es kein Testbild, und `update_interval` steht auf `never` (wie bei `epaper_spi`). Neues Beispiel `examples/ESPHome42/ses-epaper-42-lvgl.yaml`: Wetter und Raumklima aus Home Assistant mit LVGL-Widgets, startet pausiert und zeigt das erste Bild erst mit Werten. Am 4,2" mit Home Assistant getestet: Bild korrekt, ein Refresh beim Start, danach nur im 15-Minuten-Takt.
- ESPHome: LVGL-Beispiel auch für das 5,65" (`ses-epaper-565-lvgl.yaml`), Layout aus dem 4,2"-Beispiel skaliert. Am 5,65" mit Home Assistant getestet: ein Refresh beim Start (30,5 s), danach 103 744 Byte Heap frei. Kein LVGL-Beispiel für das 7,4": ESPHome legt für LVGL mindestens 1/8 des Bildes als Puffer an (96 KB), zusammen mit den Bildebenen (96 KB) stürzte der ESP32 ohne PSRAM beim Start ab, weil für WLAN kein Speicher mehr frei war.
- ESPHome: Zeichnet ein anderer ins Display (LVGL), gibt es nur dann einen Refresh, wenn sich seit dem letzten Bild ein Pixel geändert hat. LVGL 9 meldet jeden Lauf seines Zeichen-Timers als fertig, auch ohne Zeichnen. Das ergab nach dem ersten Bild einen zweiten Refresh mit gleichem Inhalt. Mit `lambda` oder `pages` ändert sich nichts.
- `extras/trace`: Makefile berücksichtigt Header-Abhängigkeiten.
- `extras/preview`: rendert auch LVGL-Beispiele. Aktionen aus `on_time_sync` laufen in der Vorschau beim Start.
- ESPHome: In den kritischen Abschnitten wird der Task-Watchdog gefüttert. Bleibt BUSY dort aus (falsches oder defektes Panel), lief vorher nach 5 s der Watchdog ab, das Gerät startete neu und fiel nach einem OTA-Update auf die alte Firmware zurück. Jetzt endet das Warten nach dem BUSY-Timeout mit einer Warnung.
- ESPHome-Beispiele mit Home Assistant: Das `interval` zeichnet erst, nachdem Home Assistant das erste Bild angestoßen hat. ESPHome führt ein `interval` schon 0 bis 5 s nach dem Start einmal aus. Dadurch kam vorher direkt nach dem Booten ein Bild ohne Werte und kurz danach ein zweites.
- ESPHome: optionales Paket `ha-aenderung.yaml` je Beispielordner. Es zeichnet zusätzlich neu, wenn sich der Wetterzustand ändert, eine Temperatur um 0,5 °C oder die Luftfeuchte um 3 Prozentpunkte abweicht oder ein Wert erscheint oder wegfällt. Frühestens 5 Minuten nach dem letzten Bild, nie während eines Refresh. Schwellen als `substitutions`. Am 4,2" mit Home Assistant getestet: Neues Bild bei geänderter Innentemperatur, Mindestabstand eingehalten.
- `extras/preview`: rendert ESPHome-YAMLs für `ses_epaper` am Rechner als Bild (ESPHome `host`, gleiche Farbzuordnung, feste Werte statt Home Assistant).
- `extras/trace`: Signalvergleich Arduino-Treiber gegen ESPHome-Komponente an einem nachgebildeten Panel, läuft auf dem Rechner. Für 5,65", 7,4" und 4,2" sind alle Befehle, Daten und RST identisch.
- ESPHome: Gemeinsame Basisklasse `SesEpaperBase` für Puffer, Farben, Schrittliste, Bit-Bang, BUSY und Chip-ID. Beim Start wird jetzt bei allen Modellen die Chip-ID gelesen und bei Abweichung gewarnt.

Kompatibilität: Bestehender Code läuft weiter, solange das angeschlossene Panel zur gewählten Klasse passt. Neu ist, dass `begin()` bei falscher Chip-ID `false` liefert und `display()` dann nichts sendet; für unbekannte Varianten gibt es `skipIdCheck()`. Die ESPHome-Komponente und die ESPHome-Beispiele sind vom PlatformIO-Paket ausgeschlossen.

## 2.1.1 – 2026-11-28

### Behoben

- Warten auf BUSY in allen Klassen: BUSY gilt erst als frei, wenn es 50 ms ununterbrochen HIGH ist (`EPD_BUSY_STABLE_MS`). Vorher beendete ein kurzer HIGH-Puls das Warten. Beim 5,81" mit Light Sleep im Busy-Callback (der ESP wacht bei BUSY HIGH sofort auf) brach dadurch der Refresh mittendrin ab, und die Hochspannung wurde während des Refresh abgeschaltet. Danach fiel das Testpanel aus; ob das die Ursache war, ist nicht geklärt.
- Getestet mit den Demos am 7,4" (27,7 s), 5,65" (30,4 s) und 4,2" (22,8 s) sowie knapp 15 Stunden mit der Wetterstation am 4,2" im Akkubetrieb. Das 5,81" ist ungetestet, weil das Testpanel defekt ist.

Bestehender Code läuft unverändert weiter. Jedes Warten auf BUSY dauert höchstens 50 ms länger.

## 2.1.0 – 2026-11-25

### Neu

- **`Epd581`** für das 5,81"-Panel aus dem Preisschild SES-imagotag VUSION 5.9 BWR GU110 (`EDG3-0590-A`), Pervasive E2581JS061, 720 × 256. Neuere Treiber-Generation 06 (Chip-ID `16 87 05`), alle Parameter aus dem OTP des Panels. Getestet am Waveshare ESP32 und am Seengreat ESP32-C6. Details: [doc/panel-5.81-zoll.md](doc/panel-5.81-zoll.md)
- `examples/Demo581` mit Logo, Reinigung (`c`) und OTP-Ausgabe (`o`)
- `EpdPins::busyPullup`: interner Pull-up an BUSY für Boards ohne eigenen Pull-up, z. B. Seengreat C6 mit ausgelötetem R2 für geringen Schlafstrom ([doc/boards.md](doc/boards.md#schlafstrom-akkubetrieb))
- `setBusyCallback(fn, ctx)` in allen Klassen: ersetzt beim Warten auf BUSY das `delay(10)`, z. B. für Light Sleep während des Refresh im Akkubetrieb

### Geändert

- Diagnosefirmware erkennt das 5,81"-Panel an der Chip-ID. Die BUSY-Prüfung wartet die Reset-Phase ab und meldet nicht mehr fälschlich „OFFEN“. Fertige `.bin` für beide Boards neu gebaut.
- README: Installation über PlatformIO-Registry und Arduino Library Manager, Hinweis auf den Adafruit-Blog
- Neue Fotos aller vier Panels

Bestehender Code läuft unverändert weiter. Ohne die neuen Einstellungen verhalten sich alle Klassen wie in 2.0.0.

## 2.0.0 – 2026-11-20

- Bibliothek heißt `SesEpaper`, Repo `ses-imagotag-bwr-epaper`. Klassen und Header sind unverändert, anzupassen ist nur `lib_deps`.
- **`Epd42`** für das 4,2"-Panel (Pervasive E2417JS0D1, UC8176-kompatibel, 400 × 300) mit einstellbarer Temperatur
- Demos als eigene PlatformIO-Projekte (`examples/Demo74`, `Demo565`, `Demo42`) mit Umgebungen für Waveshare ESP32 und Seengreat ESP32-C6
- `doc/boards.md`: Flexkabel, Schalter und Pins beider Boards
- Diagnosefirmware mit Anleitung ([doc/diagnose.md](doc/diagnose.md)) und fertigen `.bin` zum Flashen im Browser

## 1.1.0 – 2026-11-19

- **`Epd565`** für das 5,65"-Panel aus VUSION 6.0 (Pervasive E2565JS0B1, IST7136, 600 × 448), Parameter aus dem OTP des Panels
- `EpdCommon.h` mit gemeinsamen Farben, `EpdPins` und `epdPinsSeengreatC6()`. `Epd74Pins` bleibt als Alias erhalten.

## 1.0.0 – 2026-11-12

- **`Epd74`** für das 7,4"-Panel (Pervasive E2741ES083, IST7x32, 800 × 480), Adafruit GFX
