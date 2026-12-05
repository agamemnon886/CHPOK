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
 * hypervisor/arch/arm64/vcpu.c (the code of the processor architecture is in
 * hypervisor/csps); system registers are accessed with read_sysreg(),
 * write_sysreg() and isb(), shared with the kernel; memset() of the library
 * shared with the kernel replaces hv_memset().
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
 */

/**
 * @file
 * The vCPU of a CPU: the EL2 controls for running its guest, the guest's
 * state at power-on (as QEMU starts a kernel at EL1: MMU off, exceptions
 * masked, x0 the device tree), the run loop and the exits.
 *
 * Each CPU runs one vCPU, so the guest's EL1 registers stay in the CPU; they
 * are only set to their reset values when the VM (re)starts. The guest has
 * its CPU's virtual timer and counter, its FP/SIMD registers (the hypervisor
 * never uses them) and its debug registers; its physical interrupts, SError
 * and SMC exit to the hypervisor, WFI and WFE don't.
 */

#include <arch/internal.h>

/**
 * @funcname hv_arch_cpu_enable
 *
 * @description
 * Prepares this CPU to run the guest of its vCPU: the EL2 controls, the VM's
 * stage 2, the identity the guest sees and the interrupt controller.
 *
 * @params
 * @table
 * @row{cpu, hv_cpu_t *, [in] The CPU.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{vcpu, hv_vcpu_t *, The CPU's vCPU}
 * @row{pmcr, uint64_t, PMCR_EL0: the number of performance counters}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}: @p hv_arch_cpu_enable() shall
 *   prepare the calling CPU to run the guest of its vCPU at exception level 1:
 *   the controls of exception level 2, the stage 2 translation of its VM, and
 *   the interrupt controller.
 *   @traced_from{SRQ_HV_CPU_005, SRQ_HV_CPU_010, SRQ_HV_MEM_001}
 *   @traces_to{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01,
 *     LLRQ_VCPU_HV_ARCH_CPU_ENABLE_03}
 * - @hlrid{HLRQ_VCPU_HV_ARCH_CPU_ENABLE_02}: @p hv_arch_cpu_enable() shall show
 *   the guest the identity of the processor of the host, with the number of the
 *   vCPU as its affinity, and give it its timers and counter.
 *   @traced_from{SRQ_HV_CPU_004, SRQ_HV_TMR_003}
 *   @traces_to{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_02}
 *
 * @llr
 * - @llrid{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}: @p hv_arch_cpu_enable() shall
 *   write, in this order, the address of the saved registers of the vCPU of the
 *   CPU to TPIDR_EL2, @p{VTCR_VALUE} to VTCR_EL2, @p vttbr of the VM of the
 *   vCPU to VTTBR_EL2, @p{HCR_VALUE} to HCR_EL2, @p{CPTR_EL2_RES1} to CPTR_EL2,
 *   0 to HSTR_EL2, and the field @p{PMCR_N_MASK} at @p{PMCR_N_SHIFT} of
 *   PMCR_EL0 to MDCR_EL2.
 *   @traced_from{HLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 * - @llrid{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_02}: @p hv_arch_cpu_enable() shall then
 *   write @p{CNTHCTL_EL1_ACCESS} to CNTHCTL_EL2, the value of MIDR_EL1 to
 *   VPIDR_EL2, and @p{VMPIDR_RES1} with the index of the vCPU to VMPIDR_EL2.
 *   @traced_from{HLRQ_VCPU_HV_ARCH_CPU_ENABLE_02}
 * - @llrid{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_03}: @p hv_arch_cpu_enable() shall then
 *   call, in this order, @p isb() and @p gic_init_cpu().
 *   @traced_from{HLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 *
 * @design
 * 1. Set @p vcpu to the address of @p{cpu->vcpu}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01},
 *    @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_02}
 * 2. Set @p pmcr to @p{read_sysreg(pmcr_el0)}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 * 3. Use the macro @p write_sysreg() with the arguments @p tpidr_el2 and
 *    @p{(uint64_t) (uintptr_t) &vcpu->arch.regs}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 * 4. Use the macro @p write_sysreg() with the arguments @p vtcr_el2 and
 *    @p{VTCR_VALUE}. @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 * 5. Use the macro @p write_sysreg() with the arguments @p vttbr_el2 and
 *    @p{vcpu->vm->arch.vttbr}. @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 * 6. Use the macro @p write_sysreg() with the arguments @p hcr_el2 and
 *    @p{HCR_VALUE}. @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 * 7. Use the macro @p write_sysreg() with the arguments @p cptr_el2 and
 *    @p{CPTR_EL2_RES1}. @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 * 8. Use the macro @p write_sysreg() with the arguments @p hstr_el2 and @p{0U}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 * 9. Use the macro @p write_sysreg() with the arguments @p mdcr_el2 and
 *    @p{(pmcr >> PMCR_N_SHIFT) & PMCR_N_MASK}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_01}
 * 10. Use the macro @p write_sysreg() with the arguments @p cnthctl_el2 and
 *     @p{CNTHCTL_EL1_ACCESS}. @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_02}
 * 11. Use the macro @p write_sysreg() with the arguments @p vpidr_el2 and
 *     @p{read_sysreg(midr_el1)}. @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_02}
 * 12. Use the macro @p write_sysreg() with the arguments @p vmpidr_el2 and
 *     @p{VMPIDR_RES1 | vcpu->index}. @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_02}
 * 13. Call @p isb(). @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_03}
 * 14. Call @p gic_init_cpu(). @llrref{LLRQ_VCPU_HV_ARCH_CPU_ENABLE_03}
 *
 * @calls
 * - isb()
 * - gic_init_cpu()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (hv_arch_cpu_enable()): TPIDR_EL2
 * holds the address of the vCPU's registers for vectors.S, converted from
 * a pointer.
 */
