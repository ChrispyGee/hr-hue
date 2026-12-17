#!/bin/sh
# Flash the prebuilt HR-Hue image to an ESP32-S3. Usage: dist/flash.sh [serial-port]
# Plug the board in by the UART USB-C port (labelled UART/COM). Hold BOOT while connecting if it is not detected.
cd "$(dirname "$0")/.." || exit 1
PORT="${1:-}"
ESPTOOL="$HOME/.platformio/penv/bin/python $HOME/.platformio/packages/tool-esptoolpy/esptool.py"
$ESPTOOL --chip esp32s3 ${PORT:+--port "$PORT"} --baud 460800 write-flash 0x0 dist/hr-hue-esp32s3-factory.bin
