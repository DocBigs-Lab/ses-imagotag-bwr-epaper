// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// 2,66" Schwarz/Weiss/Rot/Gelb aus SES-imagotag V300 2.6 BWRY (EDG5-0260-A),
// Pervasive E2266QS0F9 (Spectra 4), Chip-ID 0x830201, 296 x 152. Experimentell.
// Portierung von src/Epd266Y.*: Ablauf wie Pervasive_BWRY_Small fuer 266-QS-0F,
// alle Registerwerte aus dem OTP des Panels. Flexkabel rechts.
// Details: doc/panel-2.66-zoll-bwry.md
#pragma once

#include "ses_epaper.h"

namespace esphome::ses_epaper {

class SesEpaper266Y : public SesEpaperBase {
 public:
  SesEpaper266Y() : SesEpaperBase("SES-imagotag 2.66\" BWRY (E2266QS0F9)", 296, 152, 0x830201) {
    this->temperature_ = 25;
  }

  // Temperatur direkt in Grad C, 0 bis 50 (Standard 25).
  void set_temperature(float celsius) override;

  void fill(Color color) override;

  // 48 Byte OTP des Panels (gueltig nach setup()).
  const uint8_t *otp() const { return this->otp_; }

 protected:
  // Nicht benutzt: 2 Bit je Pixel, siehe draw_absolute_pixel_internal()
  void map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const override {
    index = 0;
    mask = 0;
  }
  void draw_absolute_pixel_internal(int x, int y, Color color) override;
  bool init_panel_() override;
  void build_refresh_ops_() override;
  void dump_panel_config_() override;
  void hardware_reset_blocking_() override;

  bool read_otp_();
  void bb_cmd_(uint8_t c);
  void bb_data_(uint8_t b);
  uint8_t bb_read_cs_();

  uint8_t otp_[48]{};
  bool otp_valid_{false};
};

}  // namespace esphome::ses_epaper
