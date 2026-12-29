# Hardware

## Board

The firmware is tested on the **ESP32-S3-DevKitC-1 with the N16R8 module** (16 MB flash, 8 MB octal PSRAM).
Clones sold as "ESP32-S3 DevKitC-1 N16R8" use the same module and pin layout. Only this board has been run on hardware;
see *Prebuilt images and other boards* below for the untested 8 MB build.

Why this chip:

- BLE 5 and Wi-Fi on one chip, enough RAM and two cores for BLE + HTTPS + web server together.
- ESP8266 boards (NodeMCU, Wemos D1 mini) have **no Bluetooth** and cannot be used.
- ESP32-S2 has Wi-Fi but **no Bluetooth**.
- ESP32-C3 has BLE but a single core; it has not been tried and would be tighter.
- A plain ESP32 (WROOM-32) has BLE and could run the code in principle, but it has not been tried: it needs its own `platformio.ini` environment (different `board`, no PSRAM/OPI settings).

Notes for the N16R8:

- Octal PSRAM and flash use GPIO 35, 36 and 37 internally. Do not use them.
- `platformio.ini` sets the `dio_opi` memory type (DIO flash, octal PSRAM) and enables USB CDC so the serial log appears on the native USB-C port.
- If flashing fails, hold BOOT, tap RST, then release BOOT to enter download mode. The board then appears as a `/dev/cu.usbmodem*` port.

## Flashing

```sh
pio run -e esp32-s3-n16r8          # build the application
tools/bootloader/build.sh          # build the bootloader and merge dist/hr-hue-esp32s3-factory.bin
dist/flash.sh [port]               # write the merged image at 0x0
```

`pio run -t upload` also works on boards whose flash is recognised by the standard bootloader. If your board boot-loops
with `XMC flash startup fail` (see below), use the three steps above instead.

### Board LEDs

