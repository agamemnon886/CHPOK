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
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file and
 * its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and declarations
 * are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/arm64/uart.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: the low level requirements
 * name the register and range helpers that the functions call; the high
 * level requirements trace to the system requirements split into
 * requirements of one "shall" each.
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
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 */

/**
 * @file
 * The host's serial ports, polled: COM1 and COM2 are QEMU's PL011s, COM3
 * and up 16550s on the PCI bus (pci.c finds them), whose registers are in
 * the PCI I/O space window, one byte each. They carry the hypervisor's
 * console and the guest serial ports that are not passed through
 * (vuart.c).
 */

#include <arch/internal.h>

// COM1 to COM16, by number (index 0 unused).
static host_port_t ports[HV_NB_PORTS + 1U];

/**
 * @funcname reg_read32
 *
 * @description
 * Reads a 32-bit UART register (PL011).
 *
 * @params
 * @table
 * @row{address, uint64_t, [in] The register's physical address.}
 * @endtable
 *
 * @return The register value.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UART_REG_READ32_01}: @p reg_read32() shall read a 32-bit
 *   register of a PL011 UART.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_REG_READ32_01}
 *
 * @llr
 * - @llrid{LLRQ_UART_REG_READ32_01}: @p reg_read32() shall return the 32-bit
 *   value at the address @p address, read once.
 *   @traced_from{HLRQ_UART_REG_READ32_01}
 *
 * @design
 * 1. Return the value at @p{(const volatile uint32_t *) (uintptr_t) address}.
 *    @llrref{LLRQ_UART_REG_READ32_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (the register accessors below): the
 * UARTs' registers are used by physical address (identity-mapped),
 * converted to pointers.
 */
static uint32_t reg_read32(uint64_t address)
{
    return *(const volatile uint32_t *) (uintptr_t) address;
}

/**
 * @funcname reg_write32
 *
 * @description
 * Writes a 32-bit UART register (PL011).
 *
 * @params
 * @table
 * @row{address, uint64_t, [in] The register's physical address.}
 * @row{value, uint32_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UART_REG_WRITE32_01}: @p reg_write32() shall write a 32-bit
 *   register of a PL011 UART.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_REG_WRITE32_01}
 *
 * @llr
 * - @llrid{LLRQ_UART_REG_WRITE32_01}: @p reg_write32() shall write the 32-bit
 *   value @p value once at the address @p address.
 *   @traced_from{HLRQ_UART_REG_WRITE32_01}
 *
 * @design
 * 1. Set @p{*(volatile uint32_t *) (uintptr_t) address} to @p value.
 *    @llrref{LLRQ_UART_REG_WRITE32_01}
 *
 * @calls
 * None.
 */
static void reg_write32(uint64_t address, uint32_t value)
{
    *(volatile uint32_t *) (uintptr_t) address = value;
}

/**
 * @funcname reg_read8
 *
 * @description
 * Reads an 8-bit UART register (16550).
 *
 * @params
 * @table
 * @row{address, uint64_t, [in] The register's physical address.}
 * @endtable
 *
 * @return The register value.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UART_REG_READ8_01}: @p reg_read8() shall read an 8-bit register
 *   of a 16550 UART.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_REG_READ8_01}
 *
 * @llr
 * - @llrid{LLRQ_UART_REG_READ8_01}: @p reg_read8() shall return the byte at the
 *   address @p address, read once.
 *   @traced_from{HLRQ_UART_REG_READ8_01}
 *
 * @design
 * 1. Return the value at @p{(const volatile uint8_t *) (uintptr_t) address}.
 *    @llrref{LLRQ_UART_REG_READ8_01}
 *
 * @calls
 * None.
 */
static uint8_t reg_read8(uint64_t address)
{
    return *(const volatile uint8_t *) (uintptr_t) address;
}

/**
 * @funcname reg_write8
 *
 * @description
 * Writes an 8-bit UART register (16550).
 *
 * @params
 * @table
 * @row{address, uint64_t, [in] The register's physical address.}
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
 * - @hlrid{HLRQ_UART_REG_WRITE8_01}: @p reg_write8() shall write an 8-bit
 *   register of a 16550 UART.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_REG_WRITE8_01}
 *
 * @llr
 * - @llrid{LLRQ_UART_REG_WRITE8_01}: @p reg_write8() shall write the byte
 *   @p value once at the address @p address.
 *   @traced_from{HLRQ_UART_REG_WRITE8_01}
 *
 * @design
 * 1. Set @p{*(volatile uint8_t *) (uintptr_t) address} to @p value.
 *    @llrref{LLRQ_UART_REG_WRITE8_01}
 *
 * @calls
 * None.
 */
static void reg_write8(uint64_t address, uint8_t value)
{
    *(volatile uint8_t *) (uintptr_t) address = value;
}

