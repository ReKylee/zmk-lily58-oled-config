# Lily58 ZMK config

The XIAO BLE dongle is the central controller. It talks to the computer over USB or Bluetooth. Both Lily58 halves connect wirelessly to the dongle.

| Part | Board | Display | Shows |
|---|---|---|---|
| Left | nice!nano v2 | SSD1306 128×32 | Crystal, global WPM, left battery and USB power |
| Right | nice!nano v2 | SSD1306 128×32 | Crystal, dongle link, right battery and USB power |
| Dongle | Seeed XIAO BLE | SH1106 128×64 | Output and profile, both batteries, active layer, modifiers, HID locks, WPM and Bongo Cat |

## Build and flash

GitHub Actions builds the five targets in [build.yaml](build.yaml). Open **Actions → Build ZMK firmware** for the desired commit and download the `firmware` artifact. The two `settings_reset` files are for recovery only.

For the portrait OLED update, flash only the two halves if the dongle already sends WPM. No settings reset is needed.

1. Connect the left half by USB and double-tap its physical reset button. Copy `lily58_left.uf2` to the `NICENANO` drive. Wait for the drive to disappear and the half to restart.
2. Repeat with `lily58_right.uf2` on the right half. Both drives have the same name, so connect one at a time.
3. For a new setup, a dongle without WPM sync, or a keymap change, flash `lily58_dongle.uf2` to the XIAO BLE. Power both halves near the dongle.

## Portrait displays

The Lily58 mounts the 128×32 panels vertically. The previous layout rotated the battery pixels before adding a separate WPM label. The opaque crystal covered the battery and the label stayed sideways.

The shared [portrait shield](boards/shields/portrait_oled) draws the entire status area upright at 32×56 and rotates it once. The pre-rotated crystal frames occupy separate columns. ZMK handles idle blanking and the SSD1306 driver. The dongle uses its own display module.

| Check | Expected result |
|---|---|
| Type on either half | Left WPM follows the dongle, including keys typed on the right. |
| Disconnect the dongle | The left shows `--` and the right shows `LINK OFF` after the BLE disconnect. The right shows `LINK ON` when it reconnects. |
| Plug in a half | A bolt appears beside that half’s battery percentage. It indicates USB power, even at 100%. |
| Watch a 2.4-second animation cycle | All 16 frames stay above the labels, value and battery gauge. |
| Pause for 60 seconds, then press a key | Each idle half blanks and wakes on local activity. |

### Check the layout before flashing

From the config repository, point `WEST_TOPDIR` at a workspace where `west update` has fetched the pinned modules. Run the tests with a host compiler.

```sh
cmake -S tests/portrait_oled -B .zmk/oled-tests -DWEST_TOPDIR=/path/to/west/workspace
cmake --build .zmk/oled-tests
ctest --test-dir .zmk/oled-tests --output-on-failure
```

The tests render both screens with LVGL. They check that the 16 crystal frames leave the status area unchanged, that only the left reacts to WPM and that the battery, USB and connection states fit. The BLE link and mounting orientation still need checking on the keyboard.

## Customization

| What | Where |
|---|---|
| Keymap | `config/lily58.keymap` or ZMK Studio over USB |
| Dongle widgets | `CONFIG_ZMK_DONGLE_DISPLAY_*` in `config/lily58_dongle.conf` |
| Half layouts and 2400 ms crystal cycle | [screen.c](boards/shields/portrait_oled/screen.c) |
| Battery, USB, link and WPM events | [status.c](boards/shields/portrait_oled/status.c) |
| Global WPM | `CONFIG_ZMK_PERIPHERAL_STATUS_SYNC_WPM` on the dongle and `CONFIG_ZMK_WPM_PERIPHERAL_SOURCE_SYNCED` on the left |
| Debounce, idle, TX power and display priority | `config/lily58.conf` |

Both base layers use ordinary non-sticky `LSHFT` and `RSHFT`. A keymap saved in ZMK Studio overrides the compiled keymap until you choose **Restore Stock Settings** in Studio.

## Dependencies

[The west manifest](config/west.yml) pins the four direct dependencies. When updating the artwork, verify that crystal frames remain 69×68 and that three-digit WPM and `100%` with the USB bolt still fit.

| Module | Commit | Purpose |
|---|---|---|
| [zmkfirmware/zmk](https://github.com/zmkfirmware/zmk) | `603bc3c` | Core firmware and upstream Lily58 shield |
| [mctechnology17/zmk-nice-oled](https://github.com/mctechnology17/zmk-nice-oled) | `ad9ee0e` | Crystal frames, USB bolt and Pixel Operator Mono fonts |
| [mctechnology17/zmk-peripheral-status-sync](https://github.com/mctechnology17/zmk-peripheral-status-sync) | `f497841` | Global WPM broadcast to both halves, displayed on the left |
| [englmaxi/zmk-dongle-display](https://github.com/englmaxi/zmk-dongle-display) | `2bb333f` | SH1106 dongle dashboard |

The [dongle shield](boards/shields/lily58_dongle) holds the Lily58 matrix transform and SH1106 node because upstream `lily58.dtsi` requires Pro Micro pins that the XIAO lacks.

## Latency and reliability

- The halves enable the 2M PHY. The preferred split interval is 7.5 ms, latency 30 and timeout 400. The dongle USB HID polling interval is 1 ms.
- The half and dongle overlays set I²C to 400 kHz.
- ZMK runs display updates on a dedicated queue at priority 10, below split notifications at priority 5. Status changes trigger redraws and LVGL handles the animation.
- The dongle uses a 4096-byte system workqueue stack.

## Bluetooth and recovery

Hold **Lower** + **Raise** to access **Adjust**. It includes `BT_SEL 0`–`4`, `BT_CLR` (current profile), `BT_CLR_ALL`, and `OUT_TOG` (USB / Bluetooth).

For a host pairing problem, clear the affected profile with `BT_CLR` and forget the keyboard on that host. For a split connection issue, check power and restart the dongle and both halves first.

**Only use settings reset as a last resort.** It erases pairings and ZMK Studio changes. Save any Studio-only bindings first. Flash `settings_reset_nice_nano.uf2` to both halves and `settings_reset_xiao_ble.uf2` to the dongle, then reinstall all three normal images.

## Testing latency

Change one variable at a time.

1. Compare USB and Bluetooth output with `OUT_TOG`. If only Bluetooth lags, check the dongle-to-host link.
2. Check the battery and distance of each half. Try moving the dongle away from USB 3 ports and 2.4 GHz Wi-Fi equipment.
3. To isolate display overhead, temporarily set `CONFIG_ZMK_DISPLAY=n` in `config/lily58.conf`, remove `portrait_oled` and `dongle_display` from `build.yaml`, and disable WPM sync for that test. Rebuild all three devices and compare responsiveness.
4. To investigate disconnects or retries, add `snippet: zmk-usb-logging` to the affected target in `build.yaml` and inspect its logs.
