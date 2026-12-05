// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
#include "common.h"
#include "ses_epaper_74.h"
#include "ses_epaper_565.h"
#include "ses_epaper_42.h"
#include "ses_epaper_581.h"
bool g_log = false;
using namespace esphome;
struct Pins {
  SimPin clk{sim::CLK, false}, din{sim::DIN, false}, cs{sim::CS, false}, dc{sim::DC, false}, rst{sim::RST, false},
      busy{sim::BUSY, true};
};
template<typename D>
static Run run(D &d, uint32_t loop_gap_ms, int w, int h, uint32_t shutdown_after_ms = 0, bool skip = false) {
  Run r;
  static Pins p;
  d.set_clk_pin(&p.clk); d.set_mosi_pin(&p.din); d.set_cs_pin(&p.cs); d.set_dc_pin(&p.dc);
  d.set_reset_pin(&p.rst); d.set_busy_pin(&p.busy);
  d.set_temperature(25);
  d.set_skip_id_check(skip);
  sim::start_recording();
  d.setup();
  r.setup = sim::take_events();
  r.chip = d.chip_id();
  r.failed = d.is_failed();
  d.writer_ = [w, h](display::Display &it) {
    for (auto &px : pattern(w, h))
      it.draw_pixel_at(px.x, px.y, px.c == 1 ? Color(0, 0, 0) : px.c == 2 ? Color(255, 0, 0) : Color(255, 255, 255));
  };
  sim::start_recording();
  d.update();
  int guard = 0;
  uint32_t verstrichen = 0;
  while (d.is_refreshing() && guard++ < 1000000) {
    sim::advance_ns((uint64_t) loop_gap_ms * 1000000ull);
    verstrichen += loop_gap_ms;
    if (shutdown_after_ms && verstrichen >= shutdown_after_ms) {
      d.on_shutdown();  // Neustart: OTA-Update oder Neustart aus Home Assistant
      break;
    }
    d.loop();
  }
  r.refresh = sim::take_events();
  return r;
}
Run esphome_74(uint32_t gap, uint32_t chip, bool skip) {
  sim::reset(chip, nullptr, 28000);
  static ses_epaper::SesEpaper74 *d = nullptr;
  d = new ses_epaper::SesEpaper74();
  d->set_dctl(0x08);
  return run(*d, gap, 800, 480, 0, skip);
}
Run esphome_565(const uint8_t *otp, uint32_t gap, uint32_t chip, bool skip) {
  sim::reset(chip, otp, 30000);
  auto *d = new ses_epaper::SesEpaper565();
  Run r = run(*d, gap, 600, 448, 0, skip);
  r.otp.assign(d->otp(), d->otp() + 128);
  return r;
}
Run esphome_42(uint32_t gap, uint32_t chip, bool skip) {
  sim::reset(chip, nullptr, 23000, 0x12, true);
  auto *d = new ses_epaper::SesEpaper42();
  return run(*d, gap, 400, 300, 0, skip);
}
Run esphome_581(const uint8_t *otp, uint32_t chip, uint32_t gap) {
  sim::reset(chip, otp, 46000);
  auto *d = new ses_epaper::SesEpaper581();
  Run r = run(*d, gap, 720, 256);
  r.otp.assign(d->otp(), d->otp() + 128);
  return r;
}
Run esphome_581_shutdown(const uint8_t *otp, uint32_t chip, uint32_t gap, uint32_t after_ms) {
  sim::reset(chip, otp, 46000);
  auto *d = new ses_epaper::SesEpaper581();
  Run r = run(*d, gap, 720, 256, after_ms);
  if (d->is_refreshing()) fprintf(stderr, "581 shutdown: laeuft nach on_shutdown() noch\n");
  return r;
}
