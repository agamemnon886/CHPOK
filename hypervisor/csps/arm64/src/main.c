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
 * hypervisor/arch/arm64/main.c (the code of the processor architecture is in
 * hypervisor/csps); system registers are accessed with read_sysreg(),
 * write_sysreg() and isb(), shared with the kernel.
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
 * Start-up of the arm64 hypervisor: the boot CPU turns its MMU on, reads
 * QEMU's device tree, finds the serial ports, checks its image, the GIC, the
 * CPUs and the RAM against the configuration, sets up the VMs and starts the
 * other CPUs; then every CPU runs its vCPU (or parks it).
 */

#include <arch/internal.h>

/**
 * @funcname this_mpidr
 *
 * @description
 * Returns this CPU's MPIDR, affinity levels 0-2.
 *
 * @return The affinity bits of MPIDR_EL1.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_THIS_MPIDR_01}: @p this_mpidr() shall give the affinity of
 *   the calling CPU.
 *   @traced_from{SRQ_HV_CPU_001}
 *   @traces_to{LLRQ_MAIN_THIS_MPIDR_01}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_THIS_MPIDR_01}: @p this_mpidr() shall return MPIDR_EL1
 *   masked with @p{MPIDR_AFFINITY}.
 *   @traced_from{HLRQ_MAIN_THIS_MPIDR_01}
 *
 * @design
 * 1. Return @p{(uint32_t) (read_sysreg(mpidr_el1) & MPIDR_AFFINITY)}.
 *    @llrref{LLRQ_MAIN_THIS_MPIDR_01}
 *
 * @calls
 * None.
 */
static uint32_t this_mpidr(void)
{
    return (uint32_t) (read_sysreg(mpidr_el1) & MPIDR_AFFINITY);
}

/**
 * @funcname hv_arch_cpu_id
 *
 * @description
 * Returns the hardware number of the calling CPU: affinity levels 0 and 1 of
 * its MPIDR.
 *
 * @return The CPU's number.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_ARM64_HV_ARCH_CPU_ID_01}: @p hv_arch_cpu_id() shall give
 *   the hardware number of the calling CPU.
 *   @traced_from{SRQ_HV_CPU_001, SRQ_HV_ERR_003}
 *   @traces_to{LLRQ_MAIN_ARM64_HV_ARCH_CPU_ID_01}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_ARM64_HV_ARCH_CPU_ID_01}: @p hv_arch_cpu_id() shall return
 *   the low 16 bits of the result of @p this_mpidr().
 *   @traced_from{HLRQ_MAIN_ARM64_HV_ARCH_CPU_ID_01}
 *
 * @design
 * 1. Return @p{this_mpidr() & 0xFFFFU}.
 *    @llrref{LLRQ_MAIN_ARM64_HV_ARCH_CPU_ID_01}
 *
 * @calls
 * - this_mpidr()
 */
uint32_t hv_arch_cpu_id(void)
{
    return this_mpidr() & 0xFFFFU;
}

/**
 * @funcname hv_this_cpu
 *
 * @description
 * Returns the CPU structure of the calling CPU, found by its MPIDR (CPU 0
 * before the CPUs are known).
 *
 * @return The calling CPU's structure.
 *
 * @globals
 * @table
 * @row{hv_cpus, hv_cpu_t[HV_MAX_CPUS], The CPUs}
 * @row{hv_nb_cpus, uint32_t, The number of CPUs used}
 * @endtable
 *
 * @locals
 * @table
 * @row{mpidr, uint32_t, This CPU's MPIDR}
 * @row{cpu, hv_cpu_t *, The CPU found (CPU 0 by default)}
 * @row{i, uint32_t, The index of a CPU}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_ARM64_HV_THIS_CPU_01}: @p hv_this_cpu() shall give the CPU
 *   structure of the calling CPU, the first one before the CPUs are known.
 *   @traced_from{SRQ_HV_CPU_001}
 *   @traces_to{LLRQ_MAIN_ARM64_HV_THIS_CPU_01, LLRQ_MAIN_ARM64_HV_THIS_CPU_02}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_ARM64_HV_THIS_CPU_01}: If @p hw_id of one of the
 *   @p hv_nb_cpus CPUs of @p hv_cpus is equal to the result of @p this_mpidr(),
 *   @p hv_this_cpu() shall return the address of the last such CPU.
 *   @traced_from{HLRQ_MAIN_ARM64_HV_THIS_CPU_01}
 * - @llrid{LLRQ_MAIN_ARM64_HV_THIS_CPU_02}: If @p hw_id of none of the
 *   @p hv_nb_cpus CPUs of @p hv_cpus is equal to the result of @p this_mpidr(),
 *   @p hv_this_cpu() shall return the address of @p{hv_cpus[0]}.
 *   @traced_from{HLRQ_MAIN_ARM64_HV_THIS_CPU_01}
 *
 * @design
 * 1. Call @p this_mpidr(), and store the result in @p mpidr.
 *    @llrref{LLRQ_MAIN_ARM64_HV_THIS_CPU_01},
 *    @llrref{LLRQ_MAIN_ARM64_HV_THIS_CPU_02}
 * 2. Set @p cpu to the address of @p{hv_cpus[0]}.
 *    @llrref{LLRQ_MAIN_ARM64_HV_THIS_CPU_02}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p hv_nb_cpus, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_MAIN_ARM64_HV_THIS_CPU_01},
 *    @llrref{LLRQ_MAIN_ARM64_HV_THIS_CPU_02}
 *    1. If @p{hv_cpus[i].hw_id} is equal to @p{mpidr}:
 *       @llrref{LLRQ_MAIN_ARM64_HV_THIS_CPU_01}
 *       1. Set @p cpu to the address of @p{hv_cpus[i]}.
 * 4. Return @p cpu. @llrref{LLRQ_MAIN_ARM64_HV_THIS_CPU_01},
 *    @llrref{LLRQ_MAIN_ARM64_HV_THIS_CPU_02}
 *
 * @calls
 * - this_mpidr()
 */
