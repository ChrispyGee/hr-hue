#!/usr/bin/env python3
"""ANT+ heart-rate bridge for HR Hue.

Reads heart rate from an ANT+ USB stick (or simulates it) and forwards each reading to the
HR Hue board over Wi-Fi: POST http://<board>/api/hr {"bpm": N}.

    python3 bridge/hr_bridge.py --url http://hr-hue.local          # real ANT+ stick
    python3 bridge/hr_bridge.py --url http://localhost:8080 --simulate

The web UI password (user "admin"), if set, is read from --password or $HR_HUE_PASSWORD.
"""
import argparse
import base64
import json
import math
import os
import sys
import time
import urllib.error
import urllib.request

MIN_BPM, MAX_BPM = 30, 250  # same range the firmware accepts


class Forwarder:
    """Sends heart-rate readings to the board, at most one per `min_interval` seconds."""

    def __init__(self, url, user="admin", password=None, min_interval=1.0,
                 post=None, clock=time.monotonic, log=print):
        self.endpoint = url.rstrip("/") + "/api/hr"
        self.headers = {"Content-Type": "application/json"}
        if password:
            token = base64.b64encode(f"{user}:{password}".encode()).decode()
            self.headers["Authorization"] = "Basic " + token
        self.min_interval = min_interval
        self._post = post or self._http_post
        self._clock = clock
        self._log = log
        self._last_sent = None
        self.errors = 0

    def _http_post(self, endpoint, headers, body):
        req = urllib.request.Request(endpoint, data=body, headers=headers, method="POST")
        with urllib.request.urlopen(req, timeout=3) as r:
            return r.status

    def submit(self, bpm):
        """Returns True if the reading was sent successfully."""
        try:
            bpm = int(bpm)
        except (TypeError, ValueError):
            return False
        if not MIN_BPM <= bpm <= MAX_BPM:
            return False  # 0 = no skin contact / invalid page
        now = self._clock()
        if self._last_sent is not None and now - self._last_sent < self.min_interval:
            return False
        self._last_sent = now
        try:
            self._post(self.endpoint, self.headers, json.dumps({"bpm": bpm}).encode())
            self.errors = 0
            return True
        except (urllib.error.URLError, OSError) as e:
            self.errors += 1
            if self.errors in (1, 10, 100):
                self._log(f"warning: cannot reach {self.endpoint}: {e}")
            return False


def simulated_bpm(t, low=95, high=165, period=90.0):
    """A smooth fake workout: heart rate sweeps between low and high."""
    mid, amp = (low + high) / 2, (high - low) / 2
    return round(mid + amp * math.sin(2 * math.pi * t / period))


def run_simulation(fwd, seconds=None):
    start = time.monotonic()
    print("Simulating heart rate (Ctrl-C to stop)")
    while seconds is None or time.monotonic() - start < seconds:
        bpm = simulated_bpm(time.monotonic() - start)
        if fwd.submit(bpm):
            print(f"sent {bpm} bpm")
        time.sleep(0.25)


def run_ant(fwd, device_id=0):
    """Listen for an ANT+ heart-rate strap/watch via the `openant` library."""
    try:
        from openant.easy.node import Node
        from openant.devices import ANTPLUS_NETWORK_KEY
        from openant.devices.heart_rate import HeartRate
    except ImportError:
        sys.exit("The ANT+ driver is missing. Install it with: pip install -r bridge/requirements.txt")

    node = Node()
    node.set_network_key(0x00, ANTPLUS_NETWORK_KEY)
    device = HeartRate(node, device_id=device_id)  # 0 = first heart-rate sensor found

    def on_data(page, page_name, data):
        if fwd.submit(data.heart_rate):
            print(f"sent {data.heart_rate} bpm")

    device.on_device_data = on_data
    print("Listening for ANT+ heart rate (Ctrl-C to stop)")
    try:
        node.start()
    except KeyboardInterrupt:
        pass
    finally:
        device.close_channel()
        node.stop()


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--url", default="http://hr-hue.local", help="base URL of the HR Hue board")
    ap.add_argument("--password", default=os.environ.get("HR_HUE_PASSWORD"),
                    help="web UI password (default: $HR_HUE_PASSWORD)")
    ap.add_argument("--device-id", type=int, default=0,
                    help="ANT+ device number of your sensor (default 0 = first one found)")
    ap.add_argument("--interval", type=float, default=1.0, help="minimum seconds between sends")
    ap.add_argument("--simulate", action="store_true", help="send a fake heart rate instead of using a stick")
    args = ap.parse_args(argv)

    fwd = Forwarder(args.url, password=args.password, min_interval=args.interval)
    try:
        if args.simulate:
            run_simulation(fwd)
        else:
            run_ant(fwd, args.device_id)
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