/**
 * @funcname port_of
 *
 * @description
 * Returns the host port with a number, if it exists.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number (1 for COM1).}
 * @endtable
 *
 * @return The port, or NULL if there is none.
 *
 * @globals
 * @table
 * @row{ports, host_port_t[HV_NB_PORTS + 1U], COM1 to COM16, by number:
 *   registers and kind}
 * @endtable
 *
 * @locals
 * @table
 * @row{p, const host_port_t *, The port, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_PORT_OF_01}: If the serial port of the host with the
 *   number @p port exists, @p port_of() shall return it.
 *   @traced_from{SRQ_HV_CFG_004}
 *   @traces_to{LLRQ_UART_PORT_OF_01}
 * - @hlrid{HLRQ_UART_PORT_OF_02}: If no serial port of the host has the number
 *   @p port, @p port_of() shall return @p NULL.
 *   @traced_from{SRQ_HV_CFG_004}
 *   @traces_to{LLRQ_UART_PORT_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_UART_PORT_OF_01}: If @p port is from @p{HV_PORT_COM1} to
 *   @p{HV_NB_PORTS} and @p base of @p{ports[port]} is not 0, @p port_of() shall
 *   return the address of @p{ports[port]}.
 *   @traced_from{HLRQ_UART_PORT_OF_01}
 * - @llrid{LLRQ_UART_PORT_OF_02}: If @p port is less than @p{HV_PORT_COM1}, or
 *   more than @p{HV_NB_PORTS}, or @p base of @p{ports[port]} is 0, @p port_of()
 *   shall return NULL.
 *   @traced_from{HLRQ_UART_PORT_OF_02}
 *
 * @design
 * 1. Set @p p to @p NULL. @llrref{LLRQ_UART_PORT_OF_02}
 * 2. If @p port is greater than or equal to @p{HV_PORT_COM1} and @p port is
 *    less than or equal to @p{HV_NB_PORTS} and @p{ports[port].base} is not
 *    equal to @p{0U}: @llrref{LLRQ_UART_PORT_OF_01}
 *    1. Set @p p to the address of @p{ports[port]}.
 * 3. Return @p p. @llrref{LLRQ_UART_PORT_OF_01}, @llrref{LLRQ_UART_PORT_OF_02}
 *
 * @calls
 * None.
 */
static const host_port_t *port_of(uint16_t port)
{
    const host_port_t *p = NULL;

    if ((port >= HV_PORT_COM1) && (port <= HV_NB_PORTS)
        && (ports[port].base != 0U)) {
        p = &ports[port];
    }
    return p;
}

/**
 * @funcname hv_uart_add
 *
 * @description
 * Records that a host COM port exists (from the device tree or the PCI scan).
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @row{base, uint64_t, [in] The physical address of its registers.}
 * @row{pl011, bool, [in] true for a PL011, false for a 16550.}
 * @endtable
 *
 * @globals
 * @table
 * @row{ports, host_port_t[HV_NB_PORTS + 1U], COM1 to COM16, by number:
 *   registers and kind}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UART_HV_UART_ADD_01}: @p hv_uart_add() shall record that a
 *   serial port of the host exists, with its address and kind.
 *   @traced_from{SRQ_HV_CON_006, SRQ_HV_CFG_004}
 *   @traces_to{LLRQ_UART_HV_UART_ADD_01}
 *
 * @llr
 * - @llrid{LLRQ_UART_HV_UART_ADD_01}: If and only if @p port is from
 *   @p{HV_PORT_COM1} to @p{HV_NB_PORTS}, @p hv_uart_add() shall set @p base of
 *   @p{ports[port]} to @p base and @p pl011 of @p{ports[port]} to @p pl011.
 *   @traced_from{HLRQ_UART_HV_UART_ADD_01}
 *
 * @design
 * 1. If @p port is greater than or equal to @p{HV_PORT_COM1} and @p port is
 *    less than or equal to @p{HV_NB_PORTS}: @llrref{LLRQ_UART_HV_UART_ADD_01}
 *    1. Set @p{ports[port].base} to @p base.
 *    2. Set @p{ports[port].pl011} to @p pl011.
 *
 * @calls
 * None.
 */
void hv_uart_add(uint16_t port, uint64_t base, bool pl011)
{
    if ((port >= HV_PORT_COM1) && (port <= HV_NB_PORTS)) {
        ports[port].base = base;
        ports[port].pl011 = pl011;
    }
}

/**
 * @funcname hv_uart_present
 *
 * @description
 * Tells whether a host COM port exists.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @endtable
 *
 * @return true if it exists.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UART_HV_UART_PRESENT_01}: If the serial port of the host with
 *   the number @p port exists, @p hv_uart_present() shall return true.
 *   @traced_from{SRQ_HV_ERR_004}
 *   @traces_to{LLRQ_UART_HV_UART_PRESENT_01}
 * - @hlrid{HLRQ_UART_HV_UART_PRESENT_02}: If no serial port of the host has the
 *   number @p port, @p hv_uart_present() shall return false.
 *   @traced_from{SRQ_HV_ERR_004}
 *   @traces_to{LLRQ_UART_HV_UART_PRESENT_01}
 *
 * @llr
 * - @llrid{LLRQ_UART_HV_UART_PRESENT_01}: @p hv_uart_present() shall return
 *   true if @p port_of() returns a port for @p port, and false if it returns
 *   NULL.
 *   @traced_from{HLRQ_UART_HV_UART_PRESENT_01, HLRQ_UART_HV_UART_PRESENT_02}
 *
 * @design
 * 1. Return @p{port_of(port) != NULL}. @llrref{LLRQ_UART_HV_UART_PRESENT_01}
 *
 * @calls
 * - port_of()
 */
