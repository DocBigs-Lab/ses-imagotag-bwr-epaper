// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Hilfen fuer die Demobilder. Nach logo_*.h und qr.h einbinden: nutzt deren
// Konstanten, die je Quelldatei eine andere Logogroesse haben koennen.
#pragma once

#include <Adafruit_GFX.h>

#include "../EpdCommon.h"

namespace SesEpaper {

// DocBigsLab-Logo: Haus-Icon rot, Schriftzug schwarz
static void drawLogo(Adafruit_GFX &g, int16_t x0, int16_t y0) {
    g.drawBitmap(x0 + LOGO_ICON_X, y0 + LOGO_ICON_Y, LOGO_ICON_BITS, LOGO_ICON_W, LOGO_ICON_H, EPD_RED);
    g.drawBitmap(x0 + LOGO_TEXT_X, y0 + LOGO_TEXT_Y, LOGO_TEXT_BITS, LOGO_TEXT_W, LOGO_TEXT_H, EPD_BLACK);
}

// QR-Code aus qr.h, jedes Modul als scale x scale Quadrat
static void drawQr(Adafruit_GFX &g, int16_t x0, int16_t y0, int16_t scale) {
    for (int16_t r = 0; r < QR_MODULES; r++) {
        for (int16_t c = 0; c < QR_MODULES; c++) {
            uint8_t b = pgm_read_byte(&QR_BITS[r * QR_BYTES_PER_ROW + c / 8]);
            if (b & (0x80 >> (c & 7))) g.fillRect(x0 + c * scale, y0 + r * scale, scale, scale, EPD_BLACK);
        }
    }
}

}  // namespace SesEpaper
