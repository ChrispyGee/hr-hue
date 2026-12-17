# HR Hue

Drive Philips Hue lights from your heart rate. An ESP32-S3 listens to a Garmin watch
(or any BLE heart-rate sensor), works out your heart-rate zone, and:

- paints a **gradient lightstrip** with a colour palette and pattern per zone,
- sets **colour bulbs** to a single colour, or **dimmable bulbs** to a brightness,
- switches a **smart plug** (or any light) on and off at BPM thresholds.

Everything is configured from a web page served by the board itself.

> **Status:** early. The zone and pattern logic has host-side unit tests, the web UI has been
> exercised against a mock device, and CI compiles the firmware for the ESP32-S3. It has not yet
> been run on real hardware (see [Known limitations](#known-limitations)).

## How it works

```
Garmin watch --BLE HR broadcast--> ESP32-S3 --HTTPS (Hue v2 API, LAN)--> Hue Bridge --Zigbee--> lights
                                      |
                                      +-- web UI on port 80 (config, live view, tests)
```

1. The watch broadcasts heart rate over the standard BLE Heart Rate Service (0x180D).
2. The board turns BPM into a zone (rest, 1-5) using percentages of your max HR, with a
   step-down margin and a hold time so lights don't flicker at zone edges.
3. Each configured light gets its own behaviour (see [docs/configuration.md](docs/configuration.md)).
4. Commands go to the bridge from a background task and are only sent when something changed.
   The bridge accepts roughly 10 light commands a second, so colours follow zones rather than
   individual heartbeats.

## Hardware

| Part | Notes |
|---|---|
| ESP32-S3 DevKitC-1 (N16R8 tested as the target) | Any ESP32 with BLE should work; the S3 is what the project is configured for. ESP8266 and ESP32-S2 have no Bluetooth LE and cannot be used. |
| Philips Hue Bridge (v2, incl. Bridge Pro) | Needed; the board talks to the bridge's local v2 API. |
| A BLE heart-rate source | A Garmin watch with heart-rate broadcast, or a strap such as a Polar H10 or Garmin HRM-Dual. |
| Optional OLED | Not supported by the firmware yet. |

ANT+ is supported through a USB-stick bridge running on a computer
([docs/ant-plus.md](docs/ant-plus.md)); the board itself only has Bluetooth. Most watches and straps that
offer ANT+ also broadcast over BLE, in which case you don't need it.
Details and buying notes: [docs/hardware.md](docs/hardware.md).

## Quick start

Requires [PlatformIO](https://platformio.org/) (`pip install platformio`).

```bash
git clone https://github.com/ChrispyGee/hr-hue.git
cd hr-hue
pio run -e esp32-s3-n16r8 -t upload    # build and flash over USB
pio device monitor                      # serial log at 115200 baud
```

If the board does not show up as a serial device, hold **BOOT** while plugging it in.

### First run

1. The board starts an open Wi-Fi network called **HR-Hue-Setup**. Join it and open
   `http://192.168.4.1/`.
2. Enter your Wi-Fi name and password under *Wi-Fi & access*, save, then press *Reboot*.
3. Open `http://hr-hue.local/` (or the IP address in the serial log).
4. **Watch:** turn on heart-rate broadcast on the watch, press *Rescan*, click *Use* next to it.
5. **Hue Bridge:** enter the bridge IP (or press *Find*), press the round link button on the
   bridge, then press *Pair* within 30 seconds. Press *Load lights from the bridge*.
6. **Lights:** add each light and choose its behaviour. Adjust zone colours and patterns.
7. Use *Test* and *Simulate heart rate* to check everything without exercising. Press *Save settings*.

Set a UI password under *Wi-Fi & access* (user name `admin`) if anyone else shares your network.

## Garmin setup

Garmin watches only expose heart rate to other devices when told to. Look for
*Sensors & Accessories -> Wrist Heart Rate -> Broadcast Heart Rate* (the exact menu varies by
model and firmware). Enabling the broadcast during an activity also works on newer models.

## Development

```bash
pio test -e native            # C++ unit tests (zones, hysteresis, patterns) on your machine
python3 -m unittest discover -s bridge/tests   # ANT+ bridge tests
node tools/test_ui_patterns.js   # checks the UI's pattern preview matches the firmware
python3 tools/mock_server.py 8080  # serve the real UI with a fake device at http://localhost:8080
pio run -e esp32-s3-n16r8     # build the firmware
```

Layout:

| Path | Purpose |
|---|---|
| `src/zones.*` | Zone and on/off tracking with hysteresis and hold time (pure C++, unit-tested) |
| `src/patterns.*` | Gradient patterns: gradient, solid, bands, mirror, reverse, level bar (pure C++, unit-tested) |
| `src/hr_ble.*` | NimBLE client for the Heart Rate Service |
| `src/hrsource.*` | Chooses between Bluetooth and the ANT+ bridge feed (pure C++, unit-tested) |
| `src/hue.*` | Hue v2 HTTPS client; background task, change detection, rate limiting |
| `src/config.*` | Settings and JSON (de)serialisation, stored in LittleFS |
| `src/web.*`, `src/index_html.h` | HTTP API and the single-page web UI |
| `src/main.cpp` | Wi-Fi setup and the 200 ms control loop |
| `test/` | Unity tests run by `pio test -e native` |
| `bridge/` | ANT+ USB-stick bridge (`hr_bridge.py`) and its tests |
| `tools/` | Mock device server and UI/firmware pattern check |
| `docs/` | Hardware, configuration reference, HTTP API |

CI ([.github/workflows/ci.yml](.github/workflows/ci.yml)) runs the host tests and builds the firmware.

## Known limitations

- **Not yet run on hardware.** In particular, the assumption that a Hue smart plug appears as a
  `light` resource in the v2 API, and BLE reconnection behaviour with a real watch, still need
  confirming.
- **No TLS verification** of the bridge: it uses a private Signify certificate authority, so
  the client accepts it as-is. Traffic stays on your LAN, but anything on that LAN could impersonate the bridge.
- **The web UI is plain HTTP.** The optional password is sent with HTTP Basic auth and is not
  encrypted. Do not expose the board to the internet.
- Colours are not beat-synchronised, because of the bridge's command rate limit.
- ANT+ goes through a separate bridge program and has not been tried with a real stick.
- No OLED support yet.

## Licence

MIT. See [LICENSE](LICENSE).
