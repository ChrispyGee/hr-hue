#!/usr/bin/env python3
"""Print the GitHub release notes for a version: its CHANGELOG section plus the standard hardware warning.
Usage: tools/release_notes.py X.Y.Z"""
import re, sys

ver = sys.argv[1]
text = open("CHANGELOG.md", encoding="utf-8").read()
m = re.search(r"^## \[" + re.escape(ver) + r"\].*?\n(.*?)(?=^## \[|^\[[^\]]+\]: |\Z)", text, re.S | re.M)
if not m:
    sys.exit(f"No CHANGELOG section for {ver}")
n = f"hr-hue-{ver}-esp32-s3-n16r8"
m8 = f"hr-hue-{ver}-esp32-s3-8mb"
print(m.group(1).strip())
print(f"""

---

## Which file do I need?

Flash size, the partition table and the memory mode are fixed when an image is built, so an image only runs on the
hardware it was built for. **Only the N16R8 design has been tested.** The images are for ESP32-S3 boards only. They are not
for the original ESP32, ESP32-C3 or ESP8266. For any other board, build from source for your setup:
see [docs/hardware.md](https://github.com/ChrispyGee/hr-hue/blob/main/docs/hardware.md).

| Your board | First flash (address 0x0) | Updates |
| --- | --- | --- |
| **ESP32-S3, 16 MB flash, 8 MB octal PSRAM (N16R8)**. Tested | `{n}-factory.bin` | `{n}-app.bin` |
| Same, but boot-loops with `XMC flash startup fail` (flash ID `20 70 18`). Tested | `{n}-xmc-factory.bin` | `{n}-app.bin` |
| **ESP32-S3 with 8 MB flash** (N8, N8R2, N8R8). **Untested** | `{m8}-factory.bin` | `{m8}-app.bin` |

`SHA256SUMS` has the checksums.

**The 8 MB images are untested.** They should work, because the firmware needs only about 60 KB of RAM, never uses PSRAM
and fits twice over in the 8 MB partition layout, but nobody has run them on a board yet. They assume ordinary quad-SPI
flash. If you try one, please report the result in an issue. If it does not boot, build from source.

Tested on hardware: the N16R8 application and `xmc` images, on the project's own board. The standard-bootloader N16R8 image
is built the same way but has not been tried on a board with a standard flash chip.

First flash with esptool (`pip install esptool`), after putting the board in download mode if needed:

```
esptool --chip esp32s3 --baud 460800 write-flash 0x0 <factory file>
```

Writing the image does not erase saved settings unless you also erase the chip. Use the *app* image, never a *factory*
image, for updates over Wi-Fi. Not sure which bootloader an N16R8 board needs? Try the standard image first; if the board
restarts over and over with `XMC flash startup fail`, use the `xmc` one.""")
