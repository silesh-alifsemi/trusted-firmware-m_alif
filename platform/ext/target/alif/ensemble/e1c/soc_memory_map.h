/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/*
 * Parts of the Ensemble E1C memory map that differ between the Ensemble SoCs.
 * The E1C has no SRAM besides the TCMs, and a single OSPI.
 */

#ifndef __SOC_MEMORY_MAP_H__
#define __SOC_MEMORY_MAP_H__

#include <stdbool.h>
#include "platform_base_address.h"

#define ALIF_OSPI_CTRL_BASE            0x83000000 /* OSPI0 and AES0 */
#define ALIF_OSPI_CTRL_LIMIT           0x83001FFF
#define ALIF_OSPI_XIP_BASE             0xA0000000 /* OSPI0 */
#define ALIF_OSPI_XIP_LIMIT            0xBFFFFFFF

/*
 * Non-secure SAU regions of the SoC memories and peripherals, as
 * struct sau_cfg_t initializers. They follow the regions of the non-secure
 * image, the veneers and the non-secure DTCM.
 */
#define ALIF_SOC_SAU_CFG                                            \
    /* Host peripherals (clocks, pinmux, power control) */          \
    { ALIF_HOST_PERIPH_BASE, ALIF_HOST_PERIPH_LIMIT, false },       \
    /* Local and shared peripherals */                              \
    { ALIF_PERIPH_BASE, ALIF_PERIPH_LIMIT, false },                 \
    /* OSPI controller and its AES engine */                        \
    { ALIF_OSPI_CTRL_BASE, ALIF_OSPI_CTRL_LIMIT, false },           \
    /* OSPI XIP window */                                           \
    { ALIF_OSPI_XIP_BASE, ALIF_OSPI_XIP_LIMIT, false }

#endif /* __SOC_MEMORY_MAP_H__ */
