/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/*
 * Minimal transmit only CMSIS USART driver for the DesignWare (16550
 * compatible) UARTs of the Alif SoCs, used for the secure image log.
 */

#include <stdbool.h>
#include <stdint.h>
#include "Driver_USART.h"
#include "device_cfg.h"
#include "platform_base_address.h"
#include "target_cfg.h"

#ifndef ARG_UNUSED
#define ARG_UNUSED(arg)  ((void)(arg))
#endif

/* The UART is clocked from SYST_PCLK, see device_cfg.h */
#define UART_CLOCK_HZ            ALIF_SYST_PCLK_HZ

/* UART registers, 32-bit spaced */
#define UART_THR                 0x00U
#define UART_DLL                 0x00U
#define UART_DLH                 0x04U
#define UART_IER                 0x04U
#define UART_FCR                 0x08U
#define UART_LCR                 0x0CU
#define UART_LSR                 0x14U
#define UART_DLF                 0xC0U

#define UART_LCR_8N1             0x03U
#define UART_LCR_DLAB            0x80U
#define UART_FCR_FIFO_EN_RESET   0x07U
#define UART_LSR_THRE            0x20U
#define UART_LSR_TEMT            0x40U
#define UART_DLF_BITS            4U

/* CLKCTL_PER_SLV UART_CTRL: clock enable at bit n, source select at bit 8 + n */
#define CLKCTL_PER_SLV_UART_CTRL (ALIF_CLKCTL_PER_SLV_BASE + 0x08U)

/* Pin configuration: function in bits 0..2, read enable at bit 16 */
#define PINMUX_PIN_REG(pin)      (ALIF_PINMUX_BASE + ((pin) * 4U))
#define PINMUX_READ_ENABLE       (1UL << 16)

#define UART_BASE                ALIF_UART_BASE(ALIF_STDIO_UART)

#define REG32(addr)              (*(volatile uint32_t *)(addr))

/*
 * Polling limit for the transmitter, a lot longer than a character takes at
 * 9600 baud. The non-secure image shares the UART and may stop it, the
 * secure image then drops its output instead of hanging.
 */
#define UART_TX_TIMEOUT          100000U

#define ARM_USART_DRV_VERSION    ARM_DRIVER_VERSION_MAJOR_MINOR(1, 0)

static const ARM_DRIVER_VERSION DriverVersion = {
    ARM_USART_API_VERSION,
    ARM_USART_DRV_VERSION
};

static const ARM_USART_CAPABILITIES DriverCapabilities = {
    .asynchronous = 1,
};

static uint32_t tx_count;

static ARM_DRIVER_VERSION ARM_USART_GetVersion(void)
{
    return DriverVersion;
}

static ARM_USART_CAPABILITIES ARM_USART_GetCapabilities(void)
{
    return DriverCapabilities;
}

static int32_t ARM_USART_Initialize(ARM_USART_SignalEvent_t cb_event)
{
    ARG_UNUSED(cb_event);

    /* Route the UART to its pins */
    REG32(PINMUX_PIN_REG(ALIF_STDIO_UART_RX_PIN)) = ALIF_STDIO_UART_RX_PIN_FUNC |
                                                     PINMUX_READ_ENABLE;
    REG32(PINMUX_PIN_REG(ALIF_STDIO_UART_TX_PIN)) = ALIF_STDIO_UART_TX_PIN_FUNC;

    /* Select the SYST_PCLK clock and enable it */
    REG32(CLKCTL_PER_SLV_UART_CTRL) |= (1UL << (8U + ALIF_STDIO_UART));
    REG32(CLKCTL_PER_SLV_UART_CTRL) |= (1UL << ALIF_STDIO_UART);

    return ARM_DRIVER_OK;
}

static int32_t ARM_USART_Uninitialize(void)
{
    return ARM_DRIVER_OK;
}

static int32_t ARM_USART_PowerControl(ARM_POWER_STATE state)
{
    switch (state) {
    case ARM_POWER_OFF:
    case ARM_POWER_FULL:
        return ARM_DRIVER_OK;
    default:
        return ARM_DRIVER_ERROR_UNSUPPORTED;
    }
}

static bool uart_wait_lsr(uint32_t mask)
{
    uint32_t timeout = UART_TX_TIMEOUT;

    while (!(REG32(UART_BASE + UART_LSR) & mask)) {
        if (--timeout == 0U) {
            return false;
        }
    }

    return true;
}

