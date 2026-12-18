/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#ifndef __TARGET_CFG_H__
#define __TARGET_CFG_H__

#include "tfm_plat_defs.h"

#define TFM_DRIVER_STDIO    Driver_USART_STDIO
#define NS_DRIVER_STDIO     Driver_USART_STDIO

/*
 * The Alif SoCs have no PPC, the type is only kept for the common TF-M
 * platform structures.
 */
typedef enum {
    PPC_SP_DO_NOT_CONFIGURE = -1,
} ppc_bank_t;

/**
 * \brief Configures the TCM gate units so that only the non-secure part of
 *        the DTCM can be accessed by non-secure bus masters.
 */
enum tfm_plat_err_t tgu_init_cfg(void);

/**
 * \brief Configures the secure MPU. The MRAM areas written at runtime are
 *        mapped as Device memory, the rest uses the default memory map.
 */
enum tfm_plat_err_t mpu_init_cfg(void);

#ifdef TFM_FIH_PROFILE_ON
#include "fih.h"

/* Functions for FIH to verify that the isolation hardware is configured */
fih_int fih_verify_sau_and_idau_cfg(void);
fih_int fih_verify_tgu_cfg(void);
fih_int fih_verify_mpu_cfg(void);
#endif /* TFM_FIH_PROFILE_ON */

#endif /* __TARGET_CFG_H__ */
