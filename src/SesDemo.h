// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Demobilder der Beispiele: Kopfzeile, Text, Formen, DocBigsLab-Logo und
// QR-Code zum Repository. Zeichnen nur in den Puffer, display() ruft der
// Aufrufer. Erwartet Drehung 0 und die Groesse des jeweiligen Panels.
#pragma once

#include <Adafruit_GFX.h>

namespace SesEpaper {

void drawDemo42(Adafruit_GFX &g);    // Epd42,  400 x 300
void drawDemo565(Adafruit_GFX &g);   // Epd565, 600 x 448
void drawDemo581(Adafruit_GFX &g);   // Epd581, 720 x 256 (beide Generationen)
void drawDemo74(Adafruit_GFX &g);    // Epd74,  800 x 480
void drawDemo74Y(Adafruit_GFX &g);   // Epd74Y, 800 x 480, vier Farben
void drawDemo266Y(Adafruit_GFX &g);  // Epd266Y, 296 x 152, vier Farben

}  // namespace SesEpaper