void hv_arch_cpu_enable(hv_cpu_t *cpu)
{
    hv_vcpu_t *vcpu = &cpu->vcpu;
    uint64_t pmcr = read_sysreg(pmcr_el0);

    write_sysreg(tpidr_el2, (uint64_t) (uintptr_t) &vcpu->arch.regs);
    write_sysreg(vtcr_el2, VTCR_VALUE);
    write_sysreg(vttbr_el2, vcpu->vm->arch.vttbr);
    write_sysreg(hcr_el2, HCR_VALUE);
    write_sysreg(cptr_el2, CPTR_EL2_RES1);
    write_sysreg(hstr_el2, 0U);
    // The guest has all the performance counters; debug stays at EL1.
    write_sysreg(mdcr_el2, (pmcr >> PMCR_N_SHIFT) & PMCR_N_MASK);
    write_sysreg(cnthctl_el2, CNTHCTL_EL1_ACCESS);
    write_sysreg(vpidr_el2, read_sysreg(midr_el1));
    write_sysreg(vmpidr_el2, VMPIDR_RES1 | vcpu->index);
    isb();
    gic_init_cpu();
}

/**
 * @funcname reset_el1
 *
 * @description
 * Sets the guest's EL1 registers (those a kernel may rely on, and the timers)
 * to their reset values.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VCPU_RESET_EL1_01}: @p reset_el1() shall set the registers of
 *   exception level 1 that a kernel may rely on, and the timers, to their reset
 *   values.
 *   @traced_from{SRQ_HV_VM_006}
 *   @traces_to{LLRQ_VCPU_RESET_EL1_01}
 *
 * @llr
 * - @llrid{LLRQ_VCPU_RESET_EL1_01}: @p reset_el1() shall write
 *   @p{SCTLR_EL1_RESET} to SCTLR_EL1, and 0 to TCR_EL1, TTBR0_EL1, TTBR1_EL1,
 *   MAIR_EL1, AMAIR_EL1, VBAR_EL1, CPACR_EL1, CONTEXTIDR_EL1, TPIDR_EL1,
 *   TPIDR_EL0, TPIDRRO_EL0, SP_EL0, SP_EL1, ELR_EL1, SPSR_EL1, ESR_EL1,
 *   FAR_EL1, AFSR0_EL1, AFSR1_EL1, PAR_EL1, CSSELR_EL1, MDSCR_EL1, CNTKCTL_EL1,
 *   CNTV_CTL_EL0, CNTV_CVAL_EL0, CNTP_CTL_EL0 and CNTP_CVAL_EL0.
 *   @traced_from{HLRQ_VCPU_RESET_EL1_01}
 *
 * @design
 * 1. Use the macro @p write_sysreg() with the arguments @p sctlr_el1 and
 *    @p{SCTLR_EL1_RESET}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 2. Use the macro @p write_sysreg() with the arguments @p tcr_el1 and @p{0U}.
 *    @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 3. Use the macro @p write_sysreg() with the arguments @p ttbr0_el1 and
 *    @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 4. Use the macro @p write_sysreg() with the arguments @p ttbr1_el1 and
 *    @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 5. Use the macro @p write_sysreg() with the arguments @p mair_el1 and @p{0U}.
 *    @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 6. Use the macro @p write_sysreg() with the arguments @p amair_el1 and
 *    @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 7. Use the macro @p write_sysreg() with the arguments @p vbar_el1 and @p{0U}.
 *    @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 8. Use the macro @p write_sysreg() with the arguments @p cpacr_el1 and
 *    @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 9. Use the macro @p write_sysreg() with the arguments @p contextidr_el1 and
 *    @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 10. Use the macro @p write_sysreg() with the arguments @p tpidr_el1 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 11. Use the macro @p write_sysreg() with the arguments @p tpidr_el0 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 12. Use the macro @p write_sysreg() with the arguments @p tpidrro_el0 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 13. Use the macro @p write_sysreg() with the arguments @p sp_el0 and @p{0U}.
 *     @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 14. Use the macro @p write_sysreg() with the arguments @p sp_el1 and @p{0U}.
 *     @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 15. Use the macro @p write_sysreg() with the arguments @p elr_el1 and @p{0U}.
 *     @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 16. Use the macro @p write_sysreg() with the arguments @p spsr_el1 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 17. Use the macro @p write_sysreg() with the arguments @p esr_el1 and @p{0U}.
 *     @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 18. Use the macro @p write_sysreg() with the arguments @p far_el1 and @p{0U}.
 *     @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 19. Use the macro @p write_sysreg() with the arguments @p afsr0_el1 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 20. Use the macro @p write_sysreg() with the arguments @p afsr1_el1 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 21. Use the macro @p write_sysreg() with the arguments @p par_el1 and @p{0U}.
 *     @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 22. Use the macro @p write_sysreg() with the arguments @p csselr_el1 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 23. Use the macro @p write_sysreg() with the arguments @p mdscr_el1 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 24. Use the macro @p write_sysreg() with the arguments @p cntkctl_el1 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 25. Use the macro @p write_sysreg() with the arguments @p cntv_ctl_el0 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 26. Use the macro @p write_sysreg() with the arguments @p cntv_cval_el0 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 27. Use the macro @p write_sysreg() with the arguments @p cntp_ctl_el0 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 * 28. Use the macro @p write_sysreg() with the arguments @p cntp_cval_el0 and
 *     @p{0U}. @llrref{LLRQ_VCPU_RESET_EL1_01}
 *
 * @calls
 * None.
 */
static void reset_el1(void)
{
    write_sysreg(sctlr_el1, SCTLR_EL1_RESET);
    write_sysreg(tcr_el1, 0U);
    write_sysreg(ttbr0_el1, 0U);
    write_sysreg(ttbr1_el1, 0U);
    write_sysreg(mair_el1, 0U);
    write_sysreg(amair_el1, 0U);
    write_sysreg(vbar_el1, 0U);
    write_sysreg(cpacr_el1, 0U);
    write_sysreg(contextidr_el1, 0U);
    write_sysreg(tpidr_el1, 0U);
    write_sysreg(tpidr_el0, 0U);
    write_sysreg(tpidrro_el0, 0U);
    write_sysreg(sp_el0, 0U);
    write_sysreg(sp_el1, 0U);
    write_sysreg(elr_el1, 0U);
    write_sysreg(spsr_el1, 0U);
    write_sysreg(esr_el1, 0U);
    write_sysreg(far_el1, 0U);
    write_sysreg(afsr0_el1, 0U);
    write_sysreg(afsr1_el1, 0U);
    write_sysreg(par_el1, 0U);
    write_sysreg(csselr_el1, 0U);
    write_sysreg(mdscr_el1, 0U);
    write_sysreg(cntkctl_el1, 0U);
    write_sysreg(cntv_ctl_el0, 0U);
    write_sysreg(cntv_cval_el0, 0U);
    write_sysreg(cntp_ctl_el0, 0U);
    write_sysreg(cntp_cval_el0, 0U);
}

