"""Whole-frame display driver for the JC3248W535 (AXS15231 over QSPI).

LVGL renders only what changed; this driver collects the pieces in a
framebuffer and sends complete frames from a background task. See
axs15231_frame.h for the reasoning.
"""

import esphome.codegen as cg
from esphome.components import display, spi
import esphome.config_validation as cv
from esphome.const import CONF_ID

DEPENDENCIES = ["spi", "psram"]

CONF_LOG_STATS = "log_stats"
CONF_SCREENSHOT = "screenshot"

WIDTH = 320
HEIGHT = 480

axs15231_frame_ns = cg.esphome_ns.namespace("axs15231_frame")
Axs15231Frame = axs15231_frame_ns.class_(
    "Axs15231Frame", display.Display, cg.PollingComponent, spi.SPIDevice
)


def _screenshot_needs_web_server(value):
    return cv.requires_component("web_server")(value) if value else value


def _add_metadata(config):
    display.add_metadata(config[CONF_ID], WIDTH, HEIGHT)
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(Axs15231Frame),
            cv.Optional(CONF_LOG_STATS, default=False): cv.boolean,
            # Serves the current frame at http://<device>/screenshot as raw
            # big-endian RGB565. For UI work; anyone on the network can read it.
            cv.Optional(CONF_SCREENSHOT, default=False): cv.All(
                cv.boolean, _screenshot_needs_web_server
            ),
        }
    )
    .extend(cv.polling_component_schema("never"))
    .extend(
        spi.spi_device_schema(
            cs_pin_required=True,
            default_mode="MODE0",
            default_data_rate=40e6,
            mode=spi.TYPE_QUAD,
        )
    ),
    cv.only_on_esp32,
    _add_metadata,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await display.register_display(var, config)
    await spi.register_spi_device(var, config, write_only=True)
    cg.add(var.set_log_stats(config[CONF_LOG_STATS]))
    if config[CONF_SCREENSHOT]:
        cg.add_define("USE_AXS15231_FRAME_SCREENSHOT")
