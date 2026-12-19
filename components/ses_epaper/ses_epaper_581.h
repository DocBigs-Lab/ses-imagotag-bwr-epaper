// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// 5,81" BWR aus SES-imagotag VUSION 5.9 BWR GU110 (EDG3-0590-A), 720 x 256.
// Zwei Varianten, erkannt am ersten OTP-Byte:
//   0x16  Pervasive E2581JS061, Generation 06, Chip-ID 0x168705
//   0x17  Pervasive E2581JS0G1, Generation 0G, Chip-ID 0x71385A
// Bild bei beiden richtig herum mit dem Flexkabel rechts (wie im Preisschild).
// Portierung von src/Epd581.*. Alle Panelparameter kommen aus dem OTP des Panels.
// Details: doc/panel-5.81-zoll.md
#pragma once

#include "ses_epaper.h"

namespace esphome::ses_epaper {

class SesEpaper581 : public SesEpaperBase {
 public:
  SesEpaper581() : SesEpaperBase("SES-imagotag 5.81\" BWR (E2581JS061/E2581JS0G1)", 720, 256, 0x168705) {
    this->temperature_ = 0x41;
  }

  // Skala haengt von der Generation ab: 06 = T + 0x28 (-15 bis 60 Grad C),
  // 0G = T * 2 + 0x50 wie beim 5,65". Vor dem Lesen des OTP gilt Generation 06.
  void set_temperature(float celsius) override;

  // 128 Byte OTP des Panels (gueltig nach setup()).
  const uint8_t *otp() const { return this->otp_; }
  // true = Generation 06 (E2581JS061), false = Generation 0G (E2581JS0G1).
  bool is_gen06() const { return this->gen06_; }

 protected:
  void map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const override;
  bool init_panel_() override;
  void build_refresh_ops_() override;
  void dump_panel_config_() override;
  void hardware_reset_blocking_() override;

  bool read_otp_();
  void build_reset_ops_();
  void build_power_on_ops_();

  uint8_t otp_[128]{};
  bool otp_valid_{false};
  bool gen06_{true};
};

}  // namespace esphome::ses_epaper
