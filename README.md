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
| **Keyboard** | D-pad | Move around the keys |
| | OK | Type the key (on Ctrl / Shift / Alt / Gui: arm it for the next key) |
| | Hold OK | Type it with Shift (on a modifier: tap that key on its own) |
| | Back (tap) | Backspace |
| | Back (hold) | Return to the list |
| **Arrow mode** | D-pad | Arrow keys (hold = key repeat) |
| | OK | Enter |
| | Back (tap) | Send the Back key |
| | Back (hold) | Return to the list |
| **Mouse mode** | D-pad | Move the pointer (speeds up the longer you hold) |
| | OK | Left click (hold to drag) |
| | Back (tap) | Right click |
| | Back (hold) | Return to the list |

The dot at the top of the list is filled when a device is connected.

Last three list items: **+ New shortcut**, **Unpair devices** (use it when switching between phone / iPad / laptop if one will not connect) and **Keyboard**.

## Typing with the keyboard
Press **Up** once from the top of the list to reach **Keyboard**, then OK. Each key is sent as you press it. `>>` flips to F-keys / navigation and media keys. The top line shows what you have typed recently. Characters assume the connected device uses a US keyboard layout; on a UK layout a few symbols differ (for example Shift+2 gives `"`).

## Pairing
1. Open the app, then on your phone/iPad/laptop open Bluetooth settings.
2. Pick the device named like **`<x>Keys <your Flipper name>`**.
3. The dot on the Flipper screen fills in when connected.

iPad/iPhone: mouse mode needs **Settings > Accessibility > Touch > AssistiveTouch** switched on. Keyboard shortcuts work without it.

## Making a shortcut on the Flipper
1. In the list choose **+ New shortcut**.
2. D-pad moves around the on-screen keyboard. OK on **Ctrl / Shift / Alt / Gui** arms that modifier (it gets an outline), OK on a key adds it with the armed modifiers.
3. Keep adding keys to make a **sequence** (up to 12 steps), e.g. `GUI+R` then `ENTER`.
4. **Back (tap)** undoes (clears armed modifiers, then removes the last step).
5. **Back (hold)** opens the menu: Save, Name, Delete, Discard.
6. `>>` (bottom row) flips pages: QWERTY, F-keys and navigation, then media/phone keys (volume, play, brightness, Android Home/Back, Globe).
7. Leave the name blank and it is named after the keys. Arm a modifier and save with no key to make a modifier-only tap (e.g. just the Windows key).

## Typing text and opening programs (BadUSB style, over Bluetooth)
A shortcut can mix key presses, `"typed text"` and `WAIT:ms` pauses:

```
Open Chrome|GUI+R WAIT:600 "chrome" ENTER
Open YouTube|GUI+R WAIT:600 "https://youtube.com" ENTER
Open Spotify|GUI+R WAIT:600 "spotify:" ENTER
Open Notepad|GUI+R WAIT:600 "notepad" ENTER
Open Calculator|GUI+R WAIT:600 "calc" ENTER
```

This opens Windows' Run box, waits for it, types the name and presses Enter. If letters go missing or the text lands in the wrong window, make the wait longer (e.g. `WAIT:1200`).

- Set `@layout=UK` or `@layout=US` to match the computer, or symbols like `" @ # \ |` come out wrong.
- Turn Caps Lock off.
- Limits: 12 steps, 127 characters of text per shortcut, plain ASCII (no `£`), longest wait 5000.
- Text steps are added by editing `shortcuts.txt`; the on-Flipper editor keeps them but cannot create them.

## YouTube
- `YT Play/Pause|K`
- `YT Forward 10s|L`
- `YT Back 10s|J`
- `YT Next Video|SHIFT+N`
- `YT Fullscreen|F`

Click the YouTube page first so it has focus. `SHIFT+N` goes to the next video. There is no YouTube key for **Skip Ad**; use mouse mode for that.

## Editing on your phone instead
Shortcuts are plain text in `SD Card/apps_data/bt_shortcuts/shortcuts.txt`. Edit it with the Flipper mobile app's file manager. The format is explained at the top of the file. Settings in the same file:
- `@back=ESC` is what the Back button sends. Use `@back=ACBACK` on Android.
- `@mouse_speed=5` is 1 (slow) to 10 (fast).
- `@layout=UK` or `US`, for typed text.

If a line cannot be read, the app says **Check shortcuts.txt** and leaves that shortcut out. Saving on the Flipper then keeps the original file as `shortcuts.bak`.

`shortcuts.txt` in this folder is an optional sample.

## Build with GitHub Actions (works from a phone)
1. Make a GitHub repo and upload `application.fam`, `bt_shortcuts.c`, `bt_shortcuts.png`, `README.md` and `shortcuts.txt` to the **root** (no subfolders).
2. Add the workflow: **Add file > Create new file**, type the name `.github/workflows/build.yml` (typing the slashes makes the folders), paste the contents of `build.yml` from this zip, and commit.
3. Open the repo's **Actions** tab. The commit starts a "Build FAP" run. When it goes green, open it and download the artifact at the bottom of the page (a zip containing `bt_shortcuts.fap`).
4. Copy `bt_shortcuts.fap` to `SD Card/apps/Bluetooth/` using the Flipper mobile app's file manager.

It builds against Unleashed 097 by default. For another version tap **Actions > Build FAP > Run workflow** and enter the number (e.g. `096`). If the run fails, open it and copy the red error text.