hv_cpu_t *hv_this_cpu(void)
{
    uint32_t mpidr = this_mpidr();
    hv_cpu_t *cpu = &hv_cpus[0];

    for (uint32_t i = 0U; i < hv_nb_cpus; i++) {
        if (hv_cpus[i].hw_id == mpidr) {
            cpu = &hv_cpus[i];
        }
    }
    return cpu;
}

/**
 * @funcname hv_halt_forever
 *
 * @description
 * Halts this CPU for good (a stopped or parked vCPU, a fatal error): exceptions
 * masked, its virtual timer and its GIC interrupts off.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_ARM64_HV_HALT_FOREVER_01}: @p hv_halt_forever() shall halt
 *   the calling CPU for good, with its exceptions masked, its virtual timer and
 *   its GIC interrupts off.
 *   @traced_from{SRQ_HV_CPU_007, SRQ_HV_ERR_003}
 *   @traces_to{LLRQ_MAIN_ARM64_HV_HALT_FOREVER_01}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_ARM64_HV_HALT_FOREVER_01}: @p hv_halt_forever() shall, in
 *   this order, call @p arm64_mask_all(), write 0 to CNTV_CTL_EL0 and call
 *   @p gic_cpu_off(), and then call @p arm64_wfi() again and again, without
 *   returning.
 *   @traced_from{HLRQ_MAIN_ARM64_HV_HALT_FOREVER_01}
 *
 * @design
 * 1. Call @p arm64_mask_all(). @llrref{LLRQ_MAIN_ARM64_HV_HALT_FOREVER_01}
 * 2. Use the macro @p write_sysreg() with the arguments @p cntv_ctl_el0 and
 *    @p{0U}. @llrref{LLRQ_MAIN_ARM64_HV_HALT_FOREVER_01}
 * 3. Call @p gic_cpu_off(). @llrref{LLRQ_MAIN_ARM64_HV_HALT_FOREVER_01}
 * 4. While @p true is true: @llrref{LLRQ_MAIN_ARM64_HV_HALT_FOREVER_01}
 *    1. Call @p arm64_wfi().
 *
 * @calls
 * - arm64_mask_all()
 * - gic_cpu_off()
 * - arm64_wfi()
 */
void hv_halt_forever(void)
{
    arm64_mask_all();
    write_sysreg(cntv_ctl_el0, 0U);
    gic_cpu_off();
    while (true) {
        arm64_wfi();
    }
}

/**
 * @funcname hv_counter_hz
 *
 * @description
 * Returns the frequency of the system counter.
 *
 * @return CNTFRQ_EL0, Hz.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_HV_COUNTER_HZ_01}: @p hv_counter_hz() shall give the
 *   frequency of the system counter.
 *   @traced_from{SRQ_HV_TMR_005}
 *   @traces_to{LLRQ_MAIN_HV_COUNTER_HZ_01}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_HV_COUNTER_HZ_01}: @p hv_counter_hz() shall return
 *   CNTFRQ_EL0.
 *   @traced_from{HLRQ_MAIN_HV_COUNTER_HZ_01}
 *
 * @design
 * 1. Return @p{read_sysreg(cntfrq_el0)}. @llrref{LLRQ_MAIN_HV_COUNTER_HZ_01}
 *
 * @calls
 * None.
 */
uint64_t hv_counter_hz(void)
{
    return read_sysreg(cntfrq_el0);
}

/**
 * @funcname hv_udelay
 *
 * @description
 * Busy-waits for a number of microseconds, by the system counter.
 *
 * @params
 * @table
 * @row{microseconds, uint64_t, [in] The time to wait.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ticks, uint64_t, The counter ticks to wait}
 * @row{start, uint64_t, The counter at the start}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_HV_UDELAY_01}: @p hv_udelay() shall wait for a number of
 *   microseconds, for the start of the other CPUs.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_MAIN_HV_UDELAY_01}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_HV_UDELAY_01}: @p hv_udelay() shall call @p isb(), read
 *   CNTPCT_EL0, and then call @p arm64_yield() while CNTPCT_EL0 minus that
 *   first value is less than @p microseconds times the result of
 *   @p hv_counter_hz() divided by 1000000.
 *   @traced_from{HLRQ_MAIN_HV_UDELAY_01}
 *
 * @design
 * 1. Set @p ticks to @p{(microseconds * hv_counter_hz()) / 1000000U}.
 *    @llrref{LLRQ_MAIN_HV_UDELAY_01}
 * 2. Call @p isb(). @llrref{LLRQ_MAIN_HV_UDELAY_01}
 * 3. Set @p{start} to @p{read_sysreg(cntpct_el0)}.
 *    @llrref{LLRQ_MAIN_HV_UDELAY_01}
 * 4. While @p{(read_sysreg(cntpct_el0) - start)} is less than @p{ticks}:
 *    @llrref{LLRQ_MAIN_HV_UDELAY_01}
 *    1. Call @p arm64_yield().
 *
 * @calls
 * - hv_counter_hz()
 * - isb()
 * - arm64_yield()
 */
void hv_udelay(uint64_t microseconds)
{
    uint64_t ticks = (microseconds * hv_counter_hz()) / 1000000U;
    uint64_t start;

    isb();
    start = read_sysreg(cntpct_el0);
    while ((read_sysreg(cntpct_el0) - start) < ticks) {
        arm64_yield();
    }
}

