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

/* MPU memory attribute indexes */
#define MPU_ATTR_IDX_DEVICE     0U
#define MPU_ATTR_IDX_CODE       1U
#define MPU_ATTR_IDX_DATA       2U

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
/*
 * The regions of the unprivileged code and data keep the attributes of the
 * default memory map: Normal memory, write-through for MRAM and write-back
 * for the DTCM.
 */
#define MPU_ATTR_CODE           ARM_MPU_ATTR(ARM_MPU_ATTR_MEMORY_(1U, 0U, 1U, 0U), \
                                             ARM_MPU_ATTR_MEMORY_(1U, 0U, 1U, 0U))
#define MPU_ATTR_DATA           ARM_MPU_ATTR(ARM_MPU_ATTR_MEMORY_(1U, 1U, 1U, 1U), \
                                             ARM_MPU_ATTR_MEMORY_(1U, 1U, 1U, 1U))

#ifdef TFM_PXN_ENABLE
#define MPU_RLAR(limit, pxn, idx)   ARM_MPU_RLAR_PXN((limit), (pxn), (idx))
#else
#define MPU_RLAR(limit, pxn, idx)   ARM_MPU_RLAR((limit), (idx))
#endif

/*
 * Static MPU regions: the writable MRAM, and at isolation level 2 the code
 * and data that the unprivileged Application RoT partitions can access.
 */
#if TFM_ISOLATION_LEVEL == 2
#ifdef CONFIG_TFM_PARTITION_META
#define MPU_NUM_STATIC_REGIONS  6U
#else
#define MPU_NUM_STATIC_REGIONS  5U
#endif
#else
#define MPU_NUM_STATIC_REGIONS  1U
#endif

/* Number of MPU regions of the RTSS cores */
#define ALIF_MPU_NUM_REGIONS    16U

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
#if TFM_ISOLATION_LEVEL == 2
REGION_DECLARE(Image$$, TFM_UNPRIV_CODE_START, $$RO$$Base);
REGION_DECLARE(Image$$, TFM_UNPRIV_CODE_END, $$RO$$Limit);
REGION_DECLARE(Image$$, TFM_APP_CODE_START, $$Base);
REGION_DECLARE(Image$$, TFM_APP_CODE_END, $$Base);
REGION_DECLARE(Image$$, TFM_APP_RW_STACK_START, $$Base);
REGION_DECLARE(Image$$, TFM_APP_RW_STACK_END, $$Base);
#ifdef CONFIG_TFM_PARTITION_META
REGION_DECLARE(Image$$, TFM_SP_META_PTR, $$ZI$$Base);
REGION_DECLARE(Image$$, TFM_SP_META_PTR_END, $$ZI$$Limit);
#endif
#endif /* TFM_ISOLATION_LEVEL == 2 */

/* Number of MPU regions in use, the static ones and the peripheral ones */
static uint32_t mpu_num_regions;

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

/*
 * The region addresses come from the linker, so the regions are computed at
 * run time rather than kept in a constant table.
 */
static void mpu_get_static_regions(ARM_MPU_Region_t regions[MPU_NUM_STATIC_REGIONS])
{
    uint32_t i = 0U;

    /* Writable MRAM: read-write, privileged only, execute never */
    regions[i].RBAR = MPU_MRAM_RW_RBAR;
    regions[i++].RLAR = MPU_MRAM_RW_RLAR;

#if TFM_ISOLATION_LEVEL == 2
    /* Veneers: read-only, unprivileged, executable */
    regions[i].RBAR = ARM_MPU_RBAR((uint32_t)&REGION_NAME(Image$$, ER_VENEER, $$Base),
                                   ARM_MPU_SH_NON, ARM_MPU_AP_RO, ARM_MPU_AP_NP, 0U);
    regions[i++].RLAR = MPU_RLAR((uint32_t)&REGION_NAME(Image$$, VENEER_ALIGN, $$Limit) - 1,
                                 0U, MPU_ATTR_IDX_CODE);

    /* Code shared with the unprivileged partitions: read-only, executable */
    regions[i].RBAR = ARM_MPU_RBAR(
                    (uint32_t)&REGION_NAME(Image$$, TFM_UNPRIV_CODE_START, $$RO$$Base),
                    ARM_MPU_SH_NON, ARM_MPU_AP_RO, ARM_MPU_AP_NP, 0U);
    regions[i++].RLAR = MPU_RLAR(
                    (uint32_t)&REGION_NAME(Image$$, TFM_UNPRIV_CODE_END, $$RO$$Limit) - 1,
                    0U, MPU_ATTR_IDX_CODE);

    /*
     * Application RoT code: read-only, executable by the unprivileged
     * partitions only if PXN is used
     */
    regions[i].RBAR = ARM_MPU_RBAR((uint32_t)&REGION_NAME(Image$$, TFM_APP_CODE_START, $$Base),
                                   ARM_MPU_SH_NON, ARM_MPU_AP_RO, ARM_MPU_AP_NP, 0U);
    regions[i++].RLAR = MPU_RLAR((uint32_t)&REGION_NAME(Image$$, TFM_APP_CODE_END, $$Base) - 1,
                                 1U, MPU_ATTR_IDX_CODE);

    /* Application RoT data and stacks: read-write, execute never */
    regions[i].RBAR = ARM_MPU_RBAR(
                    (uint32_t)&REGION_NAME(Image$$, TFM_APP_RW_STACK_START, $$Base),
                    ARM_MPU_SH_NON, ARM_MPU_AP_RW, ARM_MPU_AP_NP, 1U);
    regions[i++].RLAR = MPU_RLAR(
                    (uint32_t)&REGION_NAME(Image$$, TFM_APP_RW_STACK_END, $$Base) - 1,
                    1U, MPU_ATTR_IDX_DATA);

#ifdef CONFIG_TFM_PARTITION_META
    /* Partition metadata pointer: read-write, execute never */
    regions[i].RBAR = ARM_MPU_RBAR((uint32_t)&REGION_NAME(Image$$, TFM_SP_META_PTR, $$ZI$$Base),
                                   ARM_MPU_SH_NON, ARM_MPU_AP_RW, ARM_MPU_AP_NP, 1U);
    regions[i++].RLAR = MPU_RLAR(
                    (uint32_t)&REGION_NAME(Image$$, TFM_SP_META_PTR_END, $$ZI$$Limit) - 1,
                    1U, MPU_ATTR_IDX_DATA);
#endif
#endif /* TFM_ISOLATION_LEVEL == 2 */
}

