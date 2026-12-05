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
 * arch/x86_64/. Doxygen headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and external
 * declarations are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/vuart.c (the code of the board, its devices and the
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
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * Forwarding of a guest serial port to a host serial port at another
 * address: the access is repeated on the host port with the same offset and
 * size. The guests poll their UARTs, so no interrupts are routed. Each host
 * port belongs to one VM only (checked by hvconfig.py).
 */

#include <arch/internal.h>

/**
 * @funcname vuart_access
 *
 * @description
 * Repeats an access of a guest to its serial port on the host port.
 *
 * @params
 * @table
 * @row{host_base, uint16_t, [in] The host port's I/O base address.}
 * @row{offset, uint16_t, [in] The register offset, 0-7.}
 * @row{size, uint32_t, [in] The access size: 1, 2 or 4 bytes.}
 * @row{is_in, bool, [in] true for a read.}
 * @row{value, uint32_t *, [in,out] The value written, or where the value read
 *   is stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port, uint16_t, The host port's register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VUART_X86_64_VUART_ACCESS_01}: @p vuart_access() shall repeat
 *   an access of a guest to its serial port on the host port.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_VUART_X86_64_VUART_ACCESS_01,
 *     LLRQ_VUART_X86_64_VUART_ACCESS_02, LLRQ_VUART_X86_64_VUART_ACCESS_03,
 *     LLRQ_VUART_X86_64_VUART_ACCESS_04, LLRQ_VUART_X86_64_VUART_ACCESS_05,
 *     LLRQ_VUART_X86_64_VUART_ACCESS_06, LLRQ_VUART_X86_64_VUART_ACCESS_07}
 *
 * @llr
 * - @llrid{LLRQ_VUART_X86_64_VUART_ACCESS_01}: @p vuart_access() shall access
 *   the host port whose number is the sum of @p host_base and @p offset,
 *   truncated to 16 bits.
 *   @traced_from{HLRQ_VUART_X86_64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_X86_64_VUART_ACCESS_02}: If @p is_in is true and @p size
 *   is 1, @p vuart_access() shall read the port once with @p x86_inb() and
 *   store the byte read at @p value, with the upper 24 bits 0.
 *   @traced_from{HLRQ_VUART_X86_64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_X86_64_VUART_ACCESS_03}: If @p is_in is true and @p size
 *   is 2, @p vuart_access() shall read the port once with @p x86_inw() and
 *   store the 16 bits read at @p value, with the upper 16 bits 0.
 *   @traced_from{HLRQ_VUART_X86_64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_X86_64_VUART_ACCESS_04}: If @p is_in is true and @p size
 *   is neither 1 nor 2, @p vuart_access() shall read the port once with
 *   @p x86_inl() and store the 32 bits read at @p value.
 *   @traced_from{HLRQ_VUART_X86_64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_X86_64_VUART_ACCESS_05}: If @p is_in is false and @p size
 *   is 1, @p vuart_access() shall write the low 8 bits of the value at @p value
 *   to the port once with @p x86_outb().
 *   @traced_from{HLRQ_VUART_X86_64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_X86_64_VUART_ACCESS_06}: If @p is_in is false and @p size
 *   is 2, @p vuart_access() shall write the low 16 bits of the value at
 *   @p value to the port once with @p x86_outw().
 *   @traced_from{HLRQ_VUART_X86_64_VUART_ACCESS_01}
 * - @llrid{LLRQ_VUART_X86_64_VUART_ACCESS_07}: If @p is_in is false and @p size
 *   is neither 1 nor 2, @p vuart_access() shall write the 32 bits of the value
 *   at @p value to the port once with @p x86_outl().
 *   @traced_from{HLRQ_VUART_X86_64_VUART_ACCESS_01}
 *
 * @design
 * 1. Set @p port to @p{(uint16_t) (host_base + offset)}.
 *    @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_01}
 * 2. If @p is_in is true: @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_02},
 *    @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_03},
 *    @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_04}
 *    1. If @p size is equal to @p{1U}:
 *       @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_02}
 *       1. Call @p x86_inb() with the argument @p port, and store the result in
 *          @p{*value}.
 *    2. Otherwise, if @p size is equal to @p{2U}:
 *       @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_03}
 *       1. Call @p x86_inw() with the argument @p port, and store the result in
 *          @p{*value}.
 *    3. Otherwise: @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_04}
 *       1. Call @p x86_inl() with the argument @p port, and store the result in
 *          @p{*value}.
 * 3. Otherwise: @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_05},
 *    @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_06},
 *    @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_07}
 *    1. If @p size is equal to @p{1U}:
 *       @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_05}
 *       1. Call @p x86_outb() with the arguments @p port and
 *          @p{(uint8_t) *value}.
 *    2. Otherwise, if @p size is equal to @p{2U}:
 *       @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_06}
 *       1. Call @p x86_outw() with the arguments @p port and
 *          @p{(uint16_t) *value}.
 *    3. Otherwise: @llrref{LLRQ_VUART_X86_64_VUART_ACCESS_07}
 *       1. Call @p x86_outl() with the arguments @p port and the value at
 *          @p value.
 *
 * @calls
 * - x86_inb()
 * - x86_inw()
 * - x86_inl()
 * - x86_outb()
 * - x86_outw()
 * - x86_outl()
 */
void vuart_access(uint16_t host_base, uint16_t offset, uint32_t size,
                  bool is_in, uint32_t *value)
{
    uint16_t port = (uint16_t) (host_base + offset);

    if (is_in) {
        if (size == 1U) {
            *value = x86_inb(port);
        } else if (size == 2U) {
            *value = x86_inw(port);
        } else {
            *value = x86_inl(port);
        }
    } else {
        if (size == 1U) {
            x86_outb(port, (uint8_t) *value);
        } else if (size == 2U) {
            x86_outw(port, (uint16_t) *value);
        } else {
            x86_outl(port, *value);
        }
    }
}
