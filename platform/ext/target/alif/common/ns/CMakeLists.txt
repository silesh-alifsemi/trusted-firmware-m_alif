#-------------------------------------------------------------------------------
# Copyright (c) 2026 Analog Devices, Inc.
#
# SPDX-License-Identifier: BSD-3-Clause
#
#-------------------------------------------------------------------------------

# This file is installed as platform/CMakeLists.txt in the TF-M artifacts. It
# builds the platform part of a non-secure application from the installed
# files.

cmake_policy(SET CMP0076 NEW)

add_library(platform_ns)

target_sources(platform_ns
    PRIVATE
        device/source/startup_alif.c
        device/source/system_alif.c
        cmsis_drivers/Driver_USART.c
)

target_include_directories(platform_ns
    PUBLIC
        include
        device/include
        ext/cmsis/Include
        ext/cmsis/Include/m-profile
        ext/common
)

target_include_directories(platform_region_defs
    INTERFACE
        partition
        device/include
)
