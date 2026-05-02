/*
 * Copyright (c) 2023 Taisheng WANG <wstrn66@gmail.com>
 * Copyright (c) 2026 Dele_XY
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * IMPORTANT: This software is provided for personal, non-commercial use only.
 * Commercial use, including selling products based on this software, is
 * strictly prohibited without explicit written permission from the author.
 */

#define DT_DRV_COMPAT jdi_lpm009m360a

#include "lpm009m360a.h"

#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/pm/device.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <string.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(display_lpm009m360a, CONFIG_DISPLAY_LOG_LEVEL);

#define LPM009M360A_RESET_TIME K_MSEC(1)

/* ======================== Device Data & Config ======================== */
struct lpm009m360a_data {
    uint8_t buf[36 * 144]; /* 持久化显存 (4-bit模式下 72/2 * 144) */
    struct k_mutex spi_lock;
    bool vcom_state;
    bool vcom_updated;      /* 标记主刷新是否已经处理了VCOM */
    int64_t last_vcom_tick; /* 记录上次翻转VCOM的精确时间，防止高频刷新导致发灰 */
};

struct lpm009m360a_config {
    struct spi_dt_spec bus;
    struct gpio_dt_spec extcomin;
    struct gpio_dt_spec disp;
    uint16_t height;
    uint16_t width;
    int rotation;
    int reverse;
    uint8_t color_mode;
};

/* ======================== 1. SPI 通信底层 ======================== */
static inline int lpm009m360a_cmd(const struct device *dev, uint8_t cmd, uint8_t arg) {
    const struct lpm009m360a_config *config = dev->config;
    uint8_t buf[2] = {cmd, arg};
    struct spi_buf tx_buf = {.buf = buf, .len = 2};
    struct spi_buf_set tx_bufs = {.buffers = &tx_buf, .count = 1};
    return spi_write_dt(&config->bus, &tx_bufs);
}

/* ======================== 2. 数据转换与显存维护 ======================== */
static inline uint8_t rgb565_to_jdi_fast(uint16_t px) {
    /* 极致优化：无分支位运算，R>=16, G>=32, B>=16 */
    uint8_t r = (px >> 11) & 0x1F;
    uint8_t g = (px >> 5) & 0x3F;
    uint8_t b = px & 0x1F;
    return ((r >> 4) << 3) | ((g >> 5) << 2) | ((b >> 4) << 1);
}

#define PX16(buf, x, y, w)                                                                         \
    ((uint16_t)(buf)[((uint32_t)(y) * (w) + (x)) * 2] |                                            \
     ((uint16_t)(buf)[((uint32_t)(y) * (w) + (x)) * 2 + 1] << 8))

static void update_fb_region(const struct lpm009m360a_config *config, const uint8_t *src,
                             uint16_t sx, uint16_t sy, uint16_t sw, uint16_t sh, uint16_t src_pitch,
                             uint8_t *fb, uint16_t *y_min, uint16_t *y_max) {
    const uint16_t W = config->width;
    const uint16_t H = config->height;
    const uint16_t W_HALF = W / 2;
    const uint8_t reverse_mask = config->reverse ? 0x0E : 0x00;

    *y_min = H;
    *y_max = 0;

    for (uint16_t row = 0; row < sh; row++) {
        for (uint16_t col = 0; col < sw; col++) {
            uint16_t px = PX16(src, col, row, src_pitch);
            uint8_t jdi_color = rgb565_to_jdi_fast(px) ^ reverse_mask;

            uint16_t x = sx + col;
            uint16_t y = sy + row;
            uint16_t hw_x, hw_y;

            switch (config->rotation) {
            case 0:
                hw_x = x;
                hw_y = y;
                break;
            case 1:
                hw_x = y;
                hw_y = H - 1 - x;
                break;
            case 2:
                hw_x = W - 1 - x;
                hw_y = H - 1 - y;
                break;
            case 3:
                hw_x = W - 1 - y;
                hw_y = x;
                break;
            default:
                continue;
            }

            if (hw_x >= W || hw_y >= H)
                continue;

            if (hw_y < *y_min)
                *y_min = hw_y;
            if (hw_y > *y_max)
                *y_max = hw_y;

            uint16_t byte_idx = (hw_y * W_HALF) + (hw_x >> 1);
            if (hw_x & 1) {
                fb[byte_idx] = (fb[byte_idx] & 0xF0) | jdi_color;
            } else {
                fb[byte_idx] = (fb[byte_idx] & 0x0F) | (jdi_color << 4);
            }
        }
    }
}