/**
 * @funcname hv_el2_exception
 *
 * @description
 * Handles an exception of the hypervisor itself (vectors.S): a fatal error.
 *
 * @params
 * @table
 * @row{kind, uint64_t, [in] The kind of exception: 0 synchronous, 1 IRQ, 2 FIQ,
 *   3 SError.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{kinds, static const char *const[4], The names of the kinds}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_HV_EL2_EXCEPTION_01}: @p hv_el2_exception() shall report
 *   an exception of the hypervisor itself as a fatal error.
 *   @traced_from{SRQ_HV_ERR_003, SRQ_HV_INT_012}
 *   @traces_to{LLRQ_MAIN_HV_EL2_EXCEPTION_01}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_HV_EL2_EXCEPTION_01}: @p hv_el2_exception() shall call
 *   @p hv_printf() once with
 *   @p{"[hv] %%s at EL2: ESR 0x%%lx ELR 0x%%lx FAR 0x%%lx\n"}, the name of the
 *   kind (@p{"synchronous exception"}, @p{"IRQ"}, @p{"FIQ"} or @p{"SError"} for
 *   the low 2 bits of @p kind from 0 to 3) and ESR_EL2, ELR_EL2 and FAR_EL2,
 *   and then @p hv_fatal() with @p{"exception in the hypervisor"}.
 *   @traced_from{HLRQ_MAIN_HV_EL2_EXCEPTION_01}
 *
 * @design
 * 1. Call @p hv_printf() with the arguments
 *    @p{"[hv] %%s at EL2: ESR 0x%%lx ELR 0x%%lx FAR 0x%%lx\n"},
 *    @p{kinds[kind & 3U]}, @p{read_sysreg(esr_el2)}, @p{read_sysreg(elr_el2)}
 *    and @p{read_sysreg(far_el2)}. @llrref{LLRQ_MAIN_HV_EL2_EXCEPTION_01}
 * 2. Call @p hv_fatal() with the argument @p{"exception in the hypervisor"}.
 *    @llrref{LLRQ_MAIN_HV_EL2_EXCEPTION_01}
 *
 * @calls
 * - hv_printf()
 * - hv_fatal()
 */
void hv_el2_exception(uint64_t kind)
{
    static const char *const kinds[4] = {
        "synchronous exception", "IRQ", "FIQ", "SError"
    };

    hv_printf("[hv] %s at EL2: ESR 0x%lx ELR 0x%lx FAR 0x%lx\n",
              kinds[kind & 3U], read_sysreg(esr_el2),
              read_sysreg(elr_el2), read_sysreg(far_el2));
    hv_fatal("exception in the hypervisor");
}

/**
 * @funcname find_cpus
 *
 * @description
 * Lists the MPIDRs of the physical CPUs: this (boot) CPU first, then the others
 * of the device tree.
 *
 * @params
 * @table
 * @row{info, const hv_fdt_info_t *, [in] The device tree information.}
 * @row{mpidrs, uint32_t[HV_MAX_CPUS], [out] Where the MPIDRs are stored.}
 * @endtable
 *
 * @return The number of CPUs.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{boot, uint32_t, This CPU's MPIDR}
 * @row{found, uint32_t, The CPUs of the tree (at most HV_MAX_CPUS)}
 * @row{count, uint32_t, The number of CPUs listed}
 * @row{i, uint32_t, The index of a CPU of the tree}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_ARM64_FIND_CPUS_01}: @p find_cpus() shall list the
 *   affinities of the physical CPUs: the boot CPU first, then the others of the
 *   device tree.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_MAIN_ARM64_FIND_CPUS_01, LLRQ_MAIN_ARM64_FIND_CPUS_02,
 *     LLRQ_MAIN_ARM64_FIND_CPUS_03, LLRQ_MAIN_ARM64_FIND_CPUS_04}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_ARM64_FIND_CPUS_01}: @p find_cpus() shall store the result
 *   of @p this_mpidr() in @p{mpidrs[0]}.
 *   @traced_from{HLRQ_MAIN_ARM64_FIND_CPUS_01}
 * - @llrid{LLRQ_MAIN_ARM64_FIND_CPUS_02}: If one of the first @p nb_cpus
 *   affinities of @p info, at most @p{HV_MAX_CPUS} of them, is not the result
 *   of @p this_mpidr() and fewer than @p{HV_MAX_CPUS} elements of @p mpidrs are
 *   stored, @p find_cpus() shall store it in the next free element of
 *   @p mpidrs, in the order of @p info.
 *   @traced_from{HLRQ_MAIN_ARM64_FIND_CPUS_01}
 * - @llrid{LLRQ_MAIN_ARM64_FIND_CPUS_03}: If one of the first @p nb_cpus
 *   affinities of @p info is the result of @p this_mpidr(), @p find_cpus()
 *   shall not store it again.
 *   @traced_from{HLRQ_MAIN_ARM64_FIND_CPUS_01}
 * - @llrid{LLRQ_MAIN_ARM64_FIND_CPUS_04}: @p find_cpus() shall return the
 *   number of elements of @p mpidrs that it stored.
 *   @traced_from{HLRQ_MAIN_ARM64_FIND_CPUS_01}
 *
 * @design
 * 1. Call @p this_mpidr(), and store the result in @p boot.
 *    @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_01},
 *    @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_02},
 *    @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_03}
 * 2. Set @p count to @p{1U}. @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_04}
 * 3. If @p{info->nb_cpus} is less than @p{HV_MAX_CPUS}:
 *    @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_02}
 *    1. Set @p found to @p{info->nb_cpus}.
 * 4. Otherwise: @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_02}
 *    1. Set @p found to @p{HV_MAX_CPUS}.
 * 5. Set @p{mpidrs[0]} to @p boot. @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_01}
 * 6. Set @p i to @p{0U}; then while @p i is less than @p found and @p count is
 *    less than @p{HV_MAX_CPUS}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_02},
 *    @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_03}
 *    1. If @p{info->mpidr[i]} is not equal to @p{boot}:
 *       1. Set @p{mpidrs[count]} to @p{info->mpidr[i]}.
 *       2. Increment @p count.
 * 7. Return @p count. @llrref{LLRQ_MAIN_ARM64_FIND_CPUS_04}
 *
 * @calls
 * - this_mpidr()
 */
