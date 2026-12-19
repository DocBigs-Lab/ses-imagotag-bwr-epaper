// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Demobild fuer das 5,81" (beide Generationen), 720 x 256. Aus examples/Demo581 hierher verschoben,
// damit Beispiele und andere Firmware dasselbe Bild zeichnen.
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>

#include "../SesDemo.h"
#include "logo_440.h"
#include "qr.h"
#include "demo_draw.h"

namespace SesEpaper {

static constexpr int16_t W = 720;
static constexpr int16_t H = 256;

void drawDemo581(Adafruit_GFX &g) {
    g.fillScreen(EPD_WHITE);

    // Kopfzeile
    g.fillRect(0, 0, W, 48, EPD_RED);
    g.setFont(&FreeSansBold18pt7b);
    g.setTextColor(EPD_WHITE);
    g.setCursor(70, 36);
    g.print("Epd581  -  720 x 256");

    // Lagemarken
    g.setFont(&FreeSans12pt7b);
    g.setTextColor(EPD_WHITE);
    g.setCursor(6, 32);
    g.print("OL");
    g.fillTriangle(48, 18, 48, 30, 60, 24, EPD_WHITE);
    g.fillRect(W - 40, H - 30, 40, 30, EPD_BLACK);
    g.setCursor(W - 36, H - 8);
    g.print("UR");

    // Logo links, Formen rechts
    drawLogo(g, 10, 70);
    g.fillCircle(530, 140, 50, EPD_BLACK);
    g.fillCircle(530, 140, 28, EPD_RED);
    drawQr(g, 600, 88, 3);   // QR-Code zum Repo

    g.setTextColor(EPD_BLACK);
    g.setCursor(10, 220);
    g.print("Schwarz, ");
    g.setTextColor(EPD_RED);
    g.print("Rot");
    g.setTextColor(EPD_BLACK);
    g.print(" und Weiss");
    g.setFont(&FreeSans9pt7b);
    g.setTextColor(EPD_RED);
    g.setCursor(10, 244);
    g.print("github.com/DocBigs-Lab/ses-imagotag-bwr-epaper");

    g.drawRect(0, 0, W, H, EPD_BLACK);
}

}  // namespace SesEpaper
