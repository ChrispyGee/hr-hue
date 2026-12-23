# Releasing

The project uses [Semantic Versioning](https://semver.org/) and keeps a [changelog](../CHANGELOG.md) in the
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) format.

## Where the version lives

- `VERSION` holds the current version (`MAJOR.MINOR.PATCH`). It is the only place to edit it.
- Each build embeds it, with the git commit and the build time. The page shows `v0.3.0` beside the title and the full
  line in the *Firmware* card, for example `version 0.3.0 (0e90564) · built 2026-12-23 09:00:00`. `/api/status` reports
  `version`, `git` and `fw` (see [api.md](api.md)). A commit ending in `-dirty` means the build had uncommitted changes.
- `tools/check_version.py` (run in CI) checks that `VERSION` is valid and matches the newest release in the changelog.

## What the numbers mean

While the major version is 0, the project is still settling:

| Bump | When |
| --- | --- |
| Patch (0.3.1) | Bug fixes and documentation that change nothing users rely on |
| Minor (0.4.0) | New features, and changes to the stored settings or HTTP API |
| Major (1.0.0) | When the settings format and HTTP API are considered stable |

From 1.0.0, breaking changes to the settings or the API need a major version, and the changelog says how to migrate.

## Day to day

Add a line under `## [Unreleased]` in `CHANGELOG.md` with every change a user would notice, grouped under *Added*,
*Changed*, *Deprecated*, *Removed*, *Fixed* or *Security*.

## Making a release

1. Choose the new version number from the table above.
2. In `CHANGELOG.md`, rename `## [Unreleased]` to `## [X.Y.Z] - YYYY-MM-DD`, add a fresh empty `## [Unreleased]` above it, and
   update the link references at the bottom.
3. Put the same number in `VERSION`.
4. Run the checks: `pio test -e native`, `node tools/test_ui_patterns.js`, `python3 tools/check_version.py`, and build with
   `pio run -e esp32-s3-n16r8`.
5. Commit (for example `Release 0.4.0`), then tag and push:

   ```bash
   git tag -a v0.4.0 -m "Release 0.4.0"
   git push origin main v0.4.0
   ```

6. Optionally create a GitHub release for the tag and attach the application image
   (`.pio/build/esp32-s3-n16r8/firmware.bin`, which can be uploaded with the Firmware card) and, for first flashes,
   `dist/hr-hue-esp32s3-factory.bin`. Copy the changelog section into the release notes.

## Updating a board

Use the *Firmware* card, `curl` or `pio run -e ota -t upload` ([updating.md](updating.md)). Check the version in the
card afterwards. Boards do not roll back automatically, so keep the previous `firmware.bin` of any release you may want to
return to.