bool hv_uart_present(uint16_t port)
{
    return port_of(port) != NULL;
}

/**
 * @funcname hv_uart_is_pl011
 *
 * @description
 * Tells whether a host COM port is a PL011 (one that can be passed through to a
 * guest).
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @endtable
 *
 * @return true for an existing PL011.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, const host_port_t *, The port, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_HV_UART_IS_PL011_01}: If the serial port of the host with
 *   the number @p port exists and is a PL011, which a guest can use directly,
 *   @p hv_uart_is_pl011() shall return true.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_UART_HV_UART_IS_PL011_01}
 * - @hlrid{HLRQ_UART_HV_UART_IS_PL011_02}: If the serial port of the host with
 *   the number @p port does not exist or is not a PL011, @p hv_uart_is_pl011()
 *   shall return false.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_UART_HV_UART_IS_PL011_02}
 *
 * @llr
 * - @llrid{LLRQ_UART_HV_UART_IS_PL011_01}: If @p port_of() returns a port for
 *   @p port and @p pl011 of that port is true, @p hv_uart_is_pl011() shall
 *   return true.
 *   @traced_from{HLRQ_UART_HV_UART_IS_PL011_01}
 * - @llrid{LLRQ_UART_HV_UART_IS_PL011_02}: If @p port_of() returns NULL for
 *   @p port, or @p pl011 of the port is false, @p hv_uart_is_pl011() shall
 *   return false.
 *   @traced_from{HLRQ_UART_HV_UART_IS_PL011_02}
 *
 * @design
 * 1. Call @p port_of() with the argument @p port, and store the result in @p p.
 *    @llrref{LLRQ_UART_HV_UART_IS_PL011_01},
 *    @llrref{LLRQ_UART_HV_UART_IS_PL011_02}
 * 2. Return @p{(p != NULL) && p->pl011}.
 *    @llrref{LLRQ_UART_HV_UART_IS_PL011_01},
 *    @llrref{LLRQ_UART_HV_UART_IS_PL011_02}
 *
 * @calls
 * - port_of()
 */
bool hv_uart_is_pl011(uint16_t port)
{
    const host_port_t *p = port_of(port);

    return (p != NULL) && p->pl011;
}

/**
 * @funcname hv_uart_base
 *
 * @description
 * Returns the physical address of the registers of a host COM port.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @endtable
 *
 * @return The address, or 0 if there is no such port.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, const host_port_t *, The port, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_HV_UART_BASE_01}: If the serial port of the host with the
 *   number @p port exists, @p hv_uart_base() shall return the address of its
 *   registers.
 *   @traced_from{SRQ_HV_MEM_003}
 *   @traces_to{LLRQ_UART_HV_UART_BASE_01}
 * - @hlrid{HLRQ_UART_HV_UART_BASE_02}: If no serial port of the host has the
 *   number @p port, @p hv_uart_base() shall return 0.
 *   @traced_from{SRQ_HV_MEM_003}
 *   @traces_to{LLRQ_UART_HV_UART_BASE_02}
 *
 * @llr
 * - @llrid{LLRQ_UART_HV_UART_BASE_01}: If @p port_of() returns a port for
 *   @p port, @p hv_uart_base() shall return @p base of that port.
 *   @traced_from{HLRQ_UART_HV_UART_BASE_01}
 * - @llrid{LLRQ_UART_HV_UART_BASE_02}: If @p port_of() returns NULL for
 *   @p port, @p hv_uart_base() shall return 0.
 *   @traced_from{HLRQ_UART_HV_UART_BASE_02}
 *
 * @design
 * 1. Call @p port_of() with the argument @p port, and store the result in @p p.
 *    @llrref{LLRQ_UART_HV_UART_BASE_01}, @llrref{LLRQ_UART_HV_UART_BASE_02}
 * 2. If @p p is not NULL: @llrref{LLRQ_UART_HV_UART_BASE_01}
 *    1. Return @p{p->base}.
 * 3. Otherwise: @llrref{LLRQ_UART_HV_UART_BASE_02}
 *    1. Return @p{0U}.
 *
 * @calls
 * - port_of()
 */
uint64_t hv_uart_base(uint16_t port)
{
    const host_port_t *p = port_of(port);

    if (p != NULL) {
        return p->base;
    } else {
        return 0U;
    }
}