enum tfm_plat_err_t mpu_init_cfg(void)
{
    ARM_MPU_Region_t regions[MPU_NUM_STATIC_REGIONS];
    uint32_t i;

    /*
     * MRAM must be written through a Device memory mapping, see
     * Driver_Flash_MRAM.c. The privileged code uses the default memory map
     * for everything else.
     */
    mpu_get_static_regions(regions);

    ARM_MPU_Disable();

    ARM_MPU_SetMemAttr(MPU_ATTR_IDX_DEVICE, MPU_ATTR_DEVICE);
#if TFM_ISOLATION_LEVEL == 2
    ARM_MPU_SetMemAttr(MPU_ATTR_IDX_CODE, MPU_ATTR_CODE);
    ARM_MPU_SetMemAttr(MPU_ATTR_IDX_DATA, MPU_ATTR_DATA);
#endif

    for (i = 0U; i < MPU_NUM_STATIC_REGIONS; i++) {
        ARM_MPU_SetRegion(i, regions[i].RBAR, regions[i].RLAR);
    }
    mpu_num_regions = MPU_NUM_STATIC_REGIONS;

    ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk);

    return TFM_PLAT_ERR_SUCCESS;
}

enum tfm_plat_err_t mpu_add_unpriv_periph_region(uint32_t base, uint32_t limit)
{
    uint32_t rbar = ARM_MPU_RBAR(base, ARM_MPU_SH_NON, ARM_MPU_AP_RW,
                                 ARM_MPU_AP_NP, 1U);
    uint32_t rlar = MPU_RLAR(limit, 1U, MPU_ATTR_IDX_DEVICE);
    uint32_t i;

    if (((base & ~MPU_RBAR_BASE_Msk) != 0U) ||
        ((limit & ~MPU_RLAR_LIMIT_Msk) != ~MPU_RLAR_LIMIT_Msk)) {
        return TFM_PLAT_ERR_INVALID_INPUT;
    }

    /* Several partitions can use the same peripheral, map it once */
    for (i = MPU_NUM_STATIC_REGIONS; i < mpu_num_regions; i++) {
        MPU->RNR = i;
        if ((MPU->RBAR == rbar) && (MPU->RLAR == rlar)) {
            return TFM_PLAT_ERR_SUCCESS;
        }
    }

    if (mpu_num_regions >= ALIF_MPU_NUM_REGIONS) {
        return TFM_PLAT_ERR_SYSTEM_ERR;
    }

    ARM_MPU_Disable();
    ARM_MPU_SetRegion(mpu_num_regions, rbar, rlar);
    mpu_num_regions++;
    ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk);

    return TFM_PLAT_ERR_SUCCESS;
}

#ifdef TFM_FIH_PROFILE_ON
fih_int fih_verify_mpu_cfg(void)
{
    ARM_MPU_Region_t regions[MPU_NUM_STATIC_REGIONS];
    uint32_t i;

    if ((MPU->CTRL & (MPU_CTRL_ENABLE_Msk | MPU_CTRL_PRIVDEFENA_Msk)) !=
        (MPU_CTRL_ENABLE_Msk | MPU_CTRL_PRIVDEFENA_Msk)) {
        FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
    }

    if (((MPU->MAIR0 >> (MPU_ATTR_IDX_DEVICE * 8U)) & 0xFFU) != MPU_ATTR_DEVICE) {
        FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
    }
#if TFM_ISOLATION_LEVEL == 2
    if ((((MPU->MAIR0 >> (MPU_ATTR_IDX_CODE * 8U)) & 0xFFU) != MPU_ATTR_CODE) ||
        (((MPU->MAIR0 >> (MPU_ATTR_IDX_DATA * 8U)) & 0xFFU) != MPU_ATTR_DATA)) {
        FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
    }
#endif

    mpu_get_static_regions(regions);
    for (i = 0U; i < MPU_NUM_STATIC_REGIONS; i++) {
        MPU->RNR = i;
        if ((MPU->RBAR != regions[i].RBAR) || (MPU->RLAR != regions[i].RLAR)) {
            FIH_RET(fih_int_encode(TFM_PLAT_ERR_SYSTEM_ERR));
        }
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
