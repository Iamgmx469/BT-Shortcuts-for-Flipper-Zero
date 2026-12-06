# Smart HID — standalone Flipper Zero app

This is a standalone external FAP project for Flipper Zero / Unleashed. It does **not** build or replace firmware.

## Included in this first app build
- USB HID and Bluetooth HID connection modes
- Shortcut list: Alt+Tab, Ctrl+C/V/X/Z/A/S/F, Win+R, Enter, Escape and Space
- Arrow-key navigation
- Mouse movement, left click and right click
- Mouse speed constant near the top of `smart_hid.c`
- Restores the previous USB configuration / default Bluetooth profile when exiting

## Build
Use the Flipper FAP Actions builder with this folder as the app source. The manifest declares `FlipperAppType.EXTERNAL` and links the firmware's `ble_profile` FAP library for Bluetooth HID.

**Build status:** source package only. It has not been compiled in this environment or tested on physical hardware, so I am not claiming a verified `.fap` binary. If your builder reports an error, send the build log and the specific source line can be corrected.

This is the first usable transport-and-controls version. It does not yet include the on-device custom macro editor or saved user-defined shortcuts.
