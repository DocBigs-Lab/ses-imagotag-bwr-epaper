// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Demobild fuer das 7,4" (Pervasive E2741ES083), 800 x 480. Aus examples/Demo74 hierher verschoben,
// damit Beispiele und andere Firmware dasselbe Bild zeichnen.
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>

#include "../SesDemo.h"
#include "logo_440.h"
#include "qr.h"
#include "demo_draw.h"

namespace SesEpaper {

void drawDemo74(Adafruit_GFX &g) {
    g.fillScreen(EPD_WHITE);

    // Kopfzeile
    g.fillRect(0, 0, 800, 64, EPD_RED);
    g.setFont(&FreeSansBold24pt7b);
    g.setTextColor(EPD_WHITE);
    g.setCursor(24, 48);
    g.print("Epd74");

    // Text
    g.setFont(&FreeSans12pt7b);
    g.setTextColor(EPD_BLACK);
    g.setCursor(24, 100);
    g.print("SES-imagotag 7,4\" BWR  -  Pervasive E2741ES083, 800 x 480");
    g.setCursor(24, 130);
    g.print("Adafruit GFX: Text, Linien, Kreise, Flaechen");
    g.setTextColor(EPD_RED);
    g.setCursor(24, 160);
    g.print("Rot geht auch:  github.com/DocBigs-Lab/ses-imagotag-bwr-epaper");

    // Formen
    g.fillCircle(100, 240, 56, EPD_BLACK);
    g.fillCircle(100, 240, 32, EPD_RED);
    g.drawRect(210, 184, 112, 112, EPD_BLACK);
    g.fillRect(228, 202, 76, 76, EPD_RED);
    g.fillTriangle(380, 296, 450, 184, 520, 296, EPD_BLACK);
    for (int i = 0; i < 12; i++) {
        g.drawLine(580, 184 + i * 10, 770, 296 - i * 10, i % 2 ? EPD_RED : EPD_BLACK);
    }

    // Logo unten links, QR-Code zum Repo rechts
    g.drawFastHLine(24, 322, 752, EPD_BLACK);
    drawLogo(g, 24, 340);
    drawQr(g, 677, 350, 3);

    g.drawRect(0, 0, 800, 480, EPD_BLACK);
}

}  // namespace SesEpaper
