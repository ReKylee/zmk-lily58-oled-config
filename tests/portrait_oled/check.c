// SPDX-License-Identifier: MIT
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>
#include "screen.h"

// Each row is one upright line of 32 pixels, with 1 meaning lit.
static uint32_t rows[128];
static _Alignas(4) uint8_t buffer[128 * 32 * 64 / 100 / 8 + 8];

static void align_pages(lv_event_t *event) {
    lv_area_t *area = lv_event_get_param(event);
    area->x1 &= ~7;
    area->x2 |= 7;
    area->y1 &= ~7;
    area->y2 |= 7;
}

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *data) {
    data += 8; // Skip the two I1 palette entries.
    int width = lv_area_get_width(area);
    assert(area->x1 >= 0 && area->x2 < 128 && area->y1 >= 0 && area->y2 < 32);
    assert(width % 8 == 0 && lv_area_get_height(area) % 8 == 0);
    for (int y = area->y1; y <= area->y2; ++y) {
        for (int x = area->x1; x <= area->x2; ++x) {
            int bit = (y - area->y1) * width + x - area->x1;
            uint32_t mask = UINT32_C(1) << y;
            if (data[bit / 8] & (0x80 >> (bit % 8))) {
                rows[127 - x] &= ~mask;
            } else {
                rows[127 - x] |= mask;
            }
        }
    }
    lv_display_flush_ready(display);
}

int main(void) {
    lv_init();
    lv_display_t *display = lv_display_create(128, 32);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_I1);
    lv_display_set_buffers(display, buffer, NULL, sizeof(buffer), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_add_event_cb(display, align_pages, LV_EVENT_INVALIDATE_AREA, NULL);
    lv_display_set_flush_cb(display, flush);

    struct half_status status = {.connected = true, .wpm = 74, .battery = 86};
    lv_screen_load(portrait_screen_create());
    portrait_screen_update(status);
    lv_refr_now(display);
    uint32_t initial[128];
    memcpy(initial, rows, sizeof(rows));
    assert(rows[71] == 0 && rows[74] && rows[85] && rows[117]);
    assert(rows[102] == 0x07fffff8); // Top edge of a horizontal battery gauge.

    uint32_t frames[16][72];
    for (int i = 0; i < 16; ++i) {
        lv_tick_inc(150);
        lv_timer_handler();
        lv_refr_now(display);
        assert(memcmp(rows + 72, initial + 72, 56 * sizeof(*rows)) == 0);
        for (int j = 0; j < i; ++j) {
            assert(memcmp(rows, frames[j], sizeof(frames[j])) != 0);
        }
        memcpy(frames[i], rows, sizeof(frames[i]));
    }

    status.wpm = 255;
    status.usb_powered = true;
    status.battery = 100;
    portrait_screen_update(status);
    lv_refr_now(display);
    assert(rows[104] == 0x05ffffe8); // Full gauge with a one-pixel inset.
    assert(rows[119] & 0xff); // USB bolt.
    assert(memcmp(rows + 115, initial + 115, 10 * sizeof(*rows)) != 0);
#ifdef CONFIG_ZMK_WPM_PERIPHERAL
    assert(memcmp(rows + 83, initial + 83, 13 * sizeof(*rows)) != 0);
#else
    assert(memcmp(rows + 83, initial + 83, 13 * sizeof(*rows)) == 0);
#endif

    status.connected = false;
    status.usb_powered = false;
    status.battery = 0;
    portrait_screen_update(status);
    lv_refr_now(display);
    assert(rows[104] == 0x04000008);
    assert(memcmp(rows + 83, initial + 83, 13 * sizeof(*rows)) != 0);
    lv_deinit();
    return 0;
}
