// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Treiber fuer das 4,2" BWR aus SES-imagotag-Preisschildern, Pervasive E2417JS0D1
// (UC8176-kompatibler Controller). Ablauf nach der Pervasive-Doku fuer kleine
// Panels: Soft-Reset, Temperatur, Panel-Einstellung, Bild, Refresh.
// Details: doc/panel-4.2-zoll.md
#pragma once

#include <Adafruit_GFX.h>
#include <Arduino.h>
#include <SPI.h>

#include "EpdCommon.h"

class Epd42 : public Adafruit_GFX {
public:
    static constexpr int16_t  WIDTH_PX  = 400;   // Querformat, Flexkabel unten
    static constexpr int16_t  HEIGHT_PX = 300;
    static constexpr uint32_t PLANE_BYTES = (uint32_t)WIDTH_PX * HEIGHT_PX / 8;   // 15 000

    explicit Epd42(const EpdPins &pins = EpdPins());
    ~Epd42();

    static constexpr uint32_t CHIP_ID = 0x0007FF;   // Antwort auf 0x70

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

    // Antwort auf Befehl 0x70 (24 Bit, beim UC8176 die Revision) neu lesen. Erwartet: CHIP_ID.
    uint32_t readChipId();

    // Temperatur fuer die Ansteuerkurve, 0 bis 50 Grad C (Standard 25).
    // Bleibt Schwarz grau, hilft ein niedrigerer Wert (laengere Kurve).
    void setTemperature(float celsius);

    // Puffer an das Panel senden und Refresh ausfuehren (ca. 23 s bei 25 Grad C,
    // ca. 55 s bei 5 Grad C). false bei BUSY-Timeout oder ohne erfolgreiches
    // begin() (dann wird nichts gesendet).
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

    EpdPins _pins;
    SPIClass *_spi = &SPI;
    SPISettings _spiSettings{4000000, MSBFIRST, SPI_MODE0};
    uint8_t *_black = nullptr;   // 1 = schwarz, Zeile fuer Zeile, 50 Byte pro Zeile
    uint8_t *_red = nullptr;     // 1 = rot
    uint8_t _temperature = 25;   // Grad C
    uint32_t _lastRefreshMs = 0;
    uint32_t _chipId = 0;
    bool _idOk = false;
    bool _skipIdCheck = false;
    EpdBusyCallback _busyCb = nullptr;
    void *_busyCtx = nullptr;
};