static uint32_t find_cpus(const hv_fdt_info_t *info,
                          uint32_t mpidrs[HV_MAX_CPUS])
{
    uint32_t boot = this_mpidr();
    uint32_t found;
    uint32_t count = 1U;

    if (info->nb_cpus < HV_MAX_CPUS) {
        found = info->nb_cpus;
    } else {
        found = HV_MAX_CPUS;
    }

    mpidrs[0] = boot;
    for (uint32_t i = 0U; (i < found) && (count < HV_MAX_CPUS); i++) {
        if (info->mpidr[i] != boot) {
            mpidrs[count] = info->mpidr[i];
            count++;
        }
    }
    return count;
}

/**
 * @funcname ecam_mapped
 *
 * @description
 * Tells whether the PCI configuration space is in one GiB that the EL2 map
 * covers (the devices' or the high ECAM's).
 *
 * @params
 * @table
 * @row{info, const hv_fdt_info_t *, [in] The device tree information.}
 * @endtable
 *
 * @return true if the ECAM can be accessed.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{first, uint64_t, The GiB of its start}
 * @row{last, uint64_t, The GiB of its end}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_ECAM_MAPPED_01}: If the PCI configuration space lies in
 *   one GiB that the hypervisor maps, @p ecam_mapped() shall return true.
 *   @traced_from{SRQ_HV_CON_006}
 *   @traces_to{LLRQ_MAIN_ECAM_MAPPED_01}
 * - @hlrid{HLRQ_MAIN_ECAM_MAPPED_02}: If there is no PCI configuration space,
 *   or it does not lie in one GiB that the hypervisor maps, @p ecam_mapped()
 *   shall return false.
 *   @traced_from{SRQ_HV_CON_006}
 *   @traces_to{LLRQ_MAIN_ECAM_MAPPED_02}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_ECAM_MAPPED_01}: If @p ecam_size of @p info is not 0, the
 *   first and the last byte of the PCI configuration space are in the same GiB,
 *   and that GiB is @p{GIB_DEVICES} or @p{GIB_HIGH_ECAM}, @p ecam_mapped()
 *   shall return true.
 *   @traced_from{HLRQ_MAIN_ECAM_MAPPED_01}
 * - @llrid{LLRQ_MAIN_ECAM_MAPPED_02}: If @p ecam_size of @p info is 0, or the
 *   first and the last byte of the PCI configuration space are in different
 *   GiBs, or their GiB is neither @p{GIB_DEVICES} nor @p{GIB_HIGH_ECAM},
 *   @p ecam_mapped() shall return false.
 *   @traced_from{HLRQ_MAIN_ECAM_MAPPED_02}
 *
 * @design
 * 1. Set @p first to @p{info->ecam_base >> GIB_SHIFT}.
 *    @llrref{LLRQ_MAIN_ECAM_MAPPED_01}, @llrref{LLRQ_MAIN_ECAM_MAPPED_02}
 * 2. Set @p last to
 *    @p{((info->ecam_base + info->ecam_size) - 1U) >> GIB_SHIFT}.
 *    @llrref{LLRQ_MAIN_ECAM_MAPPED_01}, @llrref{LLRQ_MAIN_ECAM_MAPPED_02}
 * 3. Return @p{(info->ecam_size != 0U) && (first == last) && ((first ==
 *    GIB_DEVICES) ||} @p{(first == GIB_HIGH_ECAM))}.
 *    @llrref{LLRQ_MAIN_ECAM_MAPPED_01}, @llrref{LLRQ_MAIN_ECAM_MAPPED_02}
 *
 * @calls
 * None.
 */
static bool ecam_mapped(const hv_fdt_info_t *info)
{
    uint64_t first = info->ecam_base >> GIB_SHIFT;
    uint64_t last = ((info->ecam_base + info->ecam_size) - 1U) >> GIB_SHIFT;

    return (info->ecam_size != 0U) && (first == last)
           && ((first == GIB_DEVICES) || (first == GIB_HIGH_ECAM));
}

