# AGENTS.md

Guidance for AI coding agents (and humans) working on this repository. See [README.md](README.md) for what the project
does and [docs/](docs/) for details.

## What this is

ESP32-S3 firmware (PlatformIO, Arduino core 3.x) that reads heart rate from any BLE Heart Rate Service source (0x180D),
maps it to zones, and drives Philips Hue lights through the bridge's local v2 HTTPS API. It serves its own web UI.

## Commands

```bash
pio test -e native                  # host unit tests (zones, patterns, demo); no hardware needed
node tools/test_ui_patterns.js      # UI pattern preview must match the firmware's C++ patterns
python3 tools/check_version.py      # VERSION matches the newest CHANGELOG release
pio run -e esp32-s3-n16r8           # build the firmware (also -e esp32-s3-8mb, untested on hardware)
python3 tools/mock_server.py 8080   # run the real UI against fake data at http://localhost:8080
tools/package_release.sh            # collect the release images into dist/release/ (after pio run; SKIP_XMC=1 is faster)
tools/screenshots.sh                # regenerate docs/img/ from the mock device (needs Chrome)
```

CI runs shellcheck (`tools/*.sh`, `dist/flash.sh`), the host tests, the pattern check, the version check, the firmware builds and a
test of the release packaging. Run the first four commands above before committing. Actions are pinned to commit SHAs and
Dependabot proposes updates; `platform` in `platformio.ini` and the PlatformIO and esptool versions in `ci.yml` are pinned.

Flashing and updating (details in [docs/hardware.md](docs/hardware.md) and [docs/updating.md](docs/updating.md)):

- First flash is by USB: `pio run -t upload`, or on boards with the XMC flash chip `tools/bootloader/build.sh` then
  `dist/flash.sh`.
- After that, update over Wi-Fi: the web UI Firmware card, `curl -F firmware=@.pio/build/esp32-s3-n16r8/firmware.bin
  http://<board>/api/update`, or `pio run -e ota -t upload --upload-port <board>`.

## Layout

| Path | Notes |
|---|---|
| `src/zones.*`, `src/patterns.*`, `src/demo.*`, `src/statusled.*` | Pure C++ with no Arduino dependency. Unit-tested on the host. Keep them that way. |
| `src/hr_ble.*` | NimBLE-Arduino 2.x client task. |
| `src/hue.*` | Hue v2 client with a background worker, change detection and rate limiting. |
| `src/config.*` | Settings and JSON, stored in LittleFS. |
| `src/web.*`, `src/index_html.h` | HTTP API and the single-page UI, embedded as a C++ raw string. |
| `src/main.cpp` | Start-up order, Wi-Fi, the 200 ms control loop. |
| `test/` | Unity tests for `pio test -e native`. |
| `tools/` | Mock server, UI parity check, bootloader build, screenshots, build stamp. |

## Rules that are easy to break

- **Never switch a light on from colour, gradient or brightness modes.** Updates to those modes must not contain
  `"on": true`, and the worker only sends them to lights that are already on (it polls their state). Only `On / off`
  outputs are switched on by the board. This is a deliberate user requirement, documented in
  [docs/configuration.md](docs/configuration.md).
- **Start-up order matters.** `hrBleBegin()` and `hueBegin()` create the mutexes the config code takes, so they must run
  before `applyConfig()`. Calling `applyConfig()` first crashes at start-up with an `xQueueSemaphoreTake` assert.
  Start BLE scanning (`hrBleStartScanning()`) only after Wi-Fi has settled: scanning while Wi-Fi associates starves it.
- **Pause BLE during firmware uploads** (`hrBlePause`). Continuous scanning stalls large uploads. Uploads are rejected
  unless they look like an application image (app descriptor magic at offset 32). Note that WebServer counts
  `totalSize` after the handler call, so the first chunk has `totalSize == 0`.
- **Secrets never leave the board.** The config endpoint reports `passSet` and `keySet` flags, never the Wi-Fi password,
  UI password or Hue application key. An empty secret in a POST keeps the stored value.
- **The demo sweep is pure logic.** `src/demo.cpp` (host-tested in `test/test_demo`) only produces a bpm; `main.cpp` feeds
  it through the normal zone and on/off trackers. Do not add a separate path that sets lights directly. `tools/mock_server.py`
  mirrors the sweep and must be kept in step.
- **The UI and the firmware must agree on patterns.** If you change `src/patterns.cpp`, update the JavaScript in
  `src/index_html.h` and run `node tools/test_ui_patterns.js`.
- **GPIO 35, 36 and 37 are reserved** on the N16R8 module (octal PSRAM and flash).
- **Do not call `WiFi.begin()` twice** while a connection attempt is in progress. Setup mode starts an access point and
  lets the station keep trying.
- **Hue bridge TLS is not verified** (private Signify CA, LAN only). Do not add credentials or keys to logs.

## Hardware gotchas

- Some N16R8 clones have an XMC flash (ID `20 70 xx`) that the stock bootloader rejects, giving a boot loop with
  `XMC flash startup fail`. The patched bootloader in `tools/bootloader/` fixes it. `platformio.ini` uses `dio_opi`.
  Disabling XMC support entirely does not work, because the bootloader then refuses all XMC chips.
- Garmin watches keep an old BLE connection open after the board restarts, so they stop advertising until their
  broadcast is toggled. Diagnose with the BLE scan log (`[HR]` marks heart-rate devices).
- mDNS (`hr-hue.local`, bridge discovery) does not cross subnets or work on every network. Prefer IP addresses.
- No automatic rollback after an OTA update: a build that crashes at start needs a cable.

## Conventions

- Keep changes small and tested. Add host tests for logic in `zones`, `patterns` and `demo`. Hardware-facing code (BLE, Hue,
  web) has no host tests, so say what you verified on a real board and what you did not.
- **Changelog and version.** Add a line under `## [Unreleased]` in `CHANGELOG.md` for any change a user would notice.
  Versions follow Semantic Versioning and live only in `VERSION`; releases are described in
  [docs/releasing.md](docs/releasing.md). Do not bump the version or create tags unless asked.
- Update the docs in the same change: `README.md`, `docs/configuration.md` for settings, `docs/api.md` for endpoints,
  `docs/troubleshooting.md` for new failure modes.
- Commit messages: a short imperative summary, then a body explaining why.
- This is a public repository. Do not commit personal data: real network addresses, device addresses, Wi-Fi names,
  passwords, Hue application keys or machine-specific paths. Screenshots come from the mock device only.
- Commit with the repository owner's personal identity (set it in the repository's own git config), not a work email.
- Built firmware images in `dist/` and `.pio/` are not committed.
