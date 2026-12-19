// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Demobild fuer das 5,65" (Pervasive E2565JS0B1), 600 x 448. Aus examples/Demo565 hierher verschoben,
// damit Beispiele und andere Firmware dasselbe Bild zeichnen.
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>

#include "../SesDemo.h"
#include "logo_380.h"
#include "qr.h"
#include "demo_draw.h"

namespace SesEpaper {

void drawDemo565(Adafruit_GFX &g) {
    g.fillScreen(EPD_WHITE);

    // Kopfzeile
    g.fillRect(0, 0, 600, 56, EPD_RED);
    g.setFont(&FreeSansBold18pt7b);
    g.setTextColor(EPD_WHITE);
    g.setCursor(20, 40);
    g.print("Epd565");

    // Text
    g.setFont(&FreeSans12pt7b);
    g.setTextColor(EPD_BLACK);
    g.setCursor(20, 90);
    g.print("SES-imagotag VUSION 6.0 BWR, 600 x 448");
    g.setCursor(20, 118);
    g.print("Pervasive E2565JS0B1, IST7136");
    g.setTextColor(EPD_RED);
    g.setCursor(20, 146);
    g.print("github.com/DocBigs-Lab/ses-imagotag-bwr-epaper");

    // Formen
    g.fillCircle(80, 225, 50, EPD_BLACK);
    g.fillCircle(80, 225, 28, EPD_RED);
    g.drawRect(160, 175, 100, 100, EPD_BLACK);
    g.fillRect(176, 191, 68, 68, EPD_RED);
    g.fillTriangle(290, 275, 345, 175, 400, 275, EPD_BLACK);
    for (int i = 0; i < 10; i++) {
        g.drawLine(440, 175 + i * 11, 580, 275 - i * 11, i % 2 ? EPD_RED : EPD_BLACK);
    }

    // Logo unten links, QR-Code zum Repo rechts
    g.drawFastHLine(20, 300, 560, EPD_BLACK);
    drawLogo(g, 20, 318);
    drawQr(g, 481, 320, 3);

    g.drawRect(0, 0, 600, 448, EPD_BLACK);
}

}  // namespace SesEpaper