static int32_t ARM_USART_Send(const void *data, uint32_t num)
{
    const uint8_t *p = data;

    if ((data == NULL) || (num == 0U)) {
        return ARM_DRIVER_ERROR_PARAMETER;
    }

    for (tx_count = 0U; tx_count < num; tx_count++) {
        if (!uart_wait_lsr(UART_LSR_THRE)) {
            return ARM_DRIVER_ERROR_TIMEOUT;
        }
        REG32(UART_BASE + UART_THR) = p[tx_count];
    }

    /*
     * Wait until the data is sent, so that it is not lost when the next
     * image reconfigures the UART.
     */
    if (!uart_wait_lsr(UART_LSR_TEMT)) {
        return ARM_DRIVER_ERROR_TIMEOUT;
    }

    return ARM_DRIVER_OK;
}

static int32_t ARM_USART_Receive(void *data, uint32_t num)
{
    ARG_UNUSED(data);
    ARG_UNUSED(num);

    return ARM_DRIVER_ERROR_UNSUPPORTED;
}

static int32_t ARM_USART_Transfer(const void *data_out, void *data_in,
                                  uint32_t num)
{
    ARG_UNUSED(data_out);
    ARG_UNUSED(data_in);
    ARG_UNUSED(num);

    return ARM_DRIVER_ERROR_UNSUPPORTED;
}

static uint32_t ARM_USART_GetTxCount(void)
{
    return tx_count;
}

static uint32_t ARM_USART_GetRxCount(void)
{
    return 0U;
}

static void uart_set_baudrate(uint32_t baudrate)
{
    /* Divisor in 1/16 units: integer part in DLL/DLH, fraction in DLF */
    uint32_t div = (UART_CLOCK_HZ + (baudrate / 2U)) / baudrate;

    REG32(UART_BASE + UART_LCR) = UART_LCR_DLAB;
    REG32(UART_BASE + UART_DLL) = (div >> UART_DLF_BITS) & 0xFFU;
    REG32(UART_BASE + UART_DLH) = (div >> (UART_DLF_BITS + 8U)) & 0xFFU;
    REG32(UART_BASE + UART_DLF) = div & ((1U << UART_DLF_BITS) - 1U);
    REG32(UART_BASE + UART_LCR) = UART_LCR_8N1;
}

static int32_t ARM_USART_Control(uint32_t control, uint32_t arg)
{
    switch (control & ARM_USART_CONTROL_Msk) {
    case ARM_USART_MODE_ASYNCHRONOUS:
        /* Only 8N1 without flow control is supported */
        if ((control & ~ARM_USART_CONTROL_Msk) != 0U) {
            return ARM_USART_ERROR_MODE;
        }
        if (arg == 0U) {
            return ARM_USART_ERROR_BAUDRATE;
        }
        REG32(UART_BASE + UART_IER) = 0U;
        uart_set_baudrate(arg);
        REG32(UART_BASE + UART_FCR) = UART_FCR_FIFO_EN_RESET;
        return ARM_DRIVER_OK;
    case ARM_USART_CONTROL_TX:
        return ARM_DRIVER_OK;
    default:
        return ARM_DRIVER_ERROR_UNSUPPORTED;
    }
}

static ARM_USART_STATUS ARM_USART_GetStatus(void)
{
    ARM_USART_STATUS status = {0};

    return status;
}

static int32_t ARM_USART_SetModemControl(ARM_USART_MODEM_CONTROL control)
{
    ARG_UNUSED(control);

    return ARM_DRIVER_ERROR_UNSUPPORTED;
}

static ARM_USART_MODEM_STATUS ARM_USART_GetModemStatus(void)
{
    ARM_USART_MODEM_STATUS status = {0};

    return status;
}

extern ARM_DRIVER_USART TFM_DRIVER_STDIO;
ARM_DRIVER_USART TFM_DRIVER_STDIO = {
    ARM_USART_GetVersion,
    ARM_USART_GetCapabilities,
    ARM_USART_Initialize,
    ARM_USART_Uninitialize,
    ARM_USART_PowerControl,
    ARM_USART_Send,
    ARM_USART_Receive,
    ARM_USART_Transfer,
    ARM_USART_GetTxCount,
    ARM_USART_GetRxCount,
    ARM_USART_Control,
    ARM_USART_GetStatus,
    ARM_USART_SetModemControl,
    ARM_USART_GetModemStatus
};
