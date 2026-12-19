// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Treiber fuer das 2,66" Schwarz/Weiss/Rot/Gelb, Pervasive E2266QS0F9 (Spectra 4,
// Chip-ID 83 02) aus dem SES-imagotag V300 2.6 BWRY. Ablauf wie
// Pervasive_BWRY_Small fuer 266-QS-0F, alle Registerwerte aus dem OTP des Panels.
// Experimentell.
//
// Hochspannung nur, wenn Chip-ID, OTP-Pruefbyte A5 und Register 61 im OTP
// (00 98 01 28 = 152 x 296) passen. Dieselbe Chip-ID haben
// laut Pervasive auch 1,54" und 2,13"; deren OTP ist unbekannt. skipIdCheck()
// ueberspringt nur die Chip-ID, nie das OTP.
#pragma once

#include <Adafruit_GFX.h>
#include <Arduino.h>
#include <SPI.h>

#include "EpdCommon.h"

class Epd266Y : public Adafruit_GFX {
public:
    static constexpr int16_t  WIDTH_PX  = 296;   // Querformat, Flexkabel rechts
    static constexpr int16_t  HEIGHT_PX = 152;
    static constexpr uint32_t BUFFER_BYTES = (uint32_t)WIDTH_PX * HEIGHT_PX / 4;   // 2 Bit pro Pixel: 11 248
    static constexpr uint32_t CHIP_ID = 0x830201;   // Antwort auf 0x70 (24 Bit)
    static constexpr uint8_t  OTP_BYTES = 48;

    explicit Epd266Y(const EpdPins &pins = EpdPins());
    ~Epd266Y();

    // Speicher anlegen, Pins und SPI einrichten, Chip-ID und OTP lesen (nur
    // Lesemodus, keine Hochspannung). false, wenn kein Speicher frei ist oder
    // Kennung bzw. OTP nicht passen (idOk() und otpOk() unterscheiden).
    bool begin();

    void skipIdCheck(bool skip = true) { _skipIdCheck = skip; }
    bool idOk() const { return _idOk; }
    bool otpOk() const { return _otpOk; }
    uint32_t chipId() const { return _chipId; }
    const uint8_t *otp() const { return _otp; }   // OTP_BYTES, gueltig wenn otpOk()

    uint32_t readChipId();

    // Temperatur fuer die Ansteuerkurve, 0 bis 50 Grad C (Standard 25).
    void setTemperature(float celsius);

    // Puffer senden und Refresh. false bei BUSY-Timeout oder ohne erfolgreiches
    // begin() (dann wird nichts gesendet). Haengt BUSY vor dem Einschalten, wird
    // abgebrochen, ohne die Hochspannung einzuschalten.
    bool display();
    uint32_t lastRefreshMs() const { return _lastRefreshMs; }

    void setBusyCallback(EpdBusyCallback cb, void *ctx = nullptr) {
        _busyCb = cb;
        _busyCtx = ctx;
    }

    // Adafruit_GFX: EPD_WHITE, EPD_BLACK, EPD_RED, EPD_YELLOW
    void drawPixel(int16_t x, int16_t y, uint16_t color) override;
    void fillScreen(uint16_t color) override;

private:
    void sendCommand(uint8_t index, const uint8_t *data, uint32_t len);
    void sendCommand(uint8_t index, std::initializer_list<uint8_t> data);
    bool waitWhileBusy(uint32_t timeoutMs);
    void hardwareReset();
    bool readOtp();

    // Bit-Bang fuer das Lesen ueber die bidirektionale Datenleitung
    void bbBegin();
    void bbEnd();
    void bbWrite(uint8_t v);
    uint8_t bbRead();
    void bbCommand(uint8_t c);
    void bbData(uint8_t b);
    uint8_t bbReadCs();

    EpdPins _pins;
    SPIClass *_spi = &SPI;
    SPISettings _spiSettings{4000000, MSBFIRST, SPI_MODE0};
    uint8_t *_buf = nullptr;     // natives Format: 296 Zeilen zu 152 Pixeln, 2 Bit je Pixel
    uint8_t _otp[OTP_BYTES] = {0};
    uint8_t _temperature = 25;
    uint32_t _lastRefreshMs = 0;
    uint32_t _chipId = 0;
    bool _idOk = false;
    bool _otpOk = false;
    bool _skipIdCheck = false;
    EpdBusyCallback _busyCb = nullptr;
    void *_busyCtx = nullptr;
};