/**
 * @funcname hv_port_name
 *
 * @description
 * Returns the name of a host serial port, for the messages.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number, or HV_PORT_NONE.}
 * @endtable
 *
 * @return "COM1" to "COM16", or "none".
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port_names, static const char *const[HV_NB_PORTS + 1U], The names, by
 *   number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_ARM64_HV_PORT_NAME_01}: If @p port is from 1 to 16,
 *   @p hv_port_name() shall return its name for the messages, @p{"COM1"} to
 *   @p{"COM16"}.
 *   @traced_from{SRQ_HV_BOOT_006, SRQ_HV_CFG_004}
 *   @traces_to{LLRQ_UART_ARM64_HV_PORT_NAME_01}
 * - @hlrid{HLRQ_UART_ARM64_HV_PORT_NAME_02}: If @p port is 0 or greater than
 *   @p{HV_NB_PORTS}, @p hv_port_name() shall return @p{"none"}.
 *   @traced_from{SRQ_HV_BOOT_006, SRQ_HV_CFG_004}
 *   @traces_to{LLRQ_UART_ARM64_HV_PORT_NAME_01,
 *     LLRQ_UART_ARM64_HV_PORT_NAME_02}
 *
 * @llr
 * - @llrid{LLRQ_UART_ARM64_HV_PORT_NAME_01}: If @p port is @p{HV_NB_PORTS} or
 *   less, @p hv_port_name() shall return the name of the port: @p{"none"} for
 *   0, and @p{"COM1"} to @p{"COM16"} for 1 to 16.
 *   @traced_from{HLRQ_UART_ARM64_HV_PORT_NAME_01,
 *     HLRQ_UART_ARM64_HV_PORT_NAME_02}
 * - @llrid{LLRQ_UART_ARM64_HV_PORT_NAME_02}: If @p port is more than
 *   @p{HV_NB_PORTS}, @p hv_port_name() shall return @p{"none"}.
 *   @traced_from{HLRQ_UART_ARM64_HV_PORT_NAME_02}
 *
 * @design
 * 1. If @p port is less than or equal to @p{HV_NB_PORTS}:
 *    @llrref{LLRQ_UART_ARM64_HV_PORT_NAME_01}
 *    1. Return @p{port_names[port]}.
 * 2. Otherwise: @llrref{LLRQ_UART_ARM64_HV_PORT_NAME_02}
 *    1. Return @p{port_names[0]}.
 *
 * @calls
 * None.
 */
const char *hv_port_name(uint16_t port)
{
    static const char *const port_names[HV_NB_PORTS + 1U] = {
        "none", "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7",
        "COM8", "COM9", "COM10", "COM11", "COM12", "COM13", "COM14",
        "COM15", "COM16"
    };

    if (port <= HV_NB_PORTS) {
        return port_names[port];
    } else {
        return port_names[0];
    }
}

/**
 * @funcname uart_init
 *
 * @description
 * Sets up a host port for the hypervisor console: a 16550 gets 38400 baud, 8
 * data bits, no parity, one stop bit, FIFOs on, no interrupts; QEMU's PL011
 * needs nothing.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, const host_port_t *, The port, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_ARM64_UART_INIT_01}: @p uart_init() shall set up a port of
 *   the host for the console of the hypervisor: a 16550 at 38400 baud, 8 data
 *   bits, no parity, one stop bit, FIFOs on and no interrupts; a PL011 as it
 *   is.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_ARM64_UART_INIT_01, LLRQ_UART_ARM64_UART_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_UART_ARM64_UART_INIT_01}: If @p port_of() returns a port for
 *   @p port and @p pl011 of that port is false, @p uart_init() shall write with
 *   @p reg_write8(), at the base of the port plus the register, in this order:
 *   @p{0x00} to @p{UART_IER}, @p{0x80} to @p{UART_LCR}, @p{0x03} to
 *   @p{UART_DLL}, @p{0x00} to @p{UART_DLM}, @p{0x03} to @p{UART_LCR}, @p{0xC7}
 *   to @p{UART_FCR} and @p{0x03} to @p{UART_MCR}.
 *   @traced_from{HLRQ_UART_ARM64_UART_INIT_01}
 * - @llrid{LLRQ_UART_ARM64_UART_INIT_02}: If @p port_of() returns NULL for
 *   @p port, or @p pl011 of the port is true, @p uart_init() shall write no
 *   register.
 *   @traced_from{HLRQ_UART_ARM64_UART_INIT_01}
 *
 * @design
 * 1. Call @p port_of() with the argument @p port, and store the result in @p p.
 *    @llrref{LLRQ_UART_ARM64_UART_INIT_01},
 *    @llrref{LLRQ_UART_ARM64_UART_INIT_02}
 * 2. If @p p is not NULL and @p{p->pl011} is false:
 *    @llrref{LLRQ_UART_ARM64_UART_INIT_01},
 *    @llrref{LLRQ_UART_ARM64_UART_INIT_02}
 *    1. Call @p reg_write8() with the arguments @p{p->base + UART_IER} and
 *       @p{0x00U}.
 *    2. Call @p reg_write8() with the arguments @p{p->base + UART_LCR} and
 *       @p{0x80U}.
 *    3. Call @p reg_write8() with the arguments @p{p->base + UART_DLL} and
 *       @p{0x03U}.
 *    4. Call @p reg_write8() with the arguments @p{p->base + UART_DLM} and
 *       @p{0x00U}.
 *    5. Call @p reg_write8() with the arguments @p{p->base + UART_LCR} and
 *       @p{0x03U}.
 *    6. Call @p reg_write8() with the arguments @p{p->base + UART_FCR} and
 *       @p{0xC7U}.
 *    7. Call @p reg_write8() with the arguments @p{p->base + UART_MCR} and
 *       @p{0x03U}.
 *
 * @calls
 * - port_of()
 * - reg_write8()
 */