/**
 * @funcname find_serial_ports
 *
 * @description
 * Records the host's serial ports, then starts the console: COM2 if QEMU made
 * the second PL011, the PCI 16550s. Stops (on COM1) if the console's port is
 * missing.
 *
 * @params
 * @table
 * @row{info, const hv_fdt_info_t *, [in] The device tree information.}
 * @endtable
 *
 * @globals
 * @table
 * @row{hv_console_port, const uint16_t, The hypervisor console's port
 *   (generated configuration)}
 * @endtable
 *
 * @locals
 * @table
 * @row{console, uint16_t, The console's port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_FIND_SERIAL_PORTS_01}: @p find_serial_ports() shall record
 *   the serial ports of the host (the second PL011 if QEMU made it, the PCI
 *   16550s) and start the console of the hypervisor.
 *   @traced_from{SRQ_HV_CON_006, SRQ_HV_CON_001}
 *   @traces_to{LLRQ_MAIN_FIND_SERIAL_PORTS_01, LLRQ_MAIN_FIND_SERIAL_PORTS_02,
 *     LLRQ_MAIN_FIND_SERIAL_PORTS_04}
 * - @hlrid{HLRQ_MAIN_FIND_SERIAL_PORTS_02}: @p find_serial_ports() shall stop
 *   the hypervisor, with a message on COM1, if the port of its console does not
 *   exist.
 *   @traced_from{SRQ_HV_ERR_004}
 *   @traces_to{LLRQ_MAIN_FIND_SERIAL_PORTS_03}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_FIND_SERIAL_PORTS_01}: If and only if @p uart1 of @p info
 *   is true, @p find_serial_ports() shall call @p hv_uart_add() once with
 *   @p{HV_PORT_COM2}, @p{HV_HOST_UART1} and true.
 *   @traced_from{HLRQ_MAIN_FIND_SERIAL_PORTS_01}
 * - @llrid{LLRQ_MAIN_FIND_SERIAL_PORTS_02}: If and only if @p ecam_mapped()
 *   returns true for @p info, @p find_serial_ports() shall call
 *   @p pci_find_serial_ports() once with @p ecam_base and @p ecam_size of
 *   @p info.
 *   @traced_from{HLRQ_MAIN_FIND_SERIAL_PORTS_01}
 * - @llrid{LLRQ_MAIN_FIND_SERIAL_PORTS_03}: If @p hv_console_port is not
 *   @p{HV_PORT_NONE} and @p hv_uart_present() returns false for it,
 *   @p find_serial_ports() shall call, in this order, @p hv_console_init() with
 *   @p{HV_PORT_COM1}, @p hv_printf() with
 *   @p{"\n[hv] %%s, the hypervisor's console, doesn't exist\n"} and the result
 *   of @p hv_port_name() for the port, and @p hv_fatal() with
 *   @p{"the console port is missing"}.
 *   @traced_from{HLRQ_MAIN_FIND_SERIAL_PORTS_02}
 * - @llrid{LLRQ_MAIN_FIND_SERIAL_PORTS_04}: If @p hv_console_port is
 *   @p{HV_PORT_NONE}, or @p hv_uart_present() returns true for it,
 *   @p find_serial_ports() shall call @p hv_console_init() once with
 *   @p hv_console_port.
 *   @traced_from{HLRQ_MAIN_FIND_SERIAL_PORTS_01}
 *
 * @design
 * 1. Set @p console to @p hv_console_port.
 *    @llrref{LLRQ_MAIN_FIND_SERIAL_PORTS_03},
 *    @llrref{LLRQ_MAIN_FIND_SERIAL_PORTS_04}
 * 2. If @p{info->uart1} is true: @llrref{LLRQ_MAIN_FIND_SERIAL_PORTS_01}
 *    1. Call @p hv_uart_add() with the arguments @p{HV_PORT_COM2},
 *       @p{HV_HOST_UART1} and @p true.
 * 3. If @p{ecam_mapped(info)} is true: @llrref{LLRQ_MAIN_FIND_SERIAL_PORTS_02}
 *    1. Call @p pci_find_serial_ports() with the arguments @p{info->ecam_base}
 *       and @p{info->ecam_size}.
 * 4. If @p console is not equal to @p{HV_PORT_NONE} and
 *    @p{hv_uart_present(console)} is false:
 *    @llrref{LLRQ_MAIN_FIND_SERIAL_PORTS_03}
 *    1. Call @p hv_console_init() with the argument @p{HV_PORT_COM1}.
 *    2. Call @p hv_printf() with the arguments
 *       @p{"\n[hv] %%s, the hypervisor's console, doesn't exist\n"} and
 *       @p{hv_port_name(console)}.
 *    3. Call @p hv_fatal() with the argument @p{"the console port is missing"}.
 * 5. Call @p hv_console_init() with the argument @p console.
 *    @llrref{LLRQ_MAIN_FIND_SERIAL_PORTS_04}
 *
 * @calls
 * - hv_uart_add()
 * - ecam_mapped()
 * - pci_find_serial_ports()
 * - hv_uart_present()
 * - hv_console_init()
 * - hv_printf()
 * - hv_port_name()
 * - hv_fatal()
 */
static void find_serial_ports(const hv_fdt_info_t *info)
{
    uint16_t console = hv_console_port;

    if (info->uart1) {
        hv_uart_add(HV_PORT_COM2, HV_HOST_UART1, true);
    }
    if (ecam_mapped(info)) {
        pci_find_serial_ports(info->ecam_base, info->ecam_size);
    }
    if ((console != HV_PORT_NONE) && !hv_uart_present(console)) {
        // Tell it on COM1, the only port surely there.
        hv_console_init(HV_PORT_COM1);
        hv_printf("\n[hv] %s, the hypervisor's console, doesn't exist\n",
                  hv_port_name(console));
        hv_fatal("the console port is missing");
    }
    hv_console_init(console);
}

