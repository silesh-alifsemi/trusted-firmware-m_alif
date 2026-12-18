/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/*
 * MRAM layout shared by the Alif RTSS cores. The target flash_layout.h
 * sets the size of each area and includes this file, which places them one
 * after the other in the MRAM region owned by the core:
 *
 *   BL2 (MCUboot)
 *   Secure image         primary slot
 *   Non-secure image     primary slot
 *   Non-secure storage   used by the non-secure image
 *   Secure image         secondary slot
 *   Non-secure image     secondary slot
 *   MCUboot scratch area
 *   Protected Storage
 *   Internal Trusted Storage
 *   OTP emulation and NV counters (two copies)
 *
 * The non-secure storage follows the non-secure image primary slot so that
 * one SAU region makes both non-secure. The scratch area is reserved for the
 * swap upgrade strategies of MCUboot, so that the layout does not change if
 * one of them is used. With a single image, the secure and non-secure images
 * share one slot.
 *
 * This file is also included by the linker scripts, so only the preprocessor
 * may be used here.
 */

#ifndef __FLASH_LAYOUT_COMMON_H__
#define __FLASH_LAYOUT_COMMON_H__

#include "platform_base_address.h"

#if !defined(ALIF_MRAM_REGION_OFFSET) || !defined(FLASH_TOTAL_SIZE) ||  \
    !defined(FLASH_AREA_BL2_SIZE) || !defined(FLASH_S_PARTITION_SIZE) || \
    !defined(FLASH_NS_PARTITION_SIZE) ||                                 \
    !defined(FLASH_NS_STORAGE_AREA_SIZE) ||                              \
    !defined(FLASH_AREA_SCRATCH_SIZE) || !defined(FLASH_PS_AREA_SIZE) || \
    !defined(FLASH_ITS_AREA_SIZE) ||                                     \
    !defined(FLASH_OTP_NV_COUNTERS_AREA_SIZE)
#error "The target flash_layout.h must define the size of every MRAM area"
#endif

/*
 * MRAM is programmed 128 bits at a time and has no erase operation. The
 * sector is a logical erase unit chosen by the flash driver.
 */
#define FLASH_AREA_IMAGE_SECTOR_SIZE    (0x1000)    /* 4 KB */
#define ALIF_MRAM_PROGRAM_UNIT          (0x10)      /* 16 bytes */

/* Start of the core's MRAM region, all the offsets below are relative to it */
#define FLASH_BASE_ADDRESS              (ALIF_MRAM_BASE + ALIF_MRAM_REGION_OFFSET)

#if (FLASH_S_PARTITION_SIZE > FLASH_NS_PARTITION_SIZE)
#define FLASH_MAX_PARTITION_SIZE        FLASH_S_PARTITION_SIZE
#else
#define FLASH_MAX_PARTITION_SIZE        FLASH_NS_PARTITION_SIZE
#endif

/*
 * Offset and size definitions of the flash partitions that are handled by the
 * bootloader.
 */
#define FLASH_AREA_BL2_OFFSET           (0x0)
#define FLASH_PRIMARY_SLOTS_OFFSET      (FLASH_AREA_BL2_OFFSET + FLASH_AREA_BL2_SIZE)

/* Non-secure storage, after the primary slots */
#define FLASH_NS_STORAGE_AREA_OFFSET    (FLASH_PRIMARY_SLOTS_OFFSET + \
                                         FLASH_S_PARTITION_SIZE + \
                                         FLASH_NS_PARTITION_SIZE)

#define FLASH_SECONDARY_SLOTS_OFFSET    (FLASH_NS_STORAGE_AREA_OFFSET + \
                                         FLASH_NS_STORAGE_AREA_SIZE)

#if !defined(MCUBOOT_IMAGE_NUMBER) || (MCUBOOT_IMAGE_NUMBER == 1)
/* Secure + Non-secure image primary slot */
#define FLASH_AREA_0_ID                 (1)
#define FLASH_AREA_0_OFFSET             (FLASH_PRIMARY_SLOTS_OFFSET)
#define FLASH_AREA_0_SIZE               (FLASH_S_PARTITION_SIZE + \
                                         FLASH_NS_PARTITION_SIZE)
/* Secure + Non-secure image secondary slot */
#define FLASH_AREA_2_ID                 (FLASH_AREA_0_ID + 1)
#define FLASH_AREA_2_OFFSET             (FLASH_SECONDARY_SLOTS_OFFSET)
#define FLASH_AREA_2_SIZE               (FLASH_S_PARTITION_SIZE + \
                                         FLASH_NS_PARTITION_SIZE)
#define FLASH_IMAGE_SLOTS_END           (FLASH_AREA_2_OFFSET + FLASH_AREA_2_SIZE)
/* Maximum number of image sectors supported by the bootloader */
#define MCUBOOT_MAX_IMG_SECTORS         ((FLASH_S_PARTITION_SIZE + \
                                          FLASH_NS_PARTITION_SIZE) / \
                                         FLASH_AREA_IMAGE_SECTOR_SIZE)
