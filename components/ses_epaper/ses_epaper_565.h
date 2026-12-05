// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// 5,65" BWR aus SES-imagotag VUSION 6.0 (EDG3-0600-A), Pervasive E2565JS0B1,
// Treiberchip IST7136, 600 x 448. Portierung von src/Epd565.*.
// Alle Panelparameter kommen aus dem OTP des Panels. Details: doc/panel-5.65-zoll.md
#pragma once

#include "ses_epaper.h"

namespace esphome::ses_epaper {

class SesEpaper565 : public SesEpaperBase {
 public:
  SesEpaper565() : SesEpaperBase("SES-imagotag 5.65\" BWR (E2565JS0B1)", 600, 448, 0x71365A) {}

  // 128 Byte OTP des Panels (gueltig nach setup()).
  const uint8_t *otp() const { return this->otp_; }

 protected:
  void map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const override;
  bool init_panel_() override;
  void build_refresh_ops_() override;
  void dump_panel_config_() override;

  bool read_otp_();
  void build_power_on_ops_();

  uint8_t otp_[128]{};
  bool otp_valid_{false};
};

}  // namespace esphome::ses_epaper
