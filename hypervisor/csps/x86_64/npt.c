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
 * hypervisor/arch/x86_64/npt.c (the code of the processor architecture is in
 * hypervisor/csps); memset() of the library shared with the kernel replaces
 * hv_memset().
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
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
 * Modified by Kirill Brazhnikov, 2026-12-25: HV_TABLE_ENTRIES of <hv/hv.h> for
 * NPT_ENTRIES.
 */

/**
 * @file
 * Nested page tables of the VMs: guest-physical [0, size) is mapped to the
 * VM's host RAM with 2 MiB pages (one PML4, PDPT and page directory per VM,
 * so at most 1 GiB). Everything else is unmapped: an access to it is a
 * nested page fault, which stops the VM.
 */

#include <arch/internal.h>

/**
 * @funcname npt_pa
 *
 * @description
 * Returns the physical address of a page table (identity-mapped).
 *
 * @params
 * @table
 * @row{table, const uint64_t *, [in] The page table.}
 * @endtable
 *
 * @return Its physical address.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_NPT_NPT_PA_01}: @p npt_pa() shall give the physical address of
 *   a page table, which the hypervisor maps at the same address.
 *   @traced_from{SRQ_HV_MEM_001}
 *   @traces_to{LLRQ_NPT_NPT_PA_01}
 *
 * @llr
 * - @llrid{LLRQ_NPT_NPT_PA_01}: @p npt_pa() shall return the address of the
 *   table.
 *   @traced_from{HLRQ_NPT_NPT_PA_01}
 *
 * @design
 * 1. Return @p{(uint64_t) (uintptr_t) table}. @llrref{LLRQ_NPT_NPT_PA_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation: the table entries hold the physical
 * addresses (identity-mapped) of the next-level tables.
 */
static uint64_t npt_pa(const uint64_t *table)
{
    return (uint64_t) (uintptr_t) table;
}

/**
 * @funcname npt_build
 *
 * @description
 * Builds the nested page tables of a VM: guest-physical [0, size) maps to
 * the VM's host RAM with 2 MiB pages, the rest is absent.
 *
 * @params
 * @table
 * @row{vm_index, uint32_t, [in] The index of the VM.}
 * @row{ram_base, uint64_t, [in] The host-physical start of the VM's RAM.}
 * @row{size, uint64_t, [in] The VM's RAM size.}
 * @endtable
 *
 * @return The physical address of the PML4.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{npt, static npt_tables_t[HV_MAX_VMS], The tables of the VMs}
 * @row{t, npt_tables_t *, The tables of this VM}
 * @row{pages, uint64_t, The number of 2 MiB pages}
 * @row{i, uint64_t, The index of the page}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_NPT_NPT_BUILD_01}: @p npt_build() shall build the nested page
 *   tables of a VM: guest physical addresses from 0 up to the size of its RAM
 *   map to its host RAM with 2 MiB pages, and nothing else is mapped.
 *   @traced_from{SRQ_HV_MEM_001, SRQ_HV_MEM_006, SRQ_HV_MEM_002, SRQ_HV_VM_002,
 *     SRQ_HV_DEV_002, SRQ_HV_VM_009}
 *   @traces_to{LLRQ_NPT_NPT_BUILD_01, LLRQ_NPT_NPT_BUILD_02,
 *     LLRQ_NPT_NPT_BUILD_03}
 *
 * @llr
 * - @llrid{LLRQ_NPT_NPT_BUILD_01}: @p npt_build() shall set every byte of the
 *   tables of the VM @p vm_index to 0 with @p memset(), then set entry 0 of
 *   their PML4 to the address of their PDPT (@p npt_pa()) with @p{NPT_TABLE},
 *   and entry 0 of their PDPT to the address of their page directory with
 *   @p{NPT_TABLE}.
 *   @traced_from{HLRQ_NPT_NPT_BUILD_01}
 * - @llrid{LLRQ_NPT_NPT_BUILD_02}: For each @p i that is less than @p size
 *   divided by @p{HV_LARGE_PAGE_SIZE} and less than @p{HV_TABLE_ENTRIES},
 *   @p npt_build() shall set entry @p i of the page directory to @p ram_base
 *   plus @p i times @p{HV_LARGE_PAGE_SIZE}, with @p{NPT_PAGE}, and leave the
 *   other entries 0.
 *   @traced_from{HLRQ_NPT_NPT_BUILD_01}
 * - @llrid{LLRQ_NPT_NPT_BUILD_03}: @p npt_build() shall return the address of
 *   the PML4 of the VM (@p npt_pa()).
 *   @traced_from{HLRQ_NPT_NPT_BUILD_01}
 *
 * @design
 * 1. Set @p t to the address of @p{npt[vm_index]}.
 *    @llrref{LLRQ_NPT_NPT_BUILD_01}, @llrref{LLRQ_NPT_NPT_BUILD_02},
 *    @llrref{LLRQ_NPT_NPT_BUILD_03}
 * 2. Set @p pages to @p{size / HV_LARGE_PAGE_SIZE}.
 *    @llrref{LLRQ_NPT_NPT_BUILD_02}
 * 3. Call @p memset() with the arguments @p t, @p 0 and @p{sizeof(*t)}.
 *    @llrref{LLRQ_NPT_NPT_BUILD_01}
 * 4. Set @p{t->pml4[0]} to @p{npt_pa(t->pdpt) | NPT_TABLE}.
 *    @llrref{LLRQ_NPT_NPT_BUILD_01}
 * 5. Set @p{t->pdpt[0]} to @p{npt_pa(t->pd) | NPT_TABLE}.
 *    @llrref{LLRQ_NPT_NPT_BUILD_01}
 * 6. Set @p i to @p{0U}; then while @p i is less than @p pages and @p i is less
 *    than @p{HV_TABLE_ENTRIES}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_NPT_NPT_BUILD_02}
 *    1. Set @p{t->pd[i]} to
 *       @p{(ram_base + (i * HV_LARGE_PAGE_SIZE)) | NPT_PAGE}.
 * 7. Call @p npt_pa() with the argument @p{t->pml4}, and return its result.
 *    @llrref{LLRQ_NPT_NPT_BUILD_03}
 *
 * @calls
 * - memset()
 * - npt_pa()
 */
uint64_t npt_build(uint32_t vm_index, uint64_t ram_base, uint64_t size)
{
    static npt_tables_t npt[HV_MAX_VMS] HV_ALIGNED(4096);
    npt_tables_t *t = &npt[vm_index];
    uint64_t pages = size / HV_LARGE_PAGE_SIZE;

    // One entry each in the PML4 and PDPT cover guest-physical 0-1 GiB.
    (void) memset(t, 0, sizeof(*t));
    t->pml4[0] = npt_pa(t->pdpt) | NPT_TABLE;
    t->pdpt[0] = npt_pa(t->pd) | NPT_TABLE;
    // Guest page i is host page ram_base + i * 2 MiB; the rest is absent.
    for (uint64_t i = 0U; (i < pages) && (i < HV_TABLE_ENTRIES); i++) {
        t->pd[i] = (ram_base + (i * HV_LARGE_PAGE_SIZE)) | NPT_PAGE;
    }
    return npt_pa(t->pml4);
}
