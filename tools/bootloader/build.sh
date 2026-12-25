#!/bin/sh
# Build a 2nd-stage bootloader that accepts XMC flash chips with ID 0x20 0x70 xx (e.g. XM25QU128C),
# then merge it with the application into dist/hr-hue-esp32s3-factory.bin. tools/package_release.sh uses this too.
# Run from anywhere: tools/bootloader/build.sh   (run `pio run -e esp32-s3-n16r8` in the repo root first)
#
# It temporarily patches PlatformIO's ESP-IDF package (xmc-0x70.patch) and restores it afterwards.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
IDF="$HOME/.platformio/packages/framework-espidf"
SRC="$IDF/components/bootloader_support/bootloader_flash/src/bootloader_flash.c"
if [ -x "$ROOT/.venv/bin/pio" ]; then PIO="${PIO:-$ROOT/.venv/bin/pio}"; else PIO="${PIO:-pio}"; fi
if [ -x "$HOME/.platformio/penv/bin/python" ]; then PY="$HOME/.platformio/penv/bin/python"; else PY="python3"; fi
ESPTOOL_PY="$(find "$HOME/.platformio/packages" -name esptool.py -path '*tool-esptoolpy*' 2>/dev/null | head -1)"
if [ -n "$ESPTOOL_PY" ]; then ESPTOOL="$PY $ESPTOOL_PY"; else ESPTOOL="python3 -m esptool"; fi
BOOT_APP0="$(find "$HOME/.platformio/packages" -name boot_app0.bin 2>/dev/null | head -1)"
APP="$ROOT/.pio/build/esp32-s3-n16r8"

[ -f "$APP/firmware.bin" ] || { echo "Build the app first: pio run -e esp32-s3-n16r8"; exit 1; }
# The ESP-IDF package is only installed once the bootloader project has been built, so fetch it first (CI starts empty).
[ -f "$SRC" ] || (cd "$ROOT/tools/bootloader" && "$PIO" pkg install)
cp "$SRC" "$SRC.orig"
trap 'mv "$SRC.orig" "$SRC"' EXIT
patch -p1 -d "$IDF" < "$ROOT/tools/bootloader/xmc-0x70.patch"
rm -rf "$ROOT/tools/bootloader/.pio"
(cd "$ROOT/tools/bootloader" && "$PIO" run)
mkdir -p "$ROOT/dist"
cp "$ROOT/tools/bootloader/.pio/build/bl/bootloader.bin" "$ROOT/dist/bootloader-xmc70.bin"
$ESPTOOL --chip esp32s3 merge-bin -o "$ROOT/dist/hr-hue-esp32s3-factory.bin" \
  --flash-mode dio --flash-freq 80m --flash-size 16MB \
  0x0 "$ROOT/dist/bootloader-xmc70.bin" 0x8000 "$APP/partitions.bin" \
  0xe000 "$BOOT_APP0" \
  0x10000 "$APP/firmware.bin"
echo "Wrote dist/hr-hue-esp32s3-factory.bin"
