# Vorschau für ESPHome-Layouts

Rendert eine ESPHome-YAML für `ses_epaper` auf dem Rechner als Bild, ohne Panel und ohne 30 s Refresh. Gedacht zum Entwerfen eigener Layouts.

Die YAML läuft dafür mit ESPHome auf der Plattform `host`. Statt des Panels zeichnet ein Vorschau-Display ([components/ses_preview/](components/ses_preview/)) in Weiß, Schwarz und Rot. Es ordnet die Farben genauso zu wie `ses_epaper`: hell wird weiß, dunkel schwarz, überwiegend rot wird rot. Schriften, Symbole, QR-Codes und die `lambda` sind dieselben wie auf dem Gerät.

## Aufruf

Braucht ESPHome (`pip install esphome` oder `brew install esphome`) und einen C++-Compiler. Unter macOS wandelt `sips` das Bild nach PNG um, unter Linux ImageMagick (`magick` oder `convert`). Ohne Umwandler bleibt es eine PPM-Datei.

```
cd extras/preview
./render.sh ../../examples/ESPHome74/ses-epaper-74.yaml demo74
./render.sh ../../examples/ESPHome74/ses-epaper-74-ha.yaml wetter74 \
    aussen_temp=-1.3 innen_temp=20.1 innen_feuchte=51 wetter_zustand=partlycloudy
```

Das Bild liegt danach in `out/NAME.png`. Der erste Aufruf dauert etwas länger, weil ESPHome Schriften lädt und alles baut.

## Was umgebaut wird

[make_preview.py](make_preview.py) erzeugt aus der YAML eine Vorschau-YAML in `out/`. Die Original-YAML bleibt unverändert.

- `esp32:` wird zu `host:`. `wifi`, `api`, `ota`, `interval` und `packages` fallen weg.
- `display: platform: ses_epaper` wird zu `ses_preview` mit derselben `lambda`. Die Größe kommt aus `model`.
- Sensoren und Text-Sensoren mit `platform: homeassistant` werden Template-Sensoren mit festen Werten. Die Werte gibt man als `id=wert` an. Ohne Wert bleibt ein Sensor leer, und das Layout zeigt „--“.
- `time: platform: homeassistant` wird die Uhrzeit des Rechners.
- Die Aktionen aus `on_time_sync` laufen beim Start, mit 2 s statt der angegebenen Wartezeit. Die Rechner-Uhr löst `on_time_sync` nicht aus.
- `lvgl:` bleibt erhalten. LVGL zeichnet ins Vorschau-Display, gespeichert wird das erste Bild, das LVGL anstößt.

Erkannt werden die Modelle `7.4in`, `5.65in`, `5.81in` und `4.2in`.

## Grenzen

- `millis()` zählt auf dem Rechner nicht ab dem Start. Eine angezeigte Laufzeit ist in der Vorschau deshalb unsinnig groß.
- Gezeigt wird das zweite Bild nach dem Start, damit die Template-Sensoren ihre Werte haben. Bei LVGL das erste.
- Wie Rot und Schwarz auf dem echten Panel wirken, hängt vom Exemplar und der Temperatur ab. Die Vorschau zeigt nur die Aufteilung der Pixel.
