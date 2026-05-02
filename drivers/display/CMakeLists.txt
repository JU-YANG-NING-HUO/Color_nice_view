# Copyright (c) 2021 The ZMK Contributors
# SPDX-License-Identifier: MIT

zephyr_library_amend()

# Link pre-compiled static library for LPM009M360A display driver
zephyr_library_sources_ifdef(CONFIG_LPM009M360A ${CMAKE_CURRENT_SOURCE_DIR}/liblpm009m360a.a)
