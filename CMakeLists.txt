# Copyright (c) 2020 The ZMK Contributors
# Copyright (c) 2026 Dele_XY
# SPDX-License-Identifier: MIT

# Only add drivers subdirectory if LPM009M360A is enabled
add_subdirectory_ifdef(CONFIG_LPM009M360A drivers/display)
