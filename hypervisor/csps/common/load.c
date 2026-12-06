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
 * hypervisor/arch/arm64/load.c (the code of the processor architecture is in
 * hypervisor/csps); system registers are accessed with read_sysreg(),
 * write_sysreg() and isb(), shared with the kernel; memcpy() and memset() of
 * the library shared with the kernel replace hv_memcpy() and hv_memset().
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
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: zero_ram(), which had the same
 * code in hypervisor/csps/arm64/load.c and hypervisor/csps/x86_64/multiboot.c,
 * is moved to hypervisor/csps/common/load.c, built for both architectures,
 * and is no longer static (hv/hv.h declares it); the identifiers of its
 * requirements name this file.
 */

/**
 * @file
 * The part of loading a virtual machine that is the same on x86_64 and arm64:
 * clearing its RAM before its image is loaded.
 */

#include <hv/hv.h>
#include <arch/internal.h>

/*
 * MISRA C:2025 Rule 11.4 deviation (this file): the guest RAM is used by
 * host-physical address (identity-mapped), converted to a pointer.
 */

/**
 * @funcname zero_ram
 *
 * @description
 * Clears guest RAM at a host-physical address.
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The host-physical address.}
 * @row{size, uint64_t, [in] The size, a multiple of 8.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, volatile uint64_t *, The RAM}
 * @row{i, uint64_t, The index of the 64-bit word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LOAD_ZERO_RAM_01}: @p zero_ram() shall clear guest RAM at a
 *   host physical address.
 *   @traced_from{SRQ_HV_VM_004}
 *   @traces_to{LLRQ_LOAD_ZERO_RAM_01}
 *
 * @llr
 * - @llrid{LLRQ_LOAD_ZERO_RAM_01}: @p zero_ram() shall write 0 to each of the
 *   @p size divided by 8 64-bit words from the address @p pa.
 *   @traced_from{HLRQ_LOAD_ZERO_RAM_01}
 *
 * @design
 * 1. Set @p p to @p{(volatile uint64_t *) (uintptr_t) pa}.
 *    @llrref{LLRQ_LOAD_ZERO_RAM_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{(size / 8U)}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_LOAD_ZERO_RAM_01}
 *    1. Set @p{p[i]} to @p{0U}.
 *
 * @calls
 * None.
 */
void zero_ram(uint64_t pa, uint64_t size)
{
    volatile uint64_t *p = (volatile uint64_t *) (uintptr_t) pa;

    for (uint64_t i = 0U; i < (size / 8U); i++) {
        p[i] = 0U;
    }
}
