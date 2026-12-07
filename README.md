# BT Shortcuts for Flipper Zero

A Bluetooth keyboard and mouse shortcut launcher. Pair it to a phone, iPad or laptop, then scroll a list of your own shortcuts and fire them with OK. Built and checked against **Unleashed unlshd-097** (the BLE HID API is identical in 095).

## Controls

| Where | Button | Does |
|---|---|---|
| **Shortcut list** | Up / Down | Scroll |
| | OK | Send the shortcut |
| | Hold OK | Edit that shortcut |
| | Left | Mouse mode |
| | Right | Arrow-key mode |
| | Back (tap) | Send the Back key |
| | Back (hold) | Exit the app |
| **Arrow mode** | D-pad | Arrow keys (hold = key repeat) |
| | OK | Enter |
| | Back (tap) | Send the Back key |
| | Back (hold) | Return to the list |
| **Mouse mode** | D-pad | Move the pointer (speeds up the longer you hold) |
| | OK | Left click (hold to drag) |
| | Back (tap) | Right click |
| | Back (hold) | Return to the list |

The dot at the top of the list is filled when a device is connected.

Last two list items: **+ New shortcut** and **Unpair devices** (use it when switching between phone / iPad / laptop if one will not connect).

## Pairing
1. Open the app, then on your phone/iPad/laptop open Bluetooth settings.
2. Pick the device named like **`<x>Keys <your Flipper name>`**.
3. The dot on the Flipper screen fills in when connected.

iPad/iPhone: mouse mode needs **Settings > Accessibility > Touch > AssistiveTouch** switched on. Keyboard shortcuts work without it.

## Making a shortcut on the Flipper
1. In the list choose **+ New shortcut**.
2. D-pad moves around the on-screen keyboard. OK on **Ctrl / Shift / Alt / Gui** arms that modifier (it gets an outline), OK on a key adds it with the armed modifiers.
3. Keep adding keys to make a **sequence** (up to 8 steps), e.g. `GUI+R` then `ENTER`.
4. **Back (tap)** undoes (clears armed modifiers, then removes the last step).
5. **Back (hold)** opens the menu: Save, Name, Delete, Discard.
6. `>>` (bottom row) flips pages: QWERTY, F-keys and navigation, then media/phone keys (volume, play, brightness, Android Home/Back, Globe).
7. Leave the name blank and it is named after the keys. Arm a modifier and save with no key to make a modifier-only tap (e.g. just the Windows key).

## Editing on your phone instead
Shortcuts are plain text in `SD Card/apps_data/bt_shortcuts/shortcuts.txt`. Edit it with the Flipper mobile app's file manager. The format is explained at the top of the file. Settings in the same file:
- `@back=ESC` is what the Back button sends. Use `@back=ACBACK` on Android.
- `@mouse_speed=5` is 1 (slow) to 10 (fast).

`shortcuts.txt` in this folder is an optional sample.

## Build (FlipperFAP site)
Upload these files to the **root** of a GitHub repo (no subfolders): `application.fam`, `bt_shortcuts.c`, `bt_shortcuts.png`, `README.md`, `shortcuts.txt`. In the compiler paste the repo URL, choose **Unleashed**, tap Compile, then copy the `.fap` to `SD Card/apps/Bluetooth/`.
