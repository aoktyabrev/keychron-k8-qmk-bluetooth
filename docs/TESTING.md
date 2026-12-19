# Testing and acceptance scope

## Accepted payloads

Beta.1 contains the unchanged owner-accepted v0.7.1-alpha image: 12/12 functional
checks, corrected indicators/brightness controls and four explicit profile saves
followed by full-power-off restoration. An earlier save refusal did not reproduce
following reflashing; its cause remains unknown.

The intended beta.2 payload is the original Stage B BIN, SHA256
`9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454`.
The owner reported Stage A 7/7 and Stage B 6/6 PASS. These are functional owner
checks on one device, not instrumental RF/brownout/endurance measurements.
Stage C adds build/documentation validation and requests no further hardware tests.

## Automated checks

After setting up [BUILD.md](BUILD.md):

```bash
python tests/k8_bluetooth/run_reliability.py
python tests/k8_bluetooth/run_production_security.py
python tests/public/run_tests.py
python util/build_k8_production.py
```

These are the same entry points used by CI. Host C tests require GCC with
ASan/UBSan on Linux. They do not open a USB device or write physical Flash.
The recovery runner covers fourteen targeted adapter/transport cases plus
existing codec/queue/state and actual-SPI/factory adapter regressions. Its
optional `--baseline 2b96e9c1695f82eb914b3593e7af2c7eca6b781f` reproduces four
expected Stage A failures; normal CI need not repeat that historical comparison.
Security tests retain both disabled callbacks and optional diagnostic wire coverage.
The public runner covers selected storage/scheme regressions.

The build wrapper independently validates the ELF/BIN, public USB ABI, absence of
sensitive diagnostic symbols, PG admission, layout, stack reservations and SRAM
budget. It writes fresh artifacts and checksums without replacing accepted images.
A build of a new commit is not automatically hardware accepted or a release payload.

The CI workflow has been syntax/configuration-checked locally with actionlint.
Only a real remote GitHub Actions run establishes CI success; none is claimed
by local validation. The workflow does not publish a release or create tags.

## Evidence limits

RGB readback checks the software colour buffer, not physical PWM waveforms.
Scripted SPI completions/faults are not a Cypress RF model. A host API write is
not proof of a device update, a file hash is not a Flash readout, and COW model
recovery is not hardware brownout/endurance qualification. macOS-specific
shortcuts remain untested on the target OS; see [limitations](KNOWN_LIMITATIONS.md).
