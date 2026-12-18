/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/*
 * Ensemble memory map as seen from an RTSS core, the parts common to all
 * Ensemble SoCs. There are no separate secure and non-secure aliases, the
 * security attribution is done by the SAU.
 *
 * The header is also used by the linker script, so no integer suffixes.
 */

#ifndef __PLATFORM_BASE_ADDRESS_H__
#define __PLATFORM_BASE_ADDRESS_H__

/*
 * Memories. The SRAM and OSPI regions differ between the Ensemble SoCs, see
 * soc_memory_map.h.
 */
#define ALIF_DTCM_BASE                 0x20000000
#define ALIF_MRAM_BASE                 0x80000000

/* Peripheral regions */
#define ALIF_HOST_PERIPH_BASE          0x1A000000
#define ALIF_HOST_PERIPH_LIMIT         0x1AFFFFFF
#define ALIF_PERIPH_BASE               0x40000000
#define ALIF_PERIPH_LIMIT              0x4FFFFFFF

/* Cortex-M55 DTCM gate unit */
#define ALIF_DTGU_BASE                 0xE001E600

/* Peripherals used by the secure image */
#define ALIF_PINMUX_BASE               0x1A603000
#define ALIF_CLKCTL_PER_SLV_BASE       0x4902F000
#define ALIF_UART_BASE(n)              (0x49018000 + ((n) * 0x1000))

#endif /* __PLATFORM_BASE_ADDRESS_H__ */
