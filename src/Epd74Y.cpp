// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Ablauf nach Pervasive_BWRY_Medium (COG_reset, COG_getDataOTP, COG_initial,
// COG_update, COG_stopDCDC) fuer das 7,4" 741-QS-0B, neu geschrieben, nicht kopiert.
#include "Epd74Y.h"

// Natives Format laut OTP (Register 61 = 01E0 0320): 800 Zeilen zu 480 Pixeln,
// 2 Bit je Pixel, 120 Byte je Zeile, erstes Pixel in den oberen Bits.
// Querformat mit Flexkabel unten wie Epd74: Zeile = x, Pixel in der Zeile = 479 - y.
// Bis 2.4.0 lag das Kabel oben (Zeile = 799 - x, Pixel = y, am Testbild
// geprueft 2026-12-17); seit 2.5.0 um 180 Grad gedreht, gleiche Lage wie Epd74.
static constexpr uint32_t LINE_BYTES = 120;

// Farbcodes der Pervasive-BWRY-Familie (wie Solum 2,0", Chip-ID 48 01)
static uint8_t colorCode(uint16_t color) {
    switch (color) {
        case EPD_BLACK:  return 0;
        case EPD_YELLOW: return 2;
        case EPD_RED:    return 3;
        default:         return 1;   // weiss
    }
}

// OTP-Indizes wie Pervasive_BWRY_Medium. Index 51-58 und ab 64 bleiben ungenutzt.
namespace otp {
constexpr uint8_t PWR = 16;    // 01, 1 Byte
constexpr uint8_t PSR = 17;    // 00, 2 Byte, zweites Schreiben
constexpr uint8_t PSR_INIT = 26;   // 00, 2 Byte, erstes Schreiben
constexpr uint8_t TRES = 19;   // 61, 4 Byte (Aufloesung)
constexpr uint8_t BTST = 23;   // 06, 3 Byte
constexpr uint8_t PFS = 30;    // 03, 3 Byte
constexpr uint8_t E7 = 33;
constexpr uint8_t R65 = 34;    // 65, 4 Byte
constexpr uint8_t PLL = 38;    // 30
constexpr uint8_t CDI = 39;    // 50
constexpr uint8_t TCON = 40;   // 60, 2 Byte
constexpr uint8_t E3 = 42;
constexpr uint8_t EF = 43;     // EF, 8 Byte
constexpr uint8_t DC = 59;
constexpr uint8_t DD = 60;
constexpr uint8_t DE = 61;
constexpr uint8_t E8 = 62;
constexpr uint8_t DA = 63;
}

Epd74Y::Epd74Y(const EpdPins &pins) : Adafruit_GFX(WIDTH_PX, HEIGHT_PX), _pins(pins) {}

Epd74Y::~Epd74Y() { free(_buf); }

bool Epd74Y::begin() {
    if (!_buf) _buf = (uint8_t *)malloc(BUFFER_BYTES);
    if (!_buf) return false;
    fillScreen(EPD_WHITE);

    pinMode(_pins.busy, _pins.busyPullup ? INPUT_PULLUP : INPUT);
    pinMode(_pins.rst, OUTPUT);
    digitalWrite(_pins.rst, HIGH);
    pinMode(_pins.dc, OUTPUT);
    digitalWrite(_pins.dc, HIGH);
    pinMode(_pins.cs, OUTPUT);
    digitalWrite(_pins.cs, HIGH);
    _spi->begin(_pins.sck, -1, _pins.din, -1);

    // Nur lesen bzw. Lesemodus einstellen, keine Hochspannung
    _chipId = readChipId();
    const bool idMatch = _chipId == CHIP_ID || _skipIdCheck;
    _otpOk = idMatch && readOtp();
    _idOk = idMatch && _otpOk;
    return _idOk;
}

void Epd74Y::setTemperature(float celsius) {
    if (celsius < 0) celsius = 0;
    if (celsius > 50) celsius = 50;
    _temperature = (uint8_t)(celsius + 0.5f);
}

// ---------- Zeichnen --------------------------------------------------------

void Epd74Y::drawPixel(int16_t x, int16_t y, uint16_t color) {
    if (x < 0 || y < 0 || x >= width() || y >= height()) return;
    int16_t t;
    switch (getRotation()) {
        case 1: t = x; x = WIDTH_PX - 1 - y; y = t; break;
        case 2: x = WIDTH_PX - 1 - x; y = HEIGHT_PX - 1 - y; break;
        case 3: t = x; x = y; y = HEIGHT_PX - 1 - t; break;
        default: break;
    }
    y = HEIGHT_PX - 1 - y;   // Pixel in der Zeile
    uint32_t i = (uint32_t)x * LINE_BYTES + (y >> 2);
    uint8_t shift = (uint8_t)(6 - 2 * (y & 3));
    _buf[i] = (uint8_t)((_buf[i] & ~(0x03 << shift)) | (colorCode(color) << shift));
}

