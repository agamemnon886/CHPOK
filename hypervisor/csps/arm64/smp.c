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
 * hypervisor/arch/arm64/smp.c (the code of the processor architecture is in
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
 * Start-up of the other CPUs: each one is started with PSCI CPU_ON at
 * hv_secondary_entry (entry.S), with its index as the context ID, and must
 * come online within a second.
 */

#include <arch/internal.h>

/**
 * @funcname wait_online
 *
 * @description
 * Waits up to a time for a CPU to come online.
 *
 * @params
 * @table
 * @row{cpu, const hv_cpu_t *, [in] The CPU.}
 * @row{microseconds, uint64_t, [in] The longest wait.}
 * @endtable
 *
 * @return true if the CPU came online.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{waited, uint64_t, The time waited so far, in microseconds}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SMP_ARM64_WAIT_ONLINE_01}: If a CPU comes online within the
 *   time given, @p wait_online() shall return true.
 *   @traced_from{SRQ_HV_CPU_002, SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_SMP_ARM64_WAIT_ONLINE_01, LLRQ_SMP_ARM64_WAIT_ONLINE_02}
 * - @hlrid{HLRQ_SMP_ARM64_WAIT_ONLINE_02}: If a CPU does not come online within
 *   the time given, @p wait_online() shall return false.
 *   @traced_from{SRQ_HV_CPU_002, SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_SMP_ARM64_WAIT_ONLINE_01, LLRQ_SMP_ARM64_WAIT_ONLINE_02}
 *
 * @llr
 * - @llrid{LLRQ_SMP_ARM64_WAIT_ONLINE_01}: @p wait_online() shall call
 *   @p hv_udelay() with 10 while @p online of the CPU is 0 and the microseconds
 *   waited, 10 for each call, are fewer than @p microseconds.
 *   @traced_from{HLRQ_SMP_ARM64_WAIT_ONLINE_01, HLRQ_SMP_ARM64_WAIT_ONLINE_02}
 * - @llrid{LLRQ_SMP_ARM64_WAIT_ONLINE_02}: @p wait_online() shall then return
 *   true if @p online of the CPU is not 0, and false if it is 0.
 *   @traced_from{HLRQ_SMP_ARM64_WAIT_ONLINE_01, HLRQ_SMP_ARM64_WAIT_ONLINE_02}
 *
 * @design
 * 1. Set @p waited to @p{0U}. @llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_01}
 * 2. While @p{cpu->online} is equal to @p{0U} and @p waited is less than
 *    @p{microseconds}: @llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_01}
 *    1. Call @p hv_udelay() with the argument @p{10U}.
 *    2. Add @p{10U} to @p waited.
 * 3. Return @p{cpu->online != 0U}. @llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_02}
 *
 * @calls
 * - hv_udelay()
 */
static bool wait_online(const hv_cpu_t *cpu, uint64_t microseconds)
{
    uint64_t waited = 0U;

    while ((cpu->online == 0U) && (waited < microseconds)) {
        hv_udelay(10U);
        waited += 10U;
    }
    return cpu->online != 0U;
}

/**
 * @funcname hv_smp_start
 *
 * @description
 * Starts the CPUs 1 to hv_nb_cpus - 1 by their MPIDRs, one after another. Stops
 * the hypervisor if one doesn't start.
 *
 * @globals
 * @table
 * @row{hv_cpus, hv_cpu_t[HV_MAX_CPUS], The CPUs}
 * @row{hv_nb_cpus, uint32_t, The number of CPUs used}
 * @endtable
 *
 * @locals
 * @table
 * @row{entry, uint64_t, The physical address of hv_secondary_entry}
 * @row{i, uint32_t, The index of the CPU}
 * @row{cpu, const hv_cpu_t *, The CPU being started}
 * @row{result, int64_t, The PSCI result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SMP_ARM64_HV_SMP_START_01}: @p hv_smp_start() shall start the
 *   other physical CPUs that the VMs need, one after another, by the PSCI call
 *   CPU_ON.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_SMP_ARM64_HV_SMP_START_01, LLRQ_SMP_ARM64_HV_SMP_START_02,
 *     LLRQ_SMP_ARM64_HV_SMP_START_05}
 * - @hlrid{HLRQ_SMP_ARM64_HV_SMP_START_02}: @p hv_smp_start() shall stop with a
 *   message if a CPU does not start.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_SMP_ARM64_HV_SMP_START_03, LLRQ_SMP_ARM64_HV_SMP_START_04}
 *
 * @llr
 * - @llrid{LLRQ_SMP_ARM64_HV_SMP_START_01}: @p hv_smp_start() shall set
 *   @p online of @p{hv_cpus[0]} to 1.
 *   @traced_from{HLRQ_SMP_ARM64_HV_SMP_START_01}
 * - @llrid{LLRQ_SMP_ARM64_HV_SMP_START_02}: For each CPU @p i from 1 to
 *   @p hv_nb_cpus minus 1, in order, @p hv_smp_start() shall call
 *   @p psci_host_cpu_on() once with @p hw_id of the CPU, the address of
 *   @p hv_secondary_entry and @p i.
 *   @traced_from{HLRQ_SMP_ARM64_HV_SMP_START_01}
 * - @llrid{LLRQ_SMP_ARM64_HV_SMP_START_03}: If @p psci_host_cpu_on() returns a
 *   value other than 0, @p hv_smp_start() shall call @p hv_printf() with
 *   @p{"[hv] CPU %%u (MPIDR 0x%%x): PSCI CPU_ON failed (%%ld)\n"}, @p i,
 *   @p hw_id of the CPU and that value, and then @p hv_fatal() with
 *   @p{"CPU start-up failed"}.
 *   @traced_from{HLRQ_SMP_ARM64_HV_SMP_START_02}
 * - @llrid{LLRQ_SMP_ARM64_HV_SMP_START_04}: If @p psci_host_cpu_on() returns 0
 *   and @p wait_online() returns false for the CPU and @p{START_TIMEOUT_US},
 *   @p hv_smp_start() shall call @p hv_printf() with
 *   @p{"[hv] CPU %%u (MPIDR 0x%%x) doesn't start\n"}, @p i and @p hw_id of the
 *   CPU, and then @p hv_fatal() with @p{"CPU start-up failed"}.
 *   @traced_from{HLRQ_SMP_ARM64_HV_SMP_START_02}
 * - @llrid{LLRQ_SMP_ARM64_HV_SMP_START_05}: If @p psci_host_cpu_on() returns 0
 *   and @p wait_online() returns true for the CPU and @p{START_TIMEOUT_US},
 *   @p hv_smp_start() shall go on with the next CPU, without calling
 *   @p hv_fatal().
 *   @traced_from{HLRQ_SMP_ARM64_HV_SMP_START_01}
 *
 * @design
 * 1. Set @p entry to @p{(uint64_t) (uintptr_t) &hv_secondary_entry}.
 *    @llrref{LLRQ_SMP_ARM64_HV_SMP_START_02}
 * 2. Set @p{hv_cpus[0].online} to @p{1U}.
 *    @llrref{LLRQ_SMP_ARM64_HV_SMP_START_01}
 * 3. Set @p i to @p{1U}; then while @p i is less than @p hv_nb_cpus, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_SMP_ARM64_HV_SMP_START_02}
 *    1. Set @p cpu to the address of @p{hv_cpus[i]}.
 *    2. Call @p psci_host_cpu_on() with the arguments @p{cpu->hw_id}, @p entry
 *       and @p i, and store the result in @p result.
 *    3. If @p result is not equal to @p 0:
 *       @llrref{LLRQ_SMP_ARM64_HV_SMP_START_03}
 *       1. Call @p hv_printf() with the arguments
 *          @p{"[hv] CPU %%u (MPIDR 0x%%x): PSCI CPU_ON failed (%%ld)\n"}, @p i,
 *          @p{cpu->hw_id} and @p result.
 *       2. Call @p hv_fatal() with the argument @p{"CPU start-up failed"}.
 *    4. If @p{wait_online(cpu, START_TIMEOUT_US)} is false:
 *       @llrref{LLRQ_SMP_ARM64_HV_SMP_START_04},
 *       @llrref{LLRQ_SMP_ARM64_HV_SMP_START_05}
 *       1. Call @p hv_printf() with the arguments
 *          @p{"[hv] CPU %%u (MPIDR 0x%%x) doesn't start\n"}, @p i and
 *          @p{cpu->hw_id}.
 *       2. Call @p hv_fatal() with the argument @p{"CPU start-up failed"}.
 *
 * @calls
 * - psci_host_cpu_on()
 * - hv_printf()
 * - hv_fatal()
 * - wait_online()
 */
/*
 * MISRA C:2025 Rule 11.1 and Rule 11.4 deviation (hv_smp_start()): PSCI
 * CPU_ON takes the physical address of the entry point (identity-mapped),
 * converted from the function pointer.
 */
void hv_smp_start(void)
{
    uint64_t entry = (uint64_t) (uintptr_t) &hv_secondary_entry;

    hv_cpus[0].online = 1U;
    for (uint32_t i = 1U; i < hv_nb_cpus; i++) {
        const hv_cpu_t *cpu = &hv_cpus[i];
        int64_t result = psci_host_cpu_on(cpu->hw_id, entry, i);

        if (result != 0) {
            hv_printf("[hv] CPU %u (MPIDR 0x%x): PSCI CPU_ON failed (%ld)\n",
                      i, cpu->hw_id, result);
            hv_fatal("CPU start-up failed");
        }
        if (!wait_online(cpu, START_TIMEOUT_US)) {
            hv_printf("[hv] CPU %u (MPIDR 0x%x) doesn't start\n", i,
                      cpu->hw_id);
            hv_fatal("CPU start-up failed");
        }
    }
}
