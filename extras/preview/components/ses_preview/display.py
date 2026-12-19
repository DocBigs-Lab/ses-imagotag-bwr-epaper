# SPDX-License-Identifier: MIT
# Copyright (c) 2026 DocBigs-Lab
# Vorschau fuer die ses_epaper-Beispiele auf dem Rechner (host): zeichnet wie das
# Panel in Weiss/Schwarz/Rot und schreibt nach jedem update() eine PPM-Datei.
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import display
from esphome.const import CONF_HEIGHT, CONF_ID, CONF_LAMBDA, CONF_PAGES, CONF_WIDTH, CONF_FILE

ns = cg.esphome_ns.namespace("ses_preview")
SesPreview = ns.class_("SesPreview", cg.PollingComponent, display.DisplayBuffer)

CONFIG_SCHEMA = cv.All(
    display.FULL_DISPLAY_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(SesPreview),
            cv.Required(CONF_WIDTH): cv.int_,
            cv.Required(CONF_HEIGHT): cv.int_,
            cv.Required(CONF_FILE): cv.string,
        }
    ).extend(cv.polling_component_schema("2s")),
    cv.has_at_most_one_key(CONF_PAGES, CONF_LAMBDA),
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID], config[CONF_WIDTH], config[CONF_HEIGHT], config[CONF_FILE])
    await display.register_display(var, config)
    if CONF_LAMBDA in config:
        lambda_ = await cg.process_lambda(
            config[CONF_LAMBDA], [(display.DisplayRef, "it")], return_type=cg.void
        )
        cg.add(var.set_writer(lambda_))