/**
 * @funcname hv_arch_vcpu_init
 *
 * @description
 * Sets the guest's state at power-on, at the VM's first start and each reset:
 * at the entry point at EL1 with the MMU off and exceptions masked, x0 the
 * device tree; EL1 registers and the interrupt state reset, its virtual counter
 * from 0, its old translations gone.
 *
 * @params
 * @table
 * @row{vcpu, hv_vcpu_t *, [in,out] The vCPU.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{regs, hv_guest_regs_t *, The guest's saved registers}
 * @row{host_sp, uint64_t, The hypervisor's stack pointer, kept}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VCPU_HV_ARCH_VCPU_INIT_01}: @p hv_arch_vcpu_init() shall set
 *   the state of a vCPU at the first start of its VM and at each reset as QEMU
 *   leaves a kernel: at its entry point at exception level 1 with the MMU off
 *   and exceptions masked, and the address of the device tree in x0.
 *   @traced_from{SRQ_HV_VM_006}
 *   @traces_to{LLRQ_VCPU_HV_ARCH_VCPU_INIT_01, LLRQ_VCPU_HV_ARCH_VCPU_INIT_02,
 *     LLRQ_VCPU_HV_ARCH_VCPU_INIT_04}
 * - @hlrid{HLRQ_VCPU_HV_ARCH_VCPU_INIT_02}: @p hv_arch_vcpu_init() shall make
 *   the virtual counter of the guest start at 0.
 *   @traced_from{SRQ_HV_TMR_003}
 *   @traces_to{LLRQ_VCPU_HV_ARCH_VCPU_INIT_03}
 *
 * @llr
 * - @llrid{LLRQ_VCPU_HV_ARCH_VCPU_INIT_01}: @p hv_arch_vcpu_init() shall set
 *   every byte of the saved registers of the vCPU to 0 with @p memset(), except
 *   @p host_sp, which keeps its value, and then set @p{x[0]} to
 *   @p{HV_GUEST_RAM}, @p elr to the entry of the configuration of the VM and
 *   @p spsr to @p{SPSR_EL1H_MASKED}.
 *   @traced_from{HLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 * - @llrid{LLRQ_VCPU_HV_ARCH_VCPU_INIT_02}: @p hv_arch_vcpu_init() shall then
 *   call, in this order, @p reset_el1(), @p gic_vcpu_reset() and @p isb().
 *   @traced_from{HLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 * - @llrid{LLRQ_VCPU_HV_ARCH_VCPU_INIT_03}: @p hv_arch_vcpu_init() shall then
 *   write the value of CNTPCT_EL0 to CNTVOFF_EL2.
 *   @traced_from{HLRQ_VCPU_HV_ARCH_VCPU_INIT_02}
 * - @llrid{LLRQ_VCPU_HV_ARCH_VCPU_INIT_04}: @p hv_arch_vcpu_init() shall then
 *   call, in this order, @p arm64_tlbi_vmalls12e1(), @p arm64_dsb_ish() and
 *   @p isb().
 *   @traced_from{HLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 *
 * @design
 * 1. Set @p regs to the address of @p{vcpu->arch.regs}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 * 2. Set @p host_sp to @p{regs->host_sp}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 * 3. Call @p memset() with the arguments @p regs, @p 0 and @p{sizeof(*regs)}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 * 4. Set @p{regs->host_sp} to @p host_sp.
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 * 5. Set @p{regs->x[0]} to @p{HV_GUEST_RAM}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 * 6. Set @p{regs->elr} to @p{vcpu->vm->config->entry}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 * 7. Set @p{regs->spsr} to @p{SPSR_EL1H_MASKED}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_01}
 * 8. Call @p reset_el1(). @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_02}
 * 9. Call @p gic_vcpu_reset(). @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_02}
 * 10. Call @p isb(). @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_02}
 * 11. Use the macro @p write_sysreg() with the arguments @p cntvoff_el2 and
 *     @p{read_sysreg(cntpct_el0)}. @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_03}
 * 12. Call @p arm64_tlbi_vmalls12e1(). @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_04}
 * 13. Call @p arm64_dsb_ish(). @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_04}
 * 14. Call @p isb(). @llrref{LLRQ_VCPU_HV_ARCH_VCPU_INIT_04}
 *
 * @calls
 * - memset()
 * - reset_el1()
 * - gic_vcpu_reset()
 * - isb()
 * - arm64_tlbi_vmalls12e1()
 * - arm64_dsb_ish()
 */
void hv_arch_vcpu_init(hv_vcpu_t *vcpu)
{
    hv_guest_regs_t *regs = &vcpu->arch.regs;
    uint64_t host_sp = regs->host_sp;

    (void) memset(regs, 0, sizeof(*regs));
    regs->host_sp = host_sp;
    regs->x[0] = HV_GUEST_RAM;
    regs->elr = vcpu->vm->config->entry;
    regs->spsr = SPSR_EL1H_MASKED;

    reset_el1();
    gic_vcpu_reset();
    isb();
    write_sysreg(cntvoff_el2, read_sysreg(cntpct_el0));
    arm64_tlbi_vmalls12e1();
    arm64_dsb_ish();
    isb();
}

