#-------------------------------------------------------------------------------
# Copyright (c) 2026 Analog Devices, Inc.
#
# SPDX-License-Identifier: BSD-3-Clause
#
#-------------------------------------------------------------------------------

# Platform-specific configurations
set(CONFIG_TFM_USE_TRUSTZONE            ON)
set(TFM_MULTI_CORE_TOPOLOGY             OFF)
set(PLATFORM_HAS_FIRMWARE_UPDATE_SUPPORT ON)

# MRAM is programmed 128 bits at a time, and the flash driver erases it by
# writing zeros
set(MCUBOOT_ALIGN_VAL                   16          CACHE STRING    "align option for mcuboot and build image with imgtool [1, 2, 4, 8, 16, 32]")
set(MCUBOOT_ERASED_VAL                  0           CACHE STRING    "Value read back from erased flash, used by imgtool to pad the images [0, 0xff]")

# The swap-move strategy needs no scratch area. It reserves the end of each
# primary slot for the image trailer and for the sector the image is moved
# into, the trailer size also covers the image TLVs. See region_defs.h.
set(MCUBOOT_UPGRADE_STRATEGY            "SWAP_USING_MOVE" CACHE STRING "Upgrade strategy for images")
if(MCUBOOT_UPGRADE_STRATEGY STREQUAL "SWAP_USING_MOVE")
    set(BL2_TRAILER_SIZE                0x3400      CACHE STRING    "Trailer size")
endif()

# The vector tables follow the image header and must be 2 KB aligned
set(BL2_HEADER_SIZE                     0x800       CACHE STRING    "Header size")
