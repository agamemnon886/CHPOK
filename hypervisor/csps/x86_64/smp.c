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
 * hypervisor/arch/x86_64/smp.c (the code of the processor architecture is in
 * hypervisor/csps); memcpy() of the library shared with the kernel replaces
 * hv_memcpy().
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
 * Start-up of the other physical CPUs (APs): INIT, then start-up IPIs which
 * make them run the trampoline of entry.S in real mode. They are started one
 * after another, as they share the trampoline's stack and the
 * hv_ap_stack_top/hv_ap_cpu_index variables.
 */

#include <arch/internal.h>

/**
 * @funcname copy_trampoline
 *
 * @description
 * Copies the AP start-up code of entry.S to its fixed physical address
 * (0x8000), where the start-up IPI makes the CPUs start.
 *
 * @globals
 * @table
 * @row{hv_ap_trampoline, const uint8_t[], The start of the trampoline
 *   (entry.S)}
 * @row{hv_ap_trampoline_end, const uint8_t[], The end of the trampoline}
 * @endtable
 *
 * @locals
 * @table
 * @row{start, uintptr_t, The address of the trampoline}
 * @row{size, size_t, The size of the trampoline}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SMP_COPY_TRAMPOLINE_01}: @p copy_trampoline() shall put the
 *   start-up code of the other CPUs where the start-up interrupt makes them
 *   start.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_SMP_COPY_TRAMPOLINE_01}
 *
 * @llr
 * - @llrid{LLRQ_SMP_COPY_TRAMPOLINE_01}: @p copy_trampoline() shall copy with
 *   @p memcpy() the bytes from @p hv_ap_trampoline up to
 *   @p hv_ap_trampoline_end to the address @p{AP_TRAMPOLINE}.
 *   @traced_from{HLRQ_SMP_COPY_TRAMPOLINE_01}
 *
 * @design
 * 1. Set @p{start} to @p{(uintptr_t) hv_ap_trampoline}.
 *    @llrref{LLRQ_SMP_COPY_TRAMPOLINE_01}
 * 2. Set @p size to @p{(size_t) ((uintptr_t) hv_ap_trampoline_end - start)}.
 *    @llrref{LLRQ_SMP_COPY_TRAMPOLINE_01}
 * 3. Call @p memcpy() with the arguments @p{(void *) AP_TRAMPOLINE},
 *    @p hv_ap_trampoline and @p size. @llrref{LLRQ_SMP_COPY_TRAMPOLINE_01}
 *
 * @calls
 * - memcpy()
 */
/*
 * MISRA C:2025 Rule 11.4 and Rule 11.6 deviation (copy_trampoline(),
 * hv_smp_start()): the trampoline is copied to a fixed physical address
 * (identity-mapped), its size is the difference of two linker addresses,
 * and the stack top is passed to entry.S as an integer.
 */
