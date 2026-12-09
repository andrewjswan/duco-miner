"""Duino Coin Miner component for ESPHome."""

import logging

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.components import esp32, ota, sensor, socket
from esphome.components.esp32 import (
    VARIANT_ESP32C2,
    VARIANT_ESP32C3,
    VARIANT_ESP32C5,
    VARIANT_ESP32C6,
    VARIANT_ESP32C61,
    VARIANT_ESP32H2,
    VARIANT_ESP32H21,
    VARIANT_ESP32S2,
    get_esp32_variant,
)
from esphome.components.http_request import CONF_HTTP_REQUEST_ID
from esphome.config_helpers import filter_source_files_from_platform
from esphome.const import (
    CONF_ESPHOME,
    CONF_HUMIDITY,
    CONF_ID,
    CONF_KEY,
    CONF_NAME,
    CONF_ON_STATE,
    CONF_TEMPERATURE,
    CONF_USERNAME,
    PlatformFramework,
)
from esphome.const import (
    __version__ as ESPHOME_VERSION,  # noqa: N812
)
from esphome.core import CORE
from esphome.types import ConfigType

from .const import CONF_CPU_TEMPERATURE, CONF_ENABLE_MIMICRY

single_core_variants = (
    VARIANT_ESP32C2,
    VARIANT_ESP32C3,
    VARIANT_ESP32C5,
    VARIANT_ESP32C6,
    VARIANT_ESP32C61,
    VARIANT_ESP32H2,
    VARIANT_ESP32H21,
    VARIANT_ESP32S2,
)

_LOGGER = logging.getLogger(__name__)

CODEOWNERS = ["@andrewjswan"]


logging.info("Load Duino Coin Miner (Duco) component https://github.com/andrewjswan/duco-miner")
logging.info("If you like the Duino Coin Miner (Duco) component, you can support it with a star ⭐ on GitHub.")

http_request_ns = cg.esphome_ns.namespace("http_request")
HttpRequestComponent = http_request_ns.class_("HttpRequestComponent", cg.Component)

duco_ns = cg.esphome_ns.namespace("duco")
DucoComponent = duco_ns.class_("Duco", cg.Component)


def AUTO_LOAD() -> list[str]:  # noqa: N802
    """Conditionally auto-load socket only for ESP32."""
    base = []
    if CORE.is_esp32:
        base.append("socket")
    return base


def _consume_sockets(config: ConfigType) -> ConfigType:
    """Register socket need for Duco component."""
    # Duco needs 1 socket per Miner
    if CORE.is_esp8266:
        socket.consume_sockets(1, "duco")(config)
    elif CORE.is_esp32:
        if get_esp32_variant() in single_core_variants:
            socket.consume_sockets(1, "duco")(config)
        else:
            socket.consume_sockets(2, "duco")(config)
    return config


BASE_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_ID): cv.declare_id(DucoComponent),
        cv.Required(CONF_USERNAME): cv.string,
        cv.Required(CONF_KEY): cv.sensitive(cv.string),
        cv.Optional(CONF_NAME, default="Auto"): cv.string,
        cv.Optional(CONF_TEMPERATURE): cv.use_id(sensor),
        cv.Optional(CONF_HUMIDITY): cv.use_id(sensor),
        cv.Optional(CONF_CPU_TEMPERATURE): cv.use_id(sensor),
        cv.Optional(CONF_ESPHOME, default=False): cv.boolean,
        cv.Optional(CONF_ENABLE_MIMICRY, default=False): cv.boolean,
        cv.Optional(CONF_ON_STATE): automation.validate_automation({}),
    },
).extend(cv.COMPONENT_SCHEMA)

if CORE.is_esp8266:
    CONFIG_SCHEMA = cv.All(
        BASE_SCHEMA.extend(
            {
                cv.GenerateID(CONF_HTTP_REQUEST_ID): cv.use_id(HttpRequestComponent),
            },
        ),
        _consume_sockets,
    )
else:
    CONFIG_SCHEMA = cv.All(
        BASE_SCHEMA,
        _consume_sockets,
    )


