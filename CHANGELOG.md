# Changelog

All notable changes to this project are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses [Semantic Versioning](https://semver.org/):
the version is in the [`VERSION`](VERSION) file and is shown in the web page and by `/api/status`. See
[docs/releasing.md](docs/releasing.md) for how to make a release.

While the major version is 0, minor releases may change the stored settings format or the HTTP API. Versions before
0.3.0 were assigned afterwards, from the commit history.

## [Unreleased]

## [0.3.4] - 2027-01-01

### Security

- Escaped device names, light names, addresses and error strings rendered into the web UI (`innerHTML`), and replaced
  the inline `onclick` handler on detected BLE devices with a delegated click listener.
- Fixed stale OTA upload state in `/api/update` so an empty POST cannot reuse auth state from a previous upload or
  trigger an unintended reboot.

### Changed

- The release images are now built with the pinned pioarduino platform 55.03.312 (Arduino core 3.3.12), the one the firmware
  has been tested with on the board. Earlier release images were built by CI with a newer platform from the PlatformIO
  registry (Arduino core 4.0.0), which has not been run on hardware.
- CI runs shellcheck and the release packaging, reports image sizes, and must pass before a tag can publish a release.
  Added Dependabot for GitHub Actions, issue and pull request templates, and `SECURITY.md`.

### Fixed

- Synchronised cross-task access to `g_devName` in `src/hr_ble.cpp` and to `g_lastId`/`g_lastBody`, `g_checkNow`,
  `g_retryAt` and `g_lastSend` in `src/hue.cpp` (using a config generation counter so only the Hue worker mutates its cache).
- Cleared cached BLE BPM and timestamp on disconnect/rescan so a fast reconnect does not briefly show the previous
  session's heart rate as live.
- Cleared `g_err` in `src/hue.cpp` after a successful light `PUT` and skipped reading the discarded body of the 10 s bridge ping.
- Saved `/config.json` atomically via `/config.json.tmp` and `LittleFS.rename()` so a power loss mid-write does not wipe settings.
- Updated the `ArduinoOTA` password immediately when `ui.password` is changed in config instead of waiting for reboot.
- Checked the return value of `configSave()` in `/api/hue/pair`, clamped `seconds` (1–300) in `/api/test`, clamped
  `onBpm`/`offBpm` (30–230 / 29–229) in config parsing, and detected password-only `wifi.pass` changes in `/api/config`.
- Updated the OTA UI label and error message to match the release image naming (`*-app.bin`), and had
  `tools/mock_server.py` read `VERSION` instead of hardcoding `0.3.0`.

## [0.3.3] - 2027-01-01

### Changed

- The status LED's zone flashes are slower: each flash takes 600 ms (300 ms dark) and the pattern repeats every 4 seconds.

## [0.3.2] - 2026-12-29

### Added
- **Status LED:** the board's RGB LED now shows red for no Wi-Fi, pulsing amber while searching for the bridge, solid amber
  for bridge OK with no heart-rate source, pulsing blue for a connected source without the bridge, and blue when both are
  connected, with the zone shown as that many quick off-flashes (rest is solid). Choose Off, Dim, Normal or Bright under
  *Wi-Fi & access*. Checked on the tested board, including the zone flashes during the demo. `led.level` in the config.
  `-DSTATUS_LED_PIN` selects another pin. Logic in `src/statusled.*`, host-tested.

## [0.3.1] - 2026-12-25

### Added
- **Release workflow:** pushing a `v*` tag builds the firmware and publishes a GitHub release with the application image,
  first-flash images and checksums. The notes say which hardware each image is for and that only the N16R8 design is tested.
- **Untested 8 MB build** (`esp32-s3-8mb`) for ESP32-S3 boards with 8 MB of flash (N8, N8R2, N8R8): 8 MB partition table,
  no PSRAM. It builds in CI; nobody has run it on a board yet.
- A **Restart** button beside *Save settings* (moved from *Wi-Fi & access*), with a confirmation.
- `tools/package_release.sh` and `tools/release_notes.py` to collect the release files.

### Changed
- Documentation corrections: the enclosure notes now say the Basic case is used in the tested installation, the status note
  describes one lightstrip and a plug, and other ESP32 chips are described as untried rather than expected to work.
- Every section of the page except the live readout is collapsed on load. Each heading shows a live one-line status:
  the heart-rate source and bridge connection, the lights, the zone thresholds, demo progress, the network and the
  firmware version.
- The status bar labels the board's own address as "This device" and shows the Hue bridge address in the Hue pill.
  The *Hue Bridge* heading no longer repeats the bridge status.

## [0.3.0] - 2026-12-23

### Added
- **Demo sweep** (*Run demo* under *Test*): a scripted heart rate climbs from rest through zones 1 to 5 and back down
  through the real zone and on/off logic, with Quick, Normal and Slow speeds and a progress bar. `POST /api/demo`.
- **Connection status lines** at the top of *Heart-rate source* and *Hue Bridge*: connected with a live bpm, detected,
  searching, not found, paired and the bridge active at its address, or not responding and why.
- **Bridge check:** the board contacts the bridge about every 10 s, so the status is accurate even when nothing is
  being sent.
- **Version and changelog:** `VERSION`, this file, the version and commit shown in the page and in `/api/status`
  (`version`, `git`), `tools/check_version.py` in CI, and a releasing guide.
- Browser tab icon, built into the page.
- Lights and Zones & colours are collapsed by default, each with a one-line summary.
- Zone bounds are labelled as percentages, show the bpm each works out to, and are kept between 10 and 100 and rising
  by the firmware.
- Documentation: example installation photo, parts shopping list, use cases, troubleshooting guide, `AGENTS.md`, UI
  screenshots (regenerated by `tools/screenshots.sh`).

### Changed
- The watch is now called the *heart-rate source* throughout. Any BLE heart-rate sensor works, and the README lists
  examples. The settings keys (`watch.*`) are unchanged.
- The README reports that the project has been run on real hardware.

## [0.2.0] - 2026-12-17

First release run on real hardware (ESP32-S3-DevKitC-1 N16R8 clone, Garmin fenix, Hue Bridge Pro).

### Added
- **Over-the-air updates:** the Firmware card, `POST /api/update` and `pio run -e ota -t upload`. Uploads that are not
  an application image are rejected, and BLE scanning pauses during an upload.
- A patched bootloader (`tools/bootloader/`) for boards whose flash chip (ID `20 70 xx`) the stock bootloader
  rejects with `XMC flash startup fail`. `dist/flash.sh` writes the merged image.
- Detailed Bluetooth logging: scan summary, heart-rate devices, connect steps and disconnect reasons.
- Build stamp on every build, shown in the Firmware card.
- Lights are listed in sorted order.

### Changed
- **Colour, gradient and brightness lights are only updated while they are already on.** The board never switches
  them on; only *On / off* outputs are switched on. The board reads light state from the bridge every 2.5 s.
- Wi-Fi start-up is more robust: Bluetooth scanning waits for Wi-Fi, the board waits 30 s before falling back to the
  setup access point, and it joins late if the network appears later.

### Fixed
- Boot loop on XMC flash chips.
- Start-up crash caused by applying settings before the Bluetooth and Hue tasks existed.
- Uploads stalling because continuous Bluetooth scanning starved Wi-Fi.

## [0.1.0] - 2026-12-17

Initial version. Not yet run on hardware.

### Added
- Heart rate over Bluetooth LE (Heart Rate Service) mapped to zones with hysteresis and a hold time.
- Philips Hue control through the bridge's local v2 API: gradient lightstrips with patterns, colour bulbs, brightness-only
  bulbs, and on/off for plugs.
- A web page served by the board for pairing, lights, zones, colours and tests. Settings stored in flash.
- Host unit tests, a UI/firmware pattern check, a mock device server and CI.
- Hardware guide with enclosure notes.

[Unreleased]: https://github.com/ChrispyGee/hr-hue/compare/v0.3.4...HEAD
[0.3.4]: https://github.com/ChrispyGee/hr-hue/compare/v0.3.3...v0.3.4
[0.3.3]: https://github.com/ChrispyGee/hr-hue/compare/v0.3.2...v0.3.3
[0.3.2]: https://github.com/ChrispyGee/hr-hue/compare/v0.3.1...v0.3.2
[0.3.1]: https://github.com/ChrispyGee/hr-hue/compare/v0.3.0...v0.3.1
[0.3.0]: https://github.com/ChrispyGee/hr-hue/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/ChrispyGee/hr-hue/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/ChrispyGee/hr-hue/releases/tag/v0.1.0
