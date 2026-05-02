/*
 *
 * Copyright (c) 2025 The ZMK Contributors
 * Copyright (c) 2026 Dele_XY
 * SPDX-License-Identifier: MIT
 *
 */

#include <lvgl.h>
#include <zmk/endpoints.h>

#define NICEVIEW_PROFILE_COUNT 5

#define CANVAS_SIZE 72
#define CANVAS_COLOR_FORMAT LV_COLOR_FORMAT_RGB565
#define CANVAS_BUF_SIZE                                                                            \
    LV_CANVAS_BUF_SIZE(CANVAS_SIZE, CANVAS_SIZE, LV_COLOR_FORMAT_GET_BPP(CANVAS_COLOR_FORMAT),     \
                       LV_DRAW_BUF_STRIDE_ALIGN)

/* Mario Color Palette - RGB565 format (16 bits per pixel: R5G6B5) */
#define MARIO_SKY_BLUE       lv_color_make(0x18, 0xE3, 0xFF)    /* Cyan/Sky blue */
#define MARIO_CLOUD_WHITE    lv_color_make(0xFF, 0xFF, 0xFF)    /* White */
#define MARIO_BRICK_RED      lv_color_make(0xE0, 0x40, 0x40)    /* Red */
#define MARIO_PIPE_GREEN     lv_color_make(0x40, 0xE0, 0x40)    /* Green */
#define MARIO_GOLD_YELLOW    lv_color_make(0xFF, 0xE0, 0x40)    /* Yellow */
#define MARIO_MARIO_RED      lv_color_make(0xE0, 0x40, 0x40)    /* Red */
#define MARIO_MARIO_BLUE     lv_color_make(0x40, 0x40, 0xE0)    /* Blue */
#define MARIO_BROWN          lv_color_make(0x80, 0x40, 0x20)    /* Brown */
#define MARIO_BLACK          lv_color_make(0x00, 0x00, 0x00)    /* Black */
#define MARIO_WHITE          lv_color_make(0xFF, 0xFF, 0xFF)    /* White */

/* Background colors */
#define LVGL_BACKGROUND      lv_color_make(0xFA, 0xEB, 0xD7)  /* Antique white #FAEBD7 */
#define LVGL_FOREGROUND      lv_color_make(0x22, 0x28, 0x31)  /* Dark gray #222831 */
#define WPM_BOX_BG           lv_color_make(0xE0, 0xF0, 0xE9)  /* Light green #e0f0e9 */
#define WPM_LINE_COLOR       lv_color_make(0xFF, 0x00, 0xFF)  /* Magenta #FF00FF */
#define WPM_TEXT_COLOR       lv_color_make(0x89, 0x78, 0x58)  /* Brown #897858 */
#define BATTERY_FRAME_COLOR  lv_color_make(0x28, 0x31, 0x49)  /* Dark blue #283149 */
#define OUTPUT_ICON_COLOR    lv_color_make(0xFF, 0x00, 0x00)  /* Red #FF0000 */

/* Status colors */
#define COLOR_BATTERY_HIGH   MARIO_PIPE_GREEN       /* Green for high battery */
#define COLOR_BATTERY_MID    MARIO_GOLD_YELLOW      /* Yellow for medium battery */
#define COLOR_BATTERY_LOW    MARIO_BRICK_RED        /* Red for low battery */
#define COLOR_CONNECTED      MARIO_PIPE_GREEN       /* Green for connected */
#define COLOR_DISCONNECTED   MARIO_BRICK_RED        /* Red for disconnected */
#define COLOR_CHARGING       MARIO_GOLD_YELLOW      /* Yellow for charging */
#define COLOR_WPM_GRAPH      MARIO_MARIO_RED        /* Red for WPM graph */
#define COLOR_LAYER_BG       MARIO_BRICK_RED        /* Red background for layer */

/* Bluetooth profile colors */
#define PROFILE_COLOR_1      lv_color_make(0x00, 0x19, 0x6B)  /* Dark blue #00196B */
#define PROFILE_COLOR_2      lv_color_make(0xFF, 0x4E, 0x45)  /* Red #FF4E45 */
#define PROFILE_COLOR_3      lv_color_make(0xFF, 0xF4, 0x91)  /* Light yellow #FFF491 */
#define PROFILE_COLOR_4      lv_color_make(0x00, 0x85, 0xA6)  /* Cyan #0085A6 */
#define PROFILE_COLOR_5      lv_color_make(0x78, 0x5E, 0x00)  /* Brown #785E00 */

struct status_state {
    uint8_t battery;
    bool charging;
#if !IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    struct zmk_endpoint_instance selected_endpoint;
    int active_profile_index;
    bool active_profile_connected;
    bool active_profile_bonded;
    bool profiles_connected[NICEVIEW_PROFILE_COUNT];
    bool profiles_bonded[NICEVIEW_PROFILE_COUNT];
    uint8_t layer_index;
    const char *layer_label;
    uint8_t wpm[10];
#else
    bool connected;
#endif
};

struct battery_status_state {
    uint8_t level;
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    bool usb_present;
#endif
};

void rotate_canvas(lv_obj_t *canvas);
void draw_battery(lv_obj_t *canvas, const struct status_state *state);
void init_label_dsc(lv_draw_label_dsc_t *label_dsc, lv_color_t color, const lv_font_t *font,
                    lv_text_align_t align);
void init_rect_dsc(lv_draw_rect_dsc_t *rect_dsc, lv_color_t bg_color);
void init_line_dsc(lv_draw_line_dsc_t *line_dsc, lv_color_t color, uint8_t width);
void init_arc_dsc(lv_draw_arc_dsc_t *arc_dsc, lv_color_t color, uint8_t width);

void canvas_draw_line(lv_obj_t *canvas, const lv_point_t points[], uint32_t point_cnt,
                      lv_draw_line_dsc_t *draw_dsc);
void canvas_draw_rect(lv_obj_t *canvas, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h,
                      lv_draw_rect_dsc_t *draw_dsc);
void canvas_draw_arc(lv_obj_t *canvas, lv_coord_t x, lv_coord_t y, lv_coord_t r,
                     int32_t start_angle, int32_t end_angle, lv_draw_arc_dsc_t *draw_dsc);
void canvas_draw_text(lv_obj_t *canvas, lv_coord_t x, lv_coord_t y, lv_coord_t max_w,
                      lv_draw_label_dsc_t *draw_dsc, const char *txt);
void canvas_draw_img(lv_obj_t *canvas, lv_coord_t x, lv_coord_t y, const lv_image_dsc_t *src,
                     lv_draw_image_dsc_t *draw_dsc);

/* Helper to get battery color based on level */
static inline lv_color_t get_battery_color(uint8_t level) {
    if (level >= 70) return COLOR_BATTERY_HIGH;
    if (level >= 30) return COLOR_BATTERY_MID;
    return COLOR_BATTERY_LOW;
}