static void copy_trampoline(void)
{
    uintptr_t start = (uintptr_t) hv_ap_trampoline;
    size_t size = (size_t) ((uintptr_t) hv_ap_trampoline_end - start);

    (void) memcpy((void *) AP_TRAMPOLINE, hv_ap_trampoline, size);
}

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
 * - @hlrid{HLRQ_SMP_X86_64_WAIT_ONLINE_01}: If a CPU comes online within the
 *   time given, @p wait_online() shall return true.
 *   @traced_from{SRQ_HV_CPU_002, SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_SMP_X86_64_WAIT_ONLINE_01, LLRQ_SMP_X86_64_WAIT_ONLINE_02}
 * - @hlrid{HLRQ_SMP_X86_64_WAIT_ONLINE_02}: If a CPU does not come online
 *   within the time given, @p wait_online() shall return false.
 *   @traced_from{SRQ_HV_CPU_002, SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_SMP_X86_64_WAIT_ONLINE_01, LLRQ_SMP_X86_64_WAIT_ONLINE_02}
 *
 * @llr
 * - @llrid{LLRQ_SMP_X86_64_WAIT_ONLINE_01}: @p wait_online() shall call
 *   @p hv_udelay() with 10 while @p online of the CPU is 0 and the microseconds
 *   waited, 10 for each call, are fewer than @p microseconds.
 *   @traced_from{HLRQ_SMP_X86_64_WAIT_ONLINE_01,
 *     HLRQ_SMP_X86_64_WAIT_ONLINE_02}
 * - @llrid{LLRQ_SMP_X86_64_WAIT_ONLINE_02}: @p wait_online() shall then return
 *   true if @p online of the CPU is not 0, and false if it is 0.
 *   @traced_from{HLRQ_SMP_X86_64_WAIT_ONLINE_01,
 *     HLRQ_SMP_X86_64_WAIT_ONLINE_02}
 *
 * @design
 * 1. Set @p waited to @p{0U}. @llrref{LLRQ_SMP_X86_64_WAIT_ONLINE_01}
 * 2. While @p{cpu->online} is equal to @p{0U} and @p waited is less than
 *    @p{microseconds}: @llrref{LLRQ_SMP_X86_64_WAIT_ONLINE_01}
 *    1. Call @p hv_udelay() with the argument @p{10U}.
 *    2. Add @p{10U} to @p waited.
 * 3. Return @p{cpu->online != 0U}. @llrref{LLRQ_SMP_X86_64_WAIT_ONLINE_02}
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
 * Starts the CPUs 1 to nb_cpus - 1, one after another, each on its own
 * stack. Stops the hypervisor if one doesn't start.
 *
 * @params
 * @table
 * @row{nb_cpus, uint32_t, [in] The number of CPUs, the boot CPU included.}
 * @row{apic_ids, const uint32_t[], [in] The local APIC ID of each CPU.}
 * @endtable
 *
 * @globals
 * @table
 * @row{hv_cpus, hv_cpu_t[HV_MAX_CPUS], The CPUs}
 * @row{hv_ap_stack_top, volatile uint64_t, The stack of the starting CPU (for
 *   entry.S)}
 * @row{hv_ap_cpu_index, volatile uint32_t, The index of the starting CPU (for
 *   entry.S)}
 * @endtable
 *
 * @locals
 * @table
 * @row{ap_stacks, static uint8_t[HV_MAX_CPUS][AP_STACK_SIZE], The stacks of the
 *   CPUs}
 * @row{i, uint32_t, The index of the CPU}
 * @row{cpu, const hv_cpu_t *, The CPU being started}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SMP_X86_64_HV_SMP_START_01}: @p hv_smp_start() shall start the
 *   other physical CPUs that the VMs need, one after another, each on its own
 *   stack, by INIT and start-up interrupts.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_SMP_X86_64_HV_SMP_START_01,
 *     LLRQ_SMP_X86_64_HV_SMP_START_02, LLRQ_SMP_X86_64_HV_SMP_START_03,
 *     LLRQ_SMP_X86_64_HV_SMP_START_05}
 * - @hlrid{HLRQ_SMP_X86_64_HV_SMP_START_02}: @p hv_smp_start() shall stop with
 *   a message if a CPU does not start.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_SMP_X86_64_HV_SMP_START_04}
 *
 * @llr
 * - @llrid{LLRQ_SMP_X86_64_HV_SMP_START_01}: @p hv_smp_start() shall call
 *   @p copy_trampoline() once and set @p online of @p{hv_cpus[0]} to 1.
 *   @traced_from{HLRQ_SMP_X86_64_HV_SMP_START_01}
 * - @llrid{LLRQ_SMP_X86_64_HV_SMP_START_02}: For each CPU @p i from 1 to
 *   @p nb_cpus minus 1, in order, @p hv_smp_start() shall set
 *   @p hv_ap_stack_top to the end of the stack of @p{AP_STACK_SIZE} bytes of
 *   that CPU and @p hv_ap_cpu_index to @p i, and then call, in this order,
 *   @p x86_barrier(), @p lapic_send_init() with @p{apic_ids[i]}, @p hv_udelay()
 *   with 10000 and @p lapic_send_sipi() with @p{apic_ids[i]} and
 *   @p{AP_SIPI_VECTOR}.
 *   @traced_from{HLRQ_SMP_X86_64_HV_SMP_START_01}
 * - @llrid{LLRQ_SMP_X86_64_HV_SMP_START_03}: If and only if @p wait_online()
 *   returns false for the CPU and 1000, @p hv_smp_start() shall call
 *   @p lapic_send_sipi() with @p{apic_ids[i]} and @p{AP_SIPI_VECTOR} a second
 *   time.
 *   @traced_from{HLRQ_SMP_X86_64_HV_SMP_START_01}
 * - @llrid{LLRQ_SMP_X86_64_HV_SMP_START_04}: If @p wait_online() then returns
 *   false for the CPU and @p{AP_START_TIMEOUT_US}, @p hv_smp_start() shall call
 *   @p hv_printf() with @p{"[hv] CPU %%u (APIC ID %%u) doesn't start\n"}, @p i
 *   and @p{apic_ids[i]}, and then @p hv_fatal() with @p{"CPU start-up failed"}.
 *   @traced_from{HLRQ_SMP_X86_64_HV_SMP_START_02}
 * - @llrid{LLRQ_SMP_X86_64_HV_SMP_START_05}: If @p wait_online() then returns
 *   true for the CPU and @p{AP_START_TIMEOUT_US}, @p hv_smp_start() shall go on
 *   with the next CPU, without calling @p hv_fatal().
 *   @traced_from{HLRQ_SMP_X86_64_HV_SMP_START_01}
 *
 * @design
 * 1. Call @p copy_trampoline(). @llrref{LLRQ_SMP_X86_64_HV_SMP_START_01}
 * 2. Set @p{hv_cpus[0].online} to @p{1U}.
 *    @llrref{LLRQ_SMP_X86_64_HV_SMP_START_01}
 * 3. Set @p i to @p{1U}; then while @p i is less than @p nb_cpus, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_SMP_X86_64_HV_SMP_START_02}
 *    1. Set @p cpu to the address of @p{hv_cpus[i]}.
 *    2. Set @p hv_ap_stack_top to
 *       @p{(uint64_t) ((uintptr_t) &ap_stacks[i][0] + AP_STACK_SIZE)}.
 *    3. Set @p hv_ap_cpu_index to @p i.
 *    4. Call @p x86_barrier().
 *    5. Call @p lapic_send_init() with the argument @p{apic_ids[i]}.
 *    6. Call @p hv_udelay() with the argument @p{10000U}.
 *    7. Call @p lapic_send_sipi() with the arguments @p{apic_ids[i]} and
 *       @p{AP_SIPI_VECTOR}.
 *    8. If @p{wait_online(cpu, 1000U)} is false:
 *       @llrref{LLRQ_SMP_X86_64_HV_SMP_START_03}
 *       1. Call @p lapic_send_sipi() with the arguments @p{apic_ids[i]} and
 *          @p{AP_SIPI_VECTOR}.
 *    9. If @p{wait_online(cpu, AP_START_TIMEOUT_US)} is false:
 *       @llrref{LLRQ_SMP_X86_64_HV_SMP_START_04},
 *       @llrref{LLRQ_SMP_X86_64_HV_SMP_START_05}
 *       1. Call @p hv_printf() with the arguments
 *          @p{"[hv] CPU %%u (APIC ID %%u) doesn't start\n"}, @p i and
 *          @p{apic_ids[i]}.
 *       2. Call @p hv_fatal() with the argument @p{"CPU start-up failed"}.
 *
 * @calls
 * - copy_trampoline()
 * - x86_barrier()
 * - lapic_send_init()
 * - hv_udelay()
 * - lapic_send_sipi()
 * - wait_online()
 * - hv_printf()
 * - hv_fatal()
 */