void uart_init(uint16_t port)
{
    const host_port_t *p = port_of(port);

    if ((p != NULL) && !p->pl011) {
        reg_write8(p->base + UART_IER, 0x00U);     // No interrupts
        reg_write8(p->base + UART_LCR, 0x80U);     // DLAB: set the divisor
        reg_write8(p->base + UART_DLL, 0x03U);     // 38400 baud
        reg_write8(p->base + UART_DLM, 0x00U);
        reg_write8(p->base + UART_LCR, 0x03U);     // 8 bits, no parity, 1 stop
        reg_write8(p->base + UART_FCR, 0xC7U);     // FIFOs on and cleared
        reg_write8(p->base + UART_MCR, 0x03U);     // DTR, RTS
    }
}

/**
 * @funcname tx_ready
 *
 * @description
 * Tells whether a host port can take a byte now.
 *
 * @params
 * @table
 * @row{p, const host_port_t *, [in] The port.}
 * @endtable
 *
 * @return true if there is room.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ready, bool, Whether there is room}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_TX_READY_01}: If a port of the host can take a byte,
 *   @p tx_ready() shall return true.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_TX_READY_01, LLRQ_UART_TX_READY_02}
 * - @hlrid{HLRQ_UART_TX_READY_02}: If a port of the host cannot take a byte,
 *   @p tx_ready() shall return false.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_TX_READY_01, LLRQ_UART_TX_READY_02}
 *
 * @llr
 * - @llrid{LLRQ_UART_TX_READY_01}: If @p pl011 of the port is true,
 *   @p tx_ready() shall return true if @p{PL011_FR_TXFF} is not set in the
 *   32-bit register (@p reg_read32()) at the base of the port plus
 *   @p{PL011_FR}, and false if it is set.
 *   @traced_from{HLRQ_UART_TX_READY_01, HLRQ_UART_TX_READY_02}
 * - @llrid{LLRQ_UART_TX_READY_02}: If @p pl011 of the port is false,
 *   @p tx_ready() shall return true if @p{UART_LSR_THRE} is set in the 8-bit
 *   register (@p reg_read8()) at the base of the port plus @p{UART_LSR}, and
 *   false if it is not.
 *   @traced_from{HLRQ_UART_TX_READY_01, HLRQ_UART_TX_READY_02}
 *
 * @design
 * 1. If @p{p->pl011} is true: @llrref{LLRQ_UART_TX_READY_01}
 *    1. Set @p ready to
 *       @p{(reg_read32(p->base + PL011_FR) & PL011_FR_TXFF) == 0U}.
 * 2. Otherwise: @llrref{LLRQ_UART_TX_READY_02}
 *    1. Set @p ready to
 *       @p{(reg_read8(p->base + UART_LSR) & UART_LSR_THRE) != 0U}.
 * 3. Return @p ready. @llrref{LLRQ_UART_TX_READY_01},
 *    @llrref{LLRQ_UART_TX_READY_02}
 *
 * @calls
 * - reg_read32()
 * - reg_read8()
 */
static bool tx_ready(const host_port_t *p)
{
    bool ready;

    if (p->pl011) {
        ready = (reg_read32(p->base + PL011_FR) & PL011_FR_TXFF) == 0U;
    } else {
        ready = (reg_read8(p->base + UART_LSR) & UART_LSR_THRE) != 0U;
    }
    return ready;
}

/**
 * @funcname hv_uart_write
 *
 * @description
 * Writes a byte to a host port, waiting for room in it; without a port the byte
 * is dropped.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @row{byte, uint8_t, [in] The byte.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, const host_port_t *, The port, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_HV_UART_WRITE_01}: @p hv_uart_write() shall write a byte
 *   to a port of the host, waiting for room, and drop it without a port.
 *   @traced_from{SRQ_HV_CON_001, SRQ_HV_CON_007, SRQ_HV_CON_004}
 *   @traces_to{LLRQ_UART_HV_UART_WRITE_01, LLRQ_UART_HV_UART_WRITE_02,
 *     LLRQ_UART_HV_UART_WRITE_03, LLRQ_UART_HV_UART_WRITE_04}
 *
 * @llr
 * - @llrid{LLRQ_UART_HV_UART_WRITE_01}: If @p port_of() returns a port for
 *   @p port, @p hv_uart_write() shall call @p arm64_yield() while @p tx_ready()
 *   returns false for that port.
 *   @traced_from{HLRQ_UART_HV_UART_WRITE_01}
 * - @llrid{LLRQ_UART_HV_UART_WRITE_02}: If @p port_of() returns a port whose
 *   @p pl011 is true, @p hv_uart_write() shall, when @p tx_ready() returns
 *   true, write @p byte once with @p reg_write32() at the base of the port plus
 *   @p{PL011_DR}.
 *   @traced_from{HLRQ_UART_HV_UART_WRITE_01}
 * - @llrid{LLRQ_UART_HV_UART_WRITE_03}: If @p port_of() returns a port whose
 *   @p pl011 is false, @p hv_uart_write() shall, when @p tx_ready() returns
 *   true, write @p byte once with @p reg_write8() at the base of the port plus
 *   @p{UART_THR}.
 *   @traced_from{HLRQ_UART_HV_UART_WRITE_01}
 * - @llrid{LLRQ_UART_HV_UART_WRITE_04}: If @p port_of() returns NULL for
 *   @p port, @p hv_uart_write() shall write no register.
 *   @traced_from{HLRQ_UART_HV_UART_WRITE_01}
 *
 * @design
 * 1. Call @p port_of() with the argument @p port, and store the result in @p p.
 *    @llrref{LLRQ_UART_HV_UART_WRITE_01}, @llrref{LLRQ_UART_HV_UART_WRITE_02},
 *    @llrref{LLRQ_UART_HV_UART_WRITE_03}, @llrref{LLRQ_UART_HV_UART_WRITE_04}
 * 2. If @p p is not NULL: @llrref{LLRQ_UART_HV_UART_WRITE_01},
 *    @llrref{LLRQ_UART_HV_UART_WRITE_02}, @llrref{LLRQ_UART_HV_UART_WRITE_03},
 *    @llrref{LLRQ_UART_HV_UART_WRITE_04}
 *    1. While @p{tx_ready(p)} is false: @llrref{LLRQ_UART_HV_UART_WRITE_01}
 *       1. Call @p arm64_yield().
 *    2. If @p{p->pl011} is true: @llrref{LLRQ_UART_HV_UART_WRITE_02}
 *       1. Call @p reg_write32() with the arguments @p{p->base + PL011_DR} and
 *          @p byte.
 *    3. Otherwise: @llrref{LLRQ_UART_HV_UART_WRITE_03}
 *       1. Call @p reg_write8() with the arguments @p{p->base + UART_THR} and
 *          @p byte.
 *
 * @calls
 * - port_of()
 * - tx_ready()
 * - arm64_yield()
 * - reg_write32()
 * - reg_write8()
 */
