// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Demobild fuer das 2,66" Schwarz/Weiss/Rot/Gelb (Pervasive E2266QS0F9), 296 x 152.
// Ohne Logo (zu gross fuer das Panel). Gelb nur als Flaeche oder auf Schwarz.
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>

#include "../SesDemo.h"
#include "../EpdCommon.h"
#include "qr.h"

namespace SesEpaper {

// Wie drawQr() in demo_draw.h; das setzt ein Logo voraus, das hier fehlt.
static void drawQr266(Adafruit_GFX &g, int16_t x0, int16_t y0, int16_t scale) {
    for (int16_t r = 0; r < QR_MODULES; r++) {
        for (int16_t c = 0; c < QR_MODULES; c++) {
            uint8_t b = pgm_read_byte(&QR_BITS[r * QR_BYTES_PER_ROW + c / 8]);
            if (b & (0x80 >> (c & 7))) g.fillRect(x0 + c * scale, y0 + r * scale, scale, scale, EPD_BLACK);
        }
    }
}

void drawDemo266Y(Adafruit_GFX &g) {
    g.fillScreen(EPD_WHITE);

    // Kopfzeile rot, darunter ein gelber Streifen
    g.fillRect(0, 0, 296, 32, EPD_RED);
    g.fillRect(0, 32, 296, 4, EPD_YELLOW);
    g.setFont(&FreeSansBold12pt7b);
    g.setTextColor(EPD_WHITE);
    g.setCursor(8, 25);
    g.print("Epd266Y");
    g.setFont(&FreeSans9pt7b);
    g.setCursor(186, 23);
    g.print("2,66\" BWRY");

    // Text links, QR-Code rechts
    g.setTextColor(EPD_BLACK);
    g.setCursor(8, 56);
    g.print("Pervasive E2266QS0F9");
    g.setCursor(8, 76);
    g.print("296 x 152, vier Farben");
    drawQr266(g, 224, 44, 2);

    // Formen in allen vier Farben
    g.fillCircle(32, 116, 26, EPD_BLACK);
    g.fillCircle(32, 116, 17, EPD_YELLOW);
    g.fillCircle(32, 116, 8, EPD_RED);
    g.fillRect(70, 92, 48, 48, EPD_YELLOW);
    g.drawRect(70, 92, 48, 48, EPD_BLACK);
    g.fillRect(84, 106, 20, 20, EPD_RED);
    g.fillTriangle(128, 140, 154, 92, 180, 140, EPD_BLACK);
    g.fillTriangle(140, 134, 154, 108, 168, 134, EPD_YELLOW);

    // Gelbe Schrift auf Schwarz unter dem QR-Code
    g.fillRect(190, 114, 100, 32, EPD_BLACK);
    g.setFont(&FreeSansBold12pt7b);
    g.setTextColor(EPD_YELLOW);
    g.setCursor(212, 138);
    g.print("Gelb");

    g.drawRect(0, 0, 296, 152, EPD_BLACK);
}

}  // namespace SesEpaper
