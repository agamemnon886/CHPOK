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
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * hv_action_e (was hv_action_t); the macros, types and declarations are in
 * arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/arm64/psci.c (the code of the board, its devices and the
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
 * conditional operator; the C17 spelling __asm__ of the keyword asm.
 */

/**
 * @file
 * PSCI (Arm Power State Coordination Interface), both ways:
 *
 * - The hypervisor starts the other CPUs with CPU_ON, through smc: with EL2
 *   and no EL3, QEMU 'virt' answers PSCI calls made with smc.
 * - A guest's calls (hvc, or smc, which HCR_EL2.TSC traps) are answered
 *   here, for a VM with one running vCPU: VERSION (1.0), FEATURES,
 *   AFFINITY_INFO, CPU_ON (the only CPU is on already), CPU_OFF and
 *   SYSTEM_OFF (the VM stops) and SYSTEM_RESET (the VM restarts). Anything
 *   else is NOT_SUPPORTED.
 */

#include <arch/internal.h>

/**
 * @funcname psci_host_cpu_on
 *
 * @description
 * Starts a physical CPU with PSCI CPU_ON (64-bit), through smc.
 *
 * @params
 * @table
 * @row{mpidr, uint64_t, [in] The CPU's MPIDR.}
 * @row{entry, uint64_t, [in] The physical address where it starts.}
 * @row{context, uint64_t, [in] The context ID it gets in x0 (its index).}
 * @endtable
 *
 * @return The PSCI result: 0 on success.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{x0, uint64_t, Register x0: the function ID, then the result}
 * @row{x1, uint64_t, Register x1: the MPIDR}
 * @row{x2, uint64_t, Register x2: the entry point}
 * @row{x3, uint64_t, Register x3: the context ID}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PSCI_PSCI_HOST_CPU_ON_01}: @p psci_host_cpu_on() shall start a
 *   physical CPU at an entry point with a context, by the PSCI call CPU_ON of
 *   the firmware, and give the result.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_PSCI_PSCI_HOST_CPU_ON_01}
 *
 * @llr
 * - @llrid{LLRQ_PSCI_PSCI_HOST_CPU_ON_01}: @p psci_host_cpu_on() shall execute
 *   @p{smc #0} once with @p{PSCI_CPU_ON_64} in x0, @p mpidr in x1, @p entry in
 *   x2 and @p context in x3, and return the value that the call leaves in x0.
 *   @traced_from{HLRQ_PSCI_PSCI_HOST_CPU_ON_01}
 *
 * @design
 * 1. Set @p x0 to @p{PSCI_CPU_ON_64}. @llrref{LLRQ_PSCI_PSCI_HOST_CPU_ON_01}
 * 2. Set @p x1 to @p mpidr. @llrref{LLRQ_PSCI_PSCI_HOST_CPU_ON_01}
 * 3. Set @p x2 to @p entry. @llrref{LLRQ_PSCI_PSCI_HOST_CPU_ON_01}
 * 4. Set @p x3 to @p context. @llrref{LLRQ_PSCI_PSCI_HOST_CPU_ON_01}
 * 5. Execute the assembly code @p{smc #0}.
 *    @llrref{LLRQ_PSCI_PSCI_HOST_CPU_ON_01}
 * 6. Return @p{(int64_t) x0}. @llrref{LLRQ_PSCI_PSCI_HOST_CPU_ON_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (psci_host_cpu_on()): the
 * smc instruction is GNU inline assembly, with GNU register variables
 * for the arguments of the SMC calling convention.
 */
int64_t psci_host_cpu_on(uint64_t mpidr, uint64_t entry, uint64_t context)
{
    register uint64_t x0 __asm__ ("x0") = PSCI_CPU_ON_64;
    register uint64_t x1 __asm__ ("x1") = mpidr;
    register uint64_t x2 __asm__ ("x2") = entry;
    register uint64_t x3 __asm__ ("x3") = context;

    __asm__ volatile ("smc #0"
                      : "+r" (x0), "+r" (x1), "+r" (x2), "+r" (x3)
                      :
                      : "memory");
    return (int64_t) x0;
}

/**
 * @funcname supported
 *
 * @description
 * Tells whether a guest PSCI function is answered (for PSCI_FEATURES).
 *
 * @params
 * @table
 * @row{function, uint32_t, [in] The function ID.}
 * @endtable
 *
 * @return true for the functions of this file.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{yes, bool, Whether it is answered}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PSCI_SUPPORTED_01}: If a PSCI function of a guest is one that
 *   the hypervisor answers, @p supported() shall return true.
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_PSCI_SUPPORTED_01}
 * - @hlrid{HLRQ_PSCI_SUPPORTED_02}: If a PSCI function of a guest is not one
 *   that the hypervisor answers, @p supported() shall return false.
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_PSCI_SUPPORTED_02}
 *
 * @llr
 * - @llrid{LLRQ_PSCI_SUPPORTED_01}: If @p function is @p{PSCI_VERSION},
 *   @p{PSCI_CPU_OFF}, @p{PSCI_CPU_ON_32}, @p{PSCI_CPU_ON_64},
 *   @p{PSCI_AFFINITY_INFO_32}, @p{PSCI_AFFINITY_INFO_64}, @p{PSCI_SYSTEM_OFF},
 *   @p{PSCI_SYSTEM_RESET} or @p{PSCI_FEATURES}, @p supported() shall return
 *   true.
 *   @traced_from{HLRQ_PSCI_SUPPORTED_01}
 * - @llrid{LLRQ_PSCI_SUPPORTED_02}: If @p function is none of @p{PSCI_VERSION},
 *   @p{PSCI_CPU_OFF}, @p{PSCI_CPU_ON_32}, @p{PSCI_CPU_ON_64},
 *   @p{PSCI_AFFINITY_INFO_32}, @p{PSCI_AFFINITY_INFO_64}, @p{PSCI_SYSTEM_OFF},
 *   @p{PSCI_SYSTEM_RESET} and @p{PSCI_FEATURES}, @p supported() shall return
 *   false.
 *   @traced_from{HLRQ_PSCI_SUPPORTED_02}
 *
 * @design
 * 1. Depending on @p{function}: @llrref{LLRQ_PSCI_SUPPORTED_01},
 *    @llrref{LLRQ_PSCI_SUPPORTED_02}
 *    1. Case @p{PSCI_VERSION} or @p{PSCI_CPU_OFF} or @p{PSCI_CPU_ON_32} or
 *       @p{PSCI_CPU_ON_64} or @p{PSCI_AFFINITY_INFO_32} or
 *       @p{PSCI_AFFINITY_INFO_64} or @p{PSCI_SYSTEM_OFF} or
 *       @p{PSCI_SYSTEM_RESET} or @p{PSCI_FEATURES}:
 *       @llrref{LLRQ_PSCI_SUPPORTED_01}
 *       1. Set @p yes to @p true.
 *       2. Leave the switch.
 *    2. Otherwise (default): @llrref{LLRQ_PSCI_SUPPORTED_02}
 *       1. Set @p yes to @p false.
 *       2. Leave the switch.
 * 2. Return @p yes. @llrref{LLRQ_PSCI_SUPPORTED_01},
 *    @llrref{LLRQ_PSCI_SUPPORTED_02}
 *
 * @calls
 * None.
 */
static bool supported(uint32_t function)
{
    bool yes;

    switch (function) {
        case PSCI_VERSION:
        case PSCI_CPU_OFF:
        case PSCI_CPU_ON_32:
        case PSCI_CPU_ON_64:
        case PSCI_AFFINITY_INFO_32:
        case PSCI_AFFINITY_INFO_64:
        case PSCI_SYSTEM_OFF:
        case PSCI_SYSTEM_RESET:
        case PSCI_FEATURES:
            yes = true;
            break;
        default:
            yes = false;
            break;
    }
    return yes;
}

/**
 * @funcname psci_guest_call
 *
 * @description
 * Answers a guest's PSCI call (hvc or smc, the function in x0); the result goes
 * to x0.
 *
 * @params
 * @table
 * @row{vcpu, hv_vcpu_t *, [in,out] The vCPU.}
 * @row{immediate, uint32_t, [in] The immediate of the hvc or smc (0 for PSCI).}
 * @endtable
 *
 * @return What the run loop does next: HV_CONTINUE, HV_STOP or HV_RESET.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{regs, hv_guest_regs_t *, The guest's registers}
 * @row{function, uint32_t, The function ID}
 * @row{target, uint64_t, The target MPIDR (x1)}
 * @row{result, int64_t, The result}
 * @row{action, hv_action_e, What the run loop does next}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PSCI_PSCI_GUEST_CALL_01}: If the guest calls @p{PSCI_VERSION},
 *   @p psci_guest_call() shall answer @p{PSCI_VERSION_1_0} in its x0.
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_PSCI_PSCI_GUEST_CALL_01}
 * - @hlrid{HLRQ_PSCI_PSCI_GUEST_CALL_02}: If the guest switches its CPU or the
 *   system off, @p psci_guest_call() shall print a message for the VM and
 *   return @p{HV_STOP}, so that the VM is stopped.
 *   @traced_from{SRQ_HV_VM_008}
 *   @traces_to{LLRQ_PSCI_PSCI_GUEST_CALL_08, LLRQ_PSCI_PSCI_GUEST_CALL_09}
 * - @hlrid{HLRQ_PSCI_PSCI_GUEST_CALL_03}: If the guest asks for a system reset,
 *   @p psci_guest_call() shall return @p{HV_RESET}, so that the VM is reset.
 *   @traced_from{SRQ_HV_VM_007}
 *   @traces_to{LLRQ_PSCI_PSCI_GUEST_CALL_10}
 * - @hlrid{HLRQ_PSCI_PSCI_GUEST_CALL_04}: If the guest asks for the features of
 *   a function that the hypervisor answers, @p psci_guest_call() shall answer
 *   @p{PSCI_SUCCESS} in its x0.
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_PSCI_PSCI_GUEST_CALL_02}
 * - @hlrid{HLRQ_PSCI_PSCI_GUEST_CALL_05}: If the guest asks for the features of
 *   a function that the hypervisor does not answer, or makes another call that
 *   it does not answer, @p psci_guest_call() shall answer
 *   @p{PSCI_NOT_SUPPORTED} in its x0.
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_PSCI_PSCI_GUEST_CALL_03, LLRQ_PSCI_PSCI_GUEST_CALL_07}
 * - @hlrid{HLRQ_PSCI_PSCI_GUEST_CALL_06}: If the guest asks for the affinity
 *   information of its own CPU, @p psci_guest_call() shall answer
 *   @p{PSCI_AFFINITY_ON} in its x0.
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_PSCI_PSCI_GUEST_CALL_04}
 * - @hlrid{HLRQ_PSCI_PSCI_GUEST_CALL_07}: If the guest asks to start its own
 *   CPU, @p psci_guest_call() shall answer @p{PSCI_ALREADY_ON} in its x0.
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_PSCI_PSCI_GUEST_CALL_05}
 * - @hlrid{HLRQ_PSCI_PSCI_GUEST_CALL_08}: If the guest asks for the affinity
 *   information or the start of another CPU, @p psci_guest_call() shall answer
 *   @p{PSCI_INVALID_PARAMETERS} in its x0.
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_PSCI_PSCI_GUEST_CALL_06}
 * - @hlrid{HLRQ_PSCI_PSCI_GUEST_CALL_09}: If the call is neither a switch off
 *   nor a system reset, @p psci_guest_call() shall return @p{HV_CONTINUE}.
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_PSCI_PSCI_GUEST_CALL_11}
 *
 * @llr
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_01}: If @p immediate is 0 and the function
 *   (the low 32 bits of x0 of the guest) is @p{PSCI_VERSION},
 *   @p psci_guest_call() shall store @p{PSCI_VERSION_1_0} in x0 of the guest.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_01}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_02}: If @p immediate is 0, the function is
 *   @p{PSCI_FEATURES} and @p supported() returns true for the low 32 bits of x1
 *   of the guest, @p psci_guest_call() shall store @p{PSCI_SUCCESS} in x0 of
 *   the guest.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_04}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_03}: If @p immediate is 0, the function is
 *   @p{PSCI_FEATURES} and @p supported() returns false for the low 32 bits of
 *   x1 of the guest, @p psci_guest_call() shall store @p{PSCI_NOT_SUPPORTED} in
 *   x0 of the guest.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_05}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_04}: If @p immediate is 0, the function is
 *   @p{PSCI_AFFINITY_INFO_32} or @p{PSCI_AFFINITY_INFO_64} and the bits
 *   @p{MPIDR_AFFINITY} of x1 of the guest are equal to @p{vcpu->index},
 *   @p psci_guest_call() shall store @p{PSCI_AFFINITY_ON} in x0 of the guest.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_06}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_05}: If @p immediate is 0, the function is
 *   @p{PSCI_CPU_ON_32} or @p{PSCI_CPU_ON_64} and the bits @p{MPIDR_AFFINITY} of
 *   x1 of the guest are equal to @p{vcpu->index}, @p psci_guest_call() shall
 *   store @p{PSCI_ALREADY_ON} in x0 of the guest.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_07}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_06}: If @p immediate is 0, the function is
 *   @p{PSCI_AFFINITY_INFO_32}, @p{PSCI_AFFINITY_INFO_64}, @p{PSCI_CPU_ON_32} or
 *   @p{PSCI_CPU_ON_64} and the bits @p{MPIDR_AFFINITY} of x1 of the guest are
 *   not equal to @p{vcpu->index}, @p psci_guest_call() shall store
 *   @p{PSCI_INVALID_PARAMETERS} in x0 of the guest.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_08}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_07}: If @p immediate is not 0, or the
 *   function is none of @p{PSCI_VERSION}, @p{PSCI_FEATURES},
 *   @p{PSCI_AFFINITY_INFO_32}, @p{PSCI_AFFINITY_INFO_64}, @p{PSCI_CPU_ON_32}
 *   and @p{PSCI_CPU_ON_64}, @p psci_guest_call() shall store
 *   @p{PSCI_NOT_SUPPORTED} in x0 of the guest.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_05}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_08}: If @p immediate is 0 and the function
 *   is @p{PSCI_CPU_OFF}, @p psci_guest_call() shall call @p vm_print() once
 *   with the VM and @p{"turned its CPU off (PSCI CPU_OFF)"}, and return
 *   @p{HV_STOP}.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_02}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_09}: If @p immediate is 0 and the function
 *   is @p{PSCI_SYSTEM_OFF}, @p psci_guest_call() shall call @p vm_print() once
 *   with the VM and @p{"powered off (PSCI SYSTEM_OFF)"}, and return
 *   @p{HV_STOP}.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_02}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_10}: If @p immediate is 0 and the function
 *   is @p{PSCI_SYSTEM_RESET}, @p psci_guest_call() shall return @p{HV_RESET}.
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_03}
 * - @llrid{LLRQ_PSCI_PSCI_GUEST_CALL_11}: If @p immediate is not 0, or the
 *   function is none of @p{PSCI_CPU_OFF}, @p{PSCI_SYSTEM_OFF} and
 *   @p{PSCI_SYSTEM_RESET}, @p psci_guest_call() shall return @p{HV_CONTINUE},
 *   without calling @p vm_print().
 *   @traced_from{HLRQ_PSCI_PSCI_GUEST_CALL_09}
 *
 * @design
 * 1. Set @p regs to the address of @p{vcpu->arch.regs}.
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_01},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_02},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_03},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_04},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_05},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_06},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_07},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_08},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_09},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_10},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_11}
 * 2. Set @p function to @p{(uint32_t) regs->x[0]}.
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_01},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_02},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_03},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_04},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_05},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_06},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_07},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_08},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_09},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_10},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_11}
 * 3. Set @p target to @p{regs->x[1] & MPIDR_AFFINITY}.
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_04},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_05},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_06}
 * 4. Set @p result to @p{PSCI_NOT_SUPPORTED}.
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_07}
 * 5. Set @p action to @p{HV_CONTINUE}. @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_11}
 * 6. If @p immediate is not equal to @p{0U}:
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_07},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_11}
 *    1. Set @p function to @p{0U}.
 * 7. Depending on @p{function}: @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_01},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_02},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_03},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_04},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_05},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_06},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_07},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_08},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_09},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_10},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_11}
 *    1. Case @p{PSCI_VERSION}: @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_01}
 *       1. Set @p result to @p{PSCI_VERSION_1_0}.
 *       2. Leave the switch.
 *    2. Case @p{PSCI_FEATURES}: @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_02},
 *       @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_03}
 *       1. If @p{supported((uint32_t) regs->x[1])} is true:
 *          @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_02}
 *          1. Set @p result to @p{PSCI_SUCCESS}.
 *       2. Otherwise: @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_03}
 *          1. Set @p result to @p{PSCI_NOT_SUPPORTED}.
 *       3. Leave the switch.
 *    3. Case @p{PSCI_AFFINITY_INFO_32} or @p{PSCI_AFFINITY_INFO_64}:
 *       @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_04},
 *       @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_06}
 *       1. If @p target is equal to @p{vcpu->index}:
 *          @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_04}
 *          1. Set @p result to @p{PSCI_AFFINITY_ON}.
 *       2. Otherwise: @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_06}
 *          1. Set @p result to @p{PSCI_INVALID_PARAMETERS}.
 *       3. Leave the switch.
 *    4. Case @p{PSCI_CPU_ON_32} or @p{PSCI_CPU_ON_64}:
 *       @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_05},
 *       @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_06}
 *       1. If @p target is equal to @p{vcpu->index}:
 *          @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_05}
 *          1. Set @p result to @p{PSCI_ALREADY_ON}.
 *       2. Otherwise: @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_06}
 *          1. Set @p result to @p{PSCI_INVALID_PARAMETERS}.
 *       3. Leave the switch.
 *    5. Case @p{PSCI_CPU_OFF}: @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_08}
 *       1. Call @p vm_print() with the arguments @p{vcpu->vm} and
 *          @p{"turned its CPU off (PSCI CPU_OFF)"}.
 *       2. Set @p action to @p{HV_STOP}.
 *       3. Leave the switch.
 *    6. Case @p{PSCI_SYSTEM_OFF}: @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_09}
 *       1. Call @p vm_print() with the arguments @p{vcpu->vm} and
 *          @p{"powered off (PSCI SYSTEM_OFF)"}.
 *       2. Set @p action to @p{HV_STOP}.
 *       3. Leave the switch.
 *    7. Case @p{PSCI_SYSTEM_RESET}: @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_10}
 *       1. Set @p action to @p{HV_RESET}.
 *       2. Leave the switch.
 *    8. Otherwise (default): @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_07},
 *       @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_11}
 *       1. Leave the switch.
 * 8. Set @p{regs->x[0]} to @p{(uint64_t) result}.
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_01},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_02},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_03},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_04},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_05},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_06},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_07}
 * 9. Return @p action. @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_08},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_09},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_10},
 *    @llrref{LLRQ_PSCI_PSCI_GUEST_CALL_11}
 *
 * @calls
 * - supported()
 * - vm_print()
 */
hv_action_e psci_guest_call(hv_vcpu_t *vcpu, uint32_t immediate)
{
    hv_guest_regs_t *regs = &vcpu->arch.regs;
    uint32_t function = (uint32_t) regs->x[0];
    uint64_t target = regs->x[1] & MPIDR_AFFINITY;
    int64_t result = PSCI_NOT_SUPPORTED;
    hv_action_e action = HV_CONTINUE;

    if (immediate != 0U) {
        function = 0U;          // Not a PSCI call: NOT_SUPPORTED
    }
    switch (function) {
        case PSCI_VERSION:
            result = PSCI_VERSION_1_0;
            break;
        case PSCI_FEATURES:
            if (supported((uint32_t) regs->x[1])) {
                result = PSCI_SUCCESS;
            } else {
                result = PSCI_NOT_SUPPORTED;
            }
            break;
        case PSCI_AFFINITY_INFO_32:
        case PSCI_AFFINITY_INFO_64:
            if (target == vcpu->index) {
                result = PSCI_AFFINITY_ON;
            } else {
                result = PSCI_INVALID_PARAMETERS;
            }
            break;
        case PSCI_CPU_ON_32:
        case PSCI_CPU_ON_64:
            // The VM runs on one vCPU, which is on.
            if (target == vcpu->index) {
                result = PSCI_ALREADY_ON;
            } else {
                result = PSCI_INVALID_PARAMETERS;
            }
            break;
        case PSCI_CPU_OFF:
            vm_print(vcpu->vm, "turned its CPU off (PSCI CPU_OFF)");
            action = HV_STOP;
            break;
        case PSCI_SYSTEM_OFF:
            vm_print(vcpu->vm, "powered off (PSCI SYSTEM_OFF)");
            action = HV_STOP;
            break;
        case PSCI_SYSTEM_RESET:
            action = HV_RESET;
            break;
        default:
            // NOT_SUPPORTED.
            break;
    }
    regs->x[0] = (uint64_t) result;
    return action;
}