void hv_uart_write(uint16_t port, uint8_t byte)
{
    const host_port_t *p = port_of(port);

    if (p != NULL) {
        while (!tx_ready(p)) {
            arm64_yield();
        }
        if (p->pl011) {
            reg_write32(p->base + PL011_DR, byte);
        } else {
            reg_write8(p->base + UART_THR, byte);
        }
    }
}

/**
 * @funcname uart_putc
 *
 * @description
 * Writes a character of the hypervisor's console.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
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
 * - @hlrid{HLRQ_UART_ARM64_UART_PUTC_01}: @p uart_putc() shall write a
 *   character of the console of the hypervisor.
 *   @traced_from{SRQ_HV_CON_001}
 *   @traces_to{LLRQ_UART_ARM64_UART_PUTC_01}
 *
 * @llr
 * - @llrid{LLRQ_UART_ARM64_UART_PUTC_01}: @p uart_putc() shall call
 *   @p hv_uart_write() once with @p port and the character @p c.
 *   @traced_from{HLRQ_UART_ARM64_UART_PUTC_01}
 *
 * @design
 * 1. Call @p hv_uart_write() with the arguments @p port and @p{(uint8_t) c}.
 *    @llrref{LLRQ_UART_ARM64_UART_PUTC_01}
 *
 * @calls
 * - hv_uart_write()
 */
void uart_putc(uint16_t port, char c)
{
    hv_uart_write(port, (uint8_t) c);
}

/**
 * @funcname hv_uart_rx_ready
 *
 * @description
 * Tells whether a host port has received a byte.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @endtable
 *
 * @return true if a byte can be read (false without a port).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, const host_port_t *, The port, or NULL}
 * @row{ready, bool, Whether a byte was received}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_HV_UART_RX_READY_01}: If the serial port of the host with
 *   the number @p port exists and has received a byte, @p hv_uart_rx_ready()
 *   shall return true.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_UART_HV_UART_RX_READY_02, LLRQ_UART_HV_UART_RX_READY_03}
 * - @hlrid{HLRQ_UART_HV_UART_RX_READY_02}: If the serial port of the host with
 *   the number @p port does not exist or has received no byte,
 *   @p hv_uart_rx_ready() shall return false.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_UART_HV_UART_RX_READY_01, LLRQ_UART_HV_UART_RX_READY_02,
 *     LLRQ_UART_HV_UART_RX_READY_03}
 *
 * @llr
 * - @llrid{LLRQ_UART_HV_UART_RX_READY_01}: If @p port_of() returns NULL for
 *   @p port, @p hv_uart_rx_ready() shall return false.
 *   @traced_from{HLRQ_UART_HV_UART_RX_READY_02}
 * - @llrid{LLRQ_UART_HV_UART_RX_READY_02}: If @p port_of() returns a port whose
 *   @p pl011 is true, @p hv_uart_rx_ready() shall return true if
 *   @p{PL011_FR_RXFE} is not set in the 32-bit register (@p reg_read32()) at
 *   the base of the port plus @p{PL011_FR}, and false if it is set.
 *   @traced_from{HLRQ_UART_HV_UART_RX_READY_01, HLRQ_UART_HV_UART_RX_READY_02}
 * - @llrid{LLRQ_UART_HV_UART_RX_READY_03}: If @p port_of() returns a port whose
 *   @p pl011 is false, @p hv_uart_rx_ready() shall return true if
 *   @p{UART_LSR_DR} is set in the 8-bit register (@p reg_read8()) at the base
 *   of the port plus @p{UART_LSR}, and false if it is not.
 *   @traced_from{HLRQ_UART_HV_UART_RX_READY_01, HLRQ_UART_HV_UART_RX_READY_02}
 *
 * @design
 * 1. Call @p port_of() with the argument @p port, and store the result in @p p.
 *    @llrref{LLRQ_UART_HV_UART_RX_READY_01},
 *    @llrref{LLRQ_UART_HV_UART_RX_READY_02},
 *    @llrref{LLRQ_UART_HV_UART_RX_READY_03}
 * 2. Set @p ready to @p false. @llrref{LLRQ_UART_HV_UART_RX_READY_01}
 * 3. If @p p is NULL: @llrref{LLRQ_UART_HV_UART_RX_READY_01}
 * 4. Otherwise, if @p{p->pl011} is true: @llrref{LLRQ_UART_HV_UART_RX_READY_02}
 *    1. Set @p ready to
 *       @p{(reg_read32(p->base + PL011_FR) & PL011_FR_RXFE) == 0U}.
 * 5. Otherwise: @llrref{LLRQ_UART_HV_UART_RX_READY_03}
 *    1. Set @p ready to
 *       @p{(reg_read8(p->base + UART_LSR) & UART_LSR_DR) != 0U}.
 * 6. Return @p ready. @llrref{LLRQ_UART_HV_UART_RX_READY_01},
 *    @llrref{LLRQ_UART_HV_UART_RX_READY_02},
 *    @llrref{LLRQ_UART_HV_UART_RX_READY_03}
 *
 * @calls
 * - port_of()
 * - reg_read32()
 * - reg_read8()
 */
