<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
<!-- Copyright 2026 Artem Oktyabrev -->
# Beta.2 Stage B: Bluetooth reliability

> Historical record of the beta.2 work. The staged make flags and test
> runners named below were removed in beta.3; see [BUILD](../BUILD.md) and
> [TESTING](../TESTING.md) for the current commands.


Baseline: Stage A commit `2b96e9c1695f82eb914b3593e7af2c7eca6b781f`,
owner hardware acceptance 7/7, original production BIN SHA256
`68a52c72950ea1bd40e0f838679221033b03e748f4478d0256a168620955d982`.
Retain that image unchanged for rollback. Stage B subsequently passed owner
acceptance 6/6. Its original accepted BIN SHA256 is
`9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454`.
No raw RF timing or wire-level measurements are inferred from that acceptance.

## Causal changes

The adapter previously inferred a new transport fault from a change in the sum
of resettable timeout/failure counters. It then changed the observed radio state
to UNKNOWN. SPI could recover while input remained blocked until a new radio
notification. Resetting the counters could trigger the same path without a fault.

`bt_transport_task()` now returns a per-call BUSY/DONE/FAULT result. FAULT includes
the existing timeout; queue removal, abort calls and deadlines are unchanged.
The adapter consumes this result independently of diagnostic reset/wrap and
leaves observed radio state unchanged. No new counter, timer or retry queue is used.

A fresh fault discards stale queued input, quarantines new HID and attempts one
four-frame neutral batch (keyboard, bitmap, consumer, system). Faults during that
batch drain it without refilling it. Repeated radio notifications during an
existing quarantine also retain its current release barrier. Physical keys must
be released before fresh reports are admitted. Failed/stale key-down reports
are not replayed. A later explicit key action can attempt transmission again.

Each new Bluetooth route receives one neutral batch, including when no radio
notification arrives. Startup quarantine persists until startup commands drain.
A release-started flag prevents repeated notifications from refilling that batch.
One byte
tracks failed slot/OS control commands separately: only subsequent successful
local completion of the corresponding command clears its bit. A radio event
alone cannot erase control uncertainty. There is no automatic control retry.
A fresh explicit slot selection can resolve a failed slot command; a new OS
selection or Cable/BT startup can resolve a failed OS command. Local completion
is not a Cypress wire-level acknowledgement.

## HID admission and existing implementations

| Observed state | Functional HID after local barriers |
|---|---|
| CONNECTED | Allowed |
| PAIRING | Allowed, including pairing PIN input |
| DISCONNECTED | Allowed for a fresh transmission attempt |
| UNKNOWN | Blocked, preserving startup/slot-selection admission |
| FAILURE | Blocked; the interpretation of event `B6 51 79` is unresolved |

Every allowed case still requires Bluetooth routing, completed startup admission,
no route switch, no quarantine and no failed slot/OS command. Queue capacity six,
100 ms TX deadline, keys-up barriers and the existing 500 ms route-switch deadline
are retained. The latter is a fail-open local deadline, not proof of remote release.

The DISCONNECTED policy adapts an existing approach, not a new wake protocol:

- [Goya ITON send and bounded prior-transfer wait](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/drivers/bluetooth/iton_bt.c#L259-L280)
  and [keyboard send](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/drivers/bluetooth/iton_bt.c#L318-L330)
  attempt HID without a connected-only gate.
- Its [explicit Cable/BT routing](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/keyboards/keychron/k8/rgb/rgb.c#L230-L235)
  selects that transport. This project's stricter startup/slot barriers remain.
- Previously saved factory instruction fixtures show the HID service at `0x407E`
  generating keyboard reports while the connected-like flag is zero; timeout
  service `0x4884` restores local transport idle. Those isolated instruction
  fixtures do not emulate Cypress RF behavior. Proprietary binaries, instructions
  and raw traces are not included here.

The existing asynchronous SPI implementation is retained. No Goya driver code is
copied, no speculative wake/reset command is sent, and third-party notices remain.

## Software validation and build

```bash
python3 tests/k8_bluetooth/run_reliability.py \
  --baseline 2b96e9c1695f82eb914b3593e7af2c7eca6b781f
python3 tests/k8_bluetooth/run_production_security.py
```

The first runner covers fourteen focused real-adapter/transport cases under
ASan/UBSan, existing core and real-SPI/factory adapter regressions, and four
expected failures on Stage A (fault, timeout, DISCONNECTED, diagnostic reset).
Hardware mocks supply completion/timeout outcomes; they do not prove RF behavior.

Use the [Stage A production flags](BETA2_STAGE_A.md), keeping
`K8_BLUETOOTH_DEBUG=no` and changing the output directory to
`BUILD_DIR=.build/beta2-stage-b/production`. The existing release validator checks
security exclusion, OpenRGB descriptors, Flash layout, PG guards, BIN/ELF payloads
and unchanged MSP/PSP reservations. No Flash, storage, RGB, USB, mapping, battery
indication or deep-sleep implementation changes are included.

## Recorded owner acceptance and limits

The following checklist records the owner-accepted scope, not a new test request.
Verify package checksums and retain Stage A rollback. Full flashing may erase
profiles; no qualified profile-preserving updater is supplied.

1. Cable: type text and check OpenRGB Direct/brightness briefly.
2. Bluetooth: type normally and use/release Ctrl and Shift combinations.
3. Disable/re-enable Bluetooth on the computer without restarting the keyboard.
   Press/release a key, then type again. Record whether a manual slot selection
   was needed and whether the first key reached the host.
4. If practical, resume a sleeping host externally, then repeat typing. Record
   keyboard-driven host wake separately; this candidate does not promise it.
5. Switch between already paired slots and back. Check key/modifier release and
   that fresh input reaches the intended host after switching.
6. Switch Cable/BT with a held modifier, release it, then type in the new route.

Stop on stuck modifiers, wrong-host input, unexpected reset or USB/RGB regression.
No GPIO manipulation, forced bus fault or repeated long qualification is requested.
Production has no Bluetooth Feature telemetry. A host disconnect does not prove
that an SPI timeout was induced; the latter cases are software-model evidence.

Unknowns: Cypress autonomous reconnection/wake timing, physical delivery of neutral
frames, behavior when all neutral attempts fail, and actual field fault frequency.
A fresh report after recovery can release modifiers, but cannot guarantee delivery
to an unavailable host. Failed critical control commands intentionally remain
blocked until a corresponding successful explicit command; no hidden retry is
provided. Existing Flash brownout/endurance and event `79` limitations remain.
Stage C is not included.
