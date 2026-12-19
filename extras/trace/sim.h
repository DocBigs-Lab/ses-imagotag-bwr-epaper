// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Nachgebildetes Panel: dekodiert Bytes (Bit-Bang oder Hardware-SPI), zeichnet
// CS-Rahmen und RST mit Zeit auf, beantwortet 0x70 und 0xB9, haelt BUSY waehrend
// des Refresh LOW.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace sim {

enum : int { CLK = 13, DIN = 14, CS = 15, DC = 27, RST = 26, BUSY = 25 };

struct Event {
  uint64_t t0_ns, t1_ns;  // Beginn/Ende (Rahmen) bzw. Zeitpunkt (RST)
  std::string text;       // kanonische Beschreibung ohne Zeit
};

// refresh_cmd: Befehl, nach dem BUSY fuer refresh_ms LOW geht. IST-Panels: 0x15
// mit einem Datenbyte; UC8176 (4,2"): 0x12 ohne Daten (refresh_on_cmd = true).
void reset(uint32_t chip_id, const uint8_t *otp128, uint32_t refresh_ms, uint8_t refresh_cmd = 0x15,
           bool refresh_on_cmd = false);
void pin_mode(int pin, bool input);
void write(int pin, bool level);
bool read(int pin);
void spi_byte(uint8_t b);  // Hardware-SPI (Arduino)
void advance_ns(uint64_t ns);
uint64_t now_ns();
void start_recording();
std::vector<Event> take_events();
extern uint64_t write_cost_ns;  // Zeit je GPIO-Schreibzugriff

}  // namespace sim
