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
 * arch/x86_64/; the VM's devices and I/O permission map are in the arch
 * part of its structure. Doxygen headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * hv_action_e (was hv_action_t); the macros, types and external declarations
 * are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/ioport.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps); memset() of the library
 * shared with the kernel replaces hv_memset().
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
 * Modified by Kirill Brazhnikov, 2026-12-12: the ports 0x70 and 0x71 of the
 * real-time clock go to the virtual real-time clock of the VM (vrtc.c).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 */

/**
 * @file
 * I/O ports of the guests. Every port access exits, except to a guest
 * serial port forwarded to the host port at the same address, which the
 * guest uses directly. The guest sees the virtual 8259A PIC pair
 * (0x20-0x21, 0xA0-0xA1, vpic.c), the virtual 8254 PIT and port B
 * (0x40-0x43, 0x61, vpit.c), COM1 (0x3F8, forwarded to the VM's console
 * port), COM2 (0x2F8, forwarded to the VM's GDB port, if any), the keyboard
 * controller (0x60, 0x64: writing 0xFE resets) and the reset control
 * (0xCF9: bit 2 resets). Other ports read as all ones and ignore writes
 * (the first access to each one is reported), except the POST/delay ports
 * and the PCI configuration ports (no PCI devices), which are silent.
 */

#include <arch/internal.h>
#include <dev/mc146818.h>

/**
 * @funcname iopm_allow
 *
 * @description
 * Lets the guest access a range of ports directly: clears their bits in the
 * I/O permission map.
 *
 * @params
 * @table
 * @row{iopm, uint8_t *, [in,out] The I/O permission map.}
 * @row{first, uint16_t, [in] The first port.}
 * @row{count, uint32_t, [in] The number of ports.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port, uint32_t, The port whose bit is cleared}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_IOPORT_IOPM_ALLOW_01}: @p iopm_allow() shall let a guest access
 *   a range of ports directly.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_IOPORT_IOPM_ALLOW_01}
 *
 * @llr
 * - @llrid{LLRQ_IOPORT_IOPM_ALLOW_01}: For each of the @p count ports from
 *   @p first, @p iopm_allow() shall clear bit @p{port % 8} of the byte
 *   @p{port / 8} of @p iopm, and change no other bit.
 *   @traced_from{HLRQ_IOPORT_IOPM_ALLOW_01}
 *
 * @design
 * 1. Set @p port to @p first; then while @p port is less than
 *    @p{((uint32_t) first + count)}, repeat (after each pass: increment
 *    @p port): @llrref{LLRQ_IOPORT_IOPM_ALLOW_01}
 *    1. Keep only the bits @p{(uint8_t) ~(1U << (port % 8U))} of
 *       @p{iopm[port / 8U]}.
 *
 * @calls
 * None.
 */
static void iopm_allow(uint8_t *iopm, uint16_t first, uint32_t count)
{
    for (uint32_t port = first; port < ((uint32_t) first + count); port++) {
        iopm[port / 8U] &= (uint8_t) ~(1U << (port % 8U));
    }
}

/**
 * @funcname io_init_iopm
 *
 * @description
 * Builds the I/O permission map of a VM: every port access exits, except to
 * a serial port forwarded to the host port at the same address (COM1 as the
 * console, COM2 as the GDB port).
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in] The VM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_IOPORT_IO_INIT_IOPM_01}: @p io_init_iopm() shall make every
 *   port access of a guest exit to the hypervisor, except to its console and
 *   GDB ports when they are the same ports of the host (COM1 and COM2).
 *   @traced_from{SRQ_HV_DEV_001, SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_IOPORT_IO_INIT_IOPM_01, LLRQ_IOPORT_IO_INIT_IOPM_02,
 *     LLRQ_IOPORT_IO_INIT_IOPM_03}
 *
 * @llr
 * - @llrid{LLRQ_IOPORT_IO_INIT_IOPM_01}: @p io_init_iopm() shall set the
 *   @p{SVM_IOPM_SIZE} bytes of @p{vm->arch.iopm} to @p{0xFF} with @p memset(),
 *   before it allows a port.
 *   @traced_from{HLRQ_IOPORT_IO_INIT_IOPM_01}
 * - @llrid{LLRQ_IOPORT_IO_INIT_IOPM_02}: If and only if the console port of the
 *   VM's configuration is @p{HV_PORT_COM1}, @p io_init_iopm() shall call
 *   @p iopm_allow() once with @p{vm->arch.iopm}, @p{HV_PORT_COM1} and
 *   @p{UART_PORTS}.
 *   @traced_from{HLRQ_IOPORT_IO_INIT_IOPM_01}
 * - @llrid{LLRQ_IOPORT_IO_INIT_IOPM_03}: If and only if the GDB port of the
 *   VM's configuration is @p{HV_PORT_COM2}, @p io_init_iopm() shall call
 *   @p iopm_allow() once with @p{vm->arch.iopm}, @p{HV_PORT_COM2} and
 *   @p{UART_PORTS}.
 *   @traced_from{HLRQ_IOPORT_IO_INIT_IOPM_01}
 *
 * @design
 * 1. Call @p memset() with the arguments @p{vm->arch.iopm}, @p{0xFF} and
 *    @p{SVM_IOPM_SIZE}. @llrref{LLRQ_IOPORT_IO_INIT_IOPM_01}
 * 2. If @p{vm->config->console_port} is equal to @p{HV_PORT_COM1}:
 *    @llrref{LLRQ_IOPORT_IO_INIT_IOPM_02}
 *    1. Call @p iopm_allow() with the arguments @p{vm->arch.iopm},
 *       @p{HV_PORT_COM1} and @p{UART_PORTS}.
 * 3. If @p{vm->config->gdb_port} is equal to @p{HV_PORT_COM2}:
 *    @llrref{LLRQ_IOPORT_IO_INIT_IOPM_03}
 *    1. Call @p iopm_allow() with the arguments @p{vm->arch.iopm},
 *       @p{HV_PORT_COM2} and @p{UART_PORTS}.
 *
 * @calls
 * - memset()
 * - iopm_allow()
 */