/**
 * @funcname hv_report_state
 *
 * @description
 * Prints the main registers of a vCPU when its VM stops.
 *
 * @params
 * @table
 * @row{vcpu, const hv_vcpu_t *, [in] The vCPU.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{regs, const hv_guest_regs_t *, The guest's saved registers}
 * @row{name, const char *, The VM's name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VCPU_HV_REPORT_STATE_01}: @p hv_report_state() shall report the
 *   main registers of a vCPU whose VM stops.
 *   @traced_from{SRQ_HV_CON_003, SRQ_HV_ERR_001}
 *   @traces_to{LLRQ_VCPU_HV_REPORT_STATE_01}
 *
 * @llr
 * - @llrid{LLRQ_VCPU_HV_REPORT_STATE_01}: @p hv_report_state() shall call
 *   @p hv_printf() once with @p{"[hv] %%s: PC 0x%%lx PSTATE 0x%%lx ESR 0x%%lx
 *   FAR 0x%%lx\n[hv] %%s: SCTLR_EL1 0x%%lx TTBR0_EL1 0x%%lx VBAR_EL1
 *   0x%%lx\n"}, the name of the VM, @p elr and @p spsr of the saved registers
 *   of the vCPU, ESR_EL2 and FAR_EL2, the name of the VM again, and SCTLR_EL1,
 *   TTBR0_EL1 and VBAR_EL1.
 *   @traced_from{HLRQ_VCPU_HV_REPORT_STATE_01}
 *
 * @design
 * 1. Set @p regs to the address of @p{vcpu->arch.regs}.
 *    @llrref{LLRQ_VCPU_HV_REPORT_STATE_01}
 * 2. Set @p name to @p{vcpu->vm->config->name}.
 *    @llrref{LLRQ_VCPU_HV_REPORT_STATE_01}
 * 3. Call @p hv_printf() with the arguments
 *    @p{"[hv] %%s: PC 0x%%lx PSTATE 0x%%lx ESR 0x%%lx FAR 0x%%lx\n"}
 *    @p{"[hv] %%s: SCTLR_EL1 0x%%lx TTBR0_EL1 0x%%lx VBAR_EL1 0x%%lx\n"},
 *    @p name, @p{regs->elr}, @p{regs->spsr}, @p{read_sysreg(esr_el2)},
 *    @p{read_sysreg(far_el2)}, @p name, @p{read_sysreg(sctlr_el1)},
 *    @p{read_sysreg(ttbr0_el1)} and @p{read_sysreg(vbar_el1)}.
 *    @llrref{LLRQ_VCPU_HV_REPORT_STATE_01}
 *
 * @calls
 * - hv_printf()
 */
void hv_report_state(const hv_vcpu_t *vcpu)
{
    const hv_guest_regs_t *regs = &vcpu->arch.regs;
    const char *name = vcpu->vm->config->name;

    hv_printf("[hv] %s: PC 0x%lx PSTATE 0x%lx ESR 0x%lx FAR 0x%lx\n"
              "[hv] %s: SCTLR_EL1 0x%lx TTBR0_EL1 0x%lx VBAR_EL1 0x%lx\n",
              name, regs->elr, regs->spsr, read_sysreg(esr_el2),
              read_sysreg(far_el2), name, read_sysreg(sctlr_el1),
              read_sysreg(ttbr0_el1), read_sysreg(vbar_el1));
}

/**
 * @funcname report_fetch
 *
 * @description
 * Reports an instruction fetch of the guest outside its RAM.
 *
 * @params
 * @table
 * @row{vcpu, const hv_vcpu_t *, [in] The vCPU.}
 * @row{esr, uint64_t, [in] ESR_EL2 of the abort.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ipa, uint64_t, The guest-physical address (HPFAR_EL2 and FAR_EL2)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VCPU_REPORT_FETCH_01}: @p report_fetch() shall report an
 *   instruction fetch of a guest outside its RAM.
 *   @traced_from{SRQ_HV_MEM_002, SRQ_HV_ERR_001}
 *   @traces_to{LLRQ_VCPU_REPORT_FETCH_01}
 *
 * @llr
 * - @llrid{LLRQ_VCPU_REPORT_FETCH_01}: @p report_fetch() shall call
 *   @p hv_printf() once with @p{"[hv] %%s: instruction fetch from
 *   guest-physical address 0x%%lx outside its RAM (ESR 0x%%lx)\n"}, the name of
 *   the VM, the guest physical address (the bits of HPFAR_EL2 from
 *   @p{HPFAR_FIPA_SHIFT} up, shifted left by 12, with the bits
 *   @p{PAGE_OFFSET_MASK} of FAR_EL2) and @p esr, and then @p hv_report_state()
 *   once with @p vcpu.
 *   @traced_from{HLRQ_VCPU_REPORT_FETCH_01}
 *
 * @design
 * 1. Set @p ipa to @p{((read_sysreg(hpfar_el2) >> HPFAR_FIPA_SHIFT) << 12) |}
 *    @p{(read_sysreg(far_el2) & PAGE_OFFSET_MASK)}.
 *    @llrref{LLRQ_VCPU_REPORT_FETCH_01}
 * 2. Call @p hv_printf() with the arguments
 *    @p{"[hv] %%s: instruction fetch from guest-physical address "}
 *    @p{"0x%%lx outside its RAM (ESR 0x%%lx)\n"}, @p{vcpu->vm->config->name},
 *    @p ipa and @p esr. @llrref{LLRQ_VCPU_REPORT_FETCH_01}
 * 3. Call @p hv_report_state() with the argument @p vcpu.
 *    @llrref{LLRQ_VCPU_REPORT_FETCH_01}
 *
 * @calls
 * - hv_printf()
 * - hv_report_state()
 */
static void report_fetch(const hv_vcpu_t *vcpu, uint64_t esr)
{
    uint64_t ipa = ((read_sysreg(hpfar_el2) >> HPFAR_FIPA_SHIFT) << 12)
                   | (read_sysreg(far_el2) & PAGE_OFFSET_MASK);

    hv_printf("[hv] %s: instruction fetch from guest-physical address "
              "0x%lx outside its RAM (ESR 0x%lx)\n", vcpu->vm->config->name,
              ipa, esr);
    hv_report_state(vcpu);
}

