// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Befehlsfolge abgeleitet von PervasiveDisplays/EPD_Driver_GU_mid,
// Copyright (c) 2012-2021 Pervasive Displays Inc. (BSD-Lizenz, Hinweis in LICENSE).
// Treiber fuer SES-imagotag 7,4" BWR (Pervasive E2741ES083, Treiberchip IST7x32).
// Ablauf nach PervasiveDisplays/EPD_Driver_GU_mid. Boards: doc/boards.md
// Details: doc/panel-7.4-zoll.md
#pragma once

#include <Adafruit_GFX.h>
#include <Arduino.h>
#include <SPI.h>

#include "EpdCommon.h"

using Epd74Pins = EpdPins;   // alter Name, bleibt gueltig

class Epd74 : public Adafruit_GFX {
public:
    static constexpr int16_t  WIDTH_PX  = 800;   // Querformat, Flexkabel unten
    static constexpr int16_t  HEIGHT_PX = 480;
    static constexpr uint32_t PLANE_BYTES = (uint32_t)WIDTH_PX * HEIGHT_PX / 8;

    explicit Epd74(const Epd74Pins &pins = Epd74Pins());
    ~Epd74();

    static constexpr uint32_t CHIP_ID = 0x71325A;   // Antwort auf 0x70

    // Speicher anlegen, Pins und SPI einrichten, Chip-ID lesen. false, wenn kein
    // Speicher frei ist oder die Chip-ID nicht passt (idOk() unterscheidet).
    // Ohne passende Chip-ID sendet display() nichts: Die Hochspannung bleibt aus.
    bool begin();

    // Notausgang fuer unbekannte Varianten, auf eigenes Risiko: Chip-ID nicht
    // pruefen. Vor begin() aufrufen.
    void skipIdCheck(bool skip = true) { _skipIdCheck = skip; }

    // true, wenn begin() die passende Chip-ID gelesen hat (oder die Pruefung aus ist).
    bool idOk() const { return _idOk; }

    // In begin() gelesene Chip-ID.
    uint32_t chipId() const { return _chipId; }

    // Chip-ID per Befehl 0x70 (24 Bit) neu lesen. Erwartet: CHIP_ID.
    uint32_t readChipId();

    // Temperatur fuer die Ansteuerung, -40 bis 87 Grad C (Standard 25).
    void setTemperature(float celsius);

    // DCTL-Wert: 0x08 (IST7236, Standard) oder 0x00 (IST7232).
    void setDctl(uint8_t dctl) { _dctl = dctl; }

    // Puffer an das Panel senden und Refresh ausfuehren (dauert ca. 28 s).
    // false bei BUSY-Timeout oder ohne erfolgreiches begin() (dann wird nichts gesendet).
    bool display();

    // Dauer des letzten Refresh in ms.
    uint32_t lastRefreshMs() const { return _lastRefreshMs; }

    // Statt delay(10) beim Warten auf BUSY aufrufen, z. B. fuer Light Sleep
    // waehrend des Refresh. nullptr = wieder delay(10).
    void setBusyCallback(EpdBusyCallback cb, void *ctx = nullptr) {
        _busyCb = cb;
        _busyCtx = ctx;
    }

    // Adafruit_GFX
    void drawPixel(int16_t x, int16_t y, uint16_t color) override;
    void fillScreen(uint16_t color) override;

private:
    void sendCommand(uint8_t index, const uint8_t *data, uint32_t len);
    void sendCommand(uint8_t index, std::initializer_list<uint8_t> data);
    bool waitWhileBusy(uint32_t timeoutMs);
    void hardwareReset();
    void dcdcSoftStart();
    void dcdcSoftShutdown();

    Epd74Pins _pins;
    SPIClass *_spi = &SPI;
    SPISettings _spiSettings{4000000, MSBFIRST, SPI_MODE0};
    uint8_t *_black = nullptr;   // 1 = schwarz, natives Format: 800 Zeilen x 60 Byte
    uint8_t *_red = nullptr;     // 1 = rot
    uint8_t _temperature = 0x82; // 25 Grad C
    uint8_t _dctl = 0x08;
    uint32_t _lastRefreshMs = 0;
    uint32_t _chipId = 0;
    bool _idOk = false;
    bool _skipIdCheck = false;
    EpdBusyCallback _busyCb = nullptr;
    void *_busyCtx = nullptr;
};
