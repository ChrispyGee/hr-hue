# Hardware

## Board

The firmware targets the **ESP32-S3-DevKitC-1 with the N16R8 module** (16 MB flash, 8 MB octal PSRAM).
Clones sold as "ESP32-S3 DevKitC-1 N16R8" use the same module and pin layout.

Why this chip:

- BLE 5 and Wi-Fi on one chip, enough RAM and two cores for BLE + HTTPS + web server together.
- ESP8266 boards (NodeMCU, Wemos D1 mini) have **no Bluetooth** and cannot be used.
- ESP32-S2 has Wi-Fi but **no Bluetooth**.
- ESP32-C3 has BLE but a single core; it would probably work but is tighter.
- A plain ESP32 (WROOM-32) also works for BLE; change `board` in `platformio.ini` and remove the PSRAM/OPI settings.

Notes for the N16R8:

- Octal PSRAM and flash use GPIO 35, 36 and 37 internally. Do not use them.
- `platformio.ini` sets `qio_opi` memory type and enables USB CDC so the serial log appears on the native USB-C port.
- If flashing fails, hold BOOT while connecting USB.

## ANT+

The ESP32-S3 has no ANT radio. An ANT+ USB stick is supported by plugging it into a computer that runs
`bridge/hr_bridge.py`, which forwards readings to the board over Wi-Fi. See [ant-plus.md](ant-plus.md).
Garmin watches and most straps also broadcast over BLE, which needs no extra hardware.

## Philips Hue

- Hue Bridge v2 (square) or Bridge Pro. The v1 bridge has no v2 API.
- Gradient lightstrips accept 2-5 colour points (`points_capable` is reported by the bridge).
- Plugs, white-only and colour bulbs are all supported; the UI only offers modes a light supports.

## Optional display

A small I2C SSD1306 OLED could show BPM and state. Not implemented yet; use pins other than 35-37
(for example GPIO 8 and 9 for SDA and SCL).