void io_init_iopm(hv_vm_t *vm)
{
    // A set bit makes the access to that port exit.
    (void) memset(vm->arch.iopm, 0xFF, SVM_IOPM_SIZE);
    if (vm->config->console_port == HV_PORT_COM1) {
        iopm_allow(vm->arch.iopm, HV_PORT_COM1, UART_PORTS);
    }
    if (vm->config->gdb_port == HV_PORT_COM2) {
        iopm_allow(vm->arch.iopm, HV_PORT_COM2, UART_PORTS);
    }
}

/**
 * @funcname in_range
 *
 * @description
 * Tells whether a port is in a range of ports.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port.}
 * @row{first, uint16_t, [in] The first port of the range.}
 * @row{count, uint32_t, [in] The number of ports of the range.}
 * @endtable
 *
 * @return true if port is one of the count ports from first.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_IOPORT_IN_RANGE_01}: If @p port is one of the @p count ports
 *   from @p first, @p in_range() shall return true.
 *   @traced_from{SRQ_HV_DEV_001}
 *   @traces_to{LLRQ_IOPORT_IN_RANGE_01}
 * - @hlrid{HLRQ_IOPORT_IN_RANGE_02}: If @p port is not one of the @p count
 *   ports from @p first, @p in_range() shall return false.
 *   @traced_from{SRQ_HV_DEV_001}
 *   @traces_to{LLRQ_IOPORT_IN_RANGE_02}
 *
 * @llr
 * - @llrid{LLRQ_IOPORT_IN_RANGE_01}: If @p port is not less than @p first and
 *   is less than @p first plus @p count, @p in_range() shall return true.
 *   @traced_from{HLRQ_IOPORT_IN_RANGE_01}
 * - @llrid{LLRQ_IOPORT_IN_RANGE_02}: If @p port is less than @p first, or is
 *   not less than @p first plus @p count, @p in_range() shall return false.
 *   @traced_from{HLRQ_IOPORT_IN_RANGE_02}
 *
 * @design
 * 1. Return
 *    @p{(port >= first) && ((uint32_t) port < ((uint32_t) first + count))}.
 *    @llrref{LLRQ_IOPORT_IN_RANGE_01}, @llrref{LLRQ_IOPORT_IN_RANGE_02}
 *
 * @calls
 * None.
 */
static bool in_range(uint16_t port, uint16_t first, uint32_t count)
{
    return (port >= first) && ((uint32_t) port < ((uint32_t) first + count));
}

/**
 * @funcname all_ones
 *
 * @description
 * Returns the value read from an absent port: all ones, of the access size.
 *
 * @params
 * @table
 * @row{size, uint32_t, [in] The access size: 1, 2 or 4 bytes.}
 * @endtable
 *
 * @return 0xFF, 0xFFFF or 0xFFFFFFFF.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint32_t, The value of all ones}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_IOPORT_ALL_ONES_01}: If the size of a read from an absent port
 *   is 1 byte, @p all_ones() shall return @p{0xFF}.
 *   @traced_from{SRQ_HV_DEV_006}
 *   @traces_to{LLRQ_IOPORT_ALL_ONES_01}
 * - @hlrid{HLRQ_IOPORT_ALL_ONES_02}: If the size of a read from an absent port
 *   is 2 bytes, @p all_ones() shall return @p{0xFFFF}.
 *   @traced_from{SRQ_HV_DEV_006}
 *   @traces_to{LLRQ_IOPORT_ALL_ONES_02}
 * - @hlrid{HLRQ_IOPORT_ALL_ONES_03}: If the size of a read from an absent port
 *   is neither 1 nor 2 bytes, @p all_ones() shall return @p{0xFFFFFFFF}.
 *   @traced_from{SRQ_HV_DEV_006}
 *   @traces_to{LLRQ_IOPORT_ALL_ONES_03}
 *
 * @llr
 * - @llrid{LLRQ_IOPORT_ALL_ONES_01}: If @p size is 1, @p all_ones() shall
 *   return @p{0xFF}.
 *   @traced_from{HLRQ_IOPORT_ALL_ONES_01}
 * - @llrid{LLRQ_IOPORT_ALL_ONES_02}: If @p size is 2, @p all_ones() shall
 *   return @p{0xFFFF}.
 *   @traced_from{HLRQ_IOPORT_ALL_ONES_02}
 * - @llrid{LLRQ_IOPORT_ALL_ONES_03}: If @p size is neither 1 nor 2,
 *   @p all_ones() shall return @p{0xFFFFFFFF}.
 *   @traced_from{HLRQ_IOPORT_ALL_ONES_03}
 *
 * @design
 * 1. If @p size is equal to @p{1U}: @llrref{LLRQ_IOPORT_ALL_ONES_01}
 *    1. Set @p value to @p{0xFFU}.
 * 2. Otherwise, if @p size is equal to @p{2U}: @llrref{LLRQ_IOPORT_ALL_ONES_02}
 *    1. Set @p value to @p{0xFFFFU}.
 * 3. Otherwise: @llrref{LLRQ_IOPORT_ALL_ONES_03}
 *    1. Set @p value to @p{0xFFFFFFFFU}.
 * 4. Return @p value. @llrref{LLRQ_IOPORT_ALL_ONES_01},
 *    @llrref{LLRQ_IOPORT_ALL_ONES_02}, @llrref{LLRQ_IOPORT_ALL_ONES_03}
 *
 * @calls
 * None.
 */
