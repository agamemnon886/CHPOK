/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: moved from hypervisor/src/ to
 * arch/x86_64/; hv_port_name() (from vm.c) names the serial ports. Doxygen
 * headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and external
 * declarations are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/uart.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 */

/**
 * @file
 * Polled 16550 UART output for the hypervisor's own console. The guests'
 * serial ports are forwarded by vuart.c and programmed by the guests.
 */

#include <arch/internal.h>

/**
 * @funcname `uart_out`
 *
 * @description
 * Writes a register of a 16550 UART.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `port` | `uint16_t` | [in] The UART's I/O base address. |
 * | `reg` | `uint16_t` | [in] The register offset. |
 * | `value` | `uint8_t` | [in] The value. |
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - \hlrid{HLRQ_UART_UART_OUT_01}: `uart_out()` shall write a register of a
 *   16550 UART.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CON_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_UART_UART_OUT_01}
 *
 * @llr
 * - \llrid{LLRQ_UART_UART_OUT_01}: `uart_out()` shall call `x86_outb()` once
 *   with `port` plus `reg`, truncated to 16 bits, and `value`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_UART_UART_OUT_01}
 *
 * @design
 * 1. Call `x86_outb()` with the arguments `(uint16_t) (port + reg)` and
 *    `value`. \llrref{LLRQ_UART_UART_OUT_01}
 *
 * @calls
 * - `x86_outb()`
 */
static void uart_out(uint16_t port, uint16_t reg, uint8_t value)
{
    x86_outb((uint16_t) (port + reg), value);
}

/**
 * @funcname `uart_init`
 *
 * @description
 * Sets up a 16550 UART for the hypervisor console: 38400 baud, 8 data bits,
 * no parity, one stop bit, FIFOs on, no interrupts.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `port` | `uint16_t` | [in] The UART's I/O base address. |
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - \hlrid{HLRQ_UART_X86_64_UART_INIT_01}: `uart_init()` shall set up a 16550
 *   UART for the console of the hypervisor: 38400 baud, 8 data bits, no parity,
 *   one stop bit, FIFOs on, no interrupts.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CON_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_UART_X86_64_UART_INIT_01}
 *
 * @llr
 * - \llrid{LLRQ_UART_X86_64_UART_INIT_01}: `uart_init()` shall write to the
 *   UART at `port` with `uart_out()`, in this order: `0x00` to `UART_IER`,
 *   `0x80` to `UART_LCR`, `0x03` to `UART_DLL`, `0x00` to `UART_DLM`, `0x03` to
 *   `UART_LCR`, `0xC7` to `UART_FCR` and `0x03` to `UART_MCR`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_UART_X86_64_UART_INIT_01}
 *
 * @design
 * 1. Call `uart_out()` with the arguments `port`, `UART_IER` and `0x00U`.
 *    \llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 2. Call `uart_out()` with the arguments `port`, `UART_LCR` and `0x80U`.
 *    \llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 3. Call `uart_out()` with the arguments `port`, `UART_DLL` and `0x03U`.
 *    \llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 4. Call `uart_out()` with the arguments `port`, `UART_DLM` and `0x00U`.
 *    \llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 5. Call `uart_out()` with the arguments `port`, `UART_LCR` and `0x03U`.
 *    \llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 6. Call `uart_out()` with the arguments `port`, `UART_FCR` and `0xC7U`.
 *    \llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 7. Call `uart_out()` with the arguments `port`, `UART_MCR` and `0x03U`.
 *    \llrref{LLRQ_UART_X86_64_UART_INIT_01}
 *
 * @calls
 * - `uart_out()`
 */
void uart_init(uint16_t port)
{
    uart_out(port, UART_IER, 0x00U);    // No interrupts
    uart_out(port, UART_LCR, 0x80U);    // DLAB: set the divisor
    uart_out(port, UART_DLL, 0x03U);    // 38400 baud
    uart_out(port, UART_DLM, 0x00U);
    uart_out(port, UART_LCR, 0x03U);    // 8 bits, no parity, 1 stop
    uart_out(port, UART_FCR, 0xC7U);    // FIFOs on and cleared
    uart_out(port, UART_MCR, 0x03U);    // DTR, RTS; no interrupt line
}

