// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Ablauf nach der Pervasive-Displays-Doku "Medium BW/BWR, Update procedure",
// Abweichungen der Treiber-Generation 06 abgeglichen mit PervasiveDisplays/Pervasive_Wide_Medium.
// Treiber fuer das 5,81" BWR aus SES-imagotag VUSION 5.9 BWR GU110 (EDG3-0590-A),
// Pervasive E2581JS061 (Generation 06) oder E2581JS0G1 (Generation 0G), 720 x 256.
// Die Generation erkennt begin() am OTP, alle Panelparameter kommen aus dem OTP des Panels.
// Details: doc/panel-5.81-zoll.md
#pragma once

#include <Adafruit_GFX.h>
#include <Arduino.h>
#include <SPI.h>

#include "EpdCommon.h"

class Epd581 : public Adafruit_GFX {
public:
    static constexpr int16_t  WIDTH_PX  = 720;   // Querformat, Flexkabel rechts
    static constexpr int16_t  HEIGHT_PX = 256;
    static constexpr uint32_t PLANE_BYTES = (uint32_t)WIDTH_PX * HEIGHT_PX / 8;   // 23 040

    explicit Epd581(const EpdPins &pins = EpdPins());
    ~Epd581();

    static constexpr uint32_t ID70_GEN06 = 0x168705;   // Antwort auf 0x70, Generation 06
    static constexpr uint32_t ID70_GEN0G = 0x71385A;   // Generation 0G

    // Speicher anlegen, Pins einrichten, OTP und Chip-ID des Panels lesen, SPI
    // starten. false, wenn kein Speicher frei ist, das OTP nicht passt oder die
    // Chip-ID nicht zur Generation im OTP passt (idOk() unterscheidet). Dann
    // sendet display() nichts.
    bool begin();

    // Notausgang fuer unbekannte Varianten, auf eigenes Risiko: Chip-ID nicht
    // pruefen. Vor begin() aufrufen. Das OTP muss trotzdem
    // passen, ohne seine Werte gibt es keinen Bildaufbau.
    void skipIdCheck(bool skip = true) { _skipIdCheck = skip; }

    // true, wenn begin() die passende Chip-ID gelesen hat (oder die Pruefung aus ist).
    bool idOk() const { return _idOk; }

    // In begin() gelesene Chip-ID.
    uint32_t chipId() const { return _chipId; }

    // Chip-ID per Befehl 0x70 (24 Bit) neu lesen. Gelesen: ID70_GEN06 bzw. ID70_GEN0G.
    uint32_t readChipId();

    // Temperatur fuer die Ansteuerung, -15 bis 60 Grad C (Standard 25).
    void setTemperature(float celsius);

    // Puffer an das Panel senden und Refresh ausfuehren (Generation 06: ca. 52 s bei 25 Grad C).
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
    bool otpValid() const { return _otpValid; }
    // true = Generation 06 (E2581JS061), false = Generation 0G (E2581JS0G1); gueltig nach begin().
    bool isGen06() const { return _gen06; }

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
    uint8_t *_black = nullptr;   // 1 = schwarz, natives Format: 720 Zeilen x 32 Byte
    uint8_t *_red = nullptr;     // 1 = rot
    uint8_t _otp[128] = {};
    bool _otpValid = false;
    bool _gen06 = true;
    float _celsius = 25.0f;
    uint8_t _temperature = 0x41; // 25 Grad C, Skala der Generation 06
    uint32_t _lastRefreshMs = 0;
    uint32_t _chipId = 0;
    bool _idOk = false;
    bool _skipIdCheck = false;
    EpdBusyCallback _busyCb = nullptr;
    void *_busyCtx = nullptr;
};
