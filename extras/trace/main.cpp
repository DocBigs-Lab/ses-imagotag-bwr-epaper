// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
// Vergleich der Pin-Signale Arduino-Treiber gegen ESPHome-Komponente, siehe README.md
#include "common.h"

static void dump(const char *title, const std::vector<sim::Event> &ev) {
  printf("--- %s (%zu Ereignisse)\n", title, ev.size());
  uint64_t prev = ev.empty() ? 0 : ev[0].t0_ns;
  for (auto &e : ev) {
    printf("  %+9.3f ms  %s\n", (e.t0_ns - prev) / 1e6, e.text.c_str());
    prev = e.t1_ns;
  }
}

// Vergleicht Inhalt exakt und die Pausen zwischen den Ereignissen.
static bool compare(const char *name, const std::vector<sim::Event> &a, const std::vector<sim::Event> &b,
                    double tol_ms) {
  printf("\n=== %s: Arduino %zu / ESPHome %zu Ereignisse\n", name, a.size(), b.size());
  size_t n = std::min(a.size(), b.size());
  size_t first = n;
  for (size_t i = 0; i < n; i++)
    if (a[i].text != b[i].text) { first = i; break; }
  bool same = first == n && a.size() == b.size();
  if (same) {
    printf("Inhalt: IDENTISCH (alle Befehle, Daten, CRC der Bildebenen, RST)\n");
  } else {
    printf("Inhalt: ABWEICHUNG ab Ereignis %zu\n", first);
    for (size_t i = (first > 3 ? first - 3 : 0); i < std::min(first + 6, std::max(a.size(), b.size())); i++)
      printf("  %3zu  A: %-50s  E: %s\n", i, i < a.size() ? a[i].text.c_str() : "-", i < b.size() ? b[i].text.c_str() : "-");
  }
  // Pausen
  int bad = 0;
  double worst = 0;
  for (size_t i = 1; i < n; i++) {
    double ga = (a[i].t0_ns - a[i - 1].t1_ns) / 1e6, gb = (b[i].t0_ns - b[i - 1].t1_ns) / 1e6;
    double d = gb - ga;
    worst = std::max(worst, std::fabs(d));
    if (std::fabs(d) > tol_ms) {
      if (bad < 25)
        printf("  Pause vor %3zu %-28.28s Arduino %9.3f ms  ESPHome %9.3f ms  (%+.3f)\n", i, a[i].text.c_str(), ga, gb, d);
      bad++;
    }
  }
  double ta = (a.back().t1_ns - a.front().t0_ns) / 1e6, tb = (b.back().t1_ns - b.front().t0_ns) / 1e6;
  printf("Pausen: %d von %zu weichen um mehr als %.1f ms ab, groesste Abweichung %.3f ms\n", bad, n ? n - 1 : 0, tol_ms, worst);
  printf("Gesamtdauer: Arduino %.1f ms, ESPHome %.1f ms\n", ta, tb);
  return same;
}

// Falsche Kennung: Start nur lesend, danach kein einziges Byte an das Panel
static bool gesperrt(const char *name, const Run &r, bool arduino) {
  bool ok = r.refresh.empty() && (arduino ? (!r.begin_ok && !r.display_ok) : r.failed);
  printf("\n=== %s: %s, beim Bildaufbau %zu Ereignisse\n%s\n", name,
         arduino ? (r.begin_ok ? "begin() true" : "begin() false") : (r.failed ? "gesperrt" : "nicht gesperrt"),
         r.refresh.size(), ok ? "Kein Bildaufbau, Hochspannung bleibt aus: ok" : "FEHLER");
  return ok;
}
// Pruefung abgeschaltet: Bildaufbau laeuft trotz falscher Kennung (mit Einschaltbefehl)
static bool laeuft(const char *name, const Run &r, const char *einschalten) {
  bool ok = false;
  for (auto &e : r.refresh)
    if (e.text.find(einschalten) != std::string::npos) ok = true;
  printf("\n=== %s: %zu Ereignisse\n%s\n", name, r.refresh.size(), ok ? "Bildaufbau laeuft: ok" : "FEHLER");
  return ok;
}