FILTER_SOURCE_FILES = filter_source_files_from_platform(
    {
        "duco_esp32.cpp": {
            PlatformFramework.ESP32_IDF,
            PlatformFramework.ESP32_ARDUINO,
        },
        "mining_esp32.cpp": {
            PlatformFramework.ESP32_IDF,
            PlatformFramework.ESP32_ARDUINO,
        },
        "duco_esp8266.cpp": {PlatformFramework.ESP8266_ARDUINO},
        "mining_esp8266.cpp": {PlatformFramework.ESP8266_ARDUINO},
    },
)


async def to_code(config) -> None:  # noqa: C901, PLR0912, PLR0915
    """Code generation entry point."""
    var = cg.new_Pvariable(config[CONF_ID])

    ota.request_ota_state_listeners()

    cg.add(var.set_username(config[CONF_USERNAME]))
    cg.add(var.set_key(config[CONF_KEY]))
    cg.add(var.set_worker(config[CONF_NAME]))

    cg.add_define("USE_DUCO_MINER")

    if CORE.is_esp8266:
        chip = "ESP8266"
        variant = "ESP8266"
        is_single_core = True
        cg.add_define("DUCO_START_DIFF", "ESP8266H")

        if CONF_HTTP_REQUEST_ID in config:
            http_request_var = await cg.get_variable(config[CONF_HTTP_REQUEST_ID])
            cg.add(var.set_http_request(http_request_var))

    elif CORE.is_esp32:
        chip = "ESP32"
        variant = get_esp32_variant()
        is_single_core = variant in single_core_variants
        cg.add_define("DUCO_START_DIFF", "ESP32S" if is_single_core else "ESP32")

        if hasattr(esp32, "request_tls"):
            esp32.request_tls()
        elif hasattr(esp32, "include_builtin_idf_component"):
            esp32.include_builtin_idf_component("esp-tls")
        if hasattr(esp32, "include_builtin_idf_component"):
            esp32.include_builtin_idf_component("esp_http_client")
        if hasattr(esp32, "add_idf_sdkconfig_option"):
            esp32.add_idf_sdkconfig_option("CONFIG_MBEDTLS_TLS_ENABLED", value=True)

        cg.add_define("USE_DUCO_CERT_BUNDLE")
        if hasattr(esp32, "require_certificate_bundle"):
            esp32.require_certificate_bundle()
        elif hasattr(esp32, "require_full_certificate_bundle"):
            esp32.require_full_certificate_bundle()

    if config[CONF_ENABLE_MIMICRY]:
        cg.add_define("OFFICIAL_VERSION", "4.3")
        logging.info(" [X] Mimicry mode")
        suffix = "-S2" if (CORE.is_esp32 and is_single_core) else ""
        banner = f"Official {chip}{suffix} Miner"
    else:
        banner = f"ESPHome {variant} Miner"

    cg.add_define("DUCO_CHIP", chip)
    cg.add_define("DUCO_MINER_BANNER", banner)
    logging.info("Banner: %s", banner)

    if config.get(CONF_TEMPERATURE):
        temp = await cg.get_variable(config[CONF_TEMPERATURE])
        cg.add(var.set_temperature_sensor(temp))
        logging.info(" [X] Temperature sensor")

    if config.get(CONF_HUMIDITY):
        hum = await cg.get_variable(config[CONF_HUMIDITY])
        cg.add(var.set_humidity_sensor(hum))
        logging.info(" [X] Humidity sensor")

    if config.get(CONF_CPU_TEMPERATURE):
        cputemp = await cg.get_variable(config[CONF_CPU_TEMPERATURE])
        cg.add(var.set_cputemp_sensor(cputemp))
        logging.info(" [X] CPU Temperature sensor")

    if config[CONF_ESPHOME]:
        cg.add_define("DUCO_ADD_ESPHOME_VERSION", f"ESPHome:{ESPHOME_VERSION}")
        logging.info(" [X] ESPHome Version")

    await cg.register_component(var, config)

    for conf in config.get(CONF_ON_STATE, []):
        await automation.build_callback_automation(
            var,
            "add_on_share_found_callback",
            [],
            conf,
        )
