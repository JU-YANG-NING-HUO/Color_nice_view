/*
 *
 * Copyright (c) 2025 The ZMK Contributors
 * Copyright (c) 2026 Dele_XY
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>
#include "util.h"

struct zmk_widget_coordinate_status {
    sys_snode_t node;
    lv_obj_t *obj;
    uint8_t cbuf[CANVAS_BUF_SIZE];
    struct coordinate_status_state state;
};

struct coordinate_status_state {
    uint8_t row;
    uint8_t col;
    bool active;
};

int zmk_widget_coordinate_status_init(struct zmk_widget_coordinate_status *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_coordinate_status_obj(struct zmk_widget_coordinate_status *widget);