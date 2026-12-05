#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 DocBigs-Lab
#
# Rendert ein ses_epaper-Beispiel auf dem Rechner als Bild, ohne Panel.
#   ./render.sh BEISPIEL.yaml NAME [id=wert ...]
# Beispiel:
#   ./render.sh ../../examples/ESPHome74/ses-epaper-74-ha.yaml wetter74 \
#       aussen_temp=-1.3 innen_temp=20.1 innen_feuchte=51 wetter_zustand=partlycloudy
# Ergebnis: out/NAME.png (oder out/NAME.ppm, wenn kein Umwandler da ist).
# Werte fuer Home-Assistant-Sensoren gibt man als id=wert an, sonst "--".
set -u
P=$(cd "$(dirname "$0")" && pwd)
[ $# -ge 2 ] || { sed -n '5,12p' "$0"; exit 2; }
src=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); name="$2"; shift 2
OUT="$P/out"; mkdir -p "$OUT"
python3 "$P/make_preview.py" "$src" "$OUT/$name.yaml" "$OUT/$name.ppm" "$@" || exit 1
cd "$OUT" && rm -f "$name.ppm"
if ! esphome compile "$name.yaml" > "$name.log" 2>&1; then
  grep -E "ERROR|error" "$name.log" | head -20
  echo "Build fehlgeschlagen, siehe $OUT/$name.log"; exit 1
fi
prog=$(find .esphome/build -path "*/.pioenvs/*/program" -newer "$name.yaml" | head -1)
"$prog" > "$name.run.log" 2>&1 &
pid=$!
# Bild abwarten (Anzahl legt make_preview.py fest, siehe NAME.wait)
n=$(cat "$name.wait" 2>/dev/null || echo 2)
for i in $(seq 1 80); do
  [ "$(grep -c 'Bild geschrieben' "$name.run.log" 2>/dev/null)" -ge "$n" ] && break
  sleep 0.25
done
kill $pid 2>/dev/null
if command -v sips >/dev/null; then
  sips -s format png "$name.ppm" --out "$name.png" >/dev/null && echo "$OUT/$name.png"
elif command -v magick >/dev/null; then
  magick "$name.ppm" "$name.png" && echo "$OUT/$name.png"
elif command -v convert >/dev/null; then
  convert "$name.ppm" "$name.png" && echo "$OUT/$name.png"
else
  echo "$OUT/$name.ppm"
fi