void hv_smp_start(uint32_t nb_cpus, const uint32_t apic_ids[])
{
    static uint8_t ap_stacks[HV_MAX_CPUS][AP_STACK_SIZE] HV_ALIGNED(16);

    copy_trampoline();
    hv_cpus[0].online = 1U;

    for (uint32_t i = 1U; i < nb_cpus; i++) {
        const hv_cpu_t *cpu = &hv_cpus[i];

        // Stack and index for entry.S, which takes them before C runs.
        hv_ap_stack_top = (uint64_t) ((uintptr_t) &ap_stacks[i][0]
                                      + AP_STACK_SIZE);
        hv_ap_cpu_index = i;
        x86_barrier();

        // INIT, 10 ms, start-up IPI; a second one if the first is missed.
        lapic_send_init(apic_ids[i]);
        hv_udelay(10000U);
        lapic_send_sipi(apic_ids[i], AP_SIPI_VECTOR);
        if (!wait_online(cpu, 1000U)) {
            lapic_send_sipi(apic_ids[i], AP_SIPI_VECTOR);
        }
        if (!wait_online(cpu, AP_START_TIMEOUT_US)) {
            hv_printf("[hv] CPU %u (APIC ID %u) doesn't start\n", i,
                      apic_ids[i]);
            hv_fatal("CPU start-up failed");
        }
    }
}
