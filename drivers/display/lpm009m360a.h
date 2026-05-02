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
#ifndef LPM009M360A_DISPLAY_DRIVER_H__
#define LPM009M360A_DISPLAY_DRIVER_H__

#include <zephyr/kernel.h>

#define LPM009M360A_CMD_NO_UPDATE 0x00
#define LPM009M360A_CMD_BLINKING_BLACK 0x10
#define LPM009M360A_CMD_BLINKING_INVERSION 0x14
#define LPM009M360A_CMD_BLINKING_WHITE 0x18
#define LPM009M360A_CMD_ALL_CLEAR 0x20
#define LPM009M360A_CMD_VCOM 0x40
#define LPM009M360A_CMD_UPDATE 0x80

#endif /* LPM009M360A_DISPLAY_DRIVER_H__ */
