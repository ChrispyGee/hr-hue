#!/bin/sh
# Regenerate the README screenshots from the mock device (fake data; nothing from a real board or network).
# Needs Google Chrome. Usage: tools/screenshots.sh
set -e
cd "$(dirname "$0")/.."
CHROME="${CHROME:-/Applications/Google Chrome.app/Contents/MacOS/Google Chrome}"
PORT=8099
python3 tools/mock_server.py $PORT >/dev/null 2>&1 &
PID=$!
trap 'kill $PID 2>/dev/null' EXIT
sleep 2
shot() { "$CHROME" --headless=new --disable-gpu --hide-scrollbars --force-device-scale-factor=1 \
  --window-size="$1" --virtual-time-budget=6000 --screenshot="$2" "http://localhost:$PORT/" >/dev/null 2>&1; }
mkdir -p docs/img
shot 900,440 docs/img/ui-live-and-source.png
shot 900,2640 docs/img/ui-overview.png
# The lights and zones close-up is cut from the full page.
sips --cropToHeightWidth 1330 900 --cropOffset 680 0 docs/img/ui-overview.png --out docs/img/ui-lights-and-zones.png >/dev/null
echo "Wrote docs/img/*.png"
