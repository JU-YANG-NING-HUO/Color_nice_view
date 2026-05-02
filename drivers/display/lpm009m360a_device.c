/*
 * Copyright (c) 2023 The ZMK Contributors
 * Copyright (c) 2026 Dele_XY
 * SPDX-License-Identifier: Apache-2.0
 *
 * Device registration wrapper for LPM009M360A display driver.
 * This file registers the device with Zephyr's device model.
 */

#define DT_DRV_COMPAT jdi_lpm009m360a

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>

/* External functions from static library */
extern int lpm009m360a_init(const struct device *dev);
extern int lpm009m360a_write(const struct device *dev, const uint16_t x, const uint16_t y,
                             const struct display_buffer_descriptor *desc, const void *buf);
extern int lpm009m360a_blanking_on(const struct device *dev);
extern int lpm009m360a_blanking_off(const struct device *dev);
extern void lpm009m360a_get_capabilities(const struct device *dev,
                                          struct display_capabilities *caps);
extern int lpm009m360a_set_pixel_format(const struct device *dev,
                                         const enum display_pixel_format pf);
extern int lpm009m360a_set_orientation(const struct device *dev,
                                        const enum display_orientation orientation);

static const struct display_driver_api lpm009m360a_api = {
    .blanking_on = lpm009m360a_blanking_on,
    .blanking_off = lpm009m360a_blanking_off,
    .write = lpm009m360a_write,
    .get_capabilities = lpm009m360a_get_capabilities,
    .set_pixel_format = lpm009m360a_set_pixel_format,
    .set_orientation = lpm009m360a_set_orientation,
};

#define LPM009M360A_DEFINE(inst)                                                \
    DEVICE_DT_INST_DEFINE(inst, lpm009m360a_init, NULL, NULL, NULL,            \
                          POST_KERNEL, CONFIG_DISPLAY_INIT_PRIORITY,            \
                          &lpm009m360a_api);

DT_INST_FOREACH_STATUS_OKAY(LPM009M360A_DEFINE)
