# Bluetooth operation

Select Bluetooth with the physical switch. Fn+1/2/3 selects a stored host;
hold the chosen combination for about three seconds to request pairing, then
pair from the computer's Bluetooth settings. The Cypress module keeps its own
bonds; this firmware does not reprogram the module.

Only the chosen number key is overlaid in blue: 500 ms blinking while
connecting and 125 ms while pairing. Connection restores the previous colour.
Changing slots or returning to Cable removes the indication. User Direct
colours are never overwritten by these overlays.

Fn+B requests the battery status. Red, blue and green are the module's status
classes (raw codes 1, 2 and 4), **not percentages**. Idle blanking turns RGB off
while scanning and SPI stay active; it is not MCU deep sleep.

Profiles load on battery; saving, erasing and persistent selection need Cable.
OpenRGB works over USB only.

## Recovery behavior

- After a local transmit error or timeout the keyboard keeps the observed radio
  state, discards stale queued input and sends one finite batch of neutral
  reports. Release all keys before typing again.
- DISCONNECTED allows fresh attempts through those barriers; it does not promise
  that the module reconnects or wakes every host.
- A failed **slot or Windows/Mac command** is re-sent automatically up to three
  times, 250 ms apart (beta.3). Typing stays blocked until one succeeds. After
  the third failure, press the slot key again or toggle the OS switch.
- UNKNOWN still guards start-up and slot admission, and the unresolved
  `B6 51 79` event remains blocked. An external ITON driver names that event
  "entering connection"; this firmware keeps its conservative handling until
  module evidence settles it.

Reports are 6-key rollover. Host tests model these paths with scripted
completions and faults; they are not RF measurements. See
[limitations](KNOWN_LIMITATIONS.md).
