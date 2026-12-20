<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
<!-- Copyright 2026 Artem Oktyabrev -->
# Beta.2 Stage A: production security

> Historical record of the beta.2 work. The staged make flags and test
> runners named below were removed in beta.3; see [BUILD](../BUILD.md) and
> [TESTING](../TESTING.md) for the current commands.


This candidate separates the functional RGB firmware from optional Bluetooth
Feature diagnostics. It does not change transport/recovery policy, RGB, keymaps,
OpenRGB, USB identities, profile format, write algorithms or write admission.
The accepted beta.1 image and tag remain unchanged. Stage A subsequently passed
owner acceptance 7/7; its original accepted artifacts are retained.

`FUNCTIONAL_RGB_RAM` now permits `K8_BLUETOOTH_DEBUG=no`. Other diagnostic
stages retain their existing debug requirement. The existing descriptor and EP0
compile guards exclude the Bluetooth Feature interface and its last keyboard
report buffers. Debug event/frame/capture callbacks become stateless no-ops.
Runtime scan metrics, stack probes, stack reservations and profile interlocks
remain active. `K8_BT_DIAGNOSTICS_V2` alone does not enable the USB interface.
Do not define `K8_BLUETOOTH_DEBUG=0` in C: the guards test macro presence.

## Production command

Use the pinned dependencies and toolchain in [BUILD.md](../BUILD.md), then:

```bash
source .venv/bin/activate
make keychron/k8/rgb/ansi:custom OPENRGB_ENABLE=yes VIA_ENABLE=no \
  K8_BLUETOOTH_ENABLE=yes K8_BLUETOOTH_STAGE=FUNCTIONAL_RGB_RAM \
  K8_BLUETOOTH_DEBUG=no K8_BT_BOOT_RGB=static K8_FACTORY_KEYS_ENABLE=yes \
  K8_STATUS_POWER_ENABLE=yes K8_PROFILE_STORAGE_ENABLE=yes OPT=s \
  BUILD_DIR=.build/beta2-stage-a/production -j4
```

For a separate diagnostic build, use `K8_BLUETOOTH_DEBUG=yes` and
`BUILD_DIR=.build/beta2-stage-a/diagnostic`. That image deliberately retains
sensitive Feature diagnostics and must not be confused with production.
OpenRGB RAW HID remains available in both images. The Bluetooth diagnostic
monitor cannot read Feature telemetry from production, by design.

## Automated validation

`python3 tests/k8_bluetooth/run_production_security.py` exercises the real
callbacks with four debug-disabled flag combinations and the existing diagnostic
wire regression under ASan/UBSan. Both ARM configurations must also build.

```bash
python3 util/check_k8_production.py --elf CANDIDATE.elf --bin CANDIDATE.bin \
  --baseline-elf ORIGINAL_BETA1.elf
```

Add `--diagnostic` for the diagnostic image. The checker rejects sensitive
symbols/Feature descriptors in production, verifies the unchanged OpenRGB
Input/Output reports, endpoints, USB identity, stacks, Flash layout/guards,
qualified PG admission and BIN/ELF payload correspondence.

This adapts the ELF-symbol release gate already used by
[goyamamoto/KeychronK8-QMK](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/keyboards/keychron/k8/release/build_all.sh#L21-L32).
The implementation here also checks descriptors and this fork's memory map;
it does not import the other project's transport or build matrix.

## Recorded owner acceptance

1. Verify the candidate checksum; retain the original beta.1 rollback image.
   A full flash may remove saved profiles; no profile-preserving updater is provided.
2. Check Cable typing, OpenRGB detection, per-key Direct colors and Fn brightness.
3. Confirm Bluetooth typing on an already paired slot and return to Cable.
4. Check loading an existing profile and one explicit Cable save with all keys released.
5. Confirm the optional Bluetooth Feature monitor reports the interface unavailable
   on production. Run it only with OpenRGB closed to avoid host-tool contention.

The checklist records the accepted Stage A scope; it is not a request to repeat
qualification during build/documentation work. Builds and descriptor checks are
software evidence, not hardware acceptance. Timing changes from removing debug
callbacks still require this short check. Previously documented recovery-policy
limitations and Flash brownout/endurance limits remain. Stage B is not included.