static uint32_t all_ones(uint32_t size)
{
    uint32_t value;

    if (size == 1U) {
        value = 0xFFU;
    } else if (size == 2U) {
        value = 0xFFFFU;
    } else {
        value = 0xFFFFFFFFU;
    }
    return value;
}

/**
 * @funcname serial_access
 *
 * @description
 * Performs a guest access to a serial port that is forwarded to a host
 * port, or absent if the VM has no host port for it.
 *
 * @params
 * @table
 * @row{host_base, uint16_t, [in] The host serial port, or HV_PORT_NONE.}
 * @row{offset, uint16_t, [in] The register offset in the serial port, 0-7.}
 * @row{size, uint32_t, [in] The access size in bytes.}
 * @row{is_in, bool, [in] true for a read.}
 * @row{value, uint32_t *, [in,out] The value written, or where the value read
 *   is stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_IOPORT_SERIAL_ACCESS_01}: @p serial_access() shall repeat a
 *   guest access to a serial port on the host port that the configuration gives
 *   it, and make it absent if there is none.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_IOPORT_SERIAL_ACCESS_01, LLRQ_IOPORT_SERIAL_ACCESS_02,
 *     LLRQ_IOPORT_SERIAL_ACCESS_03}
 *
 * @llr
 * - @llrid{LLRQ_IOPORT_SERIAL_ACCESS_01}: If @p host_base is not
 *   @p{HV_PORT_NONE}, @p serial_access() shall call @p vuart_access() once with
 *   @p host_base, @p offset, @p size, @p is_in and @p value.
 *   @traced_from{HLRQ_IOPORT_SERIAL_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_SERIAL_ACCESS_02}: If @p host_base is @p{HV_PORT_NONE}
 *   and @p is_in is true, @p serial_access() shall store the result of
 *   @p all_ones() for @p size at @p value, without calling @p vuart_access().
 *   @traced_from{HLRQ_IOPORT_SERIAL_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_SERIAL_ACCESS_03}: If @p host_base is @p{HV_PORT_NONE}
 *   and @p is_in is false, @p serial_access() shall leave the value at @p value
 *   as it is, without calling @p vuart_access().
 *   @traced_from{HLRQ_IOPORT_SERIAL_ACCESS_01}
 *
 * @design
 * 1. If @p host_base is not equal to @p{HV_PORT_NONE}:
 *    @llrref{LLRQ_IOPORT_SERIAL_ACCESS_01}
 *    1. Call @p vuart_access() with the arguments @p host_base, @p offset,
 *       @p size, @p is_in and @p value.
 * 2. Otherwise, if @p is_in is true: @llrref{LLRQ_IOPORT_SERIAL_ACCESS_02},
 *    @llrref{LLRQ_IOPORT_SERIAL_ACCESS_03}
 *    1. Call @p all_ones() with the argument @p size, and store the result in
 *       @p{*value}.
 *
 * @calls
 * - vuart_access()
 * - all_ones()
 */
static void serial_access(uint16_t host_base, uint16_t offset, uint32_t size,
                          bool is_in, uint32_t *value)
{
    if (host_base != HV_PORT_NONE) {
        vuart_access(host_base, offset, size, is_in, value);
    } else if (is_in) {
        *value = all_ones(size);
    } else {
        // Writes to an absent port are dropped.
    }
}