/**
 * @funcname check_gic
 *
 * @description
 * Checks that the GIC is a GICv2 with the virtualization extensions; stops with
 * the QEMU option otherwise.
 *
 * @params
 * @table
 * @row{info, const hv_fdt_info_t *, [in] The device tree information.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_CHECK_GIC_01}: @p check_gic() shall stop the hypervisor,
 *   with the QEMU option, if the interrupt controller is not a GICv2 with the
 *   virtualization extensions.
 *   @traced_from{SRQ_HV_BOOT_003, SRQ_HV_BOOT_008, SRQ_HV_GEN_002}
 *   @traces_to{LLRQ_MAIN_CHECK_GIC_01, LLRQ_MAIN_CHECK_GIC_02,
 *     LLRQ_MAIN_CHECK_GIC_03}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_CHECK_GIC_01}: If @p gic_v2 of @p info is false,
 *   @p check_gic() shall call @p hv_fatal() with
 *   @p{"a GICv2 is needed (QEMU: -machine virt,gic-version=2)"}.
 *   @traced_from{HLRQ_MAIN_CHECK_GIC_01}
 * - @llrid{LLRQ_MAIN_CHECK_GIC_02}: If @p gic_v2 of @p info is true, and
 *   @p gic_regs is less than 4 or @p gicv_size is less than
 *   @p{HV_GUEST_GICC_SIZE}, @p check_gic() shall call @p hv_fatal() with
 *   @p{"the GIC has no virtualization extensions (QEMU: -machine
 *   virt,virtualization=on)"}.
 *   @traced_from{HLRQ_MAIN_CHECK_GIC_01}
 * - @llrid{LLRQ_MAIN_CHECK_GIC_03}: If @p gic_v2 of @p info is true,
 *   @p gic_regs is 4 or more and @p gicv_size is not less than
 *   @p{HV_GUEST_GICC_SIZE}, @p check_gic() shall return without calling
 *   @p hv_fatal().
 *   @traced_from{HLRQ_MAIN_CHECK_GIC_01}
 *
 * @design
 * 1. If @p{info->gic_v2} is false: @llrref{LLRQ_MAIN_CHECK_GIC_01},
 *    @llrref{LLRQ_MAIN_CHECK_GIC_03}
 *    1. Call @p hv_fatal() with the argument
 *       @p{"a GICv2 is needed (QEMU: -machine virt,gic-version=2)"}.
 * 2. If @p{info->gic_regs} is less than @p{4U} or @p{info->gicv_size} is less
 *    than @p{HV_GUEST_GICC_SIZE}: @llrref{LLRQ_MAIN_CHECK_GIC_02},
 *    @llrref{LLRQ_MAIN_CHECK_GIC_03}
 *    1. Call @p hv_fatal() with the argument
 *       @p{"the GIC has no virtualization extensions "}
 *       @p{"(QEMU: -machine virt,virtualization=on)"}.
 *
 * @calls
 * - hv_fatal()
 */
static void check_gic(const hv_fdt_info_t *info)
{
    if (!info->gic_v2) {
        hv_fatal("a GICv2 is needed (QEMU: -machine virt,gic-version=2)");
    }
    if ((info->gic_regs < 4U) || (info->gicv_size < HV_GUEST_GICC_SIZE)) {
        hv_fatal("the GIC has no virtualization extensions "
                 "(QEMU: -machine virt,virtualization=on)");
    }
}