/* ======================== 3. 屏幕电源控制 ======================== */
static int lpm009m360a_exit_sleep(const struct device *dev) {
    const struct lpm009m360a_config *config = dev->config;
    if (config->disp.port)
        gpio_pin_set_dt(&config->disp, 1);
    k_sleep(LPM009M360A_RESET_TIME);
    return 0;
}

static int lpm009m360a_sleep(const struct device *dev) {
    const struct lpm009m360a_config *config = dev->config;
    if (config->disp.port)
        gpio_pin_set_dt(&config->disp, 0);
    return 0;
}

static int lpm009m360a_reset_display(const struct device *dev) {
    struct lpm009m360a_data *data = dev->data;
    const struct lpm009m360a_config *config = dev->config;

    k_mutex_lock(&data->spi_lock, K_FOREVER);
    uint8_t cmd = LPM009M360A_CMD_ALL_CLEAR | (data->vcom_state ? LPM009M360A_CMD_VCOM : 0);
    data->vcom_state = !data->vcom_state;
    data->last_vcom_tick = k_uptime_get(); /* 清屏时刷新时间戳 */
    data->vcom_updated = true;

    int ret = lpm009m360a_cmd(dev, cmd, 0);
    spi_release_dt(&config->bus);
    k_mutex_unlock(&data->spi_lock);
    return ret;
}

/* ======================== 4. 核心刷新：防残影 + 智能VCOM ======================== */
static int refresh_display_unlocked(const struct device *dev, uint16_t y_min, uint16_t y_max) {
    const struct lpm009m360a_config *config = dev->config;
    struct lpm009m360a_data *data = dev->data;
    int ret = 0;

    const uint16_t W_HALF = config->width / 2;
    const uint16_t line_len = 2 + W_HALF;

    /* ★ 核心逻辑：基于时间戳的 VCOM 控制 */
    int64_t now = k_uptime_get();
    bool need_vcom = (now - data->last_vcom_tick >= CONFIG_LPM009M360A_VCOM_INTERVAL_MS);

    uint8_t update_cmd = LPM009M360A_CMD_UPDATE | (config->color_mode << 3);

    /* 只有距离上次超过规定时间(如1秒)，才顺带翻转 VCOM，防止60fps时疯狂翻转导致屏幕发灰 */
    if (need_vcom) {
        update_cmd |= (data->vcom_state ? LPM009M360A_CMD_VCOM : 0);
        data->vcom_state = !data->vcom_state;
        data->last_vcom_tick = now;
        data->vcom_updated = true; /* 通知后台 VCOM 线程：我已经做过了 */
    }

    /* 逐行发送：配合设备树的 SPI_HOLD_ON_CS，无额外 CS 切换开销，且时序最稳定 */
    uint8_t line_buf[line_len];
    struct spi_buf spi_tx_buf = {.buf = line_buf, .len = line_len};
    struct spi_buf_set spi_tx_bufs = {.buffers = &spi_tx_buf, .count = 1};

    for (uint16_t i = y_min; i <= y_max; i++) {
        line_buf[0] = update_cmd;
        line_buf[1] = (uint8_t)(i + 1);
        memcpy(&line_buf[2], &data->buf[i * W_HALF], W_HALF);

        ret = spi_write_dt(&config->bus, &spi_tx_bufs);
        if (ret < 0)
            break;
    }

    /* 发送结束帧 */
    uint8_t tail_cmd[2] = {LPM009M360A_CMD_NO_UPDATE, 0};
    lpm009m360a_cmd(dev, tail_cmd[0], tail_cmd[1]);

    spi_release_dt(&config->bus); /* 必须显式释放，因为设备树配置了 SPI_LOCK_ON */
    return ret;
}

/* ======================== 5. 软件 VCOM 保底线程 ======================== */
#if IS_ENABLED(CONFIG_LPM009M360A_USE_VCOM_THREAD)
K_THREAD_STACK_DEFINE(lpm_vcom_stack, CONFIG_LPM009M360A_VCOM_THREAD_STACK_SIZE);
struct k_thread lpm_vcom_thread;