int main(int argc, char **argv) {
  uint32_t gap = argc > 1 ? atoi(argv[1]) : 16;
  bool verbose = argc > 2;
  printf("ESPHome-Loop: %u ms zwischen loop()-Aufrufen\n", gap);

  uint8_t otp[128];
  for (int i = 0; i < 128; i++) otp[i] = (uint8_t) (i * 7 + 3);
  const uint8_t duw[6] = {0x00, 0x37, 0x00, 0x00, 0x57, 0x02};  // 56 Byte x 600 Zeilen
  memcpy(&otp[0x15], duw, 6);
  const uint8_t ss[32] = {0x84, 0x10, 0x20, 0x01, 0x02, 0x1f, 0x9f, 0x82,   // Format 1, 4x, 2 ms
                          0x03, 0x7f, 0xff, 0x05, 0x81, 0, 0, 0,            // Format 2, 3x, 50 us / 1 ms
                          0x85, 0x30, 0x40, 0xff, 0x01, 0x7f, 0xff, 0x05,   // Format 1, 5x, 50 us
                          0x02, 0x7f, 0xff, 0x82, 0x03, 0, 0, 0};           // Format 2, 2x, 2 ms / 30 us
  memcpy(&otp[0x28], ss, 32);

  Run a565 = arduino_565(otp), e565 = esphome_565(otp, gap);
  printf("\n5,65\": OTP Arduino %s, ESPHome %s; Chip-ID Arduino %06X, ESPHome %06X\n",
         memcmp(a565.otp.data(), otp, 128) ? "FALSCH" : "ok", memcmp(e565.otp.data(), otp, 128) ? "FALSCH" : "ok",
         a565.chip, e565.chip);
  Run a74 = arduino_74(), e74 = esphome_74(gap);
  printf("7,4\": Chip-ID Arduino %06X, ESPHome %06X\n", a74.chip, e74.chip);

  Run a42 = arduino_42(), e42 = esphome_42(gap);
  printf("4,2\": Chip-ID Arduino %06X, ESPHome %06X\n", a42.chip, e42.chip);

  // 5,81": echte OTP-Inhalte beider Generationen (doc/panel-5.81-zoll.md)
  static const uint8_t otp06[128] = {
      0x16, 0x95, 0x07, 0x01, 0x53, 0x50, 0x50, 0x32, 0x46, 0x4B, 0x01, 0x25, 0x00, 0x1F, 0x14, 0xC7,
      0x00, 0x00, 0x1F, 0x50, 0x04, 0x1F, 0x00, 0x50, 0x00, 0x1F, 0x03, 0x02, 0x00, 0x02, 0xFF, 0x03,
      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x84, 0x50, 0x00, 0x00, 0x01, 0x1F, 0x9F, 0x81,
      0x8A, 0x0A, 0x00, 0x00, 0x01, 0x1F, 0x9F, 0x81, 0x8C, 0x0A, 0x02, 0x00, 0x01, 0x7F, 0xFF, 0x83,
      0x86, 0x0A, 0x0E, 0xFF, 0x00, 0x7F, 0xFF, 0x81};
  static const uint8_t otp0g[128] = {
      0x17, 0x97, 0x07, 0x01, 0x53, 0x50, 0x50, 0x32, 0x41, 0x42, 0x01, 0x25, 0x00, 0x1F, 0x50, 0xC8,
      0x09, 0x00, 0x00, 0x50, 0x00, 0x00, 0x1F, 0x50, 0x00, 0x1F, 0x03, 0x00, 0x00, 0x00, 0xFF, 0x8A,
      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x84, 0x50, 0x00, 0x00, 0x01, 0x1F, 0x9F, 0x81,
      0x8A, 0x0A, 0x00, 0x00, 0x01, 0x1F, 0x9F, 0x81, 0x88, 0x0A, 0x02, 0x00, 0x01, 0x7F, 0xFF, 0x83,
      0x88, 0x0A, 0x0A, 0xFF, 0x00, 0x7F, 0xFF, 0x81};
  Run a581a = arduino_581(otp06, 0x168705), e581a = esphome_581(otp06, 0x168705, gap);
  Run a581b = arduino_581(otp0g, 0x71385A), e581b = esphome_581(otp0g, 0x71385A, gap);
  printf("5,81\" 06: Chip-ID Arduino %06X, ESPHome %06X; 0G: Arduino %06X, ESPHome %06X\n", a581a.chip,
         e581a.chip, a581b.chip, e581b.chip);

  bool ok1 = compare("5,65\" Bildaufbau", a565.refresh, e565.refresh, 1.5);
  bool ok2 = compare("7,4\" Bildaufbau", a74.refresh, e74.refresh, 1.5);
  bool ok3 = compare("4,2\" Bildaufbau", a42.refresh, e42.refresh, 1.5);
  bool ok4 = compare("5,81\" Generation 06 Start", a581a.setup, e581a.setup, 1.5);
  bool ok5 = compare("5,81\" Generation 06 Bildaufbau", a581a.refresh, e581a.refresh, 1.5);
  bool ok6 = compare("5,81\" Generation 0G Start", a581b.setup, e581b.setup, 1.5);
  bool ok7 = compare("5,81\" Generation 0G Bildaufbau", a581b.refresh, e581b.refresh, 1.5);
  if (verbose) {
    dump("7,4\" Arduino", a74.refresh);
    dump("7,4\" ESPHome", e74.refresh);
    dump("5,65\" Arduino", a565.refresh);
    dump("5,65\" ESPHome", e565.refresh);
    dump("7,4\" ESPHome setup", e74.setup);
    dump("4,2\" Arduino", a42.refresh);
    dump("4,2\" ESPHome", e42.refresh);
  }
  // Neustart waehrend des Refresh (OTA): muss trotzdem den ganzen Ablauf liefern
  Run s581 = esphome_581_shutdown(otp0g, 0x71385A, gap, 10000);
  bool ok8 = compare("5,81\" 0G, Neustart 10 s nach Start", a581b.refresh, s581.refresh, 1.5);
  // Neustart vor dem Einschalten der Hochspannung: nur Bilddaten, kein Einschalten
  // 560 ms: Reset (ca. 480 ms) ist vorbei, die Bildebenen werden gerade gesendet.
  // Der Zeitpunkt gilt fuer 16 ms loop()-Takt, deshalb hier immer mit 16 ms.
  Run f581 = esphome_581_shutdown(otp0g, 0x71385A, 16, 560);
  bool ohne_hv = !f581.refresh.empty();
  for (auto &e : f581.refresh)
    if (e.text.find("C 05") != std::string::npos) ohne_hv = false;
  printf("\n=== 5,81\" 0G, Neustart nach 560 ms: %zu Ereignisse, letztes: %s\n%s\n", f581.refresh.size(),
         f581.refresh.empty() ? "-" : f581.refresh.back().text.c_str(),
         ohne_hv ? "Kein Einschalten (Befehl 05) gesendet: ok" : "FEHLER: nichts gesendet oder Befehl 05 gesendet");

  // Falsche Chip-ID: weder Arduino noch ESPHome duerfen die Hochspannung einschalten
  bool ok9 = true;
  ok9 &= gesperrt("4,2\" Arduino, Chip-ID 71325A (7,4\")", arduino_42(0x71325A), true);
  ok9 &= gesperrt("7,4\" Arduino, Chip-ID 0007FF (4,2\")", arduino_74(0x0007FF), true);
  ok9 &= gesperrt("5,65\" Arduino, Chip-ID 71385A (5,81\"), OTP gueltig", arduino_565(otp, 0x71385A), true);
  ok9 &= gesperrt("5,81\" 0G Arduino, Chip-ID 168705 (Generation 06)", arduino_581(otp0g, 0x168705), true);
  ok9 &= gesperrt("4,2\" ESPHome, Chip-ID 71325A (7,4\")", esphome_42(gap, 0x71325A), false);
  ok9 &= gesperrt("7,4\" ESPHome, Chip-ID 0007FF (4,2\")", esphome_74(gap, 0x0007FF), false);
  ok9 &= gesperrt("5,65\" ESPHome, Chip-ID 71385A (5,81\"), OTP gueltig", esphome_565(otp, gap, 0x71385A), false);
  ok9 &= gesperrt("5,81\" 0G ESPHome, Chip-ID 168705 (Generation 06)", esphome_581(otp0g, 0x168705, gap), false);
  // Notausgang: Pruefung abgeschaltet
  ok9 &= laeuft("4,2\" Arduino, skipIdCheck(), Chip-ID 123456", arduino_42(0x123456, true), "C 04");
  ok9 &= laeuft("7,4\" ESPHome, skip_id_check, Chip-ID 123456", esphome_74(gap, 0x123456, true), "C 05");
  ok9 &= laeuft("5,65\" ESPHome, skip_id_check, Chip-ID 123456", esphome_565(otp, gap, 0x123456, true), "C 05");
  return ok1 && ok2 && ok3 && ok4 && ok5 && ok6 && ok7 && ok8 && ohne_hv && ok9 ? 0 : 1;
}
