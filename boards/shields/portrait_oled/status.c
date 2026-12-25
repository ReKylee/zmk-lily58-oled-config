// SPDX-License-Identifier: MIT
#include <zephyr/kernel.h>
#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/display/status_screen.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#include <zmk/usb.h>
#if IS_ENABLED(CONFIG_ZMK_WPM_PERIPHERAL)
#include <zmk/events/wpm_peripheral_state_changed.h>
#include <zmk/wpm_peripheral.h>
#endif

#include "screen.h"

BUILD_ASSERT(DT_PROP(DT_CHOSEN(zephyr_display), width) == 128 &&
             DT_PROP(DT_CHOSEN(zephyr_display), height) == 32,
             "The Lily58 portrait layout requires a 128x32 panel");

static struct half_status read_status(const zmk_event_t *event) {
    return (struct half_status){
        .battery = zmk_battery_state_of_charge(),
        .usb_powered = zmk_usb_is_powered(),
        .connected = zmk_split_bt_peripheral_is_connected(),
#if IS_ENABLED(CONFIG_ZMK_WPM_PERIPHERAL)
        .wpm = zmk_wpm_peripheral_get_state(),
#endif
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(half_oled, struct half_status, portrait_screen_update, read_status)
ZMK_SUBSCRIPTION(half_oled, zmk_battery_state_changed);
ZMK_SUBSCRIPTION(half_oled, zmk_usb_conn_state_changed);
ZMK_SUBSCRIPTION(half_oled, zmk_split_peripheral_status_changed);
#if IS_ENABLED(CONFIG_ZMK_WPM_PERIPHERAL)
ZMK_SUBSCRIPTION(half_oled, zmk_wpm_peripheral_state_changed);
#endif

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = portrait_screen_create();
    half_oled_init();
    return screen;
}
