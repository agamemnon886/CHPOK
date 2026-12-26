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
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: wait_online(), which had the
 * same code in hypervisor/csps/x86_64/smp.c and hypervisor/csps/arm64/smp.c,
 * is moved to hypervisor/csps/common/smp.c, built for both architectures,
 * and is no longer static (hv/hv.h declares it); the identifiers of its
 * requirements no longer name the architecture.
 */

/**
 * @file
 * The part of the start-up of the other CPUs that is the same on x86_64 and
 * arm64: waiting for a CPU that was started to come online.
 */

#include <hv/hv.h>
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
 * - @hlrid{HLRQ_SMP_WAIT_ONLINE_01}: If a CPU comes online within the
 *   time given, @p wait_online() shall return true.
 *   @traced_from{SRQ_HV_CPU_002, SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_SMP_WAIT_ONLINE_01, LLRQ_SMP_WAIT_ONLINE_02}
 * - @hlrid{HLRQ_SMP_WAIT_ONLINE_02}: If a CPU does not come online within
 *   the time given, @p wait_online() shall return false.
 *   @traced_from{SRQ_HV_CPU_002, SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_SMP_WAIT_ONLINE_01, LLRQ_SMP_WAIT_ONLINE_02}
 *
 * @llr
 * - @llrid{LLRQ_SMP_WAIT_ONLINE_01}: @p wait_online() shall call
 *   @p hv_udelay() with 10 while @p online of the CPU is 0 and the microseconds
 *   waited, 10 for each call, are fewer than @p microseconds.
 *   @traced_from{HLRQ_SMP_WAIT_ONLINE_01, HLRQ_SMP_WAIT_ONLINE_02}
 * - @llrid{LLRQ_SMP_WAIT_ONLINE_02}: @p wait_online() shall then return
 *   true if @p online of the CPU is not 0, and false if it is 0.
 *   @traced_from{HLRQ_SMP_WAIT_ONLINE_01, HLRQ_SMP_WAIT_ONLINE_02}
 *
 * @design
 * 1. Set @p waited to @p{0U}. @llrref{LLRQ_SMP_WAIT_ONLINE_01}
 * 2. While @p{cpu->online} is equal to @p{0U} and @p waited is less than
 *    @p{microseconds}: @llrref{LLRQ_SMP_WAIT_ONLINE_01}
 *    1. Call @p hv_udelay() with the argument @p{10U}.
 *    2. Add @p{10U} to @p waited.
 * 3. Return @p{cpu->online != 0U}. @llrref{LLRQ_SMP_WAIT_ONLINE_02}
 *
 * @calls
 * - hv_udelay()
 */
bool wait_online(const hv_cpu_t *cpu, uint64_t microseconds)
{
    uint64_t waited = 0U;

    while ((cpu->online == 0U) && (waited < microseconds)) {
        hv_udelay(10U);
        waited += 10U;
    }
    return cpu->online != 0U;
}
