// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Befehlsfolge abgeleitet von PervasiveDisplays/EPD_Driver_GU_mid,
// Copyright (c) 2012-2021 Pervasive Displays Inc. (BSD-Lizenz, Hinweis in LICENSE).
// Portierung von src/Epd74.cpp auf ESPHome, Ablauf unveraendert.
#include "ses_epaper_74.h"

#include "esphome/core/log.h"

namespace esphome::ses_epaper {

static const char *const TAG = "ses_epaper.74";

// Natives Format: 800 Zeilen zu je 480 Pixeln (60 Byte), MSB = erstes Pixel.
static constexpr uint32_t LINE_BYTES = 60;

static const uint8_t DUW[] = {0x00, 0x3b, 0x00, 0x00, 0x1f, 0x03};
static const uint8_t DRFW[] = {0x00, 0x3b, 0x00, 0xc9};
static const uint8_t RAM_RW[] = {0x3b, 0x00, 0x14};

// Querformat (Flexkabel unten): Zeile = 799 - x, Pixel in der Zeile = y.
void SesEpaper74::map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const {
  index = (uint32_t) (this->width_ - 1 - x) * LINE_BYTES + (y >> 3);
  mask = 0x80 >> (y & 7);
}

void SesEpaper74::dump_panel_config_() { ESP_LOGCONFIG(TAG, "  DCTL: 0x%02X", this->dctl_); }

// Hochspannung in Stufen hochfahren (Werte aus dem Herstellercode)
void SesEpaper74::build_soft_start_ops_() {
  this->op_cmd1_(0x05, 0x7d);
  this->op_delay_ms_(200);
  this->op_cmd1_(0x05, 0x00);
  this->op_delay_ms_(10);
  this->op_cmd1_(0xc2, 0x3f);
  this->op_delay_ms_(1);
  this->op_cmd1_(0xd8, 0x00);  // MS_SYNC
  this->op_cmd1_(0xd6, 0x00);  // BVSS
  this->op_cmd1_(0xa7, 0x10);
  this->op_delay_ms_(100);
  this->op_cmd1_(0xa7, 0x00);
  this->op_delay_ms_(100);
  this->op_cmd2_(0x03, 0x00, 0x01);  // OSC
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
  this->op_cmd1_(0x60, 0x25);  // TCON
  this->op_cmd1_(0x61, 0x00);  // STV_DIR
  this->op_cmd1_(0x01, 0x00);  // DCTL
  this->op_cmd1_(0x02, 0x00);  // VCOM

  // i51 = {0x50, 0x01, 0x0a, 0x01}, i09 = {0x1f, 0x9f, 0x7f, 0xff}
  uint8_t i51[] = {0x50, 0x01, 0x0a, 0x01};
  this->op_cmd2_(0x51, i51[0], i51[1]);
  for (int v = 1; v <= 4; v++) {
    this->op_cmd1_(0x09, 0x1f);
    i51[1] = v;
    this->op_cmd2_(0x51, i51[0], i51[1]);
    this->op_cmd1_(0x09, 0x9f);
    this->op_delay_ms_(2);
  }
  for (int v = 1; v <= 10; v++) {
    this->op_cmd1_(0x09, 0x1f);
    i51[3] = v;
    this->op_cmd2_(0x51, i51[2], i51[3]);
    this->op_cmd1_(0x09, 0x9f);
    this->op_delay_ms_(2);
  }
  for (int v = 3; v <= 10; v++) {
    this->op_cmd1_(0x09, 0x7f);
    i51[3] = v;
    this->op_cmd2_(0x51, i51[2], i51[3]);
    this->op_cmd1_(0x09, 0xff);
    this->op_delay_ms_(2);
  }
  for (int v = 9; v >= 2; v--) {
    this->op_cmd1_(0x09, 0x7f);
    i51[2] = v;
    this->op_cmd2_(0x51, i51[2], i51[3]);
    this->op_cmd1_(0x09, 0xff);
    this->op_delay_ms_(2);
  }
  this->op_cmd1_(0x09, 0xff);
  this->op_delay_ms_(10);
}

void SesEpaper74::build_refresh_ops_() {
  this->ops_.reserve(200);

  this->op_reset_();
  this->op_cmd1_(0x01, this->dctl_);                      // DCTL
  this->op_cmd_(0x13, DUW, sizeof(DUW));                  // DUW
  this->op_cmd_(0x90, DRFW, sizeof(DRFW));                // DRFW
  this->op_cmd_(0x12, RAM_RW, sizeof(RAM_RW));            // RAM_RW
  this->op_cmd_(0x10, this->black_, this->plane_bytes_);  // Ebene schwarz
  this->op_cmd_(0x12, RAM_RW, sizeof(RAM_RW));            // RAM_RW
  this->op_cmd_(0x11, this->red_, this->plane_bytes_);    // Ebene rot

  // Einschalten bis zum Start des Refresh am Stueck, Wartezeiten wie im Arduino-Treiber
  this->op_critical_(true);
  this->build_soft_start_ops_();
  this->op_wait_busy_(5000, true);
  this->op_cmd1_(0x15, 0x3c);  // Refresh
  this->op_delay_ms_(5);
  this->op_critical_(false);
  this->op_mark_(MARK_REFRESH_START);
  this->op_wait_busy_(60000, true);
  this->op_mark_(MARK_REFRESH_END);

  // DC/DC sanft abschalten
  this->op_wait_busy_(5000, false);
  this->op_critical_(true);
  this->op_cmd1_(0x09, 0x7f);
  this->op_cmd1_(0x05, 0x7d);
  this->op_cmd1_(0x09, 0x00);
  this->op_delay_ms_(200);
  this->op_wait_busy_(5000, false);
  this->op_release_pins_();
  this->op_critical_(false);
}

}  // namespace esphome::ses_epaper
