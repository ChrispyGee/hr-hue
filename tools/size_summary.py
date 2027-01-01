#!/usr/bin/env python3
"""Print the size of each built firmware.bin against its OTA application slot (Markdown).

Run after `pio run`. The slot sizes come from the partition tables the environments use.
"""
import os
import sys

# environment -> size of one application slot in bytes (app0 in default_16MB.csv / default_8MB.csv)
SLOTS = {
    "esp32-s3-n16r8": 0x640000,
    "esp32-s3-8mb": 0x330000,
}
WARN_PERCENT = 85


def main() -> int:
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".pio", "build")
    print("| Environment | Firmware | Slot | Used |")
    print("|---|---|---|---|")
    missing = 0
    for env, slot in SLOTS.items():
        path = os.path.join(root, env, "firmware.bin")
        if not os.path.exists(path):
            missing += 1
            continue
        size = os.path.getsize(path)
        pct = size * 100 / slot
        print(f"| {env} | {size:,} B | {slot:,} B | {pct:.0f}% |")
        if pct >= WARN_PERCENT:
            print(f"::warning::{env} firmware uses {pct:.0f}% of its OTA slot", file=sys.stderr)
    return 1 if missing == len(SLOTS) else 0


if __name__ == "__main__":
    sys.exit(main())