/**
 * @funcname report_port
 *
 * @description
 * Reports the first access of a VM to an unhandled port (later accesses to
 * the same port are silent).
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in,out] The VM.}
 * @row{port, uint16_t, [in] The port.}
 * @row{is_in, bool, [in] true for a read.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{byte, uint32_t, The byte of the port's bit in io_logged}
 * @row{bit, uint8_t, The port's bit in that byte}
 * @row{access, const char *, "read" or "write"}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_IOPORT_REPORT_PORT_01}: @p report_port() shall report the first
 *   access of a VM to a port that it does not have.
 *   @traced_from{SRQ_HV_DEV_006, SRQ_HV_CON_003}
 *   @traces_to{LLRQ_IOPORT_REPORT_PORT_01, LLRQ_IOPORT_REPORT_PORT_02,
 *     LLRQ_IOPORT_REPORT_PORT_03}
 *
 * @llr
 * - @llrid{LLRQ_IOPORT_REPORT_PORT_01}: If bit @p{port % 8} of the byte
 *   @p{port / 8} of @p{vm->arch.io_logged} is 0 and @p is_in is true,
 *   @p report_port() shall set that bit and call @p hv_printf() once with
 *   @p{"[hv] %%s: %%s of I/O port 0x%%x ignored\n"}, the name of the VM,
 *   @p{"read"} and @p port.
 *   @traced_from{HLRQ_IOPORT_REPORT_PORT_01}
 * - @llrid{LLRQ_IOPORT_REPORT_PORT_02}: If that bit is 0 and @p is_in is false,
 *   @p report_port() shall set the bit and call @p hv_printf() once with
 *   @p{"[hv] %%s: %%s of I/O port 0x%%x ignored\n"}, the name of the VM,
 *   @p{"write"} and @p port.
 *   @traced_from{HLRQ_IOPORT_REPORT_PORT_01}
 * - @llrid{LLRQ_IOPORT_REPORT_PORT_03}: If bit @p{port % 8} of the byte
 *   @p{port / 8} of @p{vm->arch.io_logged} is 1, @p report_port() shall leave
 *   @p{vm->arch.io_logged} as it is and not call @p hv_printf().
 *   @traced_from{HLRQ_IOPORT_REPORT_PORT_01}
 *
 * @design
 * 1. Set @p byte to @p{(uint32_t) port / 8U}.
 *    @llrref{LLRQ_IOPORT_REPORT_PORT_01}, @llrref{LLRQ_IOPORT_REPORT_PORT_02},
 *    @llrref{LLRQ_IOPORT_REPORT_PORT_03}
 * 2. Set @p bit to @p{(uint8_t) (1U << ((uint32_t) port % 8U))}.
 *    @llrref{LLRQ_IOPORT_REPORT_PORT_01}, @llrref{LLRQ_IOPORT_REPORT_PORT_02},
 *    @llrref{LLRQ_IOPORT_REPORT_PORT_03}
 * 3. If @p{(vm->arch.io_logged[byte] & bit)} is equal to @p{0U}:
 *    @llrref{LLRQ_IOPORT_REPORT_PORT_01}, @llrref{LLRQ_IOPORT_REPORT_PORT_02},
 *    @llrref{LLRQ_IOPORT_REPORT_PORT_03}
 *    1. If @p is_in is true: @llrref{LLRQ_IOPORT_REPORT_PORT_01}
 *       1. Set @p access to @p{"read"}.
 *    2. Otherwise: @llrref{LLRQ_IOPORT_REPORT_PORT_02}
 *       1. Set @p access to @p{"write"}.
 *    3. Set the bits @p bit in @p{vm->arch.io_logged[byte]}.
 *    4. Call @p hv_printf() with the arguments @p{"[hv] %%s: %%s of I/O port
 *       0x%%x ignored\n"}, @p{vm->config->name}, @p access and @p{(uint32_t)
 *       port}.
 *
 * @calls
 * - hv_printf()
 */
static void report_port(hv_vm_t *vm, uint16_t port, bool is_in)
{
    // One bit per port in io_logged.
    uint32_t byte = (uint32_t) port / 8U;
    uint8_t bit = (uint8_t) (1U << ((uint32_t) port % 8U));

    if ((vm->arch.io_logged[byte] & bit) == 0U) {
        const char *access;

        if (is_in) {
            access = "read";
        } else {
            access = "write";
        }
        vm->arch.io_logged[byte] |= bit;
        hv_printf("[hv] %s: %s of I/O port 0x%x ignored\n",
                  vm->config->name, access, (uint32_t) port);
    }
}

