// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
// Gemeinsame Basis der ESPHome-Treiber fuer die BWR-Panels aus SES-imagotag-
// Preisschildern (Pervasive Displays).
//
// Der Bildaufbau laeuft nicht blockierend: update() zeichnet den Puffer und das
// Modell legt eine Liste von Schritten an (Befehle, Wartezeiten, BUSY abwarten),
// die loop() nach und nach abarbeitet. So bleiben WLAN und API waehrend des
// Refresh (rund 30 s) erreichbar.
//
// CLK und DIN laufen per Bit-Bang: DIN ist bidirektional, ueber sie liefert das
// Panel Chip-ID und OTP zurueck (3-Draht-SPI).
#pragma once

#include <vector>

#include "esphome/components/display/display_buffer.h"
#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"

namespace esphome::ses_epaper {

class SesEpaperBase : public display::DisplayBuffer {
 public:
  SesEpaperBase(const char *name, int width, int height, uint32_t expected_chip_id)
      : name_(name),
        width_(width),
        height_(height),
        plane_bytes_((uint32_t) width * height / 8),
        expected_chip_id_(expected_chip_id) {}

  void set_clk_pin(InternalGPIOPin *pin) { this->clk_pin_ = pin; }
  void set_mosi_pin(InternalGPIOPin *pin) { this->mosi_pin_ = pin; }
  void set_cs_pin(GPIOPin *pin) { this->cs_pin_ = pin; }
  void set_dc_pin(GPIOPin *pin) { this->dc_pin_ = pin; }
  void set_reset_pin(GPIOPin *pin) { this->reset_pin_ = pin; }
  void set_busy_pin(GPIOPin *pin) { this->busy_pin_ = pin; }
  // Notausgang fuer unbekannte Varianten: Chip-ID nicht pruefen (auf eigenes
  // Risiko). Das OTP muss beim 5,65", 5,81", 7,4" BWRY und 2,66" BWRY trotzdem passen.
  void set_skip_id_check(bool skip) { this->skip_id_check_ = skip; }

  // Temperatur fuer die Ansteuerung in Grad C (Standard 25). Gilt ab dem naechsten
  // Refresh, kann also z. B. aus einem Sensor nachgefuehrt werden. Standard:
  // -40 bis 87 Grad C, Skala laut Pervasive T * 2 + 0x50, also 25 C = 0x82.
  // Modelle mit anderer Skala ueberschreiben das.
  virtual void set_temperature(float celsius);

  // true, solange ein Bildaufbau laeuft.
  bool is_refreshing() const { return this->running_; }
  // Dauer des letzten Refresh (nur die Phase nach dem Startbefehl) in ms.
  uint32_t last_refresh_ms() const { return this->last_refresh_ms_; }
  // Antwort auf Befehl 0x70, gelesen beim Start.
  uint32_t chip_id() const { return this->chip_id_; }

  void add_on_refresh_done_callback(std::function<void(bool)> &&cb) {
    this->refresh_done_callback_.add(std::move(cb));
  }

  void setup() override;
  void loop() override;
  // Vor Neustart (OTA-Update, Neustart aus Home Assistant) und Deep Sleep:
  // laufenden Refresh nicht abbrechen, siehe ses_epaper.cpp.
  void on_shutdown() override;
  void update() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::PROCESSOR; }

  display::DisplayType get_display_type() override { return display::DisplayType::DISPLAY_TYPE_COLOR; }
  void fill(Color color) override;
  // Wie bei echtem Papier: loeschen heisst weiss
  void clear() override { this->fill(display::COLOR_ON); }

 protected:
  int get_width_internal() override { return this->width_; }
  int get_height_internal() override { return this->height_; }
  void draw_absolute_pixel_internal(int x, int y, Color color) override;

  // ---- Vom Modell zu liefern ----
  // Lage des Pixels (x, y) im nativen Puffer: Byte-Index und Bitmaske.
  virtual void map_pixel_(int x, int y, uint32_t &index, uint8_t &mask) const = 0;
  // Nach dem Einrichten der Pins, z. B. OTP lesen. false = Panel nicht nutzbar.
  virtual bool init_panel_() { return true; }
  // Schrittliste fuer einen kompletten Bildaufbau anlegen.
  virtual void build_refresh_ops_() = 0;
  // Zusaetzliche Zeilen fuer dump_config().
  virtual void dump_panel_config_() {}

