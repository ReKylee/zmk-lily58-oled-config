// SPDX-License-Identifier: MIT
#include <stdio.h>
#include "screen.h"

LV_FONT_DECLARE(pixel_operator_mono_12);
LV_FONT_DECLARE(pixel_operator_mono_16);
LV_IMAGE_DECLARE(bolt);

LV_IMAGE_DECLARE(crystal_01);
LV_IMAGE_DECLARE(crystal_02);
LV_IMAGE_DECLARE(crystal_03);
LV_IMAGE_DECLARE(crystal_04);
LV_IMAGE_DECLARE(crystal_05);
LV_IMAGE_DECLARE(crystal_06);
LV_IMAGE_DECLARE(crystal_07);
LV_IMAGE_DECLARE(crystal_08);
LV_IMAGE_DECLARE(crystal_09);
LV_IMAGE_DECLARE(crystal_10);
LV_IMAGE_DECLARE(crystal_11);
LV_IMAGE_DECLARE(crystal_12);
LV_IMAGE_DECLARE(crystal_13);
LV_IMAGE_DECLARE(crystal_14);
LV_IMAGE_DECLARE(crystal_15);
LV_IMAGE_DECLARE(crystal_16);

static const void *frames[] = {
    &crystal_01, &crystal_02, &crystal_03, &crystal_04, &crystal_05, &crystal_06,
    &crystal_07, &crystal_08, &crystal_09, &crystal_10, &crystal_11, &crystal_12,
    &crystal_13, &crystal_14, &crystal_15, &crystal_16,
};

// Native columns 0..55 are the bottom of the upright display. The artwork is
// already sideways and stays in columns 57..125, independent of text updates.
enum { WIDTH = 32, STATUS_HEIGHT = 56 };
LV_DRAW_BUF_DEFINE_STATIC(portrait, WIDTH, STATUS_HEIGHT, LV_COLOR_FORMAT_L8);
LV_DRAW_BUF_DEFINE_STATIC(rotated, STATUS_HEIGHT, WIDTH, LV_COLOR_FORMAT_L8);
static lv_obj_t *canvas;
static lv_obj_t *panel;

lv_obj_t *portrait_screen_create(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    // The Lily58 SSD1306 node uses inversion-on, so white pixels are unlit.
    lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    LV_DRAW_BUF_INIT_STATIC(portrait);
    LV_DRAW_BUF_INIT_STATIC(rotated);
    canvas = lv_canvas_create(screen);
    lv_obj_add_flag(canvas, LV_OBJ_FLAG_HIDDEN);
    lv_canvas_set_draw_buf(canvas, &portrait);
    panel = lv_canvas_create(screen);
    lv_canvas_set_draw_buf(panel, &rotated);

    lv_obj_t *gem = lv_animimg_create(screen);
    lv_animimg_set_src(gem, frames, sizeof(frames) / sizeof(frames[0]));
    lv_animimg_set_duration(gem, 2400);
    lv_animimg_set_repeat_count(gem, LV_ANIM_REPEAT_INFINITE);
    lv_obj_align(gem, LV_ALIGN_RIGHT_MID, -2, 0);
    lv_animimg_start(gem);
    return screen;
}

static void label(lv_layer_t *layer, int x, int y, const lv_font_t *font, const char *text) {
    lv_draw_label_dsc_t dsc;
    lv_draw_label_dsc_init(&dsc);
    dsc.color = lv_color_black();
    dsc.font = font;
    dsc.align = LV_TEXT_ALIGN_CENTER;
    dsc.text = text;
    lv_area_t area = {x, y, WIDTH - 1, y + font->line_height - 1};
    lv_draw_label(layer, &dsc, &area);
}

static void battery_gauge(lv_layer_t *layer, uint8_t level, bool powered) {
    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.border_color = lv_color_black();
    rect.border_width = 1;
    rect.bg_opa = LV_OPA_TRANSP;
    lv_draw_rect(layer, &rect, &(lv_area_t){3, 30, 26, 39});

    rect.border_width = 0;
    rect.bg_color = lv_color_black();
    rect.bg_opa = LV_OPA_COVER;
    lv_draw_rect(layer, &rect, &(lv_area_t){27, 33, 28, 36});
    int fill = (level + 2) / 5;
    if (fill > 0) {
        lv_draw_rect(layer, &rect, &(lv_area_t){5, 32, 4 + fill, 37});
    }

    if (powered) {
        lv_draw_image_dsc_t icon;
        lv_draw_image_dsc_init(&icon);
        icon.src = &bolt;
        lv_draw_image(layer, &icon, &(lv_area_t){0, 42, 7, 52});
    }
}

void portrait_screen_update(struct half_status status) {
    lv_canvas_fill_bg(canvas, lv_color_white(), LV_OPA_COVER);
    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);

#ifdef CONFIG_ZMK_WPM_PERIPHERAL
    char wpm[4];
    snprintf(wpm, sizeof(wpm), "%u", status.wpm);
    label(&layer, 0, 0, &pixel_operator_mono_12, "WPM");
    label(&layer, 0, 11, &pixel_operator_mono_16, status.connected ? wpm : "--");
#else
    label(&layer, 0, 0, &pixel_operator_mono_12, "LINK");
    label(&layer, 0, 11, &pixel_operator_mono_16, status.connected ? "ON" : "OFF");
#endif

    battery_gauge(&layer, status.battery, status.usb_powered);
    char percent[5];
    snprintf(percent, sizeof(percent), "%u%%", status.battery);
    label(&layer, status.usb_powered ? 8 : 0, 43, &pixel_operator_mono_12, percent);
    lv_canvas_finish_layer(canvas, &layer);

    lv_draw_sw_rotate(portrait.data, rotated.data, WIDTH, STATUS_HEIGHT, portrait.header.stride,
                      rotated.header.stride, LV_DISPLAY_ROTATION_270, LV_COLOR_FORMAT_L8);
    lv_obj_invalidate(panel);
}