/**
 * @funcname other_port
 *
 * @description
 * Handles an access of a VM to a port that is not an emulated device: the
 * keyboard controller and the reset control (which reset the VM), the
 * silent ports, and the others (reported once).
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in,out] The VM.}
 * @row{port, uint16_t, [in] The port.}
 * @row{size, uint32_t, [in] The access size in bytes.}
 * @row{is_in, bool, [in] true for a read.}
 * @row{value, uint32_t *, [out] The value written, or where the value read is
 *   stored.}
 * @endtable
 *
 * @return HV_RESET if the guest asked for a reset, HV_CONTINUE otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{action, hv_action_e, What the vCPU does next}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_IOPORT_OTHER_PORT_01}: @p other_port() shall handle an access
 *   to a port that is not an emulated device: all ones and no effect, the
 *   silent ports not reported and the others reported once.
 *   @traced_from{SRQ_HV_DEV_006}
 *   @traces_to{LLRQ_IOPORT_OTHER_PORT_01, LLRQ_IOPORT_OTHER_PORT_02,
 *     LLRQ_IOPORT_OTHER_PORT_03, LLRQ_IOPORT_OTHER_PORT_07,
 *     LLRQ_IOPORT_OTHER_PORT_08}
 * - @hlrid{HLRQ_IOPORT_OTHER_PORT_02}: If the guest writes @p{0xFE} to port
 *   @p{0x64} or a CPU reset to port @p{0xCF9}, @p other_port() shall return
 *   @p{HV_RESET}, so that the VM is reset.
 *   @traced_from{SRQ_HV_VM_007}
 *   @traces_to{LLRQ_IOPORT_OTHER_PORT_04, LLRQ_IOPORT_OTHER_PORT_05}
 * - @hlrid{HLRQ_IOPORT_OTHER_PORT_03}: If the access is a read, or a write that
 *   asks for no reset, @p other_port() shall return @p{HV_CONTINUE}.
 *   @traced_from{SRQ_HV_DEV_006}
 *   @traces_to{LLRQ_IOPORT_OTHER_PORT_06}
 *
 * @llr
 * - @llrid{LLRQ_IOPORT_OTHER_PORT_01}: If @p is_in is true and @p port is
 *   @p{PORT_KBD_STATUS}, @p{PORT_KBD_DATA} or @p{PORT_RESET_CONTROL},
 *   @p other_port() shall store 0 at @p value.
 *   @traced_from{HLRQ_IOPORT_OTHER_PORT_01}
 * - @llrid{LLRQ_IOPORT_OTHER_PORT_02}: If @p is_in is true and @p port is none
 *   of @p{PORT_KBD_STATUS}, @p{PORT_KBD_DATA} and @p{PORT_RESET_CONTROL},
 *   @p other_port() shall store the result of @p all_ones() for @p size at
 *   @p value.
 *   @traced_from{HLRQ_IOPORT_OTHER_PORT_01}
 * - @llrid{LLRQ_IOPORT_OTHER_PORT_03}: If @p is_in is false, @p other_port()
 *   shall leave the value at @p value as it is.
 *   @traced_from{HLRQ_IOPORT_OTHER_PORT_01}
 * - @llrid{LLRQ_IOPORT_OTHER_PORT_04}: If @p is_in is false, @p port is
 *   @p{PORT_KBD_STATUS} and the low 8 bits of the value at @p value are
 *   @p{KBD_CMD_RESET}, @p other_port() shall return @p{HV_RESET}.
 *   @traced_from{HLRQ_IOPORT_OTHER_PORT_02}
 * - @llrid{LLRQ_IOPORT_OTHER_PORT_05}: If @p is_in is false, @p port is
 *   @p{PORT_RESET_CONTROL} and a bit of @p{RESET_CONTROL_CPU} is set in the
 *   value at @p value, @p other_port() shall return @p{HV_RESET}.
 *   @traced_from{HLRQ_IOPORT_OTHER_PORT_02}
 * - @llrid{LLRQ_IOPORT_OTHER_PORT_06}: If @p is_in is true, or @p port is
 *   @p{PORT_KBD_STATUS} and the low 8 bits of the value at @p value are not
 *   @p{KBD_CMD_RESET}, or @p port is @p{PORT_RESET_CONTROL} and no bit of
 *   @p{RESET_CONTROL_CPU} is set in the value at @p value, or @p port is
 *   neither @p{PORT_KBD_STATUS} nor @p{PORT_RESET_CONTROL}, @p other_port()
 *   shall return @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_IOPORT_OTHER_PORT_03}
 * - @llrid{LLRQ_IOPORT_OTHER_PORT_07}: If @p port is @p{PORT_KBD_STATUS},
 *   @p{PORT_KBD_DATA}, @p{PORT_RESET_CONTROL}, @p{PORT_POST}, @p{PORT_DELAY} or
 *   a port from @p{PORT_PCI_FIRST} to @p{PORT_PCI_LAST} (@p in_range()),
 *   @p other_port() shall not call @p report_port().
 *   @traced_from{HLRQ_IOPORT_OTHER_PORT_01}
 * - @llrid{LLRQ_IOPORT_OTHER_PORT_08}: If @p port is none of
 *   @p{PORT_KBD_STATUS}, @p{PORT_KBD_DATA}, @p{PORT_RESET_CONTROL},
 *   @p{PORT_POST}, @p{PORT_DELAY} and the ports from @p{PORT_PCI_FIRST} to
 *   @p{PORT_PCI_LAST}, @p other_port() shall call @p report_port() once with
 *   @p vm, @p port and @p is_in.
 *   @traced_from{HLRQ_IOPORT_OTHER_PORT_01}
 *
 * @design
 * 1. Set @p action to @p{HV_CONTINUE}. @llrref{LLRQ_IOPORT_OTHER_PORT_06}
 * 2. If @p is_in is true: @llrref{LLRQ_IOPORT_OTHER_PORT_01},
 *    @llrref{LLRQ_IOPORT_OTHER_PORT_02}, @llrref{LLRQ_IOPORT_OTHER_PORT_03}
 *    1. Call @p all_ones() with the argument @p size, and store the result in
 *       @p{*value}. @llrref{LLRQ_IOPORT_OTHER_PORT_02}
 * 3. If @p port is equal to @p{PORT_KBD_STATUS} or @p port is equal to
 *    @p{PORT_KBD_DATA}: @llrref{LLRQ_IOPORT_OTHER_PORT_01},
 *    @llrref{LLRQ_IOPORT_OTHER_PORT_04}, @llrref{LLRQ_IOPORT_OTHER_PORT_06},
 *    @llrref{LLRQ_IOPORT_OTHER_PORT_07}
 *    1. If @p is_in is true: @llrref{LLRQ_IOPORT_OTHER_PORT_01}
 *       1. Set @p{*value} to @p{0U}.
 *    2. Otherwise, if @p port is equal to @p{PORT_KBD_STATUS} and
 *       @p{(*value & 0xFFU)} is equal to @p{KBD_CMD_RESET}:
 *       @llrref{LLRQ_IOPORT_OTHER_PORT_04}, @llrref{LLRQ_IOPORT_OTHER_PORT_06}
 *       1. Set @p action to @p{HV_RESET}.
 * 4. Otherwise, if @p port is equal to @p{PORT_RESET_CONTROL}:
 *    @llrref{LLRQ_IOPORT_OTHER_PORT_01}, @llrref{LLRQ_IOPORT_OTHER_PORT_05},
 *    @llrref{LLRQ_IOPORT_OTHER_PORT_06}, @llrref{LLRQ_IOPORT_OTHER_PORT_07}
 *    1. If @p is_in is true: @llrref{LLRQ_IOPORT_OTHER_PORT_01}
 *       1. Set @p{*value} to @p{0U}.
 *    2. Otherwise, if @p{(*value & RESET_CONTROL_CPU)} is not equal to @p{0U}:
 *       @llrref{LLRQ_IOPORT_OTHER_PORT_05}, @llrref{LLRQ_IOPORT_OTHER_PORT_06}
 *       1. Set @p action to @p{HV_RESET}.
 * 5. Otherwise, if @p port is equal to @p{PORT_POST} or @p port is equal to
 *    @p{PORT_DELAY} or
 *    @p{in_range(port, PORT_PCI_FIRST, (PORT_PCI_LAST - PORT_PCI_FIRST) + 1U)}
 *    is true: @llrref{LLRQ_IOPORT_OTHER_PORT_07}
 * 6. Otherwise: @llrref{LLRQ_IOPORT_OTHER_PORT_08}
 *    1. Call @p report_port() with the arguments @p vm, @p port and @p is_in.
 * 7. Return @p action. @llrref{LLRQ_IOPORT_OTHER_PORT_04},
 *    @llrref{LLRQ_IOPORT_OTHER_PORT_05}, @llrref{LLRQ_IOPORT_OTHER_PORT_06}
 *
 * @calls
 * - all_ones()
 * - in_range()
 * - report_port()
 */
