// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Demobild fuer das 4,2" (Pervasive E2417JS0D1), 400 x 300. Aus examples/Demo42 hierher verschoben,
// damit Beispiele und andere Firmware dasselbe Bild zeichnen.
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>

#include "../SesDemo.h"
#include "logo_280.h"
#include "qr.h"
#include "demo_draw.h"

namespace SesEpaper {

void drawDemo42(Adafruit_GFX &g) {
    g.fillScreen(EPD_WHITE);

    // Kopfzeile
    g.fillRect(0, 0, 400, 40, EPD_RED);
    g.setFont(&FreeSansBold12pt7b);
    g.setTextColor(EPD_WHITE);
    g.setCursor(14, 29);
    g.print("Epd42");
    g.setFont(&FreeSans9pt7b);
    g.setCursor(104, 27);
    g.print("UC8176-kompatibel, 400 x 300");

    // Text, Link zum Repo in Rot
    g.setTextColor(EPD_BLACK);
    g.setCursor(14, 62);
    g.print("SES-imagotag, Pervasive E2417JS0D1");
    g.setTextColor(EPD_RED);
    g.setCursor(14, 82);
    g.print("github.com/DocBigs-Lab/");
    g.setCursor(14, 102);
    g.print("ses-imagotag-bwr-epaper");

    // Formen
    g.fillCircle(52, 156, 38, EPD_BLACK);
    g.fillCircle(52, 156, 22, EPD_RED);
    g.drawRect(108, 116, 80, 80, EPD_BLACK);
    g.fillRect(120, 128, 56, 56, EPD_RED);
    g.fillTriangle(208, 196, 250, 116, 292, 196, EPD_BLACK);
    drawQr(g, 316, 123, 2);   // QR-Code zum Repo

    // Logo unten, mittig
    g.drawFastHLine(14, 206, 372, EPD_BLACK);
    drawLogo(g, (400 - LOGO_W) / 2, 214);

    g.drawRect(0, 0, 400, 300, EPD_BLACK);
}

}  // namespace SesEpaper
