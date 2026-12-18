/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/*
 * CMSIS flash driver for the MRAM region owned by the core.
 *
 * MRAM is memory mapped and is programmed with plain stores, 128 bits at a
 * time. It has no erase operation: a sector is erased by programming it with
 * the erase value.
 *
 * Each 128-bit unit must be written with aligned stores that reach the MRAM
 * controller unmerged and in order, so every area written through this driver
 * must be mapped as Device memory by the MPU. Device memory does not allow
 * unaligned accesses, so reads are done with aligned word loads too.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "Driver_Flash.h"
#include "cmsis.h"
#include "flash_layout.h"

#ifndef ARG_UNUSED
#define ARG_UNUSED(arg)  ((void)(arg))
#endif

#define ARM_FLASH_DRV_VERSION   ARM_DRIVER_VERSION_MAJOR_MINOR(1, 0)

#define MRAM_BASE_ADDRESS       FLASH_BASE_ADDRESS
#define MRAM_SIZE               FLASH_TOTAL_SIZE
#define MRAM_SECTOR_SIZE        FLASH_AREA_IMAGE_SECTOR_SIZE
#define MRAM_PROGRAM_UNIT       ALIF_MRAM_PROGRAM_UNIT
#define MRAM_ERASE_VALUE        0x00U

#if (MRAM_PROGRAM_UNIT != 16)
#error "MRAM is programmed 128 bits at a time"
#endif

#if ((MRAM_SIZE % MRAM_SECTOR_SIZE) != 0) || \
    ((MRAM_SECTOR_SIZE % MRAM_PROGRAM_UNIT) != 0)
#error "Invalid MRAM sector size"
#endif

static const ARM_DRIVER_VERSION DriverVersion = {
    ARM_FLASH_API_VERSION,
    ARM_FLASH_DRV_VERSION
};

static const ARM_FLASH_CAPABILITIES DriverCapabilities = {
    .event_ready = 0,
    .data_width  = 0,   /* 8-bit, counts are in bytes */
    .erase_chip  = 0,
};

static ARM_FLASH_INFO FlashInfo = {
    .sector_info  = NULL,   /* Uniform sector layout */
    .sector_count = MRAM_SIZE / MRAM_SECTOR_SIZE,
    .sector_size  = MRAM_SECTOR_SIZE,
    .page_size    = MRAM_SECTOR_SIZE,
    .program_unit = MRAM_PROGRAM_UNIT,
    .erased_value = MRAM_ERASE_VALUE,
};

static ARM_FLASH_STATUS FlashStatus = {0, 0, 0};

static bool is_range_valid(uint32_t addr, uint32_t cnt)
{
    return (addr <= MRAM_SIZE) && (cnt <= (MRAM_SIZE - addr));
}

/* Programs one 128-bit unit, dst must be 16-byte aligned */
static void mram_program_unit(uint32_t dst, const uint64_t src[2])
{
    volatile uint64_t *p_dst = (volatile uint64_t *)dst;
    uint32_t primask = __get_PRIMASK();

    /* The two halves of the unit must not be split by other MRAM accesses */
    __disable_irq();
    p_dst[0] = src[0];
    p_dst[1] = src[1];
    __set_PRIMASK(primask);
}

static ARM_DRIVER_VERSION ARM_Flash_GetVersion(void)
{
    return DriverVersion;
}

static ARM_FLASH_CAPABILITIES ARM_Flash_GetCapabilities(void)
{
    return DriverCapabilities;
}

static int32_t ARM_Flash_Initialize(ARM_Flash_SignalEvent_t cb_event)
{
    ARG_UNUSED(cb_event);

    return ARM_DRIVER_OK;
}

static int32_t ARM_Flash_Uninitialize(void)
{
    return ARM_DRIVER_OK;
}

static int32_t ARM_Flash_PowerControl(ARM_POWER_STATE state)
{
    switch (state) {
    case ARM_POWER_FULL:
        return ARM_DRIVER_OK;
    case ARM_POWER_OFF:
    case ARM_POWER_LOW:
    default:
        return ARM_DRIVER_ERROR_UNSUPPORTED;
    }
}

static int32_t ARM_Flash_ReadData(uint32_t addr, void *data, uint32_t cnt)
{
    uint32_t src = MRAM_BASE_ADDRESS + addr;
    uint8_t *dst = data;
    uint32_t remaining = cnt;

    if (!is_range_valid(addr, cnt)) {
        return ARM_DRIVER_ERROR_PARAMETER;
    }

    while (remaining > 0U) {
        uint32_t word_addr = src & ~0x3U;
        uint32_t offset = src - word_addr;
        uint32_t len = 4U - offset;
        uint32_t word = *(volatile const uint32_t *)word_addr;

        if (len > remaining) {
            len = remaining;
        }

        memcpy(dst, (const uint8_t *)&word + offset, len);

        src += len;
        dst += len;
        remaining -= len;
    }

    return (int32_t)cnt;
}

static int32_t ARM_Flash_ProgramData(uint32_t addr, const void *data,
                                     uint32_t cnt)
{
    uint32_t dst = MRAM_BASE_ADDRESS + addr;
    const uint8_t *src = data;
    uint64_t unit[2];
    uint32_t i;

    if (!is_range_valid(addr, cnt) ||
        ((addr % MRAM_PROGRAM_UNIT) != 0U) ||
        ((cnt % MRAM_PROGRAM_UNIT) != 0U)) {
        return ARM_DRIVER_ERROR_PARAMETER;
    }

    for (i = 0U; i < cnt; i += MRAM_PROGRAM_UNIT) {
        /* The source buffer may be unaligned */
        memcpy(unit, &src[i], sizeof(unit));
        mram_program_unit(dst + i, unit);
    }

    __DSB();

    return (int32_t)cnt;
}

static int32_t ARM_Flash_EraseSector(uint32_t addr)
{
    static const uint64_t erased_unit[2] = {0, 0};
    uint32_t dst = MRAM_BASE_ADDRESS + addr;
    uint32_t i;

    if (!is_range_valid(addr, MRAM_SECTOR_SIZE) ||
        ((addr % MRAM_SECTOR_SIZE) != 0U)) {
        return ARM_DRIVER_ERROR_PARAMETER;
    }

    for (i = 0U; i < MRAM_SECTOR_SIZE; i += MRAM_PROGRAM_UNIT) {
        mram_program_unit(dst + i, erased_unit);
    }

    __DSB();

    return ARM_DRIVER_OK;
}

static int32_t ARM_Flash_EraseChip(void)
{
    return ARM_DRIVER_ERROR_UNSUPPORTED;
}

static ARM_FLASH_STATUS ARM_Flash_GetStatus(void)
{
    return FlashStatus;
}

static ARM_FLASH_INFO *ARM_Flash_GetInfo(void)
{
    return &FlashInfo;
}

ARM_DRIVER_FLASH Driver_FLASH0 = {
    ARM_Flash_GetVersion,
    ARM_Flash_GetCapabilities,
    ARM_Flash_Initialize,
    ARM_Flash_Uninitialize,
    ARM_Flash_PowerControl,
    ARM_Flash_ReadData,
    ARM_Flash_ProgramData,
    ARM_Flash_EraseSector,
    ARM_Flash_EraseChip,
    ARM_Flash_GetStatus,
    ARM_Flash_GetInfo
};
