// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Ablauf nach Pervasive_BWRY_Small (COG_reset, COG_getDataOTP, COG_initial,
// COG_update, COG_stopDCDC) fuer 266-QS-0F. Portierung von src/Epd266Y.cpp,
// Ablauf unveraendert, neu geschrieben.
#include "ses_epaper_266y.h"

#include <cstring>

#include "esphome/core/log.h"

namespace esphome::ses_epaper {

static const char *const TAG = "ses_epaper.266y";

// Natives Format laut OTP (Register 61 = 0098 0128): 296 Zeilen zu 152 Pixeln,
// 2 Bit je Pixel, 38 Byte je Zeile, erstes Pixel in den oberen Bits. Der Puffer
// liegt in zwei Haelften zu 5624 Byte: black_ = Zeilen 0..147, red_ = Zeilen 148..295.
static constexpr uint32_t LINE_BYTES = 38;
static constexpr uint32_t BUSY_STABLE_MS = 50;

// OTP-Indizes wie Pervasive_BWRY_Small fuer 154/213/266
enum : uint8_t {
  OTP_PWR = 16,   // 01, 1 Byte
  OTP_PSR = 17,   // 00, 2 Byte
  OTP_TRES = 19,  // 61, 4 Byte (Aufloesung)
  OTP_BTST = 23,  // 06, 7 Byte
  OTP_PFS = 30,   // 03, 3 Byte
  OTP_E7 = 33,
  OTP_CDI = 39,   // 50
  OTP_TCON = 40,  // 60, 2 Byte
  OTP_E3 = 42,
  OTP_4D = 43,
  OTP_B4 = 44,
  OTP_B5 = 45,
};

// Farbcodes der Pervasive-BWRY-Familie
enum : uint8_t { CODE_BLACK = 0, CODE_WHITE = 1, CODE_YELLOW = 2, CODE_RED = 3 };

// Wie beim 7,4" BWRY: hell = weiss, dunkel = schwarz, ueberwiegend rot = rot,
// gelb, wenn Rot und Gruen hell sind und Blau dunkel.
static uint8_t color_to_code(Color c) {
  if (c.r > 127 && c.g > 127 && c.b < 128)
    return CODE_YELLOW;
  if (c.r > c.g + c.b && c.r > 127)
    return CODE_RED;
  if (c.r + c.g + c.b >= 382)
    return CODE_WHITE;
  return CODE_BLACK;
}

void SesEpaper266Y::set_temperature(float celsius) {
  this->temperature_c_ = celsius;
  if (celsius < 0)
    celsius = 0;
  if (celsius > 50)
    celsius = 50;
  this->temperature_ = (uint8_t) (celsius + 0.5f);
}

// ---------- Zeichnen --------------------------------------------------------

// Querformat mit Flexkabel rechts: Zeile = x, Pixel in der Zeile = 151 - y.
void HOT SesEpaper266Y::draw_absolute_pixel_internal(int x, int y, Color color) {
  if (x < 0 || y < 0 || x >= this->width_ || y >= this->height_)
    return;
  const int p = this->height_ - 1 - y;
  uint32_t i = (uint32_t) x * LINE_BYTES + (p >> 2);
  uint8_t *b;
  if (i < this->plane_bytes_) {
    b = &this->black_[i];
  } else {
    b = &this->red_[i - this->plane_bytes_];
  }
  const uint8_t shift = (uint8_t) (6 - 2 * (p & 3));
  const uint8_t neu = (uint8_t) ((*b & ~(0x03 << shift)) | (color_to_code(color) << shift));
  if (neu != *b) {
    *b = neu;
    this->geaendert_ = true;
  }
}

void SesEpaper266Y::fill(Color color) {
  if (this->black_ == nullptr)
    return;
  if (this->get_clipping().is_set()) {
    Display::fill(color);
    return;
  }
  const uint8_t c = color_to_code(color);
  const uint8_t v = (uint8_t) (c << 6 | c << 4 | c << 2 | c);
  memset(this->black_, v, this->plane_bytes_);
  memset(this->red_, v, this->plane_bytes_);
  this->geaendert_ = true;
}

// ---------- Lesen (nur Lesemodus, keine Hochspannung) ---------------------------

// BUSY frei (HIGH) und EPD_BUSY_STABLE_MS stabil, hoechstens max_ms. Blockiert.
static bool wait_busy_free(GPIOPin *busy, uint32_t max_ms) {
  const uint32_t t0 = millis();
  uint32_t high_seit = 0;
  bool high = false;
  while (millis() - t0 < max_ms) {
    if (busy->digital_read()) {
      if (!high) {
        high = true;
        high_seit = millis();
      }
      if (millis() - high_seit >= BUSY_STABLE_MS)
        return true;
    } else {
      high = false;
    }
    delay(1);
  }
  return false;
}

// Zeiten wie Pervasive (20, 10, 20, 10, 10 ms), danach hoechstens 200 ms auf BUSY.
void SesEpaper266Y::hardware_reset_blocking_() {
  delay(20);
  this->reset_pin_->digital_write(true);
  delay(10);
  this->reset_pin_->digital_write(false);
  delay(20);
  this->reset_pin_->digital_write(true);
  delay(10);
  this->cs_pin_->digital_write(true);
  delay(10);
  wait_busy_free(this->busy_pin_, 200);
}

// Jedes Byte mit eigenem CS-Puls, wie bei Pervasive. bb_read_() laesst den Takt
// LOW; bliebe er HIGH, kaemen Bytes um ein Bit verschoben an (siehe Doku).
void SesEpaper266Y::bb_cmd_(uint8_t c) {
  this->dc_pin_->digital_write(false);
  this->cs_pin_->digital_write(false);
  this->bb_write_(c, true);
  this->cs_pin_->digital_write(true);
}

void SesEpaper266Y::bb_data_(uint8_t b) {
  this->dc_pin_->digital_write(true);
  this->cs_pin_->digital_write(false);
  this->bb_write_(b, true);
  this->cs_pin_->digital_write(true);
}

uint8_t SesEpaper266Y::bb_read_cs_() {
  this->dc_pin_->digital_write(true);
  this->cs_pin_->digital_write(false);
  const uint8_t v = this->bb_read_();
  this->cs_pin_->digital_write(true);
  return v;
}

// Wie Pervasive fuer Chip-ID 83 02: 70 und zwei Byte, A4 15 00 01, BUSY, A1,
// Blindbyte, Pruefbyte A5 (keine zweite Bank), 48 Byte. Gueltig nur mit A5 und
// 152 x 296 in Register 61.
bool SesEpaper266Y::read_otp_() {
  this->mosi_pin_->pin_mode(gpio::FLAG_OUTPUT);
  this->clk_pin_->digital_write(false);
  this->hardware_reset_blocking_();

  this->bb_cmd_(0x70);
  delay(8);
  this->mosi_pin_->pin_mode(gpio::FLAG_INPUT | gpio::FLAG_PULLUP);
  delayMicroseconds(2);
  (void) this->bb_read_cs_();
  (void) this->bb_read_cs_();
  this->mosi_pin_->pin_mode(gpio::FLAG_OUTPUT);

  this->bb_cmd_(0xA4);
  static const uint8_t A4[] = {0x15, 0x00, 0x01};
  for (uint8_t b : A4)
    this->bb_data_(b);
  wait_busy_free(this->busy_pin_, 200);
  this->bb_cmd_(0xA1);

  this->mosi_pin_->pin_mode(gpio::FLAG_INPUT | gpio::FLAG_PULLUP);
  delayMicroseconds(2);
  (void) this->bb_read_cs_();  // Blindbyte
  const uint8_t first = this->bb_read_cs_();
  const bool ok = first == 0xA5;
  if (ok) {
    this->otp_[0] = first;
    for (uint8_t i = 1; i < sizeof(this->otp_); i++)
      this->otp_[i] = this->bb_read_cs_();
  }
  this->mosi_pin_->pin_mode(gpio::FLAG_OUTPUT);
  this->dc_pin_->digital_write(true);
  this->hardware_reset_blocking_();  // Lesemodus verlassen

  if (!ok) {
    ESP_LOGE(TAG, "OTP: Pruefbyte 0xA5 fehlt (gelesen %02X)", first);
    return false;
  }
  static const uint8_t TRES[] = {0x00, 0x98, 0x01, 0x28};  // 152 x 296
  if (memcmp(&this->otp_[OTP_TRES], TRES, sizeof TRES) != 0) {
    ESP_LOGE(TAG, "OTP unplausibel: Aufloesung %02X %02X %02X %02X (erwartet 00 98 01 28)", this->otp_[OTP_TRES],
             this->otp_[OTP_TRES + 1], this->otp_[OTP_TRES + 2], this->otp_[OTP_TRES + 3]);
    return false;
  }
  return true;
}

// Erst die Chip-ID, das OTP nur bei passender Kennung (oder skip_id_check).
// Passt die Kennung nicht, sperrt die Basis danach mit eigener Meldung.
bool SesEpaper266Y::init_panel_() {
  const uint32_t id = this->read_chip_id_();
  if (id != this->expected_chip_id_ && !this->skip_id_check_)
    return true;
  this->otp_valid_ = this->read_otp_();
  return this->otp_valid_;
}

void SesEpaper266Y::dump_panel_config_() {
  ESP_LOGCONFIG(TAG, "  OTP: %s, Register 00 = %02X %02X", this->otp_valid_ ? "gueltig" : "UNGUELTIG",
                this->otp_[OTP_PSR], this->otp_[OTP_PSR + 1]);
}

// ---------- Bildaufbau ----------------------------------------------------------

void SesEpaper266Y::build_refresh_ops_() {
  const uint8_t *otp = this->otp_;
  this->ops_.reserve(48);

  // Reset wie Pervasive, warten bis BUSY frei. Haengt BUSY vor Power on, wird
  // ohne Hochspannung abgebrochen.
  this->op_delay_ms_(20);
  this->op_pin_(PIN_RST, true);
  this->op_delay_ms_(10);
  this->op_pin_(PIN_RST, false);
  this->op_delay_ms_(20);
  this->op_pin_(PIN_RST, true);
  this->op_delay_ms_(10);
  this->op_pin_(PIN_CS, true);
  this->op_delay_ms_(10);
  this->op_wait_busy_(2000, true);
  const size_t abbruch1 = this->op_skip_if_failed_();

  // Init (COG_initial)
  this->op_cmd1_(0xE0, 0x02);
  this->op_cmd1_(0xE6, this->temperature_);
  this->op_cmd_(0xA5, nullptr, 0);
  this->op_wait_busy_(2000, true);
  const size_t abbruch2 = this->op_skip_if_failed_();
  this->op_cmd_(0x01, &otp[OTP_PWR], 1);
  this->op_cmd_(0x00, &otp[OTP_PSR], 2);
  this->op_cmd_(0x03, &otp[OTP_PFS], 3);
  this->op_cmd_(0x06, &otp[OTP_BTST], 7);
  this->op_cmd_(0x50, &otp[OTP_CDI], 1);
  this->op_cmd_(0x60, &otp[OTP_TCON], 2);
  this->op_cmd_(0x61, &otp[OTP_TRES], 4);
  this->op_cmd_(0xE7, &otp[OTP_E7], 1);
  this->op_cmd_(0xE3, &otp[OTP_E3], 1);
  this->op_cmd_(0x4D, &otp[OTP_4D], 1);
  this->op_cmd_(0xB4, &otp[OTP_B4], 1);
  this->op_cmd_(0xB5, &otp[OTP_B5], 1);
  this->op_cmd1_(0xE9, 0x01);
  this->op_cmd1_(0x30, 0x08);

  // Bild, in zwei Haelften
  this->op_cmd_(0x10, this->black_, this->plane_bytes_);
  this->op_data_(0x10, this->red_, this->plane_bytes_);

  // Power on und Refresh (COG_update). Haengt Power on: kein Refresh, aber
  // Power off folgt trotzdem.
  this->op_critical_(true);
  this->op_cmd_(0x04, nullptr, 0);
  this->op_wait_busy_(5000, true);
  const size_t ohne_refresh = this->op_skip_if_failed_();
  this->op_cmd1_(0x12, 0x00);
  this->op_delay_ms_(5);
  this->op_critical_(false);
  this->op_mark_(MARK_REFRESH_START);
  this->op_wait_busy_(180000, true);
  this->op_mark_(MARK_REFRESH_END);
  this->skip_to_(ohne_refresh);

  // Power off (COG_stopDCDC)
  this->op_critical_(false);
  this->op_cmd1_(0x02, 0x00);
  this->op_wait_busy_(5000, false);

  this->skip_to_(abbruch1);
  this->skip_to_(abbruch2);
}

}  // namespace esphome::ses_epaper