  // ---- Schrittliste ----
  enum OpKind : uint8_t {
    OP_PIN, OP_CMD, OP_DATA, OP_DELAY_MS, OP_DELAY_US, OP_WAIT_BUSY, OP_MARK, OP_CRITICAL, OP_SKIP_IF_FAILED
  };
  enum PinId : uint8_t { PIN_RST, PIN_CS, PIN_DC };
  enum : uint8_t { MARK_REFRESH_START = 0, MARK_REFRESH_END = 1 };
  struct Op {
    OpKind kind;
    uint8_t a;       // Befehl, Pin-ID, Marke oder "zaehlt fuer ok"
    uint8_t inl[2];  // kurze Befehlsdaten (wenn ptr == nullptr)
    uint32_t n;      // Laenge, Pegel, Wartezeit oder Timeout
    const uint8_t *ptr;
  };
  void op_pin_(PinId pin, bool level) { this->ops_.push_back({OP_PIN, pin, {0, 0}, level, nullptr}); }
  // data muss bis zum Ende des Bildaufbaus gueltig bleiben (Puffer, OTP, static const)
  void op_cmd_(uint8_t cmd, const uint8_t *data, uint32_t len) {
    this->ops_.push_back({OP_CMD, cmd, {0, 0}, len, data});
  }
  // Weitere Daten zum vorigen Befehl cmd, ohne Befehlsbyte (eigener CS-Rahmen).
  // cmd steht nur im Log.
  void op_data_(uint8_t cmd, const uint8_t *data, uint32_t len) {
    this->ops_.push_back({OP_DATA, cmd, {0, 0}, len, data});
  }
  void op_cmd1_(uint8_t cmd, uint8_t d0) { this->ops_.push_back({OP_CMD, cmd, {d0, 0}, 1, nullptr}); }
  void op_cmd2_(uint8_t cmd, uint8_t d0, uint8_t d1) { this->ops_.push_back({OP_CMD, cmd, {d0, d1}, 2, nullptr}); }
  void op_delay_ms_(uint32_t ms) { this->ops_.push_back({OP_DELAY_MS, 0, {0, 0}, ms, nullptr}); }
  void op_delay_us_(uint32_t us) { this->ops_.push_back({OP_DELAY_US, 0, {0, 0}, us, nullptr}); }
  // counts = Timeout macht den Bildaufbau zum Fehler (ok = false)
  void op_wait_busy_(uint32_t timeout_ms, bool counts) {
    this->ops_.push_back({OP_WAIT_BUSY, counts, {0, 0}, timeout_ms, nullptr});
  }
  // Ist der Bildaufbau schon fehlgeschlagen (BUSY-Timeout mit counts), die
  // folgenden Schritte bis zu skip_to_() ueberspringen. Gibt den Index zurueck.
  size_t op_skip_if_failed_() {
    this->ops_.push_back({OP_SKIP_IF_FAILED, 0, {0, 0}, 0, nullptr});
    return this->ops_.size() - 1;
  }
  // Sprungziel fuer op_skip_if_failed_(): der naechste angelegte Schritt.
  void skip_to_(size_t skip_idx) { this->ops_[skip_idx].n = (uint32_t) (this->ops_.size() - skip_idx - 1); }
  void op_mark_(uint8_t mark) { this->ops_.push_back({OP_MARK, mark, {0, 0}, 0, nullptr}); }
  // Abschnitt am Stueck ausfuehren (blockierend, Wartezeiten exakt wie im
  // Arduino-Treiber). Fuer Ein- und Ausschalten der Hochspannung: dort duerfen
  // die Wartezeiten nicht auf den loop()-Takt (ca. 16 ms) gedehnt werden.
  void op_critical_(bool on) { this->ops_.push_back({OP_CRITICAL, on, {0, 0}, 0, nullptr}); }
  // Reset wie in den Arduino-Treibern (200/20/200/50/5 ms)
  void op_reset_();
  // Ausschalten der Ausgaenge am Ende: DC, CS, RST kurz LOW, dann wieder HIGH
  void op_release_pins_();

  // ---- Bit-Bang ----
  void bb_write_(uint8_t v, bool slow = false);
  uint8_t bb_read_();
  // Reset vor dem Lesen von Chip-ID/OTP. Standard: 200/20/200/50/5 ms wie die
  // Arduino-Treiber der IST-Panels.
  virtual void hardware_reset_blocking_();
  // Lesebefehl senden, danach DIN auf Eingang. CS bleibt LOW, Ende mit bb_read_end_().
  void bb_read_begin_(uint8_t cmd, uint32_t delay_after_cmd_ms);
  void bb_read_end_();
  uint32_t read_chip_id_();

  const char *name_;
  const int width_;
  const int height_;
  const uint32_t plane_bytes_;
  uint32_t expected_chip_id_;  // Modelle mit mehreren Generationen setzen ihn in init_panel_()

  InternalGPIOPin *clk_pin_{nullptr};
  InternalGPIOPin *mosi_pin_{nullptr};
  GPIOPin *cs_pin_{nullptr};
  GPIOPin *dc_pin_{nullptr};
  GPIOPin *reset_pin_{nullptr};
  GPIOPin *busy_pin_{nullptr};

  uint8_t *black_{nullptr};  // 1 = schwarz
  uint8_t *red_{nullptr};    // 1 = rot
  uint8_t temperature_{0x82};    // Wert fuer das Panel
  float temperature_c_{25.0f};   // fuer dump_config
  uint32_t chip_id_{0};
  bool ready_{false};
  bool skip_id_check_{false};
  bool geaendert_{true};  // Puffer seit dem letzten Refresh-Start geaendert

  std::vector<Op> ops_;

 private:
  void start_refresh_();
  void finish_refresh_();
  bool run_op_(const Op &op);
  // Restliche Schritte am Stueck ausfuehren (blockierend, Watchdog wird gefuettert).
  void run_rest_blocking_();
  GPIOPin *pin_(uint8_t id) const;

  size_t op_idx_{0};
  uint32_t op_pos_{0};  // Fortschritt innerhalb eines Schritts (Bytes)
  bool op_started_{false};
  bool critical_{false};
  bool hochspannung_{false};  // Einschalten der Hochspannung hat begonnen
  uint32_t op_t0_{0};
  uint32_t op_us_{0};   // reine Sendezeit eines grossen Datenblocks (us)
  bool busy_high_{false};
  uint32_t busy_high_since_{0};
  bool running_{false};
  bool pending_{false};
  bool ok_{true};
  uint32_t refresh_t0_{0};
  uint32_t update_t0_{0};
  uint32_t last_refresh_ms_{0};

  CallbackManager<void(bool)> refresh_done_callback_;
};

class RefreshDoneTrigger : public Trigger<bool> {
 public:
  explicit RefreshDoneTrigger(SesEpaperBase *parent) {
    parent->add_on_refresh_done_callback([this](bool ok) { this->trigger(ok); });
  }
};

}  // namespace esphome::ses_epaper