/**
 * @funcname hv_main
 *
 * @description
 * Start-up on the boot CPU, called by entry.S at EL2 with the MMU off: turns
 * the MMU on, reads the device tree, finds the serial ports, checks the image,
 * GIC, CPUs and RAM, sets up the VMs, starts the other CPUs and runs its own
 * vCPU. Doesn't return.
 *
 * @globals
 * @table
 * @row{hv_nb_vms, const uint32_t, The number of VMs}
 * @row{hv_cpus, hv_cpu_t[HV_MAX_CPUS], The CPUs}
 * @endtable
 *
 * @locals
 * @table
 * @row{info, hv_fdt_info_t, The device tree information}
 * @row{mpidrs, uint32_t[HV_MAX_CPUS], The MPIDRs of the CPUs}
 * @row{needed, uint32_t, The number of CPUs the VMs need}
 * @row{available, uint32_t, The number of CPUs of the machine}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_ARM64_HV_MAIN_01}: @p hv_main() shall start the hypervisor
 *   on the boot CPU: turn the MMU on, read the device tree, find the serial
 *   ports and start the console, report, check the image and the GIC, find the
 *   CPUs, set up the VMs, start the other CPUs and run its own vCPU, in this
 *   order.
 *   @traced_from{SRQ_HV_BOOT_002, SRQ_HV_BOOT_005, SRQ_HV_BOOT_009,
 *     SRQ_HV_BOOT_006, SRQ_HV_BOOT_001}
 *   @traces_to{LLRQ_MAIN_ARM64_HV_MAIN_01, LLRQ_MAIN_ARM64_HV_MAIN_03,
 *     LLRQ_MAIN_ARM64_HV_MAIN_06}
 * - @hlrid{HLRQ_MAIN_ARM64_HV_MAIN_02}: @p hv_main() shall stop with a message
 *   if there is no device tree, or the configuration needs no or too many CPUs,
 *   or more than the computer has.
 *   @traced_from{SRQ_HV_BOOT_004, SRQ_HV_CPU_008, SRQ_HV_CFG_003}
 *   @traces_to{LLRQ_MAIN_ARM64_HV_MAIN_02, LLRQ_MAIN_ARM64_HV_MAIN_04,
 *     LLRQ_MAIN_ARM64_HV_MAIN_05}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_ARM64_HV_MAIN_01}: @p hv_main() shall call, in this order,
 *   @p hv_mmu_init(), @p hv_uart_add() with @p{HV_PORT_COM1}, @p{HV_HOST_UART0}
 *   and true, and @p fdt_read() with @p{HV_HOST_RAM_BASE}.
 *   @traced_from{HLRQ_MAIN_ARM64_HV_MAIN_01}
 * - @llrid{LLRQ_MAIN_ARM64_HV_MAIN_02}: If @p fdt_read() returns false,
 *   @p hv_main() shall call @p hv_console_init() with @p{HV_PORT_COM1} and then
 *   @p hv_fatal() with @p{"no device tree from QEMU at 0x40000000"}.
 *   @traced_from{HLRQ_MAIN_ARM64_HV_MAIN_02}
 * - @llrid{LLRQ_MAIN_ARM64_HV_MAIN_03}: If @p fdt_read() returns true,
 *   @p hv_main() shall, in this order, call @p find_serial_ports(), call
 *   @p hv_printf() with
 *   @p{"\n[hv] JetOS hypervisor (arm64): %%u VM(s), %%u CPU(s)\n"},
 *   @p hv_nb_vms and the result of @p hv_cpus_needed(), call
 *   @p hv_image_check(), @p check_gic() and @p gic_init(), call @p hv_printf()
 *   with @p{"[hv] GICv2 with virtualization, %%u list registers; counter %%lu
 *   kHz\n"}, the result of @p gic_list_registers() and the result of
 *   @p hv_counter_hz() divided by 1000, and call @p hv_printf() with
 *   @p{"[hv] %%lu MiB of RAM, %%u CPU(s)\n"}, the size of the RAM of the device
 *   tree shifted right by 20 and the result of @p find_cpus().
 *   @traced_from{HLRQ_MAIN_ARM64_HV_MAIN_01}
 * - @llrid{LLRQ_MAIN_ARM64_HV_MAIN_04}: If the result of @p hv_cpus_needed() is
 *   0 or more than @p{HV_MAX_CPUS}, @p hv_main() shall call @p hv_fatal() with
 *   @p{"bad number of CPUs in the configuration"}.
 *   @traced_from{HLRQ_MAIN_ARM64_HV_MAIN_02}
 * - @llrid{LLRQ_MAIN_ARM64_HV_MAIN_05}: If the result of @p hv_cpus_needed() is
 *   from 1 to @p{HV_MAX_CPUS} and the result of @p find_cpus() is less than it,
 *   @p hv_main() shall call @p hv_printf() with
 *   @p{"[hv] the VMs need %%u CPUs (QEMU: -smp %%u)\n"} and the number needed
 *   twice, and then @p hv_fatal() with @p{"not enough CPUs"}.
 *   @traced_from{HLRQ_MAIN_ARM64_HV_MAIN_02}
 * - @llrid{LLRQ_MAIN_ARM64_HV_MAIN_06}: If the result of @p hv_cpus_needed() is
 *   from 1 to @p{HV_MAX_CPUS} and is not more than the result of
 *   @p find_cpus(), @p hv_main() shall call, in this order, @p hv_assign_cpus()
 *   with the affinities found, @p hv_vms_init() with the base and the end of
 *   the RAM of the device tree, @p hv_smp_start() and @p hv_cpu_main() with
 *   @p{hv_cpus[0]}.
 *   @traced_from{HLRQ_MAIN_ARM64_HV_MAIN_01}
 *
 * @design
 * 1. Call @p hv_cpus_needed(), and store the result in @p needed.
 *    @llrref{LLRQ_MAIN_ARM64_HV_MAIN_03}, @llrref{LLRQ_MAIN_ARM64_HV_MAIN_04},
 *    @llrref{LLRQ_MAIN_ARM64_HV_MAIN_05}, @llrref{LLRQ_MAIN_ARM64_HV_MAIN_06}
 * 2. Call @p hv_mmu_init(). @llrref{LLRQ_MAIN_ARM64_HV_MAIN_01}
 * 3. Call @p hv_uart_add() with the arguments @p{HV_PORT_COM1},
 *    @p{HV_HOST_UART0} and @p true. @llrref{LLRQ_MAIN_ARM64_HV_MAIN_01}
 * 4. If @p{fdt_read(HV_HOST_RAM_BASE, &info)} is false:
 *    @llrref{LLRQ_MAIN_ARM64_HV_MAIN_01}, @llrref{LLRQ_MAIN_ARM64_HV_MAIN_02}
 *    1. Call @p hv_console_init() with the argument @p{HV_PORT_COM1}.
 *    2. Call @p hv_fatal() with the argument
 *       @p{"no device tree from QEMU at 0x40000000"}.
 * 5. Call @p find_serial_ports() with the address of @p info.
 *    @llrref{LLRQ_MAIN_ARM64_HV_MAIN_03}
 * 6. Call @p hv_printf() with the arguments
 *    @p{"\n[hv] JetOS hypervisor (arm64): %%u VM(s), %%u CPU(s)\n"},
 *    @p hv_nb_vms and @p needed. @llrref{LLRQ_MAIN_ARM64_HV_MAIN_03}
 * 7. Call @p hv_image_check(). @llrref{LLRQ_MAIN_ARM64_HV_MAIN_03}
 * 8. Call @p check_gic() with the address of @p info.
 *    @llrref{LLRQ_MAIN_ARM64_HV_MAIN_03}
 * 9. Call @p gic_init() with the address of @p info.
 *    @llrref{LLRQ_MAIN_ARM64_HV_MAIN_03}
 * 10. Call @p hv_printf() with the arguments
 *     @p{"[hv] GICv2 with virtualization, %%u list registers; "}
 *     @p{"counter %%lu kHz\n"}, @p gic_list_registers() and
 *     @p{hv_counter_hz() / 1000U}. @llrref{LLRQ_MAIN_ARM64_HV_MAIN_03}
 * 11. Call @p find_cpus() with the arguments the address of @p info and
 *     @p mpidrs, and store the result in @p available.
 *     @llrref{LLRQ_MAIN_ARM64_HV_MAIN_03}
 * 12. Call @p hv_printf() with the arguments
 *     @p{"[hv] %%lu MiB of RAM, %%u CPU(s)\n"}, @p{info.ram_size >> 20} and
 *     @p available. @llrref{LLRQ_MAIN_ARM64_HV_MAIN_03}
 * 13. If @p needed is equal to @p{0U} or @p needed is greater than
 *     @p{HV_MAX_CPUS}: @llrref{LLRQ_MAIN_ARM64_HV_MAIN_04}
 *     1. Call @p hv_fatal() with the argument
 *        @p{"bad number of CPUs in the configuration"}.
 * 14. If @p available is less than @p{needed}:
 *     @llrref{LLRQ_MAIN_ARM64_HV_MAIN_05}
 *     1. Call @p hv_printf() with the arguments
 *        @p{"[hv] the VMs need %%u CPUs (QEMU: -smp %%u)\n"}, @p needed and
 *        @p needed.
 *     2. Call @p hv_fatal() with the argument @p{"not enough CPUs"}.
 * 15. Call @p hv_assign_cpus() with the argument @p mpidrs.
 *     @llrref{LLRQ_MAIN_ARM64_HV_MAIN_06}
 * 16. Call @p hv_vms_init() with the arguments @p info.ram_base and
 *     @p{info.ram_base + info.ram_size}. @llrref{LLRQ_MAIN_ARM64_HV_MAIN_06}
 * 17. Call @p hv_smp_start(). @llrref{LLRQ_MAIN_ARM64_HV_MAIN_06}
 * 18. Call @p hv_cpu_main() with the address of @p{hv_cpus[0]}.
 *     @llrref{LLRQ_MAIN_ARM64_HV_MAIN_06}
 *
 * @calls
 * - hv_cpus_needed()
 * - hv_mmu_init()
 * - hv_uart_add()
 * - fdt_read()
 * - hv_console_init()
 * - hv_fatal()
 * - find_serial_ports()
 * - hv_printf()
 * - hv_image_check()
 * - check_gic()
 * - gic_init()
 * - gic_list_registers()
 * - hv_counter_hz()
 * - find_cpus()
 * - hv_assign_cpus()
 * - hv_vms_init()
 * - hv_smp_start()
 * - hv_cpu_main()
 */
