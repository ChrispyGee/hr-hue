# Troubleshooting

Most problems show up in the serial log. Connect the board by USB and run `pio device monitor -b 115200`, or read the
port directly (it appears as `/dev/cu.usbmodem*` on a Mac). The log prints Wi-Fi events, every BLE scan with the devices
it saw, and each BLE connection step.

## What do the LEDs mean?

The RGB LED is the status light: red is no Wi-Fi, amber is searching for or connected to the bridge without a heart-rate
source, and blue is a connected heart-rate source (pulsing until the bridge is found, then solid or flashing by zone). The
full table is under [Status LED](configuration.md#status-led). The red power LED only shows the board has power. You can
dim or turn off the status LED under *Wi-Fi & access*.

## The board boot-loops with "XMC flash startup fail"

Your clone has a flash chip the standard bootloader does not recognise. See *Boot loop* in [hardware.md](hardware.md);
`tools/bootloader/build.sh` builds a bootloader that works.

## I cannot flash it

- Use the USB-C port marked UART/COM if there is one. Otherwise the native port works.
- Put the board in download mode: hold **BOOT**, tap **RST**, release **BOOT**. The port name usually changes.
- Close any serial monitor first. It holds the port open.
- After the first flash you can update over Wi-Fi instead ([updating.md](updating.md)).

## I cannot see the HR-Hue-Setup network

- The board only starts it when it cannot join your Wi-Fi within 30 seconds. If it joined, it is on your network instead.
  Find its address in the serial log (`wifi: connected, http://...`) or in your router's client list (name `hr-hue`).
- If your router assigns addresses dynamically the address can change. Reserve one in the router.
- `hr-hue.local` relies on mDNS, which many networks block between Wi-Fi and wired segments.

## The watch is not found

1. On the watch, turn **Broadcast Heart Rate** off and on again, with the watch awake.
2. Press **Rescan** in the web page. The serial log should then list the watch with `[HR]` after its name.
3. If the log shows many other devices but not the watch, the watch is not advertising. Garmin watches stop advertising
   when an old connection is still open, which happens after the board reboots or an update. Toggling the broadcast
   clears it.
4. Only one device can use the watch's broadcast at a time. Disconnect phone apps from it.
5. If `connect failed` or `service 0x180D not found` appears, the log says which step failed.

## Find does not discover the Hue Bridge

Discovery uses mDNS, which does not cross subnets. If the bridge is on a different network segment from the board,
type its IP address into *Bridge IP* and press *Pair*. You can look up the address in the Hue app, your router, or on a
Mac with `dns-sd -B _hue._tcp local.` followed by `dns-sd -L "<name>" _hue._tcp local.`.

## The lights do not change

- **Lights that are off are not touched.** Colour, gradient and brightness modes only update lights that are already
  on ([configuration.md](configuration.md)). Switch the light on first. The same applies to the Test buttons.
- Check the *Hue* pill. `Hue: not paired` means pairing is missing. An error such as `Cannot read light state from
  bridge` means the board cannot reach the bridge.
- The bridge limits light commands, so colours follow zones rather than single heartbeats.

## A firmware update stalls or fails

- The board pauses Bluetooth during an update so the upload gets the radio. If an upload still fails, the running
  firmware keeps working. Try again.
- Use the application image (`firmware.bin`), not the factory image. The board rejects the factory image.
- A build that crashes at start cannot be fixed over Wi-Fi (there is no automatic rollback). Flash by cable.

## Lights stay on the "rest" colour during exercise

Check *Zone lower bounds* under *Zones & colours*. They are percentages of max HR (50, 60, 70, 80, 90 by default),
not bpm. If you typed bpm values such as 100 or 150, zone 1 starts at an impossible heart rate. The page shows the bpm
each bound works out to underneath its box.

## What the status lines mean

The *Heart-rate source* heading shows a status line beside the title, so you can read it with the section collapsed. The bridge status is the *Hue* pill in the bar at the top:

| Line | Meaning |
| --- | --- |
| Heart rate: **✓ Connected to ... · 78 bpm** | Connected and receiving data |
| Heart rate: **Connected ..., no heart-rate data** | Connected, but nothing is arriving: wear the strap, or check the watch's broadcast |
| Heart rate: **Detected ... connecting…** | Seen over Bluetooth and being connected to |
| Heart rate: **Not found** | Devices are visible but none matches the selected address or name |
| Heart rate: **Searching…** | Nothing seen yet. On a Garmin watch, toggle *Broadcast Heart Rate* off and on |
| Hue pill: **Hue OK · ...** | The board checked the bridge in the last 10 s and it answered |
| Hue pill: **Hue ...: error** | The key is saved but the bridge did not answer; the reason follows |
| Hue pill: **Hue: not paired** | No key saved: enter the bridge address and pair |
