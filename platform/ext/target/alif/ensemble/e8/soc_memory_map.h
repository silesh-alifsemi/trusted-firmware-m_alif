/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/*
 * Parts of the Ensemble E8 memory map that differ between the Ensemble SoCs.
 */

#ifndef __SOC_MEMORY_MAP_H__
#define __SOC_MEMORY_MAP_H__

#include <stdbool.h>
#include "platform_base_address.h"

/*
 * SRAM0 and SRAM1 at 0x02000000 and their striped view at 0x03000000. The
 * DTCM mirror of the RTSS-HP core in between cannot be accessed by the CPUs.
 */
#define ALIF_SRAM_BASE                 0x02000000
#define ALIF_SRAM_LIMIT                0x037FFFFF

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
    /* SRAM0 and SRAM1, and their striped view */                   \
    { ALIF_SRAM_BASE, ALIF_SRAM_LIMIT, false },                     \
    /* Host peripherals (clocks, pinmux, power control) */          \
    { ALIF_HOST_PERIPH_BASE, ALIF_HOST_PERIPH_LIMIT, false },       \
    /* Local and shared peripherals */                              \
    { ALIF_PERIPH_BASE, ALIF_PERIPH_LIMIT, false },                 \
    /* OSPI controllers and their AES engines */                    \
    { ALIF_OSPI_CTRL_BASE, ALIF_OSPI_CTRL_LIMIT, false },           \
    /* OSPI XIP windows */                                          \
    { ALIF_OSPI_XIP_BASE, ALIF_OSPI_XIP_LIMIT, false }

#endif /* __SOC_MEMORY_MAP_H__ */
