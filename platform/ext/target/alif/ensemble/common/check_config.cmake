#-------------------------------------------------------------------------------
# Copyright (c) 2026 Analog Devices, Inc.
#
# SPDX-License-Identifier: BSD-3-Clause
#
#-------------------------------------------------------------------------------

# MRAM is programmed 128 bits at a time. Only the swap-move and
# overwrite-only upgrade strategies are supported, the flash layout reserves a
# scratch area but the swap-scratch strategy has not been tested.
tfm_invalid_config(BL2 AND NOT MCUBOOT_ALIGN_VAL EQUAL 16)
tfm_invalid_config(BL2 AND NOT (MCUBOOT_UPGRADE_STRATEGY STREQUAL "SWAP_USING_MOVE" OR
                                MCUBOOT_UPGRADE_STRATEGY STREQUAL "OVERWRITE_ONLY"))

# The memory layout and the image headers assume that MCUboot boots TF-M
tfm_invalid_config(NOT BL2)

# Only isolation level 1 is implemented
tfm_invalid_config(TFM_ISOLATION_LEVEL GREATER 1)

# The Firmware Update partition is not ported yet
tfm_invalid_config(TFM_PARTITION_FIRMWARE_UPDATE)