bool hv_uart_rx_ready(uint16_t port)
{
    const host_port_t *p = port_of(port);
    bool ready = false;

    if (p == NULL) {
        // Nothing comes.
    } else if (p->pl011) {
        ready = (reg_read32(p->base + PL011_FR) & PL011_FR_RXFE) == 0U;
    } else {
        ready = (reg_read8(p->base + UART_LSR) & UART_LSR_DR) != 0U;
    }
    return ready;
}

/**
 * @funcname hv_uart_read
 *
 * @description
 * Reads the next byte that a host port has received.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @endtable
 *
 * @return The byte, or 0 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, const host_port_t *, The port, or NULL}
 * @row{byte, uint8_t, The byte read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_HV_UART_READ_01}: If the serial port of the host with the
 *   number @p port exists and has received a byte, @p hv_uart_read() shall read
 *   that byte and return it.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_UART_HV_UART_READ_01, LLRQ_UART_HV_UART_READ_02}
 * - @hlrid{HLRQ_UART_HV_UART_READ_02}: If the serial port of the host with the
 *   number @p port does not exist or has received no byte, @p hv_uart_read()
 *   shall return 0 without reading a byte.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_UART_HV_UART_READ_03}
 *
 * @llr
 * - @llrid{LLRQ_UART_HV_UART_READ_01}: If @p port_of() returns a port for
 *   @p port, @p hv_uart_rx_ready() returns true for @p port and @p pl011 of the
 *   port is true, @p hv_uart_read() shall return the low 8 bits of the 32-bit
 *   register (@p reg_read32()) at the base of the port plus @p{PL011_DR}, read
 *   once.
 *   @traced_from{HLRQ_UART_HV_UART_READ_01}
 * - @llrid{LLRQ_UART_HV_UART_READ_02}: If @p port_of() returns a port for
 *   @p port, @p hv_uart_rx_ready() returns true for @p port and @p pl011 of the
 *   port is false, @p hv_uart_read() shall return the 8-bit register
 *   (@p reg_read8()) at the base of the port plus @p{UART_RBR}, read once.
 *   @traced_from{HLRQ_UART_HV_UART_READ_01}
 * - @llrid{LLRQ_UART_HV_UART_READ_03}: If @p port_of() returns NULL for
 *   @p port, or @p hv_uart_rx_ready() returns false for @p port,
 *   @p hv_uart_read() shall return 0, without reading a data register.
 *   @traced_from{HLRQ_UART_HV_UART_READ_02}
 *
 * @design
 * 1. Call @p port_of() with the argument @p port, and store the result in @p p.
 *    @llrref{LLRQ_UART_HV_UART_READ_01}, @llrref{LLRQ_UART_HV_UART_READ_02},
 *    @llrref{LLRQ_UART_HV_UART_READ_03}
 * 2. Set @p byte to @p{0U}. @llrref{LLRQ_UART_HV_UART_READ_03}
 * 3. If @p p is not NULL and @p{hv_uart_rx_ready(port)} is true:
 *    @llrref{LLRQ_UART_HV_UART_READ_01}, @llrref{LLRQ_UART_HV_UART_READ_02},
 *    @llrref{LLRQ_UART_HV_UART_READ_03}
 *    1. If @p{p->pl011} is true: @llrref{LLRQ_UART_HV_UART_READ_01}
 *       1. Set @p byte to @p{(uint8_t) reg_read32(p->base + PL011_DR)}.
 *    2. Otherwise: @llrref{LLRQ_UART_HV_UART_READ_02}
 *       1. Call @p reg_read8() with the argument @p{p->base + UART_RBR}, and
 *          store the result in @p byte.
 * 4. Return @p byte. @llrref{LLRQ_UART_HV_UART_READ_01},
 *    @llrref{LLRQ_UART_HV_UART_READ_02}, @llrref{LLRQ_UART_HV_UART_READ_03}
 *
 * @calls
 * - port_of()
 * - hv_uart_rx_ready()
 * - reg_read32()
 * - reg_read8()
 */
