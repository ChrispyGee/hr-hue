#!/bin/sh
# Collect the files that go on a GitHub release into dist/release/, named with the version.
# Run `pio run -e esp32-s3-n16r8 -e esp32-s3-8mb` first. Set SKIP_XMC=1 to leave out the XMC-bootloader image
# (building it downloads ESP-IDF and takes a while). CI runs this from .github/workflows/release.yml.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
VER="$(cat VERSION)"
OUT="dist/release"
if [ -x "$HOME/.platformio/penv/bin/python" ]; then PY="$HOME/.platformio/penv/bin/python"; else PY="python3"; fi
# esptool: PlatformIO's copy if present, otherwise the pip-installed one (CI: pip install esptool)
ESPTOOL_PY="$(find "$HOME/.platformio/packages" -name esptool.py -path '*tool-esptoolpy*' 2>/dev/null | head -1)"
if [ -n "$ESPTOOL_PY" ]; then ESPTOOL="$PY $ESPTOOL_PY"; else ESPTOOL="python3 -m esptool"; fi
BOOT_APP0="$(find "$HOME/.platformio/packages" -name boot_app0.bin 2>/dev/null | head -1)"
[ -n "$BOOT_APP0" ] || { echo "boot_app0.bin not found under ~/.platformio/packages"; exit 1; }

rm -rf "$OUT"; mkdir -p "$OUT"

# package <pio env> <file name part> <flash size>
package() {
  env="$1"; name="hr-hue-$VER-$2"; size="$3"; build=".pio/build/$env"
  [ -f "$build/firmware.bin" ] || { echo "Build first: pio run -e $env"; exit 1; }
  # Application image: for updates through the Firmware card, curl or OTA.
  cp "$build/firmware.bin" "$OUT/$name-app.bin"
  # Full image with the standard Espressif bootloader, written at 0x0 on a first flash.
  $ESPTOOL --chip esp32s3 merge-bin -o "$OUT/$name-factory.bin" \
    --flash-mode dio --flash-freq 80m --flash-size "$size" \
    0x0 "$build/bootloader.bin" 0x8000 "$build/partitions.bin" 0xe000 "$BOOT_APP0" 0x10000 "$build/firmware.bin"
}

package esp32-s3-n16r8 esp32-s3-n16r8 16MB
package esp32-s3-8mb esp32-s3-8mb 8MB

# Full N16R8 image with the patched bootloader for clones with the XMC flash chip (ID 20 70 18).
if [ -z "$SKIP_XMC" ]; then
  tools/bootloader/build.sh
  cp dist/hr-hue-esp32s3-factory.bin "$OUT/hr-hue-$VER-esp32-s3-n16r8-xmc-factory.bin"
fi

(cd "$OUT" && shasum -a 256 -- *.bin > SHA256SUMS)
ls -l "$OUT"
