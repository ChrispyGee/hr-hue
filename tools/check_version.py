#!/usr/bin/env python3
"""Check that VERSION is a semantic version and that CHANGELOG.md's newest release matches it."""
import re, sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
version = (root / "VERSION").read_text().strip()
errors = []
if not re.fullmatch(r"\d+\.\d+\.\d+", version):
    errors.append(f"VERSION '{version}' is not MAJOR.MINOR.PATCH")
log = (root / "CHANGELOG.md").read_text()
heads = re.findall(r"^## \[(\d+\.\d+\.\d+)\] - (\d{4}-\d{2}-\d{2})\s*$", log, re.M)
if "## [Unreleased]" not in log:
    errors.append("CHANGELOG.md has no [Unreleased] section")
if not heads:
    errors.append("CHANGELOG.md has no release headings like '## [0.3.0] - 2026-12-23'")
elif heads[0][0] != version:
    errors.append(f"VERSION is {version} but the newest CHANGELOG release is {heads[0][0]}")
vs = [tuple(map(int, h[0].split("."))) for h in heads]
if vs != sorted(vs, reverse=True):
    errors.append("CHANGELOG releases are not in descending order")
if f"[{version}]:" not in log:
    errors.append(f"CHANGELOG.md has no link reference for [{version}]")
if errors:
    print("\n".join("version check: " + e for e in errors))
    sys.exit(1)
print(f"version check: ok ({version})")
