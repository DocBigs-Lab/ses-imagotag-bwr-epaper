// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// 4,2" BWR aus SES-imagotag-Preisschildern, Pervasive E2417JS0D1,
// UC8176-kompatibler Controller, 400 x 300. Portierung von src/Epd42.*.
// Der Controller steuert die Hochspannung selbst (interner Timing-Controller).
// Details: doc/panel-4.2-zoll.md
#pragma once

#include "ses_epaper.h"

namespace esphome::ses_epaper {

class SesEpaper42 : public SesEpaperBase {
 public:
  SesEpaper42() : SesEpaperBase("SES-imagotag 4.2\" BWR (E2417JS0D1)", 400, 300, 0x0007FF) {
    this->temperature_ = 25;
  }

  // Befehl E5 erwartet die Temperatur direkt in Grad C, 0 bis 50. Sie waehlt die
  // Ansteuerkurve: bleibt Schwarz grau, hilft ein niedrigerer Wert.
  void set_temperature(float celsius) override;

 protected:
  void map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const override;
  void build_refresh_ops_() override;
  void hardware_reset_blocking_() override;
};

}  // namespace esphome::ses_epaper
