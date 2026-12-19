// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// 7,4" BWR aus SES-imagotag-Preisschildern, Pervasive E2741ES083,
// Treiberchip IST7x32, 800 x 480. Portierung von src/Epd74.*.
// Details: doc/panel-7.4-zoll.md
#pragma once

#include "ses_epaper.h"

namespace esphome::ses_epaper {

class SesEpaper74 : public SesEpaperBase {
 public:
  SesEpaper74() : SesEpaperBase("SES-imagotag 7.4\" BWR (E2741ES083)", 800, 480, 0x71325A) {}

  // DCTL-Wert: 0x08 (IST7236, Standard) oder 0x00 (IST7232).
  void set_dctl(uint8_t dctl) { this->dctl_ = dctl; }

 protected:
  void map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const override;
  void build_refresh_ops_() override;
  void dump_panel_config_() override;

  void build_soft_start_ops_();

  uint8_t dctl_{0x08};
};

}  // namespace esphome::ses_epaper