/**
 * @funcname handle_sync
 *
 * @description
 * Handles a synchronous exception of the guest.
 *
 * @params
 * @table
 * @row{vcpu, hv_vcpu_t *, [in,out] The vCPU.}
 * @row{esr, uint64_t, [in] ESR_EL2.}
 * @endtable
 *
 * @return What the run loop does next.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{regs, hv_guest_regs_t *, The guest's saved registers}
 * @row{name, const char *, The VM's name}
 * @row{ec, uint32_t, The exception class}
 * @row{action, hv_action_e, What the run loop does next}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VCPU_HANDLE_SYNC_01}: If the synchronous exception of a guest
 *   is a wait instruction, @p handle_sync() shall make the guest go on after it
 *   and return @p{HV_CONTINUE}.
 *   @traced_from{SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_VCPU_HANDLE_SYNC_05}
 * - @hlrid{HLRQ_VCPU_HANDLE_SYNC_02}: If the synchronous exception of a guest
 *   is a hypervisor or secure monitor call, @p handle_sync() shall answer it as
 *   a power state call and return what the call asks the run loop to do next
 *   (@p{HV_CONTINUE}, @p{HV_STOP} or @p{HV_RESET}).
 *   @traced_from{SRQ_HV_DEV_005}
 *   @traces_to{LLRQ_VCPU_HANDLE_SYNC_01, LLRQ_VCPU_HANDLE_SYNC_02}
 * - @hlrid{HLRQ_VCPU_HANDLE_SYNC_03}: If the synchronous exception of a guest
 *   is an instruction fetch outside its RAM or an unexpected exception,
 *   @p handle_sync() shall print a message for the VM and return @p{HV_STOP}.
 *   @traced_from{SRQ_HV_MEM_002, SRQ_HV_ERR_001}
 *   @traces_to{LLRQ_VCPU_HANDLE_SYNC_04, LLRQ_VCPU_HANDLE_SYNC_06}
 * - @hlrid{HLRQ_VCPU_HANDLE_SYNC_04}: If the synchronous exception of a guest
 *   is a data abort, @p handle_sync() shall handle it as an access to a device
 *   and return what that handling gives (@p{HV_CONTINUE} or @p{HV_STOP}).
 *   @traced_from{SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_VCPU_HANDLE_SYNC_03}
 *
 * @llr
 * - @llrid{LLRQ_VCPU_HANDLE_SYNC_01}: If the exception class (the field
 *   @p{ESR_EC_MASK} at @p{ESR_EC_SHIFT} of @p esr) is @p{EC_HVC64},
 *   @p handle_sync() shall return the result of @p psci_guest_call() for
 *   @p vcpu and the bits @p{ESR_ISS_IMM16} of @p esr.
 *   @traced_from{HLRQ_VCPU_HANDLE_SYNC_02}
 * - @llrid{LLRQ_VCPU_HANDLE_SYNC_02}: If the exception class is @p{EC_SMC64},
 *   @p handle_sync() shall add 4 to @p elr of the saved registers of the vCPU
 *   and return the result of @p psci_guest_call() for @p vcpu and the bits
 *   @p{ESR_ISS_IMM16} of @p esr.
 *   @traced_from{HLRQ_VCPU_HANDLE_SYNC_02}
 * - @llrid{LLRQ_VCPU_HANDLE_SYNC_03}: If the exception class is
 *   @p{EC_DABT_LOW}, @p handle_sync() shall return the result of
 *   @p mmio_abort() for @p vcpu and @p esr.
 *   @traced_from{HLRQ_VCPU_HANDLE_SYNC_04}
 * - @llrid{LLRQ_VCPU_HANDLE_SYNC_04}: If the exception class is
 *   @p{EC_IABT_LOW}, @p handle_sync() shall call @p report_fetch() once with
 *   @p vcpu and @p esr, and return @p{HV_STOP}.
 *   @traced_from{HLRQ_VCPU_HANDLE_SYNC_03}
 * - @llrid{LLRQ_VCPU_HANDLE_SYNC_05}: If the exception class is @p{EC_WFX},
 *   @p handle_sync() shall add 4 to @p elr of the saved registers of the vCPU
 *   and return @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_VCPU_HANDLE_SYNC_01}
 * - @llrid{LLRQ_VCPU_HANDLE_SYNC_06}: If the exception class is none of
 *   @p{EC_HVC64}, @p{EC_SMC64}, @p{EC_DABT_LOW}, @p{EC_IABT_LOW} and
 *   @p{EC_WFX}, @p handle_sync() shall call @p hv_printf() once with
 *   @p{"[hv] %%s: unexpected exception (ESR 0x%%lx)\n"}, the name of the VM and
 *   @p esr, then @p hv_report_state() once with @p vcpu, and return
 *   @p{HV_STOP}.
 *   @traced_from{HLRQ_VCPU_HANDLE_SYNC_03}
 *
 * @design
 * 1. Set @p regs to the address of @p{vcpu->arch.regs}.
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_02}, @llrref{LLRQ_VCPU_HANDLE_SYNC_05}
 * 2. Set @p name to @p{vcpu->vm->config->name}.
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_06}
 * 3. Set @p ec to @p{(uint32_t) ((esr >> ESR_EC_SHIFT) & ESR_EC_MASK)}.
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_01}, @llrref{LLRQ_VCPU_HANDLE_SYNC_02},
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_03}, @llrref{LLRQ_VCPU_HANDLE_SYNC_04},
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_05}, @llrref{LLRQ_VCPU_HANDLE_SYNC_06}
 * 4. Set @p action to @p{HV_CONTINUE}. @llrref{LLRQ_VCPU_HANDLE_SYNC_05}
 * 5. Depending on @p{ec}: @llrref{LLRQ_VCPU_HANDLE_SYNC_01},
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_02}, @llrref{LLRQ_VCPU_HANDLE_SYNC_03},
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_04}, @llrref{LLRQ_VCPU_HANDLE_SYNC_05},
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_06}
 *    1. Case @p{EC_HVC64}: @llrref{LLRQ_VCPU_HANDLE_SYNC_01}
 *       1. Call @p psci_guest_call() with the arguments @p vcpu and
 *          @p{(uint32_t) (esr & ESR_ISS_IMM16)}, and store the result in
 *          @p action.
 *       2. Leave the switch.
 *    2. Case @p{EC_SMC64}: @llrref{LLRQ_VCPU_HANDLE_SYNC_02}
 *       1. Add @p{4U} to @p{regs->elr}.
 *       2. Call @p psci_guest_call() with the arguments @p vcpu and
 *          @p{(uint32_t) (esr & ESR_ISS_IMM16)}, and store the result in
 *          @p action.
 *       3. Leave the switch.
 *    3. Case @p{EC_DABT_LOW}: @llrref{LLRQ_VCPU_HANDLE_SYNC_03}
 *       1. Call @p mmio_abort() with the arguments @p vcpu and @p esr, and
 *          store the result in @p action.
 *       2. Leave the switch.
 *    4. Case @p{EC_IABT_LOW}: @llrref{LLRQ_VCPU_HANDLE_SYNC_04}
 *       1. Call @p report_fetch() with the arguments @p vcpu and @p esr.
 *       2. Set @p action to @p{HV_STOP}.
 *       3. Leave the switch.
 *    5. Case @p{EC_WFX}: @llrref{LLRQ_VCPU_HANDLE_SYNC_05}
 *       1. Add @p{4U} to @p{regs->elr}.
 *       2. Leave the switch.
 *    6. Otherwise (default): @llrref{LLRQ_VCPU_HANDLE_SYNC_06}
 *       1. Call @p hv_printf() with the arguments
 *          @p{"[hv] %%s: unexpected exception (ESR 0x%%lx)\n"}, @p name and
 *          @p esr.
 *       2. Call @p hv_report_state() with the argument @p vcpu.
 *       3. Set @p action to @p{HV_STOP}.
 *       4. Leave the switch.
 * 6. Return @p action. @llrref{LLRQ_VCPU_HANDLE_SYNC_01},
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_02}, @llrref{LLRQ_VCPU_HANDLE_SYNC_03},
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_04}, @llrref{LLRQ_VCPU_HANDLE_SYNC_05},
 *    @llrref{LLRQ_VCPU_HANDLE_SYNC_06}
 *
 * @calls
 * - psci_guest_call()
 * - mmio_abort()
 * - report_fetch()
 * - hv_printf()
 * - hv_report_state()
 */