The firmware drives the board's **RGB LED** as a status light (GPIO 48 on the standard DevKitC-1). It is addressable, so it
can show colour, a slow pulse, or a flash pattern. See [Status LED](configuration.md#status-led) for the full table:

| LED | Meaning |
| --- | --- |
| Red | No Wi-Fi |
| Pulsing amber | Wi-Fi is up, searching for the Hue bridge |
| Solid amber | Bridge connected, no heart-rate source |
| Pulsing blue | Heart-rate source connected, searching for the bridge |
| Blue | Heart-rate source and bridge connected. Solid at rest; zone *N* adds *N* quick off-flashes every 3 s |

The other LEDs on the board are not controlled by the firmware: the **red power LED** is on whenever the board has power,
and the small **TX / RX LEDs** found on some clones flicker with serial-port traffic.

If your board's RGB LED is on another pin, build with `-DSTATUS_LED_PIN=<gpio>` in `build_flags`. Before the firmware drove this LED it showed
random colours (an undriven data line), which is why it is now set explicitly. Choose *Off*, *Dim*, *Normal* or *Bright*
under *Wi-Fi & access* in the web page.

### Prebuilt images and other boards

Releases attach images for two designs:

| Design | Environment | Status |
| --- | --- | --- |
| ESP32-S3, 16 MB flash, 8 MB octal PSRAM (N16R8) | `esp32-s3-n16r8` | Tested on hardware |
| ESP32-S3, 8 MB flash (N8, N8R2, N8R8) | `esp32-s3-8mb` | **Untested.** Builds in CI |

The flash size, partition table and PSRAM mode are fixed when the image is built, so an image will not boot on a board with
a different layout. The 8 MB build uses `default_8MB.csv` (two 3.3 MB application slots, the image is 1.4 MB), quad-SPI flash
and no PSRAM. That should suit N8, N8R2 and N8R8 modules because the firmware uses about 60 KB of RAM and never touches
PSRAM. It assumes ordinary quad-SPI flash, and has no patched bootloader for the XMC flash chip. A 4 MB board is too small:
the image does not fit twice, which over-the-air updates need.

For another variant, copy an environment in `platformio.ini` and change `board_upload.flash_size`, `board_build.partitions`,
`board_build.arduino.memory_type` (check the PlatformIO ESP32-S3 documentation for the values that suit your flash and
PSRAM) and the `-DBOARD_HAS_PSRAM` flag to match your module, then build and test it. Pull requests with a tested
environment are welcome.

### Boot loop: "XMC flash startup fail"

Some clones sold as N16R8 ship an XMC flash chip that reports ID `0x20 0x70 0x18` (XM25QU128C family). Espressif's
bootloader has an XMC startup routine that only recognises second ID bytes `0x40`, `0x41` and `0x50`. For an
unrecognised ID it tries a recovery sequence, the recovery cannot succeed, and the board resets forever:

```
E (26) bootloader_flash: XMC flash startup fail
E (26) boot.esp32s3: failed when running XMC startup flow, reboot!
```

Neither the application nor the flash mode is at fault, and the flash itself reads and writes normally. Check with:

```sh
~/.platformio/penv/bin/python ~/.platformio/packages/tool-esptoolpy/esptool.py --chip esp32s3 flash-id
```

If it reports manufacturer `20` and device `7018`, you have this chip. `tools/bootloader/build.sh` builds a bootloader
with one extra ID range accepted (`tools/bootloader/xmc-0x70.patch`) and merges it into the factory image. The script
patches PlatformIO's ESP-IDF package temporarily and restores it when it finishes. Disabling XMC support entirely does
not help, because the bootloader then refuses every XMC chip.

Without the patched bootloader this board class cannot run the firmware. A different board with a standard flash chip
avoids the problem.

## ANT+

ANT+ needs either an nRF52 running Nordic's ANT stack (no Wi-Fi) or a USB ANT+ stick on a Pi
or PC. It is not supported here. Garmin and Polar watches and most straps also broadcast over BLE, which is used instead.
Any BLE heart-rate source that offers the standard Heart Rate Service works, not only Garmin; see the README for examples.
A device that only speaks ANT+ cannot be used.

## Philips Hue

- Hue Bridge v2 (square) or Bridge Pro. The v1 bridge has no v2 API.
- Gradient lightstrips accept 2-5 colour points (`points_capable` is reported by the bridge).
- Plugs, white-only and colour bulbs are all supported; the UI only offers modes a light supports. A smart plug appears as a `light` resource and switches on and off as expected (tested).
- Colour, gradient and brightness lights are only changed while they are on. The board never switches them on.

## Shopping list

What you need to build one. Prices change and vary by country, so none are listed here.

**Required**

| Part | Notes |
|---|---|
| ESP32-S3-DevKitC-1, **N16R8** | The tested board is a clone sold as "ESP32 S3 DevKitC 1 N16R8" with two USB-C ports. Buy the version with 16 MB flash and 8 MB PSRAM. Check the listing says Bluetooth LE. Header pins can be soldered or left off (see the enclosure notes). The flash chip on some clones needs the patched bootloader described under *Flashing*. |
| USB-C data cable | It must carry data. Charge-only cables cannot flash the board. |
| USB power supply, 5 V, 1 A or more | Any phone charger. The board runs from either USB-C port. |
| Philips Hue Bridge (square v2 or Bridge Pro) | Required. The board uses the bridge's local API. Hue Bluetooth bulbs used without a bridge are not supported. The older round v1 bridge has no v2 API. |
| At least one Hue light | A gradient lightstrip, a colour bulb, a white dimmable bulb, or a smart plug (see below). |
| A BLE heart-rate source | A watch with a heart-rate broadcast mode, or a chest strap. See *Heart-rate sources* in the README for examples. |
| Wi-Fi (2.4 GHz) | The ESP32-S3 does not use 5 GHz. The board and bridge need to reach each other. |

**Optional**

| Part | Notes |
|---|---|
| Hue smart plug | Lets the board switch an ordinary mains appliance, for example a gym fan, on above a heart rate and off below it. Check the plug's power rating against the appliance. |
| Hue gradient lightstrip | The most striking display: the zone colours spread along the strip with a choice of patterns. |
| Further colour or dimmable bulbs | Up to six lights in total. |
| 3D-printed case | See *Enclosure* below. A few grams of PLA or PETG. |
| Soldering iron and header pins | Only if the board arrives without headers and you want to use the pins. Not needed for this project. |
| Spare ESP32-S3 board | Cheap insurance, since the board is also the only way to recover from a bad update. |

Not needed: any sensor wiring, resistors or breadboard. The board only needs power and Wi-Fi.

## Enclosure (3D printed)

The **Basic case** below is the one used in the tested installation (see the photo in the README). The other links are
listings found by search that have not been downloaded, printed or checked, so confirm each against your board before printing.

The board is powered and flashed over USB-C, so the case must leave both USB-C ports open. Clone boards vary
slightly in length, width, USB chip (CH340 or CP2102) and button position, so **measure your board with
calipers before printing**. The standard dual USB-C DevKitC-1 is about 28 x 63 mm.

| Option | Notes |
| --- | --- |
| [ESP32-S3 DevKitC Case, print-in-place (MakerWorld)](https://makerworld.com/en/models/3391541) | First choice. Made for the dual USB-C DevKitC, both ports accessible, window for the onboard RGB LED (the status light), no supports needed. The author warns that boards from different makers vary. |
| [Teyleten ESP32-S3-WROOM-1 Case (Printables)](https://www.printables.com/model/565403-teyleten-robot-esp32-s3-wroom-1-case) | Alternative. Snaps together with no glue or hardware. Designed around a 28.1 mm wide Teyleten clone with unsoldered pins. |
| [Basic case (MakerWorld)](https://makerworld.com/en/models/159341) | Plain design. **Used in the tested installation** (see the photo in the README). A commenter reports a snug fit. |
| [N16R8 case with passive cooling (MakerWorld)](https://makerworld.com/models/2611728) | Needs M3 heat-set inserts. Described as a snug fit. |
| [Snap-fit / magnetic cases (MakerWorld)](https://makerworld.com/models/1763319) | Several header and cable-mount variants. |

Avoid the [CP2102 snap-fit case](https://makerworld.com/models/2883870): that board has a different footprint.

Print tips:

- Keep metal, screws and conductive filament away from the PCB antenna at the end of the module.
- PLA is fine indoors. Use PETG if the case sits somewhere warm, such as a sunny windowsill.
- A thin or translucent window over the RGB LED makes the status light easier to see.
- If you solder header pins on, choose a case with enough internal height for them.
- Print a first copy and test-fit the board before committing to the final one.

## Optional display

A small I2C SSD1306 OLED could show BPM and state. Not implemented yet; use pins other than 35-37
(for example GPIO 8 and 9 for SDA and SCL).
