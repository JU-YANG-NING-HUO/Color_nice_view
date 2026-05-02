# Copyright (c) 2021 The ZMK Contributors
# SPDX-License-Identifier: MIT

# Link pre-compiled static library for LPM009M360A display driver
# The library is compiled for ARM Cortex-M4 with hard-float ABI

if(CONFIG_LPM009M360A)
    zephyr_link_libraries(${CMAKE_CURRENT_SOURCE_DIR}/liblpm009m360a.a)
endif()