static hv_action_e other_port(hv_vm_t *vm, uint16_t port,
                              uint32_t size, bool is_in, uint32_t *value)
{
    hv_action_e action = HV_CONTINUE;

    // By default a read gets all ones, as from a bus without a device.
    if (is_in) {
        *value = all_ones(size);
    }
    // Writing 0xFE to the keyboard controller is the classic CPU reset.
    if ((port == PORT_KBD_STATUS) || (port == PORT_KBD_DATA)) {
        if (is_in) {
            *value = 0U;    // No data, input buffer empty
        } else if ((port == PORT_KBD_STATUS)
                   && ((*value & 0xFFU) == KBD_CMD_RESET)) {
            action = HV_RESET;
        } else {
            // Other keyboard controller commands are ignored.
        }
    } else if (port == PORT_RESET_CONTROL) {
        if (is_in) {
            *value = 0U;
        } else if ((*value & RESET_CONTROL_CPU) != 0U) {
            action = HV_RESET;
        } else {
            // Reset not requested.
        }
    } else if ((port == PORT_POST) || (port == PORT_DELAY)
               || in_range(port, PORT_PCI_FIRST,
                           (PORT_PCI_LAST - PORT_PCI_FIRST) + 1U)) {
        // Silent.
    } else {
        report_port(vm, port, is_in);
    }
    return action;
}

