# Copyright (c) 2021 The ZMK Contributors
# Copyright (c) 2026 Dele_XY
# SPDX-License-Identifier: MIT

zephyr_library()

# Link pre-compiled static library for LPM009M360A display driver
zephyr_library_sources(lpm009m360a_device.c)
zephyr_link_libraries(${CMAKE_CURRENT_SOURCE_DIR}/liblpm009m360a.a)