static void lpm009m360a_vcom_toggle(void *p1, void *p2, void *p3) {
    const struct device *dev = p1;
    struct lpm009m360a_data *data = dev->data;
    const struct lpm009m360a_config *config = dev->config;

    while (1) {
        k_msleep(CONFIG_LPM009M360A_VCOM_INTERVAL_MS);

        /* 如果主刷新已经顺带翻转了 VCOM，则直接跳过，避免无意义的抢锁和 SPI 操作 */
        if (data->vcom_updated) {
            data->vcom_updated = false;
            continue;
        }

        /* 只有画面静止时，才会走到这里维持液晶寿命 */
        k_mutex_lock(&data->spi_lock, K_FOREVER);
        uint8_t cmd = LPM009M360A_CMD_NO_UPDATE | (data->vcom_state ? LPM009M360A_CMD_VCOM : 0);
        data->vcom_state = !data->vcom_state;
        data->last_vcom_tick = k_uptime_get();

        lpm009m360a_cmd(dev, cmd, 0);
        spi_release_dt(&config->bus);
        k_mutex_unlock(&data->spi_lock);
    }
}
#endif

/* ======================== 6. Zephyr Display API ======================== */
static int lpm009m360a_blanking_on(const struct device *dev) { return lpm009m360a_sleep(dev); }
static int lpm009m360a_blanking_off(const struct device *dev) {
    return lpm009m360a_exit_sleep(dev);
}

static int lpm009m360a_read(const struct device *dev, const uint16_t x, const uint16_t y,
                            const struct display_buffer_descriptor *desc, void *buf) {
    return -ENOTSUP;
}

static int lpm009m360a_write(const struct device *dev, const uint16_t x, const uint16_t y,
                             const struct display_buffer_descriptor *desc, const void *buf) {
    struct lpm009m360a_data *data = dev->data;
    const struct lpm009m360a_config *config = dev->config;

    if (buf == NULL || desc == NULL)
        return -EINVAL;

    uint16_t y_min, y_max;

    /* ★ 将高强度的显存计算放入锁内，彻底杜绝并发导致的花屏和半字节残影 */
    k_mutex_lock(&data->spi_lock, K_FOREVER);

    update_fb_region(config, (const uint8_t *)buf, x, y, desc->width, desc->height, desc->pitch,
                     data->buf, &y_min, &y_max);

    int ret = 0;
    if (y_min <= y_max) {
        ret = refresh_display_unlocked(dev, y_min, y_max);
    } else {
        spi_release_dt(&config->bus); /* 没有实际刷新发生，也要释放 SPI 锁 */
    }

    k_mutex_unlock(&data->spi_lock);
    return ret;
}

static void *lpm009m360a_get_framebuffer(const struct device *dev) { return NULL; }

static void lpm009m360a_get_capabilities(const struct device *dev,
                                         struct display_capabilities *capabilities) {
    const struct lpm009m360a_config *config = dev->config;
    memset(capabilities, 0, sizeof(struct display_capabilities));

    if (config->rotation == 1 || config->rotation == 3) {
        capabilities->x_resolution = config->height;
        capabilities->y_resolution = config->width;
    } else {
        capabilities->x_resolution = config->width;
        capabilities->y_resolution = config->height;
    }

    capabilities->supported_pixel_formats = PIXEL_FORMAT_RGB_565;
    capabilities->current_pixel_format = PIXEL_FORMAT_RGB_565;

    if (config->rotation == 0)
        capabilities->current_orientation = DISPLAY_ORIENTATION_NORMAL;
    else if (config->rotation == 1)
        capabilities->current_orientation = DISPLAY_ORIENTATION_ROTATED_90;
    else if (config->rotation == 2)
        capabilities->current_orientation = DISPLAY_ORIENTATION_ROTATED_180;
    else if (config->rotation == 3)
        capabilities->current_orientation = DISPLAY_ORIENTATION_ROTATED_270;
}

static int lpm009m360a_set_pixel_format(const struct device *dev,
                                        const enum display_pixel_format pixel_format) {
    return (pixel_format == PIXEL_FORMAT_RGB_565) ? 0 : -ENOTSUP;
}

static int lpm009m360a_set_orientation(const struct device *dev,
                                       const enum display_orientation orientation) {
    return -ENOTSUP;
}