/**
 * @funcname io_access
 *
 * @description
 * Performs an I/O access of a VM after an IOIO exit, dispatching it to the
 * emulated device of the port.
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in,out] The VM.}
 * @row{port, uint16_t, [in] The port.}
 * @row{size, uint32_t, [in] The access size in bytes.}
 * @row{is_in, bool, [in] true for a read.}
 * @row{value, uint32_t *, [in,out] The value written, or where the value read
 *   is stored.}
 * @endtable
 *
 * @return What the vCPU does next: HV_CONTINUE or HV_RESET.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{action, hv_action_e, What the vCPU does next}
 * @row{byte, uint8_t, The low byte of the value (the emulated devices are
 *   8-bit)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_IOPORT_IO_ACCESS_01}: If the port is a port of an emulated
 *   device (the console and GDB ports, the 8259A pair, the 8254 timer, port B,
 *   the real-time clock), @p io_access() shall perform the access of the guest
 *   with the device and return @p{HV_CONTINUE}.
 *   @traced_from{SRQ_HV_DEV_001, SRQ_HV_DEV_006, SRQ_HV_TMR_008}
 *   @traces_to{LLRQ_IOPORT_IO_ACCESS_01, LLRQ_IOPORT_IO_ACCESS_02,
 *     LLRQ_IOPORT_IO_ACCESS_03, LLRQ_IOPORT_IO_ACCESS_04,
 *     LLRQ_IOPORT_IO_ACCESS_05, LLRQ_IOPORT_IO_ACCESS_06,
 *     LLRQ_IOPORT_IO_ACCESS_07, LLRQ_IOPORT_IO_ACCESS_08,
 *     LLRQ_IOPORT_IO_ACCESS_09, LLRQ_IOPORT_IO_ACCESS_11,
 *     LLRQ_IOPORT_IO_ACCESS_12}
 * - @hlrid{HLRQ_IOPORT_IO_ACCESS_02}: If the port is not a port of an emulated
 *   device and the access asks for a reset of the VM, @p io_access() shall
 *   return @p{HV_RESET}.
 *   @traced_from{SRQ_HV_DEV_006, SRQ_HV_VM_007}
 *   @traces_to{LLRQ_IOPORT_IO_ACCESS_10}
 * - @hlrid{HLRQ_IOPORT_IO_ACCESS_03}: If the port is not a port of an emulated
 *   device and the access asks for no reset, @p io_access() shall handle it as
 *   an access to another port and return @p{HV_CONTINUE}.
 *   @traced_from{SRQ_HV_DEV_006}
 *   @traces_to{LLRQ_IOPORT_IO_ACCESS_10}
 *
 * @llr
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_01}: If @p port is one of the @p{UART_PORTS}
 *   ports from @p{HV_PORT_COM1} (@p in_range()), @p io_access() shall call
 *   @p serial_access() once with the console port of the VM's configuration,
 *   @p port minus @p{HV_PORT_COM1}, @p size, @p is_in and @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_02}: If @p port is one of the @p{UART_PORTS}
 *   ports from @p{HV_PORT_COM2}, @p io_access() shall call @p serial_access()
 *   once with the GDB port of the VM's configuration, @p port minus
 *   @p{HV_PORT_COM2}, @p size, @p is_in and @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_03}: If @p port is one of the 2 ports from
 *   @p{PORT_PIC_MASTER} or of the 2 ports from @p{PORT_PIC_SLAVE}, and @p is_in
 *   is true, @p io_access() shall store the result of @p vpic_read() for
 *   @p{vm->arch.pic} and @p port at @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_04}: If @p port is one of the 2 ports from
 *   @p{PORT_PIC_MASTER} or of the 2 ports from @p{PORT_PIC_SLAVE}, and @p is_in
 *   is false, @p io_access() shall call @p vpic_write() once with
 *   @p{vm->arch.pic}, @p port and the low 8 bits of the value at @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_05}: If @p port is a port from
 *   @p{PORT_PIT_FIRST} to @p{PORT_PIT_LAST} and @p is_in is true,
 *   @p io_access() shall store the result of @p vpit_read() for
 *   @p{vm->arch.pit} and @p port at @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_06}: If @p port is a port from
 *   @p{PORT_PIT_FIRST} to @p{PORT_PIT_LAST} and @p is_in is false,
 *   @p io_access() shall call @p vpit_write() once with @p{vm->arch.pit},
 *   @p port and the low 8 bits of the value at @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_07}: If @p port is @p{PORT_PORT_B} and
 *   @p is_in is true, @p io_access() shall store the result of
 *   @p vpit_read_port_b() for @p{vm->arch.pit} at @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_08}: If @p port is @p{PORT_PORT_B} and
 *   @p is_in is false, @p io_access() shall call @p vpit_write_port_b() once
 *   with @p{vm->arch.pit} and the low 8 bits of the value at @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_09}: If @p port is a port of the
 *   @p{UART_PORTS} from @p{HV_PORT_COM1} or from @p{HV_PORT_COM2}, of the 2
 *   from @p{PORT_PIC_MASTER} or from @p{PORT_PIC_SLAVE}, from
 *   @p{PORT_PIT_FIRST} to @p{PORT_PIT_LAST}, @p{PORT_PORT_B},
 *   @p{RTC_PORT_INDEX} or @p{RTC_PORT_DATA}, @p io_access() shall return
 *   @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_10}: If @p port is none of the @p{UART_PORTS}
 *   ports from @p{HV_PORT_COM1} and from @p{HV_PORT_COM2}, the 2 ports from
 *   @p{PORT_PIC_MASTER} and from @p{PORT_PIC_SLAVE}, the ports from
 *   @p{PORT_PIT_FIRST} to @p{PORT_PIT_LAST}, @p{PORT_PORT_B},
 *   @p{RTC_PORT_INDEX} and @p{RTC_PORT_DATA}, @p io_access() shall call
 *   @p other_port() once with @p vm, @p port, @p size, @p is_in and @p value,
 *   and return its result.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_02, HLRQ_IOPORT_IO_ACCESS_03}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_11}: If @p port is @p{RTC_PORT_INDEX} or
 *   @p{RTC_PORT_DATA} and @p is_in is true, @p io_access() shall store the
 *   result of @p vrtc_read() for @p{vm->arch.rtc} and @p port at @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 * - @llrid{LLRQ_IOPORT_IO_ACCESS_12}: If @p port is @p{RTC_PORT_INDEX} or
 *   @p{RTC_PORT_DATA} and @p is_in is false, @p io_access() shall call
 *   @p vrtc_write() once with @p{vm->arch.rtc}, @p port and the low 8 bits of
 *   the value at @p value.
 *   @traced_from{HLRQ_IOPORT_IO_ACCESS_01}
 *
 * @design
 * 1. Set @p action to @p{HV_CONTINUE}. @llrref{LLRQ_IOPORT_IO_ACCESS_09}
 * 2. Set @p byte to @p{(uint8_t) *value}. @llrref{LLRQ_IOPORT_IO_ACCESS_04},
 *    @llrref{LLRQ_IOPORT_IO_ACCESS_06}, @llrref{LLRQ_IOPORT_IO_ACCESS_08},
 *    @llrref{LLRQ_IOPORT_IO_ACCESS_12}
 * 3. If @p{in_range(port, HV_PORT_COM1, UART_PORTS)} is true:
 *    @llrref{LLRQ_IOPORT_IO_ACCESS_01}
 *    1. Call @p serial_access() with the arguments
 *       @p{vm->config->console_port}, @p{(uint16_t) (port - HV_PORT_COM1)},
 *       @p size, @p is_in and @p value.
 * 4. Otherwise, if @p{in_range(port, HV_PORT_COM2, UART_PORTS)} is true:
 *    @llrref{LLRQ_IOPORT_IO_ACCESS_02}
 *    1. Call @p serial_access() with the arguments @p{vm->config->gdb_port},
 *       @p{(uint16_t) (port - HV_PORT_COM2)}, @p size, @p is_in and @p value.
 * 5. Otherwise, if
 *    @p{in_range(port, PORT_PIC_MASTER, 2U) || in_range(port, PORT_PIC_SLAVE,}
 *    @p{2U)} holds: @llrref{LLRQ_IOPORT_IO_ACCESS_03},
 *    @llrref{LLRQ_IOPORT_IO_ACCESS_04}
 *    1. If @p is_in is true: @llrref{LLRQ_IOPORT_IO_ACCESS_03}
 *       1. Call @p vpic_read() with the arguments the address of
 *          @p{vm->arch.pic} and @p port, and store the result in @p{*value}.
 *    2. Otherwise: @llrref{LLRQ_IOPORT_IO_ACCESS_04}
 *       1. Call @p vpic_write() with the arguments the address of
 *          @p{vm->arch.pic}, @p port and @p byte.
 * 6. Otherwise, if
 *    @p{in_range(port, PORT_PIT_FIRST, (PORT_PIT_LAST - PORT_PIT_FIRST) + 1U)}
 *    is true: @llrref{LLRQ_IOPORT_IO_ACCESS_05},
 *    @llrref{LLRQ_IOPORT_IO_ACCESS_06}
 *    1. If @p is_in is true: @llrref{LLRQ_IOPORT_IO_ACCESS_05}
 *       1. Call @p vpit_read() with the arguments the address of
 *          @p{vm->arch.pit} and @p port, and store the result in @p{*value}.
 *    2. Otherwise: @llrref{LLRQ_IOPORT_IO_ACCESS_06}
 *       1. Call @p vpit_write() with the arguments the address of
 *          @p{vm->arch.pit}, @p port and @p byte.
 * 7. Otherwise, if @p port is equal to @p{PORT_PORT_B}:
 *    @llrref{LLRQ_IOPORT_IO_ACCESS_07}, @llrref{LLRQ_IOPORT_IO_ACCESS_08}
 *    1. If @p is_in is true: @llrref{LLRQ_IOPORT_IO_ACCESS_07}
 *       1. Call @p vpit_read_port_b() with the address of @p{vm->arch.pit}, and
 *          store the result in @p{*value}.
 *    2. Otherwise: @llrref{LLRQ_IOPORT_IO_ACCESS_08}
 *       1. Call @p vpit_write_port_b() with the arguments the address of
 *          @p{vm->arch.pit} and @p byte.
 * 8. Otherwise, if @p port is equal to @p{RTC_PORT_INDEX} or @p port is equal
 *    to @p{RTC_PORT_DATA}: @llrref{LLRQ_IOPORT_IO_ACCESS_11},
 *    @llrref{LLRQ_IOPORT_IO_ACCESS_12}
 *    1. If @p is_in is true: @llrref{LLRQ_IOPORT_IO_ACCESS_11}
 *       1. Call @p vrtc_read() with the arguments the address of
 *          @p{vm->arch.rtc} and @p port, and store the result in @p{*value}.
 *    2. Otherwise: @llrref{LLRQ_IOPORT_IO_ACCESS_12}
 *       1. Call @p vrtc_write() with the arguments the address of
 *          @p{vm->arch.rtc}, @p port and @p byte.
 * 9. Otherwise: @llrref{LLRQ_IOPORT_IO_ACCESS_10}
 *    1. Call @p other_port() with the arguments @p vm, @p port, @p size,
 *       @p is_in and @p value, and store the result in @p action.
 * 10. Return @p action. @llrref{LLRQ_IOPORT_IO_ACCESS_09},
 *     @llrref{LLRQ_IOPORT_IO_ACCESS_10}
 *
 * @calls
 * - in_range()
 * - serial_access()
 * - vpic_read()
 * - vpic_write()
 * - vpit_read()
 * - vpit_write()
 * - vpit_read_port_b()
 * - vpit_write_port_b()
 * - vrtc_read()
 * - vrtc_write()
 * - other_port()
 */
