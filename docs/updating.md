# Updating the firmware without a cable

Once the first firmware is on the board (by USB, see [hardware.md](hardware.md)), later updates can be sent over Wi-Fi.
Only the **application** is updated this way. The bootloader and the saved settings are not touched.

## From the web page

1. Get the application image: download `…-app.bin` from the [release page](https://github.com/ChrispyGee/hr-hue/releases)
   (use the file for your board, and only the N16R8 one is tested), or build it with `pio run -e esp32-s3-n16r8`.
2. Open the board's web page, scroll to **Firmware**, choose `.pio/build/esp32-s3-n16r8/firmware.bin`
   (or `dist/hr-hue-esp32s3-app.bin`), and press **Upload & reboot**.
3. The page reloads after about 20 seconds. The Firmware card shows the version, commit and build time of the running image, and the version also appears beside the page title.

Use the application image, not `hr-hue-esp32s3-factory.bin`. The factory image includes the bootloader and is only for
USB flashing. The board rejects it with an error message and keeps running.

## From PlatformIO

```sh
PLATFORMIO_UPLOAD_FLAGS="--auth=<ui password>" pio run -e ota -t upload --upload-port <board ip>
```

Leave out the `--auth` part if you have not set a UI password. The `ota` environment uses `hr-hue.local` as the default
address. That depends on mDNS working between your computer and the board, so passing the IP address is more reliable.
The board connects back to your computer during the transfer, so a firewall on the computer must allow incoming
connections from the board.

## From the command line

```sh
curl -F "firmware=@dist/hr-hue-esp32s3-app.bin" http://<board ip>/api/update
# with a UI password:
curl -u admin:<password> -F "firmware=@dist/hr-hue-esp32s3-app.bin" http://<board ip>/api/update
```

## Security

The update endpoint and the PlatformIO upload use the same password as the web page (user `admin`). With no password
set, anyone on your network can replace the firmware. Set a password under **Wi-Fi & access** if the network is shared.

## What can go wrong

- **No automatic rollback.** If you upload a build that crashes at start, the board will not recover over Wi-Fi. Connect
  the USB cable and flash again.
- **Bluetooth pauses during an update.** The board stops scanning and drops the watch connection while the file
  uploads, because scanning and a large upload compete for the radio. The watch may need its broadcast toggled off and on
  again after the board reboots.
- **Uploads that fail part-way.** The running firmware keeps working. Try again.
- **The bootloader is not updated.** Boards with the XMC flash chip described in [hardware.md](hardware.md) keep their
  patched bootloader.