#elif (MCUBOOT_IMAGE_NUMBER == 2)
/* Secure image primary slot */
#define FLASH_AREA_0_ID                 (1)
#define FLASH_AREA_0_OFFSET             (FLASH_PRIMARY_SLOTS_OFFSET)
#define FLASH_AREA_0_SIZE               (FLASH_S_PARTITION_SIZE)
/* Non-secure image primary slot */
#define FLASH_AREA_1_ID                 (FLASH_AREA_0_ID + 1)
#define FLASH_AREA_1_OFFSET             (FLASH_AREA_0_OFFSET + FLASH_AREA_0_SIZE)
#define FLASH_AREA_1_SIZE               (FLASH_NS_PARTITION_SIZE)
/* Secure image secondary slot */
#define FLASH_AREA_2_ID                 (FLASH_AREA_1_ID + 1)
#define FLASH_AREA_2_OFFSET             (FLASH_SECONDARY_SLOTS_OFFSET)
#define FLASH_AREA_2_SIZE               (FLASH_S_PARTITION_SIZE)
/* Non-secure image secondary slot */
#define FLASH_AREA_3_ID                 (FLASH_AREA_2_ID + 1)
#define FLASH_AREA_3_OFFSET             (FLASH_AREA_2_OFFSET + FLASH_AREA_2_SIZE)
#define FLASH_AREA_3_SIZE               (FLASH_NS_PARTITION_SIZE)
#define FLASH_IMAGE_SLOTS_END           (FLASH_AREA_3_OFFSET + FLASH_AREA_3_SIZE)
/* Maximum number of image sectors supported by the bootloader */
#define MCUBOOT_MAX_IMG_SECTORS         (FLASH_MAX_PARTITION_SIZE / \
                                         FLASH_AREA_IMAGE_SECTOR_SIZE)
#else
#error "Only MCUBOOT_IMAGE_NUMBER 1 and 2 are supported!"
#endif

/* Scratch area, only used by the swap using scratch upgrade strategy */
#define FLASH_AREA_SCRATCH_ID           (FLASH_AREA_2_ID + MCUBOOT_IMAGE_NUMBER)
#define FLASH_AREA_SCRATCH_OFFSET       (FLASH_IMAGE_SLOTS_END)
#define MCUBOOT_STATUS_MAX_ENTRIES      (MCUBOOT_MAX_IMG_SECTORS)

/*
 * Offsets of the images in the combined secure and non-secure image made by
 * the image signing scripts, which is programmed in the primary slot.
 */
#define SECURE_IMAGE_OFFSET             (0x0)
#define SECURE_IMAGE_MAX_SIZE           FLASH_S_PARTITION_SIZE
#define NON_SECURE_IMAGE_OFFSET         (SECURE_IMAGE_OFFSET + \
                                         SECURE_IMAGE_MAX_SIZE)
#define NON_SECURE_IMAGE_MAX_SIZE       FLASH_NS_PARTITION_SIZE

/*
 * Secure storage areas, written at runtime by the secure image. The MPU maps
 * them as Device memory, in target_cfg.c for the secure image and in
 * boot_hal_bl2.c for BL2, the flash driver explains why.
 */
#define FLASH_STORAGE_AREA_OFFSET       (FLASH_AREA_SCRATCH_OFFSET + \
                                         FLASH_AREA_SCRATCH_SIZE)

#define FLASH_PS_AREA_OFFSET            (FLASH_STORAGE_AREA_OFFSET)
#define FLASH_ITS_AREA_OFFSET           (FLASH_PS_AREA_OFFSET + FLASH_PS_AREA_SIZE)
#define FLASH_OTP_NV_COUNTERS_AREA_OFFSET (FLASH_ITS_AREA_OFFSET + \
                                           FLASH_ITS_AREA_SIZE)
#define FLASH_OTP_NV_COUNTERS_SECTOR_SIZE FLASH_AREA_IMAGE_SECTOR_SIZE

#define FLASH_STORAGE_AREA_SIZE         (FLASH_PS_AREA_SIZE + FLASH_ITS_AREA_SIZE + \
                                         FLASH_OTP_NV_COUNTERS_AREA_SIZE)

#if ((FLASH_STORAGE_AREA_OFFSET + FLASH_STORAGE_AREA_SIZE) > FLASH_TOTAL_SIZE)
#error "The MRAM areas do not fit in the core's MRAM region!"
#endif

#if (((FLASH_AREA_BL2_SIZE % FLASH_AREA_IMAGE_SECTOR_SIZE) != 0) ||    \
     ((FLASH_S_PARTITION_SIZE % FLASH_AREA_IMAGE_SECTOR_SIZE) != 0) || \
     ((FLASH_NS_PARTITION_SIZE % FLASH_AREA_IMAGE_SECTOR_SIZE) != 0))
#error "BL2 and image partitions must be a multiple of the sector size!"
#endif

