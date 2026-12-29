# Configuration

Everything is set in the web UI and stored as JSON in `/config.json` on the board
(LittleFS). The same structure is used by the HTTP API ([api.md](api.md)).

## Heart-rate zones

| Setting | Meaning |
|---|---|
| Max HR | Your maximum heart rate in bpm. |
| Zone lower bounds | Percent of max HR where zones 1-5 begin (default 50, 60, 70, 80, 90). Below zone 1 is *rest*. These are **percentages, not bpm**: the page shows the bpm each one works out to, and the firmware keeps them between 10 and 100 and never below the previous zone. |
| Step-down margin | Heart rate must fall this many bpm below a boundary before dropping a zone. |
| Hold before change | A new zone must persist this long before lights change. `0` = immediate. |
| Signal timeout | No reading for this long counts as "no signal". |

## Zone colours and patterns

Each zone (rest, 1-5) and the *No signal* state has a brightness (0-100, 0 = off), 1-5 colours, and a pattern.
Patterns apply to gradient strips only:

| Pattern | Result |
|---|---|
| Gradient | Colours blended smoothly along the strip. |
| Solid | The first colour everywhere. |
| Bands | Colours as equal blocks (edges blend over one segment). |
| Mirror | Gradient symmetric about the centre. |
| Reverse | Gradient running the other way. |
| Level bar | Lit up to your progress through the zone, the rest dimmed. Fills as heart rate rises. |

## Lights

Up to six lights. Each has one behaviour:

| Behaviour | For | Options |
|---|---|---|
| Gradient strip | Gradient lightstrips | Points sent (2-5). Colours and pattern come from the zone. |
| Single colour | Any colour bulb | Which palette colour to use: first, middle or last. Brightness comes from the zone. |
| Brightness only | Dimmable bulbs | Brightness set by the zone, or following heart rate between min/max bpm and min/max brightness. |
| On / off | Plugs or any light | On at >= bpm, off at <= bpm (a gap prevents flapping), hold time, and what to do on signal loss (leave, on, off). |

*No signal* uses the No-signal palette for colour modes; on/off lights follow their own setting.

**Lights that are off are left alone.** Gradient, colour and brightness modes only change a light while it is already
on. The board reads each light's state from the bridge every few seconds and never sends a switch-on command for them.
If you switch one on, it picks up the current zone within a few seconds. A zone with brightness 0 switches the light off
if it is on, and nothing switches it back on afterwards. Only *On / off* lights are switched on by the board, since that
is their job. The **Test** buttons follow the same rule, so a strip that is off will not light up for a test.

## Demo sweep

**Run demo** (under *Test*) plays a scripted heart rate through the real zone and on/off logic: rest, zones 1 to 5, then
back down through 4, 3, 2 and 1 to rest. Each step sits in the middle of its zone and is held long enough for your
*Hold before change* timers to commit, with a short ramp between steps. The sweep uses the **max HR, zone bounds,
hold and on/off thresholds you have set**, so it shows exactly what a workout would do, including the plug switching
on and off at its own thresholds. Choose *Quick*, *Normal* or *Slow*; the hold is raised if your timers need more.
A progress bar shows the step, and **Stop demo** ends it early. Pressing a Test button also stops it. When it
finishes (or is stopped) the board returns to the real heart rate, or the no-signal behaviour if there is none.
The demo overrides the watch and *Simulate heart rate* while it runs. Lights that are off stay off.

## Status LED

The board's RGB LED shows what it is doing, so you can see it without opening the web page:

| LED | Meaning |
| --- | --- |
| Red | No Wi-Fi |
| Pulsing amber | Wi-Fi up, searching for the Hue bridge (not paired, or not answering) |
| Solid amber | Bridge connected, no heart-rate source |
| Pulsing blue | Heart-rate source connected, searching for the bridge |
| Blue | Heart-rate source and bridge connected |

When blue (both connected) the LED also shows your zone. The pattern is the same length for every zone and repeats every
3 seconds: **rest is solid blue**, and zone *N* adds *N* quick off-flashes at the start of each 3 seconds (zone 1 one flash,
zone 2 two, up to five for zone 5), then stays solid. A connected source with no heart-rate data yet is shown like rest.
The demo sweep and *Simulate heart rate* show their zones the same way. Pulsing is a slow fade over two seconds.

Set the brightness under *Wi-Fi & access* → *Status LED*: Off, Dim, Normal (default) or Bright. *Off* also silences the red
LED. The setting is `led.level` (0 to 3) in the config.

## Hue transition

Colour transition time in milliseconds sent with each command (0-10000). Default 1000.

## Watch selection

Pick the watch or strap from the scan list, or enter a name fragment (for example `fenix`, `H10` or `TICKR`). With neither
set the first heart-rate device seen is used, which may be a neighbour's strap. Any BLE device offering the standard
Heart Rate Service is listed, not only watches.

## Config file reference

```json
{
  "wifi": {"ssid": "", "pass": ""},
  "ui": {"password": ""},
  "hue": {"ip": "192.168.1.50", "key": "<app key>", "transitionMs": 1000},
  "watch": {"addr": "", "name": "fenix"},
  "led": {"level": 2},
  "hr": {"max": 190, "pct": [50, 60, 70, 80, 90], "hyst": 3, "dwellSec": 4, "timeoutSec": 10},
  "zones": [{"bri": 30, "pattern": "gradient", "colors": ["#2030ff"]}],
  "noSignal": {"bri": 15, "pattern": "solid", "colors": ["#9020ff"]},
  "outputs": [
    {"id": "<light id>", "name": "Strip", "mode": "gradient", "points": 5},
    {"id": "<light id>", "name": "Lamp", "mode": "brightness", "briFollow": 1,
     "minBpm": 90, "maxBpm": 170, "minBri": 10, "maxBri": 100},
    {"id": "<light id>", "name": "Plug", "mode": "onoff",
     "onBpm": 150, "offBpm": 140, "dwellSec": 5, "noSignal": 2}
  ]
}
```

`zones` has six entries (rest, then zones 1-5). `mode` is `gradient`, `colour`, `brightness` or `onoff`.
`noSignal` on an on/off light: 0 leave as is, 1 on, 2 off.
