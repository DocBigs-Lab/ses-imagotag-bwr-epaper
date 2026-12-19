// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// 7,4" Schwarz/Weiss/Rot/Gelb aus SES-imagotag E300 7.4 BWRY (EDB2-0740-A),
// Pervasive E2741QS0B3 (Spectra 4), Chip-ID 0x0D0401, 800 x 480.
// Portierung von src/Epd74Y.*: Ablauf wie Pervasive_BWRY_Medium fuer 741-QS-0B,
// alle Registerwerte aus dem OTP des Panels. Flexkabel unten (bis 2.4.0 oben).
// Details: doc/panel-7.4-zoll-bwry.md
#pragma once

#include "ses_epaper.h"

namespace esphome::ses_epaper {

class SesEpaper74Y : public SesEpaperBase {
 public:
  SesEpaper74Y() : SesEpaperBase("SES-imagotag 7.4\" BWRY (E2741QS0B3)", 800, 480, 0x0D0401) {
    this->temperature_ = 25;
  }

  // Temperatur direkt in Grad C, 0 bis 50 (Standard 25).
  void set_temperature(float celsius) override;

  void fill(Color color) override;

  // 112 Byte OTP des Panels (gueltig nach setup()).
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

  uint8_t otp_[112]{};
  bool otp_valid_{false};
};

}  // namespace esphome::ses_epaper
