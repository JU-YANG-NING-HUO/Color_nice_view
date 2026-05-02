/*
 * Copyright (c) 2023 The ZMK Contributors
 * Copyright (c) 2026 Dele_XY
 * SPDX-License-Identifier: Apache-2.0
 *
 * Device registration wrapper for LPM009M360A display driver.
 * This file is only used when the static library does NOT include
 * device registration. If the static library already contains
 * DEVICE_DT_INST_DEFINE, this file should not be compiled.
 *
 * Note: The static library liblpm009m360a.a already contains the
 * complete driver including device registration, so this wrapper
 * is disabled to avoid multiple definition errors.
 */

/* This file is intentionally empty - the static library contains everything */
