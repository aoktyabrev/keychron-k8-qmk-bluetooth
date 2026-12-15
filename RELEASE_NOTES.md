# v1.0.0-beta.1

This is the first public packaging candidate for this project. It combines
QMK, native Bluetooth, OpenRGB per-key control and four persistent RGB profiles
on the supported original K8 RGB ANSI board. Existing Bluetooth K8 work and
upstream corrections are acknowledged in docs/ATTRIBUTION.md.

The firmware is the original accepted v0.7.1-alpha payload, not a rebuilt beta.
SHA256: `28db0a59be77b94a1163c0f3355d81e37f3be5d8603518ac19bfe12efbb511d0`.
Its embedded version can identify the earlier source/build. The public source
line is sanitized and includes an explicit revision/content mapping.

Saving requires Cable/USB; selecting in Bluetooth is temporary. Full flashing
may erase profiles. No measured battery percentage, qualified MCU deep sleep,
brownout/endurance guarantee or support for all K8 revisions is claimed. Static
SRAM headroom is 240 bytes beyond reserved stacks. See docs/KNOWN_LIMITATIONS.md.

Assets contain the BIN, checksums, corresponding source, installation/recovery
and keymap documentation, scheme loader and Windows HIDAPI dependencies with
license notices. No factory image, debug ELF, raw personal log or diagnostic
firmware is included. Run `py -3 verify_package.py` before use.
