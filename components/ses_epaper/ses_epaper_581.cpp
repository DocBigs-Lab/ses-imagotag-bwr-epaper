// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Ablauf nach der Pervasive-Displays-Doku "Medium BW/BWR, Update procedure",
// Generation 06 abgeglichen mit PervasiveDisplays/Pervasive_Wide_Medium,
// Generation 0G mit dem Ablauf des 5,65". Portierung von src/Epd581.cpp, Ablauf unveraendert.
#include "ses_epaper_581.h"

#include "esphome/core/log.h"

namespace esphome::ses_epaper {

static const char *const TAG = "ses_epaper.581";

// Natives Format: 720 Zeilen zu je 256 Pixeln (32 Byte), MSB = erstes Pixel.
static constexpr uint32_t LINE_BYTES = 32;

// OTP-Adressen laut Pervasive-Doku "Medium BW/BWR"
enum : uint8_t {
  OTP_TCON = 0x0B,
  OTP_DRFW = 0x0C,
  OTP_DCTL = 0x10,
  OTP_VCOM = 0x11,
  OTP_RAM_RW = 0x12,
  OTP_DUW = 0x15,
  OTP_STV_DIR = 0x1B,
  OTP_MS_SYNC = 0x1C,
  OTP_BVSS = 0x1D,
  OTP_VCOM_CTRL = 0x1F,
  OTP_SOFTSTART = 0x28,
};
static constexpr uint8_t KENNUNG_06 = 0x16;  // erstes OTP-Byte, E2581JS061
static constexpr uint8_t KENNUNG_0G = 0x17;  // erstes OTP-Byte, E2581JS0G1

void SesEpaper581::set_temperature(float celsius) {
  this->temperature_c_ = celsius;
  float v;
  if (this->gen06_) {
    // Generation 06: T + 0x28, also 25 C = 0x41, gueltig 0x19 (-15 C) bis 0x64 (60 C)
    v = 0x28 + celsius;
    if (v < 0x19)
      v = 0x19;
    if (v > 0x64)
      v = 0x64;
  } else {
    // Generation 0G: T * 2 + 0x50, also 25 C = 0x82
    v = 0x50 + celsius * 2.0f;
    if (v < 0)
      v = 0;
    if (v > 0xFE)
      v = 0xFE;
  }
  this->temperature_ = (uint8_t) (v + 0.5f);
}

// Querformat (Flexkabel rechts, wie im Preisschild): Zeile = 719 - x, Pixel = y.
// Gilt fuer beide Generationen.
void SesEpaper581::map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const {
  index = (uint32_t) (this->width_ - 1 - x) * LINE_BYTES + (y >> 3);
  mask = 0x80 >> (y & 7);
}

bool SesEpaper581::init_panel_() {
  this->otp_valid_ = this->read_otp_();
  this->expected_chip_id_ = this->gen06_ ? 0x168705 : 0x71385A;
  this->set_temperature(this->temperature_c_);  // Skala haengt von der Generation ab
  return this->otp_valid_;
}

void SesEpaper581::dump_panel_config_() {
  ESP_LOGCONFIG(TAG, "  OTP: %s, Generation %s", this->otp_valid_ ? "gueltig" : "UNGUELTIG",
                this->gen06_ ? "06 (E2581JS061)" : "0G (E2581JS0G1)");
}

// Generation 06: 5, 2, 4, 20, 5 ms (Pervasive_Wide_Medium), 0G: wie die Basis.
void SesEpaper581::hardware_reset_blocking_() {
  if (!this->gen06_) {
    SesEpaperBase::hardware_reset_blocking_();
    return;
  }
  delay(5);
  this->reset_pin_->digital_write(true);
  delay(2);
  this->reset_pin_->digital_write(false);
  delay(4);
  this->reset_pin_->digital_write(true);
  delay(20);
  this->cs_pin_->digital_write(true);
  delay(5);
}

void SesEpaper581::build_reset_ops_() {
  if (!this->gen06_) {
    this->op_reset_();
    return;
  }
  this->op_delay_ms_(5);
  this->op_pin_(PIN_RST, true);
  this->op_delay_ms_(2);
  this->op_pin_(PIN_RST, false);
  this->op_delay_ms_(4);
  this->op_pin_(PIN_RST, true);
  this->op_delay_ms_(20);
  this->op_pin_(PIN_CS, true);
  this->op_delay_ms_(5);
}

// B9 liefert ein Leerbyte, danach 128 Byte OTP ab Adresse 0.
bool SesEpaper581::read_otp_() {
  this->bb_read_begin_(0xB9, 5);
  (void) this->bb_read_();
  for (uint8_t &b : this->otp_)
    b = this->bb_read_();
  this->bb_read_end_();

  // Plausibel, wenn DUW 32 Byte x 720 Zeilen beschreibt. Generation 06 schreibt
  // die Bytes einer Zeile rueckwaerts (31..0), Generation 0G vorwaerts (0..31).
  const uint8_t *d = &this->otp_[OTP_DUW];
  const uint16_t lines = (uint16_t) ((d[4] | (d[5] << 8)) - (d[2] | (d[3] << 8)) + 1);
  const uint16_t bytes = (uint16_t) (abs((int) d[1] - (int) d[0]) + 1);
  if (lines != this->width_ || bytes != LINE_BYTES) {
    ESP_LOGE(TAG, "OTP unplausibel: DUW %u Zeilen x %u Byte (erwartet 720 x 32)", lines, bytes);
    return false;
  }
  if (this->otp_[0] == KENNUNG_06 && d[0] > d[1]) {
    this->gen06_ = true;
    return true;
  }
  if (this->otp_[0] == KENNUNG_0G && d[0] < d[1]) {
    this->gen06_ = false;
    return true;
  }
  ESP_LOGE(TAG, "OTP-Kennung 0x%02X unbekannt (erwartet 0x16 oder 0x17)", this->otp_[0]);
  return false;
}

void SesEpaper581::build_power_on_ops_() {
  const uint8_t *otp = this->otp_;
  const bool g06 = this->gen06_;
  const uint32_t d_on = g06 ? 50 : 200, d_off = g06 ? 1 : 10;
  const uint32_t d_pulse = g06 ? 2 : 100, d_after = g06 ? 10 : 100;
  this->op_cmd1_(0x05, 0x7d);
  this->op_delay_ms_(d_on);
  this->op_cmd1_(0x05, 0x00);
  this->op_delay_ms_(d_off);
  this->op_cmd_(0xd8, &otp[OTP_MS_SYNC], 1);
  this->op_cmd_(0xd6, &otp[OTP_BVSS], 1);
  this->op_cmd1_(0xa7, 0x10);
  this->op_delay_ms_(d_pulse);
  this->op_cmd1_(0xa7, 0x00);
  this->op_delay_ms_(d_after);
  this->op_cmd1_(0x44, 0x00);
  this->op_cmd1_(0x45, 0x80);
  this->op_cmd1_(0xa7, 0x10);
  this->op_delay_ms_(d_pulse);
  this->op_cmd1_(0xa7, 0x00);
  this->op_delay_ms_(d_after);
  this->op_cmd1_(0x44, 0x06);
  this->op_cmd1_(0x45, this->temperature_);
  this->op_cmd1_(0xa7, 0x10);
  this->op_delay_ms_(d_pulse);
  this->op_cmd1_(0xa7, 0x00);
  this->op_delay_ms_(d_after);
  this->op_cmd_(0x60, &otp[OTP_TCON], 1);
  this->op_cmd_(0x61, &otp[OTP_STV_DIR], 1);
  this->op_cmd_(0x02, &otp[OTP_VCOM], 1);
  if (g06)
    this->op_cmd_(0x03, &otp[OTP_VCOM_CTRL], 1);  // nur Generation 06

  // Hochspannung in 4 Stufen hochfahren, Tabelle aus dem OTP (je 8 Byte)
  for (int s = 0; s < 4; s++) {
    const uint8_t *t = &otp[OTP_SOFTSTART + s * 8];
    const int repeat = t[0] & 0x7F;
    if (g06 || (t[0] & 0x80)) {  // Format 1: PHL/PHH schrittweise aendern
      uint8_t ph0 = t[1], ph1 = t[2];
      const uint32_t dly = t[7] & 0x7F;
      const bool ms = g06 || (t[7] & 0x80);  // Generation 06: immer ms
      for (int r = 0; r < repeat; r++) {
        this->op_cmd_(0x09, &t[5], 1);
        ph0 = (uint8_t) (ph0 + t[3]);
        ph1 = (uint8_t) (ph1 + t[4]);
        this->op_cmd2_(0x51, ph0, ph1);
        this->op_cmd_(0x09, &t[6], 1);
        if (ms)
          this->op_delay_ms_(dly);
        else
          this->op_delay_us_(10 * dly);
      }
    } else {  // Format 2: nur Schalter mit zwei Wartezeiten
      const uint32_t da = t[3] & 0x7F, db = t[4] & 0x7F;
      for (int r = 0; r < repeat; r++) {
        this->op_cmd_(0x09, &t[1], 1);
        if (t[3] & 0x80)
          this->op_delay_ms_(da);
        else
          this->op_delay_us_(10 * da);
        this->op_cmd_(0x09, &t[2], 1);
        if (t[4] & 0x80)
          this->op_delay_ms_(db);
        else
          this->op_delay_us_(10 * db);
      }
    }
  }
}

void SesEpaper581::build_refresh_ops_() {
  const uint8_t *otp = this->otp_;
  this->ops_.reserve(160);

  this->build_reset_ops_();
  if (this->gen06_)
    this->op_cmd2_(0x01, otp[OTP_DCTL], 0x00);  // DCTL, 2 Byte bei Generation 06
  else
    this->op_cmd_(0x01, &otp[OTP_DCTL], 1);     // 1 Byte bei Generation 0G
  this->op_cmd_(0x13, &otp[OTP_DUW], 6);                  // DUW
  this->op_cmd_(0x90, &otp[OTP_DRFW], 4);                 // DRFW
  this->op_cmd_(0x12, &otp[OTP_RAM_RW], 3);               // RAM_RW
  this->op_cmd_(0x10, this->black_, this->plane_bytes_);  // Ebene schwarz
  this->op_cmd_(0x12, &otp[OTP_RAM_RW], 3);               // RAM_RW
  this->op_cmd_(0x11, this->red_, this->plane_bytes_);    // Ebene rot

  // Einschalten bis zum Start des Refresh am Stueck, Wartezeiten wie im Arduino-Treiber
  this->op_critical_(true);
  this->build_power_on_ops_();
  this->op_wait_busy_(5000, true);
  this->op_cmd1_(0x15, 0x3c);  // Refresh
  this->op_delay_ms_(5);
  this->op_critical_(false);
  this->op_mark_(MARK_REFRESH_START);
  this->op_wait_busy_(90000, true);
  this->op_mark_(MARK_REFRESH_END);

  // Ausschalten
  this->op_wait_busy_(5000, false);
  this->op_critical_(true);
  this->op_cmd1_(0x09, 0x7f);
  this->op_cmd1_(0x05, 0x3d);
  this->op_cmd1_(0x09, 0x7e);
  this->op_delay_ms_(this->gen06_ ? 60 : 15);
  this->op_cmd1_(0x09, 0x00);
  this->op_release_pins_();
  this->op_critical_(false);
}

}  // namespace esphome::ses_epaper