/* ======================== 7. 初始化 ======================== */
static int lpm009m360a_init(const struct device *dev) {
    LOG_INF("LPM009M360A initializing (Ultimate Stable Version)");
    const struct lpm009m360a_config *config = dev->config;
    struct lpm009m360a_data *data = dev->data;
    int ret;

    if (config->extcomin.port) {
        ret = gpio_pin_configure_dt(&config->extcomin, GPIO_OUTPUT_INACTIVE);
        if (ret)
            return ret;
    }
    if (config->disp.port) {
        ret = gpio_pin_configure_dt(&config->disp, GPIO_OUTPUT);
        if (ret)
            return ret;
    }

    k_mutex_init(&data->spi_lock);
    data->vcom_state = false;
    data->vcom_updated = false;
    data->last_vcom_tick = k_uptime_get(); /* 初始化时间戳 */
    memset(data->buf, 0, sizeof(data->buf));

#if IS_ENABLED(CONFIG_LPM009M360A_USE_VCOM_THREAD)
    k_thread_create(&lpm_vcom_thread, lpm_vcom_stack, K_THREAD_STACK_SIZEOF(lpm_vcom_stack),
                    lpm009m360a_vcom_toggle, (void *)dev, NULL, NULL,
                    CONFIG_LPM009M360A_VCOM_THREAD_PRIO, 0, K_NO_WAIT);
    k_thread_name_set(&lpm_vcom_thread, "lpm_vcom");
#endif

    lpm009m360a_reset_display(dev);
    LOG_INF("LPM009M360A initialized successfully");
    return 0;
}

/* ======================== 8. 驱动注册与电源管理 ======================== */
#ifdef CONFIG_PM_DEVICE
static int lpm009m360a_pm_action(const struct device *dev, enum pm_device_action action) {
    switch (action) {
    case PM_DEVICE_ACTION_RESUME:
        return lpm009m360a_exit_sleep(dev);
    case PM_DEVICE_ACTION_SUSPEND:
        return lpm009m360a_sleep(dev);
    case PM_DEVICE_ACTION_TURN_ON:
        return lpm009m360a_exit_sleep(dev);
    default:
        return -ENOTSUP;
    }
}
#endif

static const struct display_driver_api lpm009m360a_api = {
    .blanking_on = lpm009m360a_blanking_on,
    .blanking_off = lpm009m360a_blanking_off,
    .write = lpm009m360a_write,
    .read = lpm009m360a_read,
    .get_framebuffer = lpm009m360a_get_framebuffer,
    .get_capabilities = lpm009m360a_get_capabilities,
    .set_pixel_format = lpm009m360a_set_pixel_format,
    .set_orientation = lpm009m360a_set_orientation,
};

/* ======================== 9. 实例化宏 ======================== */
#define LPM009M360A_INIT(inst)                                                                     \
    static const struct lpm009m360a_config lpm009m360a_config_##inst = {                           \
        .bus = SPI_DT_SPEC_INST_GET(                                                               \
            inst, SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_HOLD_ON_CS | SPI_LOCK_ON, 0),         \
        .extcomin = GPIO_DT_SPEC_INST_GET_OR(inst, extcomin_gpios, {0}),                           \
        .disp = GPIO_DT_SPEC_INST_GET_OR(inst, disp_gpios, {0}),                                   \
        .width = DT_INST_PROP(inst, width),                                                        \
        .height = DT_INST_PROP(inst, height),                                                      \
        .color_mode = DT_INST_PROP(inst, color_mode),                                              \
        .rotation = DT_INST_PROP(inst, rotation),                                                  \
        .reverse = DT_INST_PROP(inst, reverse),                                                    \
    };                                                                                             \
    static struct lpm009m360a_data lpm009m360a_data_##inst = {0};                                  \
    PM_DEVICE_DT_INST_DEFINE(inst, lpm009m360a_pm_action);                                         \
    DEVICE_DT_INST_DEFINE(inst, lpm009m360a_init, PM_DEVICE_DT_INST_GET(inst),                     \
                          &lpm009m360a_data_##inst, &lpm009m360a_config_##inst, POST_KERNEL,       \
                          CONFIG_LPM009M360A_INIT_PRIORITY, &lpm009m360a_api);

DT_INST_FOREACH_STATUS_OKAY(LPM009M360A_INIT)