static hv_action_e handle_sync(hv_vcpu_t *vcpu, uint64_t esr)
{
    hv_guest_regs_t *regs = &vcpu->arch.regs;
    const char *name = vcpu->vm->config->name;
    uint32_t ec = (uint32_t) ((esr >> ESR_EC_SHIFT) & ESR_EC_MASK);
    hv_action_e action = HV_CONTINUE;

    switch (ec) {
        case EC_HVC64:
            // ELR_EL2 is already past the hvc.
            action = psci_guest_call(vcpu, (uint32_t) (esr & ESR_ISS_IMM16));
            break;
        case EC_SMC64:
            regs->elr += 4U;    // A trapped smc: ELR_EL2 is the smc
            action = psci_guest_call(vcpu, (uint32_t) (esr & ESR_ISS_IMM16));
            break;
        case EC_DABT_LOW:
            action = mmio_abort(vcpu, esr);
            break;
        case EC_IABT_LOW:
            report_fetch(vcpu, esr);
            action = HV_STOP;
            break;
        case EC_WFX:
            regs->elr += 4U;    // Not trapped; skipped if it was
            break;
        default:
            hv_printf("[hv] %s: unexpected exception (ESR 0x%lx)\n", name,
                      esr);
            hv_report_state(vcpu);
            action = HV_STOP;
            break;
    }
    return action;
}

