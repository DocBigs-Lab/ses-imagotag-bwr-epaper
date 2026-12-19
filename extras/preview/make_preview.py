#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 DocBigs-Lab
"""Macht aus einer ses_epaper-Beispiel-YAML eine Vorschau-YAML fuer den Rechner.

Aufruf: make_preview.py BEISPIEL.yaml AUSGABE.yaml BILD.ppm [id=wert ...]

- esp32 -> host, wifi/api/ota/external_components entfernt
- display ses_epaper -> ses_preview mit gleicher lambda (Groesse aus model)
- sensor/text_sensor/time von Home Assistant -> feste Werte (id=wert)
- on_time_sync -> on_boot, LVGL bleibt erhalten
"""
import os
import re
import sys

SIZES = {"7.4in": (800, 480), "5.65in": (600, 448), "5.81in": (720, 256), "4.2in": (400, 300)}


def blocks(text):
    """Teilt in Top-Level-Bloecke (Schluessel, Text)."""
    out, cur, key = [], [], None
    for line in text.splitlines(keepends=True):
        m = re.match(r"^([A-Za-z_][\w]*):", line)
        if m:
            if cur:
                out.append((key, "".join(cur)))
            cur, key = [line], m.group(1)
        else:
            cur.append(line)
    if cur:
        out.append((key, "".join(cur)))
    return out


def list_items(block):
    """Teilt einen Listenblock in Kopfzeile und Eintraege ('  - ...')."""
    lines = block.splitlines(keepends=True)
    head, items, cur = lines[0], [], None
    for line in lines[1:]:
        if line.startswith("  - "):
            if cur is not None:
                items.append(cur)
            cur = line
        elif cur is not None:
            cur += line
    if cur is not None:
        items.append(cur)
    return head, items


def main():
    src, dst, ppm = sys.argv[1:4]
    werte = dict(a.split("=", 1) for a in sys.argv[4:])
    text = open(src, encoding="utf-8").read()
    subs = dict(re.findall(r'^  (\w+): "?([^"#\n]+?)"?\s*(?:#.*)?$', text.split("\nesphome:")[0], re.M))
    here = os.path.dirname(os.path.abspath(__file__))
    bl = blocks(text)
    lvgl = any(k == "lvgl" for k, _ in bl)
    # on_time_sync kommt auf dem Rechner nie: die Aktionen laufen stattdessen
    # beim Start, mit kurzer Wartezeit statt 10 s.
    on_boot = ""
    for key, blk in bl:
        if key == "time":
            m = re.search(r"\n    on_time_sync:\n((?:      .*\n|\s*\n)+)", blk)
            if m:
                acts = re.sub(r"delay: \d+s", "delay: 2s", m.group(1))
                on_boot = "  on_boot:\n    priority: -100\n    then:\n" + acts
    out = []
    for key, blk in bl:
        if key == "esphome":
            out.append(blk.rstrip("\n") + "\n" + on_boot + "\n")
            continue
        if key in ("wifi", "api", "ota", "esp32", "external_components", "packages"):
            if key == "esp32":
                out.append("host:\n\n")
            if key == "external_components":
                out.append(f"external_components:\n  - source:\n      type: local\n      path: {here}/components\n\n")
            continue
        if key == "time":
            out.append("time:\n  - platform: host\n    id: ha_zeit\n    timezone: Europe/Berlin\n\n")
            continue
        if key in ("sensor", "text_sensor"):
            head, items = list_items(blk)
            new = [head]
            for it in items:
                if "platform: homeassistant" not in it:
                    new.append(it)
                    continue
                i = re.search(r"id: (\w+)", it).group(1)
                v = werte.get(i, "nan" if key == "sensor" else "")
                if key == "sensor":
                    val = "NAN" if v == "nan" else v
                    new.append(f"  - platform: template\n    id: {i}\n    lambda: return {val};\n    update_interval: 1s\n")
                else:
                    new.append(f"  - platform: template\n    id: {i}\n    lambda: return {{\"{v}\"}};\n    update_interval: 1s\n")
            out.append("".join(new) + "\n")
            continue
        if key == "display":
            model = re.search(r"model: (\S+)", blk).group(1)
            model = subs.get(model.strip("${}"), model) if model.startswith("$") else model
            w, h = SIZES[model]
            lam = re.search(r"(    lambda: \|-\n(?:      .*\n|\s*\n)+)", blk)
            # Mit LVGL ohne lambda: LVGL zeichnet und stoesst update() an
            takt = "never" if lvgl and not lam else "3s"
            out.append(
                f"display:\n  - platform: ses_preview\n    id: epaper\n    width: {w}\n    height: {h}\n"
                f"    file: {ppm}\n    update_interval: {takt}\n{lam.group(1) if lam else ''}\n"
            )
            continue
        if key == "interval":
            continue
        out.append(blk)
    open(dst, "w", encoding="utf-8").write("".join(out))
    # Wie viele Bilder render.sh abwartet: mit LVGL das erste (nach dem Freigeben),
    # sonst das zweite (beim ersten sind Template-Sensoren evtl. noch leer)
    open(os.path.splitext(dst)[0] + ".wait", "w").write("1\n" if lvgl else "2\n")


if __name__ == "__main__":
    main()
