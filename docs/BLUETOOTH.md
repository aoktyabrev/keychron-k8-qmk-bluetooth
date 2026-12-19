# Bluetooth operation

Select Bluetooth with the physical switch. Fn+1/2/3 selects a stored host;
hold the chosen combination for approximately three seconds to request pairing.
Pair from the computer's normal Bluetooth settings. The original Cypress module
retains its own bonds; this firmware does not replace or reprogram that module.

Only the chosen number key is overlaid in blue: 500 ms transitions while
connecting and 125 ms while pairing. Connection completion restores the previous
colour. Changing slots or returning to Cable removes the previous indication.
User Direct colours are not overwritten by these temporary overlays.

Fn+B requests the confirmed battery status exchange. Red, blue and green use
the module's status classes (raw codes 1, 2 and 4); these are **not validated
percentages**. No calibrated meter, charging-current measurement or deep MCU
sleep is claimed. Idle blanking affects RGB while scanning/SPI remain active.

Profiles can be read on battery. Saving and persistent profile selection require
Cable/USB; a Bluetooth profile selection is temporary. Return to Cable for
OpenRGB, which communicates over USB RAW HID.

The decoder's `B6 51 79` failure-like name is not a confirmed RF error meaning:
an existing ITON implementation labels the event as entering connection. This
release preserves accepted behavior and treats that semantic difference as open.

## Recovery in beta.2

After a local TX error/timeout, the adapter preserves the observed radio state,
discards stale queued input and attempts one finite neutral batch. Release all
keys before sending fresh input. A new CONNECTED notification is not required
to recover ordinary HID when the other local barriers permit it.

DISCONNECTED permits fresh attempts after those barriers; it is not a promise
that Cypress reconnects or wakes every host. UNKNOWN still guards slot/startup
admission, and the unresolved FAILURE event remains blocked. A failed slot/OS
control command stays blocked until the corresponding command completes
successfully; no automatic pairing/control replay is introduced.

Owner acceptance of Stage B was 6/6. Local fault-injection tests support the
adapter behavior, not RF timing, first-key delivery or wire-level release ACKs.
See [Stage B evidence](BETA2_STAGE_B.md) and [limitations](KNOWN_LIMITATIONS.md).

Production has no Bluetooth Feature monitor interface. Use intentional separate
diagnostic builds only when needed; see [BUILD.md](BUILD.md).
