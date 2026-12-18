/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#include "tfm_hal_device_header.h"
#include "device_cfg.h"

extern const VECTOR_TABLE_Type __VECTOR_TABLE[];

uint32_t SystemCoreClock = ALIF_CORE_CLOCK_HZ;

void SystemCoreClockUpdate(void)
{
    SystemCoreClock = ALIF_CORE_CLOCK_HZ;
}

void SystemInit(void)
{
    SCB->VTOR = (uint32_t)(&__VECTOR_TABLE[0]);

#if (defined (__FPU_USED) && (__FPU_USED == 1U)) || \
    (defined (__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE > 0U))
    SCB->CPACR |= ((3U << 10U*2U) |           /* enable CP10 Full Access */
                   (3U << 11U*2U));           /* enable CP11 Full Access */
#endif

    /* Enable the loop and branch info cache and its branch prediction */
    SCB->CCR |= SCB_CCR_LOB_Msk;
    ICB->ACTLR &= ~ICB_ACTLR_DISLOBR_Msk;

    __DSB();
    __ISB();
}