#if (((FLASH_NS_STORAGE_AREA_SIZE % FLASH_AREA_IMAGE_SECTOR_SIZE) != 0) || \
     ((FLASH_AREA_SCRATCH_SIZE % FLASH_AREA_IMAGE_SECTOR_SIZE) != 0))
#error "The non-secure storage and scratch areas must be a multiple of the sector size!"
#endif

#if (((FLASH_PS_AREA_SIZE % FLASH_AREA_IMAGE_SECTOR_SIZE) != 0) ||   \
     ((FLASH_PS_AREA_SIZE / FLASH_AREA_IMAGE_SECTOR_SIZE) == 0) ||   \
     ((FLASH_PS_AREA_SIZE / FLASH_AREA_IMAGE_SECTOR_SIZE) == 1) ||   \
     ((FLASH_PS_AREA_SIZE / FLASH_AREA_IMAGE_SECTOR_SIZE) == 3))
#error "PS area size should be a multiple of block size and total number of blocks can not be 0, 1 or 3."
#endif

#if (((FLASH_ITS_AREA_SIZE % FLASH_AREA_IMAGE_SECTOR_SIZE) != 0) ||  \
     ((FLASH_ITS_AREA_SIZE / FLASH_AREA_IMAGE_SECTOR_SIZE) == 0) ||  \
     ((FLASH_ITS_AREA_SIZE / FLASH_AREA_IMAGE_SECTOR_SIZE) == 1) ||  \
     ((FLASH_ITS_AREA_SIZE / FLASH_AREA_IMAGE_SECTOR_SIZE) == 3))
#error "ITS area size should be a multiple of block size and total number of blocks can not be 0, 1 or 3."
#endif

#if (((FLASH_OTP_NV_COUNTERS_AREA_SIZE % FLASH_AREA_IMAGE_SECTOR_SIZE) != 0) ||        \
     (FLASH_OTP_NV_COUNTERS_AREA_SIZE < (2 * FLASH_OTP_NV_COUNTERS_SECTOR_SIZE)) ||     \
     (((FLASH_OTP_NV_COUNTERS_AREA_SIZE / FLASH_OTP_NV_COUNTERS_SECTOR_SIZE) % 2) != 0))
#error "OTP/NV counters area should be an even number of sectors, at least 2."
#endif

/* Flash device used by BL2, the name is defined in Driver_Flash_MRAM.c */
#define FLASH_DEV_NAME                  Driver_FLASH0
#define TFM_HAL_FLASH_PROGRAM_UNIT      ALIF_MRAM_PROGRAM_UNIT

/*
 * Protected Storage (PS) Service definitions. The CMSIS driver takes offsets
 * from FLASH_BASE_ADDRESS.
 */
#define TFM_HAL_PS_FLASH_DRIVER         Driver_FLASH0
#define TFM_HAL_PS_FLASH_AREA_ADDR      FLASH_PS_AREA_OFFSET
#define TFM_HAL_PS_FLASH_AREA_SIZE      FLASH_PS_AREA_SIZE
#define PS_RAM_FS_SIZE                  TFM_HAL_PS_FLASH_AREA_SIZE
#define TFM_HAL_PS_SECTORS_PER_BLOCK    (1)
#define TFM_HAL_PS_PROGRAM_UNIT         ALIF_MRAM_PROGRAM_UNIT

/* Internal Trusted Storage (ITS) Service definitions */
#define TFM_HAL_ITS_FLASH_DRIVER        Driver_FLASH0
#define TFM_HAL_ITS_FLASH_AREA_ADDR     FLASH_ITS_AREA_OFFSET
#define TFM_HAL_ITS_FLASH_AREA_SIZE     FLASH_ITS_AREA_SIZE
#define ITS_RAM_FS_SIZE                 TFM_HAL_ITS_FLASH_AREA_SIZE
#define TFM_HAL_ITS_SECTORS_PER_BLOCK   (1)
#define TFM_HAL_ITS_PROGRAM_UNIT        ALIF_MRAM_PROGRAM_UNIT

/* OTP emulation and NV counters, the second half holds the backup copy */
#define OTP_NV_COUNTERS_FLASH_DEV       Driver_FLASH0
#define TFM_OTP_NV_COUNTERS_AREA_SIZE   (FLASH_OTP_NV_COUNTERS_AREA_SIZE / 2)
#define TFM_OTP_NV_COUNTERS_AREA_ADDR   FLASH_OTP_NV_COUNTERS_AREA_OFFSET
#define TFM_OTP_NV_COUNTERS_SECTOR_SIZE FLASH_OTP_NV_COUNTERS_SECTOR_SIZE
#define TFM_OTP_NV_COUNTERS_BACKUP_AREA_ADDR (TFM_OTP_NV_COUNTERS_AREA_ADDR + \
                                              TFM_OTP_NV_COUNTERS_AREA_SIZE)

#endif /* __FLASH_LAYOUT_COMMON_H__ */