void Epd74Y::fillScreen(uint16_t color) {
    uint8_t c = colorCode(color);
    memset(_buf, c << 6 | c << 4 | c << 2 | c, BUFFER_BYTES);
}

// ---------- SPI ---------------------------------------------------------------

void Epd74Y::sendCommand(uint8_t index, const uint8_t *data, uint32_t len) {
    _spi->beginTransaction(_spiSettings);
    digitalWrite(_pins.dc, LOW);
    digitalWrite(_pins.cs, LOW);
    _spi->transfer(index);
    digitalWrite(_pins.cs, HIGH);
    digitalWrite(_pins.dc, HIGH);
    if (len) {
        digitalWrite(_pins.cs, LOW);
        _spi->writeBytes(data, len);
        digitalWrite(_pins.cs, HIGH);
    }
    _spi->endTransaction();
}

void Epd74Y::sendCommand(uint8_t index, std::initializer_list<uint8_t> data) {
    sendCommand(index, data.begin(), data.size());
}

// BUSY LOW = beschaeftigt. Fertig erst nach EPD_BUSY_STABLE_MS ununterbrochen HIGH.
bool Epd74Y::waitWhileBusy(uint32_t timeoutMs) {
    const uint32_t t0 = millis();
    uint32_t highSeit = 0;
    bool high = false;
    for (;;) {
        if (digitalRead(_pins.busy) == HIGH) {
            if (!high) {
                high = true;
                highSeit = millis();
            }
            if (millis() - highSeit >= EPD_BUSY_STABLE_MS) return true;
            delay(1);
            continue;
        }
        high = false;
        if (millis() - t0 > timeoutMs) return false;
        if (_busyCb) _busyCb(_busyCtx);
        else delay(10);
    }
}

// Zeiten wie Pervasive (20, 10, 20, 10, 10 ms). Nach dem Reset haelt das Panel
// BUSY etwa 50 ms tief und antwortet vorher nicht.
void Epd74Y::hardwareReset() {
    delay(20);
    digitalWrite(_pins.rst, HIGH); delay(10);
    digitalWrite(_pins.rst, LOW);  delay(20);
    digitalWrite(_pins.rst, HIGH); delay(10);
    digitalWrite(_pins.cs, HIGH);  delay(10);
}

// ---------- Bit-Bang (Lesen) --------------------------------------------------

void Epd74Y::bbBegin() {
    _spi->end();
    pinMode(_pins.sck, OUTPUT);
    pinMode(_pins.din, OUTPUT);
    digitalWrite(_pins.sck, LOW);
}

void Epd74Y::bbEnd() {
    digitalWrite(_pins.sck, LOW);
    pinMode(_pins.din, OUTPUT);
    _spi->begin(_pins.sck, -1, _pins.din, -1);
}

void Epd74Y::bbWrite(uint8_t v) {
    pinMode(_pins.din, OUTPUT);
    for (int b = 7; b >= 0; b--) {
        digitalWrite(_pins.sck, LOW);
        digitalWrite(_pins.din, (v >> b) & 1);
        delayMicroseconds(1);
        digitalWrite(_pins.sck, HIGH);
        delayMicroseconds(1);
    }
    digitalWrite(_pins.sck, LOW);
}

uint8_t Epd74Y::bbRead() {
    pinMode(_pins.din, INPUT_PULLUP);
    delayMicroseconds(2);
    uint8_t v = 0;
    for (int b = 0; b < 8; b++) {
        digitalWrite(_pins.sck, LOW);  delayMicroseconds(1);
        digitalWrite(_pins.sck, HIGH); delayMicroseconds(1);
        v = (uint8_t)((v << 1) | digitalRead(_pins.din));
    }
    digitalWrite(_pins.sck, LOW);
    return v;
}

// Wie Pervasive: jedes Byte mit eigenem CS-Puls
void Epd74Y::bbCommand(uint8_t c) {
    digitalWrite(_pins.dc, LOW);
    digitalWrite(_pins.cs, LOW);
    bbWrite(c);
    digitalWrite(_pins.cs, HIGH);
}

void Epd74Y::bbData(uint8_t b) {
    digitalWrite(_pins.dc, HIGH);
    digitalWrite(_pins.cs, LOW);
    bbWrite(b);
    digitalWrite(_pins.cs, HIGH);
}

uint8_t Epd74Y::bbReadCs() {
    digitalWrite(_pins.dc, HIGH);
    digitalWrite(_pins.cs, LOW);
    uint8_t v = bbRead();
    digitalWrite(_pins.cs, HIGH);
    return v;
}

uint32_t Epd74Y::readChipId() {
    bbBegin();
    hardwareReset();
    waitWhileBusy(200);
    digitalWrite(_pins.cs, LOW);
    digitalWrite(_pins.dc, LOW);
    bbWrite(0x70);
    digitalWrite(_pins.dc, HIGH);
    uint32_t id = 0;
    for (int i = 0; i < 3; i++) id = (id << 8) | bbRead();
    digitalWrite(_pins.cs, HIGH);
    bbEnd();
    return id;
}

