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
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * Polled 16550 UART output for the hypervisor's own console. The guests'
 * serial ports are forwarded by vuart.c and programmed by the guests.
 */

#include <arch/internal.h>

/**
 * @funcname uart_out
 *
 * @description
 * Writes a register of a 16550 UART.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The UART's I/O base address.}
 * @row{reg, uint16_t, [in] The register offset.}
 * @row{value, uint8_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UART_UART_OUT_01}: @p uart_out() shall write a register of a
 *   16550 UART.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_UART_OUT_01}
 *
 * @llr
 * - @llrid{LLRQ_UART_UART_OUT_01}: @p uart_out() shall call @p x86_outb() once
 *   with @p port plus @p reg, truncated to 16 bits, and @p value.
 *   @traced_from{HLRQ_UART_UART_OUT_01}
 *
 * @design
 * 1. Call @p x86_outb() with the arguments @p{(uint16_t) (port + reg)} and
 *    @p value. @llrref{LLRQ_UART_UART_OUT_01}
 *
 * @calls
 * - x86_outb()
 */
static void uart_out(uint16_t port, uint16_t reg, uint8_t value)
{
    x86_outb((uint16_t) (port + reg), value);
}

/**
 * @funcname uart_init
 *
 * @description
 * Sets up a 16550 UART for the hypervisor console: 38400 baud, 8 data bits,
 * no parity, one stop bit, FIFOs on, no interrupts.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The UART's I/O base address.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UART_X86_64_UART_INIT_01}: @p uart_init() shall set up a 16550
 *   UART for the console of the hypervisor: 38400 baud, 8 data bits, no parity,
 *   one stop bit, FIFOs on, no interrupts.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_X86_64_UART_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_UART_X86_64_UART_INIT_01}: @p uart_init() shall write to the
 *   UART at @p port with @p uart_out(), in this order: @p{0x00} to
 *   @p{UART_IER}, @p{0x80} to @p{UART_LCR}, @p{0x03} to @p{UART_DLL}, @p{0x00}
 *   to @p{UART_DLM}, @p{0x03} to @p{UART_LCR}, @p{0xC7} to @p{UART_FCR} and
 *   @p{0x03} to @p{UART_MCR}.
 *   @traced_from{HLRQ_UART_X86_64_UART_INIT_01}
 *
 * @design
 * 1. Call @p uart_out() with the arguments @p port, @p{UART_IER} and @p{0x00U}.
 *    @llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 2. Call @p uart_out() with the arguments @p port, @p{UART_LCR} and @p{0x80U}.
 *    @llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 3. Call @p uart_out() with the arguments @p port, @p{UART_DLL} and @p{0x03U}.
 *    @llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 4. Call @p uart_out() with the arguments @p port, @p{UART_DLM} and @p{0x00U}.
 *    @llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 5. Call @p uart_out() with the arguments @p port, @p{UART_LCR} and @p{0x03U}.
 *    @llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 6. Call @p uart_out() with the arguments @p port, @p{UART_FCR} and @p{0xC7U}.
 *    @llrref{LLRQ_UART_X86_64_UART_INIT_01}
 * 7. Call @p uart_out() with the arguments @p port, @p{UART_MCR} and @p{0x03U}.
 *    @llrref{LLRQ_UART_X86_64_UART_INIT_01}
 *
 * @calls
 * - uart_out()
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
 * @funcname uart_putc
 *
 * @description
 * Writes a character to a 16550 UART, waiting for room in it.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The UART's I/O base address.}
 * @row{c, char, [in] The character.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UART_X86_64_UART_PUTC_01}: @p uart_putc() shall write a
 *   character to a 16550 UART, waiting for room.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_X86_64_UART_PUTC_01, LLRQ_UART_X86_64_UART_PUTC_02}
 *
 * @llr
 * - @llrid{LLRQ_UART_X86_64_UART_PUTC_01}: @p uart_putc() shall call
 *   @p x86_pause() while @p{UART_LSR_THRE} is 0 in the byte that @p x86_inb()
 *   reads from @p port plus @p{UART_LSR}.
 *   @traced_from{HLRQ_UART_X86_64_UART_PUTC_01}
 * - @llrid{LLRQ_UART_X86_64_UART_PUTC_02}: When @p{UART_LSR_THRE} is set,
 *   @p uart_putc() shall call @p uart_out() once with @p port, @p{UART_THR} and
 *   the character @p c.
 *   @traced_from{HLRQ_UART_X86_64_UART_PUTC_01}
 *
 * @design
 * 1. While @p{(x86_inb((uint16_t) (port + UART_LSR)) & UART_LSR_THRE)} is equal
 *    to @p{0U}: @llrref{LLRQ_UART_X86_64_UART_PUTC_01}
 *    1. Call @p x86_pause().
 * 2. Call @p uart_out() with the arguments @p port, @p{UART_THR} and
 *    @p{(uint8_t) c}. @llrref{LLRQ_UART_X86_64_UART_PUTC_02}
 *
 * @calls
 * - x86_inb()
 * - x86_pause()
 * - uart_out()
 */