uint8_t hv_uart_read(uint16_t port)
{
    const host_port_t *p = port_of(port);
    uint8_t byte = 0U;

    if ((p != NULL) && hv_uart_rx_ready(port)) {
        if (p->pl011) {
            byte = (uint8_t) reg_read32(p->base + PL011_DR);
        } else {
            byte = reg_read8(p->base + UART_RBR);
        }
    }
    return byte;
}

/**
 * @funcname hv_uart_tx_empty
 *
 * @description
 * Tells whether everything written to a host port has been sent.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @endtable
 *
 * @return true if the port is empty (true without a port).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, const host_port_t *, The port, or NULL}
 * @row{empty, bool, Whether everything was sent}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UART_HV_UART_TX_EMPTY_01}: If the serial port of the host with
 *   the number @p port does not exist, or has sent everything written to it,
 *   @p hv_uart_tx_empty() shall return true.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_UART_HV_UART_TX_EMPTY_01, LLRQ_UART_HV_UART_TX_EMPTY_02,
 *     LLRQ_UART_HV_UART_TX_EMPTY_03}
 * - @hlrid{HLRQ_UART_HV_UART_TX_EMPTY_02}: If the serial port of the host with
 *   the number @p port exists and has bytes that it has not sent yet,
 *   @p hv_uart_tx_empty() shall return false.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_UART_HV_UART_TX_EMPTY_02, LLRQ_UART_HV_UART_TX_EMPTY_03}
 *
 * @llr
 * - @llrid{LLRQ_UART_HV_UART_TX_EMPTY_01}: If @p port_of() returns NULL for
 *   @p port, @p hv_uart_tx_empty() shall return true.
 *   @traced_from{HLRQ_UART_HV_UART_TX_EMPTY_01}
 * - @llrid{LLRQ_UART_HV_UART_TX_EMPTY_02}: If @p port_of() returns a port whose
 *   @p pl011 is true, @p hv_uart_tx_empty() shall return true if
 *   @p{PL011_FR_TXFE} is set in the 32-bit register (@p reg_read32()) at the
 *   base of the port plus @p{PL011_FR}, and false if it is not.
 *   @traced_from{HLRQ_UART_HV_UART_TX_EMPTY_01, HLRQ_UART_HV_UART_TX_EMPTY_02}
 * - @llrid{LLRQ_UART_HV_UART_TX_EMPTY_03}: If @p port_of() returns a port whose
 *   @p pl011 is false, @p hv_uart_tx_empty() shall return true if
 *   @p{UART_LSR_TEMT} is set in the 8-bit register (@p reg_read8()) at the base
 *   of the port plus @p{UART_LSR}, and false if it is not.
 *   @traced_from{HLRQ_UART_HV_UART_TX_EMPTY_01, HLRQ_UART_HV_UART_TX_EMPTY_02}
 *
 * @design
 * 1. Call @p port_of() with the argument @p port, and store the result in @p p.
 *    @llrref{LLRQ_UART_HV_UART_TX_EMPTY_01},
 *    @llrref{LLRQ_UART_HV_UART_TX_EMPTY_02},
 *    @llrref{LLRQ_UART_HV_UART_TX_EMPTY_03}
 * 2. Set @p empty to @p true. @llrref{LLRQ_UART_HV_UART_TX_EMPTY_01}
 * 3. If @p p is NULL: @llrref{LLRQ_UART_HV_UART_TX_EMPTY_01}
 * 4. Otherwise, if @p{p->pl011} is true: @llrref{LLRQ_UART_HV_UART_TX_EMPTY_02}
 *    1. Set @p empty to
 *       @p{(reg_read32(p->base + PL011_FR) & PL011_FR_TXFE) != 0U}.
 * 5. Otherwise: @llrref{LLRQ_UART_HV_UART_TX_EMPTY_03}
 *    1. Set @p empty to
 *       @p{(reg_read8(p->base + UART_LSR) & UART_LSR_TEMT) != 0U}.
 * 6. Return @p empty. @llrref{LLRQ_UART_HV_UART_TX_EMPTY_01},
 *    @llrref{LLRQ_UART_HV_UART_TX_EMPTY_02},
 *    @llrref{LLRQ_UART_HV_UART_TX_EMPTY_03}
 *
 * @calls
 * - port_of()
 * - reg_read32()
 * - reg_read8()
 */
bool hv_uart_tx_empty(uint16_t port)
{
    const host_port_t *p = port_of(port);
    bool empty = true;

    if (p == NULL) {
        // Nothing to send.
    } else if (p->pl011) {
        empty = (reg_read32(p->base + PL011_FR) & PL011_FR_TXFE) != 0U;
    } else {
        empty = (reg_read8(p->base + UART_LSR) & UART_LSR_TEMT) != 0U;
    }
    return empty;
}
