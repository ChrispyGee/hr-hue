#!/usr/bin/env python3
"""Serves the real UI from src/index_html.h with a mocked device API, for previewing in a browser."""
import json, re, sys, time, random
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).parent.parent
HTML = re.search(r'R"HTML\((.*)\)HTML"', (ROOT / "src/index_html.h").read_text(), re.S).group(1)
VERSION = (ROOT / "VERSION").read_text().strip()
PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8080

def pal(bri, *c, pat="gradient"): return {"bri": bri, "colors": list(c), "pattern": pat}
cfg = {
 "wifi": {"ssid": "HomeWiFi", "passSet": True}, "ui": {"passSet": False},
 "hue": {"ip": "192.168.1.50", "keySet": True, "transitionMs": 1000},
 "led": {"level": 2}, "watch": {"addr": "", "name": "fenix"},
 "hr": {"max": 190, "pct": [50, 60, 70, 80, 90], "hyst": 3, "dwellSec": 4, "timeoutSec": 10},
 "zones": [pal(30, "#2030ff"), pal(50, "#0040ff", "#00c0ff"), pal(60, "#00c0ff", "#00ff60"),
           pal(70, "#00ff40", "#ffff00"), pal(80, "#ffc000", "#ff6000"), pal(100, "#ff6000", "#ff0000", pat="mirror")],
 "noSignal": pal(15, "#9020ff"),
 "outputs": [
   {"id": "s1", "name": "Gradient lightstrip", "mode": "gradient", "points": 5, "pick": 0, "briFollow": 0, "minBri": 10, "maxBri": 100, "minBpm": 90, "maxBpm": 170, "onBpm": 150, "offBpm": 140, "dwellSec": 5, "noSignal": 2},
   {"id": "l1", "name": "Desk lamp", "mode": "brightness", "points": 5, "pick": 0, "briFollow": 1, "minBri": 10, "maxBri": 100, "minBpm": 90, "maxBpm": 170, "onBpm": 150, "offBpm": 140, "dwellSec": 5, "noSignal": 2},
   {"id": "p1", "name": "Smart plug", "mode": "onoff", "points": 5, "pick": 0, "briFollow": 0, "minBri": 10, "maxBri": 100, "minBpm": 90, "maxBpm": 170, "onBpm": 150, "offBpm": 140, "dwellSec": 5, "noSignal": 2},
 ],
}
sim = {"enabled": False, "bpm": 120}
demo = {"start": None, "hold": 8}
RAMP = 3

def demo_state():
    """Mirror of src/demo.cpp: rest, 1..5, 4..1, rest; each held `hold` s with 3 s ramps."""
    if demo["start"] is None: return None
    pct = cfg["hr"]["pct"]; mx = cfg["hr"]["max"]
    mid = [pct[0] * 0.85 * mx / 100] + [((pct[z - 1] + (pct[z] if z < 5 else 100)) / 2) * mx / 100 for z in range(1, 6)]
    order = [0, 1, 2, 3, 4, 5, 4, 3, 2, 1, 0]
    n, hold = len(order), demo["hold"]
    total = n * hold + (n - 1) * RAMP
    t = time.time() - demo["start"]
    if t >= total: demo["start"] = None; return None
    i, r = int(t // (hold + RAMP)), t % (hold + RAMP)
    if i >= n - 1: return round(mid[order[-1]]), n - 1, int(t), total, n
    if r < hold: return round(mid[order[i]]), i, int(t), total, n
    f = (r - hold) / RAMP
    return round(mid[order[i]] + f * (mid[order[i + 1]] - mid[order[i]])), i + 1, int(t), total, n
lights = [{"id": "s1", "name": "Gradient lightstrip", "archetype": "hue_lightstrip", "gradient": True, "color": True, "dimming": True, "points": 5},
          {"id": "p1", "name": "Smart plug", "archetype": "plug", "gradient": False, "color": False, "dimming": False, "points": 0},
          {"id": "l1", "name": "Desk lamp", "archetype": "table_shade", "gradient": False, "color": False, "dimming": True, "points": 0},
          {"id": "l2", "name": "Hallway colour bulb", "archetype": "classic_bulb", "gradient": False, "color": True, "dimming": True, "points": 0}]

def zone(b):
    th = [round(p * cfg["hr"]["max"] / 100) for p in cfg["hr"]["pct"]]
    return sum(b >= t for t in th)

class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def send(self, obj, ctype="application/json", code=200):
        b = obj.encode() if isinstance(obj, str) else json.dumps(obj).encode()
        self.send_response(code); self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(b))); self.end_headers(); self.wfile.write(b)
    def body(self):
        n = int(self.headers.get("Content-Length", 0)); return json.loads(self.rfile.read(n) or b"{}")
    def do_GET(self):
        p = self.path
        if p == "/": self.send(HTML, "text/html")
        elif p == "/api/status":
            ds = demo_state()
            bpm = ds[0] if ds else sim["bpm"] if sim["enabled"] else int(128 + 25 * __import__("math").sin(time.time() / 6) + random.randint(-2, 2))
            self.send({"bpm": bpm, "signal": True, "zone": zone(bpm), "outOn": [-1, -1, int(bpm >= 150)], "sim": sim["enabled"],
                       "demo": {"on": bool(ds), "step": ds[1] if ds else 0, "steps": ds[4] if ds else 0, "elapsed": ds[2] if ds else 0, "total": ds[3] if ds else 0},
                       "bleConnected": True, "watch": "fenix 8 Pro", "fw": "2026-12-23 09:00:00", "version": VERSION, "git": "mock", "wifi": True, "ip": "192.168.1.77", "ap": False,
                       "hueConfigured": True, "hueIp": "192.168.1.50", "hueOk": True, "hueError": ""})
        elif p == "/api/config": self.send(cfg)
        elif p == "/api/devices": self.send([{"name": "fenix 8 Pro", "addr": "c4:11:22:33:44:55", "rssi": -52},
                                              {"name": "HRM-Dual 034512", "addr": "d8:aa:bb:cc:dd:ee", "rssi": -78}])
        elif p == "/api/hue/lights": self.send(lights)
        elif p == "/api/hue/discover": self.send({"ok": True, "ip": "192.168.1.50"})
        else: self.send("not found", "text/plain", 404)
    def do_POST(self):
        b = self.body()
        if self.path == "/api/sim": sim.update(enabled=b.get("enabled", False), bpm=b.get("bpm", 120)); self.send({"ok": True, "message": "OK"})
        elif self.path == "/api/reboot": self.send({"ok": True, "message": "Rebooting"})
        elif self.path == "/api/demo":
            demo.update(start=None if b.get("action") == "stop" else time.time(), hold=b.get("hold", 8)); self.send({"ok": True, "message": "OK"})
        elif self.path == "/api/config": cfg.update({k: v for k, v in b.items() if k in cfg}); self.send({"ok": True, "message": "Saved."})
        else: self.send({"ok": True, "message": "Mock: " + self.path})

ThreadingHTTPServer(("127.0.0.1", PORT), H).serve_forever()
