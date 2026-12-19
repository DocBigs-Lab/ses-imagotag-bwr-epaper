// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Demobild fuer das 7,4" Schwarz/Weiss/Rot/Gelb (Pervasive E2741QS0B3), 800 x 480.
// Gelb nur als Flaeche oder auf Schwarz: gelbe Schrift auf Weiss ist kaum lesbar.
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>

#include "../SesDemo.h"
#include "logo_440.h"
#include "qr.h"
#include "demo_draw.h"

namespace SesEpaper {

void drawDemo74Y(Adafruit_GFX &g) {
    g.fillScreen(EPD_WHITE);

    // Kopfzeile rot, darunter ein gelber Streifen
    g.fillRect(0, 0, 800, 64, EPD_RED);
    g.fillRect(0, 64, 800, 8, EPD_YELLOW);
    g.setFont(&FreeSansBold24pt7b);
    g.setTextColor(EPD_WHITE);
    g.setCursor(24, 48);
    g.print("Epd74Y");

    // Text
    g.setFont(&FreeSans12pt7b);
    g.setTextColor(EPD_BLACK);
    g.setCursor(24, 106);
    g.print("SES-imagotag 7,4\" BWRY  -  Pervasive E2741QS0B3, 800 x 480");
    g.setCursor(24, 136);
    g.print("Vier Farben: Schwarz, Weiss, Rot und Gelb");
    g.setTextColor(EPD_RED);
    g.setCursor(24, 166);
    g.print("github.com/DocBigs-Lab/ses-imagotag-bwr-epaper");

    // Formen in allen vier Farben
    g.fillCircle(100, 246, 56, EPD_BLACK);
    g.fillCircle(100, 246, 38, EPD_YELLOW);
    g.fillCircle(100, 246, 20, EPD_RED);
    g.fillRect(210, 190, 112, 112, EPD_YELLOW);
    g.drawRect(210, 190, 112, 112, EPD_BLACK);
    g.fillRect(234, 214, 64, 64, EPD_RED);
    g.fillTriangle(380, 302, 450, 190, 520, 302, EPD_BLACK);
    g.fillTriangle(412, 290, 450, 228, 488, 290, EPD_YELLOW);
    static const uint16_t LINE_COLORS[] = {EPD_BLACK, EPD_RED, EPD_YELLOW};
    for (int i = 0; i < 12; i++) {
        g.drawLine(580, 190 + i * 10, 770, 302 - i * 10, LINE_COLORS[i % 3]);
    }

    // Logo unten links, gelbe Schrift auf Schwarz in der Mitte, QR-Code rechts
    g.drawFastHLine(24, 322, 752, EPD_BLACK);
    drawLogo(g, 24, 340);
    g.fillRect(480, 360, 176, 72, EPD_BLACK);
    g.setFont(&FreeSansBold24pt7b);
    g.setTextColor(EPD_YELLOW);
    g.setCursor(520, 413);
    g.print("Gelb");
    drawQr(g, 677, 350, 3);

    g.drawRect(0, 0, 800, 480, EPD_BLACK);
}

}  // namespace SesEpaper
