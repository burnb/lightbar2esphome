import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.components import text_sensor
from esphome.const import CONF_ID, CONF_TRIGGER_ID

from . import CONF_LIGHTBAR_ID, CONF_SERIAL, SERIAL_SCHEMA, LightbarRadio, lightbar_ns

DEPENDENCIES = ["lightbar"]

LightbarRemote = lightbar_ns.class_(
    "LightbarRemote", text_sensor.TextSensor, cg.Component
)
RemoteActionTrigger = lightbar_ns.class_(
    "RemoteActionTrigger", automation.Trigger.template(cg.std_string)
)
CONF_ON_ACTION = "on_action"

CONFIG_SCHEMA = text_sensor.text_sensor_schema(LightbarRemote).extend(
    {
        cv.GenerateID(CONF_LIGHTBAR_ID): cv.use_id(LightbarRadio),
        cv.Required(CONF_SERIAL): SERIAL_SCHEMA,
        cv.Optional(CONF_ON_ACTION): automation.validate_automation(
            {cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(RemoteActionTrigger)}
        ),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = await text_sensor.new_text_sensor(config)
    await cg.register_component(var, config)
    parent = await cg.get_variable(config[CONF_LIGHTBAR_ID])
    cg.add(var.set_parent(parent))
    cg.add(var.set_serial(config[CONF_SERIAL]))
    for conf in config.get(CONF_ON_ACTION, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(trigger, [(cg.std_string, "action")], conf)
