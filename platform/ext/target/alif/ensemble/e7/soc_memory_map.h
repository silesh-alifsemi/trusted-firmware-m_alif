/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/*
 * Parts of the Ensemble E7 memory map that differ between the Ensemble SoCs.
 */

#ifndef __SOC_MEMORY_MAP_H__
#define __SOC_MEMORY_MAP_H__

#include <stdbool.h>
#include "platform_base_address.h"

/*
 * SRAM0 at 0x02000000, SRAM1 at 0x08000000 and the host peripherals at
 * 0x1A000000 share one SAU region, as the SAU has only 8 regions. The rest
 * of this range is reserved or cannot be accessed by the RTSS cores.
 */
#define ALIF_SRAM_BASE                 0x02000000
#define ALIF_SRAM_HOST_PERIPH_LIMIT    ALIF_HOST_PERIPH_LIMIT

/* SRAM9 at 0x60000000, SRAM6 at 0x62000000, SRAM7 and SRAM8 at 0x63000000 */
#define ALIF_SRAM6_9_BASE              0x60000000
#define ALIF_SRAM6_9_LIMIT             0x633FFFFF

#define ALIF_OSPI_CTRL_BASE            0x83000000 /* OSPI0, AES0, OSPI1, AES1 */
#define ALIF_OSPI_CTRL_LIMIT           0x83003FFF
#define ALIF_OSPI_XIP_BASE             0xA0000000 /* OSPI0 and OSPI1 */
#define ALIF_OSPI_XIP_LIMIT            0xDFFFFFFF

/*
 * Non-secure SAU regions of the SoC memories and peripherals, as
 * struct sau_cfg_t initializers. They follow the regions of the non-secure
 * image, the veneers and the non-secure DTCM.
 */
#define ALIF_SOC_SAU_CFG                                            \
    /* SRAM0, SRAM1 and the host peripherals */                     \
    { ALIF_SRAM_BASE, ALIF_SRAM_HOST_PERIPH_LIMIT, false },         \
    /* SRAM6 to SRAM9 */                                            \
    { ALIF_SRAM6_9_BASE, ALIF_SRAM6_9_LIMIT, false },               \
    /* Local and shared peripherals */                              \
    { ALIF_PERIPH_BASE, ALIF_PERIPH_LIMIT, false },                 \
    /* OSPI controllers and their AES engines */                    \
    { ALIF_OSPI_CTRL_BASE, ALIF_OSPI_CTRL_LIMIT, false },           \
    /* OSPI XIP windows */                                          \
    { ALIF_OSPI_XIP_BASE, ALIF_OSPI_XIP_LIMIT, false }

#endif /* __SOC_MEMORY_MAP_H__ */
