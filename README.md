# HR Hue

Drive Philips Hue lights from your heart rate. An ESP32-S3 listens to any Bluetooth LE heart-rate
source (a sports watch or a chest strap, not just Garmin), works out your heart-rate zone, and:

- paints a **gradient lightstrip** with a colour palette and pattern per zone,
- sets **colour bulbs** to a single colour, or **dimmable bulbs** to a brightness,
- switches a **smart plug** (or any light) on and off at BPM thresholds.

Everything is configured from a web page served by the board itself.

> **Status:** running on real hardware. Tested with an ESP32-S3-DevKitC-1 N16R8 clone, a Garmin
> fenix 9 Pro and a Hue Bridge Pro: the watch pairs over BLE, the board pairs with the bridge, a
> gradient lightstrip and a smart plug respond, and the board updates itself over Wi-Fi. The demo sweep (rest up through
> zones 1 to 5 and back down) has been run on the real lights and plug, and the status LED (its colours and the zone
> flashes during the demo) has been checked on the board. The zone and pattern logic has host-side unit tests and CI
> builds the firmware. Only the fenix has been tried as a heart-rate source
> (see [Heart-rate sources](#heart-rate-sources)).

The board's RGB LED shows its state at a glance: red for no Wi-Fi, pulsing amber while searching for the bridge, solid amber
when the bridge is up but no heart-rate source is connected, pulsing blue when only the heart-rate source is connected, and
blue when both are, flashing once per zone number so you can read your zone from across the room. See
[docs/configuration.md](docs/configuration.md#status-led).

## What you could use it for

Training is the obvious one: cycling, rowing, treadmill running and interval sessions, with zone colours on a lightstrip
and a fan that switches on as you warm up. It also suits breathing and relaxation, gaming and streaming. A more cautious
idea is ambient awareness for a relative who lives alone. This is not a medical device and cannot send alerts today.
See [docs/use-cases.md](docs/use-cases.md) for ideas, what the firmware can and cannot do for each, and the limits.

## Example installation

![The board in a 3D-printed case, with a Hue gradient lightstrip along the skirting board and a fan on a Hue smart plug](docs/img/example-installation.jpg)

The board sits in the [ESP32-S3 DevKitC Basic Case](https://makerworld.com/en/models/159341-esp32-s3-devkitc-basic-case).
It drives a Hue Gradient Lightstrip along the skirting board and a fan that is plugged into a Hue smart plug.

## The web page

The board serves its own page: a live heart-rate readout, the heart-rate source, the Hue Bridge, per-light
behaviour, zone colours, tests and Wi-Fi settings. Sections are collapsed until you open them, and each heading shows a
live status line.

![Live heart rate and the heart-rate source picker](docs/img/ui-live-and-source.png)

![Per-light behaviour and zone colours](docs/img/ui-lights-and-zones.png)

The *Test* section has a **Run demo** button that sweeps the heart rate up through every zone and back down, so you
can see each colour, pattern and plug change without exercising:

![Zone bounds and the demo sweep running](docs/img/ui-zones-and-demo.png)

[Full page](docs/img/ui-overview.png). These screenshots come from the mock device (`tools/mock_server.py`) with fake
data. Regenerate them with `tools/screenshots.sh`.

## How it works

```
BLE heart-rate source --BLE HR broadcast--> ESP32-S3 --HTTPS (Hue v2 API, LAN)--> Hue Bridge --Zigbee--> lights
                                      |
                                      +-- web UI on port 80 (config, live view, tests)
```

1. The watch or strap broadcasts heart rate over the standard BLE Heart Rate Service (0x180D).
2. The board turns BPM into a zone (rest, 1-5) using percentages of your max HR, with a
   step-down margin and a hold time so lights don't flicker at zone edges.
3. Each configured light gets its own behaviour (see [docs/configuration.md](docs/configuration.md)).
4. Commands go to the bridge from a background task and are only sent when something changed.
   The bridge accepts roughly 10 light commands a second, so colours follow zones rather than
   individual heartbeats.

## Hardware

| Part | Notes |
|---|---|
| ESP32-S3 DevKitC-1, N16R8 (tested) | The only board tried on hardware. An 8 MB-flash ESP32-S3 build exists but is untested (see [Prebuilt images](#prebuilt-images)). Other ESP32 chips with BLE might work but need their own `platformio.ini` environment and are untested. ESP8266 and ESP32-S2 have no Bluetooth LE and cannot be used. |
| Philips Hue Bridge (v2, incl. Bridge Pro) | Needed; the board talks to the bridge's local v2 API. |
| A BLE heart-rate source | Any watch or strap that broadcasts heart rate over standard Bluetooth LE: for example a Garmin watch, a Polar H10 or a Wahoo TICKR. See [Heart-rate sources](#heart-rate-sources). |
| Optional OLED | Not supported by the firmware yet. |

ANT+ is not supported. Most watches and straps that offer ANT+ also broadcast over BLE.
Details and buying notes: [docs/hardware.md](docs/hardware.md), including a [shopping list](docs/hardware.md#shopping-list).

## Quick start

Requires [PlatformIO](https://platformio.org/) (`pip install platformio`).

```bash
git clone https://github.com/ChrispyGee/hr-hue.git
cd hr-hue
pio run -e esp32-s3-n16r8 -t upload    # build and flash over USB (see docs/hardware.md if the board boot-loops)
pio device monitor                      # serial log at 115200 baud
```

If the board does not show up as a serial device, hold **BOOT**, tap **RST**, then release **BOOT**.

Some N16R8 clones use a flash chip that the standard bootloader rejects, and the board then restarts over and over with
`XMC flash startup fail`. If that happens, build the patched bootloader and flash the merged image instead:

```bash
tools/bootloader/build.sh      # after pio run; writes dist/hr-hue-esp32s3-factory.bin
dist/flash.sh [port]
```

### Prebuilt images

Each [release](https://github.com/ChrispyGee/hr-hue/releases) has ready-to-flash images, so you do not need to build
anything. Flash size, the partition table and the memory mode are fixed when an image is built, so **an image only runs on
the hardware it was built for. Only the ESP32-S3 N16R8 design (16 MB flash, 8 MB octal PSRAM) has been tested.**

| File | Use | Status |
| --- | --- | --- |
| `…-esp32-s3-n16r8-factory.bin` | First flash of an N16R8 board, written at 0x0, standard bootloader | Tested |
| `…-esp32-s3-n16r8-xmc-factory.bin` | First flash for N16R8 clones that boot-loop with `XMC flash startup fail` | Tested |
| `…-esp32-s3-n16r8-app.bin` | Updates of an N16R8 board (Firmware card, `curl`, OTA) | Tested |
| `…-esp32-s3-8mb-factory.bin`, `…-8mb-app.bin` | Boards with 8 MB flash (N8, N8R2, N8R8): first flash and updates | **Untested** |

The 8 MB build should work (the firmware uses about 60 KB of RAM and no PSRAM), but nobody has run it on a board yet. If you
try it, please report the result in an issue. For any other board (a different flash size, the original ESP32, ESP32-C3,
ESP8266), build from source for your setup: edit the board settings in `platformio.ini` (see
[docs/hardware.md](docs/hardware.md)) and run `pio run`.

Details in [docs/hardware.md](docs/hardware.md). Problems of any kind: [docs/troubleshooting.md](docs/troubleshooting.md).

### First run

1. The board starts an open Wi-Fi network called **HR-Hue-Setup**. Join it and open
   `http://192.168.4.1/`.
2. Enter your Wi-Fi name and password under *Wi-Fi & access*, save, then press *Restart*.
3. Open `http://hr-hue.local/` or the IP address in the serial log or your router. mDNS names do not work on every
   network, so the IP address is the reliable way. Reserve that address in your router.
4. **Watch:** turn on heart-rate broadcast on the watch, press *Rescan*, click *Use* next to it.
5. **Hue Bridge:** enter the bridge IP (or press *Find*, which only works if the bridge is on the same network segment),
   press the round link button on the bridge, then press *Pair* within 30 seconds. Press *Load lights from bridge*.
6. **Lights:** add each light and choose its behaviour. Adjust zone colours and patterns. Colour, gradient and
   brightness lights are only changed while they are switched on; only *On / off* lights are switched on by the board.
7. Press *Run demo* under *Test* to watch the whole setup react: the heart rate climbs from rest through every zone and
   back down, so you see each colour, pattern and plug switch without exercising. *Simulate heart rate* sets a fixed
   value instead. Press *Save settings*.

Set a UI password under *Wi-Fi & access* (user name `admin`) if anyone else shares your network.

Later updates can be sent over Wi-Fi, see [docs/updating.md](docs/updating.md).

## Heart-rate sources

The board is not tied to Garmin. It connects to anything that offers the standard Bluetooth LE **Heart Rate Service**
(0x180D) and sends heart-rate notifications. That covers most modern watches and chest straps:

| Kind | Examples |
|---|---|
| Chest straps and arm bands | Polar H10, H9 and Verity Sense; Wahoo TICKR and TICKR X; Garmin HRM-Dual, HRM-Pro Plus and HRM 600; Coospo H808S and H6; Magene H64; Suunto Smart Sensor |
| Watches with a heart-rate broadcast mode | Garmin (Fenix, Forerunner, Venu, Instinct and others), Polar, Coros |
| Wearables with a broadcast feature | Whoop (heart-rate broadcast) |

Only the Garmin fenix 9 Pro has been tested here. The others use the same standard profile and should work, but check
the device's own documentation to confirm it supports BLE heart-rate broadcast. A strap or watch that only speaks ANT+
will not work (see [docs/hardware.md](docs/hardware.md)).

With nothing selected the board uses the first heart-rate device it sees, which could be someone else's strap. Pick
yours from the scan list, or enter part of its name (for example `H10`, `TICKR` or `fenix`).

**Garmin watches** only expose heart rate to other devices when told to. Look for
*Sensors & Accessories -> Wrist Heart Rate -> Broadcast Heart Rate* (the exact menu varies by
model and firmware). Enabling the broadcast during an activity also works on newer models.

A watch can hold on to an old connection for a while. After the board restarts or is updated, turn the broadcast off and
on again if the board cannot find it. Chest straps normally reconnect on their own, but this is untested. Many devices
accept only one connection at a time, so disconnect phone apps from the strap or watch while the board is using it.

## Development

```bash
pio test -e native            # C++ unit tests (zones, hysteresis, patterns, demo sweep) on your machine
node tools/test_ui_patterns.js   # checks the UI's pattern preview matches the firmware
python3 tools/check_version.py   # VERSION is valid and matches the newest CHANGELOG release
python3 tools/mock_server.py 8080  # serve the real UI with a fake device at http://localhost:8080
pio run -e esp32-s3-n16r8     # build the firmware (also -e esp32-s3-8mb, untested on hardware)
```

Layout:

| Path | Purpose |
|---|---|
| `src/zones.*` | Zone and on/off tracking with hysteresis and hold time (pure C++, unit-tested) |
| `src/patterns.*` | Gradient patterns: gradient, solid, bands, mirror, reverse, level bar (pure C++, unit-tested) |
| `src/demo.*` | Demo sweep: the scripted heart rate for *Run demo* (pure C++, unit-tested) |
| `src/hr_ble.*` | NimBLE client for the Heart Rate Service |
| `src/hue.*` | Hue v2 HTTPS client; background task, change detection, rate limiting |
| `src/config.*` | Settings and JSON (de)serialisation, stored in LittleFS |
| `src/web.*`, `src/index_html.h` | HTTP API and the single-page web UI |
| `src/main.cpp` | Wi-Fi setup and the 200 ms control loop |
| `tools/bootloader/` | Builds a bootloader for clones with the XMC flash chip, and merges the factory image |
| `tools/build_info.py` | Version, commit and build time shown in the page |
| `VERSION`, `CHANGELOG.md` | Current version and the release history. See [docs/releasing.md](docs/releasing.md) |
| `tools/screenshots.sh` | Regenerates `docs/img/` from the mock device |
| `tools/package_release.sh`, `tools/release_notes.py` | Collect the release images and write the release notes (used by the release workflow) |
| `dist/` | `flash.sh` to write the image over USB; the built `.bin` files go here and are not committed |
| `test/` | Unity tests run by `pio test -e native` |
| `tools/` | Mock device server and UI/firmware pattern check |
| `docs/` | Hardware, shopping list and flashing, configuration reference, HTTP API, firmware updates, troubleshooting, use cases, releasing |

CI ([.github/workflows/ci.yml](.github/workflows/ci.yml)) runs shellcheck, the host tests, the pattern and version checks, builds both firmware
environments, tests the release packaging and reports the image sizes. Pushing a `v*` tag runs
[release.yml](.github/workflows/release.yml), which runs those checks first and then publishes the images.

## Versions

The project follows [Semantic Versioning](https://semver.org/). The current version is in [`VERSION`](VERSION), shown in
the page, and the history is in the [changelog](CHANGELOG.md).

## Known limitations

- **Long sessions are untested.** The board has been run on real hardware with a real watch, and the lights and plug
  have been exercised with the Test, Demo and Simulate tools, and the demo sweep has been watched on the real strip and
  plug. A real workout, a long session and watch dropouts have not been tried yet.
- **Only one heart-rate source has been tried:** the Garmin fenix 9 Pro. Other watches and straps use the same standard
  profile but are untested.
- **Garmin watches need their broadcast toggled** after the board restarts, if the old connection is still open on the watch.
- **No automatic rollback** after a firmware update. A build that crashes at start has to be flashed by cable.
- **Bridge discovery is same-subnet only.** If the bridge is elsewhere, type its IP address.
- **No TLS verification** of the bridge: it uses a private Signify certificate authority, so
  the client accepts it as-is. Traffic stays on your LAN, but anything on that LAN could impersonate the bridge.
- **The web UI is plain HTTP.** The optional password is sent with HTTP Basic auth and is not
  encrypted. Do not expose the board to the internet.
- Colours are not beat-synchronised, because of the bridge's command rate limit.
- No OLED support yet.

## Licence

MIT. See [LICENSE](LICENSE).