/**
 * @funcname handle_exit
 *
 * @description
 * Handles an exit of the guest of this CPU.
 *
 * @params
 * @table
 * @row{cpu, hv_cpu_t *, [in,out] The CPU.}
 * @row{exit, uint64_t, [in] The kind of exit (vectors.S).}
 * @endtable
 *
 * @return What the run loop does next.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{vcpu, hv_vcpu_t *, The CPU's vCPU}
 * @row{name, const char *, The VM's name}
 * @row{action, hv_action_e, What the run loop does next}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VCPU_HANDLE_EXIT_01}: If the exit of the guest is a physical
 *   interrupt or an FIQ (reported once), @p handle_exit() shall handle it and
 *   return @p{HV_CONTINUE}.
 *   @traced_from{SRQ_HV_CPU_010, SRQ_HV_INT_011}
 *   @traces_to{LLRQ_VCPU_HANDLE_EXIT_02, LLRQ_VCPU_HANDLE_EXIT_03,
 *     LLRQ_VCPU_HANDLE_EXIT_04}
 * - @hlrid{HLRQ_VCPU_HANDLE_EXIT_02}: If the exit of the guest is a system
 *   error or an exception from 32-bit code, @p handle_exit() shall print a
 *   message and its registers for the VM and return @p{HV_STOP}.
 *   @traced_from{SRQ_HV_ERR_001}
 *   @traces_to{LLRQ_VCPU_HANDLE_EXIT_05, LLRQ_VCPU_HANDLE_EXIT_06}
 * - @hlrid{HLRQ_VCPU_HANDLE_EXIT_03}: If the exit of the guest is a synchronous
 *   exception, @p handle_exit() shall handle it and return what its handling
 *   gives (@p{HV_CONTINUE}, @p{HV_STOP} or @p{HV_RESET}).
 *   @traced_from{SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_VCPU_HANDLE_EXIT_01}
 *
 * @llr
 * - @llrid{LLRQ_VCPU_HANDLE_EXIT_01}: If @p exit is @p{HV_EXIT_SYNC},
 *   @p handle_exit() shall return the result of @p handle_sync() for the vCPU
 *   of the CPU and ESR_EL2.
 *   @traced_from{HLRQ_VCPU_HANDLE_EXIT_03}
 * - @llrid{LLRQ_VCPU_HANDLE_EXIT_02}: If @p exit is @p{HV_EXIT_IRQ},
 *   @p handle_exit() shall call @p gic_handle_irq() once with @p cpu and return
 *   @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_VCPU_HANDLE_EXIT_01}
 * - @llrid{LLRQ_VCPU_HANDLE_EXIT_03}: If @p exit is @p{HV_EXIT_FIQ} and
 *   @p fiq_logged of the CPU is false, @p handle_exit() shall set @p fiq_logged
 *   to true, call @p hv_printf() once with @p{"[hv] CPU %%u: unexpected FIQ\n"}
 *   and the index of the CPU, and return @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_VCPU_HANDLE_EXIT_01}
 * - @llrid{LLRQ_VCPU_HANDLE_EXIT_04}: If @p exit is @p{HV_EXIT_FIQ} and
 *   @p fiq_logged of the CPU is true, @p handle_exit() shall return
 *   @p{HV_CONTINUE} without calling @p hv_printf().
 *   @traced_from{HLRQ_VCPU_HANDLE_EXIT_01}
 * - @llrid{LLRQ_VCPU_HANDLE_EXIT_05}: If @p exit is @p{HV_EXIT_SERROR},
 *   @p handle_exit() shall call @p hv_printf() once with
 *   @p{"[hv] %%s: SError (ESR 0x%%lx)\n"}, the name of the VM and ESR_EL2, then
 *   @p hv_report_state() once with the vCPU, and return @p{HV_STOP}.
 *   @traced_from{HLRQ_VCPU_HANDLE_EXIT_02}
 * - @llrid{LLRQ_VCPU_HANDLE_EXIT_06}: If @p exit is none of @p{HV_EXIT_SYNC},
 *   @p{HV_EXIT_IRQ}, @p{HV_EXIT_FIQ} and @p{HV_EXIT_SERROR}, @p handle_exit()
 *   shall call @p hv_printf() once with
 *   @p{"[hv] %%s: exception from AArch32 code, which isn't supported\n"} and
 *   the name of the VM, then @p hv_report_state() once with the vCPU, and
 *   return @p{HV_STOP}.
 *   @traced_from{HLRQ_VCPU_HANDLE_EXIT_02}
 *
 * @design
 * 1. Set @p vcpu to the address of @p{cpu->vcpu}.
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_01}, @llrref{LLRQ_VCPU_HANDLE_EXIT_05},
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_06}
 * 2. Set @p name to @p{vcpu->vm->config->name}.
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_05}, @llrref{LLRQ_VCPU_HANDLE_EXIT_06}
 * 3. Set @p action to @p{HV_CONTINUE}. @llrref{LLRQ_VCPU_HANDLE_EXIT_02},
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_03}, @llrref{LLRQ_VCPU_HANDLE_EXIT_04}
 * 4. If @p exit is equal to @p{HV_EXIT_SYNC}: @llrref{LLRQ_VCPU_HANDLE_EXIT_01}
 *    1. Call @p handle_sync() with the arguments @p vcpu and
 *       @p{read_sysreg(esr_el2)}, and store the result in @p action.
 * 5. Otherwise, if @p exit is equal to @p{HV_EXIT_IRQ}:
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_02}
 *    1. Call @p gic_handle_irq() with the argument @p cpu.
 * 6. Otherwise, if @p exit is equal to @p{HV_EXIT_FIQ}:
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_03}, @llrref{LLRQ_VCPU_HANDLE_EXIT_04}
 *    1. If @p{cpu->arch.fiq_logged} is false:
 *       1. Set @p{cpu->arch.fiq_logged} to @p true.
 *       2. Call @p hv_printf() with the arguments
 *          @p{"[hv] CPU %%u: unexpected FIQ\n"} and @p{cpu->index}.
 * 7. Otherwise, if @p exit is equal to @p{HV_EXIT_SERROR}:
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_05}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] %%s: SError (ESR 0x%%lx)\n"}, @p name and
 *       @p{read_sysreg(esr_el2)}.
 *    2. Call @p hv_report_state() with the argument @p vcpu.
 *    3. Set @p action to @p{HV_STOP}.
 * 8. Otherwise: @llrref{LLRQ_VCPU_HANDLE_EXIT_06}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] %%s: exception from AArch32 code, which isn't " "supported\n"}
 *       and @p name.
 *    2. Call @p hv_report_state() with the argument @p vcpu.
 *    3. Set @p action to @p{HV_STOP}.
 * 9. Return @p action. @llrref{LLRQ_VCPU_HANDLE_EXIT_01},
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_02}, @llrref{LLRQ_VCPU_HANDLE_EXIT_03},
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_04}, @llrref{LLRQ_VCPU_HANDLE_EXIT_05},
 *    @llrref{LLRQ_VCPU_HANDLE_EXIT_06}
 *
 * @calls
 * - handle_sync()
 * - gic_handle_irq()
 * - hv_printf()
 * - hv_report_state()
 */
static hv_action_e handle_exit(hv_cpu_t *cpu, uint64_t exit)
{
    hv_vcpu_t *vcpu = &cpu->vcpu;
    const char *name = vcpu->vm->config->name;
    hv_action_e action = HV_CONTINUE;

    if (exit == HV_EXIT_SYNC) {
        action = handle_sync(vcpu, read_sysreg(esr_el2));
    } else if (exit == HV_EXIT_IRQ) {
        gic_handle_irq(cpu);
    } else if (exit == HV_EXIT_FIQ) {
        if (!cpu->arch.fiq_logged) {
            cpu->arch.fiq_logged = true;
            hv_printf("[hv] CPU %u: unexpected FIQ\n", cpu->index);
        }
    } else if (exit == HV_EXIT_SERROR) {
        hv_printf("[hv] %s: SError (ESR 0x%lx)\n", name,
                  read_sysreg(esr_el2));
        hv_report_state(vcpu);
        action = HV_STOP;
    } else {
        hv_printf("[hv] %s: exception from AArch32 code, which isn't "
                  "supported\n", name);
        hv_report_state(vcpu);
        action = HV_STOP;
    }
    return action;
}

