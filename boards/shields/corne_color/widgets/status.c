/*
 *
 * Copyright (c) 2025 The ZMK Contributors
 * Copyright (c) 2026 Dele_XY
 * SPDX-License-Identifier: MIT
 *
 */

#include <zephyr/kernel.h>
#include <string.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/display.h>
#include "status.h"
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/wpm_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/usb.h>
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/keymap.h>
#include <zmk/wpm.h>

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct output_status_state {
    struct zmk_endpoint_instance selected_endpoint;
    int active_profile_index;
    bool active_profile_connected;
    bool active_profile_bonded;
    bool profiles_connected[NICEVIEW_PROFILE_COUNT];
    bool profiles_bonded[NICEVIEW_PROFILE_COUNT];
};

struct layer_status_state {
    zmk_keymap_layer_index_t index;
    const char *label;
};

struct wpm_status_state {
    uint8_t wpm;
};

static void draw_top(lv_obj_t *widget, const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 0);

    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, OUTPUT_ICON_COLOR, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT);
    lv_draw_label_dsc_t label_dsc_wpm;
    init_label_dsc(&label_dsc_wpm, MARIO_BLACK, &lv_font_montserrat_14, LV_TEXT_ALIGN_RIGHT);
    lv_draw_rect_dsc_t rect_box_dsc;
    init_rect_dsc(&rect_box_dsc, MARIO_BLACK);
    lv_draw_rect_dsc_t rect_box_inner_dsc;
    init_rect_dsc(&rect_box_inner_dsc, LVGL_BACKGROUND);
    lv_draw_line_dsc_t line_dsc;
    init_line_dsc(&line_dsc, WPM_LINE_COLOR, 2);

    /* Fill background with Mario sky blue */
    lv_canvas_fill_bg(canvas, LVGL_BACKGROUND, LV_OPA_COVER);

    /* Draw battery with color based on level */
    draw_battery(canvas, state);

    /* Draw output status with LVGL built-in symbols */
    char output_text[10] = {};

    // Use BLE status if transport is NONE or BLE (show BLE profile status even when waiting)
    enum zmk_transport transport = state->selected_endpoint.transport;
    if (transport == ZMK_TRANSPORT_NONE) {
        transport = ZMK_TRANSPORT_BLE;  // Default to BLE display when no transport ready
    }

    switch (transport) {
    case ZMK_TRANSPORT_USB:
        strcat(output_text, LV_SYMBOL_USB);
        break;
    case ZMK_TRANSPORT_BLE:
        if (state->active_profile_bonded) {
            if (state->active_profile_connected) {
                // Connected: show checkmark in red
                init_label_dsc(&label_dsc, MARIO_BRICK_RED, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT);
                strcat(output_text, LV_SYMBOL_OK);
            } else {
                strcat(output_text, LV_SYMBOL_CLOSE);
            }
        } else {
            strcat(output_text, LV_SYMBOL_SETTINGS);
        }
        break;
    default:
        break;
    }

    canvas_draw_text(canvas, 0, 10, CANVAS_SIZE, &label_dsc, output_text);

    /* WPM Graph - compressed 10px */
    canvas_draw_rect(canvas, 0, 28, 72, 35, &rect_box_dsc);
    canvas_draw_rect(canvas, 2, 30, 68, 31, &rect_box_inner_dsc);

    char wpm_text[6] = {};
    snprintf(wpm_text, sizeof(wpm_text), "%d", state->wpm[9]);
    canvas_draw_text(canvas, 45, 55, 24, &label_dsc_wpm, wpm_text);

    int max = 0;
    int min = 256;

    for (int i = 0; i < 10; i++) {
        if (state->wpm[i] > max) {
            max = state->wpm[i];
        }
        if (state->wpm[i] < min) {
            min = state->wpm[i];
        }
    }

    int range = max - min;
    if (range == 0) {
        range = 1;
    }

    lv_point_t points[10];
    for (int i = 0; i < 10; i++) {
        points[i].x = 2 + i * 7;
        points[i].y = 58 - (state->wpm[i] - min) * 28 / range;
    }
    canvas_draw_line(canvas, points, 10, &line_dsc);

    /* Rotate canvas */
    rotate_canvas(canvas);
}

