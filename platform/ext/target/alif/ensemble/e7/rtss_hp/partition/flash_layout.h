/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/*
 * Memory layout of the E7 RTSS-HP core. The non-secure image must use the
 * same layout.
 *
 * MRAM (HP region, 2 MB at 0x80200000):
 *   0x80200000 - 0x8021ffff  128K  BL2 (MCUboot)
 *   0x80220000 - 0x8026ffff  320K  Secure image primary slot
 *   0x80270000 - 0x802effff  512K  Non-secure image primary slot
 *   0x802f0000 - 0x802fffff   64K  Non-secure storage
 *   0x80300000 - 0x8034ffff  320K  Secure image secondary slot
 *   0x80350000 - 0x803cffff  512K  Non-secure image secondary slot
 *   0x803d0000 - 0x803dffff   64K  MCUboot scratch area
 *   0x803e0000 - 0x803effff   64K  Protected Storage
 *   0x803f0000 - 0x803fbfff   48K  Internal Trusted Storage
 *   0x803fc000 - 0x803fffff   16K  OTP emulation and NV counters
 *
 * DTCM (0x20000000, 1M):
 *   0x20000000 - 0x2000ffff   64K  Secure data
 *   0x20010000 - 0x200fffff  960K  Non-secure data
 */

#ifndef __FLASH_LAYOUT_H__
#define __FLASH_LAYOUT_H__

#define ALIF_DTCM_SIZE                  (0x100000)  /* 1 MB */
#define ALIF_DTGU_BLOCK_SIZE            (0x4000)    /* 16 KB */

/* MRAM region of the HP core, it follows the one of the HE core */
#define ALIF_MRAM_REGION_OFFSET         (0x200000)
#define FLASH_TOTAL_SIZE                (0x200000)  /* 2 MB */

#define FLASH_AREA_BL2_SIZE             (0x20000)   /* 128 KB */
#define FLASH_S_PARTITION_SIZE          (0x50000)   /* 320 KB */
#define FLASH_NS_PARTITION_SIZE         (0x80000)   /* 512 KB */
#define FLASH_NS_STORAGE_AREA_SIZE      (0x10000)   /* 64 KB */
#define FLASH_AREA_SCRATCH_SIZE         (0x10000)   /* 64 KB */
#define FLASH_PS_AREA_SIZE              (0x10000)   /* 64 KB */
#define FLASH_ITS_AREA_SIZE             (0xC000)    /* 48 KB */
#define FLASH_OTP_NV_COUNTERS_AREA_SIZE (0x4000)    /* 16 KB */

#define S_DATA_OVERALL_SIZE             (0x10000)   /* 64 KB */

#include "flash_layout_common.h"

#endif /* __FLASH_LAYOUT_H__ */
