# Lily58 ZMK config

Two Lily58 halves and a dongle. The dongle is the central and talks to the computer over USB or Bluetooth. The halves only work with the dongle.

| Part | Board | Screen | Shows |
|---|---|---|---|
| Left, right | nice!nano v2 | SSD1306 128×32 | crystal, battery, link to dongle, uptime |
| Dongle | XIAO BLE | SH1106 128×64 | output and profile, half batteries, layer, modifiers, locks, WPM, Bongo Cat |

## Build

This configuration has been statically checked but has not yet been compiled or hardware-tested.

Push to GitHub, open **Actions**, pick the latest run and download `firmware`. `zmk download` from [ZMK CLI](https://github.com/zmkfirmware/zmk-cli) opens that page.

## Flash

If pairing or stored settings cause problems, reset all three. This erases pairings and anything you changed in ZMK Studio, so copy Studio-only keybinds into `config/lily58.keymap` first.

Double-tap reset to get the USB drive, then copy the file over.

1. If a reset is needed, flash `settings_reset_nice_nano` to both halves, `settings_reset_xiao_ble` to the dongle.
2. `lily58_dongle` to the dongle.
3. `lily58_left` and `lily58_right` to the halves.
4. Power the halves near the dongle and give them a few seconds.

Later keymap changes only need the dongle reflashed.

## Change things

| What | Where |
|---|---|
| Keys | `config/lily58.keymap`, or ZMK Studio over USB |
| Dongle widgets | `CONFIG_ZMK_DONGLE_DISPLAY_*` in `config/lily58_dongle.conf` |
| Half animation | `CONFIG_NICE_OLED_PERIPHERAL_CRYSTAL` in `config/lily58_left.conf` and `_right.conf` (`n` gives a spaceman); crystal cycle is 2400 ms |
| Debounce, sleep, TX power | `config/lily58.conf` |

Both base layers use ordinary left Shift, without the previous Caps Word hold-tap.

Once you save a keymap in Studio, it wins over the file until you use Studio's "Restore Stock Settings".

## Updating

ZMK and the OLED module both follow `main`, so every build picks up the latest. If an upstream change breaks a build, set both `revision`s in `config/west.yml` and the workflow's `@main` to the older commits:

- ZMK: `603bc3c75759ae59ead26d7e772f91157833a2e8`
- zmk-nice-oled-zz: `a979714f82c2a8e79de105c60df23c5a8b458d04`

## Dependencies

- [ZMK](https://github.com/zmkfirmware/zmk): firmware and the Lily58 shield.
- [zmk-nice-oled-zz](https://github.com/zzuse/zmk-nice-oled-zz): both screen layouts. It is one person's project. It provides crystal animations on both halves and configurable dongle widgets. The last-key widget is disabled.

The only local hardware is `boards/shields/lily58_dongle`. It retains the keyboard-specific matrix transform and SH1106 declaration because a compatible standalone replacement has not been verified.

## Bluetooth and recovery

Hold Lower and Raise for the Adjust layer: `BT_SEL 0`–`4`, `BT_CLR` (current profile), `BT_CLR_ALL`, and `OUT_TOG` (USB or Bluetooth).

- A computer won't reconnect: `BT_CLR` that profile and remove the keyboard from the computer.
- A half won't connect: reset all three as above.
- Can't reach the bootloader: double-tap the reset button.

## Lag

Change one thing at a time.

1. **Dongle or computer?** Compare USB with Bluetooth output. If only Bluetooth output lags, investigate the dongle-to-host BLE link and host Bluetooth stack.
2. **Halves or dongle?** If one half lags, check its battery and distance. Keep the dongle away from USB 3 ports and Wi-Fi gear, for example on a short extension cable.
3. **Screens?** Set `CONFIG_ZMK_DISPLAY=n` in `config/lily58.conf`, remove `nice_oled` and `dongle_display` from `build.yaml`, and reflash all three.
4. **Logs:** add `snippet: zmk-usb-logging` to a target and look for disconnects or queue errors.

The first key after 15 minutes idle wakes a sleeping half and waits for it to reconnect. That is expected.

## Not enabled

The old repo described WS2812 underglow and an encoder, but no build ever turned them on.

- Underglow on the halves: ZMK's shield already defines it (10 LEDs). Add `CONFIG_ZMK_RGB_UNDERGLOW=y` and keys for it.
- Underglow on the dongle (27 LEDs on P0.29) and the dongle encoder definition were removed. The encoder was on D4/D5, the pins the screen uses.
