/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/*
 * Memory layout of the B1 RTSS-HE core, for the B1 parts with 1824K of MRAM
 * available to the applications and 1.5M of DTCM. The non-secure image must
 * use the same layout.
 *
 * MRAM (0x80000000, the 1824K available to the applications):
 *   0x80000000 - 0x8001ffff  128K  BL2 (MCUboot)
 *   0x80020000 - 0x8005ffff  256K  Secure image primary slot
 *   0x80060000 - 0x800cffff  448K  Non-secure image primary slot
 *   0x800d0000 - 0x800dffff   64K  Non-secure storage
 *   0x800e0000 - 0x8011ffff  256K  Secure image secondary slot
 *   0x80120000 - 0x8018ffff  448K  Non-secure image secondary slot
 *   0x80190000 - 0x8019ffff   64K  MCUboot scratch area
 *   0x801a0000 - 0x801affff   64K  Protected Storage
 *   0x801b0000 - 0x801bbfff   48K  Internal Trusted Storage
 *   0x801bc000 - 0x801bffff   16K  OTP emulation and NV counters
 *   0x801c0000 - 0x801c7fff   32K  Unused
 *
 * DTCM (0x20000000, 1536K, gate unit block size 128K):
 *   0x20000000 - 0x2001ffff  128K  Secure data
 *   0x20020000 - 0x2017ffff 1408K  Non-secure data
 *
 * The secure data covers the start of the DTCM used by the BLE host and LC3
 * codec in ROM, which are not available to the non-secure image.
 */

#ifndef __FLASH_LAYOUT_H__
#define __FLASH_LAYOUT_H__

#define ALIF_DTCM_SIZE                  (0x180000)  /* 1.5 MB */
#define ALIF_DTGU_BLOCK_SIZE            (0x20000)   /* 128 KB */

/* MRAM available to the applications */
#define ALIF_MRAM_REGION_OFFSET         (0x0)
#define FLASH_TOTAL_SIZE                (0x1C8000)  /* 1824 KB */

#define FLASH_AREA_BL2_SIZE             (0x20000)   /* 128 KB */
#define FLASH_S_PARTITION_SIZE          (0x40000)   /* 256 KB */
#define FLASH_NS_PARTITION_SIZE         (0x70000)   /* 448 KB */
#define FLASH_NS_STORAGE_AREA_SIZE      (0x10000)   /* 64 KB */
#define FLASH_AREA_SCRATCH_SIZE         (0x10000)   /* 64 KB */
#define FLASH_PS_AREA_SIZE              (0x10000)   /* 64 KB */
#define FLASH_ITS_AREA_SIZE             (0xC000)    /* 48 KB */
#define FLASH_OTP_NV_COUNTERS_AREA_SIZE (0x4000)    /* 16 KB */

#define S_DATA_OVERALL_SIZE             (0x20000)   /* 128 KB */

#include "flash_layout_common.h"

#endif /* __FLASH_LAYOUT_H__ */
