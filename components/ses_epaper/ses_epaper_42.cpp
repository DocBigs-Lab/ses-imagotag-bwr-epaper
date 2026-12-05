// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Ablauf nach der Pervasive-Doku fuer kleine Panels mit internem Timing-Controller.
// Portierung von src/Epd42.cpp auf ESPHome, Ablauf unveraendert.
#include "ses_epaper_42.h"

namespace esphome::ses_epaper {

// Natives Format: 300 Zeilen zu je 400 Pixeln (50 Byte), MSB = erstes Pixel.
// Querformat (Flexkabel unten): (0,0) oben links, keine Umrechnung noetig.
static constexpr uint32_t LINE_BYTES = 50;

void SesEpaper42::set_temperature(float celsius) {
  if (celsius < 0)
    celsius = 0;
  if (celsius > 50)
    celsius = 50;
  this->temperature_c_ = celsius;
  this->temperature_ = (uint8_t) (celsius + 0.5f);
}

void SesEpaper42::map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const {
  index = (uint32_t) y * LINE_BYTES + (x >> 3);
  mask = 0x80 >> (x & 7);
}

void SesEpaper42::hardware_reset_blocking_() {
  this->reset_pin_->digital_write(true);
  delay(5);
  this->reset_pin_->digital_write(false);
  delay(10);
  this->reset_pin_->digital_write(true);
  delay(10);
}

void SesEpaper42::build_refresh_ops_() {
  this->ops_.reserve(40);

  // Reset 5/10/10 ms
  this->op_pin_(PIN_RST, true);
  this->op_delay_ms_(5);
  this->op_pin_(PIN_RST, false);
  this->op_delay_ms_(10);
  this->op_pin_(PIN_RST, true);
  this->op_delay_ms_(10);

  this->op_wait_busy_(2000, true);
  this->op_cmd1_(0x00, 0x0E);  // Soft-Reset
  this->op_wait_busy_(2000, true);
  this->op_cmd1_(0xE5, this->temperature_);  // Temperatur in Grad C
  this->op_cmd1_(0xE0, 0x02);                // Temperatur aktivieren
  this->op_cmd2_(0x00, 0xCF, 0x8D);          // Panel-Einstellung
  this->op_cmd_(0x10, this->black_, this->plane_bytes_);  // Ebene schwarz
  this->op_cmd_(0x13, this->red_, this->plane_bytes_);    // Ebene rot

  // Einschalten bis zum Start des Refresh am Stueck, Wartezeiten wie im Arduino-Treiber
  this->op_critical_(true);
  this->op_cmd1_(0x04, 0x00);  // Power ON
  this->op_wait_busy_(5000, true);
  this->op_cmd_(0x12, nullptr, 0);  // Refresh
  this->op_delay_ms_(5);
  this->op_critical_(false);
  this->op_mark_(MARK_REFRESH_START);
  this->op_wait_busy_(120000, true);  // bei 5 Grad C ca. 55 s
  this->op_mark_(MARK_REFRESH_END);

  this->op_cmd1_(0x02, 0x00);  // Power OFF
  this->op_wait_busy_(5000, false);
}

}  // namespace esphome::ses_epaper
