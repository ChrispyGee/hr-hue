# HTTP API

The web UI uses this JSON API on port 80. If a UI password is set, every endpoint requires
HTTP Basic auth with user `admin`. Secrets (Wi-Fi password, UI password, Hue app key) are never
returned; the config endpoint reports `passSet` / `keySet` booleans instead, and empty secret fields
in a POST keep the stored value.

| Method | Path | Body | Returns |
|---|---|---|---|
| GET | `/` | | The web UI |
| GET | `/api/status` | | Live state: `bpm`, `signal`, `zone`, `outOn[]`, `sim`, `bleConnected`, `watch`, `wifi`, `ip`, `ap`, `hueConfigured`, `hueIp`, `hueOk`, `hueError` (the board checks the bridge about every 10 s, so `hueOk` is true only while it answers), `thresholds[]`, `version` (from the `VERSION` file), `git` (short commit, `-dirty` if built with uncommitted changes), `fw` (build time), `demo` (`on`, `step`, `steps`, `elapsed`, `total`; seconds) |
| GET | `/api/config` | | Current config (see [configuration.md](configuration.md)) |
| POST | `/api/config` | Config JSON (partial is fine) | `{ok, message}`; saves and applies immediately |
| GET | `/api/devices` | | Heart-rate devices seen by the last scan: `[{name, addr, rssi}]` |
| POST | `/api/rescan` | | Disconnects and rescans |
| GET | `/api/hue/discover` | | `{ok, ip}` via mDNS (same network segment only), or `{ok:false, message}` |
| POST | `/api/hue/pair` | `{ip}` | Pairs (press the bridge link button first); saves the app key |
| GET | `/api/hue/lights` | | `[{id, name, archetype, gradient, color, dimming, points}]` |
| POST | `/api/test` | `{zone, plug, seconds}` | Overrides the lights for a while (`seconds` is clamped to 1–300). `zone`: 0-5, -1 = no-signal palette, -2 = none. `plug`: 1 on, 0 off, -1 = none (applies to on/off lights). Colour, gradient and brightness lights are only changed if they are already on |
| POST | `/api/demo` | `{action, hold}` | Demo sweep. `action`: `start` (default) or `stop`. `hold`: seconds to hold each step (3-60, raised if needed so every hold-before-change timer can finish). Climbs rest, zone 1 to 5, then back down to rest through the normal zone and on/off logic. A manual test stops it. Progress is in `/api/status` under `demo` |
| POST | `/api/sim` | `{enabled, bpm}` | Simulated heart rate |
| POST | `/api/reboot` | | Restarts the board |
| POST | `/api/update` | multipart file `firmware` | Writes an application image (`firmware.bin`) and reboots. Rejects other images. See [updating.md](updating.md) |

## Try it without hardware

```bash
python3 tools/mock_server.py 8080
```

serves the real UI at `http://localhost:8080` with the same API backed by fake data.