void hv_main(void)
{
    hv_fdt_info_t info;
    uint32_t mpidrs[HV_MAX_CPUS];
    uint32_t needed = hv_cpus_needed();
    uint32_t available;

    hv_mmu_init();
    hv_uart_add(HV_PORT_COM1, HV_HOST_UART0, true);
    if (!fdt_read(HV_HOST_RAM_BASE, &info)) {
        hv_console_init(HV_PORT_COM1);
        hv_fatal("no device tree from QEMU at 0x40000000");
    }
    find_serial_ports(&info);
    hv_printf("\n[hv] JetOS hypervisor (arm64): %u VM(s), %u CPU(s)\n",
              hv_nb_vms, needed);

    // The image must be the one the build made (stops if not).
    hv_image_check();

    check_gic(&info);
    gic_init(&info);
    hv_printf("[hv] GICv2 with virtualization, %u list registers; "
              "counter %lu kHz\n", gic_list_registers(),
              hv_counter_hz() / 1000U);

    // The machine must have the CPUs and the RAM the VMs need.
    available = find_cpus(&info, mpidrs);
    hv_printf("[hv] %lu MiB of RAM, %u CPU(s)\n", info.ram_size >> 20,
              available);
    if ((needed == 0U) || (needed > HV_MAX_CPUS)) {
        hv_fatal("bad number of CPUs in the configuration");
    }
    if (available < needed) {
        hv_printf("[hv] the VMs need %u CPUs (QEMU: -smp %u)\n",
                  needed, needed);
        hv_fatal("not enough CPUs");
    }
    hv_assign_cpus(mpidrs);
    hv_vms_init(info.ram_base, info.ram_base + info.ram_size);

    // Start the other CPUs, then run the vCPU of this one.
    hv_smp_start();
    hv_cpu_main(&hv_cpus[0]);
}

/**
 * @funcname hv_ap_main
 *
 * @description
 * Start-up of the other CPUs, called by entry.S with the MMU on: tells the boot
 * CPU that it runs, then runs its vCPU. Doesn't return.
 *
 * @params
 * @table
 * @row{index, uint64_t, [in] The index of the CPU (the CPU_ON context ID).}
 * @endtable
 *
 * @globals
 * @table
 * @row{hv_cpus, hv_cpu_t[HV_MAX_CPUS], The CPUs}
 * @endtable
 *
 * @locals
 * @table
 * @row{cpu, hv_cpu_t *, This CPU}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MAIN_ARM64_HV_AP_MAIN_01}: @p hv_ap_main() shall start another
 *   CPU: tell the boot CPU that it runs, and run its vCPU.
 *   @traced_from{SRQ_HV_CPU_002, SRQ_HV_CPU_003, SRQ_HV_CPU_009}
 *   @traces_to{LLRQ_MAIN_ARM64_HV_AP_MAIN_01}
 *
 * @llr
 * - @llrid{LLRQ_MAIN_ARM64_HV_AP_MAIN_01}: @p hv_ap_main() shall, in this
 *   order, call @p arm64_dmb_ish(), set @p online of @p{hv_cpus[index]} to 1
 *   and call @p hv_cpu_main() with @p{hv_cpus[index]}.
 *   @traced_from{HLRQ_MAIN_ARM64_HV_AP_MAIN_01}
 *
 * @design
 * 1. Set @p cpu to the address of @p{hv_cpus[index]}.
 *    @llrref{LLRQ_MAIN_ARM64_HV_AP_MAIN_01}
 * 2. Call @p arm64_dmb_ish(). @llrref{LLRQ_MAIN_ARM64_HV_AP_MAIN_01}
 * 3. Set @p{cpu->online} to @p{1U}. @llrref{LLRQ_MAIN_ARM64_HV_AP_MAIN_01}
 * 4. Call @p hv_cpu_main() with the argument @p cpu.
 *    @llrref{LLRQ_MAIN_ARM64_HV_AP_MAIN_01}
 *
 * @calls
 * - arm64_dmb_ish()
 * - hv_cpu_main()
 */
void hv_ap_main(uint64_t index)
{
    hv_cpu_t *cpu = &hv_cpus[index];

    // Tell the boot CPU (waiting in hv_smp_start()) that this one runs.
    arm64_dmb_ish();
    cpu->online = 1U;
    hv_cpu_main(cpu);
}
