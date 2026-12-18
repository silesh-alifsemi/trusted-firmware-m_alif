/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#ifndef __DEVICE_CFG_H__
#define __DEVICE_CFG_H__

/* Core clock of the RTSS-HE, configured by the Secure Enclave before boot */
#define ALIF_CORE_CLOCK_HZ          160000000UL

/*
 * Clock of the APB peripherals, including the UARTs: SYST_PCLK runs at
 * AXI / 4 with the PLL configuration set up by the Secure Enclave.
 */
#define ALIF_SYST_PCLK_HZ           40000000UL

/*
 * The secure image shares the console UART of the E1C DevKit with the
 * non-secure image: UART2 on P5_2 (RX) and P5_3 (TX).
 */
#define DEFAULT_UART_BAUDRATE       115200
#define DEFAULT_UART_CONTROL        0

#define ALIF_STDIO_UART             2
#define ALIF_STDIO_UART_RX_PIN      42      /* P5_2 */
#define ALIF_STDIO_UART_TX_PIN      43      /* P5_3 */
#define ALIF_STDIO_UART_RX_PIN_FUNC 3
#define ALIF_STDIO_UART_TX_PIN_FUNC 2

#endif /* __DEVICE_CFG_H__ */
