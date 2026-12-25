# Lily58 ZMK config

Two Lily58 halves and a dongle. The dongle is the central controller and talks to the computer over USB or Bluetooth. Both halves operate as wireless peripherals connected only to the dongle.

| Part | Board | Display | Shows |
|---|---|---|---|
| Left half | nice!nano v2 | SSD1306 128×32 | Battery % (+ charging bolt), crystal animation |
| Right half | nice!nano v2 | SSD1306 128×32 | Battery % (+ charging bolt), synced global WPM, crystal animation |
| Dongle | Seeed XIAO BLE | SH1106 128×64 | USB/BT output & profile, both half batteries, active layer, modifiers, HID locks, WPM, Bongo Cat |

## Build

> **Note:** This branch was statically audited against upstream source code (`zmk` `main`, `zmk-nice-oled` `zmk-v0.4`, `zmk-peripheral-status-sync` `zmk-v0.4`, and `zmk-dongle-display` `main`). Full firmware compilation and hardware validation should be run via GitHub Actions before flashing.

Push this branch to GitHub, open **Actions**, select the latest **Build ZMK firmware** run, and download the `firmware` artifact (containing all five `.uf2` targets). `zmk download` from [ZMK CLI](https://github.com/zmkfirmware/zmk-cli) opens that page directly.

Targets built by `build.yaml`:

1. `lily58_left` (`nice_nano//zmk`, `lily58_left nice_oled`)
2. `lily58_right` (`nice_nano//zmk`, `lily58_right nice_oled`)
3. `lily58_dongle` (`xiao_ble//zmk`, `lily58_dongle dongle_display`, `studio-rpc-usb-uart`)
4. `settings_reset_nice_nano` (`nice_nano//zmk`, `settings_reset`)
5. `settings_reset_xiao_ble` (`xiao_ble//zmk`, `settings_reset`)

## Flash

If pairing or stored settings cause issues, reset all three devices first. This erases pairings and any ZMK Studio changes, so copy Studio-only keybinds into `config/lily58.keymap` beforehand.

Double-tap the reset button on each controller to mount its USB bootloader drive, then copy the matching `.uf2`:

1. *(If resetting)* Flash `settings_reset_nice_nano.uf2` to both halves and `settings_reset_xiao_ble.uf2` to the dongle.
2. Flash `lily58_dongle.uf2` to the dongle.
3. Flash `lily58_left.uf2` and `lily58_right.uf2` to the corresponding halves.
4. Power both halves near the dongle and wait a few seconds for pairing.

Later keymap-only edits only require reflashing the dongle.

## Customize widgets and animations

No C code changes are required to adjust widgets, animations, or placement.

| What | Where |
|---|---|
| Keymap | `config/lily58.keymap`, or ZMK Studio over USB |
| Dongle widgets | `CONFIG_ZMK_DONGLE_DISPLAY_*` in `config/lily58_dongle.conf` |
| Left/right animations | `CONFIG_NICE_OLED_WIDGET_ANIMATION_PERIPHERAL_*` in `config/lily58_left.conf` and `config/lily58_right.conf` |
| Animation cycle speed | `CONFIG_NICE_OLED_WIDGET_ANIMATION_PERIPHERAL_MS` (default `2400` ms here) |
| Animate only while charging | Set `CONFIG_NICE_OLED_WIDGET_ANIMATION_PERIPHERAL_SMART_BATTERY=y` |
| Static image instead of animation | Set `CONFIG_NICE_OLED_WIDGET_ANIMATION_PERIPHERAL=n` and `CONFIG_NICE_OLED_WIDGET_STATIC_IMAGE_PERIPHERAL=y` |
| Widget coordinates | `CONFIG_NICE_OLED_WIDGET_*_CUSTOM_X` / `_CUSTOM_Y` |
| Peripheral WPM sync | `CONFIG_ZMK_PERIPHERAL_STATUS_SYNC_WPM` (dongle) & `CONFIG_NICE_OLED_WIDGET_WPM_PERIPHERAL` (right half) |
| Debounce, idle, TX power, display priority | `config/lily58.conf` |

Available peripheral animations in `mctechnology17/zmk-nice-oled` (`zmk-v0.4`):
- `CONFIG_NICE_OLED_WIDGET_ANIMATION_PERIPHERAL_GEM` (16-frame floating crystal)
- `CONFIG_NICE_OLED_WIDGET_ANIMATION_PERIPHERAL_CAT` (8-frame cat)
- `CONFIG_NICE_OLED_WIDGET_ANIMATION_PERIPHERAL_HEAD` (16-frame head)
- `CONFIG_NICE_OLED_WIDGET_ANIMATION_PERIPHERAL_POKEMON` (48-frame Pokémon)
- `CONFIG_NICE_OLED_WIDGET_ANIMATION_PERIPHERAL_STREET_CHASE` (16-frame car chase)

Both base layers preserve ordinary non-sticky `LSHFT`/`RSHFT` behavior. Once you save a keymap in ZMK Studio, it overrides the compiled keymap until you choose **Restore Stock Settings** in Studio.

## Dependencies and pinned revisions

| Module | Branch | Verified commit | Purpose |
|---|---|---|---|
| [zmkfirmware/zmk](https://github.com/zmkfirmware/zmk) | `main` | `603bc3c` | Core firmware & upstream `lily58` shield |
| [mctechnology17/zmk-nice-oled](https://github.com/mctechnology17/zmk-nice-oled) | `zmk-v0.4` | `ad9ee0e` | Event-driven SSD1306 widgets & animations (LVGL 9) |
| [mctechnology17/zmk-peripheral-status-sync](https://github.com/mctechnology17/zmk-peripheral-status-sync) | `zmk-v0.4` | `f497841` | Coalesced WPM-only sync from central to right half |
| [englmaxi/zmk-dongle-display](https://github.com/englmaxi/zmk-dongle-display) | `main` | `2bb333f` | SH1106 128×64 dongle dashboard (no last-key widget) |

If an upstream update breaks a build, pin `revision:` in `config/west.yml` to the verified commit SHAs above.

The only local hardware definition is `boards/shields/lily58_dongle`, which holds the Lily58 matrix transform and XIAO BLE SH1106 display node (upstream `lily58.dtsi` requires `pro_micro` pins that the XIAO does not expose).

## Latency and reliability settings

- **BLE 2M PHY:** Kept enabled by omitting `CONFIG_ZMK_BLE_EXPERIMENTAL_FEATURES` (`BT_CTLR_PHY_2M` defaults to `n` when experimental connection features are enabled).
- **Split BLE interval:** Uses upstream ZMK defaults (`ZMK_SPLIT_BLE_PREF_INT=6` → 7.5 ms, latency `30`, timeout `400`).
- **USB polling:** Upstream ZMK `main` already defaults `CONFIG_USB_HID_POLL_INTERVAL_MS` to `1` (1000 Hz).
- **I2C 400 kHz:** Both halves (`config/lily58_left.overlay`, `config/lily58_right.overlay`) and the dongle (`lily58_dongle.overlay`) run at 400 kHz Fast Mode.
- **No 1 Hz timer redraws:** Replacing `zzuse/zmk-nice-oled-zz` removes the 1-second uptime redraw timer, hardcoded 60 ms animation loop, `PER*` heartbeat, `L<=ON`/`L<OFF` text, and production `CONFIG_ASSERT=y`.
- **Display queue priority:** `CONFIG_ZMK_DISPLAY_WORK_QUEUE_DEDICATED=y` with priority `10` (below BLE split notify thread priority `5`).
- **Idle blanking:** `CONFIG_ZMK_DISPLAY_BLANK_ON_IDLE=y` blanks both half OLEDs after 60 s idle.
- **RAM savings:** Setting the vertical canvas to `32×128` reduces LVGL 9 `L8` rotation buffers by ~18.4 KB per half compared to `160×160`.
- **Workqueue stack:** `CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE=4096` retained on the dongle because [zmkfirmware/zmk#3100](https://github.com/zmkfirmware/zmk/issues/3100) remains open.

## Bluetooth and recovery

Hold **Lower** + **Raise** for the **Adjust** layer: `BT_SEL 0`–`4`, `BT_CLR` (current profile), `BT_CLR_ALL`, and `OUT_TOG` (USB / Bluetooth).

- **Host won't reconnect:** Run `BT_CLR` on that profile and forget the keyboard on the host OS.
- **A half won't pair:** Reflash `settings_reset` on all three devices, then reflash dongle and halves.
- **Can't enter bootloader:** Double-tap the physical reset button.

## Testing latency before and after

Change one variable at a time:

1. **Host output:** Compare USB vs Bluetooth output (`OUT_TOG`). If only Bluetooth lags, isolate the dongle-to-host BLE link and OS Bluetooth stack.
2. **Split BLE link:** Check half battery and RF distance. Keep the dongle away from USB 3 ports and 2.4 GHz Wi-Fi gear (a short USB extension cable helps).
3. **Display overhead:** Temporarily set `CONFIG_ZMK_DISPLAY=n` in `config/lily58.conf`, remove `nice_oled` / `dongle_display` from `build.yaml`, reflash all three, and compare responsiveness.
4. **Logs:** Add `snippet: zmk-usb-logging` to a target in `build.yaml` and check for disconnects, retries, or queue warnings.
