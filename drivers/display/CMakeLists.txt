# Copyright (c) 2021 The ZMK Contributors
# Copyright (c) 2026 Dele_XY
# SPDX-License-Identifier: MIT

# Link pre-compiled static library for LPM009M360A display driver
# Use whole-archive to ensure device registration symbols are included
zephyr_link_libraries(--whole-archive ${CMAKE_CURRENT_SOURCE_DIR}/liblpm009m360a.a --no-whole-archive)