// OTP lesen wie Pervasive fuer Chip-ID 0D 04: 90, A2 00 15 00 00 E0, 92, Blindbyte,
// Pruefbyte A5 (sonst ab Offset 0x70), 112 Byte. Gueltig nur mit A5 und der
// erwarteten Aufloesung 480 x 800 in Register 61.
bool Epd74Y::readOtp() {
    bbBegin();
    hardwareReset();
    waitWhileBusy(200);

    bbCommand(0x90);
    bbCommand(0xA2);
    const uint8_t a2[] = {0x00, 0x15, 0x00, 0x00, 0xE0};
    for (uint8_t b : a2) bbData(b);
    bbCommand(0x92);

    (void)bbReadCs();   // Blindbyte
    uint8_t first = bbReadCs();
    if (first != 0xA5) {
        for (uint8_t i = 1; i < 0x70; i++) (void)bbReadCs();
        first = bbReadCs();
    }
    bool ok = first == 0xA5;
    if (ok) {
        _otp[0] = first;
        for (uint8_t i = 1; i < OTP_BYTES; i++) _otp[i] = bbReadCs();
    }
    bbEnd();
    hardwareReset();   // Lesemodus verlassen

    const uint8_t tres[] = {0x01, 0xE0, 0x03, 0x20};   // 480 x 800
    return ok && memcmp(&_otp[otp::TRES], tres, sizeof tres) == 0;
}

// ---------- Bildaufbau ----------------------------------------------------------

// Init, Power on, Refresh und Abschalten wie Pervasive_BWRY_Medium (741-QS-0B):
// COG_initial, COG_update, COG_stopDCDC. Alle Registerwerte aus dem OTP.
bool Epd74Y::display() {
    if (!_idOk || !_otpOk) return false;   // Panel nicht erkannt: nichts senden

    hardwareReset();
    if (!waitWhileBusy(2000)) return false;

    // Init
    sendCommand(0xE6, {_temperature});
    sendCommand(0xE0, {0x02});
    sendCommand(0xA5, nullptr, 0);
    if (!waitWhileBusy(2000)) return false;
    sendCommand(0x01, &_otp[otp::PWR], 1);
    sendCommand(0x00, &_otp[otp::PSR_INIT], 2);
    sendCommand(0x61, &_otp[otp::TRES], 4);
    sendCommand(0x00, &_otp[otp::PSR], 2);
    sendCommand(0x06, &_otp[otp::BTST], 3);
    sendCommand(0x03, &_otp[otp::PFS], 3);
    sendCommand(0xE7, &_otp[otp::E7], 1);
    sendCommand(0x65, &_otp[otp::R65], 4);
    sendCommand(0x30, &_otp[otp::PLL], 1);
    sendCommand(0x50, &_otp[otp::CDI], 1);
    sendCommand(0x60, &_otp[otp::TCON], 2);
    sendCommand(0xE3, &_otp[otp::E3], 1);
    sendCommand(0xFF, {0xA5});
    sendCommand(0xEF, &_otp[otp::EF], 8);
    sendCommand(0xDC, &_otp[otp::DC], 1);
    sendCommand(0xDD, &_otp[otp::DD], 1);
    sendCommand(0xDE, &_otp[otp::DE], 1);
    sendCommand(0xE8, &_otp[otp::E8], 1);
    sendCommand(0xDA, &_otp[otp::DA], 1);
    sendCommand(0xFF, {0xE3});
    sendCommand(0xE9, {0x01});

    // Bild
    sendCommand(0x10, _buf, BUFFER_BYTES);

    // Power on und Refresh
    sendCommand(0x04, nullptr, 0);
    bool ok = waitWhileBusy(5000);
    if (ok) {                                  // haengt Power on: kein Refresh
        sendCommand(0x12, {0x00});
        delay(5);
        const uint32_t t0 = millis();
        ok = waitWhileBusy(180000);
        _lastRefreshMs = millis() - t0;
    }

    stopDcDc();
    return ok;
}

// Hochspannung kontrolliert abschalten. Danach braucht das Panel 6 s, bevor
// seine Versorgung abgeschaltet oder der ESP schlafen gelegt werden darf.
void Epd74Y::stopDcDc() {
    sendCommand(0x02, {0x00});                 // Power off
    waitWhileBusy(5000);
    sendCommand(0x00, {0x07, 0x2B, 0x01});
    sendCommand(0xFF, {0xA5});
    delay(400);
    sendCommand(0xEE, {0xA0, 0x1E});
    delay(4);
    sendCommand(0xEE, {0x00, 0x00});
    delay(3);
    sendCommand(0xFF, {0xE3});
    delay(STOP_WAIT_MS);
}
