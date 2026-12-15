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
