#!/usr/bin/env python3
"""Serves the real UI from src/index_html.h with a mocked device API, for previewing in a browser."""
import json, re, sys, time, random
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

HTML = re.search(r'R"HTML\((.*)\)HTML"', (Path(__file__).parent.parent / "src/index_html.h").read_text(), re.S).group(1)
PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8080

def pal(bri, *c, pat="gradient"): return {"bri": bri, "colors": list(c), "pattern": pat}
cfg = {
 "wifi": {"ssid": "HomeWiFi", "passSet": True}, "ui": {"passSet": False},
 "hue": {"ip": "192.168.1.50", "keySet": True, "transitionMs": 1000},
 "watch": {"addr": "", "name": "fenix"},
 "hr": {"source": "auto", "max": 190, "pct": [50, 60, 70, 80, 90], "hyst": 3, "dwellSec": 4, "timeoutSec": 10},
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
net = {"bpm": 0, "t": 0.0}  # last reading pushed to /api/hr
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
            fresh = time.time() - net["t"] < 5
            bpm = sim["bpm"] if sim["enabled"] else net["bpm"] if fresh else int(128 + 25 * __import__("math").sin(time.time() / 6) + random.randint(-2, 2))
            self.send({"bpm": bpm, "signal": True, "zone": zone(bpm), "outOn": [-1, -1, int(bpm >= 150)], "sim": sim["enabled"],
                       "bleConnected": not fresh, "source": "network" if fresh else "ble", "watch": "fenix 8 Pro", "wifi": True, "ip": "192.168.1.77", "ap": False,
                       "hueConfigured": True, "hueOk": True, "hueError": ""})
        elif p == "/api/config": self.send(cfg)
        elif p == "/api/devices": self.send([{"name": "fenix 8 Pro", "addr": "c4:11:22:33:44:55", "rssi": -52},
                                              {"name": "HRM-Dual 034512", "addr": "d8:aa:bb:cc:dd:ee", "rssi": -78}])
        elif p == "/api/hue/lights": self.send(lights)
        elif p == "/api/hue/discover": self.send({"ok": True, "ip": "192.168.1.50"})
        else: self.send("not found", "text/plain", 404)
    def do_POST(self):
        b = self.body()
        if self.path == "/api/sim": sim.update(enabled=b.get("enabled", False), bpm=b.get("bpm", 120)); self.send({"ok": True, "message": "OK"})
        elif self.path == "/api/hr":
            bpm = b.get("bpm", 0)
            if not 30 <= bpm <= 250: return self.send({"ok": False, "message": "bpm out of range (30-250)"}, code=400)
            net.update(bpm=bpm, t=time.time()); self.send({"ok": True, "message": "OK"})
        elif self.path == "/api/config": cfg.update({k: v for k, v in b.items() if k in cfg}); self.send({"ok": True, "message": "Saved."})
        else: self.send({"ok": True, "message": "Mock: " + self.path})

ThreadingHTTPServer(("127.0.0.1", PORT), H).serve_forever()
