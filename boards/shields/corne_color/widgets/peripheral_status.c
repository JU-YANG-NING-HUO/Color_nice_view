/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * Copyright (c) 2026 Dele_XY
 * SPDX-License-Identifier: MIT
 *
 */

#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/usb.h>
#include <zmk/ble.h>

#include "peripheral_status.h"

LV_IMG_DECLARE(mountain);
LV_IMG_DECLARE(bolt);

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct peripheral_status_state {
    bool connected;
};

static void draw_battery_peripheral(lv_obj_t *canvas, const struct status_state *state) {
    lv_draw_rect_dsc_t rect_bg_dsc;
    init_rect_dsc(&rect_bg_dsc, MARIO_BLACK);
    lv_draw_rect_dsc_t rect_frame_dsc;
    init_rect_dsc(&rect_frame_dsc, BATTERY_FRAME_COLOR);
    lv_draw_rect_dsc_t rect_fill_dsc;
    init_rect_dsc(&rect_fill_dsc, get_battery_color(state->battery));

    /* Battery outline - white frame (moved up 12px: Y=12→0) */
    canvas_draw_rect(canvas, 0, 3, 29, 12, &rect_frame_dsc);
    /* Battery inside - black background */
    canvas_draw_rect(canvas, 1, 4, 27, 10, &rect_bg_dsc);
    /* Battery fill - color based on level */
    canvas_draw_rect(canvas, 2, 5, (state->battery + 2) / 4, 8, &rect_fill_dsc);
    /* Battery tip */
    canvas_draw_rect(canvas, 30, 6, 3, 6, &rect_frame_dsc);
    canvas_draw_rect(canvas, 31, 7, 1, 4, &rect_bg_dsc);

    if (state->charging) {
        lv_draw_image_dsc_t img_dsc;
        lv_draw_image_dsc_init(&img_dsc);
        canvas_draw_img(canvas, 35, 1, &bolt, &img_dsc);
    }
}

static void draw_top(lv_obj_t *widget, uint8_t cbuf[], const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 0);

    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT);
    lv_draw_rect_dsc_t rect_bg_dsc;
    init_rect_dsc(&rect_bg_dsc, LVGL_BACKGROUND);

    /* Fill background with Mario sky blue */
    lv_canvas_fill_bg(canvas, LVGL_BACKGROUND, LV_OPA_COVER);

    /* Draw battery with color based on level (moved up 12px) */
    draw_battery_peripheral(canvas, state);

    /* Draw output status - Green if connected, Red if not */
    lv_draw_label_dsc_t status_label_dsc;
    if (state->connected) {
        init_label_dsc(&status_label_dsc, MARIO_PIPE_GREEN, &lv_font_montserrat_16,
                       LV_TEXT_ALIGN_RIGHT);
    } else {
        init_label_dsc(&status_label_dsc, MARIO_BRICK_RED, &lv_font_montserrat_16,
                       LV_TEXT_ALIGN_RIGHT);
    }

    canvas_draw_text(canvas, 0, 0, CANVAS_SIZE, &status_label_dsc,
                     state->connected ? LV_SYMBOL_WIFI : LV_SYMBOL_CLOSE);

    /* Rotate canvas */
    rotate_canvas(canvas);
}

static void set_battery_status(struct zmk_widget_status *widget,
                               struct battery_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging = state.usb_present;
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

    widget->state.battery = state.level;

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void battery_status_update_cb(struct battery_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
    return (struct battery_status_state){
        .level = zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
                            battery_status_update_cb, battery_status_get_state)

ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

static struct peripheral_status_state get_state(const zmk_event_t *_eh) {
    return (struct peripheral_status_state){.connected = zmk_split_bt_peripheral_is_connected()};
}

static void set_connection_status(struct zmk_widget_status *widget,
                                  struct peripheral_status_state state) {
    widget->state.connected = state.connected;

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void output_status_update_cb(struct peripheral_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_connection_status(widget, state); }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_peripheral_status, struct peripheral_status_state,
                            output_status_update_cb, get_state)
ZMK_SUBSCRIPTION(widget_peripheral_status, zmk_split_peripheral_status_changed);

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, 144, 72);
    lv_obj_t *top = lv_canvas_create(widget->obj);
    lv_obj_align(top, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_canvas_set_buffer(top, widget->cbuf, CANVAS_SIZE, CANVAS_SIZE, CANVAS_COLOR_FORMAT);

    lv_obj_t *art = lv_img_create(widget->obj);
    lv_image_set_src(art, &mountain);
    lv_image_set_rotation(art, 900);
    lv_image_set_pivot(art, 36, 72);
    lv_obj_align(art, LV_ALIGN_TOP_LEFT, 18, -36);

    sys_slist_append(&widgets, &widget->node);
    widget_battery_status_init();
    widget_peripheral_status_init();

    return 0;
}

lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }