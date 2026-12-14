import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.const import CONF_ID

CODEOWNERS = []
DEPENDENCIES = ["esp32"]
AUTO_LOAD = ["light", "text_sensor"]

lightbar_ns = cg.esphome_ns.namespace("lightbar")
LightbarRadio = lightbar_ns.class_("LightbarRadio", cg.Component)

CONF_LIGHTBAR_ID = "lightbar_id"
CONF_CE_PIN = "ce_pin"
CONF_CSN_PIN = "csn_pin"
CONF_SERIAL = "serial"

SERIAL_SCHEMA = cv.int_range(min=0, max=0xFFFFFF)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(LightbarRadio),
        cv.Required(CONF_CE_PIN): pins.internal_gpio_output_pin_number,
        cv.Required(CONF_CSN_PIN): pins.internal_gpio_output_pin_number,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    cg.add_library("SPI", None)
    cg.add_library("nrf24/RF24", "1.4.10")
    var = cg.new_Pvariable(config[CONF_ID], config[CONF_CE_PIN], config[CONF_CSN_PIN])
    await cg.register_component(var, config)