static void draw_middle(lv_obj_t *widget, const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 1);

    lv_draw_rect_dsc_t rect_bg_dsc;
    init_rect_dsc(&rect_bg_dsc, LVGL_BACKGROUND);

    /* Profile colors for each device */
    lv_color_t profile_colors[NICEVIEW_PROFILE_COUNT] = {
        PROFILE_COLOR_1, PROFILE_COLOR_2, PROFILE_COLOR_3, PROFILE_COLOR_4, PROFILE_COLOR_5};

    /* Selected colors for each profile: 1=red, 2=blue, 3=magenta, 4=black, 5=cyan */
    lv_color_t selected_colors[NICEVIEW_PROFILE_COUNT] = {
        lv_color_make(0xFF, 0x00, 0x00), /* Red */
        lv_color_make(0x00, 0x00, 0xFF), /* Blue */
        lv_color_make(0xFF, 0x00, 0xFF), /* Magenta */
        lv_color_make(0x00, 0x00, 0x00), /* Black */
        lv_color_make(0x00, 0xFF, 0xFF), /* Cyan */
    };

    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_montserrat_18, LV_TEXT_ALIGN_CENTER);
    lv_draw_label_dsc_t label_dsc_selected;
    init_label_dsc(&label_dsc_selected, lv_color_make(0xFF, 0xFF, 0xFF), &lv_font_montserrat_18,
                   LV_TEXT_ALIGN_CENTER);

    /* Fill background */
    lv_canvas_fill_bg(canvas, LVGL_BACKGROUND, LV_OPA_COVER);

    /* Draw circles with individual profile colors - moved up 3px */
    int circle_offsets[NICEVIEW_PROFILE_COUNT][2] = {
        {12, 11}, {60, 11}, {36, 30}, {12, 44}, {60, 44},
    };

    for (int i = 0; i < NICEVIEW_PROFILE_COUNT; i++) {
        bool selected = i == state->active_profile_index;
        lv_color_t color = profile_colors[i];

        /* Black border arc - 2 pixels wide, radius 11 */
        lv_draw_arc_dsc_t arc_border_dsc;
        init_arc_dsc(&arc_border_dsc, MARIO_BLACK, 2);

        lv_draw_arc_dsc_t arc_dsc;
        init_arc_dsc(&arc_dsc, color, 2);

        /* Selected inner circle - color based on profile index */
        lv_draw_arc_dsc_t arc_selected_dsc;
        init_arc_dsc(&arc_selected_dsc, selected_colors[i], 10);

        /* Always draw black border first */
        canvas_draw_arc(canvas, circle_offsets[i][0], circle_offsets[i][1], 11, 0, 360,
                        &arc_border_dsc);

        if (state->profiles_connected[i]) {
            /* Connected - full circle */
            canvas_draw_arc(canvas, circle_offsets[i][0], circle_offsets[i][1], 11, 0, 360,
                            &arc_dsc);
        } else if (state->profiles_bonded[i]) {
            /* Bonded but not connected - dashed circle */
            const int segments = 8;
            const int gap = 20;
            for (int j = 0; j < segments; ++j)
                canvas_draw_arc(canvas, circle_offsets[i][0], circle_offsets[i][1], 11,
                                360. / segments * j + gap / 2.0,
                                360. / segments * (j + 1) - gap / 2.0, &arc_dsc);
        }
        /* If not bonded, only border shows (empty circle) */

        if (selected) {
            canvas_draw_arc(canvas, circle_offsets[i][0], circle_offsets[i][1], 10, 0, 359,
                            &arc_selected_dsc);
        }

        char label[2];
        snprintf(label, sizeof(label), "%d", i + 1);
        canvas_draw_text(canvas, circle_offsets[i][0] - 8, circle_offsets[i][1] - 10, 16,
                         (selected ? &label_dsc_selected : &label_dsc), label);
    }

    /* Rotate canvas */
    rotate_canvas(canvas);
}

static void draw_bottom(lv_obj_t *widget, const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 2);

    /* Fill background with transparent - let middle canvas show through */
    lv_canvas_fill_bg(canvas, LVGL_BACKGROUND, LV_OPA_TRANSP);

    /* Draw layer at top of canvas (Y: 0-22) */
    lv_draw_rect_dsc_t rect_layer_dsc;
    init_rect_dsc(&rect_layer_dsc, lv_color_make(0xFF, 0x00, 0x00));
    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, MARIO_WHITE, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER);

    /* Layer box at top - Y: 0, height 22 */
    canvas_draw_rect(canvas, 0, 0, 72, 22, &rect_layer_dsc);

    if (state->layer_label == NULL || strlen(state->layer_label) == 0) {
        char text[10] = {};

        sprintf(text, "LAYER %i", state->layer_index);

        canvas_draw_text(canvas, 0, 5, 72, &label_dsc, text);
    } else {
        canvas_draw_text(canvas, 0, 5, 72, &label_dsc, state->layer_label);
    }

    /* Rotate canvas */
    rotate_canvas(canvas);
}

static void set_battery_status(struct zmk_widget_status *widget,
                               struct battery_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging = state.usb_present;
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

    widget->state.battery = state.level;

    draw_top(widget->obj, &widget->state);
}

