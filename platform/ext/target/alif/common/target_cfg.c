/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#include <stdbool.h>
#include "tfm_hal_device_header.h"
#include "common_target_cfg.h"
#include "region.h"
#include "region_defs.h"
#include "tgu_armv8_m_drv.h"
#include "tfm_plat_defs.h"
#include "array.h"
#include "device_cfg.h"
#include "flash_layout.h"
#include "tfm_peripherals_def.h"
#include "soc_memory_map.h"

/* MPU memory attribute index for Device memory */
#define MPU_ATTR_IDX_DEVICE     0U

/*
 * MRAM areas written by the secure image: the storage areas, and for the
 * Firmware Update partition the image slots, including the trailer of the
 * secure image primary slot. So the area starts after the secure image code
 * and ends with the MRAM region of the core.
 */
#define MRAM_RW_BASE            (S_CODE_LIMIT + 1)
#define MRAM_RW_LIMIT           (FLASH_BASE_ADDRESS + FLASH_TOTAL_SIZE - 1)

/* Writable MRAM: read-write, privileged only, execute never */
#define MPU_MRAM_RW_RBAR        ARM_MPU_RBAR(MRAM_RW_BASE, ARM_MPU_SH_NON, \
                                             ARM_MPU_AP_RW, ARM_MPU_AP_PO, 1U)
#define MPU_MRAM_RW_RLAR        ARM_MPU_RLAR(MRAM_RW_LIMIT, \
                                             MPU_ATTR_IDX_DEVICE)
#define MPU_ATTR_DEVICE         ARM_MPU_ATTR(ARM_MPU_ATTR_DEVICE, \
                                             ARM_MPU_ATTR_DEVICE_nGnRE)

#if ((MRAM_RW_BASE % 32) != 0)
#error "The writable MRAM area must be aligned to the 32 bytes MPU granule"
#endif

/* Number of SAU regions of the RTSS cores */
#define ALIF_SAU_NUM_REGIONS    8U

/* Key value to write AIRCR */
#define SCB_AIRCR_WRITE_MASK ((0x5FAUL << SCB_AIRCR_VECTKEY_Pos))

/* The section names come from the linker script */
REGION_DECLARE(Image$$, ER_VENEER, $$Base);
REGION_DECLARE(Image$$, VENEER_ALIGN, $$Limit);

struct sau_cfg_t {
    uint32_t base;
    uint32_t limit;
    bool nsc;
};

/* The Alif SoCs have no IDAU, all non-secure regions are set up in the SAU */
static const struct sau_cfg_t sau_cfg[] = {
    /*
     * Non-secure image primary slot and the non-secure storage that follows
     * it, in one region
     */
    {
        NS_PARTITION_START,
        NS_PARTITION_START + NS_PARTITION_SIZE + FLASH_NS_STORAGE_AREA_SIZE - 1,
        false,
    },
    /* Non-secure callable veneers */
    {
        (uint32_t)&REGION_NAME(Image$$, ER_VENEER, $$Base),
        (uint32_t)&REGION_NAME(Image$$, VENEER_ALIGN, $$Limit) - 1,
        true,
    },
    /* Non-secure DTCM */
    {
        NS_DATA_START,
        NS_DATA_LIMIT,
        false,
    },
    /* Memories and peripherals of the SoC */
    ALIF_SOC_SAU_CFG,
};

_Static_assert(ARRAY_SIZE(sau_cfg) <= ALIF_SAU_NUM_REGIONS,
               "Too many SAU regions");

/*
 * DTCM gate unit, the ITCM stays secure. The DTCM has no separate secure and
 * non-secure aliases, so it is described as two ranges: the TGU driver only
 * configures blocks to the security attribute of the range they belong to.
 */
static const struct tgu_armv8_m_mem_range_t dtcm_range_s = {
    .base = ALIF_DTCM_BASE,
    .limit = NS_DATA_START - 1,
    .range_offset = 0,
    .attr = TGU_SEC_ATTR_SECURE,
};

static const struct tgu_armv8_m_mem_range_t dtcm_range_ns = {
    .base = NS_DATA_START,
    .limit = ALIF_DTCM_BASE + ALIF_DTCM_SIZE - 1,
    .range_offset = NS_DATA_START - ALIF_DTCM_BASE,
    .attr = TGU_SEC_ATTR_NONSECURE,
};

