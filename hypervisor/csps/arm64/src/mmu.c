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
 * hypervisor/arch/arm64/mmu.c (the code of the processor architecture is in
 * hypervisor/csps).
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
 * Modified by Kirill Brazhnikov, 2026-12-25: HV_TABLE_ENTRIES of <hv/hv.h> for
 * L1_ENTRIES.
 */

/**
 * @file
 * EL2 address translation: the hypervisor sees the physical address space
 * through an identity map of 1 GiB blocks (one level 1 table, 39-bit
 * addresses, 4 KiB granule). The RAM of QEMU 'virt' (1 GiB to 4 GiB) is
 * normal write-back memory, the devices (first GiB) and the PCI
 * configuration space (256 GiB, QEMU's high ECAM) are device memory; nothing
 * else is mapped. The MMU and the caches are needed for the exclusive
 * accesses of the console lock and for coherency with the guests, which run
 * with their caches on.
 */

#include <arch/internal.h>

hv_mmu_regs_t hv_el2_mmu;

/**
 * @funcname hv_mmu_init
 *
 * @description
 * Builds the EL2 identity map and turns the MMU on, on the boot CPU. It is
 * called first, with the MMU off: the table and hv_el2_mmu are written to
 * memory, where the other CPUs read them with their MMU still off.
 *
 * @globals
 * @table
 * @row{hv_el2_mmu, hv_mmu_regs_t, The EL2 translation registers (MAIR, TCR,
 *   TTBR0, SCTLR), also for the other CPUs}
 * @endtable
 *
 * @locals
 * @table
 * @row{el2_l1, static uint64_t[HV_TABLE_ENTRIES], The level 1 table}
 * @row{i, uint32_t, The index of an entry}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MMU_HV_MMU_INIT_01}: @p hv_mmu_init() shall build the identity
 *   map of the hypervisor at exception level 2, of the devices, the RAM and the
 *   high PCI configuration space, and turn the MMU on.
 *   @traced_from{SRQ_HV_MEM_005}
 *   @traces_to{LLRQ_MMU_HV_MMU_INIT_01, LLRQ_MMU_HV_MMU_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_MMU_HV_MMU_INIT_01}: @p hv_mmu_init() shall set the
 *   @p{HV_TABLE_ENTRIES} entries of the level 1 table to 0, then entry
 *   @p{GIB_DEVICES} to the address of its GiB with @p{DESC_DEVICE}, each entry
 *   from @p{GIB_RAM_FIRST} to @p{GIB_RAM_LAST} to the address of its GiB with
 *   @p{DESC_NORMAL}, and entry @p{GIB_HIGH_ECAM} to the address of its GiB with
 *   @p{DESC_DEVICE}.
 *   @traced_from{HLRQ_MMU_HV_MMU_INIT_01}
 * - @llrid{LLRQ_MMU_HV_MMU_INIT_02}: @p hv_mmu_init() shall set @p mair,
 *   @p tcr, @p ttbr0 and @p sctlr of @p hv_el2_mmu to @p{MAIR_VALUE},
 *   @p{TCR_VALUE}, the address of the level 1 table and @p{SCTLR_VALUE}, and
 *   then call, in this order, @p arm64_dsb_ish() and @p hv_mmu_enable() with
 *   @p hv_el2_mmu.
 *   @traced_from{HLRQ_MMU_HV_MMU_INIT_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p{HV_TABLE_ENTRIES},
 *    repeat (after each pass: increment @p i): @llrref{LLRQ_MMU_HV_MMU_INIT_01}
 *    1. Set @p{el2_l1[i]} to @p{0U}.
 * 2. Set @p{el2_l1[GIB_DEVICES]} to
 *    @p{((uint64_t) GIB_DEVICES << L1_SHIFT) | DESC_DEVICE}.
 *    @llrref{LLRQ_MMU_HV_MMU_INIT_01}
 * 3. Set @p i to @p{GIB_RAM_FIRST}; then while @p i is less than or equal to
 *    @p{GIB_RAM_LAST}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_MMU_HV_MMU_INIT_01}
 *    1. Set @p{el2_l1[i]} to @p{((uint64_t) i << L1_SHIFT) | DESC_NORMAL}.
 * 4. Set @p{el2_l1[GIB_HIGH_ECAM]} to
 *    @p{((uint64_t) GIB_HIGH_ECAM << L1_SHIFT) | DESC_DEVICE}.
 *    @llrref{LLRQ_MMU_HV_MMU_INIT_01}
 * 5. Set @p hv_el2_mmu.mair to @p{MAIR_VALUE}. @llrref{LLRQ_MMU_HV_MMU_INIT_02}
 * 6. Set @p hv_el2_mmu.tcr to @p{TCR_VALUE}. @llrref{LLRQ_MMU_HV_MMU_INIT_02}
 * 7. Set @p hv_el2_mmu.ttbr0 to @p{(uint64_t) (uintptr_t) el2_l1}.
 *    @llrref{LLRQ_MMU_HV_MMU_INIT_02}
 * 8. Set @p hv_el2_mmu.sctlr to @p{SCTLR_VALUE}.
 *    @llrref{LLRQ_MMU_HV_MMU_INIT_02}
 * 9. Call @p arm64_dsb_ish(). @llrref{LLRQ_MMU_HV_MMU_INIT_02}
 * 10. Call @p hv_mmu_enable() with the address of @p hv_el2_mmu.
 *     @llrref{LLRQ_MMU_HV_MMU_INIT_02}
 *
 * @calls
 * - arm64_dsb_ish()
 * - hv_mmu_enable()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (hv_mmu_init()): the CPU is given the
 * physical address of the table (identity-mapped), converted from a
 * pointer.
 */
void hv_mmu_init(void)
{
    static uint64_t el2_l1[HV_TABLE_ENTRIES] HV_ALIGNED(4096);

    for (uint32_t i = 0U; i < HV_TABLE_ENTRIES; i++) {
        el2_l1[i] = 0U;
    }
    el2_l1[GIB_DEVICES] = ((uint64_t) GIB_DEVICES << L1_SHIFT)
                          | DESC_DEVICE;
    for (uint32_t i = GIB_RAM_FIRST; i <= GIB_RAM_LAST; i++) {
        el2_l1[i] = ((uint64_t) i << L1_SHIFT) | DESC_NORMAL;
    }
    el2_l1[GIB_HIGH_ECAM] = ((uint64_t) GIB_HIGH_ECAM << L1_SHIFT)
                            | DESC_DEVICE;

    hv_el2_mmu.mair = MAIR_VALUE;
    hv_el2_mmu.tcr = TCR_VALUE;
    hv_el2_mmu.ttbr0 = (uint64_t) (uintptr_t) el2_l1;
    hv_el2_mmu.sctlr = SCTLR_VALUE;
    arm64_dsb_ish();
    hv_mmu_enable(&hv_el2_mmu);
}
