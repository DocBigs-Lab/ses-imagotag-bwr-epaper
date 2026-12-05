// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
#include "common.h"
#include "Epd74.h"
#include "Epd565.h"
#include "Epd42.h"
#include "Epd581.h"
template<typename E> static void draw(E &e, int w, int h) {
  for (auto &p : pattern(w, h)) e.drawPixel(p.x, p.y, p.c == 1 ? EPD_BLACK : p.c == 2 ? EPD_RED : EPD_WHITE);
}
// begin() liest die Kennung. Passt sie nicht, liefert begin() false und
// display() darf nichts senden.
Run arduino_74(uint32_t chip, bool skip) {
  Run r;
  sim::reset(chip, nullptr, 28000);
  sim::start_recording();
  Epd74 e;
  if (skip) e.skipIdCheck();
  r.begin_ok = e.begin();
  r.chip = e.chipId();
  r.setup = sim::take_events();
  draw(e, 800, 480);
  sim::start_recording();
  r.display_ok = e.display();
  r.refresh = sim::take_events();
  return r;
}
Run arduino_565(const uint8_t *otp, uint32_t chip, bool skip) {
  Run r;
  sim::reset(chip, otp, 30000);
  sim::start_recording();
  Epd565 e;
  if (skip) e.skipIdCheck();
  r.begin_ok = e.begin();
  r.otp.assign(e.otp(), e.otp() + 128);
  r.chip = e.chipId();
  r.setup = sim::take_events();
  draw(e, 600, 448);
  sim::start_recording();
  r.display_ok = e.display();
  r.refresh = sim::take_events();
  return r;
}
Run arduino_42(uint32_t chip, bool skip) {
  Run r;
  sim::reset(chip, nullptr, 23000, 0x12, true);
  sim::start_recording();
  Epd42 e;
  if (skip) e.skipIdCheck();
  r.begin_ok = e.begin();
  r.chip = e.chipId();
  r.setup = sim::take_events();
  draw(e, 400, 300);
  sim::start_recording();
  r.display_ok = e.display();
  r.refresh = sim::take_events();
  return r;
}
Run arduino_581(const uint8_t *otp, uint32_t chip) {
  Run r;
  sim::reset(chip, otp, 46000);
  sim::start_recording();
  Epd581 e;
  r.begin_ok = e.begin();
  r.otp.assign(e.otp(), e.otp() + 128);
  r.chip = e.chipId();
  r.setup = sim::take_events();
  e.setTemperature(25);
  draw(e, 720, 256);
  sim::start_recording();
  r.display_ok = e.display();
  r.refresh = sim::take_events();
  return r;
}