/**
 * @funcname `uart_putc`
 *
 * @description
 * Writes a character to a 16550 UART, waiting for room in it.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `port` | `uint16_t` | [in] The UART's I/O base address. |
 * | `c` | `char` | [in] The character. |
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - \hlrid{HLRQ_UART_X86_64_UART_PUTC_01}: `uart_putc()` shall write a
 *   character to a 16550 UART, waiting for room.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CON_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_UART_X86_64_UART_PUTC_01}
 *   - \llrref{LLRQ_UART_X86_64_UART_PUTC_02}
 *
 * @llr
 * - \llrid{LLRQ_UART_X86_64_UART_PUTC_01}: `uart_putc()` shall call
 *   `x86_pause()` while `UART_LSR_THRE` is 0 in the byte that `x86_inb()` reads
 *   from `port` plus `UART_LSR`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_UART_X86_64_UART_PUTC_01}
 * - \llrid{LLRQ_UART_X86_64_UART_PUTC_02}: When `UART_LSR_THRE` is set,
 *   `uart_putc()` shall call `uart_out()` once with `port`, `UART_THR` and the
 *   character `c`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_UART_X86_64_UART_PUTC_01}
 *
 * @design
 * 1. While `(x86_inb((uint16_t) (port + UART_LSR)) & UART_LSR_THRE)` is equal
 *    to `0U`: \llrref{LLRQ_UART_X86_64_UART_PUTC_01}
 *    1. Call `x86_pause()`.
 * 2. Call `uart_out()` with the arguments `port`, `UART_THR` and `(uint8_t) c`.
 *    \llrref{LLRQ_UART_X86_64_UART_PUTC_02}
 *
 * @calls
 * - `x86_inb()`
 * - `x86_pause()`
 * - `uart_out()`
 */
void uart_putc(uint16_t port, char c)
{
    while ((x86_inb((uint16_t) (port + UART_LSR)) & UART_LSR_THRE) == 0U) {
        x86_pause();
    }
    uart_out(port, UART_THR, (uint8_t) c);
}

/**
 * @funcname `hv_port_name`
 *
 * @description
 * Returns the name of a host serial port, for the messages.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `port` | `uint16_t` | [in] The port's I/O base address, or HV_PORT_NONE. |
 *
 * @return "COM1" to "COM4", or "none".
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `name` | `const char *` | The name |
 *
 * @hlr
 * - \hlrid{HLRQ_UART_X86_64_HV_PORT_NAME_01}: If `port` is the host serial port
 *   COM1, COM2, COM3 or COM4, `hv_port_name()` shall return its name for the
 *   messages: `"COM1"`, `"COM2"`, `"COM3"` or `"COM4"`.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_BOOT_006}
 *   - \srqref{SRQ_HV_CFG_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 * - \hlrid{HLRQ_UART_X86_64_HV_PORT_NAME_02}: If `port` is no host serial port,
 *   `hv_port_name()` shall return `"none"`.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_BOOT_006}
 *   - \srqref{SRQ_HV_CFG_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_02}
 *
 * @llr
 * - \llrid{LLRQ_UART_X86_64_HV_PORT_NAME_01}: If `port` is `HV_PORT_COM1`,
 *   `HV_PORT_COM2`, `HV_PORT_COM3` or `HV_PORT_COM4`, `hv_port_name()` shall
 *   return `"COM1"`, `"COM2"`, `"COM3"` or `"COM4"`, in this order.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_UART_X86_64_HV_PORT_NAME_01}
 * - \llrid{LLRQ_UART_X86_64_HV_PORT_NAME_02}: If `port` is none of
 *   `HV_PORT_COM1`, `HV_PORT_COM2`, `HV_PORT_COM3` and `HV_PORT_COM4`,
 *   `hv_port_name()` shall return `"none"`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_UART_X86_64_HV_PORT_NAME_02}
 *
 * @design
 * 1. Depending on `port`: \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01},
 *    \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_02}
 *    1. Case `HV_PORT_COM1`: \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 *       1. Set `name` to `"COM1"`.
 *       2. Leave the switch.
 *    2. Case `HV_PORT_COM2`: \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 *       1. Set `name` to `"COM2"`.
 *       2. Leave the switch.
 *    3. Case `HV_PORT_COM3`: \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 *       1. Set `name` to `"COM3"`.
 *       2. Leave the switch.
 *    4. Case `HV_PORT_COM4`: \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 *       1. Set `name` to `"COM4"`.
 *       2. Leave the switch.
 *    5. Otherwise (default): \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_02}
 *       1. Set `name` to `"none"`.
 *       2. Leave the switch.
 * 2. Return `name`. \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01},
 *    \llrref{LLRQ_UART_X86_64_HV_PORT_NAME_02}
 *
 * @calls
 * None.
 */
const char *hv_port_name(uint16_t port)
{
    const char *name;

    switch (port) {
        case HV_PORT_COM1:
            name = "COM1";
            break;
        case HV_PORT_COM2:
            name = "COM2";
            break;
        case HV_PORT_COM3:
            name = "COM3";
            break;
        case HV_PORT_COM4:
            name = "COM4";
            break;
        default:
            name = "none";
            break;
    }
    return name;
}
