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
 */

/**
 * @file
 * Start-up of the other CPUs: each one is started with PSCI CPU_ON at
 * hv_secondary_entry (entry.S), with its index as the context ID, and must
 * come online within a second.
 */

#include <arch/internal.h>

/**
 * @funcname `wait_online`
 *
 * @description
 * Waits up to a time for a CPU to come online.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `cpu` | `const hv_cpu_t *` | [in] The CPU. |
 * | `microseconds` | `uint64_t` | [in] The longest wait. |
 *
 * @return true if the CPU came online.
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `waited` | `uint64_t` | The time waited so far, in microseconds |
 *
 * @hlr
 * - \hlrid{HLRQ_SMP_ARM64_WAIT_ONLINE_01}: If a CPU comes online within the
 *   time given, `wait_online()` shall return true.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CPU_002}
 *   - \srqref{SRQ_HV_BOOT_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_01}
 *   - \llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_02}
 * - \hlrid{HLRQ_SMP_ARM64_WAIT_ONLINE_02}: If a CPU does not come online within
 *   the time given, `wait_online()` shall return false.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CPU_002}
 *   - \srqref{SRQ_HV_BOOT_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_01}
 *   - \llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_02}
 *
 * @llr
 * - \llrid{LLRQ_SMP_ARM64_WAIT_ONLINE_01}: `wait_online()` shall call
 *   `hv_udelay()` with 10 while `online` of the CPU is 0 and the microseconds
 *   waited, 10 for each call, are fewer than `microseconds`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_SMP_ARM64_WAIT_ONLINE_01}
 *   - \hlrref{HLRQ_SMP_ARM64_WAIT_ONLINE_02}
 * - \llrid{LLRQ_SMP_ARM64_WAIT_ONLINE_02}: `wait_online()` shall then return
 *   true if `online` of the CPU is not 0, and false if it is 0.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_SMP_ARM64_WAIT_ONLINE_01}
 *   - \hlrref{HLRQ_SMP_ARM64_WAIT_ONLINE_02}
 *
 * @design
 * 1. Set `waited` to `0U`. \llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_01}
 * 2. While `cpu->online` is equal to `0U` and `waited` is less than
 *    `microseconds`: \llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_01}
 *    1. Call `hv_udelay()` with the argument `10U`.
 *    2. Add `10U` to `waited`.
 * 3. Return `cpu->online != 0U`. \llrref{LLRQ_SMP_ARM64_WAIT_ONLINE_02}
 *
 * @calls
 * - `hv_udelay()`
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
 * @funcname `hv_smp_start`
 *
 * @description
 * Starts the CPUs 1 to hv_nb_cpus - 1 by their MPIDRs, one after another. Stops
 * the hypervisor if one doesn't start.
 *
 * @globals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `hv_cpus` | `hv_cpu_t[HV_MAX_CPUS]` | The CPUs |
 * | `hv_nb_cpus` | `uint32_t` | The number of CPUs used |
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `entry` | `uint64_t` | The physical address of hv_secondary_entry |
 * | `i` | `uint32_t` | The index of the CPU |
 * | `cpu` | `const hv_cpu_t *` | The CPU being started |
 * | `result` | `int64_t` | The PSCI result |
 *
 * @hlr
 * - \hlrid{HLRQ_SMP_ARM64_HV_SMP_START_01}: `hv_smp_start()` shall start the
 *   other physical CPUs that the VMs need, one after another, by the PSCI call
 *   CPU_ON.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CPU_002}
 *
 *   Traces To:
 *   - \llrref{LLRQ_SMP_ARM64_HV_SMP_START_01}
 *   - \llrref{LLRQ_SMP_ARM64_HV_SMP_START_02}
 *   - \llrref{LLRQ_SMP_ARM64_HV_SMP_START_05}
 * - \hlrid{HLRQ_SMP_ARM64_HV_SMP_START_02}: `hv_smp_start()` shall stop with a
 *   message if a CPU does not start.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_BOOT_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_SMP_ARM64_HV_SMP_START_03}
 *   - \llrref{LLRQ_SMP_ARM64_HV_SMP_START_04}
 *
 * @llr
 * - \llrid{LLRQ_SMP_ARM64_HV_SMP_START_01}: `hv_smp_start()` shall set `online`
 *   of `hv_cpus[0]` to 1.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_SMP_ARM64_HV_SMP_START_01}
 * - \llrid{LLRQ_SMP_ARM64_HV_SMP_START_02}: For each CPU `i` from 1 to
 *   `hv_nb_cpus` minus 1, in order, `hv_smp_start()` shall call
 *   `psci_host_cpu_on()` once with `hw_id` of the CPU, the address of
 *   `hv_secondary_entry` and `i`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_SMP_ARM64_HV_SMP_START_01}
 * - \llrid{LLRQ_SMP_ARM64_HV_SMP_START_03}: If `psci_host_cpu_on()` returns a
 *   value other than 0, `hv_smp_start()` shall call `hv_printf()` with `"[hv]
 *   CPU %%u (MPIDR 0x%%x): PSCI CPU_ON failed (%%ld)\n"`, `i`, `hw_id` of the
 *   CPU and that value, and then `hv_fatal()` with `"CPU start-up failed"`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_SMP_ARM64_HV_SMP_START_02}
 * - \llrid{LLRQ_SMP_ARM64_HV_SMP_START_04}: If `psci_host_cpu_on()` returns 0
 *   and `wait_online()` returns false for the CPU and `START_TIMEOUT_US`,
 *   `hv_smp_start()` shall call `hv_printf()` with `"[hv] CPU %%u (MPIDR 0x%%x)
 *   doesn't start\n"`, `i` and `hw_id` of the CPU, and then `hv_fatal()` with
 *   `"CPU start-up failed"`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_SMP_ARM64_HV_SMP_START_02}
 * - \llrid{LLRQ_SMP_ARM64_HV_SMP_START_05}: If `psci_host_cpu_on()` returns 0
 *   and `wait_online()` returns true for the CPU and `START_TIMEOUT_US`,
 *   `hv_smp_start()` shall go on with the next CPU, without calling
 *   `hv_fatal()`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_SMP_ARM64_HV_SMP_START_01}
 *
 * @design
 * 1. Set `entry` to `(uint64_t) (uintptr_t) &hv_secondary_entry`.
 *    \llrref{LLRQ_SMP_ARM64_HV_SMP_START_02}
 * 2. Set `hv_cpus[0].online` to `1U`. \llrref{LLRQ_SMP_ARM64_HV_SMP_START_01}
 * 3. Set `i` to `1U`; then while `i` is less than `hv_nb_cpus`, repeat (after
 *    each pass: increment `i`): \llrref{LLRQ_SMP_ARM64_HV_SMP_START_02}
 *    1. Set `cpu` to the address of `hv_cpus[i]`.
 *    2. Call `psci_host_cpu_on()` with the arguments `cpu->hw_id`, `entry` and
 *       `i`, and store the result in `result`.
 *    3. If `result` is not equal to `0`:
 *       \llrref{LLRQ_SMP_ARM64_HV_SMP_START_03}
 *       1. Call `hv_printf()` with the arguments
 *          `"[hv] CPU %%u (MPIDR 0x%%x): PSCI CPU_ON failed (%%ld)\n"`, `i`,
 *          `cpu->hw_id` and `result`.
 *       2. Call `hv_fatal()` with the argument `"CPU start-up failed"`.
 *    4. If `wait_online(cpu, START_TIMEOUT_US)` is false:
 *       \llrref{LLRQ_SMP_ARM64_HV_SMP_START_04},
 *       \llrref{LLRQ_SMP_ARM64_HV_SMP_START_05}
 *       1. Call `hv_printf()` with the arguments
 *          `"[hv] CPU %%u (MPIDR 0x%%x) doesn't start\n"`, `i` and
 *          `cpu->hw_id`.
 *       2. Call `hv_fatal()` with the argument `"CPU start-up failed"`.
 *
 * @calls
 * - `psci_host_cpu_on()`
 * - `hv_printf()`
 * - `hv_fatal()`
 * - `wait_online()`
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
