// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
#pragma once
#include <cstdint>
#include <vector>
#include "sim.h"
struct Px { int x, y, c; };  // c: 0 weiss, 1 schwarz, 2 rot
// Gleiches Muster fuer beide Treiber: Rahmen, Diagonale, rotes Rechteck, Rauschen
inline std::vector<Px> pattern(int w, int h) {
  std::vector<Px> v;
  for (int x = 0; x < w; x++) { v.push_back({x, 0, 1}); v.push_back({x, h - 1, 1}); }
  for (int y = 0; y < h; y++) { v.push_back({0, y, 1}); v.push_back({w - 1, y, 1}); }
  for (int i = 0; i < h; i++) v.push_back({i * w / h, i, 1});
  for (int y = 40; y < 120; y++) for (int x = 50; x < 250; x++) v.push_back({x, y, 2});
  uint32_t s = 12345;
  for (int i = 0; i < 5000; i++) {
    s = s * 1103515245u + 12345u;
    v.push_back({(int) ((s >> 8) % w), (int) ((s >> 16) % h), (int) ((s >> 4) % 3)});
  }
  return v;
}
struct Run {
  std::vector<sim::Event> setup, refresh;
  std::vector<uint8_t> otp;
  uint32_t chip = 0;
  bool begin_ok = true, display_ok = true;  // Arduino: Rueckgabe von begin()/display()
  bool failed = false;                      // ESPHome: Komponente gesperrt
};
// chip: Chip-ID, die das nachgebildete Panel liefert; skip: Pruefung abschalten
Run arduino_74(uint32_t chip = 0x71325A, bool skip = false);
Run arduino_565(const uint8_t *otp, uint32_t chip = 0x71365A, bool skip = false);
Run arduino_42(uint32_t chip = 0x0007FF, bool skip = false);
Run esphome_74(uint32_t loop_gap_ms, uint32_t chip = 0x71325A, bool skip = false);
Run esphome_565(const uint8_t *otp, uint32_t loop_gap_ms, uint32_t chip = 0x71365A, bool skip = false);
Run esphome_42(uint32_t loop_gap_ms, uint32_t chip = 0x0007FF, bool skip = false);
Run arduino_581(const uint8_t *otp, uint32_t chip);
// Neustart (on_shutdown) nach shutdown_after_ms Bildaufbau
Run esphome_581_shutdown(const uint8_t *otp, uint32_t chip, uint32_t loop_gap_ms, uint32_t shutdown_after_ms); Run esphome_581(const uint8_t *otp, uint32_t chip, uint32_t loop_gap_ms);