static const struct tgu_armv8_m_mem_range_t *dtcm_range_list[] = {
    &dtcm_range_s,
    &dtcm_range_ns,
};

static struct tgu_armv8_m_dev_cfg_t dtgu_cfg = {
    .base = ALIF_DTGU_BASE,
};

static struct tgu_armv8_m_dev_data_t dtgu_data = {
    .range_list = NULL,
    .nbr_of_ranges = 0,
    .is_initialized = false,
};

static struct tgu_armv8_m_dev_t dtgu_dev = {
    &dtgu_cfg,
    &dtgu_data,
};

/* Peripherals that the secure partitions may declare as named MMIO assets */
struct platform_data_t tfm_peripheral_std_uart = {
    ALIF_UART_BASE(ALIF_STDIO_UART),
    ALIF_UART_BASE(ALIF_STDIO_UART) + 0xFFF,
    PPC_SP_DO_NOT_CONFIGURE,
    -1,
};

static const uintptr_t partition_named_mmio_list[] = {
    (uintptr_t)TFM_PERIPHERAL_STD_UART,
};

void get_partition_named_mmio_list(const uintptr_t **list, size_t *length)
{
    *list = partition_named_mmio_list;
    *length = ARRAY_SIZE(partition_named_mmio_list);
}

enum tfm_plat_err_t enable_fault_handlers(void)
{
    /* Explicitly set secure fault priority to the highest */
    NVIC_SetPriority(SecureFault_IRQn, 0);

    /* Enables BUS, MEM, USG and Secure faults */
    SCB->SHCSR |= SCB_SHCSR_USGFAULTENA_Msk |
                  SCB_SHCSR_BUSFAULTENA_Msk |
                  SCB_SHCSR_MEMFAULTENA_Msk |
                  SCB_SHCSR_SECUREFAULTENA_Msk;

    return TFM_PLAT_ERR_SUCCESS;
}

enum tfm_plat_err_t system_reset_cfg(void)
{
    uint32_t reg_value = SCB->AIRCR;

    /* Clear SCB_AIRCR_VECTKEY value */
    reg_value &= ~(uint32_t)(SCB_AIRCR_VECTKEY_Msk);

    /* Enable system reset request only to the secure world */
    reg_value |= (uint32_t)(SCB_AIRCR_WRITE_MASK | SCB_AIRCR_SYSRESETREQS_Msk);

    SCB->AIRCR = reg_value;

    return TFM_PLAT_ERR_SUCCESS;
}

static uint32_t sau_rbar(const struct sau_cfg_t *cfg)
{
    return cfg->base & SAU_RBAR_BADDR_Msk;
}

static uint32_t sau_rlar(const struct sau_cfg_t *cfg)
{
    return (cfg->limit & SAU_RLAR_LADDR_Msk) |
           (cfg->nsc ? SAU_RLAR_NSC_Msk : 0U) |
           SAU_RLAR_ENABLE_Msk;
}

void sau_and_idau_cfg(void)
{
    uint32_t i;

    SAU->CTRL = 0U;

    for (i = 0U; i < ARRAY_SIZE(sau_cfg); i++) {
        SAU->RNR  = i;
        SAU->RBAR = sau_rbar(&sau_cfg[i]);
        SAU->RLAR = sau_rlar(&sau_cfg[i]);
    }

    /* Allow SAU to define non-secure or non-secure callable regions */
    SAU->CTRL = SAU_CTRL_ENABLE_Msk;
}

#ifdef TFM_FIH_PROFILE_ON
fih_int fih_verify_sau_and_idau_cfg(void)
{
    uint32_t i;

    if ((SAU->CTRL & SAU_CTRL_ENABLE_Msk) != SAU_CTRL_ENABLE_Msk) {
        FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
    }

    for (i = 0U; i < ARRAY_SIZE(sau_cfg); i++) {
        SAU->RNR = i;
        if ((SAU->RBAR != sau_rbar(&sau_cfg[i])) ||
            (SAU->RLAR != sau_rlar(&sau_cfg[i]))) {
            FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
        }
    }

    FIH_RET(fih_int_encode(TFM_PLAT_ERR_SUCCESS));
}
#endif /* TFM_FIH_PROFILE_ON */

