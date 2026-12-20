# OpenRGB and scheme loader

Use Cable/USB and an OpenRGB version supporting this legacy QMK protocol.
The application uses VID `3434`, PID `FE0E`, RAW HID usage page `FF60`, usage `61`,
64-byte reports and protocol `0x0D`. If not detected, add this VID/PID to the QMK
controller's supported/custom device configuration for your OpenRGB version.
Configuration UI and file paths vary by OpenRGB release. This build does not use
the newer QMK Community Module. See [OpenRGB](https://openrgb.org/) and
the [module project](https://gitlab.com/OpenRGBDevelopers/QMK-OpenRGB).

Direct mode is 41; all 87 LED colours remain unscaled in RAM. Fn+F5/F6 and
Fn+Up/Down apply universal brightness separately and preserve individual colours.
Changing hue is not a replacement for writing Direct colours. OpenRGB readback
observes the software buffer, not physical PWM signals.

OpenRGB's "save to device" stores the mode in QMK's settings, which this
firmware keeps in RAM: it is lost at power-off. To keep colours, save an onboard
profile with Fn+Shift+4–7 in Cable mode.

## Included schemes on Windows

Use 64-bit CPython 3.10–3.14; the bundled offline wheels target standard CPython,
not free-threaded builds. Create a separate environment to avoid conflicting
`hid` packages. From the extracted release directory:

```powershell
py -3 -m venv .venv-rgb
.\.venv-rgb\Scripts\python.exe -m pip install --no-index --find-links .\wheels --require-hashes -r .\requirements-rgb.txt
```

Close OpenRGB before running the loader. Enable RGB first if it is disabled.
Choose **one** command:

```powershell
.\.venv-rgb\Scripts\python.exe .\k8_rgb_schemes.py --scheme office
.\.venv-rgb\Scripts\python.exe .\k8_rgb_schemes.py --scheme code-pro
.\.venv-rgb\Scripts\python.exe .\k8_rgb_schemes.py --scheme night-focus
```

The tool checks the actual ANSI mapping, sends six indexed bulk packets and
reads all 87 colours back. It does not retry, reconnect or save to Flash.
`--preview` prints a plan without opening HID hardware. Save manually using
Fn+Shift+5/6/7 in Cable if desired. Default scheme brightness is 45/65/20%.
The loader uses **hidapi**, which provides `hid.device()`; the distinct `hid`
package is not a drop-in dependency. Source checkout users can install the pinned
hidapi version from PyPI instead of using the Windows wheel bundle.
