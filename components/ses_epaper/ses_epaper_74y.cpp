// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Ablauf nach Pervasive_BWRY_Medium (COG_reset, COG_getDataOTP, COG_initial,
// COG_update, COG_stopDCDC) fuer 741-QS-0B. Portierung von src/Epd74Y.cpp,
// Ablauf unveraendert, neu geschrieben.
#include "ses_epaper_74y.h"

#include <cstring>

#include "esphome/core/log.h"

namespace esphome::ses_epaper {

static const char *const TAG = "ses_epaper.74y";

// Natives Format laut OTP (Register 61 = 01E0 0320): 800 Zeilen zu 480 Pixeln,
// 2 Bit je Pixel, 120 Byte je Zeile, erstes Pixel in den oberen Bits. Der Puffer
// liegt in zwei Haelften: black_ = Zeilen 0..399, red_ = Zeilen 400..799.
static constexpr uint32_t LINE_BYTES = 120;
static constexpr uint32_t BUSY_STABLE_MS = 50;

// OTP-Indizes wie Pervasive_BWRY_Medium. Index 51-58 und ab 64 bleiben ungenutzt.
enum : uint8_t {
  OTP_PWR = 16,       // 01, 1 Byte
  OTP_PSR = 17,       // 00, 2 Byte, zweites Schreiben
  OTP_TRES = 19,      // 61, 4 Byte (Aufloesung)
  OTP_BTST = 23,      // 06, 3 Byte
  OTP_PSR_INIT = 26,  // 00, 2 Byte, erstes Schreiben
  OTP_PFS = 30,       // 03, 3 Byte
  OTP_E7 = 33,
  OTP_R65 = 34,       // 65, 4 Byte
  OTP_PLL = 38,       // 30
  OTP_CDI = 39,       // 50
  OTP_TCON = 40,      // 60, 2 Byte
  OTP_E3 = 42,
  OTP_EF = 43,        // EF, 8 Byte
  OTP_DC = 59,
  OTP_DD = 60,
  OTP_DE = 61,
  OTP_E8 = 62,
  OTP_DA = 63,
};

// Farbcodes der Pervasive-BWRY-Familie
enum : uint8_t { CODE_BLACK = 0, CODE_WHITE = 1, CODE_YELLOW = 2, CODE_RED = 3 };

// Wie die Basis (hell = weiss, dunkel = schwarz, ueberwiegend rot = rot), dazu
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

void SesEpaper74Y::set_temperature(float celsius) {
  this->temperature_c_ = celsius;
  if (celsius < 0)
    celsius = 0;
  if (celsius > 50)
    celsius = 50;
  this->temperature_ = (uint8_t) (celsius + 0.5f);
}

// ---------- Zeichnen --------------------------------------------------------

// Querformat mit Flexkabel unten wie 7.4in: Zeile = x, Pixel in der Zeile = 479 - y.
// Bis 2.4.0 lag das Kabel oben.
void HOT SesEpaper74Y::draw_absolute_pixel_internal(int x, int y, Color color) {
  if (x < 0 || y < 0 || x >= this->width_ || y >= this->height_)
    return;
  y = this->height_ - 1 - y;
  uint32_t i = (uint32_t) x * LINE_BYTES + (y >> 2);
  uint8_t *b;
  if (i < this->plane_bytes_) {
    b = &this->black_[i];
  } else {
    b = &this->red_[i - this->plane_bytes_];
  }
  const uint8_t shift = (uint8_t) (6 - 2 * (y & 3));
  const uint8_t neu = (uint8_t) ((*b & ~(0x03 << shift)) | (color_to_code(color) << shift));
  if (neu != *b) {
    *b = neu;
    this->geaendert_ = true;
  }
}

void SesEpaper74Y::fill(Color color) {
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

// Zeiten wie Pervasive (20, 10, 20, 10, 10 ms). Danach haelt das Panel BUSY
// etwa 50 ms tief und antwortet vorher nicht: hoechstens 200 ms warten.
void SesEpaper74Y::hardware_reset_blocking_() {
  delay(20);
  this->reset_pin_->digital_write(true);
  delay(10);
  this->reset_pin_->digital_write(false);
  delay(20);
  this->reset_pin_->digital_write(true);
  delay(10);
  this->cs_pin_->digital_write(true);
  delay(10);
  const uint32_t t0 = millis();
  uint32_t high_seit = 0;
  bool high = false;
  while (millis() - t0 < 200) {
    if (this->busy_pin_->digital_read()) {
      if (!high) {
        high = true;
        high_seit = millis();
      }
      if (millis() - high_seit >= BUSY_STABLE_MS)
        return;
    } else {
      high = false;
    }
    delay(1);
  }
}

// Jedes Byte mit eigenem CS-Puls, wie bei Pervasive
void SesEpaper74Y::bb_cmd_(uint8_t c) {
  this->dc_pin_->digital_write(false);
  this->cs_pin_->digital_write(false);
  this->bb_write_(c, true);
  this->cs_pin_->digital_write(true);
}

void SesEpaper74Y::bb_data_(uint8_t b) {
  this->dc_pin_->digital_write(true);
  this->cs_pin_->digital_write(false);
  this->bb_write_(b, true);
  this->cs_pin_->digital_write(true);
}

uint8_t SesEpaper74Y::bb_read_cs_() {
  this->dc_pin_->digital_write(true);
  this->cs_pin_->digital_write(false);
  const uint8_t v = this->bb_read_();
  this->cs_pin_->digital_write(true);
  return v;
}

// 90, A2 00 15 00 00 E0, 92, Blindbyte, Pruefbyte A5 (sonst ab Offset 0x70),
// 112 Byte. Gueltig nur mit A5 und 480 x 800 in Register 61.
bool SesEpaper74Y::read_otp_() {
  this->mosi_pin_->pin_mode(gpio::FLAG_OUTPUT);
  this->clk_pin_->digital_write(false);
  this->hardware_reset_blocking_();

  this->bb_cmd_(0x90);
  this->bb_cmd_(0xA2);
  static const uint8_t A2[] = {0x00, 0x15, 0x00, 0x00, 0xE0};
  for (uint8_t b : A2)
    this->bb_data_(b);
  this->bb_cmd_(0x92);

  this->mosi_pin_->pin_mode(gpio::FLAG_INPUT | gpio::FLAG_PULLUP);
  delayMicroseconds(2);
  (void) this->bb_read_cs_();  // Blindbyte
  uint8_t first = this->bb_read_cs_();
  if (first != 0xA5) {
    for (uint8_t i = 1; i < 0x70; i++)
      (void) this->bb_read_cs_();
    first = this->bb_read_cs_();
  }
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
    ESP_LOGE(TAG, "OTP: Pruefbyte 0xA5 fehlt in beiden Baenken");
    return false;
  }
  static const uint8_t TRES[] = {0x01, 0xE0, 0x03, 0x20};  // 480 x 800
  if (memcmp(&this->otp_[OTP_TRES], TRES, sizeof TRES) != 0) {
    ESP_LOGE(TAG, "OTP unplausibel: Aufloesung %02X %02X %02X %02X (erwartet 01 E0 03 20)", this->otp_[OTP_TRES],
             this->otp_[OTP_TRES + 1], this->otp_[OTP_TRES + 2], this->otp_[OTP_TRES + 3]);
    return false;
  }
  return true;
}

// Erst die Chip-ID, das OTP nur bei passender Kennung (oder skip_id_check).
// Passt die Kennung nicht, sperrt die Basis danach mit eigener Meldung.
bool SesEpaper74Y::init_panel_() {
  const uint32_t id = this->read_chip_id_();
  if (id != this->expected_chip_id_ && !this->skip_id_check_)
    return true;
  this->otp_valid_ = this->read_otp_();
  return this->otp_valid_;
}

void SesEpaper74Y::dump_panel_config_() {
  ESP_LOGCONFIG(TAG, "  OTP: %s, Register 00 zuerst %02X %02X", this->otp_valid_ ? "gueltig" : "UNGUELTIG",
                this->otp_[OTP_PSR_INIT], this->otp_[OTP_PSR_INIT + 1]);
}

// ---------- Bildaufbau ----------------------------------------------------------

void SesEpaper74Y::build_refresh_ops_() {
  const uint8_t *otp = this->otp_;
  static const uint8_t PSR_AUS[] = {0x07, 0x2B, 0x01};
  this->ops_.reserve(64);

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
  this->op_cmd1_(0xE6, this->temperature_);
  this->op_cmd1_(0xE0, 0x02);
  this->op_cmd_(0xA5, nullptr, 0);
  this->op_wait_busy_(2000, true);
  const size_t abbruch2 = this->op_skip_if_failed_();
  this->op_cmd_(0x01, &otp[OTP_PWR], 1);
  this->op_cmd_(0x00, &otp[OTP_PSR_INIT], 2);
  this->op_cmd_(0x61, &otp[OTP_TRES], 4);
  this->op_cmd_(0x00, &otp[OTP_PSR], 2);
  this->op_cmd_(0x06, &otp[OTP_BTST], 3);
  this->op_cmd_(0x03, &otp[OTP_PFS], 3);
  this->op_cmd_(0xE7, &otp[OTP_E7], 1);
  this->op_cmd_(0x65, &otp[OTP_R65], 4);
  this->op_cmd_(0x30, &otp[OTP_PLL], 1);
  this->op_cmd_(0x50, &otp[OTP_CDI], 1);
  this->op_cmd_(0x60, &otp[OTP_TCON], 2);
  this->op_cmd_(0xE3, &otp[OTP_E3], 1);
  this->op_cmd1_(0xFF, 0xA5);
  this->op_cmd_(0xEF, &otp[OTP_EF], 8);
  this->op_cmd_(0xDC, &otp[OTP_DC], 1);
  this->op_cmd_(0xDD, &otp[OTP_DD], 1);
  this->op_cmd_(0xDE, &otp[OTP_DE], 1);
  this->op_cmd_(0xE8, &otp[OTP_E8], 1);
  this->op_cmd_(0xDA, &otp[OTP_DA], 1);
  this->op_cmd1_(0xFF, 0xE3);
  this->op_cmd1_(0xE9, 0x01);

  // Bild, in zwei Haelften
  this->op_cmd_(0x10, this->black_, this->plane_bytes_);
  this->op_data_(0x10, this->red_, this->plane_bytes_);

  // Power on und Refresh (COG_update). Haengt Power on: kein Refresh, aber
  // die Hochspannung wird trotzdem abgebaut.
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

  // Hochspannung kontrolliert abbauen (COG_stopDCDC)
  this->op_critical_(false);
  this->op_cmd1_(0x02, 0x00);  // Power off
  this->op_wait_busy_(5000, false);
  this->op_cmd_(0x00, PSR_AUS, sizeof PSR_AUS);
  this->op_cmd1_(0xFF, 0xA5);
  this->op_delay_ms_(400);
  this->op_critical_(true);  // die kurzen Wartezeiten genau einhalten
  this->op_cmd2_(0xEE, 0xA0, 0x1E);
  this->op_delay_ms_(4);
  this->op_cmd2_(0xEE, 0x00, 0x00);
  this->op_delay_ms_(3);
  this->op_cmd1_(0xFF, 0xE3);
  this->op_critical_(false);
  // Erst nach 6 s darf die Versorgung weg oder der ESP schlafen. Das Warten
  // blockiert nicht; on_refresh_done kommt danach.
  this->op_delay_ms_(6000);

  this->skip_to_(abbruch1);
  this->skip_to_(abbruch2);
}

}  // namespace esphome::ses_epaper
