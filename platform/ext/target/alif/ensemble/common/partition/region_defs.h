/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#ifndef __REGION_DEFS_H__
#define __REGION_DEFS_H__

#include "flash_layout.h"
#include "platform_base_address.h"

#ifdef ENABLE_HEAP
#define S_HEAP_SIZE             (0x0000200)
#endif

#define BL2_HEAP_SIZE           (0x0001000)
#define BL2_MSP_STACK_SIZE      (0x0001800)

#define S_MSP_STACK_SIZE        (0x0000800)
#define S_PSP_STACK_SIZE        (0x0000800)

#define NS_HEAP_SIZE            (0x0001000)
#define NS_STACK_SIZE           (0x0001000)

/* 16 processor exceptions and ALIF_NUM_IRQS interrupts */
#define S_CODE_VECTOR_TABLE_SIZE    (0x7C0)

/* The secure image is followed by the non-secure image in MRAM */
#define S_IMAGE_PRIMARY_PARTITION_OFFSET   (FLASH_AREA_0_OFFSET)
#define NS_IMAGE_PRIMARY_PARTITION_OFFSET  (FLASH_AREA_0_OFFSET + \
                                            FLASH_S_PARTITION_SIZE)

/*
 * With a single MCUboot image the secure and non-secure images share one
 * trailer at the end of the non-secure image.
 */
#if !defined(MCUBOOT_IMAGE_NUMBER) || (MCUBOOT_IMAGE_NUMBER == 1)
#define IMAGE_S_CODE_SIZE   (FLASH_S_PARTITION_SIZE - BL2_HEADER_SIZE)
#else
#define IMAGE_S_CODE_SIZE   (FLASH_S_PARTITION_SIZE - BL2_HEADER_SIZE - \
                             BL2_TRAILER_SIZE)
#endif
#define IMAGE_NS_CODE_SIZE  (FLASH_NS_PARTITION_SIZE - BL2_HEADER_SIZE - \
                             BL2_TRAILER_SIZE)

#ifdef MCUBOOT_SWAP_USING_MOVE
/*
 * With the swap-move strategy, the image, including its TLVs, may not use the
 * last sectors of the primary slot: they hold the image trailer, i.e. three
 * status entries per sector and five flag and magic fields, each written as
 * one MRAM program unit, and one free sector that MCUboot moves the image
 * into.
 */
#define ALIF_BOOT_TRAILER_SIZE   ((MCUBOOT_STATUS_MAX_ENTRIES * 3 + 5) * \
                                  ALIF_MRAM_PROGRAM_UNIT)
#define ALIF_SWAP_MOVE_RESERVED  ((((ALIF_BOOT_TRAILER_SIZE + \
                                    FLASH_AREA_IMAGE_SECTOR_SIZE - 1) / \
                                   FLASH_AREA_IMAGE_SECTOR_SIZE) + 1) * \
                                 FLASH_AREA_IMAGE_SECTOR_SIZE)
/* Space left for the image TLVs */
#define ALIF_IMAGE_TLV_AREA_SIZE (0x400)

#if (BL2_TRAILER_SIZE < (ALIF_SWAP_MOVE_RESERVED + ALIF_IMAGE_TLV_AREA_SIZE))
#error "BL2_TRAILER_SIZE is too small for the swap-move upgrade strategy"
#endif
#endif /* MCUBOOT_SWAP_USING_MOVE */

#define S_CODE_START    (FLASH_BASE_ADDRESS + S_IMAGE_PRIMARY_PARTITION_OFFSET + \
                         BL2_HEADER_SIZE)
#define S_CODE_SIZE     (IMAGE_S_CODE_SIZE)
#define S_CODE_LIMIT    (S_CODE_START + S_CODE_SIZE - 1)

#define S_DATA_START    (ALIF_DTCM_BASE)
#define S_DATA_SIZE     (S_DATA_OVERALL_SIZE)
#define S_DATA_LIMIT    (S_DATA_START + S_DATA_SIZE - 1)

#define NS_CODE_START   (FLASH_BASE_ADDRESS + NS_IMAGE_PRIMARY_PARTITION_OFFSET + \
                         BL2_HEADER_SIZE)
#define NS_CODE_SIZE    (IMAGE_NS_CODE_SIZE)
#define NS_CODE_LIMIT   (NS_CODE_START + NS_CODE_SIZE - 1)

#define NS_DATA_START   (ALIF_DTCM_BASE + S_DATA_OVERALL_SIZE)
#define NS_DATA_SIZE    (ALIF_DTCM_SIZE - S_DATA_OVERALL_SIZE)
#define NS_DATA_LIMIT   (NS_DATA_START + NS_DATA_SIZE - 1)

/* The DTCM gate unit sets the security of the DTCM by blocks */
#if ((S_DATA_OVERALL_SIZE % ALIF_DTGU_BLOCK_SIZE) != 0) || \
    ((ALIF_DTCM_SIZE % ALIF_DTGU_BLOCK_SIZE) != 0)
#error "The secure data must end on a DTCM gate unit block boundary"
#endif

/* Non-secure image primary slot */
#define NS_PARTITION_START  (FLASH_BASE_ADDRESS + NS_IMAGE_PRIMARY_PARTITION_OFFSET)
#define NS_PARTITION_SIZE   (FLASH_NS_PARTITION_SIZE)

#ifdef BL2
/* BL2 runs from the start of MRAM and uses the secure data area */
#define BL2_CODE_START      (FLASH_BASE_ADDRESS + FLASH_AREA_BL2_OFFSET)
#define BL2_CODE_SIZE       (FLASH_AREA_BL2_SIZE)
#define BL2_CODE_LIMIT      (BL2_CODE_START + BL2_CODE_SIZE - 1)

#define BL2_DATA_START      (S_DATA_START)
#define BL2_DATA_SIZE       (S_DATA_SIZE)
#define BL2_DATA_LIMIT      (BL2_DATA_START + BL2_DATA_SIZE - 1)

/* The secondary slots of the secure and non-secure images */
#define SECONDARY_PARTITION_START   (FLASH_BASE_ADDRESS + FLASH_AREA_2_OFFSET)
#define SECONDARY_PARTITION_SIZE    (FLASH_S_PARTITION_SIZE + \
                                     FLASH_NS_PARTITION_SIZE)
#endif /* BL2 */

/*
 * The vector tables are at the start of the code, VTOR needs them aligned to
 * their size rounded up to a power of two.
 */
#if ((S_CODE_START % 0x800) != 0) || ((NS_CODE_START % 0x800) != 0)
#error "The vector tables must be 2 KB aligned"
#endif

/* Shared data area between the bootloader and the runtime firmware */
#define BOOT_TFM_SHARED_DATA_BASE  (S_DATA_START)
#define BOOT_TFM_SHARED_DATA_SIZE  (0x400)
#define BOOT_TFM_SHARED_DATA_LIMIT (BOOT_TFM_SHARED_DATA_BASE + \
                                    BOOT_TFM_SHARED_DATA_SIZE - 1)

#endif /* __REGION_DEFS_H__ */