/**
 * @funcname hv_arch_vcpu_run
 *
 * @description
 * The run loop of a vCPU: runs the guest and handles its exit; a reset reloads
 * the VM, a stop halts the CPU. Doesn't return.
 *
 * @params
 * @table
 * @row{cpu, hv_cpu_t *, [in,out] The CPU.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{vcpu, hv_vcpu_t *, The CPU's vCPU}
 * @row{vm, hv_vm_t *, Its VM}
 * @row{exit, uint64_t, The kind of exit}
 * @row{action, hv_action_e, What to do after the exit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VCPU_HV_ARCH_VCPU_RUN_01}: @p hv_arch_vcpu_run() shall run the
 *   guest of a vCPU for ever, handling its exits.
 *   @traced_from{SRQ_HV_CPU_005, SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_VCPU_HV_ARCH_VCPU_RUN_01, LLRQ_VCPU_HV_ARCH_VCPU_RUN_04}
 * - @hlrid{HLRQ_VCPU_HV_ARCH_VCPU_RUN_02}: @p hv_arch_vcpu_run() shall load the
 *   VM again and restart it when its guest resets it.
 *   @traced_from{SRQ_HV_VM_007}
 *   @traces_to{LLRQ_VCPU_HV_ARCH_VCPU_RUN_02}
 * - @hlrid{HLRQ_VCPU_HV_ARCH_VCPU_RUN_03}: @p hv_arch_vcpu_run() shall stop
 *   only this VM, with a message, halting its CPU, when it must stop.
 *   @traced_from{SRQ_HV_ERR_001, SRQ_HV_ERR_002, SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_VCPU_HV_ARCH_VCPU_RUN_03}
 *
 * @llr
 * - @llrid{LLRQ_VCPU_HV_ARCH_VCPU_RUN_01}: @p hv_arch_vcpu_run() shall, again
 *   and again without returning, call @p hv_guest_enter() with the saved
 *   registers of the vCPU of the CPU, and then @p handle_exit() with @p cpu and
 *   the result of @p hv_guest_enter().
 *   @traced_from{HLRQ_VCPU_HV_ARCH_VCPU_RUN_01}
 * - @llrid{LLRQ_VCPU_HV_ARCH_VCPU_RUN_02}: If @p handle_exit() returns
 *   @p{HV_RESET}, @p hv_arch_vcpu_run() shall increment @p resets of the VM and
 *   call, in this order, @p vm_print() with the VM and @p{"reset"},
 *   @p vm_load() with the VM and @p hv_arch_vcpu_init() with the vCPU, before
 *   it enters the guest again.
 *   @traced_from{HLRQ_VCPU_HV_ARCH_VCPU_RUN_02}
 * - @llrid{LLRQ_VCPU_HV_ARCH_VCPU_RUN_03}: If @p handle_exit() returns
 *   @p{HV_STOP}, @p hv_arch_vcpu_run() shall call @p vm_print() with the VM and
 *   @p{"stopped"}, and then @p hv_halt_forever().
 *   @traced_from{HLRQ_VCPU_HV_ARCH_VCPU_RUN_03}
 * - @llrid{LLRQ_VCPU_HV_ARCH_VCPU_RUN_04}: If @p handle_exit() returns neither
 *   @p{HV_RESET} nor @p{HV_STOP}, @p hv_arch_vcpu_run() shall enter the guest
 *   again without calling @p vm_print().
 *   @traced_from{HLRQ_VCPU_HV_ARCH_VCPU_RUN_01}
 *
 * @design
 * 1. Set @p vcpu to the address of @p{cpu->vcpu}.
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_RUN_01},
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_RUN_02}
 * 2. Set @p vm to @p{vcpu->vm}. @llrref{LLRQ_VCPU_HV_ARCH_VCPU_RUN_02},
 *    @llrref{LLRQ_VCPU_HV_ARCH_VCPU_RUN_03}
 * 3. While @p true is true: @llrref{LLRQ_VCPU_HV_ARCH_VCPU_RUN_01}
 *    1. Call @p hv_guest_enter() with the address of @p{vcpu->arch.regs}, and
 *       store the result in @p exit.
 *    2. Call @p handle_exit() with the arguments @p cpu and @p exit, and store
 *       the result in @p action.
 *    3. If @p action is equal to @p{HV_RESET}:
 *       @llrref{LLRQ_VCPU_HV_ARCH_VCPU_RUN_02}
 *       1. Increment @p{vm->resets}.
 *       2. Call @p vm_print() with the arguments @p vm and @p{"reset"}.
 *       3. Call @p vm_load() with the argument @p vm.
 *       4. Call @p hv_arch_vcpu_init() with the argument @p vcpu.
 *    4. Otherwise, if @p action is equal to @p{HV_STOP}:
 *       @llrref{LLRQ_VCPU_HV_ARCH_VCPU_RUN_03},
 *       @llrref{LLRQ_VCPU_HV_ARCH_VCPU_RUN_04}
 *       1. Call @p vm_print() with the arguments @p vm and @p{"stopped"}.
 *       2. Call @p hv_halt_forever().
 *
 * @calls
 * - hv_guest_enter()
 * - handle_exit()
 * - vm_print()
 * - vm_load()
 * - hv_arch_vcpu_init()
 * - hv_halt_forever()
 */
void hv_arch_vcpu_run(hv_cpu_t *cpu)
{
    hv_vcpu_t *vcpu = &cpu->vcpu;
    hv_vm_t *vm = vcpu->vm;

    while (true) {
        uint64_t exit = hv_guest_enter(&vcpu->arch.regs);
        hv_action_e action = handle_exit(cpu, exit);

        if (action == HV_RESET) {
            // As at power-on: the image is loaded again and restarts.
            vm->resets++;
            vm_print(vm, "reset");
            vm_load(vm);
            hv_arch_vcpu_init(vcpu);
        } else if (action == HV_STOP) {
            // Only this VM stops; the other CPUs go on.
            vm_print(vm, "stopped");
            hv_halt_forever();
        } else {
            // Run the guest again.
        }
    }
}
