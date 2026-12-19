# SPDX-License-Identifier: MIT
# Copyright (c) 2026 DocBigs-Lab
from esphome import automation, pins
import esphome.codegen as cg
from esphome.components import display
from esphome.components.display import CONF_SHOW_TEST_CARD
import esphome.config_validation as cv
from esphome.const import (
    CONF_BUSY_PIN,
    CONF_CLK_PIN,
    CONF_CS_PIN,
    CONF_DC_PIN,
    CONF_ID,
    CONF_LAMBDA,
    CONF_MODEL,
    CONF_MOSI_PIN,
    CONF_PAGES,
    CONF_RESET_PIN,
    CONF_TEMPERATURE,
    CONF_TRIGGER_ID,
    CONF_UPDATE_INTERVAL,
)

CONF_DCTL = "dctl"
CONF_ON_REFRESH_DONE = "on_refresh_done"
CONF_SKIP_ID_CHECK = "skip_id_check"

ses_epaper_ns = cg.esphome_ns.namespace("ses_epaper")
SesEpaperBase = ses_epaper_ns.class_(
    "SesEpaperBase", cg.PollingComponent, display.DisplayBuffer
)
SesEpaper565 = ses_epaper_ns.class_("SesEpaper565", SesEpaperBase)
SesEpaper74 = ses_epaper_ns.class_("SesEpaper74", SesEpaperBase)
SesEpaper42 = ses_epaper_ns.class_("SesEpaper42", SesEpaperBase)
SesEpaper581 = ses_epaper_ns.class_("SesEpaper581", SesEpaperBase)
SesEpaper74Y = ses_epaper_ns.class_("SesEpaper74Y", SesEpaperBase)
SesEpaper266Y = ses_epaper_ns.class_("SesEpaper266Y", SesEpaperBase)
RefreshDoneTrigger = ses_epaper_ns.class_(
    "RefreshDoneTrigger", automation.Trigger.template(cg.bool_)
)

BASE_SCHEMA = display.FULL_DISPLAY_SCHEMA.extend(
    {
        # CLK und MOSI laufen per Bit-Bang: MOSI ist zugleich die Datenleitung,
        # ueber die das Panel Chip-ID und OTP zurueckliefert (3-Draht-SPI).
        cv.Required(CONF_CLK_PIN): pins.internal_gpio_output_pin_schema,
        cv.Required(CONF_MOSI_PIN): pins.internal_gpio_output_pin_schema,
        cv.Required(CONF_CS_PIN): pins.gpio_output_pin_schema,
        cv.Required(CONF_DC_PIN): pins.gpio_output_pin_schema,
        cv.Required(CONF_RESET_PIN): pins.gpio_output_pin_schema,
        cv.Required(CONF_BUSY_PIN): pins.gpio_input_pin_schema,
        cv.Optional(CONF_TEMPERATURE, default=25.0): cv.float_range(
            min=-40.0, max=87.0
        ),
        # Standard: 15min, mit LVGL never (LVGL stoesst den Refresh selbst an)
        cv.Optional(CONF_UPDATE_INTERVAL): cv.All(
            cv.update_interval,
            cv.Range(min=cv.TimePeriod(seconds=60)),
        ),
        # Notausgang fuer unbekannte Varianten, auf eigenes Risiko: Chip-ID nicht
        # pruefen. Standard: Passt sie nicht, gibt es keinen Bildaufbau. Das OTP
        # muss beim 5,65", 5,81" und 7,4" BWRY trotzdem passen.
        cv.Optional(CONF_SKIP_ID_CHECK, default=False): cv.boolean,
        cv.Optional(CONF_ON_REFRESH_DONE): automation.validate_automation(
            {
                cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(RefreshDoneTrigger),
            }
        ),
    }
)

