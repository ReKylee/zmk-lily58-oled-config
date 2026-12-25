// SPDX-License-Identifier: MIT
#pragma once

#include <lvgl.h>

struct half_status {
    uint8_t battery;
    bool usb_powered;
    bool connected;
    uint8_t wpm;
};

lv_obj_t *portrait_screen_create(void);
void portrait_screen_update(struct half_status status);
