// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Ablauf nach der Pervasive-Displays-Doku "Medium BW/BWR, Update procedure"
// und PervasiveDisplays/EPD_Driver_GU_large (IST7136, BSD-Lizenz, Hinweis in LICENSE).
// Portierung von src/Epd565.cpp auf ESPHome, Ablauf unveraendert.
#include "ses_epaper_565.h"

#include "esphome/core/log.h"

namespace esphome::ses_epaper {

static const char *const TAG = "ses_epaper.565";

// Natives Format: 600 Zeilen zu je 448 Pixeln (56 Byte), MSB = erstes Pixel.
static constexpr uint32_t LINE_BYTES = 56;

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
  OTP_SOFTSTART = 0x28,
};

// Querformat (Flexkabel unten): Zeile = x, Pixel in der Zeile = 447 - y.
void SesEpaper565::map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const {
  const int p = this->height_ - 1 - y;
  index = (uint32_t) x * LINE_BYTES + (p >> 3);
  mask = 0x80 >> (p & 7);
}

bool SesEpaper565::init_panel_() {
  this->otp_valid_ = this->read_otp_();
  return this->otp_valid_;
}

void SesEpaper565::dump_panel_config_() {
  ESP_LOGCONFIG(TAG, "  OTP: %s", this->otp_valid_ ? "gueltig" : "UNGUELTIG");
}

// B9 liefert ein Leerbyte, danach 128 Byte OTP ab Adresse 0.
bool SesEpaper565::read_otp_() {
  this->bb_read_begin_(0xB9, 5);
  (void) this->bb_read_();
  for (uint8_t &b : this->otp_)
    b = this->bb_read_();
  this->bb_read_end_();

  // Plausibel, wenn DUW 56 Byte x 600 Zeilen beschreibt
  const uint8_t *d = &this->otp_[OTP_DUW];
  const uint16_t lines = (uint16_t) ((d[4] | (d[5] << 8)) - (d[2] | (d[3] << 8)) + 1);
  const uint16_t bytes = (uint16_t) (d[1] - d[0] + 1);
  if (lines != this->width_ || bytes != LINE_BYTES) {
    ESP_LOGE(TAG, "OTP unplausibel: DUW %u Zeilen x %u Byte (erwartet 600 x 56)", lines, bytes);
    return false;
  }
  return true;
}

void SesEpaper565::build_power_on_ops_() {
  const uint8_t *otp = this->otp_;
  this->op_cmd1_(0x05, 0x7d);
  this->op_delay_ms_(200);
  this->op_cmd1_(0x05, 0x00);
  this->op_delay_ms_(10);
  this->op_cmd_(0xd8, &otp[OTP_MS_SYNC], 1);
  this->op_cmd_(0xd6, &otp[OTP_BVSS], 1);
  this->op_cmd1_(0xa7, 0x10);
  this->op_delay_ms_(100);
  this->op_cmd1_(0xa7, 0x00);
  this->op_delay_ms_(100);
  this->op_cmd1_(0x44, 0x00);
  this->op_cmd1_(0x45, 0x80);
  this->op_cmd1_(0xa7, 0x10);
  this->op_delay_ms_(100);
  this->op_cmd1_(0xa7, 0x00);
  this->op_delay_ms_(100);
  this->op_cmd1_(0x44, 0x06);
  this->op_cmd1_(0x45, this->temperature_);
  this->op_cmd1_(0xa7, 0x10);
  this->op_delay_ms_(100);
  this->op_cmd1_(0xa7, 0x00);
  this->op_delay_ms_(100);
  this->op_cmd_(0x60, &otp[OTP_TCON], 1);
  this->op_cmd_(0x61, &otp[OTP_STV_DIR], 1);
  this->op_cmd_(0x02, &otp[OTP_VCOM], 1);

  // Hochspannung in 4 Stufen hochfahren, Tabelle aus dem OTP (je 8 Byte)
  for (int s = 0; s < 4; s++) {
    const uint8_t *t = &otp[OTP_SOFTSTART + s * 8];
    const int repeat = t[0] & 0x7F;
    if (t[0] & 0x80) {  // Format 1: PHL/PHH schrittweise aendern
      uint8_t ph0 = t[1], ph1 = t[2];
      const uint32_t dly = t[7] & 0x7F;
      for (int r = 0; r < repeat; r++) {
        this->op_cmd_(0x09, &t[5], 1);
        ph0 = (uint8_t) (ph0 + t[3]);
        ph1 = (uint8_t) (ph1 + t[4]);
        this->op_cmd2_(0x51, ph0, ph1);
        this->op_cmd_(0x09, &t[6], 1);
        if (t[7] & 0x80)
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

void SesEpaper565::build_refresh_ops_() {
  const uint8_t *otp = this->otp_;
  this->ops_.reserve(160);

  this->op_reset_();
  this->op_cmd_(0x01, &otp[OTP_DCTL], 1);                 // DCTL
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
  this->op_delay_ms_(15);
  this->op_cmd1_(0x09, 0x00);
  this->op_release_pins_();
  this->op_critical_(false);
}

}  // namespace esphome::ses_epaper
