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

ANT+ needs either an nRF52 running Nordic's ANT stack (no Wi-Fi) or a USB ANT+ stick on a Pi
or PC. It is not supported here. Garmin watches and most straps also broadcast over BLE, which is used instead.

## Philips Hue

- Hue Bridge v2 (square) or Bridge Pro. The v1 bridge has no v2 API.
- Gradient lightstrips accept 2-5 colour points (`points_capable` is reported by the bridge).
- Plugs, white-only and colour bulbs are all supported; the UI only offers modes a light supports.

## Enclosure (3D printed)

Nothing here has been printed or tested yet. The links below are listings I found by search and have not
downloaded or checked, so confirm each against your board before printing.

The board is powered and flashed over USB-C, so the case must leave both USB-C ports open. Clone boards vary
slightly in length, width, USB chip (CH340 or CP2102) and button position, so **measure your board with
calipers before printing**. The standard dual USB-C DevKitC-1 is about 28 x 63 mm.

| Option | Notes |
| --- | --- |
| [ESP32-S3 DevKitC Case, print-in-place (MakerWorld)](https://makerworld.com/en/models/3391541) | First choice. Made for the dual USB-C DevKitC, both ports accessible, window for the onboard RGB LED, no supports needed. The author warns that boards from different makers vary. |
| [Teyleten ESP32-S3-WROOM-1 Case (Printables)](https://www.printables.com/model/565403-teyleten-robot-esp32-s3-wroom-1-case) | Alternative. Snaps together with no glue or hardware. Designed around a 28.1 mm wide Teyleten clone with unsoldered pins. |
| [Basic case (MakerWorld)](https://makerworld.com/en/models/159341) | Plain design. A commenter reports a snug fit. |
| [N16R8 case with passive cooling (MakerWorld)](https://makerworld.com/models/2611728) | Needs M3 heat-set inserts. Described as a snug fit. |
| [Snap-fit / magnetic cases (MakerWorld)](https://makerworld.com/models/1763319) | Several header and cable-mount variants. |

Avoid the [CP2102 snap-fit case](https://makerworld.com/models/2883870): that board has a different footprint.

Print tips:

- Keep metal, screws and conductive filament away from the PCB antenna at the end of the module.
- PLA is fine indoors. Use PETG if the case sits somewhere warm, such as a sunny windowsill.
- A thin or translucent window makes the status LED easier to see.
- If you solder header pins on, choose a case with enough internal height for them.
- Print a first copy and test-fit the board before committing to the final one.

## Optional display

A small I2C SSD1306 OLED could show BPM and state. Not implemented yet; use pins other than 35-37
(for example GPIO 8 and 9 for SDA and SCL).
