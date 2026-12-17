# ANT+ support (USB stick bridge)

Some heart-rate straps and watches only speak ANT+. The ESP32-S3 has no ANT radio and cannot
easily host a USB ANT+ stick itself, so ANT+ is supported through a small **bridge program**:
the stick plugs into a computer (Mac, PC, Raspberry Pi), the bridge reads heart rate from it and
forwards each reading to the board over Wi-Fi.

```
ANT+ strap/watch --ANT+--> USB stick --> bridge/hr_bridge.py --HTTP POST /api/hr--> ESP32-S3 --> Hue
```

The board treats these readings like any other heart-rate source: same zones, colours and plug logic.

## Requirements

- An ANT+ USB stick (Garmin USB-M or USB2 "ANTUSB2" style, or a compatible Dynastream stick).
- A computer that stays on while you exercise, on the same network as the board.
- Python 3.9+ and [libusb](https://libusb.info/) (macOS: `brew install libusb`; Debian/Ubuntu/Pi OS: `sudo apt install libusb-1.0-0`).

## Setup

```bash
pip install -r bridge/requirements.txt
python3 bridge/hr_bridge.py --url http://hr-hue.local
```

It prints `sent <bpm> bpm` as readings are forwarded. Then, in the web UI under *Watch*, set
**Heart-rate source** to *Automatic* or *ANT+ bridge only*, and save.

| Option | Meaning |
|---|---|
| `--url` | Base URL of the board (default `http://hr-hue.local`). |
| `--password` | Web UI password; or set `HR_HUE_PASSWORD`. User name is `admin`. |
| `--device-id` | ANT+ device number of your sensor. Default `0` pairs with the first heart-rate sensor it hears, which may not be yours if others are nearby. |
| `--interval` | Minimum seconds between sends (default 1). |
| `--simulate` | Send a fake heart rate sweeping 95-165 bpm. Needs no stick; useful for testing the board or the mock server. |

On Linux you may need a udev rule so your user can open the stick (vendor `0fcf`), or run with `sudo`.

## Source selection

| Setting | Behaviour |
|---|---|
| Automatic | Uses Bluetooth while it has a fresh reading, otherwise the bridge feed. |
| Bluetooth only | Ignores the bridge. |
| ANT+ bridge only | Ignores Bluetooth and stops scanning, saving radio time. |

A reading older than the *Signal timeout* (default 10 s) counts as lost. The live view shows which
source is active.

## Testing without a stick

```bash
python3 tools/mock_server.py 8080                       # fake board with the real UI
python3 bridge/hr_bridge.py --url http://localhost:8080 --simulate
python3 -m unittest discover -s bridge/tests -v         # bridge unit and HTTP tests
```

## Limitations

- **Untested with real ANT+ hardware.** The forwarding, range checks, rate limiting and board
  endpoint are tested; the part that talks to the stick uses the third-party
  [`openant`](https://pypi.org/project/openant/) library and has not been run against a stick.
- The bridge needs a second device running. If it stops, the lights go to the "no signal" state after the timeout.
- The connection to the board is plain HTTP, as for the rest of the web UI.
