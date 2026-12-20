# Keyboard shortcuts

The OS switch controls Windows/Android and Mac/iOS assignments in both USB and
Bluetooth. Host-specific screen brightness and desktop actions depend on the OS.
Mac-specific commands have not been tested on their target OS by this project.

## Transport, lighting and profiles

| Action | Shortcut / control |
|---|---|
| USB / Bluetooth | Physical Cable / Bluetooth switch |
| Choose Bluetooth host 1–3 | Fn+1 / Fn+2 / Fn+3 |
| Pair selected host | Hold the corresponding Fn+1/2/3 for about 3 seconds |
| Battery status class | Fn+B in Bluetooth |
| Standard Print Screen (including Mac) | Fn+Print Screen |
| Scroll Lock | Fn+assistant key |
| Load profile 1–4 | Fn+4 / Fn+5 / Fn+6 / Fn+7 |
| Save profile 1–4 | Fn+Shift+4 / 5 / 6 / 7, then release **all** keys; Cable/USB only |
| Erase all four profiles | Hold Fn+Shift+Esc for 3 seconds, then release **all** keys; Cable/USB only |
| Next RGB effect | Dedicated light key, on release, when unlocked |
| RGB on/off | Fn+light key, on release |
| Brightness down/up | Fn+Down/Up or Fn+F5/F6 (Windows Fn media row) |
| Hue down/up | Fn+Left/Right; does not recolour OpenRGB Direct data |
| RGB speed down/up | Fn+Minus/Equal |
| Lock/unlock effect controls | Hold Fn+L+light key for about 3 seconds |
| Toggle 10-minute Bluetooth RGB idle blanking | Hold Fn+S+O for about 3 seconds |
| Toggle Windows F/media row preference | Hold Fn+X+L for about 3 seconds |
| Toggle Mac F5/F6 preference | Hold Fn+K+C for about 3 seconds |

The two F-row preference toggles are RAM settings; they are not saved in the
RGB profiles. The effect lock does not prevent OpenRGB from controlling colours.
Normal profile success is a short green overlay; refusal is red. A Bluetooth
load is temporary and uses its existing blue indication. At zero brightness or
with RGB off, indications need not be visible.

Erasing invalidates every stored profile and the remembered active slot; the
colours currently shown stay until you change them. Releasing Esc before
3 seconds, a pending profile action or Bluetooth mode refuses it (red). Plain
Esc and Fn+Esc are unaffected.

Reports are boot-protocol **6-key rollover** on USB and Bluetooth (NKRO is
disabled because the Bluetooth module accepts only 6-key reports).

## Function row

Windows defaults to ordinary F1–F12; Fn provides the table below. Mac defaults
to the corresponding media row and Fn provides function keys, subject to its
factory-style F5/F6 preference. Fn+Up/Down remains the alternative brightness control.

| Key | Windows Fn media action | Mac media action |
|---|---|---|
| F1 | Display brightness down | Display brightness down |
| F2 | Display brightness up | Display brightness up |
| F3 | Task View (Win+Tab) | Mission Control (Ctrl+Up) |
| F4 | File Explorer (Win+E) | Launchpad / Show All Apps |
| F5 | Keyboard RGB brightness down | Keyboard RGB brightness down |
| F6 | Keyboard RGB brightness up | Keyboard RGB brightness up |
| F7 | Previous track | Previous track |
| F8 | Play/pause | Play/pause |
| F9 | Next track | Next track |
| F10 | Mute | Mute |
| F11 | Volume down | Volume down |
| F12 | Volume up | Volume up |

Windows bottom modifiers use Ctrl/Win/Alt; Mac uses Ctrl/Option/Command and
the corresponding right-side swaps. The assistant key uses Win+C in Windows;
Mac uses Command+C after the OS modifier mapping. Mac screenshot uses Command+Shift+4.
There is no keyboard factory-reset, Bluetooth-module reset, arbitrary SPI command
or bootloader shortcut; the only erase shortcut is the profile-area erase above.
The exact keymap and latched release handling are in
`keyboards/keychron/k8/keymaps/custom/factory_keys.c` and `keymap.c`.