MODEL_SCHEMAS = {
    "5.65in": BASE_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(SesEpaper565),
        }
    ),
    "7.4in": BASE_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(SesEpaper74),
            # 0x08 = IST7236 (Standard), 0x00 = IST7232
            cv.Optional(CONF_DCTL, default=0x08): cv.one_of(0x08, 0x00, int=True),
        }
    ),
    # E2581JS061 (Generation 06) und E2581JS0G1 (0G), erkannt am OTP
    "5.81in": BASE_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(SesEpaper581),
        }
    ),
    # Pervasive E2741QS0B3, Schwarz/Weiss/Rot/Gelb, Flexkabel unten (bis 2.4.0 oben)
    "7.4in-bwry": BASE_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(SesEpaper74Y),
            # Direkt in Grad C (Befehl E6)
            cv.Optional(CONF_TEMPERATURE, default=25.0): cv.float_range(
                min=0.0, max=50.0
            ),
        }
    ),
    # Pervasive E2266QS0F9, Schwarz/Weiss/Rot/Gelb, Flexkabel rechts, experimentell
    "2.66in-bwry": BASE_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(SesEpaper266Y),
            # Direkt in Grad C (Befehl E6)
            cv.Optional(CONF_TEMPERATURE, default=25.0): cv.float_range(
                min=0.0, max=50.0
            ),
        }
    ),
    "4.2in": BASE_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(SesEpaper42),
            # Direkt in Grad C; waehlt die Ansteuerkurve. Bleibt Schwarz grau,
            # hilft ein niedrigerer Wert.
            cv.Optional(CONF_TEMPERATURE, default=25.0): cv.float_range(
                min=0.0, max=50.0
            ),
        }
    ),
}

CONFIG_SCHEMA = cv.All(
    cv.typed_schema(MODEL_SCHEMAS, key=CONF_MODEL, lower=True),
    cv.has_at_most_one_key(CONF_PAGES, CONF_LAMBDA),
)


def _final_validate(config):
    # Wie epaper_spi: Zeichnet LVGL (oder ein anderer externer Schreiber) ins
    # Display, kein Testbild und standardmaessig kein eigener Takt. Ohne
    # lambda/pages und ohne LVGL ein Testbild zeigen.
    if CONF_LAMBDA not in config and CONF_PAGES not in config:
        if display.has_external_writer(config[CONF_ID]):
            config.setdefault(CONF_UPDATE_INTERVAL, cv.update_interval("never"))
        else:
            config[CONF_SHOW_TEST_CARD] = True
    config.setdefault(CONF_UPDATE_INTERVAL, cv.update_interval("15min"))
    return config


FINAL_VALIDATE_SCHEMA = _final_validate


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await display.register_display(var, config)

    cg.add(var.set_clk_pin(await cg.gpio_pin_expression(config[CONF_CLK_PIN])))
    cg.add(var.set_mosi_pin(await cg.gpio_pin_expression(config[CONF_MOSI_PIN])))
    cg.add(var.set_cs_pin(await cg.gpio_pin_expression(config[CONF_CS_PIN])))
    cg.add(var.set_dc_pin(await cg.gpio_pin_expression(config[CONF_DC_PIN])))
    cg.add(var.set_reset_pin(await cg.gpio_pin_expression(config[CONF_RESET_PIN])))
    cg.add(var.set_busy_pin(await cg.gpio_pin_expression(config[CONF_BUSY_PIN])))
    if config[CONF_SKIP_ID_CHECK]:
        cg.add(var.set_skip_id_check(True))
    cg.add(var.set_temperature(config[CONF_TEMPERATURE]))
    if CONF_DCTL in config:
        cg.add(var.set_dctl(config[CONF_DCTL]))

    if CONF_LAMBDA in config:
        lambda_ = await cg.process_lambda(
            config[CONF_LAMBDA], [(display.DisplayRef, "it")], return_type=cg.void
        )
        cg.add(var.set_writer(lambda_))

    for conf in config.get(CONF_ON_REFRESH_DONE, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(trigger, [(cg.bool_, "ok")], conf)