hv_action_e io_access(hv_vm_t *vm, uint16_t port, uint32_t size,
                      bool is_in, uint32_t *value)
{
    hv_action_e action = HV_CONTINUE;
    uint8_t byte = (uint8_t) *value;    // The emulated devices are 8-bit

    // The guest's COM1 and COM2 go to the host ports of the VM.
    if (in_range(port, HV_PORT_COM1, UART_PORTS)) {
        serial_access(vm->config->console_port,
                      (uint16_t) (port - HV_PORT_COM1), size, is_in, value);
    } else if (in_range(port, HV_PORT_COM2, UART_PORTS)) {
        serial_access(vm->config->gdb_port,
                      (uint16_t) (port - HV_PORT_COM2), size, is_in, value);
    } else if (in_range(port, PORT_PIC_MASTER, 2U)
               || in_range(port, PORT_PIC_SLAVE, 2U)) {
        if (is_in) {
            *value = vpic_read(&vm->arch.pic, port);
        } else {
            vpic_write(&vm->arch.pic, port, byte);
        }
    } else if (in_range(port, PORT_PIT_FIRST,
                        (PORT_PIT_LAST - PORT_PIT_FIRST) + 1U)) {
        if (is_in) {
            *value = vpit_read(&vm->arch.pit, port);
        } else {
            vpit_write(&vm->arch.pit, port, byte);
        }
    } else if (port == PORT_PORT_B) {
        if (is_in) {
            *value = vpit_read_port_b(&vm->arch.pit);
        } else {
            vpit_write_port_b(&vm->arch.pit, byte);
        }
    } else if ((port == RTC_PORT_INDEX) || (port == RTC_PORT_DATA)) {
        if (is_in) {
            *value = vrtc_read(&vm->arch.rtc, port);
        } else {
            vrtc_write(&vm->arch.rtc, port, byte);
        }
    } else {
        action = other_port(vm, port, size, is_in, value);
    }
    return action;
}
