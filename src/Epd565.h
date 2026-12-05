// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Ablauf nach der Pervasive-Displays-Doku "Medium BW/BWR, Update procedure"
// und PervasiveDisplays/EPD_Driver_GU_large (IST7136, BSD-Lizenz, Hinweis in LICENSE).
// Treiber fuer das 5,65" BWR aus SES-imagotag VUSION 6.0 (EDG3-0600-A),
// Pervasive E2565JS0B1, Treiberchip IST7136. Alle Panelparameter kommen aus
// dem OTP des Panels. Details: doc/panel-5.65-zoll.md
#pragma once

#include <Adafruit_GFX.h>
#include <Arduino.h>
#include <SPI.h>

#include "EpdCommon.h"

class Epd565 : public Adafruit_GFX {
public:
    static constexpr int16_t  WIDTH_PX  = 600;   // Querformat, Flexkabel unten
    static constexpr int16_t  HEIGHT_PX = 448;
    static constexpr uint32_t PLANE_BYTES = (uint32_t)WIDTH_PX * HEIGHT_PX / 8;   // 33 600

    explicit Epd565(const EpdPins &pins = EpdPins());
    ~Epd565();

    static constexpr uint32_t CHIP_ID = 0x71365A;   // Antwort auf 0x70

    // Speicher anlegen, Pins einrichten, OTP und Chip-ID des Panels lesen, SPI
    // starten. false, wenn kein Speicher frei ist, das OTP nicht lesbar ist oder
    // die Chip-ID nicht passt (idOk() unterscheidet). Dann sendet display() nichts.
    bool begin();

    // Notausgang fuer unbekannte Varianten, auf eigenes Risiko: Chip-ID nicht
    // pruefen. Vor begin() aufrufen. Das OTP muss trotzdem
    // passen, ohne seine Werte gibt es keinen Bildaufbau.
    void skipIdCheck(bool skip = true) { _skipIdCheck = skip; }

    // true, wenn begin() die passende Chip-ID gelesen hat (oder die Pruefung aus ist).
    bool idOk() const { return _idOk; }

    // In begin() gelesene Chip-ID.
    uint32_t chipId() const { return _chipId; }

    // Chip-ID per Befehl 0x70 (24 Bit) neu lesen. Erwartet: CHIP_ID.
    uint32_t readChipId();

    // Temperatur fuer die Ansteuerung, -40 bis 87 Grad C (Standard 25).
    void setTemperature(float celsius);

    // Puffer an das Panel senden und Refresh ausfuehren (dauert ca. 31 s bei 25 Grad C).
    // false bei BUSY-Timeout, ohne gueltiges OTP oder ohne passende Chip-ID
    // (dann wird nichts gesendet).
    bool display();

    // Dauer des letzten Refresh in ms.
    uint32_t lastRefreshMs() const { return _lastRefreshMs; }

    // Statt delay(10) beim Warten auf BUSY aufrufen, z. B. fuer Light Sleep
    // waehrend des Refresh. nullptr = wieder delay(10).
    void setBusyCallback(EpdBusyCallback cb, void *ctx = nullptr) {
        _busyCb = cb;
        _busyCtx = ctx;
    }

    // 128 Byte OTP des Panels (gueltig nach begin()).
    const uint8_t *otp() const { return _otp; }

    // Adafruit_GFX
    void drawPixel(int16_t x, int16_t y, uint16_t color) override;
    void fillScreen(uint16_t color) override;

private:
    void sendCommand(uint8_t index, const uint8_t *data, uint32_t len);
    void sendCommand(uint8_t index, std::initializer_list<uint8_t> data);
    bool waitWhileBusy(uint32_t timeoutMs);
    void hardwareReset();
    void bbWrite(uint8_t v);
    uint8_t bbRead();
    bool readOtp();
    void powerOnAndSoftStart();
    void powerOff();

    EpdPins _pins;
    SPIClass *_spi = &SPI;
    SPISettings _spiSettings{4000000, MSBFIRST, SPI_MODE0};
    uint8_t *_black = nullptr;   // 1 = schwarz, natives Format: 600 Zeilen x 56 Byte
    uint8_t *_red = nullptr;     // 1 = rot
    uint8_t _otp[128] = {};
    bool _otpValid = false;
    uint8_t _temperature = 0x82; // 25 Grad C
    uint32_t _lastRefreshMs = 0;
    uint32_t _chipId = 0;
    bool _idOk = false;
    bool _skipIdCheck = false;
    EpdBusyCallback _busyCb = nullptr;
    void *_busyCtx = nullptr;
};
