# Security

HR Hue runs on a device on your local network. It serves a web page and a firmware update endpoint over plain HTTP
on port 80. The optional UI password uses HTTP Basic authentication and is not encrypted on the wire, and with no
password set anyone on the network can change the settings or replace the firmware. The README ("Limitations") and
[docs/updating.md](docs/updating.md) say more. Set a password and keep the device off untrusted networks.

## Reporting a vulnerability

Please report problems privately through GitHub's
[private vulnerability reporting](https://github.com/ChrispyGee/hr-hue/security/advisories/new) rather than in a
public issue. Include the firmware version, what you found and how to reproduce it. Please do not include your own
Wi-Fi details, passwords or Hue keys.

This is a hobby project, so there is no fixed response time, but reports are read and fixes are released as a new
version noted in the [changelog](CHANGELOG.md).

Only the latest release is supported.
