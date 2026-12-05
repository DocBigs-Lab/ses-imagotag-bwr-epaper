// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Vorschau-Display fuer den Rechner (ESPHome host): zeichnet wie ses_epaper in
// Weiss/Schwarz/Rot (gleiche Farbzuordnung) und schreibt nach jedem update()
// eine PPM-Datei.
#pragma once
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
#include "esphome/components/display/display_buffer.h"
#include "esphome/core/log.h"

namespace esphome::ses_preview {

class SesPreview : public display::DisplayBuffer {
 public:
  SesPreview(int w, int h, const char *file) : w_(w), h_(h), file_(file), px_(w * h, 0) {}
  // Wie ses_epaper im Leerlauf: ohne laufende Schleife gilt das Display fuer
  // LVGL (update_when_display_idle) als frei.
  void setup() override { this->disable_loop(); }
  void loop() override { this->disable_loop(); }
  display::DisplayType get_display_type() override { return display::DisplayType::DISPLAY_TYPE_COLOR; }
  void update() override {
    this->do_update_();
    FILE *f = fopen(this->file_.c_str(), "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", this->w_, this->h_);
    static const uint8_t pal[3][3] = {{242, 240, 232}, {25, 25, 25}, {196, 30, 32}};
    for (uint8_t p : this->px_) fwrite(pal[p], 1, 3, f);
    fclose(f);
    ESP_LOGI("ses_preview", "Bild geschrieben: %s", this->file_.c_str());
  }
  // Gleiche Zuordnung wie ses_epaper
  static uint8_t ink(Color c) {
    if (c.r > c.g + c.b && c.r > 127) return 2;
    if (c.r + c.g + c.b >= 382) return 0;
    return 1;
  }
  void fill(Color c) override { std::fill(this->px_.begin(), this->px_.end(), ink(c)); }
  void clear() override { this->fill(display::COLOR_ON); }

 protected:
  int get_width_internal() override { return this->w_; }
  int get_height_internal() override { return this->h_; }
  void draw_absolute_pixel_internal(int x, int y, Color c) override {
    if (x < 0 || y < 0 || x >= this->w_ || y >= this->h_) return;
    this->px_[y * this->w_ + x] = ink(c);
  }
  int w_, h_;
  std::string file_;
  std::vector<uint8_t> px_;
};

}  // namespace esphome::ses_preview