enum tfm_plat_err_t tgu_init_cfg(void)
{
    enum tgu_armv8_m_error_t err;

    err = tgu_armv8_m_init(&dtgu_dev, dtcm_range_list,
                           ARRAY_SIZE(dtcm_range_list));
    if (err != TGU_ERR_NONE) {
        return TFM_PLAT_ERR_SYSTEM_ERR;
    }

    /*
     * Non-secure bus masters (e.g. DMA) may only access the non-secure DTCM.
     * Set both parts, whatever the previous configuration.
     */
    err = tgu_armv8_m_config_region(&dtgu_dev, ALIF_DTCM_BASE,
                                    NS_DATA_START - 1, TGU_SEC_ATTR_SECURE);
    if (err != TGU_ERR_NONE) {
        return TFM_PLAT_ERR_SYSTEM_ERR;
    }

    err = tgu_armv8_m_config_region(&dtgu_dev, NS_DATA_START, NS_DATA_LIMIT,
                                    TGU_SEC_ATTR_NONSECURE);
    if (err != TGU_ERR_NONE) {
        return TFM_PLAT_ERR_SYSTEM_ERR;
    }

    return TFM_PLAT_ERR_SUCCESS;
}

#ifdef TFM_FIH_PROFILE_ON
fih_int fih_verify_tgu_cfg(void)
{
    enum tgu_armv8_m_sec_attr_t attr;

    if ((tgu_armv8_m_get_region_config(&dtgu_dev, ALIF_DTCM_BASE,
                                       NS_DATA_START - 1, &attr) != TGU_ERR_NONE) ||
        (attr != TGU_SEC_ATTR_SECURE)) {
        FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
    }

    if ((tgu_armv8_m_get_region_config(&dtgu_dev, NS_DATA_START,
                                       NS_DATA_LIMIT, &attr) != TGU_ERR_NONE) ||
        (attr != TGU_SEC_ATTR_NONSECURE)) {
        FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
    }

    FIH_RET(fih_int_encode(TFM_PLAT_ERR_SUCCESS));
}
#endif /* TFM_FIH_PROFILE_ON */

enum tfm_plat_err_t mpu_init_cfg(void)
{
    /*
     * MRAM must be written through a Device memory mapping, see
     * Driver_Flash_MRAM.c. All secure code runs privileged at isolation
     * level 1, so the default memory map is used for everything else.
     */
    ARM_MPU_Disable();

    ARM_MPU_SetMemAttr(MPU_ATTR_IDX_DEVICE, MPU_ATTR_DEVICE);
    ARM_MPU_SetRegion(0U, MPU_MRAM_RW_RBAR, MPU_MRAM_RW_RLAR);

    ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk);

    return TFM_PLAT_ERR_SUCCESS;
}

#ifdef TFM_FIH_PROFILE_ON
fih_int fih_verify_mpu_cfg(void)
{
    if ((MPU->CTRL & (MPU_CTRL_ENABLE_Msk | MPU_CTRL_PRIVDEFENA_Msk)) !=
        (MPU_CTRL_ENABLE_Msk | MPU_CTRL_PRIVDEFENA_Msk)) {
        FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
    }

    if (((MPU->MAIR0 >> (MPU_ATTR_IDX_DEVICE * 8U)) & 0xFFU) != MPU_ATTR_DEVICE) {
        FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
    }

    MPU->RNR = 0U;
    if ((MPU->RBAR != MPU_MRAM_RW_RBAR) || (MPU->RLAR != MPU_MRAM_RW_RLAR)) {
        FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
    }

    FIH_RET(fih_int_encode(TFM_PLAT_ERR_SUCCESS));
}
#endif /* TFM_FIH_PROFILE_ON */

enum tfm_plat_err_t nvic_interrupt_target_state_cfg(void)
{
    uint32_t i;

    /* Target every interrupt to the non-secure state */
    for (i = 0U; i < (ALIF_NUM_IRQS / 32U); i++) {
        NVIC->ITNS[i] = 0xFFFFFFFFU;
    }

    return TFM_PLAT_ERR_SUCCESS;
}

enum tfm_plat_err_t nvic_interrupt_enable(void)
{
    /* No secure interrupts are used */
    return TFM_PLAT_ERR_SUCCESS;
}
