# Testing and acceptance scope

The shipped payload is the owner-accepted v0.7.1-alpha binary, unchanged. Owner
acceptance covers 12/12 new functional checks, Bluetooth indicators, brightness
controls and four explicit saves followed by full-power-off restoration of
Developer, Office, Code Pro and Night Focus. macOS-specific shortcuts were not
verified on macOS. One earlier save refusal did not reproduce after reflashing.

Earlier automated USB/RGB and host sanitizer regressions supported the integrated
corrections. RGB readback verifies a software buffer; it does not measure LED
electrical signals. No additional hardware test, firmware rebuild or extended
qualification was performed for beta packaging. Testing is limited to one board.

`python3 tests/public/run_tests.py` runs the selected host-only C sanitizer and
Python scheme tests. It opens no USB device and never programs physical Flash.
It requires GCC with AddressSanitizer and UndefinedBehaviorSanitizer on Linux.
Publication checks also compare every retained accepted build dependency hash,
verify public history scope and validate release-file SHA256 values.

Do not report a host API write as proof of a device update, a file hash as a
Flash readout, or modeled COW recovery as brownout/endurance qualification.
