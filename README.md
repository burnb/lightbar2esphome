# Mi Computer Monitor Light Bar

ESPHome firmware for the Xiaomi Mi Computer Monitor Light Bar
**MJGJD01YL**, based on an ESP32 and an nRF24L01+ radio module.

The MJGJD02YL model is not supported.

## Features

- Brightness and color-temperature control through ESPHome
- Native ESPHome API and Home Assistant integration
- Local ESPHome pairing button
- Support for multiple light bars and remote controls
- Remote action reporting to Home Assistant
- Host-side protocol tests

## Project origin

This project was inspired by and migrated from the Arduino/MQTT implementation
in [ebinf/lightbar2mqtt](https://github.com/ebinf/lightbar2mqtt).

The current firmware replaces the MQTT transport and Arduino configuration
with an ESPHome local component. Existing MQTT discovery entities are not
preserved; configure the ESPHome entities in [lightbar.yaml](lightbar.yaml)
instead.

## Hardware

Use an ESP32 and connect the nRF24L01+ to the default Arduino SPI bus:

| nRF24L01+ | ESP32 |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| CE | GPIO4 |
| CSN | GPIO5 |
| SCK | GPIO18 |
| MOSI | GPIO23 |
| MISO | GPIO19 |

CE and CSN can be changed in [lightbar.yaml](lightbar.yaml). The SPI pins
depend on the selected ESP32 board. GPIO5 is a boot strapping pin; verify the
wiring if the ESP32 fails to boot.

## Setup

1. Install ESPHome and the PlatformIO toolchain dependencies.
2. Copy [secrets.yaml.example](secrets.yaml.example) to `secrets.yaml`.
3. Fill in the Wi-Fi credentials, API encryption key, OTA password, device IP,
   and light and remote serial numbers.
4. Generate an API encryption key if needed:

   ```sh
   openssl rand -base64 32
   ```

5. Run `make config` to validate the configuration.
6. Run `make run`, then select the serial port for the first upload. Later
   updates can use OTA.

Never commit `secrets.yaml`.

### Serial numbers

Edit `lightbar.yaml` and set the 24-bit serial numbers used by the light and
remote.

To discover a remote serial:

1. Set a temporary serial value.
2. Upload the firmware.
3. Use the remote while ESPHome logs are open.
4. Copy the value reported as `Unknown remote serial: 0x...`.

### Pairing

To pair a light with the configured light serial:

1. Power-cycle the light bar.
2. Press **Pair Light Bar** in Home Assistant within 10 seconds.
3. Wait for the light bar to flash.

To use the physical remote directly, its serial should match the serial used
by the light. To decouple the remote from ESPHome state control, pair the light
with a different serial and continue controlling it through ESPHome.

## Usage

Each configured light is an ESPHome light entity. Brightness and color
temperature are quantized to 16 levels with a 153–370 mired range.

Remote actions are briefly published by the text sensor and then cleared.
Possible values are:

- `press`
- `turn_clockwise`
- `turn_counterclockwise`
- `press_turn_clockwise`
- `press_turn_counterclockwise`
- `hold`

For local ESPHome automations, `on_action` receives `action` for every
recognized press or turn, including repeated actions. See
[lightbar.yaml](lightbar.yaml) for an example.

Add more `light` entries for additional light bars and more `text_sensor`
entries for additional remote controls.

## Limitations

The radio protocol is one-way: the light does not report its state or confirm
commands. ESPHome starts with the light assumed to be off, so the physical
light may need to be synchronized after boot.

**Toggle Light Bar State** changes only the ESPHome reported on/off state. It
does not send a radio command and cannot adjust the reported brightness or
color temperature. It is unavailable while a light write or transition is
pending.

Direct changes made with a paired remote can make ESPHome state inaccurate.
Radio reception is not guaranteed, and remote actions cannot be received while
the radio is transmitting commands. Avoid using remote actions for critical
automations.

## Development

Available Make targets:

```sh
make config    # Validate the ESPHome configuration
make compile   # Compile the firmware
make run       # Compile and upload the firmware
make test      # Run host-side protocol tests
make clean     # Remove the host-side test binary
```

Hardware operation, pairing behavior and radio range still require testing
with an actual light bar and nRF24L01+ module.

## Acknowledgements

Protocol reverse engineering is based on
[lamperez/xiaomi-lightbar-nrf24](https://github.com/lamperez/xiaomi-lightbar-nrf24),
with inspiration from
[Ben Allen/xiaomi-lightbar](https://github.com/benallen-dev/xiaomi-lightbar).