static void battery_status_update_cb(struct battery_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
    const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);

    return (struct battery_status_state){
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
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

static void set_output_status(struct zmk_widget_status *widget,
                              const struct output_status_state *state) {
    widget->state.selected_endpoint = state->selected_endpoint;
    widget->state.active_profile_index = state->active_profile_index;
    widget->state.active_profile_connected = state->active_profile_connected;
    widget->state.active_profile_bonded = state->active_profile_bonded;
    for (int i = 0; i < NICEVIEW_PROFILE_COUNT; ++i) {
        widget->state.profiles_connected[i] = state->profiles_connected[i];
        widget->state.profiles_bonded[i] = state->profiles_bonded[i];
    }

    draw_top(widget->obj, &widget->state);
    draw_middle(widget->obj, &widget->state);
}

static void output_status_update_cb(struct output_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_output_status(widget, &state); }
}

static struct output_status_state output_status_get_state(const zmk_event_t *_eh) {
    struct output_status_state state = {
        .selected_endpoint = zmk_endpoint_get_selected(),
        .active_profile_index = zmk_ble_active_profile_index(),
        .active_profile_connected = zmk_ble_active_profile_is_connected(),
        .active_profile_bonded = !zmk_ble_active_profile_is_open(),
    };
    for (int i = 0; i < MIN(NICEVIEW_PROFILE_COUNT, ZMK_BLE_PROFILE_COUNT); ++i) {
        state.profiles_connected[i] = zmk_ble_profile_is_connected(i);
        state.profiles_bonded[i] = !zmk_ble_profile_is_open(i);
    }
    return state;
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_output_status, struct output_status_state,
                            output_status_update_cb, output_status_get_state)
ZMK_SUBSCRIPTION(widget_output_status, zmk_endpoint_changed);

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_output_status, zmk_usb_conn_state_changed);
#endif
#if defined(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(widget_output_status, zmk_ble_active_profile_changed);
#endif

static void set_layer_status(struct zmk_widget_status *widget, struct layer_status_state state) {
    widget->state.layer_index = state.index;
    widget->state.layer_label = state.label;

    draw_bottom(widget->obj, &widget->state);
}

static void layer_status_update_cb(struct layer_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_layer_status(widget, state); }
}

static struct layer_status_state layer_status_get_state(const zmk_event_t *eh) {
    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    return (struct layer_status_state){
        .index = index, .label = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index))};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_layer_status, struct layer_status_state, layer_status_update_cb,
                            layer_status_get_state)

ZMK_SUBSCRIPTION(widget_layer_status, zmk_layer_state_changed);

static void set_wpm_status(struct zmk_widget_status *widget, struct wpm_status_state state) {
    for (int i = 0; i < 9; i++) {
        widget->state.wpm[i] = widget->state.wpm[i + 1];
    }
    widget->state.wpm[9] = state.wpm;

    draw_top(widget->obj, &widget->state);
}

static void wpm_status_update_cb(struct wpm_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_wpm_status(widget, state); }
}

struct wpm_status_state wpm_status_get_state(const zmk_event_t *eh) {
    return (struct wpm_status_state){.wpm = zmk_wpm_get_state()};
};

ZMK_DISPLAY_WIDGET_LISTENER(widget_wpm_status, struct wpm_status_state, wpm_status_update_cb,
                            wpm_status_get_state)
ZMK_SUBSCRIPTION(widget_wpm_status, zmk_wpm_state_changed);

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
    // Initialize entire state structure to zero first
    memset(&widget->state, 0, sizeof(widget->state));

    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, 144, 72);
    lv_obj_t *top = lv_canvas_create(widget->obj);
    lv_obj_align(top, LV_ALIGN_TOP_RIGHT, 9, 0);
    lv_canvas_set_buffer(top, widget->cbuf, CANVAS_SIZE, CANVAS_SIZE, CANVAS_COLOR_FORMAT);
    lv_obj_t *middle = lv_canvas_create(widget->obj);
    lv_obj_align(middle, LV_ALIGN_TOP_LEFT, 9, 0);
    lv_canvas_set_buffer(middle, widget->cbuf2, CANVAS_SIZE, CANVAS_SIZE, CANVAS_COLOR_FORMAT);
    lv_obj_t *bottom = lv_canvas_create(widget->obj);
    lv_obj_align(bottom, LV_ALIGN_TOP_LEFT, -50, 0);
    lv_canvas_set_buffer(bottom, widget->cbuf3, CANVAS_SIZE, CANVAS_SIZE, CANVAS_COLOR_FORMAT);

    sys_slist_append(&widgets, &widget->node);
    widget_battery_status_init();
    widget_output_status_init();
    widget_layer_status_init();
    widget_wpm_status_init();

    // Draw initial state immediately instead of waiting for events
    struct battery_status_state battery_state = battery_status_get_state(NULL);
    set_battery_status(widget, battery_state);

    struct output_status_state output_state = output_status_get_state(NULL);
    set_output_status(widget, &output_state);

    struct layer_status_state layer_state = layer_status_get_state(NULL);
    set_layer_status(widget, layer_state);

    draw_top(widget->obj, &widget->state);
    draw_middle(widget->obj, &widget->state);
    draw_bottom(widget->obj, &widget->state);

    return 0;
}

lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }