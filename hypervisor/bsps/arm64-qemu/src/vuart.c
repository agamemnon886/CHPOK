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
 * hypervisor/arch/arm64/vuart.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps); the PL011 registers have
 * their shared names (PL011_DR, PL011_FR and the bits of PL011_FR).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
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
 * The guest's PL011s, when they are not passed through, and its PL031,
 * emulated (each access exits, mmio.c).
 *
 * PL011: the data register goes to and comes from the VM's host port (a
 * 16550 on the PCI bus); the flag register gives the host port's state
 * (transmit FIFO never full: a write waits for room in the host port). The
 * control registers are stored, the interrupt status reads as 0 and the ID
 * registers give a PL011's. A UART without a host port drops what is written
 * and receives nothing.
 *
 * PL031: the data register gives the host RTC's time; the rest reads as 0
 * and ignores writes, except the ID registers.
 */

#include <arch/internal.h>

/**
 * @funcname vuart_reset
 *
 * @description
 * Resets an emulated PL011 of a VM as at power-on; its host port stays.
 *
 * @params
 * @table
 * @row{uart, hv_vuart_t *, [out] The emulated UART.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VUART_VUART_RESET_01}: @p vuart_reset() shall reset an emulated
 *   PL011 of a VM as at power-on, keeping its port of the host.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_VM_004}
 *   @traces_to{LLRQ_VUART_VUART_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_VUART_VUART_RESET_01}: @p vuart_reset() shall set @p cr of the
 *   UART to @p{UART_CR_RESET}, and @p lcr_h, @p ibrd, @p fbrd, @p ifls and
 *   @p imsc to 0.
 *   @traced_from{HLRQ_VUART_VUART_RESET_01}
 *
 * @design
 * 1. Set @p{uart->cr} to @p{UART_CR_RESET}. @llrref{LLRQ_VUART_VUART_RESET_01}
 * 2. Set @p{uart->lcr_h} to @p{0U}. @llrref{LLRQ_VUART_VUART_RESET_01}
 * 3. Set @p{uart->ibrd} to @p{0U}. @llrref{LLRQ_VUART_VUART_RESET_01}
 * 4. Set @p{uart->fbrd} to @p{0U}. @llrref{LLRQ_VUART_VUART_RESET_01}
 * 5. Set @p{uart->ifls} to @p{0U}. @llrref{LLRQ_VUART_VUART_RESET_01}
 * 6. Set @p{uart->imsc} to @p{0U}. @llrref{LLRQ_VUART_VUART_RESET_01}
 *
 * @calls
 * None.
 */
void vuart_reset(hv_vuart_t *uart)
{
    uart->cr = UART_CR_RESET;
    uart->lcr_h = 0U;
    uart->ibrd = 0U;
    uart->fbrd = 0U;
    uart->ifls = 0U;
    uart->imsc = 0U;
}

/**
 * @funcname id_register
 *
 * @description
 * Reads a PrimeCell identification register (0xFE0-0xFFC) of an emulated
 * device.
 *
 * @params
 * @table
 * @row{ids, const uint8_t[ID_COUNT], [in] The device's eight ID bytes.}
 * @row{offset, uint32_t, [in] The register offset.}
 * @row{value, uint64_t *, [out] Where the value is stored.}
 * @endtable
 *
 * @return true if the offset is an ID register.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{is_id, bool, Whether the offset is an ID register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VUART_ID_REGISTER_01}: If @p offset is an identification
 *   register of an emulated PrimeCell device, @p id_register() shall store its
 *   value at @p value and return true.
 *   @traced_from{SRQ_HV_DEV_003}
 *   @traces_to{LLRQ_VUART_ID_REGISTER_01}
 * - @hlrid{HLRQ_VUART_ID_REGISTER_02}: If @p offset is not an identification
 *   register, @p id_register() shall return false without storing a value.
 *   @traced_from{SRQ_HV_DEV_003}
 *   @traces_to{LLRQ_VUART_ID_REGISTER_02}
 *
 * @llr
 * - @llrid{LLRQ_VUART_ID_REGISTER_01}: If @p offset is @p{ID_FIRST} or more, is
 *   less than @p{ID_FIRST} plus 4 times @p{ID_COUNT} and is a multiple of 4,
 *   @p id_register() shall store @p{ids[(offset - ID_FIRST) / 4]} at @p value
 *   and return true.
 *   @traced_from{HLRQ_VUART_ID_REGISTER_01}
 * - @llrid{LLRQ_VUART_ID_REGISTER_02}: If @p offset is less than @p{ID_FIRST},
 *   or is not less than @p{ID_FIRST} plus 4 times @p{ID_COUNT}, or is not a
 *   multiple of 4, @p id_register() shall return false and leave the value at
 *   @p value as it is.
 *   @traced_from{HLRQ_VUART_ID_REGISTER_02}
 *
 * @design
 * 1. Set @p is_id to
 *    @p{(offset >= ID_FIRST) && (offset < (ID_FIRST + (4U * ID_COUNT))) &&}
 *    @p{((offset & 3U) == 0U)}. @llrref{LLRQ_VUART_ID_REGISTER_01},
 *    @llrref{LLRQ_VUART_ID_REGISTER_02}
 * 2. If @p is_id is true: @llrref{LLRQ_VUART_ID_REGISTER_01},
 *    @llrref{LLRQ_VUART_ID_REGISTER_02}
 *    1. Set @p{*value} to @p{ids[(offset - ID_FIRST) / 4U]}.
 * 3. Return @p is_id. @llrref{LLRQ_VUART_ID_REGISTER_01},
 *    @llrref{LLRQ_VUART_ID_REGISTER_02}
 *
 * @calls
 * None.
 */
static bool id_register(const uint8_t ids[ID_COUNT], uint32_t offset,
                        uint64_t *value)
{
    bool is_id = (offset >= ID_FIRST)
                 && (offset < (ID_FIRST + (4U * ID_COUNT)))
                 && ((offset & 3U) == 0U);

    if (is_id) {
        *value = ids[(offset - ID_FIRST) / 4U];
    }
    return is_id;
}

/**
 * @funcname stored_register
 *
 * @description
 * Returns the stored register of an emulated PL011 at an offset (baud rate,
 * line control, control, FIFO level, interrupt mask).
 *
 * @params
 * @table
 * @row{uart, hv_vuart_t *, [in] The emulated UART.}
 * @row{offset, uint32_t, [in] The register offset.}
 * @endtable
 *
 * @return The register, or NULL for the others.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{reg, uint32_t *, The register, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VUART_STORED_REGISTER_01}: If @p offset is a stored register of
 *   an emulated PL011 (baud rate, line control, control, FIFO level or
 *   interrupt mask), @p stored_register() shall return that register of the
 *   UART.
 *   @traced_from{SRQ_HV_DEV_003}
 *   @traces_to{LLRQ_VUART_STORED_REGISTER_01}
 * - @hlrid{HLRQ_VUART_STORED_REGISTER_02}: If @p offset is not a stored
 *   register of an emulated PL011, @p stored_register() shall return @p NULL.
 *   @traced_from{SRQ_HV_DEV_003}
 *   @traces_to{LLRQ_VUART_STORED_REGISTER_02}
 *
 * @llr
 * - @llrid{LLRQ_VUART_STORED_REGISTER_01}: If @p offset is @p{UART_IBRD},
 *   @p{UART_FBRD}, @p{UART_LCR_H}, @p{UART_CR}, @p{UART_IFLS} or @p{UART_IMSC},
 *   @p stored_register() shall return the address of @p ibrd, @p fbrd,
 *   @p lcr_h, @p cr, @p ifls or @p imsc of the UART, in this order.
 *   @traced_from{HLRQ_VUART_STORED_REGISTER_01}
 * - @llrid{LLRQ_VUART_STORED_REGISTER_02}: If @p offset is none of
 *   @p{UART_IBRD}, @p{UART_FBRD}, @p{UART_LCR_H}, @p{UART_CR}, @p{UART_IFLS}
 *   and @p{UART_IMSC}, @p stored_register() shall return NULL.
 *   @traced_from{HLRQ_VUART_STORED_REGISTER_02}
 *
 * @design
 * 1. Depending on @p{offset}: @llrref{LLRQ_VUART_STORED_REGISTER_01},
 *    @llrref{LLRQ_VUART_STORED_REGISTER_02}
 *    1. Case @p{UART_IBRD}: @llrref{LLRQ_VUART_STORED_REGISTER_01}
 *       1. Set @p reg to the address of @p{uart->ibrd}.
 *       2. Leave the switch.
 *    2. Case @p{UART_FBRD}: @llrref{LLRQ_VUART_STORED_REGISTER_01}
 *       1. Set @p reg to the address of @p{uart->fbrd}.
 *       2. Leave the switch.
 *    3. Case @p{UART_LCR_H}: @llrref{LLRQ_VUART_STORED_REGISTER_01}
 *       1. Set @p reg to the address of @p{uart->lcr_h}.
 *       2. Leave the switch.
 *    4. Case @p{UART_CR}: @llrref{LLRQ_VUART_STORED_REGISTER_01}
 *       1. Set @p reg to the address of @p{uart->cr}.
 *       2. Leave the switch.
 *    5. Case @p{UART_IFLS}: @llrref{LLRQ_VUART_STORED_REGISTER_01}
 *       1. Set @p reg to the address of @p{uart->ifls}.
 *       2. Leave the switch.
 *    6. Case @p{UART_IMSC}: @llrref{LLRQ_VUART_STORED_REGISTER_01}
 *       1. Set @p reg to the address of @p{uart->imsc}.
 *       2. Leave the switch.
 *    7. Otherwise (default): @llrref{LLRQ_VUART_STORED_REGISTER_02}
 *       1. Set @p reg to @p NULL.
 *       2. Leave the switch.
 * 2. Return @p reg. @llrref{LLRQ_VUART_STORED_REGISTER_01},
 *    @llrref{LLRQ_VUART_STORED_REGISTER_02}
 *
 * @calls
 * None.
 */
static uint32_t *stored_register(hv_vuart_t *uart, uint32_t offset)
{
    uint32_t *reg;

    switch (offset) {
        case UART_IBRD:
            reg = &uart->ibrd;
            break;
        case UART_FBRD:
            reg = &uart->fbrd;
            break;
        case UART_LCR_H:
            reg = &uart->lcr_h;
            break;
        case UART_CR:
            reg = &uart->cr;
            break;
        case UART_IFLS:
            reg = &uart->ifls;
            break;
        case UART_IMSC:
            reg = &uart->imsc;
            break;
        default:
            reg = NULL;
            break;
    }
    return reg;
}

/**
 * @funcname vuart_access
 *
 * @description
 * Performs an access of the guest to one of its emulated PL011s (an MMIO exit).
 *
 * @params
 * @table
 * @row{uart, hv_vuart_t *, [in] The emulated UART.}
 * @row{offset, uint32_t, [in] The register offset.}
 * @row{write, bool, [in] true for a write.}
 * @row{value, uint64_t *, [in,out] The value written, or where the value read
 *   is stored.}
 * @endtable
 *
 * @return false if the register isn't emulated (a read gives 0).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{pl011_id, static const uint8_t[ID_COUNT], A PL011's ID bytes}
 * @row{reg, uint32_t *, The stored register, or NULL}
 * @row{known, bool, Whether the register is emulated}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VUART_ARM64_VUART_ACCESS_01}: @p vuart_access() shall emulate
 *   an access of a guest to one of its PL011s by repeating the data and the
 *   status on its port of the host.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_VUART_ARM64_VUART_ACCESS_01,
 *     LLRQ_VUART_ARM64_VUART_ACCESS_02, LLRQ_VUART_ARM64_VUART_ACCESS_03,
 *     LLRQ_VUART_ARM64_VUART_ACCESS_04, LLRQ_VUART_ARM64_VUART_ACCESS_05,
 *     LLRQ_VUART_ARM64_VUART_ACCESS_06, LLRQ_VUART_ARM64_VUART_ACCESS_08}
 * - @hlrid{HLRQ_VUART_ARM64_VUART_ACCESS_02}: If the register is the data or
 *   the flag register, a stored or an identification register, or one of the
 *   registers whose accesses the emulation ignores (RSR, ILPR, RIS, MIS, ICR,
 *   DMACR), @p vuart_access() shall return true.
 *   @traced_from{SRQ_HV_DEV_004, SRQ_HV_DEV_007}
 *   @traces_to{LLRQ_VUART_ARM64_VUART_ACCESS_08,
 *     LLRQ_VUART_ARM64_VUART_ACCESS_09, LLRQ_VUART_ARM64_VUART_ACCESS_10}
 * - @hlrid{HLRQ_VUART_ARM64_VUART_ACCESS_03}: @p vuart_access() shall give zero
 *   for a read of a register other than the data, flag, stored and
 *   identification registers.
 *   @traced_from{SRQ_HV_DEV_007}
 *   @traces_to{LLRQ_VUART_ARM64_VUART_ACCESS_07}
 * - @hlrid{HLRQ_VUART_ARM64_VUART_ACCESS_04}: If the register is none of these,
 *   @p vuart_access() shall return false.
 *   @traced_from{SRQ_HV_DEV_004, SRQ_HV_DEV_007}
 *   @traces_to{LLRQ_VUART_ARM64_VUART_ACCESS_11}
 *
 * @llr
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_01}: If @p offset is @p{PL011_DR} and
 *   @p write is true, @p vuart_access() shall call @p hv_uart_write() once with
 *   the host port of the UART and the low 8 bits of the value at @p value.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_02}: If @p offset is @p{PL011_DR} and
 *   @p write is false, @p vuart_access() shall store the result of
 *   @p hv_uart_read() for the host port of the UART at @p value.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_03}: If @p offset is @p{PL011_FR} and
 *   @p write is false, @p vuart_access() shall store at @p value a value in
 *   which @p{PL011_FR_RXFE} is set if and only if @p hv_uart_rx_ready() returns
 *   false for the host port, @p{PL011_FR_TXFE} is set if and only if
 *   @p hv_uart_tx_empty() returns true for the host port, and the other bits
 *   are 0.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_04}: If @p offset is neither
 *   @p{PL011_DR} nor @p{PL011_FR}, @p stored_register() returns a register for
 *   it and @p write is true, @p vuart_access() shall store the low 16 bits of
 *   the value at @p value in that register.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_05}: If @p offset is neither
 *   @p{PL011_DR} nor @p{PL011_FR}, @p stored_register() returns a register for
 *   it and @p write is false, @p vuart_access() shall store the value of that
 *   register at @p value.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_06}: If @p offset is neither
 *   @p{PL011_DR} nor @p{PL011_FR}, @p stored_register() returns NULL for it,
 *   @p write is false and @p id_register() returns true for @p pl011_id,
 *   @p offset and @p value, @p vuart_access() shall give the value that
 *   @p id_register() stores at @p value.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_07}: If @p offset is neither
 *   @p{PL011_DR} nor @p{PL011_FR}, @p stored_register() returns NULL for it,
 *   @p write is false and @p id_register() returns false, @p vuart_access()
 *   shall store 0 at @p value.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_03}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_08}: If @p write is true and @p offset
 *   is @p{PL011_FR}, or @p write is true, @p offset is neither @p{PL011_DR} nor
 *   @p{PL011_FR} and @p stored_register() returns NULL for it,
 *   @p vuart_access() shall leave the UART and the value at @p value as they
 *   are, without accessing the host port.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_01,
 *     HLRQ_VUART_ARM64_VUART_ACCESS_02}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_09}: If @p offset is @p{PL011_DR} or
 *   @p{PL011_FR}, or @p stored_register() returns a register for it, or
 *   @p write is false and @p id_register() returns true, @p vuart_access()
 *   shall return true.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_02}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_10}: If @p offset is @p{UART_RSR},
 *   @p{UART_ILPR}, @p{UART_RIS}, @p{UART_MIS}, @p{UART_ICR} or @p{UART_DMACR},
 *   and @p write is true or @p id_register() returns false, @p vuart_access()
 *   shall return true.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_02}
 * - @llrid{LLRQ_VUART_ARM64_VUART_ACCESS_11}: If @p offset is neither
 *   @p{PL011_DR} nor @p{PL011_FR}, @p stored_register() returns NULL for it,
 *   @p write is true or @p id_register() returns false, and @p offset is none
 *   of @p{UART_RSR}, @p{UART_ILPR}, @p{UART_RIS}, @p{UART_MIS}, @p{UART_ICR}
 *   and @p{UART_DMACR}, @p vuart_access() shall return false.
 *   @traced_from{HLRQ_VUART_ARM64_VUART_ACCESS_04}
 *
 * @design
 * 1. Call @p stored_register() with the arguments @p uart and @p offset, and
 *    store the result in @p reg. @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_04},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_05},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_06},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_07},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_08},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_09},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_10},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_11}
 * 2. Set @p known to @p true. @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_09}
 * 3. If @p offset is equal to @p{PL011_DR}:
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_01},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_02},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_09}
 *    1. If @p write is true: @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_01}
 *       1. Call @p hv_uart_write() with the arguments @p{uart->host_port} and
 *          @p{(uint8_t) *value}.
 *    2. Otherwise: @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_02}
 *       1. Call @p hv_uart_read() with the argument @p{uart->host_port}, and
 *          store the result in @p{*value}.
 * 4. Otherwise, if @p offset is equal to @p{PL011_FR}:
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_03},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_08},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_09}
 *    1. If @p write is false: @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_03},
 *       @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_08}
 *       1. Set @p{*value} to @p{0U}.
 *       2. If @p{hv_uart_rx_ready(uart->host_port)} is false:
 *          1. Set the bits @p{PL011_FR_RXFE} in @p{*value}.
 *       3. If @p{hv_uart_tx_empty(uart->host_port)} is true:
 *          1. Set the bits @p{PL011_FR_TXFE} in @p{*value}.
 * 5. Otherwise, if @p reg is not NULL:
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_04},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_05},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_09}
 *    1. If @p write is true: @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_04}
 *       1. Set @p{*reg} to @p{(uint32_t) *value & 0xFFFFU}.
 *    2. Otherwise: @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_05}
 *       1. Set @p{*value} to the value at @p reg.
 * 6. Otherwise, if @p write is false and
 *    @p{id_register(pl011_id, offset, value)} is true:
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_06},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_09}
 * 7. Otherwise: @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_07},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_08},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_10},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_11}
 *    1. If @p write is false: @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_07},
 *       @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_08}
 *       1. Set @p{*value} to @p{0U}.
 *    2. Set @p known to @p{(offset == UART_RSR) || (offset == UART_ILPR) ||
 *       (offset == UART_RIS)}
 *       @p{|| (offset == UART_MIS) || (offset == UART_ICR) || (offset ==}
 *       @p{UART_DMACR)}. @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_10},
 *       @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_11}
 * 8. Return @p known. @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_09},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_10},
 *    @llrref{LLRQ_VUART_ARM64_VUART_ACCESS_11}
 *
 * @calls
 * - stored_register()
 * - hv_uart_write()
 * - hv_uart_read()
 * - hv_uart_rx_ready()
 * - hv_uart_tx_empty()
 * - id_register()
 */
bool vuart_access(hv_vuart_t *uart, uint32_t offset, bool write,
                  uint64_t *value)
{
    static const uint8_t pl011_id[ID_COUNT] = {
        0x11U, 0x10U, 0x14U, 0x00U, 0x0DU, 0xF0U, 0x05U, 0xB1U
    };
    uint32_t *reg = stored_register(uart, offset);
    bool known = true;

    if (offset == PL011_DR) {
        if (write) {
            hv_uart_write(uart->host_port, (uint8_t) *value);
        } else {
            *value = hv_uart_read(uart->host_port);
        }
    } else if (offset == PL011_FR) {
        if (!write) {
            *value = 0U;
            if (!hv_uart_rx_ready(uart->host_port)) {
                *value |= PL011_FR_RXFE;
            }
            if (hv_uart_tx_empty(uart->host_port)) {
                *value |= PL011_FR_TXFE;
            }
        }
    } else if (reg != NULL) {
        if (write) {
            *reg = (uint32_t) *value & 0xFFFFU;
        } else {
            *value = *reg;
        }
    } else if (!write && id_register(pl011_id, offset, value)) {
        // An ID register.
    } else {
        // Read as 0 (error and interrupt status), writes ignored.
        if (!write) {
            *value = 0U;
        }
        known = (offset == UART_RSR) || (offset == UART_ILPR)
                || (offset == UART_RIS) || (offset == UART_MIS)
                || (offset == UART_ICR) || (offset == UART_DMACR);
    }
    return known;
}

/**
 * @funcname vrtc_access
 *
 * @description
 * Performs an access of the guest to its emulated PL031 RTC (an MMIO exit).
 *
 * @params
 * @table
 * @row{offset, uint32_t, [in] The register offset.}
 * @row{write, bool, [in] true for a write.}
 * @row{value, uint64_t *, [out] The value written, or where the value read is
 *   stored.}
 * @endtable
 *
 * @return false if the register isn't emulated (a read gives 0).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{pl031_id, static const uint8_t[ID_COUNT], A PL031's ID bytes}
 * @row{known, bool, Whether the register is emulated}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VUART_VRTC_ACCESS_01}: @p vrtc_access() shall emulate the PL031
 *   real-time clock of a guest with the time of the host, a write changing
 *   nothing.
 *   @traced_from{SRQ_HV_TMR_004}
 *   @traces_to{LLRQ_VUART_VRTC_ACCESS_01, LLRQ_VUART_VRTC_ACCESS_02,
 *     LLRQ_VUART_VRTC_ACCESS_04}
 * - @hlrid{HLRQ_VUART_VRTC_ACCESS_02}: If the access is to the data register,
 *   or is a read of an identification register, @p vrtc_access() shall return
 *   true.
 *   @traced_from{SRQ_HV_DEV_004, SRQ_HV_DEV_007}
 *   @traces_to{LLRQ_VUART_VRTC_ACCESS_05}
 * - @hlrid{HLRQ_VUART_VRTC_ACCESS_03}: @p vrtc_access() shall give zero for a
 *   read of a register other than the data and identification registers.
 *   @traced_from{SRQ_HV_DEV_007}
 *   @traces_to{LLRQ_VUART_VRTC_ACCESS_03}
 * - @hlrid{HLRQ_VUART_VRTC_ACCESS_04}: If the access is to another register,
 *   and is a write or a read of a register that is not an identification
 *   register, @p vrtc_access() shall return false.
 *   @traced_from{SRQ_HV_DEV_004, SRQ_HV_DEV_007}
 *   @traces_to{LLRQ_VUART_VRTC_ACCESS_06}
 *
 * @llr
 * - @llrid{LLRQ_VUART_VRTC_ACCESS_01}: If @p offset is @p{RTC_DR} and @p write
 *   is false, @p vrtc_access() shall store at @p value the 32-bit register at
 *   @p{HV_HOST_RTC} plus @p{RTC_DR}, read once.
 *   @traced_from{HLRQ_VUART_VRTC_ACCESS_01}
 * - @llrid{LLRQ_VUART_VRTC_ACCESS_02}: If @p offset is not @p{RTC_DR}, @p write
 *   is false and @p id_register() returns true for @p pl031_id, @p offset and
 *   @p value, @p vrtc_access() shall give the value that @p id_register()
 *   stores at @p value.
 *   @traced_from{HLRQ_VUART_VRTC_ACCESS_01}
 * - @llrid{LLRQ_VUART_VRTC_ACCESS_03}: If @p offset is not @p{RTC_DR}, @p write
 *   is false and @p id_register() returns false, @p vrtc_access() shall store 0
 *   at @p value.
 *   @traced_from{HLRQ_VUART_VRTC_ACCESS_03}
 * - @llrid{LLRQ_VUART_VRTC_ACCESS_04}: If @p write is true, @p vrtc_access()
 *   shall leave the value at @p value as it is, without reading the register of
 *   the host.
 *   @traced_from{HLRQ_VUART_VRTC_ACCESS_01}
 * - @llrid{LLRQ_VUART_VRTC_ACCESS_05}: If @p offset is @p{RTC_DR}, or @p write
 *   is false and @p id_register() returns true, @p vrtc_access() shall return
 *   true.
 *   @traced_from{HLRQ_VUART_VRTC_ACCESS_02}
 * - @llrid{LLRQ_VUART_VRTC_ACCESS_06}: If @p offset is not @p{RTC_DR}, and
 *   @p write is true or @p id_register() returns false, @p vrtc_access() shall
 *   return false.
 *   @traced_from{HLRQ_VUART_VRTC_ACCESS_04}
 *
 * @design
 * 1. Set @p known to @p true. @llrref{LLRQ_VUART_VRTC_ACCESS_05}
 * 2. If @p offset is equal to @p{RTC_DR}: @llrref{LLRQ_VUART_VRTC_ACCESS_01},
 *    @llrref{LLRQ_VUART_VRTC_ACCESS_04}, @llrref{LLRQ_VUART_VRTC_ACCESS_05}
 *    1. If @p write is false: @llrref{LLRQ_VUART_VRTC_ACCESS_01},
 *       @llrref{LLRQ_VUART_VRTC_ACCESS_04}
 *       1. Set @p{*value} to the value at
 *          @p{(const volatile uint32_t *) (uintptr_t) (HV_HOST_RTC + RTC_DR)}.
 * 3. Otherwise, if @p write is false and
 *    @p{id_register(pl031_id, offset, value)} is true:
 *    @llrref{LLRQ_VUART_VRTC_ACCESS_02}, @llrref{LLRQ_VUART_VRTC_ACCESS_05}
 * 4. Otherwise: @llrref{LLRQ_VUART_VRTC_ACCESS_03},
 *    @llrref{LLRQ_VUART_VRTC_ACCESS_04}, @llrref{LLRQ_VUART_VRTC_ACCESS_06}
 *    1. If @p write is false: @llrref{LLRQ_VUART_VRTC_ACCESS_03},
 *       @llrref{LLRQ_VUART_VRTC_ACCESS_04}
 *       1. Set @p{*value} to @p{0U}.
 *    2. Set @p known to @p false. @llrref{LLRQ_VUART_VRTC_ACCESS_06}
 * 5. Return @p known. @llrref{LLRQ_VUART_VRTC_ACCESS_05},
 *    @llrref{LLRQ_VUART_VRTC_ACCESS_06}
 *
 * @calls
 * - id_register()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (vrtc_access()): the host RTC's data
 * register is read by its physical address (identity-mapped), converted
 * to a pointer.
 */
bool vrtc_access(uint32_t offset, bool write, uint64_t *value)
{
    static const uint8_t pl031_id[ID_COUNT] = {
        0x31U, 0x10U, 0x04U, 0x00U, 0x0DU, 0xF0U, 0x05U, 0xB1U
    };
    bool known = true;

    if (offset == RTC_DR) {
        if (!write) {
            *value = *(const volatile uint32_t *) (uintptr_t)
                     (HV_HOST_RTC + RTC_DR);
        }
    } else if (!write && id_register(pl031_id, offset, value)) {
        // An ID register.
    } else {
        if (!write) {
            *value = 0U;
        }
        known = false;
    }
    return known;
}
