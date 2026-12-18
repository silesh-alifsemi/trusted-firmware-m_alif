/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#include <stdint.h>
#include "boot_hal.h"
#include "cmsis.h"
#include "Driver_Flash.h"
#include "flash_layout.h"

/* MPU region and memory attribute index used for the writable MRAM areas */
#define MPU_REGION_MRAM_RW      0U
#define MPU_ATTR_IDX_DEVICE     0U

/*
 * MRAM areas that BL2 may write: the image slots and the TF-M storage areas,
 * which hold the OTP emulation and the NV counters.
 */
#define MRAM_RW_BASE            (FLASH_BASE_ADDRESS + FLASH_AREA_0_OFFSET)
#define MRAM_RW_LIMIT           (FLASH_BASE_ADDRESS + FLASH_STORAGE_AREA_OFFSET + \
                                 FLASH_STORAGE_AREA_SIZE - 1)

extern ARM_DRIVER_FLASH FLASH_DEV_NAME;

/*
 * MRAM must be written with aligned stores that reach the controller
 * unmerged, so map the writable areas as Device memory. BL2 itself runs from
 * the default memory map.
 */
static void mpu_init_cfg(void)
{
    ARM_MPU_Disable();

    ARM_MPU_SetMemAttr(MPU_ATTR_IDX_DEVICE,
                       ARM_MPU_ATTR(ARM_MPU_ATTR_DEVICE,
                                    ARM_MPU_ATTR_DEVICE_nGnRE));

    ARM_MPU_SetRegion(MPU_REGION_MRAM_RW,
                      ARM_MPU_RBAR(MRAM_RW_BASE, ARM_MPU_SH_NON,
                                   ARM_MPU_AP_RW, ARM_MPU_AP_PO, 1U),
                      ARM_MPU_RLAR(MRAM_RW_LIMIT, MPU_ATTR_IDX_DEVICE));

    ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk);
}

/* Leave the MPU in its reset state for the next image */
static void mpu_uninit_cfg(void)
{
    ARM_MPU_Disable();
    ARM_MPU_ClrRegion(MPU_REGION_MRAM_RW);
    ARM_MPU_SetMemAttr(MPU_ATTR_IDX_DEVICE, 0U);
}

int32_t boot_platform_init(void)
{
    mpu_init_cfg();

    if (FLASH_DEV_NAME.Initialize(NULL) != ARM_DRIVER_OK) {
        return 1;
    }

    return 0;
}

int32_t boot_platform_post_init(void)
{
    SCB_EnableICache();
    SCB_EnableDCache();

    return 0;
}

void boot_platform_quit(struct boot_arm_vector_table *vt)
{
    /*
     * Kept in a static variable, the stack pointer is changed before the
     * jump.
     */
    static struct boot_arm_vector_table *vt_cpy;

    if (FLASH_DEV_NAME.Uninitialize() != ARM_DRIVER_OK) {
        while (1) {
        }
    }

    mpu_uninit_cfg();

    /* Defensive, the slots were only accessed through the Device mapping */
    SCB_CleanDCache();
    SCB_InvalidateICache();

    vt_cpy = vt;

    __set_MSPLIM(0);
    __set_MSP(vt_cpy->msp);
    __DSB();
    __ISB();

    boot_jump_to_next_image(vt_cpy->reset);
}
