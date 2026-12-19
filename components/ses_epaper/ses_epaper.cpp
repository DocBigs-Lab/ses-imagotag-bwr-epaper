// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DocBigs-Lab
#include "ses_epaper.h"

#include <cstring>

#include "esphome/core/application.h"
#include "esphome/core/log.h"

namespace esphome::ses_epaper {

static const char *const TAG = "ses_epaper";

// BUSY gilt erst als frei, wenn es so lange ununterbrochen HIGH ist (ms).
static constexpr uint32_t BUSY_STABLE_MS = 50;
// So lange darf loop() hoechstens am Stueck arbeiten (ms).
static constexpr uint32_t LOOP_BUDGET_MS = 10;

// ---------- Farben ----------------------------------------------------------
// Wie die ESPHome-Treiber in epaper_spi: Rot, wenn Rot ueberwiegt, sonst
// Helligkeit teilen. COLOR_ON = weiss, COLOR_OFF = schwarz.

enum class Ink : uint8_t { WHITE, BLACK, RED };

static Ink color_to_ink(Color c) {
  if (c.r > c.g + c.b && c.r > 127)
    return Ink::RED;
  if (c.r + c.g + c.b >= 382)
    return Ink::WHITE;
  return Ink::BLACK;
}

// ---------- Setup -----------------------------------------------------------

void SesEpaperBase::setup() {
  // Zwei getrennte Ebenen statt eines Blocks: ohne PSRAM ist der groesste freie
  // Block oft kleiner als 2 x 48 000 Byte (7,4").
  RAMAllocator<uint8_t> allocator;
  this->black_ = allocator.allocate(this->plane_bytes_);
  this->red_ = allocator.allocate(this->plane_bytes_);
  if (this->black_ == nullptr || this->red_ == nullptr) {
    ESP_LOGE(TAG, "Kein Speicher fuer den Bildpuffer (2 x %" PRIu32 " Byte)", this->plane_bytes_);
    this->black_ = this->red_ = nullptr;
    this->mark_failed(LOG_STR("Kein Speicher fuer den Bildpuffer"));
    return;
  }
  this->buffer_ = this->black_;
  this->clear();

  this->busy_pin_->setup();
  this->reset_pin_->setup();
  this->reset_pin_->digital_write(true);
  this->dc_pin_->setup();
  this->dc_pin_->digital_write(true);
  this->cs_pin_->setup();
  this->cs_pin_->digital_write(true);
  this->clk_pin_->setup();
  this->clk_pin_->digital_write(false);
  this->mosi_pin_->setup();

  // Blockiert einmalig (Resets), danach laeuft alles ueber loop()
  const bool panel_ok = this->init_panel_();
  this->chip_id_ = this->read_chip_id_();
  if (!panel_ok) {
    this->mark_failed(LOG_STR("Panel nicht lesbar, Verkabelung pruefen"));
    return;
  }
  // Passt die Chip-ID nicht zum Modell, wird die Komponente gesperrt: kein
  // Bildaufbau, die Hochspannung des Panels wird nie eingeschaltet.
  if (this->chip_id_ != this->expected_chip_id_) {
    if (!this->skip_id_check_) {
      ESP_LOGE(TAG,
               "Chip-ID 0x%06" PRIX32 ", erwartet 0x%06" PRIX32 ": Panel passt nicht zu %s. Kein Bildaufbau, "
               "Hochspannung bleibt aus. Panel, Verkabelung und model pruefen (skip_id_check: true schaltet die "
               "Pruefung ab, auf eigenes Risiko)",
               this->chip_id_, this->expected_chip_id_, this->name_);
      this->mark_failed(LOG_STR("Panel passt nicht zum Modell"));
      return;
    }
    ESP_LOGW(TAG, "Chip-ID 0x%06" PRIX32 ", erwartet 0x%06" PRIX32 ": Pruefung mit skip_id_check abgeschaltet",
             this->chip_id_, this->expected_chip_id_);
  }
  this->ready_ = true;
  this->disable_loop();
}

void SesEpaperBase::set_temperature(float celsius) {
  this->temperature_c_ = celsius;
  float v = 0x50 + celsius * 2.0f;
  if (v < 0)
    v = 0;
  if (v > 0xFE)
    v = 0xFE;
  this->temperature_ = (uint8_t) (v + 0.5f);
}

void SesEpaperBase::dump_config() {
  LOG_DISPLAY("", "SES-imagotag E-Paper", this);
  ESP_LOGCONFIG(TAG, "  Modell: %s", this->name_);
  LOG_PIN("  CLK Pin: ", this->clk_pin_);
  LOG_PIN("  MOSI Pin: ", this->mosi_pin_);
  LOG_PIN("  CS Pin: ", this->cs_pin_);
  LOG_PIN("  DC Pin: ", this->dc_pin_);
  LOG_PIN("  Reset Pin: ", this->reset_pin_);
  LOG_PIN("  Busy Pin: ", this->busy_pin_);
  ESP_LOGCONFIG(TAG,
                "  Chip-ID: 0x%06" PRIX32 " (erwartet 0x%06" PRIX32 ")\n"
                "  Temperatur: %.1f C",
                this->chip_id_, this->expected_chip_id_, this->temperature_c_);
  this->dump_panel_config_();
  LOG_UPDATE_INTERVAL(this);
}

// ---------- Zeichnen --------------------------------------------------------

// Die Drehung (rotation:) erledigt DisplayBuffer vor diesem Aufruf.
void HOT SesEpaperBase::draw_absolute_pixel_internal(int x, int y, Color color) {
  if (x < 0 || y < 0 || x >= this->width_ || y >= this->height_)
    return;
  uint32_t i;
  uint8_t m;
  this->map_pixel_(x, y, i, m);
  const uint8_t vorher_s = this->black_[i] & m, vorher_r = this->red_[i] & m;
  switch (color_to_ink(color)) {
    case Ink::BLACK:
      this->black_[i] |= m;
      this->red_[i] &= ~m;
      break;
    case Ink::RED:
      this->black_[i] &= ~m;
      this->red_[i] |= m;
      break;
    default:
      this->black_[i] &= ~m;
      this->red_[i] &= ~m;
      break;
  }
  if ((this->black_[i] & m) != vorher_s || (this->red_[i] & m) != vorher_r)
    this->geaendert_ = true;
}

void SesEpaperBase::fill(Color color) {
  if (this->black_ == nullptr)
    return;
  if (this->get_clipping().is_set()) {
    Display::fill(color);
    return;
  }
  const Ink ink = color_to_ink(color);
  memset(this->black_, ink == Ink::BLACK ? 0xFF : 0x00, this->plane_bytes_);
  memset(this->red_, ink == Ink::RED ? 0xFF : 0x00, this->plane_bytes_);
  this->geaendert_ = true;
}

// ---------- Ablauf ----------------------------------------------------------

void SesEpaperBase::update() {
  if (!this->ready_)
    return;
  // Zeichnet ein anderer (LVGL), ruft er update() auch ohne Aenderung auf:
  // LVGL 9 meldet jeden Lauf seines Zeichen-Timers als fertig. Dann keinen
  // Refresh, das Panel zeigt schon dieses Bild.
  const bool eigenes_bild = this->writer_.has_value() || this->page_ != nullptr || this->show_test_card_;
  if (!eigenes_bild && !this->geaendert_) {
    ESP_LOGV(TAG, "Bild unveraendert, kein Refresh");
    return;
  }
  if (this->running_) {
    // Puffer wird gerade gesendet: erst danach neu zeichnen
    this->pending_ = true;
    ESP_LOGD(TAG, "Refresh laeuft noch, neues Bild folgt danach");
    return;
  }
  this->update_t0_ = millis();
  this->geaendert_ = false;  // ab hier Aenderungen fuer das naechste Bild
  this->do_update_();
  this->start_refresh_();
}

void SesEpaperBase::start_refresh_() {
  this->ops_.clear();
  this->build_refresh_ops_();
  this->op_idx_ = 0;
  this->op_pos_ = 0;
  this->op_started_ = false;
  this->critical_ = false;
  this->hochspannung_ = false;
  this->ok_ = true;
  this->running_ = true;
  ESP_LOGD(TAG, "Bildaufbau gestartet (%u Schritte)", (unsigned) this->ops_.size());
  this->enable_loop();
}

void SesEpaperBase::loop() {
  if (!this->running_) {
    if (this->pending_) {
      this->pending_ = false;
      this->update();
    } else {
      this->disable_loop();
    }
    return;
  }
  const uint32_t t0 = millis();
  while (this->op_idx_ < this->ops_.size()) {
    if (!this->run_op_(this->ops_[this->op_idx_])) {
      if (!this->critical_)
        return;  // Schritt wartet noch, naechstes loop() macht weiter
      // Im kritischen Abschnitt hier warten. Der Task-Watchdog (Standard 5 s)
      // darf dabei nicht ausloesen, falls BUSY ausbleibt (falsches oder
      // defektes Panel): die BUSY-Timeouts sind ebenfalls 5 s.
      App.feed_wdt();
      delay(1);
      continue;
    }
    this->op_idx_++;
    this->op_pos_ = 0;
    this->op_started_ = false;
    if (!this->critical_ && millis() - t0 >= LOOP_BUDGET_MS)
      return;
  }
  this->finish_refresh_();
}

void SesEpaperBase::run_rest_blocking_() {
  while (this->op_idx_ < this->ops_.size()) {
    if (!this->run_op_(this->ops_[this->op_idx_])) {
      App.feed_wdt();
      delay(1);
      continue;
    }
    this->op_idx_++;
    this->op_pos_ = 0;
    this->op_started_ = false;
  }
}

// ESPHome ruft on_shutdown() vor jedem Neustart (OTA-Update, Neustart aus Home
// Assistant, restart-Schalter) und vor Deep Sleep auf. Ein Refresh darf nicht
// mittendrin enden: Nach einem Abbruch mit abgeschalteter Hochspannung fiel
// ein 5,81" aus (siehe CHANGELOG 2.1.1). Deshalb:
//  - Hochspannung noch nicht an (Bilddaten werden gesendet): abbrechen.
//  - Hochspannung an: Refresh und Abschaltfolge am Stueck zu Ende fuehren.
//    Der Neustart wartet dann bis zum Ende des Refresh (je nach Panel 23 bis 52 s).
// Gegen Trennen der Stromversorgung hilft das nicht.
void SesEpaperBase::on_shutdown() {
  if (!this->running_)
    return;
  if (!this->hochspannung_) {
    ESP_LOGW(TAG, "Neustart: Bildaufbau vor dem Einschalten der Hochspannung abgebrochen");
    this->cs_pin_->digital_write(true);
    this->dc_pin_->digital_write(true);
    this->running_ = false;
    this->pending_ = false;
    this->ops_.clear();
    return;
  }
  ESP_LOGW(TAG, "Neustart waehrend des Refresh: Bildaufbau wird zu Ende gefuehrt");
  this->critical_ = true;  // Wartezeiten am Stueck, wie im kritischen Abschnitt
  this->run_rest_blocking_();
  this->running_ = false;
  this->pending_ = false;
  this->ops_.clear();
  ESP_LOGW(TAG, "Bildaufbau beendet (Refresh %" PRIu32 " ms), Neustart folgt", this->last_refresh_ms_);
}

void SesEpaperBase::finish_refresh_() {
  this->running_ = false;
  this->ops_.clear();
  this->ops_.shrink_to_fit();
  const uint32_t total = millis() - this->update_t0_;
  if (this->ok_) {
    ESP_LOGI(TAG, "Bild aktualisiert: Refresh %" PRIu32 " ms, gesamt %" PRIu32 " ms", this->last_refresh_ms_, total);
  } else {
    ESP_LOGW(TAG, "Bildaufbau mit BUSY-Timeout beendet (gesamt %" PRIu32 " ms)", total);
  }
  this->refresh_done_callback_.call(this->ok_);
}

GPIOPin *SesEpaperBase::pin_(uint8_t id) const {
  switch (id) {
    case PIN_RST:
      return this->reset_pin_;
    case PIN_CS:
      return this->cs_pin_;
    default:
      return this->dc_pin_;
  }
}

// Fuehrt einen Schritt aus. false = noch nicht fertig, im naechsten loop() weiter.
bool SesEpaperBase::run_op_(const Op &op) {
  switch (op.kind) {
    case OP_PIN:
      this->pin_(op.a)->digital_write(op.n != 0);
      return true;

    case OP_CMD:
    case OP_DATA: {
      if (!this->op_started_ && op.kind == OP_DATA) {
        this->op_started_ = true;
        this->op_us_ = 0;
        this->dc_pin_->digital_write(true);
        this->cs_pin_->digital_write(false);
      }
      if (!this->op_started_) {
        this->op_started_ = true;
        this->op_us_ = 0;
        this->dc_pin_->digital_write(false);
        this->cs_pin_->digital_write(false);
        this->bb_write_(op.a);
        this->cs_pin_->digital_write(true);
        this->dc_pin_->digital_write(true);
        if (op.n == 0)
          return true;
        this->cs_pin_->digital_write(false);
      }
      // Grosse Datenbloecke (Bildebenen) in Portionen senden, CS bleibt dabei LOW
      const uint8_t *d = op.ptr != nullptr ? op.ptr : op.inl;
      const uint32_t t0 = millis();
      const uint32_t us0 = micros();
      while (this->op_pos_ < op.n) {
        this->bb_write_(d[this->op_pos_++]);
        if ((this->op_pos_ & 63) == 0 && millis() - t0 >= LOOP_BUDGET_MS) {
          this->op_us_ += micros() - us0;
          return false;
        }
      }
      this->op_us_ += micros() - us0;
      this->cs_pin_->digital_write(true);
      if (op.n >= 1024 && this->op_us_ > 0) {
        ESP_LOGD(TAG, "%s 0x%02X: %" PRIu32 " Byte in %" PRIu32 " ms, Takt ca. %" PRIu32 " kHz",
                 op.kind == OP_DATA ? "Daten zu" : "Befehl", op.a, op.n,
                 this->op_us_ / 1000, (uint32_t) ((uint64_t) op.n * 8 * 1000 / this->op_us_));
      }
      return true;
    }

    case OP_DELAY_MS:
      if (this->critical_) {
        delay(op.n);
        return true;
      }
      if (!this->op_started_) {
        this->op_started_ = true;
        this->op_t0_ = millis();
      }
      return millis() - this->op_t0_ >= op.n;

    case OP_DELAY_US:
      delayMicroseconds(op.n);
      return true;

    case OP_WAIT_BUSY: {
      if (!this->op_started_) {
        this->op_started_ = true;
        this->op_t0_ = millis();
        this->busy_high_ = false;
      }
      // HIGH = frei, LOW = beschaeftigt. Erst nach BUSY_STABLE_MS stabil HIGH fertig.
      if (this->busy_pin_->digital_read()) {
        if (!this->busy_high_) {
          this->busy_high_ = true;
          this->busy_high_since_ = millis();
        }
        return millis() - this->busy_high_since_ >= BUSY_STABLE_MS;
      }
      this->busy_high_ = false;
      if (millis() - this->op_t0_ > op.n) {
        ESP_LOGW(TAG, "BUSY-Timeout nach %" PRIu32 " ms", op.n);
        if (op.a)
          this->ok_ = false;
        return true;
      }
      return false;
    }

    case OP_CRITICAL:
      this->critical_ = op.a != 0;
      if (this->critical_)
        this->hochspannung_ = true;  // erster kritischer Abschnitt = Einschalten
      return true;

    case OP_SKIP_IF_FAILED:
      if (!this->ok_)
        this->op_idx_ += op.n;  // loop() zaehlt danach noch einen weiter
      return true;

    case OP_MARK:
      if (op.a == MARK_REFRESH_START) {
        this->refresh_t0_ = millis();
      } else {
        this->last_refresh_ms_ = millis() - this->refresh_t0_;
      }
      return true;
  }
  return true;
}

void SesEpaperBase::op_reset_() {
  this->op_delay_ms_(200);
  this->op_pin_(PIN_RST, true);
  this->op_delay_ms_(20);
  this->op_pin_(PIN_RST, false);
  this->op_delay_ms_(200);
  this->op_pin_(PIN_RST, true);
  this->op_delay_ms_(50);
  this->op_pin_(PIN_CS, true);
  this->op_delay_ms_(5);
}

void SesEpaperBase::op_release_pins_() {
  this->op_pin_(PIN_DC, false);
  this->op_pin_(PIN_CS, false);
  this->op_pin_(PIN_RST, false);
  this->op_delay_ms_(10);
  this->op_pin_(PIN_CS, true);
  this->op_pin_(PIN_DC, true);
  this->op_pin_(PIN_RST, true);
}

// ---------- Bit-Bang (bidirektionale Datenleitung) ----------------------------

// slow = Takt wie in den Arduino-Treibern (je 1 us), fuer die Lesebefehle.
// Sonst ohne Pausen: gemessen ca. 800 kHz auf dem ESP32, erlaubt sind bis 5 MHz.
void HOT SesEpaperBase::bb_write_(uint8_t v, bool slow) {
  for (int b = 7; b >= 0; b--) {
    this->clk_pin_->digital_write(false);
    this->mosi_pin_->digital_write((v >> b) & 1);
    if (slow)
      delayMicroseconds(1);
    this->clk_pin_->digital_write(true);
    if (slow)
      delayMicroseconds(1);
  }
  this->clk_pin_->digital_write(false);
}

uint8_t SesEpaperBase::bb_read_() {
  uint8_t v = 0;
  for (int b = 0; b < 8; b++) {
    this->clk_pin_->digital_write(false);
    delayMicroseconds(1);
    this->clk_pin_->digital_write(true);
    delayMicroseconds(1);
    v = (uint8_t) ((v << 1) | (this->mosi_pin_->digital_read() ? 1 : 0));
  }
  this->clk_pin_->digital_write(false);
  return v;
}

void SesEpaperBase::hardware_reset_blocking_() {
  delay(200);
  this->reset_pin_->digital_write(true);
  delay(20);
  this->reset_pin_->digital_write(false);
  delay(200);
  this->reset_pin_->digital_write(true);
  delay(50);
  this->cs_pin_->digital_write(true);
  delay(5);
}

void SesEpaperBase::bb_read_begin_(uint8_t cmd, uint32_t delay_after_cmd_ms) {
  this->mosi_pin_->pin_mode(gpio::FLAG_OUTPUT);
  this->clk_pin_->digital_write(false);
  this->hardware_reset_blocking_();

  this->dc_pin_->digital_write(false);
  this->cs_pin_->digital_write(false);
  this->bb_write_(cmd, true);
  if (delay_after_cmd_ms)
    delay(delay_after_cmd_ms);
  this->dc_pin_->digital_write(true);
  this->mosi_pin_->pin_mode(gpio::FLAG_INPUT | gpio::FLAG_PULLUP);
  delayMicroseconds(2);
}

void SesEpaperBase::bb_read_end_() {
  this->cs_pin_->digital_write(true);
  this->mosi_pin_->pin_mode(gpio::FLAG_OUTPUT);
}

uint32_t SesEpaperBase::read_chip_id_() {
  this->bb_read_begin_(0x70, 0);
  uint32_t id = 0;
  for (int i = 0; i < 3; i++)
    id = (id << 8) | this->bb_read_();
  this->bb_read_end_();
  return id;
}

}  // namespace esphome::ses_epaper
