import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import light
from esphome.const import (
    CONF_DEFAULT_TRANSITION_LENGTH,
    CONF_GAMMA_CORRECT,
    CONF_OUTPUT_ID,
)

from . import CONF_LIGHTBAR_ID, CONF_SERIAL, SERIAL_SCHEMA, LightbarRadio, lightbar_ns

DEPENDENCIES = ["lightbar"]

LightbarOutput = lightbar_ns.class_("LightbarOutput", light.LightOutput, cg.Component)

CONFIG_SCHEMA = light.BRIGHTNESS_ONLY_LIGHT_SCHEMA.extend(
    {
        cv.GenerateID(CONF_OUTPUT_ID): cv.declare_id(LightbarOutput),
        cv.GenerateID(CONF_LIGHTBAR_ID): cv.use_id(LightbarRadio),
        cv.Required(CONF_SERIAL): SERIAL_SCHEMA,
        cv.Optional(CONF_GAMMA_CORRECT, default=1.0): cv.positive_float,
        cv.Optional(
            CONF_DEFAULT_TRANSITION_LENGTH, default="0s"
        ): cv.positive_time_period_milliseconds,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_OUTPUT_ID])
    await cg.register_component(var, config)
    await light.register_light(var, config)
    parent = await cg.get_variable(config[CONF_LIGHTBAR_ID])
    cg.add(var.set_parent(parent))
    cg.add(var.set_serial(config[CONF_SERIAL]))