void uart_putc(uint16_t port, char c)
{
    while ((x86_inb((uint16_t) (port + UART_LSR)) & UART_LSR_THRE) == 0U) {
        x86_pause();
    }
    uart_out(port, UART_THR, (uint8_t) c);
}

/**
 * @funcname hv_port_name
 *
 * @description
 * Returns the name of a host serial port, for the messages.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port's I/O base address, or HV_PORT_NONE.}
 * @endtable
 *
 * @return "COM1" to "COM4", or "none".
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{name, const char *, The name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_X86_64_HV_PORT_NAME_01}: If @p port is the host serial
 *   port COM1, COM2, COM3 or COM4, @p hv_port_name() shall return its name for
 *   the messages: @p{"COM1"}, @p{"COM2"}, @p{"COM3"} or @p{"COM4"}.
 *   @traced_from{SRQ_HV_BOOT_006, SRQ_HV_CFG_004}
 *   @traces_to{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 * - @hlrid{HLRQ_UART_X86_64_HV_PORT_NAME_02}: If @p port is no host serial
 *   port, @p hv_port_name() shall return @p{"none"}.
 *   @traced_from{SRQ_HV_BOOT_006, SRQ_HV_CFG_004}
 *   @traces_to{LLRQ_UART_X86_64_HV_PORT_NAME_02}
 *
 * @llr
 * - @llrid{LLRQ_UART_X86_64_HV_PORT_NAME_01}: If @p port is @p{HV_PORT_COM1},
 *   @p{HV_PORT_COM2}, @p{HV_PORT_COM3} or @p{HV_PORT_COM4}, @p hv_port_name()
 *   shall return @p{"COM1"}, @p{"COM2"}, @p{"COM3"} or @p{"COM4"}, in this
 *   order.
 *   @traced_from{HLRQ_UART_X86_64_HV_PORT_NAME_01}
 * - @llrid{LLRQ_UART_X86_64_HV_PORT_NAME_02}: If @p port is none of
 *   @p{HV_PORT_COM1}, @p{HV_PORT_COM2}, @p{HV_PORT_COM3} and @p{HV_PORT_COM4},
 *   @p hv_port_name() shall return @p{"none"}.
 *   @traced_from{HLRQ_UART_X86_64_HV_PORT_NAME_02}
 *
 * @design
 * 1. Depending on @p{port}: @llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01},
 *    @llrref{LLRQ_UART_X86_64_HV_PORT_NAME_02}
 *    1. Case @p{HV_PORT_COM1}: @llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 *       1. Set @p name to @p{"COM1"}.
 *       2. Leave the switch.
 *    2. Case @p{HV_PORT_COM2}: @llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 *       1. Set @p name to @p{"COM2"}.
 *       2. Leave the switch.
 *    3. Case @p{HV_PORT_COM3}: @llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 *       1. Set @p name to @p{"COM3"}.
 *       2. Leave the switch.
 *    4. Case @p{HV_PORT_COM4}: @llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01}
 *       1. Set @p name to @p{"COM4"}.
 *       2. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_UART_X86_64_HV_PORT_NAME_02}
 *       1. Set @p name to @p{"none"}.
 *       2. Leave the switch.
 * 2. Return @p name. @llrref{LLRQ_UART_X86_64_HV_PORT_NAME_01},
 *    @llrref{LLRQ_UART_X86_64_HV_PORT_NAME_02}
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
