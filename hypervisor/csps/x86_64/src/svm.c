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
 * arch/x86_64/; svm_enable_cpu(), svm_vcpu_init() and svm_vcpu_run() are
 * now hv_arch_cpu_enable(), hv_arch_vcpu_init() and hv_arch_vcpu_run(),
 * called by the common code, and the SVM state is in the arch parts of the
 * structures. Doxygen headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * hv_action_e (was hv_action_t); the macros and the _Static_asserts are in
 * arch/svm.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/svm.c (the code of the processor architecture is in
 * hypervisor/csps); memset() of the library shared with the kernel replaces
 * hv_memset().
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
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
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: handle_hlt() looks for an
 * interrupt of the timer that has come already before it waits for the next
 * one: a timer that interrupts once gives no other.
 */

/**
 * @file
 * AMD SVM back end: enabling SVM on a CPU, the initial guest state (as a
 * Multiboot loader leaves it), the run loop of a vCPU and the handling of
 * \#VMEXITs. QEMU's TCG emulates SVM with nested paging, but not the next-RIP
 * save or decode assists: the intercepted instructions are skipped by their
 * fixed lengths (IOIO exits give the next RIP), and nothing is decoded.
 */

#include <arch/internal.h>

static uint8_t msrpm[SVM_MSRPM_SIZE] HV_ALIGNED(4096);

/**
 * @funcname svm_pa
 *
 * @description
 * Returns the physical address of a VMCB, save area or permission map
 * (identity-mapped), as the CPU wants it.
 *
 * @params
 * @table
 * @row{p, const void *, [in] The structure.}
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
 * - @hlrid{HLRQ_SVM_SVM_PA_01}: @p svm_pa() shall give the physical address of
 *   a structure of SVM, which the hypervisor maps at the same address.
 *   @traced_from{SRQ_HV_CPU_005}
 *   @traces_to{LLRQ_SVM_SVM_PA_01}
 *
 * @llr
 * - @llrid{LLRQ_SVM_SVM_PA_01}: @p svm_pa() shall return the address of the
 *   structure.
 *   @traced_from{HLRQ_SVM_SVM_PA_01}
 *
 * @design
 * 1. Return @p{(uint64_t) (uintptr_t) p}. @llrref{LLRQ_SVM_SVM_PA_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 and Rule 11.6 deviation (svm_pa()): the VMCB,
 * the host save area and the permission maps are given to the CPU by
 * their physical addresses (identity-mapped), converted from pointers.
 */
static uint64_t svm_pa(const void *p)
{
    return (uint64_t) (uintptr_t) p;
}

/**
 * @funcname svm_supported
 *
 * @description
 * Checks that the CPU has AMD SVM with nested paging, not disabled by the
 * firmware, and reports what is missing.
 *
 * @return true if SVM with nested paging can be used.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{regs, uint32_t[4], The CPUID results}
 * @row{svm, bool, Whether SVM is there and enabled}
 * @row{npt, bool, Whether nested paging is there}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_SVM_SUPPORTED_01}: If the processor has AMD SVM with nested
 *   paging, not disabled by the firmware, @p svm_supported() shall return true
 *   without a message.
 *   @traced_from{SRQ_HV_BOOT_003, SRQ_HV_BOOT_008, SRQ_HV_GEN_002}
 *   @traces_to{LLRQ_SVM_SVM_SUPPORTED_04}
 * - @hlrid{HLRQ_SVM_SVM_SUPPORTED_02}: If the processor has no AMD SVM,
 *   @p svm_supported() shall print that the CPU has no AMD SVM and return
 *   false.
 *   @traced_from{SRQ_HV_BOOT_003, SRQ_HV_BOOT_008}
 *   @traces_to{LLRQ_SVM_SVM_SUPPORTED_01}
 * - @hlrid{HLRQ_SVM_SVM_SUPPORTED_03}: If the firmware disabled SVM,
 *   @p svm_supported() shall print that SVM is disabled by the firmware and
 *   that the CPU has no AMD SVM, and return false.
 *   @traced_from{SRQ_HV_BOOT_003, SRQ_HV_BOOT_008}
 *   @traces_to{LLRQ_SVM_SVM_SUPPORTED_02}
 * - @hlrid{HLRQ_SVM_SVM_SUPPORTED_04}: If the processor has SVM but no nested
 *   paging, @p svm_supported() shall print that the CPU has no nested paging
 *   (NPT) and return false.
 *   @traced_from{SRQ_HV_BOOT_003, SRQ_HV_BOOT_008}
 *   @traces_to{LLRQ_SVM_SVM_SUPPORTED_03}
 *
 * @llr
 * - @llrid{LLRQ_SVM_SVM_SUPPORTED_01}: If @p{CPUID_EXT_ECX_SVM} is not set in
 *   ECX of @p x86_cpuid() for @p{CPUID_EXT_FEATURES}, @p svm_supported() shall
 *   call @p hv_printf() once with @p{"[hv] the CPU has no AMD SVM\n"} and
 *   return false, without reading @p{MSR_VM_CR}.
 *   @traced_from{HLRQ_SVM_SVM_SUPPORTED_02}
 * - @llrid{LLRQ_SVM_SVM_SUPPORTED_02}: If @p{CPUID_EXT_ECX_SVM} is set in ECX
 *   of @p x86_cpuid() for @p{CPUID_EXT_FEATURES} and @p{VM_CR_SVMDIS} is set in
 *   @p{MSR_VM_CR} (@p x86_rdmsr()), @p svm_supported() shall call
 *   @p hv_printf() with @p{"[hv] SVM is disabled by the firmware\n"} and then
 *   with @p{"[hv] the CPU has no AMD SVM\n"}, and return false.
 *   @traced_from{HLRQ_SVM_SVM_SUPPORTED_03}
 * - @llrid{LLRQ_SVM_SVM_SUPPORTED_03}: If @p{CPUID_EXT_ECX_SVM} is set,
 *   @p{VM_CR_SVMDIS} is not set in @p{MSR_VM_CR} and @p{CPUID_SVM_EDX_NPT} is
 *   not set in EDX of @p x86_cpuid() for @p{CPUID_SVM_FEATURES},
 *   @p svm_supported() shall call @p hv_printf() once with
 *   @p{"[hv] the CPU has no nested paging (NPT)\n"} and return false.
 *   @traced_from{HLRQ_SVM_SVM_SUPPORTED_04}
 * - @llrid{LLRQ_SVM_SVM_SUPPORTED_04}: If @p{CPUID_EXT_ECX_SVM} is set,
 *   @p{VM_CR_SVMDIS} is not set in @p{MSR_VM_CR} and @p{CPUID_SVM_EDX_NPT} is
 *   set in EDX of @p x86_cpuid() for @p{CPUID_SVM_FEATURES}, @p svm_supported()
 *   shall return true without calling @p hv_printf().
 *   @traced_from{HLRQ_SVM_SVM_SUPPORTED_01}
 *
 * @design
 * 1. Set @p npt to @p false. @llrref{LLRQ_SVM_SVM_SUPPORTED_01}
 * 2. Call @p x86_cpuid() with the arguments @p{CPUID_EXT_FEATURES}, @p{0U} and
 *    @p regs. @llrref{LLRQ_SVM_SVM_SUPPORTED_01},
 *    @llrref{LLRQ_SVM_SVM_SUPPORTED_02}, @llrref{LLRQ_SVM_SVM_SUPPORTED_03},
 *    @llrref{LLRQ_SVM_SVM_SUPPORTED_04}
 * 3. Set @p svm to @p{(regs[2] & CPUID_EXT_ECX_SVM) != 0U}.
 *    @llrref{LLRQ_SVM_SVM_SUPPORTED_01}, @llrref{LLRQ_SVM_SVM_SUPPORTED_02},
 *    @llrref{LLRQ_SVM_SVM_SUPPORTED_03}, @llrref{LLRQ_SVM_SVM_SUPPORTED_04}
 * 4. If @p svm is true: @llrref{LLRQ_SVM_SVM_SUPPORTED_02},
 *    @llrref{LLRQ_SVM_SVM_SUPPORTED_03}, @llrref{LLRQ_SVM_SVM_SUPPORTED_04}
 *    1. Call @p x86_cpuid() with the arguments @p{CPUID_SVM_FEATURES}, @p{0U}
 *       and @p regs.
 *    2. Set @p npt to @p{(regs[3] & CPUID_SVM_EDX_NPT) != 0U}.
 *    3. If @p{(x86_rdmsr(MSR_VM_CR) & VM_CR_SVMDIS)} is not equal to @p{0U}:
 *       @llrref{LLRQ_SVM_SVM_SUPPORTED_02}
 *       1. Call @p hv_printf() with the argument
 *          @p{"[hv] SVM is disabled by the firmware\n"}.
 *       2. Set @p svm to @p false.
 * 5. If @p svm is false: @llrref{LLRQ_SVM_SVM_SUPPORTED_01},
 *    @llrref{LLRQ_SVM_SVM_SUPPORTED_02}
 *    1. Call @p hv_printf() with the argument
 *       @p{"[hv] the CPU has no AMD SVM\n"}.
 * 6. Otherwise, if @p npt is false: @llrref{LLRQ_SVM_SVM_SUPPORTED_03},
 *    @llrref{LLRQ_SVM_SVM_SUPPORTED_04}
 *    1. Call @p hv_printf() with the argument
 *       @p{"[hv] the CPU has no nested paging (NPT)\n"}.
 * 7. Return @p{svm && npt}. @llrref{LLRQ_SVM_SVM_SUPPORTED_01},
 *    @llrref{LLRQ_SVM_SVM_SUPPORTED_02}, @llrref{LLRQ_SVM_SVM_SUPPORTED_03},
 *    @llrref{LLRQ_SVM_SVM_SUPPORTED_04}
 *
 * @calls
 * - x86_cpuid()
 * - x86_rdmsr()
 * - hv_printf()
 */
bool svm_supported(void)
{
    uint32_t regs[4];
    bool svm;
    bool npt = false;

    // SVM in the extended features; NPT and VM_CR only exist with SVM.
    x86_cpuid(CPUID_EXT_FEATURES, 0U, regs);
    svm = (regs[2] & CPUID_EXT_ECX_SVM) != 0U;
    if (svm) {
        x86_cpuid(CPUID_SVM_FEATURES, 0U, regs);
        npt = (regs[3] & CPUID_SVM_EDX_NPT) != 0U;
        if ((x86_rdmsr(MSR_VM_CR) & VM_CR_SVMDIS) != 0U) {
            hv_printf("[hv] SVM is disabled by the firmware\n");
            svm = false;
        }
    }
    if (!svm) {
        hv_printf("[hv] the CPU has no AMD SVM\n");
    } else if (!npt) {
        hv_printf("[hv] the CPU has no nested paging (NPT)\n");
    } else {
        // Supported.
    }
    return svm && npt;
}

/**
 * @funcname svm_init
 *
 * @description
 * Sets up what all vCPUs share: the MSR permission map, with every MSR
 * access exiting (see handle_msr()).
 *
 * @globals
 * @table
 * @row{msrpm, uint8_t[SVM_MSRPM_SIZE], The MSR permission map}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_SVM_INIT_01}: @p svm_init() shall make every access of a
 *   guest to a model specific register exit to the hypervisor.
 *   @traced_from{SRQ_HV_CPU_010, SRQ_HV_CPU_006}
 *   @traces_to{LLRQ_SVM_SVM_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_SVM_SVM_INIT_01}: @p svm_init() shall set every byte of
 *   @p msrpm to @p{0xFF} with @p memset().
 *   @traced_from{HLRQ_SVM_SVM_INIT_01}
 *
 * @design
 * 1. Call @p memset() with the arguments @p msrpm, @p{0xFF} and
 *    @p{sizeof(msrpm)}. @llrref{LLRQ_SVM_SVM_INIT_01}
 *
 * @calls
 * - memset()
 */
void svm_init(void)
{
    // Every MSR access exits (see handle_msr()).
    (void) memset(msrpm, 0xFF, sizeof(msrpm));
}

/**
 * @funcname hv_arch_cpu_enable
 *
 * @description
 * Enables SVM on this CPU and gives its vCPU a VMCB and an ASID.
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
 * @row{vmcbs, static vmcb_t[HV_MAX_CPUS], The VMCB of each vCPU}
 * @row{host_save_areas, static uint8_t[HV_MAX_CPUS][HV_PAGE_SIZE], The host
 *   save area of each CPU}
 * @row{vcpu, hv_vcpu_t *, The CPU's vCPU}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_HV_ARCH_CPU_ENABLE_01}: @p hv_arch_cpu_enable() shall
 *   enable SVM on the calling CPU and give its vCPU a control block and an
 *   address space identifier.
 *   @traced_from{SRQ_HV_CPU_005}
 *   @traces_to{LLRQ_SVM_HV_ARCH_CPU_ENABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_SVM_HV_ARCH_CPU_ENABLE_01}: @p hv_arch_cpu_enable() shall set
 *   @p{EFER_SVME} in @p{MSR_EFER} (@p x86_rdmsr(), @p x86_wrmsr()), write the
 *   address of the host save area of the index of the CPU (@p svm_pa()) to
 *   @p{MSR_VM_HSAVE_PA}, and set, in the vCPU of the CPU, @p vmcb to the VMCB
 *   of the index of the CPU, @p vmcb_pa to the address of that VMCB (@p
 *   svm_pa()) and @p asid to the index of the CPU plus 1.
 *   @traced_from{HLRQ_SVM_HV_ARCH_CPU_ENABLE_01}
 *
 * @design
 * 1. Set @p vcpu to the address of @p{cpu->vcpu}.
 *    @llrref{LLRQ_SVM_HV_ARCH_CPU_ENABLE_01}
 * 2. Call @p x86_wrmsr() with the arguments @p{MSR_EFER} and
 *    @p{x86_rdmsr(MSR_EFER) | EFER_SVME}.
 *    @llrref{LLRQ_SVM_HV_ARCH_CPU_ENABLE_01}
 * 3. Call @p x86_wrmsr() with the arguments @p{MSR_VM_HSAVE_PA} and
 *    @p{svm_pa(host_save_areas[cpu->index])}.
 *    @llrref{LLRQ_SVM_HV_ARCH_CPU_ENABLE_01}
 * 4. Set @p{vcpu->arch.vmcb} to the address of @p{vmcbs[cpu->index]}.
 *    @llrref{LLRQ_SVM_HV_ARCH_CPU_ENABLE_01}
 * 5. Call @p svm_pa() with the argument @p{vcpu->arch.vmcb}, and store the
 *    result in @p{vcpu->arch.vmcb_pa}. @llrref{LLRQ_SVM_HV_ARCH_CPU_ENABLE_01}
 * 6. Set @p{vcpu->arch.asid} to @p{cpu->index + 1U}.
 *    @llrref{LLRQ_SVM_HV_ARCH_CPU_ENABLE_01}
 *
 * @calls
 * - x86_wrmsr()
 * - x86_rdmsr()
 * - svm_pa()
 */
void hv_arch_cpu_enable(hv_cpu_t *cpu)
{
    static vmcb_t vmcbs[HV_MAX_CPUS] HV_ALIGNED(4096);
    static uint8_t host_save_areas[HV_MAX_CPUS][HV_PAGE_SIZE]
        HV_ALIGNED(4096);
    hv_vcpu_t *vcpu = &cpu->vcpu;

    // VMRUN keeps the host state in this CPU's save area.
    x86_wrmsr(MSR_EFER, x86_rdmsr(MSR_EFER) | EFER_SVME);
    x86_wrmsr(MSR_VM_HSAVE_PA, svm_pa(host_save_areas[cpu->index]));
    vcpu->arch.vmcb = &vmcbs[cpu->index];
    vcpu->arch.vmcb_pa = svm_pa(vcpu->arch.vmcb);
    vcpu->arch.asid = cpu->index + 1U;   // ASID 0 is the host's
}

/**
 * @funcname set_segment
 *
 * @description
 * Sets a segment register of the VMCB save area, with base 0.
 *
 * @params
 * @table
 * @row{seg, vmcb_segment_t *, [out] The segment register.}
 * @row{selector, uint16_t, [in] The selector.}
 * @row{attrib, uint16_t, [in] The attributes, in the VMCB format.}
 * @row{limit, uint32_t, [in] The limit.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_SET_SEGMENT_01}: @p set_segment() shall set a segment
 *   register of the initial state of a guest, with base 0.
 *   @traced_from{SRQ_HV_VM_005}
 *   @traces_to{LLRQ_SVM_SET_SEGMENT_01}
 *
 * @llr
 * - @llrid{LLRQ_SVM_SET_SEGMENT_01}: @p set_segment() shall set @p selector,
 *   @p attrib and @p limit of the segment to the arguments of the same names,
 *   and its @p base to 0.
 *   @traced_from{HLRQ_SVM_SET_SEGMENT_01}
 *
 * @design
 * 1. Set @p{seg->selector} to @p selector. @llrref{LLRQ_SVM_SET_SEGMENT_01}
 * 2. Set @p{seg->attrib} to @p attrib. @llrref{LLRQ_SVM_SET_SEGMENT_01}
 * 3. Set @p{seg->limit} to @p limit. @llrref{LLRQ_SVM_SET_SEGMENT_01}
 * 4. Set @p{seg->base} to @p{0U}. @llrref{LLRQ_SVM_SET_SEGMENT_01}
 *
 * @calls
 * None.
 */
static void set_segment(vmcb_segment_t *seg, uint16_t selector,
                        uint16_t attrib, uint32_t limit)
{
    seg->selector = selector;
    seg->attrib = attrib;
    seg->limit = limit;
    seg->base = 0U;
}

/**
 * @funcname hv_arch_vcpu_init
 *
 * @description
 * Sets the initial state of a vCPU, at the VM's first start and each reset,
 * as a Multiboot loader leaves it: 32-bit protected mode with flat
 * segments, paging off, interrupts off, EAX the Multiboot magic and EBX the
 * address of the Multiboot information.
 *
 * @params
 * @table
 * @row{vcpu, hv_vcpu_t *, [in,out] The vCPU.}
 * @endtable
 *
 * @globals
 * @table
 * @row{msrpm, uint8_t[SVM_MSRPM_SIZE], The MSR permission map}
 * @endtable
 *
 * @locals
 * @table
 * @row{vmcb, vmcb_t *, The vCPU's VMCB}
 * @row{c, vmcb_control_t *, Its control area}
 * @row{s, vmcb_save_t *, Its save area}
 * @row{vm, const hv_vm_t *, The vCPU's VM}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_HV_ARCH_VCPU_INIT_01}: @p hv_arch_vcpu_init() shall set the
 *   state of a vCPU at the first start of its VM and at each reset as a
 *   Multiboot boot loader leaves it: 32-bit protected mode with flat segments,
 *   paging and interrupts off, the Multiboot magic in EAX and the address of
 *   the Multiboot information in EBX, at the entry point of the image.
 *   @traced_from{SRQ_HV_VM_005}
 *   @traces_to{LLRQ_SVM_HV_ARCH_VCPU_INIT_04, LLRQ_SVM_HV_ARCH_VCPU_INIT_05,
 *     LLRQ_SVM_HV_ARCH_VCPU_INIT_06}
 * - @hlrid{HLRQ_SVM_HV_ARCH_VCPU_INIT_02}: @p hv_arch_vcpu_init() shall make
 *   the guest exit to the hypervisor for physical interrupts, CPUID, HLT, port
 *   and MSR access, a triple fault, the virtualization instructions, INVLPGA,
 *   MONITOR and MWAIT, and run it with the nested page tables of its VM.
 *   @traced_from{SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_SVM_HV_ARCH_VCPU_INIT_01, LLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 * - @hlrid{HLRQ_SVM_HV_ARCH_VCPU_INIT_03}: @p hv_arch_vcpu_init() shall make
 *   the time stamp counter of the guest start at 0.
 *   @traced_from{SRQ_HV_TMR_001}
 *   @traces_to{LLRQ_SVM_HV_ARCH_VCPU_INIT_03}
 *
 * @llr
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_INIT_01}: @p hv_arch_vcpu_init() shall set
 *   every byte of the VMCB of the vCPU to 0 with @p memset(), and then set, in
 *   its control area, @p intercept_misc1 to @p{SVM_INTERCEPT_INTR |
 *   SVM_INTERCEPT_CPUID | SVM_INTERCEPT_HLT | SVM_INTERCEPT_INVLPGA |
 *   SVM_INTERCEPT_IOIO | SVM_INTERCEPT_MSR | SVM_INTERCEPT_SHUTDOWN} and
 *   @p intercept_misc2 to @p{SVM_INTERCEPT_VMRUN | SVM_INTERCEPT_VMMCALL |
 *   SVM_INTERCEPT_VMLOAD | SVM_INTERCEPT_VMSAVE | SVM_INTERCEPT_STGI |
 *   SVM_INTERCEPT_CLGI | SVM_INTERCEPT_SKINIT | SVM_INTERCEPT_MONITOR |
 *   SVM_INTERCEPT_MWAIT}.
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_INIT_02}: @p hv_arch_vcpu_init() shall set, in
 *   the control area of the VMCB, @p iopm_base_pa to @p iopm_pa of the VM,
 *   @p msrpm_base_pa to the address of @p msrpm (@p svm_pa()), @p guest_asid to
 *   @p asid of the vCPU, @p int_ctl to @p{SVM_INT_CTL_V_INTR_MASKING |
 *   SVM_INT_CTL_V_INTR_PRIO | SVM_INT_CTL_V_IGN_TPR}, @p nested_ctl to
 *   @p{SVM_NESTED_NP_ENABLE} and @p nested_cr3 to @p npt_root of the VM, and
 *   set @p flush_tlb of the vCPU to true.
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_INIT_03}: @p hv_arch_vcpu_init() shall set
 *   @p tsc_offset of the control area of the VMCB to 0 minus the result of
 *   @p x86_rdtsc().
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_INIT_03}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}: @p hv_arch_vcpu_init() shall set
 *   with @p set_segment(), in the save area of the VMCB, @p cs to
 *   @p{GUEST_CODE_SELECTOR}, @p{SEG_ATTRIB_CODE32} and the limit
 *   @p{0xFFFFFFFF}, each of @p ds, @p es, @p fs, @p gs and @p ss to
 *   @p{GUEST_DATA_SELECTOR}, @p{SEG_ATTRIB_DATA32} and the limit
 *   @p{0xFFFFFFFF}, @p gdtr to 0, 0 and the limit 0, @p idtr to 0, 0 and the
 *   limit @p{0x3FF}, @p ldtr to 0, @p{SEG_ATTRIB_LDT} and the limit @p{0xFFFF},
 *   and @p tr to 0, @p{SEG_ATTRIB_TSS_BUSY} and the limit @p{0xFFFF}.
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_INIT_01}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}: @p hv_arch_vcpu_init() shall set, in
 *   the save area of the VMCB, @p cpl to 0, @p efer to @p{EFER_SVME}, @p cr0 to
 *   @p{X86_CR0_PE | X86_CR0_ET}, @p cr3 and @p cr4 to 0, @p dr6 to
 *   @p{GUEST_DR6}, @p dr7 to @p{GUEST_DR7}, @p rflags to @p{GUEST_RFLAGS},
 *   @p rip to the entry of the configuration of the VM, @p rsp to 0, @p rax to
 *   @p{MULTIBOOT_BOOT_MAGIC} and @p g_pat to @p{GUEST_PAT}.
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_INIT_01}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_INIT_06}: @p hv_arch_vcpu_init() shall set
 *   every byte of the saved registers @p regs of the vCPU to 0 with
 *   @p memset(), and then set their @p rbx to @p{HV_GUEST_MBI}.
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_INIT_01}
 *
 * @design
 * 1. Set @p vmcb to @p{vcpu->arch.vmcb}.
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_01},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_03},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 2. Set @p c to the address of @p{vmcb->control}.
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_01},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_03}
 * 3. Set @p s to the address of @p{vmcb->save}.
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 4. Set @p vm to @p{vcpu->vm}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 5. Call @p memset() with the arguments @p vmcb, @p 0 and @p{sizeof(*vmcb)}.
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_01}
 * 6. Set @p{c->intercept_misc1} to
 *    @p{SVM_INTERCEPT_INTR | SVM_INTERCEPT_CPUID | SVM_INTERCEPT_HLT |}
 *    @p{SVM_INTERCEPT_INVLPGA | SVM_INTERCEPT_IOIO | SVM_INTERCEPT_MSR |}
 *    @p{SVM_INTERCEPT_SHUTDOWN}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_01}
 * 7. Set @p{c->intercept_misc2} to
 *    @p{SVM_INTERCEPT_VMRUN | SVM_INTERCEPT_VMMCALL | SVM_INTERCEPT_VMLOAD |}
 *    @p{SVM_INTERCEPT_VMSAVE | SVM_INTERCEPT_STGI | SVM_INTERCEPT_CLGI |}
 *    @p{SVM_INTERCEPT_SKINIT | SVM_INTERCEPT_MONITOR | SVM_INTERCEPT_MWAIT}.
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_01}
 * 8. Set @p{c->iopm_base_pa} to @p{vm->arch.iopm_pa}.
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 * 9. Call @p svm_pa() with the argument @p msrpm, and store the result in
 *    @p{c->msrpm_base_pa}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 * 10. Set @p{c->tsc_offset} to @p{0U - x86_rdtsc()}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_03}
 * 11. Set @p{c->guest_asid} to @p{vcpu->arch.asid}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 * 12. Set @p{c->int_ctl} to
 *     @p{SVM_INT_CTL_V_INTR_MASKING | SVM_INT_CTL_V_INTR_PRIO |}
 *     @p{SVM_INT_CTL_V_IGN_TPR}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 * 13. Set @p{c->nested_ctl} to @p{SVM_NESTED_NP_ENABLE}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 * 14. Set @p{c->nested_cr3} to @p{vm->arch.npt_root}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 * 15. Call @p set_segment() with the arguments the address of @p{s->cs},
 *     @p{GUEST_CODE_SELECTOR}, @p{SEG_ATTRIB_CODE32} and @p{0xFFFFFFFFU}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 16. Call @p set_segment() with the arguments the address of @p{s->ds},
 *     @p{GUEST_DATA_SELECTOR}, @p{SEG_ATTRIB_DATA32} and @p{0xFFFFFFFFU}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 17. Call @p set_segment() with the arguments the address of @p{s->es},
 *     @p{GUEST_DATA_SELECTOR}, @p{SEG_ATTRIB_DATA32} and @p{0xFFFFFFFFU}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 18. Call @p set_segment() with the arguments the address of @p{s->fs},
 *     @p{GUEST_DATA_SELECTOR}, @p{SEG_ATTRIB_DATA32} and @p{0xFFFFFFFFU}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 19. Call @p set_segment() with the arguments the address of @p{s->gs},
 *     @p{GUEST_DATA_SELECTOR}, @p{SEG_ATTRIB_DATA32} and @p{0xFFFFFFFFU}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 20. Call @p set_segment() with the arguments the address of @p{s->ss},
 *     @p{GUEST_DATA_SELECTOR}, @p{SEG_ATTRIB_DATA32} and @p{0xFFFFFFFFU}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 21. Call @p set_segment() with the arguments the address of @p{s->gdtr},
 *     @p{0U}, @p{0U} and @p{0U}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 22. Call @p set_segment() with the arguments the address of @p{s->idtr},
 *     @p{0U}, @p{0U} and @p{0x3FFU}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 23. Call @p set_segment() with the arguments the address of @p{s->ldtr},
 *     @p{0U}, @p{SEG_ATTRIB_LDT} and @p{0xFFFFU}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 24. Call @p set_segment() with the arguments the address of @p{s->tr},
 *     @p{0U}, @p{SEG_ATTRIB_TSS_BUSY} and @p{0xFFFFU}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_04}
 * 25. Set @p{s->cpl} to @p{0U}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 26. Set @p{s->efer} to @p{EFER_SVME}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 27. Set @p{s->cr0} to @p{X86_CR0_PE | X86_CR0_ET}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 28. Set @p{s->cr3} to @p{0U}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 29. Set @p{s->cr4} to @p{0U}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 30. Set @p{s->dr6} to @p{GUEST_DR6}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 31. Set @p{s->dr7} to @p{GUEST_DR7}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 32. Set @p{s->rflags} to @p{GUEST_RFLAGS}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 33. Set @p{s->rip} to @p{vm->config->entry}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 34. Set @p{s->rsp} to @p{0U}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 35. Set @p{s->rax} to @p{MULTIBOOT_BOOT_MAGIC}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 36. Set @p{s->g_pat} to @p{GUEST_PAT}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_05}
 * 37. Call @p memset() with the arguments the address of @p{vcpu->arch.regs},
 *     @p 0 and @p{sizeof(vcpu->arch.regs)}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_06}
 * 38. Set @p{vcpu->arch.regs.rbx} to @p{HV_GUEST_MBI}.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_06}
 * 39. Set @p{vcpu->arch.flush_tlb} to @p true.
 *     @llrref{LLRQ_SVM_HV_ARCH_VCPU_INIT_02}
 *
 * @calls
 * - memset()
 * - svm_pa()
 * - x86_rdtsc()
 * - set_segment()
 */
void hv_arch_vcpu_init(hv_vcpu_t *vcpu)
{
    vmcb_t *vmcb = vcpu->arch.vmcb;
    vmcb_control_t *c = &vmcb->control;
    vmcb_save_t *s = &vmcb->save;
    const hv_vm_t *vm = vcpu->vm;

    (void) memset(vmcb, 0, sizeof(*vmcb));

    /*
     * Exits: physical interrupts, the instructions the hypervisor
     * emulates (CPUID, HLT, port I/O, MSRs), triple faults, and the SVM
     * and MONITOR/MWAIT instructions, which the guest doesn't get.
     */
    c->intercept_misc1 = SVM_INTERCEPT_INTR | SVM_INTERCEPT_CPUID
                         | SVM_INTERCEPT_HLT | SVM_INTERCEPT_INVLPGA
                         | SVM_INTERCEPT_IOIO | SVM_INTERCEPT_MSR
                         | SVM_INTERCEPT_SHUTDOWN;
    c->intercept_misc2 = SVM_INTERCEPT_VMRUN | SVM_INTERCEPT_VMMCALL
                         | SVM_INTERCEPT_VMLOAD | SVM_INTERCEPT_VMSAVE
                         | SVM_INTERCEPT_STGI | SVM_INTERCEPT_CLGI
                         | SVM_INTERCEPT_SKINIT | SVM_INTERCEPT_MONITOR
                         | SVM_INTERCEPT_MWAIT;
    c->iopm_base_pa = vm->arch.iopm_pa;     // Per VM: its serial ports differ
    c->msrpm_base_pa = svm_pa(msrpm);
    c->tsc_offset = 0U - x86_rdtsc();   // The guest's TSC starts at 0
    c->guest_asid = vcpu->arch.asid;
    // The guest's IF masks only virtual interrupts (V_IRQ, any priority).
    c->int_ctl = SVM_INT_CTL_V_INTR_MASKING | SVM_INT_CTL_V_INTR_PRIO
                 | SVM_INT_CTL_V_IGN_TPR;
    // Guest-physical memory is the VM's RAM (npt.c).
    c->nested_ctl = SVM_NESTED_NP_ENABLE;
    c->nested_cr3 = vm->arch.npt_root;

    // Flat 4 GiB segments, as a Multiboot loader leaves them.
    set_segment(&s->cs, GUEST_CODE_SELECTOR, SEG_ATTRIB_CODE32,
                0xFFFFFFFFU);
    set_segment(&s->ds, GUEST_DATA_SELECTOR, SEG_ATTRIB_DATA32,
                0xFFFFFFFFU);
    set_segment(&s->es, GUEST_DATA_SELECTOR, SEG_ATTRIB_DATA32,
                0xFFFFFFFFU);
    set_segment(&s->fs, GUEST_DATA_SELECTOR, SEG_ATTRIB_DATA32,
                0xFFFFFFFFU);
    set_segment(&s->gs, GUEST_DATA_SELECTOR, SEG_ATTRIB_DATA32,
                0xFFFFFFFFU);
    set_segment(&s->ss, GUEST_DATA_SELECTOR, SEG_ATTRIB_DATA32,
                0xFFFFFFFFU);
    // No GDT yet: the guest loads its own before it reloads a segment.
    set_segment(&s->gdtr, 0U, 0U, 0U);
    set_segment(&s->idtr, 0U, 0U, 0x3FFU);
    set_segment(&s->ldtr, 0U, SEG_ATTRIB_LDT, 0xFFFFU);
    set_segment(&s->tr, 0U, SEG_ATTRIB_TSS_BUSY, 0xFFFFU);
    // Ring 0, protected mode without paging; VMRUN requires EFER.SVME.
    s->cpl = 0U;
    s->efer = EFER_SVME;
    s->cr0 = X86_CR0_PE | X86_CR0_ET;
    s->cr3 = 0U;
    s->cr4 = 0U;
    s->dr6 = GUEST_DR6;
    s->dr7 = GUEST_DR7;
    s->rflags = GUEST_RFLAGS;
    s->rip = vm->config->entry;
    s->rsp = 0U;
    s->rax = MULTIBOOT_BOOT_MAGIC;
    s->g_pat = GUEST_PAT;           // Power-on PAT

    // EBX: the Multiboot information written by vm_load().
    (void) memset(&vcpu->arch.regs, 0, sizeof(vcpu->arch.regs));
    vcpu->arch.regs.rbx = HV_GUEST_MBI;
    vcpu->arch.flush_tlb = true;
}

/**
 * @funcname skip_instruction
 *
 * @description
 * Skips the intercepted instruction of the guest and ends its interrupt
 * shadow (QEMU gives no next RIP, so the length is fixed per exit).
 *
 * @params
 * @table
 * @row{vmcb, vmcb_t *, [in,out] The vCPU's VMCB.}
 * @row{length, uint64_t, [in] The length of the instruction.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_SKIP_INSTRUCTION_01}: @p skip_instruction() shall make the
 *   guest go on after the instruction that the hypervisor handled.
 *   @traced_from{SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_SVM_SKIP_INSTRUCTION_01}
 *
 * @llr
 * - @llrid{LLRQ_SVM_SKIP_INSTRUCTION_01}: @p skip_instruction() shall add
 *   @p length to @p rip of the save area of the VMCB and clear
 *   @p{SVM_INT_STATE_SHADOW} in @p int_state of its control area.
 *   @traced_from{HLRQ_SVM_SKIP_INSTRUCTION_01}
 *
 * @design
 * 1. Add @p length to @p{vmcb->save.rip}. @llrref{LLRQ_SVM_SKIP_INSTRUCTION_01}
 * 2. Keep only the bits @p{~SVM_INT_STATE_SHADOW} of
 *    @p{vmcb->control.int_state}. @llrref{LLRQ_SVM_SKIP_INSTRUCTION_01}
 *
 * @calls
 * None.
 */
static void skip_instruction(vmcb_t *vmcb, uint64_t length)
{
    vmcb->save.rip += length;
    vmcb->control.int_state &= ~SVM_INT_STATE_SHADOW;
}

/**
 * @funcname inject_exception
 *
 * @description
 * Makes the guest take an exception (without an error code) at the next
 * VMRUN.
 *
 * @params
 * @table
 * @row{vmcb, vmcb_t *, [out] The vCPU's VMCB.}
 * @row{vector, uint32_t, [in] The exception vector.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_INJECT_EXCEPTION_01}: @p inject_exception() shall make the
 *   guest take an exception at its next run.
 *   @traced_from{SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_SVM_INJECT_EXCEPTION_01}
 *
 * @llr
 * - @llrid{LLRQ_SVM_INJECT_EXCEPTION_01}: @p inject_exception() shall set
 *   @p event_inj of the control area of the VMCB to
 *   @p{SVM_EVENT_VALID | SVM_EVENT_TYPE_EXCEPT} with @p vector in its low bits.
 *   @traced_from{HLRQ_SVM_INJECT_EXCEPTION_01}
 *
 * @design
 * 1. Set @p{vmcb->control.event_inj} to
 *    @p{SVM_EVENT_VALID | SVM_EVENT_TYPE_EXCEPT | (uint64_t) vector}.
 *    @llrref{LLRQ_SVM_INJECT_EXCEPTION_01}
 *
 * @calls
 * None.
 */
static void inject_exception(vmcb_t *vmcb, uint32_t vector)
{
    vmcb->control.event_inj = SVM_EVENT_VALID | SVM_EVENT_TYPE_EXCEPT
                              | (uint64_t) vector;
}

/**
 * @funcname deliver_ticks
 *
 * @description
 * Turns the interrupts of the local APIC timer counted on this CPU into one
 * IRQ 0 of the VM's virtual PIC, if the virtual PIT is running. Periodic ones
 * that the guest has missed are dropped: JetOS keeps its time with the TSC.
 *
 * @params
 * @table
 * @row{cpu, hv_cpu_t *, [in,out] The CPU.}
 * @row{vm, hv_vm_t *, [in,out] The CPU's VM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_DELIVER_TICKS_01}: @p deliver_ticks() shall turn the ticks
 *   of the local APIC timer of the CPU into IRQ 0 of the VM's virtual PIC while
 *   channel 0 of its virtual timer runs, once or periodically, dropping ticks
 *   that the guest missed.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_SVM_DELIVER_TICKS_01, LLRQ_SVM_DELIVER_TICKS_02,
 *     LLRQ_SVM_DELIVER_TICKS_03}
 *
 * @llr
 * - @llrid{LLRQ_SVM_DELIVER_TICKS_01}: If @p timer_ticks of the CPU is not 0
 *   and @p vpit_timer_running() returns true for the PIT of the VM,
 *   @p deliver_ticks() shall set @p timer_ticks to 0 and call @p vpic_raise()
 *   once with the PIC of the VM and 0.
 *   @traced_from{HLRQ_SVM_DELIVER_TICKS_01}
 * - @llrid{LLRQ_SVM_DELIVER_TICKS_02}: If @p timer_ticks of the CPU is not 0
 *   and @p vpit_timer_running() returns false for the PIT of the VM,
 *   @p deliver_ticks() shall set @p timer_ticks to 0 without calling
 *   @p vpic_raise().
 *   @traced_from{HLRQ_SVM_DELIVER_TICKS_01}
 * - @llrid{LLRQ_SVM_DELIVER_TICKS_03}: If @p timer_ticks of the CPU is 0,
 *   @p deliver_ticks() shall return without calling @p vpit_timer_running() or
 *   @p vpic_raise().
 *   @traced_from{HLRQ_SVM_DELIVER_TICKS_01}
 *
 * @design
 * 1. If @p{cpu->arch.timer_ticks} is not equal to @p{0U}:
 *    @llrref{LLRQ_SVM_DELIVER_TICKS_01}, @llrref{LLRQ_SVM_DELIVER_TICKS_02},
 *    @llrref{LLRQ_SVM_DELIVER_TICKS_03}
 *    1. Set @p{cpu->arch.timer_ticks} to @p{0U}.
 *    2. If @p{vpit_timer_running(&vm->arch.pit)} is true:
 *       @llrref{LLRQ_SVM_DELIVER_TICKS_01}, @llrref{LLRQ_SVM_DELIVER_TICKS_02}
 *       1. Call @p vpic_raise() with the arguments the address of
 *          @p{vm->arch.pic} and @p{0U}.
 *
 * @calls
 * - vpit_timer_running()
 * - vpic_raise()
 */
static void deliver_ticks(hv_cpu_t *cpu, hv_vm_t *vm)
{
    // Interrupts are disabled here, so the counter doesn't change meanwhile.
    if (cpu->arch.timer_ticks != 0U) {
        // Missed ticks are dropped: JetOS keeps its time with the TSC.
        cpu->arch.timer_ticks = 0U;
        if (vpit_timer_running(&vm->arch.pit)) {
            vpic_raise(&vm->arch.pic, 0U);
        }
    }
}

/**
 * @funcname inject_interrupt
 *
 * @description
 * Requests the next virtual PIC interrupt with V_IRQ: the CPU delivers it
 * when the guest can take it (RFLAGS.IF set, no interrupt shadow).
 *
 * @params
 * @table
 * @row{vcpu, hv_vcpu_t *, [in] The vCPU.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c, vmcb_control_t *, The VMCB's control area}
 * @row{vector, uint8_t, The vector of the interrupt}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_INJECT_INTERRUPT_01}: @p inject_interrupt() shall request
 *   the next interrupt of the virtual PIC for the guest, which the processor
 *   delivers when the guest can take it.
 *   @traced_from{SRQ_HV_INT_002}
 *   @traces_to{LLRQ_SVM_INJECT_INTERRUPT_01, LLRQ_SVM_INJECT_INTERRUPT_02,
 *     LLRQ_SVM_INJECT_INTERRUPT_03}
 *
 * @llr
 * - @llrid{LLRQ_SVM_INJECT_INTERRUPT_01}: If @p{SVM_INT_CTL_V_IRQ} is not set
 *   in @p int_ctl of the control area of the VMCB of the vCPU and
 *   @p vpic_next() returns true for the PIC of the VM, @p inject_interrupt()
 *   shall set @p int_vector of the control area to the vector that
 *   @p vpic_next() gives and set @p{SVM_INT_CTL_V_IRQ} in @p int_ctl.
 *   @traced_from{HLRQ_SVM_INJECT_INTERRUPT_01}
 * - @llrid{LLRQ_SVM_INJECT_INTERRUPT_02}: If @p{SVM_INT_CTL_V_IRQ} is set in
 *   @p int_ctl of the control area of the VMCB of the vCPU,
 *   @p inject_interrupt() shall leave the control area as it is, without
 *   calling @p vpic_next().
 *   @traced_from{HLRQ_SVM_INJECT_INTERRUPT_01}
 * - @llrid{LLRQ_SVM_INJECT_INTERRUPT_03}: If @p{SVM_INT_CTL_V_IRQ} is not set
 *   in @p int_ctl of the control area and @p vpic_next() returns false for the
 *   PIC of the VM, @p inject_interrupt() shall leave the control area as it is.
 *   @traced_from{HLRQ_SVM_INJECT_INTERRUPT_01}
 *
 * @design
 * 1. Set @p c to the address of @p{vcpu->arch.vmcb->control}.
 *    @llrref{LLRQ_SVM_INJECT_INTERRUPT_01},
 *    @llrref{LLRQ_SVM_INJECT_INTERRUPT_02},
 *    @llrref{LLRQ_SVM_INJECT_INTERRUPT_03}
 * 2. If @p{(c->int_ctl & SVM_INT_CTL_V_IRQ)} is equal to @p{0U} and
 *    @p{vpic_next(&vcpu->vm->arch.pic, &vector)} is true:
 *    @llrref{LLRQ_SVM_INJECT_INTERRUPT_01},
 *    @llrref{LLRQ_SVM_INJECT_INTERRUPT_02},
 *    @llrref{LLRQ_SVM_INJECT_INTERRUPT_03}
 *    1. Set @p{c->int_vector} to @p vector.
 *    2. Set the bits @p{SVM_INT_CTL_V_IRQ} in @p{c->int_ctl}.
 *
 * @calls
 * - vpic_next()
 */
static void inject_interrupt(hv_vcpu_t *vcpu)
{
    vmcb_control_t *c = &vcpu->arch.vmcb->control;
    uint8_t vector;

    // One interrupt at a time: the next one after this one is taken.
    if (((c->int_ctl & SVM_INT_CTL_V_IRQ) == 0U)
        && vpic_next(&vcpu->vm->arch.pic, &vector)) {
        c->int_vector = vector;
        c->int_ctl |= SVM_INT_CTL_V_IRQ;
    }
}

/**
 * @funcname interrupt_ready
 *
 * @description
 * Tells whether the guest has an interrupt to take: requested with V_IRQ or
 * pending in the virtual PIC.
 *
 * @params
 * @table
 * @row{vcpu, const hv_vcpu_t *, [in] The vCPU.}
 * @endtable
 *
 * @return true if an interrupt is there.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_INTERRUPT_READY_01}: If the guest has an interrupt to take,
 *   a virtual interrupt that is pending or one of the emulated pair,
 *   @p interrupt_ready() shall return true.
 *   @traced_from{SRQ_HV_INT_002, SRQ_HV_INT_007}
 *   @traces_to{LLRQ_SVM_INTERRUPT_READY_01}
 * - @hlrid{HLRQ_SVM_INTERRUPT_READY_02}: If the guest has no interrupt to take,
 *   @p interrupt_ready() shall return false.
 *   @traced_from{SRQ_HV_INT_002, SRQ_HV_INT_007}
 *   @traces_to{LLRQ_SVM_INTERRUPT_READY_02}
 *
 * @llr
 * - @llrid{LLRQ_SVM_INTERRUPT_READY_01}: If @p{SVM_INT_CTL_V_IRQ} is set in
 *   @p int_ctl of the control area of the VMCB of the vCPU, or
 *   @p vpic_pending() returns true for the PIC of the VM, @p interrupt_ready()
 *   shall return true.
 *   @traced_from{HLRQ_SVM_INTERRUPT_READY_01}
 * - @llrid{LLRQ_SVM_INTERRUPT_READY_02}: If @p{SVM_INT_CTL_V_IRQ} is not set in
 *   @p int_ctl of the control area of the VMCB of the vCPU and
 *   @p vpic_pending() returns false for the PIC of the VM, @p interrupt_ready()
 *   shall return false.
 *   @traced_from{HLRQ_SVM_INTERRUPT_READY_02}
 *
 * @design
 * 1. Return
 *    @p{((vcpu->arch.vmcb->control.int_ctl & SVM_INT_CTL_V_IRQ) != 0U) ||}
 *    @p{vpic_pending(&vcpu->vm->arch.pic)}.
 *    @llrref{LLRQ_SVM_INTERRUPT_READY_01}, @llrref{LLRQ_SVM_INTERRUPT_READY_02}
 *
 * @calls
 * - vpic_pending()
 */
static bool interrupt_ready(const hv_vcpu_t *vcpu)
{
    return ((vcpu->arch.vmcb->control.int_ctl & SVM_INT_CTL_V_IRQ) != 0U)
           || vpic_pending(&vcpu->vm->arch.pic);
}

/**
 * @funcname handle_hlt
 *
 * @description
 * Handles a HLT exit: waits until the guest has an interrupt to take. A
 * halt with interrupts disabled stops the VM.
 *
 * @params
 * @table
 * @row{cpu, hv_cpu_t *, [in,out] The CPU.}
 * @endtable
 *
 * @return HV_STOP if the guest halted with interrupts disabled,
 *         HV_CONTINUE otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{vcpu, hv_vcpu_t *, The CPU's vCPU}
 * @row{vmcb, vmcb_t *, Its VMCB}
 * @row{action, hv_action_e, What the run loop does next}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_HANDLE_HLT_01}: If the guest halted with interrupts
 *   enabled, @p handle_hlt() shall let it wait until it has an interrupt to
 *   take and then return @p{HV_CONTINUE}, so that the guest goes on after its
 *   @p hlt.
 *   @traced_from{SRQ_HV_INT_007}
 *   @traces_to{LLRQ_SVM_HANDLE_HLT_01, LLRQ_SVM_HANDLE_HLT_03}
 * - @hlrid{HLRQ_SVM_HANDLE_HLT_02}: If the guest halted with interrupts
 *   disabled, @p handle_hlt() shall print a message for its VM and return
 *   @p{HV_STOP}, so that the VM is stopped.
 *   @traced_from{SRQ_HV_ERR_001}
 *   @traces_to{LLRQ_SVM_HANDLE_HLT_02}
 *
 * @llr
 * - @llrid{LLRQ_SVM_HANDLE_HLT_01}: @p handle_hlt() shall call
 *   @p skip_instruction() once with the VMCB of the vCPU of the CPU and
 *   @p{INSN_LEN_HLT}.
 *   @traced_from{HLRQ_SVM_HANDLE_HLT_01}
 * - @llrid{LLRQ_SVM_HANDLE_HLT_02}: If @p{X86_RFLAGS_IF} is not set in
 *   @p rflags of the save area of the VMCB, @p handle_hlt() shall call
 *   @p vm_print() once with the VM and @p{"halted with interrupts disabled"},
 *   and return @p{HV_STOP}.
 *   @traced_from{HLRQ_SVM_HANDLE_HLT_02}
 * - @llrid{LLRQ_SVM_HANDLE_HLT_03}: If @p{X86_RFLAGS_IF} is set in @p rflags of
 *   the save area of the VMCB, @p handle_hlt() shall call @p deliver_ticks()
 *   with @p cpu and the VM, then call @p x86_wait_interrupt() and
 *   @p deliver_ticks() again as long as @p interrupt_ready() returns false for
 *   the vCPU, and return @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_SVM_HANDLE_HLT_01}
 *
 * @design
 * 1. Set @p vcpu to the address of @p{cpu->vcpu}.
 *    @llrref{LLRQ_SVM_HANDLE_HLT_01}, @llrref{LLRQ_SVM_HANDLE_HLT_02},
 *    @llrref{LLRQ_SVM_HANDLE_HLT_03}
 * 2. Set @p vmcb to @p{vcpu->arch.vmcb}. @llrref{LLRQ_SVM_HANDLE_HLT_01},
 *    @llrref{LLRQ_SVM_HANDLE_HLT_02}, @llrref{LLRQ_SVM_HANDLE_HLT_03}
 * 3. Set @p action to @p{HV_CONTINUE}. @llrref{LLRQ_SVM_HANDLE_HLT_03}
 * 4. Call @p skip_instruction() with the arguments @p vmcb and
 *    @p{INSN_LEN_HLT}. @llrref{LLRQ_SVM_HANDLE_HLT_01}
 * 5. If @p{(vmcb->save.rflags & X86_RFLAGS_IF)} is equal to @p{0U}:
 *    @llrref{LLRQ_SVM_HANDLE_HLT_02}
 *    1. Call @p vm_print() with the arguments @p{vcpu->vm} and
 *       @p{"halted with interrupts disabled"}.
 *    2. Set @p action to @p{HV_STOP}.
 * 6. Otherwise: @llrref{LLRQ_SVM_HANDLE_HLT_03}
 *    1. Call @p deliver_ticks() with the arguments @p cpu and @p{vcpu->vm}.
 *    2. While @p{interrupt_ready(vcpu)} is false:
 *       1. Call @p x86_wait_interrupt().
 *       2. Call @p deliver_ticks() with the arguments @p cpu and @p{vcpu->vm}.
 * 7. Return @p action. @llrref{LLRQ_SVM_HANDLE_HLT_02},
 *    @llrref{LLRQ_SVM_HANDLE_HLT_03}
 *
 * @calls
 * - skip_instruction()
 * - vm_print()
 * - deliver_ticks()
 * - interrupt_ready()
 * - x86_wait_interrupt()
 */
static hv_action_e handle_hlt(hv_cpu_t *cpu)
{
    hv_vcpu_t *vcpu = &cpu->vcpu;
    vmcb_t *vmcb = vcpu->arch.vmcb;
    hv_action_e action = HV_CONTINUE;

    skip_instruction(vmcb, INSN_LEN_HLT);
    if ((vmcb->save.rflags & X86_RFLAGS_IF) == 0U) {
        vm_print(vcpu->vm, "halted with interrupts disabled");
        action = HV_STOP;
    } else {
        // The timer may have interrupted since the last run of the guest: if
        // it does so only once, no other interrupt would end the sleep.
        deliver_ticks(cpu, vcpu->vm);
        // Sleep until the timer gives the guest an interrupt.
        while (!interrupt_ready(vcpu)) {
            x86_wait_interrupt();
            deliver_ticks(cpu, vcpu->vm);
        }
    }
    return action;
}

/**
 * @funcname io_mask
 *
 * @description
 * Returns the mask of the bits of an I/O access.
 *
 * @params
 * @table
 * @row{size, uint32_t, [in] The access size: 1, 2 or 4 bytes.}
 * @endtable
 *
 * @return 0xFF, 0xFFFF or 0xFFFFFFFF.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mask, uint64_t, The mask}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_IO_MASK_01}: If a port access is of 1 byte, @p io_mask()
 *   shall return @p{0xFF}.
 *   @traced_from{SRQ_HV_DEV_001}
 *   @traces_to{LLRQ_SVM_IO_MASK_01}
 * - @hlrid{HLRQ_SVM_IO_MASK_02}: If a port access is of 2 bytes, @p io_mask()
 *   shall return @p{0xFFFF}.
 *   @traced_from{SRQ_HV_DEV_001}
 *   @traces_to{LLRQ_SVM_IO_MASK_02}
 * - @hlrid{HLRQ_SVM_IO_MASK_03}: If a port access is neither of 1 nor of 2
 *   bytes, @p io_mask() shall return @p{0xFFFFFFFF}.
 *   @traced_from{SRQ_HV_DEV_001}
 *   @traces_to{LLRQ_SVM_IO_MASK_03}
 *
 * @llr
 * - @llrid{LLRQ_SVM_IO_MASK_01}: If @p size is 1, @p io_mask() shall return
 *   @p{0xFF}.
 *   @traced_from{HLRQ_SVM_IO_MASK_01}
 * - @llrid{LLRQ_SVM_IO_MASK_02}: If @p size is 2, @p io_mask() shall return
 *   @p{0xFFFF}.
 *   @traced_from{HLRQ_SVM_IO_MASK_02}
 * - @llrid{LLRQ_SVM_IO_MASK_03}: If @p size is neither 1 nor 2, @p io_mask()
 *   shall return @p{0xFFFFFFFF}.
 *   @traced_from{HLRQ_SVM_IO_MASK_03}
 *
 * @design
 * 1. If @p size is equal to @p{1U}: @llrref{LLRQ_SVM_IO_MASK_01}
 *    1. Set @p mask to @p{0xFFU}.
 * 2. Otherwise, if @p size is equal to @p{2U}: @llrref{LLRQ_SVM_IO_MASK_02}
 *    1. Set @p mask to @p{0xFFFFU}.
 * 3. Otherwise: @llrref{LLRQ_SVM_IO_MASK_03}
 *    1. Set @p mask to @p{0xFFFFFFFFU}.
 * 4. Return @p mask. @llrref{LLRQ_SVM_IO_MASK_01},
 *    @llrref{LLRQ_SVM_IO_MASK_02}, @llrref{LLRQ_SVM_IO_MASK_03}
 *
 * @calls
 * None.
 */
static uint64_t io_mask(uint32_t size)
{
    uint64_t mask;

    if (size == 1U) {
        mask = 0xFFU;
    } else if (size == 2U) {
        mask = 0xFFFFU;
    } else {
        mask = 0xFFFFFFFFU;
    }
    return mask;
}

/**
 * @funcname handle_io
 *
 * @description
 * Handles an IOIO exit: performs the port access (ioport.c), puts the value
 * read into RAX and goes on after the instruction. String I/O stops the VM.
 *
 * @params
 * @table
 * @row{vcpu, hv_vcpu_t *, [in] The vCPU.}
 * @endtable
 *
 * @return What the run loop does next (HV_RESET for a reset port).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{vmcb, vmcb_t *, The vCPU's VMCB}
 * @row{info, uint64_t, EXITINFO1: port, direction, size, string, REP}
 * @row{port, uint16_t, The port}
 * @row{is_in, bool, Whether it is a read}
 * @row{size, uint32_t, The access size in bytes}
 * @row{value, uint32_t, The value written or read}
 * @row{action, hv_action_e, What the run loop does next}
 * @row{mask, uint64_t, The bits of a read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_HANDLE_IO_01}: If the guest accesses a port without string
 *   I/O, @p handle_io() shall perform the access with the device of the port,
 *   give a value read in EAX, make the guest go on after the instruction, and
 *   return what the access asks the run loop to do next (@p{HV_CONTINUE} or
 *   @p{HV_RESET}).
 *   @traced_from{SRQ_HV_DEV_001}
 *   @traces_to{LLRQ_SVM_HANDLE_IO_02, LLRQ_SVM_HANDLE_IO_03,
 *     LLRQ_SVM_HANDLE_IO_04, LLRQ_SVM_HANDLE_IO_05, LLRQ_SVM_HANDLE_IO_06,
 *     LLRQ_SVM_HANDLE_IO_07, LLRQ_SVM_HANDLE_IO_08}
 * - @hlrid{HLRQ_SVM_HANDLE_IO_02}: If the guest accesses a port with string
 *   I/O, @p handle_io() shall print a message for the VM and return
 *   @p{HV_STOP}.
 *   @traced_from{SRQ_HV_ERR_001}
 *   @traces_to{LLRQ_SVM_HANDLE_IO_01}
 *
 * @llr
 * - @llrid{LLRQ_SVM_HANDLE_IO_01}: If @p{SVM_IOIO_STR} or @p{SVM_IOIO_REP} is
 *   set in @p exit_info1 of the control area of the VMCB, @p handle_io() shall
 *   call @p hv_printf() once with
 *   @p{"[hv] %%s: string I/O on port 0x%%x is not supported\n"}, the name of
 *   the VM and the port (the 16 bits of @p exit_info1 from
 *   @p{SVM_IOIO_PORT_SHIFT}), and return @p{HV_STOP}, without calling
 *   @p io_access().
 *   @traced_from{HLRQ_SVM_HANDLE_IO_02}
 * - @llrid{LLRQ_SVM_HANDLE_IO_02}: If neither @p{SVM_IOIO_STR} nor
 *   @p{SVM_IOIO_REP} is set in @p exit_info1 and @p{SVM_IOIO_SZ8} is set,
 *   @p handle_io() shall call @p io_access() once with the VM, the port, the
 *   size 1, whether @p{SVM_IOIO_IN} is set, and the low 8 bits of @p rax of the
 *   save area, and return its result.
 *   @traced_from{HLRQ_SVM_HANDLE_IO_01}
 * - @llrid{LLRQ_SVM_HANDLE_IO_03}: If neither @p{SVM_IOIO_STR} nor
 *   @p{SVM_IOIO_REP} is set in @p exit_info1, @p{SVM_IOIO_SZ8} is not set and
 *   @p{SVM_IOIO_SZ16} is set, @p handle_io() shall call @p io_access() once
 *   with the VM, the port, the size 2, whether @p{SVM_IOIO_IN} is set, and the
 *   low 16 bits of @p rax of the save area, and return its result.
 *   @traced_from{HLRQ_SVM_HANDLE_IO_01}
 * - @llrid{LLRQ_SVM_HANDLE_IO_04}: If neither @p{SVM_IOIO_STR} nor
 *   @p{SVM_IOIO_REP} is set in @p exit_info1, and neither @p{SVM_IOIO_SZ8} nor
 *   @p{SVM_IOIO_SZ16} is set, @p handle_io() shall call @p io_access() once
 *   with the VM, the port, the size 4, whether @p{SVM_IOIO_IN} is set, and the
 *   low 32 bits of @p rax of the save area, and return its result.
 *   @traced_from{HLRQ_SVM_HANDLE_IO_01}
 * - @llrid{LLRQ_SVM_HANDLE_IO_05}: If neither @p{SVM_IOIO_STR} nor
 *   @p{SVM_IOIO_REP} is set in @p exit_info1, @p{SVM_IOIO_IN} is set and the
 *   size is 4, @p handle_io() shall set @p rax of the save area to the 32-bit
 *   value that @p io_access() gives, with its bits 63 to 32 0.
 *   @traced_from{HLRQ_SVM_HANDLE_IO_01}
 * - @llrid{LLRQ_SVM_HANDLE_IO_06}: If neither @p{SVM_IOIO_STR} nor
 *   @p{SVM_IOIO_REP} is set in @p exit_info1, @p{SVM_IOIO_IN} is set and the
 *   size is 1 or 2, @p handle_io() shall replace the low 8 or 16 bits of @p rax
 *   of the save area (@p io_mask()) with the value that @p io_access() gives,
 *   and keep the other bits of @p rax.
 *   @traced_from{HLRQ_SVM_HANDLE_IO_01}
 * - @llrid{LLRQ_SVM_HANDLE_IO_07}: If neither @p{SVM_IOIO_STR} nor
 *   @p{SVM_IOIO_REP} is set in @p exit_info1 and @p{SVM_IOIO_IN} is not set,
 *   @p handle_io() shall leave @p rax of the save area as it is.
 *   @traced_from{HLRQ_SVM_HANDLE_IO_01}
 * - @llrid{LLRQ_SVM_HANDLE_IO_08}: If neither @p{SVM_IOIO_STR} nor
 *   @p{SVM_IOIO_REP} is set in @p exit_info1, @p handle_io() shall set @p rip
 *   of the save area to @p exit_info2 and clear @p{SVM_INT_STATE_SHADOW} in
 *   @p int_state of the control area.
 *   @traced_from{HLRQ_SVM_HANDLE_IO_01}
 *
 * @design
 * 1. Set @p vmcb to @p{vcpu->arch.vmcb}. @llrref{LLRQ_SVM_HANDLE_IO_01},
 *    @llrref{LLRQ_SVM_HANDLE_IO_02}, @llrref{LLRQ_SVM_HANDLE_IO_03},
 *    @llrref{LLRQ_SVM_HANDLE_IO_04}, @llrref{LLRQ_SVM_HANDLE_IO_05},
 *    @llrref{LLRQ_SVM_HANDLE_IO_06}, @llrref{LLRQ_SVM_HANDLE_IO_07},
 *    @llrref{LLRQ_SVM_HANDLE_IO_08}
 * 2. Set @p info to @p{vmcb->control.exit_info1}.
 *    @llrref{LLRQ_SVM_HANDLE_IO_01}, @llrref{LLRQ_SVM_HANDLE_IO_02},
 *    @llrref{LLRQ_SVM_HANDLE_IO_03}, @llrref{LLRQ_SVM_HANDLE_IO_04},
 *    @llrref{LLRQ_SVM_HANDLE_IO_05}, @llrref{LLRQ_SVM_HANDLE_IO_06},
 *    @llrref{LLRQ_SVM_HANDLE_IO_07}, @llrref{LLRQ_SVM_HANDLE_IO_08}
 * 3. Set @p port to @p{(uint16_t) (info >> SVM_IOIO_PORT_SHIFT)}.
 *    @llrref{LLRQ_SVM_HANDLE_IO_01}, @llrref{LLRQ_SVM_HANDLE_IO_02},
 *    @llrref{LLRQ_SVM_HANDLE_IO_03}, @llrref{LLRQ_SVM_HANDLE_IO_04}
 * 4. Set @p is_in to @p{(info & SVM_IOIO_IN) != 0U}.
 *    @llrref{LLRQ_SVM_HANDLE_IO_02}, @llrref{LLRQ_SVM_HANDLE_IO_03},
 *    @llrref{LLRQ_SVM_HANDLE_IO_04}, @llrref{LLRQ_SVM_HANDLE_IO_05},
 *    @llrref{LLRQ_SVM_HANDLE_IO_06}, @llrref{LLRQ_SVM_HANDLE_IO_07}
 * 5. Set @p size to @p{4U}. @llrref{LLRQ_SVM_HANDLE_IO_04}
 * 6. Set @p value to @p{(uint32_t) vmcb->save.rax}.
 *    @llrref{LLRQ_SVM_HANDLE_IO_02}, @llrref{LLRQ_SVM_HANDLE_IO_03},
 *    @llrref{LLRQ_SVM_HANDLE_IO_04}
 * 7. If @p{(info & SVM_IOIO_SZ8)} is not equal to @p{0U}:
 *    @llrref{LLRQ_SVM_HANDLE_IO_02}
 *    1. Set @p size to @p{1U}.
 * 8. Otherwise, if @p{(info & SVM_IOIO_SZ16)} is not equal to @p{0U}:
 *    @llrref{LLRQ_SVM_HANDLE_IO_03}, @llrref{LLRQ_SVM_HANDLE_IO_04}
 *    1. Set @p size to @p{2U}.
 * 9. If @p{(info & (SVM_IOIO_STR | SVM_IOIO_REP))} is not equal to @p{0U}:
 *    @llrref{LLRQ_SVM_HANDLE_IO_01}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] %%s: string I/O on port 0x%%x is not supported\n"},
 *       @p{vcpu->vm->config->name} and @p{(uint32_t) port}.
 *    2. Set @p action to @p{HV_STOP}.
 * 10. Otherwise: @llrref{LLRQ_SVM_HANDLE_IO_02},
 *     @llrref{LLRQ_SVM_HANDLE_IO_03}, @llrref{LLRQ_SVM_HANDLE_IO_04},
 *     @llrref{LLRQ_SVM_HANDLE_IO_05}, @llrref{LLRQ_SVM_HANDLE_IO_06},
 *     @llrref{LLRQ_SVM_HANDLE_IO_07}, @llrref{LLRQ_SVM_HANDLE_IO_08}
 *     1. Keep only the bits @p{(uint32_t) io_mask(size)} of @p value.
 *        @llrref{LLRQ_SVM_HANDLE_IO_02}, @llrref{LLRQ_SVM_HANDLE_IO_03},
 *        @llrref{LLRQ_SVM_HANDLE_IO_04}
 *     2. Call @p io_access() with the arguments @p{vcpu->vm}, @p port, @p size,
 *        @p is_in and the address of @p value, and store the result in
 *        @p action. @llrref{LLRQ_SVM_HANDLE_IO_02},
 *        @llrref{LLRQ_SVM_HANDLE_IO_03}, @llrref{LLRQ_SVM_HANDLE_IO_04}
 *     3. If @p is_in is true: @llrref{LLRQ_SVM_HANDLE_IO_05},
 *        @llrref{LLRQ_SVM_HANDLE_IO_06}, @llrref{LLRQ_SVM_HANDLE_IO_07}
 *        1. Call @p io_mask() with the argument @p size, and store the result
 *           in @p mask.
 *        2. If @p size is equal to @p{4U}: @llrref{LLRQ_SVM_HANDLE_IO_05}
 *           1. Set @p{vmcb->save.rax} to @p{(uint64_t) value}.
 *        3. Otherwise: @llrref{LLRQ_SVM_HANDLE_IO_06}
 *           1. Set @p{vmcb->save.rax} to
 *              @p{(vmcb->save.rax & ~mask) | ((uint64_t) value & mask)}.
 *     4. Set @p{vmcb->save.rip} to @p{vmcb->control.exit_info2}.
 *        @llrref{LLRQ_SVM_HANDLE_IO_08}
 *     5. Keep only the bits @p{~SVM_INT_STATE_SHADOW} of
 *        @p{vmcb->control.int_state}. @llrref{LLRQ_SVM_HANDLE_IO_08}
 * 11. Return @p action. @llrref{LLRQ_SVM_HANDLE_IO_01},
 *     @llrref{LLRQ_SVM_HANDLE_IO_02}, @llrref{LLRQ_SVM_HANDLE_IO_03},
 *     @llrref{LLRQ_SVM_HANDLE_IO_04}
 *
 * @calls
 * - hv_printf()
 * - io_mask()
 * - io_access()
 */
static hv_action_e handle_io(hv_vcpu_t *vcpu)
{
    vmcb_t *vmcb = vcpu->arch.vmcb;
    uint64_t info = vmcb->control.exit_info1;
    uint16_t port = (uint16_t) (info >> SVM_IOIO_PORT_SHIFT);
    bool is_in = (info & SVM_IOIO_IN) != 0U;
    uint32_t size = 4U;
    uint32_t value = (uint32_t) vmcb->save.rax;
    hv_action_e action;

    // EXITINFO1: port, direction, size; EXITINFO2: the next RIP.
    if ((info & SVM_IOIO_SZ8) != 0U) {
        size = 1U;
    } else if ((info & SVM_IOIO_SZ16) != 0U) {
        size = 2U;
    } else {
        // 32-bit access.
    }

    if ((info & (SVM_IOIO_STR | SVM_IOIO_REP)) != 0U) {
        hv_printf("[hv] %s: string I/O on port 0x%x is not supported\n",
                  vcpu->vm->config->name, (uint32_t) port);
        action = HV_STOP;
    } else {
        value &= (uint32_t) io_mask(size);
        action = io_access(vcpu->vm, port, size, is_in, &value);
        if (is_in) {
            uint64_t mask = io_mask(size);

            if (size == 4U) {
                // 32-bit results are zero-extended.
                vmcb->save.rax = (uint64_t) value;
            } else {
                // 8- and 16-bit results replace only AL or AX.
                vmcb->save.rax = (vmcb->save.rax & ~mask)
                                 | ((uint64_t) value & mask);
            }
        }
        vmcb->save.rip = vmcb->control.exit_info2;
        vmcb->control.int_state &= ~SVM_INT_STATE_SHADOW;
    }
    return action;
}

/**
 * @funcname handle_cpuid
 *
 * @description
 * Handles a CPUID exit: the host's values, without SVM, the APIC, MONITOR,
 * x2APIC and the topology, with one CPU and the hypervisor's vendor leaf.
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
 * @row{vmcb, vmcb_t *, The vCPU's VMCB}
 * @row{leaf, uint32_t, The leaf (EAX)}
 * @row{subleaf, uint32_t, The subleaf (ECX)}
 * @row{r, uint32_t[4], The results: EAX, EBX, ECX, EDX}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_HANDLE_CPUID_01}: @p handle_cpuid() shall give the guest
 *   the CPUID values of the host without SVM, the local APIC, x2APIC, MONITOR,
 *   VMX, the TSC deadline and the topology, with one CPU, the bit that tells
 *   that a hypervisor is present, and a vendor leaf of the hypervisor.
 *   @traced_from{SRQ_HV_CPU_004, SRQ_HV_DEV_002}
 *   @traces_to{LLRQ_SVM_HANDLE_CPUID_01, LLRQ_SVM_HANDLE_CPUID_02,
 *     LLRQ_SVM_HANDLE_CPUID_03, LLRQ_SVM_HANDLE_CPUID_04,
 *     LLRQ_SVM_HANDLE_CPUID_05, LLRQ_SVM_HANDLE_CPUID_06,
 *     LLRQ_SVM_HANDLE_CPUID_07, LLRQ_SVM_HANDLE_CPUID_08}
 *
 * @llr
 * - @llrid{LLRQ_SVM_HANDLE_CPUID_01}: @p handle_cpuid() shall take the four
 *   values of @p x86_cpuid() for the leaf (the low 32 bits of @p rax of the
 *   save area of the VMCB) and the subleaf (the low 32 bits of @p rcx of the
 *   saved registers of the vCPU), change them as the leaf requires, store them
 *   in @p rax of the save area and in @p rbx, @p rcx and @p rdx of the saved
 *   registers, with their bits 63 to 32 0, and call @p skip_instruction() once
 *   with the VMCB and @p{INSN_LEN_CPUID}.
 *   @traced_from{HLRQ_SVM_HANDLE_CPUID_01}
 * - @llrid{LLRQ_SVM_HANDLE_CPUID_02}: If the leaf is 1, @p handle_cpuid() shall
 *   keep the low 16 bits of EBX, set its bits 23 to 16 to 1 and its bits 31 to
 *   24 to the index of the vCPU, clear @p{CPUID_1_ECX_MONITOR},
 *   @p{CPUID_1_ECX_VMX}, @p{CPUID_1_ECX_X2APIC} and @p{CPUID_1_ECX_DEADLINE}
 *   and set @p{CPUID_1_ECX_HYPERVISOR} in ECX, and clear @p{CPUID_1_EDX_APIC}
 *   in EDX.
 *   @traced_from{HLRQ_SVM_HANDLE_CPUID_01}
 * - @llrid{LLRQ_SVM_HANDLE_CPUID_03}: If the leaf is 4, @p handle_cpuid() shall
 *   keep only the low 14 bits of EAX.
 *   @traced_from{HLRQ_SVM_HANDLE_CPUID_01}
 * - @llrid{LLRQ_SVM_HANDLE_CPUID_04}: If the leaf is @p{0xB}, @p{0x1F} or
 *   @p{CPUID_SVM_FEATURES}, @p handle_cpuid() shall set the four values to 0.
 *   @traced_from{HLRQ_SVM_HANDLE_CPUID_01}
 * - @llrid{LLRQ_SVM_HANDLE_CPUID_05}: If the leaf is @p{CPUID_EXT_FEATURES},
 *   @p handle_cpuid() shall clear @p{CPUID_EXT_ECX_SVM} and
 *   @p{CPUID_EXT_ECX_SKINIT} in ECX.
 *   @traced_from{HLRQ_SVM_HANDLE_CPUID_01}
 * - @llrid{LLRQ_SVM_HANDLE_CPUID_06}: If the leaf is @p{CPUID_HV_BASE},
 *   @p handle_cpuid() shall set EAX to @p{CPUID_HV_BASE}, EBX to
 *   @p{0x4F74654A}, ECX to @p{0x56482053} and EDX to @p{0x20202020}.
 *   @traced_from{HLRQ_SVM_HANDLE_CPUID_01}
 * - @llrid{LLRQ_SVM_HANDLE_CPUID_07}: If the leaf is more than
 *   @p{CPUID_HV_BASE} and is not more than @p{CPUID_HV_LAST}, @p handle_cpuid()
 *   shall set the four values to 0.
 *   @traced_from{HLRQ_SVM_HANDLE_CPUID_01}
 * - @llrid{LLRQ_SVM_HANDLE_CPUID_08}: If the leaf is none of 1, 4, @p{0xB},
 *   @p{0x1F}, @p{CPUID_SVM_FEATURES} and @p{CPUID_EXT_FEATURES}, and is not
 *   from @p{CPUID_HV_BASE} to @p{CPUID_HV_LAST}, @p handle_cpuid() shall leave
 *   the four values of @p x86_cpuid() as they are.
 *   @traced_from{HLRQ_SVM_HANDLE_CPUID_01}
 *
 * @design
 * 1. Set @p vmcb to @p{vcpu->arch.vmcb}. @llrref{LLRQ_SVM_HANDLE_CPUID_01}
 * 2. Set @p leaf to @p{(uint32_t) vmcb->save.rax}.
 *    @llrref{LLRQ_SVM_HANDLE_CPUID_01}
 * 3. Set @p subleaf to @p{(uint32_t) vcpu->arch.regs.rcx}.
 *    @llrref{LLRQ_SVM_HANDLE_CPUID_01}
 * 4. Call @p x86_cpuid() with the arguments @p leaf, @p subleaf and @p r.
 *    @llrref{LLRQ_SVM_HANDLE_CPUID_01}
 * 5. If @p leaf is equal to @p{1U}: @llrref{LLRQ_SVM_HANDLE_CPUID_02}
 *    1. Set @p{r[1]} to
 *       @p{(r[1] & 0x0000FFFFU) | ((uint32_t) 1U << 16) | (vcpu->index << 24)}.
 *    2. Keep only the bits
 *       @p{~(CPUID_1_ECX_MONITOR | CPUID_1_ECX_VMX | CPUID_1_ECX_X2APIC |}
 *       @p{CPUID_1_ECX_DEADLINE)} of @p{r[2]}.
 *    3. Set the bits @p{CPUID_1_ECX_HYPERVISOR} in @p{r[2]}.
 *    4. Keep only the bits @p{~CPUID_1_EDX_APIC} of @p{r[3]}.
 * 6. Otherwise, if @p leaf is equal to @p{4U}:
 *    @llrref{LLRQ_SVM_HANDLE_CPUID_03}
 *    1. Keep only the bits @p{0x00003FFFU} of @p{r[0]}.
 * 7. Otherwise, if @p leaf is equal to @p{0xBU} or @p leaf is equal to
 *    @p{0x1FU} or @p leaf is equal to @p{CPUID_SVM_FEATURES}:
 *    @llrref{LLRQ_SVM_HANDLE_CPUID_04}
 *    1. Set @p{r[0]} to @p{0U}.
 *    2. Set @p{r[1]} to @p{0U}.
 *    3. Set @p{r[2]} to @p{0U}.
 *    4. Set @p{r[3]} to @p{0U}.
 * 8. Otherwise, if @p leaf is equal to @p{CPUID_EXT_FEATURES}:
 *    @llrref{LLRQ_SVM_HANDLE_CPUID_05}
 *    1. Keep only the bits @p{~(CPUID_EXT_ECX_SVM | CPUID_EXT_ECX_SKINIT)} of
 *       @p{r[2]}.
 * 9. Otherwise, if @p leaf is equal to @p{CPUID_HV_BASE}:
 *    @llrref{LLRQ_SVM_HANDLE_CPUID_06}
 *    1. Set @p{r[0]} to @p{CPUID_HV_BASE}.
 *    2. Set @p{r[1]} to @p{0x4F74654AU}.
 *    3. Set @p{r[2]} to @p{0x56482053U}.
 *    4. Set @p{r[3]} to @p{0x20202020U}.
 * 10. Otherwise, if @p leaf is greater than @p{CPUID_HV_BASE} and @p leaf is
 *     less than or equal to @p{CPUID_HV_LAST}:
 *     @llrref{LLRQ_SVM_HANDLE_CPUID_07}, @llrref{LLRQ_SVM_HANDLE_CPUID_08}
 *     1. Set @p{r[0]} to @p{0U}.
 *     2. Set @p{r[1]} to @p{0U}.
 *     3. Set @p{r[2]} to @p{0U}.
 *     4. Set @p{r[3]} to @p{0U}.
 * 11. Set @p{vmcb->save.rax} to @p{r[0]}. @llrref{LLRQ_SVM_HANDLE_CPUID_01}
 * 12. Set @p{vcpu->arch.regs.rbx} to @p{r[1]}.
 *     @llrref{LLRQ_SVM_HANDLE_CPUID_01}
 * 13. Set @p{vcpu->arch.regs.rcx} to @p{r[2]}.
 *     @llrref{LLRQ_SVM_HANDLE_CPUID_01}
 * 14. Set @p{vcpu->arch.regs.rdx} to @p{r[3]}.
 *     @llrref{LLRQ_SVM_HANDLE_CPUID_01}
 * 15. Call @p skip_instruction() with the arguments @p vmcb and
 *     @p{INSN_LEN_CPUID}. @llrref{LLRQ_SVM_HANDLE_CPUID_01}
 *
 * @calls
 * - x86_cpuid()
 * - skip_instruction()
 */
static void handle_cpuid(hv_vcpu_t *vcpu)
{
    vmcb_t *vmcb = vcpu->arch.vmcb;
    uint32_t leaf = (uint32_t) vmcb->save.rax;
    uint32_t subleaf = (uint32_t) vcpu->arch.regs.rcx;
    uint32_t r[4];

    // Start from the host's values and change what the guest must not see.
    x86_cpuid(leaf, subleaf, r);
    if (leaf == 1U) {
        // One logical CPU, APIC ID = vCPU number; no APIC, no VMX.
        r[1] = (r[1] & 0x0000FFFFU) | ((uint32_t) 1U << 16)
               | (vcpu->index << 24);
        r[2] &= ~(CPUID_1_ECX_MONITOR | CPUID_1_ECX_VMX
                  | CPUID_1_ECX_X2APIC | CPUID_1_ECX_DEADLINE);
        r[2] |= CPUID_1_ECX_HYPERVISOR;
        r[3] &= ~CPUID_1_EDX_APIC;
    } else if (leaf == 4U) {
        r[0] &= 0x00003FFFU;    // One core, no shared threads
    } else if ((leaf == 0xBU) || (leaf == 0x1FU)
               || (leaf == CPUID_SVM_FEATURES)) {
        r[0] = 0U;              // No topology, no SVM
        r[1] = 0U;
        r[2] = 0U;
        r[3] = 0U;
    } else if (leaf == CPUID_EXT_FEATURES) {
        r[2] &= ~(CPUID_EXT_ECX_SVM | CPUID_EXT_ECX_SKINIT);   // No nesting
    } else if (leaf == CPUID_HV_BASE) {
        r[0] = CPUID_HV_BASE;   // Vendor "JetOS HV    "
        r[1] = 0x4F74654AU;
        r[2] = 0x56482053U;
        r[3] = 0x20202020U;
    } else if ((leaf > CPUID_HV_BASE) && (leaf <= CPUID_HV_LAST)) {
        // No other hypervisor leaves.
        r[0] = 0U;
        r[1] = 0U;
        r[2] = 0U;
        r[3] = 0U;
    } else {
        // Other leaves are passed through.
    }
    // The results go to EAX-EDX (zero-extended to 64 bits).
    vmcb->save.rax = r[0];
    vcpu->arch.regs.rbx = r[1];
    vcpu->arch.regs.rcx = r[2];
    vcpu->arch.regs.rdx = r[3];
    skip_instruction(vmcb, INSN_LEN_CPUID);
}

/**
 * @funcname log_msr
 *
 * @description
 * Reports an MSR access that is ignored, once per MSR (up to 16 MSRs).
 *
 * @params
 * @table
 * @row{vcpu, const hv_vcpu_t *, [in] The vCPU.}
 * @row{msr, uint32_t, [in] The MSR.}
 * @row{write, bool, [in] true for WRMSR.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{logged, static uint32_t[NB_LOGGED_MSRS], The MSRs reported}
 * @row{nb_logged, static uint32_t, The number of MSRs reported}
 * @row{found, bool, Whether the MSR was reported}
 * @row{i, uint32_t, The index in logged}
 * @row{access, const char *, "read" or "write"}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_LOG_MSR_01}: @p log_msr() shall report the first access to
 *   a model specific register that is ignored, for the first 16 such registers.
 *   @traced_from{SRQ_HV_CPU_006, SRQ_HV_CON_003}
 *   @traces_to{LLRQ_SVM_LOG_MSR_01, LLRQ_SVM_LOG_MSR_02, LLRQ_SVM_LOG_MSR_03}
 *
 * @llr
 * - @llrid{LLRQ_SVM_LOG_MSR_01}: If @p msr is not one of the @p nb_logged
 *   registers of @p logged, @p nb_logged is less than @p{NB_LOGGED_MSRS} and
 *   @p write is true, @p log_msr() shall store @p msr in @p{logged[nb_logged]},
 *   increment @p nb_logged and call @p hv_printf() once with
 *   @p{"[hv] %%s: %%s of MSR 0x%%x ignored\n"}, the name of the VM, @p{"write"}
 *   and @p msr.
 *   @traced_from{HLRQ_SVM_LOG_MSR_01}
 * - @llrid{LLRQ_SVM_LOG_MSR_02}: If @p msr is not one of the @p nb_logged
 *   registers of @p logged, @p nb_logged is less than @p{NB_LOGGED_MSRS} and
 *   @p write is false, @p log_msr() shall store @p msr in
 *   @p{logged[nb_logged]}, increment @p nb_logged and call @p hv_printf() once
 *   with @p{"[hv] %%s: %%s of MSR 0x%%x ignored\n"}, the name of the VM,
 *   @p{"read"} and @p msr.
 *   @traced_from{HLRQ_SVM_LOG_MSR_01}
 * - @llrid{LLRQ_SVM_LOG_MSR_03}: If @p msr is one of the @p nb_logged registers
 *   of @p logged, or @p nb_logged is @p{NB_LOGGED_MSRS}, @p log_msr() shall
 *   leave @p logged and @p nb_logged as they are and not call @p hv_printf().
 *   @traced_from{HLRQ_SVM_LOG_MSR_01}
 *
 * @design
 * 1. Set @p found to @p false. @llrref{LLRQ_SVM_LOG_MSR_01},
 *    @llrref{LLRQ_SVM_LOG_MSR_02}, @llrref{LLRQ_SVM_LOG_MSR_03}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p nb_logged and @p found
 *    is false, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SVM_LOG_MSR_01}, @llrref{LLRQ_SVM_LOG_MSR_02},
 *    @llrref{LLRQ_SVM_LOG_MSR_03}
 *    1. Set @p found to @p{(logged[i] == msr)}.
 * 3. If @p found is false and @p nb_logged is less than @p{NB_LOGGED_MSRS}:
 *    @llrref{LLRQ_SVM_LOG_MSR_01}, @llrref{LLRQ_SVM_LOG_MSR_02},
 *    @llrref{LLRQ_SVM_LOG_MSR_03}
 *    1. If @p write is true: @llrref{LLRQ_SVM_LOG_MSR_01}
 *       1. Set @p access to @p{"write"}.
 *    2. Otherwise: @llrref{LLRQ_SVM_LOG_MSR_02}
 *       1. Set @p access to @p{"read"}.
 *    3. Set @p{logged[nb_logged]} to @p msr.
 *    4. Increment @p nb_logged.
 *    5. Call @p hv_printf() with the arguments @p{"[hv] %%s: %%s of MSR 0x%%x
 *       ignored\n"}, @p{vcpu->vm->config->name}, @p access and @p msr.
 *
 * @calls
 * - hv_printf()
 */
static void log_msr(const hv_vcpu_t *vcpu, uint32_t msr, bool write)
{
    static uint32_t logged[NB_LOGGED_MSRS];
    static uint32_t nb_logged = 0U;
    bool found = false;

    for (uint32_t i = 0U; (i < nb_logged) && !found; i++) {
        found = (logged[i] == msr);
    }
    // Report each MSR once; beyond the table, nothing more is reported.
    if (!found && (nb_logged < NB_LOGGED_MSRS)) {
        const char *access;

        if (write) {
            access = "write";
        } else {
            access = "read";
        }
        logged[nb_logged] = msr;
        nb_logged++;
        hv_printf("[hv] %s: %s of MSR 0x%x ignored\n",
                  vcpu->vm->config->name, access, msr);
    }
}

/**
 * @funcname vmcb_msr
 *
 * @description
 * Returns the VMCB field that holds a guest MSR (PAT, the SYSCALL and
 * SYSENTER MSRs, FS/GS bases), or NULL for the others.
 *
 * @params
 * @table
 * @row{s, vmcb_save_t *, [in] The VMCB save area.}
 * @row{msr, uint32_t, [in] The MSR.}
 * @endtable
 *
 * @return The field, or NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{field, uint64_t *, The field}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_VMCB_MSR_01}: If a model specific register is one that the
 *   guest may use (the page attribute table, the system call registers or the
 *   segment base registers), @p vmcb_msr() shall return its place in the
 *   control block.
 *   @traced_from{SRQ_HV_CPU_006}
 *   @traces_to{LLRQ_SVM_VMCB_MSR_01}
 * - @hlrid{HLRQ_SVM_VMCB_MSR_02}: If a model specific register is none of
 *   these, @p vmcb_msr() shall return @p NULL.
 *   @traced_from{SRQ_HV_CPU_006}
 *   @traces_to{LLRQ_SVM_VMCB_MSR_02}
 *
 * @llr
 * - @llrid{LLRQ_SVM_VMCB_MSR_01}: If @p msr is @p{MSR_PAT}, @p{MSR_STAR},
 *   @p{MSR_LSTAR}, @p{MSR_CSTAR}, @p{MSR_SFMASK}, @p{MSR_KERNEL_GS_BASE},
 *   @p{MSR_FS_BASE}, @p{MSR_GS_BASE}, @p{MSR_SYSENTER_CS}, @p{MSR_SYSENTER_ESP}
 *   or @p{MSR_SYSENTER_EIP}, @p vmcb_msr() shall return the address of
 *   @p g_pat, @p star, @p lstar, @p cstar, @p sfmask, @p kernel_gs_base,
 *   @p fs.base, @p gs.base, @p sysenter_cs, @p sysenter_esp or @p sysenter_eip
 *   of the save area, in this order.
 *   @traced_from{HLRQ_SVM_VMCB_MSR_01}
 * - @llrid{LLRQ_SVM_VMCB_MSR_02}: If @p msr is none of @p{MSR_PAT},
 *   @p{MSR_STAR}, @p{MSR_LSTAR}, @p{MSR_CSTAR}, @p{MSR_SFMASK},
 *   @p{MSR_KERNEL_GS_BASE}, @p{MSR_FS_BASE}, @p{MSR_GS_BASE},
 *   @p{MSR_SYSENTER_CS}, @p{MSR_SYSENTER_ESP} and @p{MSR_SYSENTER_EIP},
 *   @p vmcb_msr() shall return NULL.
 *   @traced_from{HLRQ_SVM_VMCB_MSR_02}
 *
 * @design
 * 1. Depending on @p{msr}: @llrref{LLRQ_SVM_VMCB_MSR_01},
 *    @llrref{LLRQ_SVM_VMCB_MSR_02}
 *    1. Case @p{MSR_PAT}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *       1. Set @p field to the address of @p{s->g_pat}.
 *       2. Leave the switch.
 *    2. Case @p{MSR_STAR}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *       1. Set @p field to the address of @p{s->star}.
 *       2. Leave the switch.
 *    3. Case @p{MSR_LSTAR}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *       1. Set @p field to the address of @p{s->lstar}.
 *       2. Leave the switch.
 *    4. Case @p{MSR_CSTAR}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *       1. Set @p field to the address of @p{s->cstar}.
 *       2. Leave the switch.
 *    5. Case @p{MSR_SFMASK}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *       1. Set @p field to the address of @p{s->sfmask}.
 *       2. Leave the switch.
 *    6. Case @p{MSR_KERNEL_GS_BASE}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *       1. Set @p field to the address of @p{s->kernel_gs_base}.
 *       2. Leave the switch.
 *    7. Case @p{MSR_FS_BASE}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *       1. Set @p field to the address of @p{s->fs.base}.
 *       2. Leave the switch.
 *    8. Case @p{MSR_GS_BASE}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *       1. Set @p field to the address of @p{s->gs.base}.
 *       2. Leave the switch.
 *    9. Case @p{MSR_SYSENTER_CS}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *       1. Set @p field to the address of @p{s->sysenter_cs}.
 *       2. Leave the switch.
 *    10. Case @p{MSR_SYSENTER_ESP}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *        1. Set @p field to the address of @p{s->sysenter_esp}.
 *        2. Leave the switch.
 *    11. Case @p{MSR_SYSENTER_EIP}: @llrref{LLRQ_SVM_VMCB_MSR_01}
 *        1. Set @p field to the address of @p{s->sysenter_eip}.
 *        2. Leave the switch.
 *    12. Otherwise (default): @llrref{LLRQ_SVM_VMCB_MSR_02}
 *        1. Set @p field to @p NULL.
 *        2. Leave the switch.
 * 2. Return @p field. @llrref{LLRQ_SVM_VMCB_MSR_01},
 *    @llrref{LLRQ_SVM_VMCB_MSR_02}
 *
 * @calls
 * None.
 */
static uint64_t *vmcb_msr(vmcb_save_t *s, uint32_t msr)
{
    uint64_t *field;

    switch (msr) {
        case MSR_PAT:
            field = &s->g_pat;
            break;
        case MSR_STAR:
            field = &s->star;
            break;
        case MSR_LSTAR:
            field = &s->lstar;
            break;
        case MSR_CSTAR:
            field = &s->cstar;
            break;
        case MSR_SFMASK:
            field = &s->sfmask;
            break;
        case MSR_KERNEL_GS_BASE:
            field = &s->kernel_gs_base;
            break;
        case MSR_FS_BASE:
            field = &s->fs.base;
            break;
        case MSR_GS_BASE:
            field = &s->gs.base;
            break;
        case MSR_SYSENTER_CS:
            field = &s->sysenter_cs;
            break;
        case MSR_SYSENTER_ESP:
            field = &s->sysenter_esp;
            break;
        case MSR_SYSENTER_EIP:
            field = &s->sysenter_eip;
            break;
        default:
            field = NULL;
            break;
    }
    return field;
}

/**
 * @funcname handle_msr
 *
 * @description
 * Handles an RDMSR or WRMSR exit: EFER (with SVME hidden), the TSC (through
 * the TSC offset) and the MSRs kept in the VMCB; others read 0 and ignore
 * writes.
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
 * @row{vmcb, vmcb_t *, The vCPU's VMCB}
 * @row{msr, uint32_t, The MSR (ECX)}
 * @row{write, bool, Whether it is WRMSR}
 * @row{value, uint64_t, The value written (EDX:EAX) or read}
 * @row{field, uint64_t *, The VMCB field of the MSR, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_HANDLE_MSR_01}: @p handle_msr() shall emulate a read or
 *   write of a model specific register: EFER without SVM visible, the time
 *   stamp counter through the offset, and the registers kept in the control
 *   block.
 *   @traced_from{SRQ_HV_CPU_006}
 *   @traces_to{LLRQ_SVM_HANDLE_MSR_01, LLRQ_SVM_HANDLE_MSR_02,
 *     LLRQ_SVM_HANDLE_MSR_03, LLRQ_SVM_HANDLE_MSR_04, LLRQ_SVM_HANDLE_MSR_05,
 *     LLRQ_SVM_HANDLE_MSR_06, LLRQ_SVM_HANDLE_MSR_08, LLRQ_SVM_HANDLE_MSR_09}
 * - @hlrid{HLRQ_SVM_HANDLE_MSR_02}: @p handle_msr() shall give zero for a read
 *   of another model specific register and ignore a write of it.
 *   @traced_from{SRQ_HV_CPU_006}
 *   @traces_to{LLRQ_SVM_HANDLE_MSR_07, LLRQ_SVM_HANDLE_MSR_08,
 *     LLRQ_SVM_HANDLE_MSR_09}
 *
 * @llr
 * - @llrid{LLRQ_SVM_HANDLE_MSR_01}: If the register (the low 32 bits of @p rcx
 *   of the saved registers of the vCPU) is @p{MSR_EFER} and @p exit_info1 of
 *   the control area of the VMCB is 1 (a write), @p handle_msr() shall set
 *   @p efer of the save area to the value written (the low 32 bits of @p rdx of
 *   the saved registers as its high half and the low 32 bits of @p rax of the
 *   save area as its low half), with @p{EFER_SVME} set.
 *   @traced_from{HLRQ_SVM_HANDLE_MSR_01}
 * - @llrid{LLRQ_SVM_HANDLE_MSR_02}: If the register is @p{MSR_EFER} and
 *   @p exit_info1 is not 1 (a read), @p handle_msr() shall take as the value
 *   read @p efer of the save area with @p{EFER_SVME} cleared.
 *   @traced_from{HLRQ_SVM_HANDLE_MSR_01}
 * - @llrid{LLRQ_SVM_HANDLE_MSR_03}: If the register is @p{MSR_TSC} and
 *   @p exit_info1 is 1, @p handle_msr() shall set @p tsc_offset of the control
 *   area to the value written minus the result of @p x86_rdtsc().
 *   @traced_from{HLRQ_SVM_HANDLE_MSR_01}
 * - @llrid{LLRQ_SVM_HANDLE_MSR_04}: If the register is @p{MSR_TSC} and
 *   @p exit_info1 is not 1, @p handle_msr() shall take as the value read the
 *   result of @p x86_rdtsc() plus @p tsc_offset of the control area.
 *   @traced_from{HLRQ_SVM_HANDLE_MSR_01}
 * - @llrid{LLRQ_SVM_HANDLE_MSR_05}: If the register is neither @p{MSR_EFER} nor
 *   @p{MSR_TSC}, @p vmcb_msr() returns a field for it and @p exit_info1 is 1,
 *   @p handle_msr() shall store the value written in that field.
 *   @traced_from{HLRQ_SVM_HANDLE_MSR_01}
 * - @llrid{LLRQ_SVM_HANDLE_MSR_06}: If the register is neither @p{MSR_EFER} nor
 *   @p{MSR_TSC}, @p vmcb_msr() returns a field for it and @p exit_info1 is not
 *   1, @p handle_msr() shall take that field as the value read.
 *   @traced_from{HLRQ_SVM_HANDLE_MSR_01}
 * - @llrid{LLRQ_SVM_HANDLE_MSR_07}: If the register is neither @p{MSR_EFER} nor
 *   @p{MSR_TSC} and @p vmcb_msr() returns NULL for it, @p handle_msr() shall
 *   call @p log_msr() once with @p vcpu, the register and whether @p exit_info1
 *   is 1, and take 0 as the value read.
 *   @traced_from{HLRQ_SVM_HANDLE_MSR_02}
 * - @llrid{LLRQ_SVM_HANDLE_MSR_08}: If and only if @p exit_info1 is not 1,
 *   @p handle_msr() shall store the low 32 bits of the value read in @p rax of
 *   the save area and its high 32 bits in @p rdx of the saved registers, with
 *   the bits 63 to 32 of both 0.
 *   @traced_from{HLRQ_SVM_HANDLE_MSR_01, HLRQ_SVM_HANDLE_MSR_02}
 * - @llrid{LLRQ_SVM_HANDLE_MSR_09}: @p handle_msr() shall call
 *   @p skip_instruction() once with the VMCB and @p{INSN_LEN_MSR}.
 *   @traced_from{HLRQ_SVM_HANDLE_MSR_01, HLRQ_SVM_HANDLE_MSR_02}
 *
 * @design
 * 1. Set @p vmcb to @p{vcpu->arch.vmcb}. @llrref{LLRQ_SVM_HANDLE_MSR_01},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_02}, @llrref{LLRQ_SVM_HANDLE_MSR_03},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_04}, @llrref{LLRQ_SVM_HANDLE_MSR_05},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_06}, @llrref{LLRQ_SVM_HANDLE_MSR_07},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_08}, @llrref{LLRQ_SVM_HANDLE_MSR_09}
 * 2. Set @p msr to @p{(uint32_t) vcpu->arch.regs.rcx}.
 *    @llrref{LLRQ_SVM_HANDLE_MSR_01}, @llrref{LLRQ_SVM_HANDLE_MSR_02},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_03}, @llrref{LLRQ_SVM_HANDLE_MSR_04},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_05}, @llrref{LLRQ_SVM_HANDLE_MSR_06},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_07}
 * 3. Set @p write to @p{vmcb->control.exit_info1 == 1U}.
 *    @llrref{LLRQ_SVM_HANDLE_MSR_01}, @llrref{LLRQ_SVM_HANDLE_MSR_02},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_03}, @llrref{LLRQ_SVM_HANDLE_MSR_04},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_05}, @llrref{LLRQ_SVM_HANDLE_MSR_06},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_07}, @llrref{LLRQ_SVM_HANDLE_MSR_08}
 * 4. Set @p value to
 *    @p{(vcpu->arch.regs.rdx << 32) | (vmcb->save.rax & 0xFFFFFFFFU)}.
 *    @llrref{LLRQ_SVM_HANDLE_MSR_01}, @llrref{LLRQ_SVM_HANDLE_MSR_03},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_05}
 * 5. Call @p vmcb_msr() with the arguments the address of @p{vmcb->save} and
 *    @p msr, and store the result in @p field. @llrref{LLRQ_SVM_HANDLE_MSR_05},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_06}, @llrref{LLRQ_SVM_HANDLE_MSR_07}
 * 6. If @p msr is equal to @p{MSR_EFER}: @llrref{LLRQ_SVM_HANDLE_MSR_01},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_02}
 *    1. If @p write is true: @llrref{LLRQ_SVM_HANDLE_MSR_01}
 *       1. Set @p{vmcb->save.efer} to @p{value | EFER_SVME}.
 *    2. Otherwise: @llrref{LLRQ_SVM_HANDLE_MSR_02}
 *       1. Set @p value to @p{vmcb->save.efer & ~EFER_SVME}.
 * 7. Otherwise, if @p msr is equal to @p{MSR_TSC}:
 *    @llrref{LLRQ_SVM_HANDLE_MSR_03}, @llrref{LLRQ_SVM_HANDLE_MSR_04}
 *    1. If @p write is true: @llrref{LLRQ_SVM_HANDLE_MSR_03}
 *       1. Set @p{vmcb->control.tsc_offset} to @p{value - x86_rdtsc()}.
 *    2. Otherwise: @llrref{LLRQ_SVM_HANDLE_MSR_04}
 *       1. Set @p value to @p{x86_rdtsc() + vmcb->control.tsc_offset}.
 * 8. Otherwise, if @p field is not NULL: @llrref{LLRQ_SVM_HANDLE_MSR_05},
 *    @llrref{LLRQ_SVM_HANDLE_MSR_06}
 *    1. If @p write is true: @llrref{LLRQ_SVM_HANDLE_MSR_05}
 *       1. Set @p{*field} to @p value.
 *    2. Otherwise: @llrref{LLRQ_SVM_HANDLE_MSR_06}
 *       1. Set @p value to the value at @p field.
 * 9. Otherwise: @llrref{LLRQ_SVM_HANDLE_MSR_07}
 *    1. Call @p log_msr() with the arguments @p vcpu, @p msr and @p write.
 *    2. Set @p value to @p{0U}.
 * 10. If @p write is false: @llrref{LLRQ_SVM_HANDLE_MSR_08}
 *     1. Set @p{vmcb->save.rax} to @p{value & 0xFFFFFFFFU}.
 *     2. Set @p{vcpu->arch.regs.rdx} to @p{value >> 32}.
 * 11. Call @p skip_instruction() with the arguments @p vmcb and
 *     @p{INSN_LEN_MSR}. @llrref{LLRQ_SVM_HANDLE_MSR_09}
 *
 * @calls
 * - vmcb_msr()
 * - x86_rdtsc()
 * - log_msr()
 * - skip_instruction()
 */
static void handle_msr(hv_vcpu_t *vcpu)
{
    vmcb_t *vmcb = vcpu->arch.vmcb;
    uint32_t msr = (uint32_t) vcpu->arch.regs.rcx;
    bool write = vmcb->control.exit_info1 == 1U;   // 0: RDMSR, 1: WRMSR
    // WRMSR writes EDX:EAX.
    uint64_t value = (vcpu->arch.regs.rdx << 32)
                     | (vmcb->save.rax & 0xFFFFFFFFU);
    uint64_t *field = vmcb_msr(&vmcb->save, msr);

    if (msr == MSR_EFER) {
        // SVME stays set in the guest's EFER, but is hidden.
        if (write) {
            vmcb->save.efer = value | EFER_SVME;
        } else {
            value = vmcb->save.efer & ~EFER_SVME;
        }
    } else if (msr == MSR_TSC) {
        // The guest's TSC is the host's plus the VMCB offset.
        if (write) {
            vmcb->control.tsc_offset = value - x86_rdtsc();
        } else {
            value = x86_rdtsc() + vmcb->control.tsc_offset;
        }
    } else if (field != NULL) {
        // VMLOAD/VMRUN load the field into the CPU at the next VMRUN.
        if (write) {
            *field = value;
        } else {
            value = *field;
        }
    } else {
        log_msr(vcpu, msr, write);
        value = 0U;
    }
    // RDMSR returns EDX:EAX.
    if (!write) {
        vmcb->save.rax = value & 0xFFFFFFFFU;
        vcpu->arch.regs.rdx = value >> 32;
    }
    skip_instruction(vmcb, INSN_LEN_MSR);
}

/**
 * @funcname report_state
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
 * @row{s, const vmcb_save_t *, The VMCB save area}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_REPORT_STATE_01}: @p report_state() shall report the main
 *   registers of a vCPU whose VM stops.
 *   @traced_from{SRQ_HV_CON_003, SRQ_HV_ERR_001}
 *   @traces_to{LLRQ_SVM_REPORT_STATE_01}
 *
 * @llr
 * - @llrid{LLRQ_SVM_REPORT_STATE_01}: @p report_state() shall call
 *   @p hv_printf() once with @p{"[hv] %%s: RIP 0x%%lx RSP 0x%%lx RFLAGS 0x%%lx
 *   CS 0x%%x\n[hv] %%s: CR0 0x%%lx CR3 0x%%lx CR4 0x%%lx EFER 0x%%lx\n"}, the
 *   name of the VM, @p rip, @p rsp, @p rflags and the selector of @p cs of the
 *   save area of the VMCB of the vCPU, the name of the VM again, and @p cr0,
 *   @p cr3, @p cr4 and @p efer of the save area.
 *   @traced_from{HLRQ_SVM_REPORT_STATE_01}
 *
 * @design
 * 1. Set @p s to the address of @p{vcpu->arch.vmcb->save}.
 *    @llrref{LLRQ_SVM_REPORT_STATE_01}
 * 2. Call @p hv_printf() with the arguments
 *    @p{"[hv] %%s: RIP 0x%%lx RSP 0x%%lx RFLAGS 0x%%lx CS 0x%%x\n"}
 *    @p{"[hv] %%s: CR0 0x%%lx CR3 0x%%lx CR4 0x%%lx EFER 0x%%lx\n"},
 *    @p{vcpu->vm->config->name}, @p{s->rip}, @p{s->rsp}, @p{s->rflags},
 *    @p{(uint32_t) s->cs.selector}, @p{vcpu->vm->config->name}, @p{s->cr0},
 *    @p{s->cr3}, @p{s->cr4} and @p{s->efer}. @llrref{LLRQ_SVM_REPORT_STATE_01}
 *
 * @calls
 * - hv_printf()
 */
static void report_state(const hv_vcpu_t *vcpu)
{
    const vmcb_save_t *s = &vcpu->arch.vmcb->save;

    hv_printf("[hv] %s: RIP 0x%lx RSP 0x%lx RFLAGS 0x%lx CS 0x%x\n"
              "[hv] %s: CR0 0x%lx CR3 0x%lx CR4 0x%lx EFER 0x%lx\n",
              vcpu->vm->config->name, s->rip, s->rsp, s->rflags,
              (uint32_t) s->cs.selector, vcpu->vm->config->name, s->cr0,
              s->cr3, s->cr4, s->efer);
}

/**
 * @funcname handle_exit
 *
 * @description
 * Handles a \#VMEXIT of a vCPU.
 *
 * @params
 * @table
 * @row{cpu, hv_cpu_t *, [in,out] The CPU.}
 * @endtable
 *
 * @return What the run loop does next: HV_CONTINUE, HV_RESET or HV_STOP.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{vcpu, hv_vcpu_t *, The CPU's vCPU}
 * @row{vmcb, vmcb_t *, Its VMCB}
 * @row{c, vmcb_control_t *, The VMCB's control area}
 * @row{name, const char *, The VM's name}
 * @row{action, hv_action_e, What the run loop does next}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_HANDLE_EXIT_01}: If the exit of a guest is a physical
 *   interrupt, @p cpuid, an access to a model specific register, or a
 *   virtualization instruction, @p INVLPGA, @p MONITOR or @p MWAIT (which raise
 *   an invalid opcode exception in the guest), @p handle_exit() shall handle it
 *   and return @p{HV_CONTINUE}.
 *   @traced_from{SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_SVM_HANDLE_EXIT_02, LLRQ_SVM_HANDLE_EXIT_05,
 *     LLRQ_SVM_HANDLE_EXIT_06, LLRQ_SVM_HANDLE_EXIT_07}
 * - @hlrid{HLRQ_SVM_HANDLE_EXIT_02}: If the exit of a guest is an access
 *   outside its RAM, a triple fault, an invalid state or an unexpected exit,
 *   @p handle_exit() shall print a message and the registers of the guest for
 *   the VM and return @p{HV_STOP}.
 *   @traced_from{SRQ_HV_ERR_001, SRQ_HV_MEM_002}
 *   @traces_to{LLRQ_SVM_HANDLE_EXIT_08, LLRQ_SVM_HANDLE_EXIT_09,
 *     LLRQ_SVM_HANDLE_EXIT_10, LLRQ_SVM_HANDLE_EXIT_11}
 * - @hlrid{HLRQ_SVM_HANDLE_EXIT_03}: If the exit of a guest is a halt,
 *   @p handle_exit() shall handle it and return what its handling gives
 *   (@p{HV_CONTINUE} or @p{HV_STOP}).
 *   @traced_from{SRQ_HV_CPU_010, SRQ_HV_INT_007}
 *   @traces_to{LLRQ_SVM_HANDLE_EXIT_03}
 * - @hlrid{HLRQ_SVM_HANDLE_EXIT_04}: If the exit of a guest is a port access,
 *   @p handle_exit() shall handle it and return what its handling gives
 *   (@p{HV_CONTINUE}, @p{HV_RESET} or @p{HV_STOP}).
 *   @traced_from{SRQ_HV_CPU_010, SRQ_HV_DEV_001}
 *   @traces_to{LLRQ_SVM_HANDLE_EXIT_04}
 * - @hlrid{HLRQ_SVM_HANDLE_EXIT_05}: If an exit of a guest interrupted the
 *   delivery of an event, @p handle_exit() shall deliver the event again at the
 *   next entry of the guest.
 *   @traced_from{SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_SVM_HANDLE_EXIT_01}
 *
 * @llr
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_01}: If and only if @p{SVM_EVENT_VALID} is set
 *   in @p exit_int_info of the control area of the VMCB of the vCPU of the CPU,
 *   @p handle_exit() shall set @p event_inj of the control area to
 *   @p exit_int_info.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_05}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_02}: If @p exit_code of the control area is
 *   @p{SVM_EXIT_INTR}, @p handle_exit() shall return @p{HV_CONTINUE} without
 *   calling a handler.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_01}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_03}: If @p exit_code is @p{SVM_EXIT_HLT},
 *   @p handle_exit() shall return the result of @p handle_hlt() for @p cpu.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_03}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_04}: If @p exit_code is @p{SVM_EXIT_IOIO},
 *   @p handle_exit() shall return the result of @p handle_io() for the vCPU.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_04}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_05}: If @p exit_code is @p{SVM_EXIT_CPUID},
 *   @p handle_exit() shall call @p handle_cpuid() once with the vCPU and return
 *   @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_01}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_06}: If @p exit_code is @p{SVM_EXIT_MSR},
 *   @p handle_exit() shall call @p handle_msr() once with the vCPU and return
 *   @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_01}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_07}: If @p exit_code is @p{SVM_EXIT_VMRUN},
 *   @p{SVM_EXIT_VMMCALL}, @p{SVM_EXIT_VMLOAD}, @p{SVM_EXIT_VMSAVE},
 *   @p{SVM_EXIT_STGI}, @p{SVM_EXIT_CLGI}, @p{SVM_EXIT_SKINIT},
 *   @p{SVM_EXIT_INVLPGA}, @p{SVM_EXIT_MONITOR} or @p{SVM_EXIT_MWAIT},
 *   @p handle_exit() shall call @p inject_exception() once with the VMCB and
 *   @p{EXCEPTION_UD}, and return @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_01}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_08}: If @p exit_code is @p{SVM_EXIT_NPF},
 *   @p handle_exit() shall call @p hv_printf() once with @p{"[hv] %%s: access
 *   to guest-physical address 0x%%lx outside its RAM (error code 0x%%lx)\n"},
 *   the name of the VM, @p exit_info2 and @p exit_info1 of the control area,
 *   then @p report_state() once with the vCPU, and return @p{HV_STOP}.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_02}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_09}: If @p exit_code is @p{SVM_EXIT_SHUTDOWN},
 *   @p handle_exit() shall call @p hv_printf() once with
 *   @p{"[hv] %%s: shutdown (triple fault)\n"} and the name of the VM, then
 *   @p report_state() once with the vCPU, and return @p{HV_STOP}.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_02}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_10}: If @p exit_code is @p{SVM_EXIT_INVALID},
 *   @p handle_exit() shall call @p hv_printf() once with
 *   @p{"[hv] %%s: invalid guest state\n"} and the name of the VM, then
 *   @p report_state() once with the vCPU, and return @p{HV_STOP}.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_02}
 * - @llrid{LLRQ_SVM_HANDLE_EXIT_11}: If @p exit_code is none of
 *   @p{SVM_EXIT_INTR}, @p{SVM_EXIT_HLT}, @p{SVM_EXIT_IOIO}, @p{SVM_EXIT_CPUID},
 *   @p{SVM_EXIT_MSR}, @p{SVM_EXIT_VMRUN}, @p{SVM_EXIT_VMMCALL},
 *   @p{SVM_EXIT_VMLOAD}, @p{SVM_EXIT_VMSAVE}, @p{SVM_EXIT_STGI},
 *   @p{SVM_EXIT_CLGI}, @p{SVM_EXIT_SKINIT}, @p{SVM_EXIT_INVLPGA},
 *   @p{SVM_EXIT_MONITOR}, @p{SVM_EXIT_MWAIT}, @p{SVM_EXIT_NPF},
 *   @p{SVM_EXIT_SHUTDOWN} and @p{SVM_EXIT_INVALID}, @p handle_exit() shall call
 *   @p hv_printf() once with
 *   @p{"[hv] %%s: unexpected exit 0x%%lx (0x%%lx, 0x%%lx)\n"}, the name of the
 *   VM, @p exit_code, @p exit_info1 and @p exit_info2, then @p report_state()
 *   once with the vCPU, and return @p{HV_STOP}.
 *   @traced_from{HLRQ_SVM_HANDLE_EXIT_02}
 *
 * @design
 * 1. Set @p vcpu to the address of @p{cpu->vcpu}.
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_01}, @llrref{LLRQ_SVM_HANDLE_EXIT_02},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_03}, @llrref{LLRQ_SVM_HANDLE_EXIT_04},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_05}, @llrref{LLRQ_SVM_HANDLE_EXIT_06},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_07}, @llrref{LLRQ_SVM_HANDLE_EXIT_08},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_09}, @llrref{LLRQ_SVM_HANDLE_EXIT_10},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_11}
 * 2. Set @p vmcb to @p{vcpu->arch.vmcb}. @llrref{LLRQ_SVM_HANDLE_EXIT_01},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_02}, @llrref{LLRQ_SVM_HANDLE_EXIT_03},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_04}, @llrref{LLRQ_SVM_HANDLE_EXIT_05},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_06}, @llrref{LLRQ_SVM_HANDLE_EXIT_07},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_08}, @llrref{LLRQ_SVM_HANDLE_EXIT_09},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_10}, @llrref{LLRQ_SVM_HANDLE_EXIT_11}
 * 3. Set @p c to the address of @p{vmcb->control}.
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_01}, @llrref{LLRQ_SVM_HANDLE_EXIT_02},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_03}, @llrref{LLRQ_SVM_HANDLE_EXIT_04},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_05}, @llrref{LLRQ_SVM_HANDLE_EXIT_06},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_07}, @llrref{LLRQ_SVM_HANDLE_EXIT_08},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_09}, @llrref{LLRQ_SVM_HANDLE_EXIT_10},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_11}
 * 4. Set @p name to @p{vcpu->vm->config->name}.
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_08}, @llrref{LLRQ_SVM_HANDLE_EXIT_09},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_10}, @llrref{LLRQ_SVM_HANDLE_EXIT_11}
 * 5. Set @p action to @p{HV_CONTINUE}. @llrref{LLRQ_SVM_HANDLE_EXIT_02},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_05}, @llrref{LLRQ_SVM_HANDLE_EXIT_06},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_07}
 * 6. If @p{(c->exit_int_info & SVM_EVENT_VALID)} is not equal to @p{0U}:
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_01}
 *    1. Set @p{c->event_inj} to @p{c->exit_int_info}.
 * 7. Depending on @p{c->exit_code}: @llrref{LLRQ_SVM_HANDLE_EXIT_02},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_03}, @llrref{LLRQ_SVM_HANDLE_EXIT_04},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_05}, @llrref{LLRQ_SVM_HANDLE_EXIT_06},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_07}, @llrref{LLRQ_SVM_HANDLE_EXIT_08},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_09}, @llrref{LLRQ_SVM_HANDLE_EXIT_10},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_11}
 *    1. Case @p{SVM_EXIT_INTR}: @llrref{LLRQ_SVM_HANDLE_EXIT_02}
 *       1. Leave the switch.
 *    2. Case @p{SVM_EXIT_HLT}: @llrref{LLRQ_SVM_HANDLE_EXIT_03}
 *       1. Call @p handle_hlt() with the argument @p cpu, and store the result
 *          in @p action.
 *       2. Leave the switch.
 *    3. Case @p{SVM_EXIT_IOIO}: @llrref{LLRQ_SVM_HANDLE_EXIT_04}
 *       1. Call @p handle_io() with the argument @p vcpu, and store the result
 *          in @p action.
 *       2. Leave the switch.
 *    4. Case @p{SVM_EXIT_CPUID}: @llrref{LLRQ_SVM_HANDLE_EXIT_05}
 *       1. Call @p handle_cpuid() with the argument @p vcpu.
 *       2. Leave the switch.
 *    5. Case @p{SVM_EXIT_MSR}: @llrref{LLRQ_SVM_HANDLE_EXIT_06}
 *       1. Call @p handle_msr() with the argument @p vcpu.
 *       2. Leave the switch.
 *    6. Case @p{SVM_EXIT_VMRUN} or @p{SVM_EXIT_VMMCALL} or @p{SVM_EXIT_VMLOAD}
 *       or @p{SVM_EXIT_VMSAVE} or @p{SVM_EXIT_STGI} or @p{SVM_EXIT_CLGI} or
 *       @p{SVM_EXIT_SKINIT} or @p{SVM_EXIT_INVLPGA} or @p{SVM_EXIT_MONITOR} or
 *       @p{SVM_EXIT_MWAIT}: @llrref{LLRQ_SVM_HANDLE_EXIT_07}
 *       1. Call @p inject_exception() with the arguments @p vmcb and
 *          @p{EXCEPTION_UD}.
 *       2. Leave the switch.
 *    7. Case @p{SVM_EXIT_NPF}: @llrref{LLRQ_SVM_HANDLE_EXIT_08}
 *       1. Call @p hv_printf() with the arguments
 *          @p{"[hv] %%s: access to guest-physical address 0x%%lx "}
 *          @p{"outside its RAM (error code 0x%%lx)\n"}, @p name,
 *          @p{c->exit_info2} and @p{c->exit_info1}.
 *       2. Call @p report_state() with the argument @p vcpu.
 *       3. Set @p action to @p{HV_STOP}.
 *       4. Leave the switch.
 *    8. Case @p{SVM_EXIT_SHUTDOWN}: @llrref{LLRQ_SVM_HANDLE_EXIT_09}
 *       1. Call @p hv_printf() with the arguments
 *          @p{"[hv] %%s: shutdown (triple fault)\n"} and @p name.
 *       2. Call @p report_state() with the argument @p vcpu.
 *       3. Set @p action to @p{HV_STOP}.
 *       4. Leave the switch.
 *    9. Case @p{SVM_EXIT_INVALID}: @llrref{LLRQ_SVM_HANDLE_EXIT_10}
 *       1. Call @p hv_printf() with the arguments
 *          @p{"[hv] %%s: invalid guest state\n"} and @p name.
 *       2. Call @p report_state() with the argument @p vcpu.
 *       3. Set @p action to @p{HV_STOP}.
 *       4. Leave the switch.
 *    10. Otherwise (default): @llrref{LLRQ_SVM_HANDLE_EXIT_11}
 *        1. Call @p hv_printf() with the arguments
 *           @p{"[hv] %%s: unexpected exit 0x%%lx (0x%%lx, 0x%%lx)\n"}, @p name,
 *           @p{c->exit_code}, @p{c->exit_info1} and @p{c->exit_info2}.
 *        2. Call @p report_state() with the argument @p vcpu.
 *        3. Set @p action to @p{HV_STOP}.
 *        4. Leave the switch.
 * 8. Return @p action. @llrref{LLRQ_SVM_HANDLE_EXIT_02},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_03}, @llrref{LLRQ_SVM_HANDLE_EXIT_04},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_05}, @llrref{LLRQ_SVM_HANDLE_EXIT_06},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_07}, @llrref{LLRQ_SVM_HANDLE_EXIT_08},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_09}, @llrref{LLRQ_SVM_HANDLE_EXIT_10},
 *    @llrref{LLRQ_SVM_HANDLE_EXIT_11}
 *
 * @calls
 * - handle_hlt()
 * - handle_io()
 * - handle_cpuid()
 * - handle_msr()
 * - inject_exception()
 * - hv_printf()
 * - report_state()
 */
static hv_action_e handle_exit(hv_cpu_t *cpu)
{
    hv_vcpu_t *vcpu = &cpu->vcpu;
    vmcb_t *vmcb = vcpu->arch.vmcb;
    vmcb_control_t *c = &vmcb->control;
    const char *name = vcpu->vm->config->name;
    hv_action_e action = HV_CONTINUE;

    // An event whose delivery was interrupted is delivered again.
    if ((c->exit_int_info & SVM_EVENT_VALID) != 0U) {
        c->event_inj = c->exit_int_info;
    }

    switch (c->exit_code) {
        case SVM_EXIT_INTR:
            // Handled by the host when svm_vmrun() set GIF.
            break;
        case SVM_EXIT_HLT:
            action = handle_hlt(cpu);
            break;
        case SVM_EXIT_IOIO:
            action = handle_io(vcpu);
            break;
        case SVM_EXIT_CPUID:
            handle_cpuid(vcpu);
            break;
        case SVM_EXIT_MSR:
            handle_msr(vcpu);
            break;
        case SVM_EXIT_VMRUN:
        case SVM_EXIT_VMMCALL:
        case SVM_EXIT_VMLOAD:
        case SVM_EXIT_VMSAVE:
        case SVM_EXIT_STGI:
        case SVM_EXIT_CLGI:
        case SVM_EXIT_SKINIT:
        case SVM_EXIT_INVLPGA:
        case SVM_EXIT_MONITOR:
        case SVM_EXIT_MWAIT:
            inject_exception(vmcb, EXCEPTION_UD);
            break;
        case SVM_EXIT_NPF:
            hv_printf("[hv] %s: access to guest-physical address 0x%lx "
                      "outside its RAM (error code 0x%lx)\n", name,
                      c->exit_info2, c->exit_info1);
            report_state(vcpu);
            action = HV_STOP;
            break;
        case SVM_EXIT_SHUTDOWN:
            hv_printf("[hv] %s: shutdown (triple fault)\n", name);
            report_state(vcpu);
            action = HV_STOP;
            break;
        case SVM_EXIT_INVALID:
            hv_printf("[hv] %s: invalid guest state\n", name);
            report_state(vcpu);
            action = HV_STOP;
            break;
        default:
            hv_printf("[hv] %s: unexpected exit 0x%lx (0x%lx, 0x%lx)\n",
                      name, c->exit_code, c->exit_info1, c->exit_info2);
            report_state(vcpu);
            action = HV_STOP;
            break;
    }
    return action;
}

/**
 * @funcname hv_arch_vcpu_run
 *
 * @description
 * The run loop of a vCPU: delivers the virtual timer ticks and interrupts,
 * runs the guest, handles its exit; a reset reloads the VM, a stop halts the
 * CPU. Doesn't return.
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
 * @row{c, vmcb_control_t *, The VMCB's control area}
 * @row{action, hv_action_e, What to do after the exit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_HV_ARCH_VCPU_RUN_01}: @p hv_arch_vcpu_run() shall run the
 *   guest of a vCPU for ever, handling its exits, with the timer ticks and
 *   interrupts delivered before each run.
 *   @traced_from{SRQ_HV_CPU_005, SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_SVM_HV_ARCH_VCPU_RUN_01, LLRQ_SVM_HV_ARCH_VCPU_RUN_02,
 *     LLRQ_SVM_HV_ARCH_VCPU_RUN_03, LLRQ_SVM_HV_ARCH_VCPU_RUN_06}
 * - @hlrid{HLRQ_SVM_HV_ARCH_VCPU_RUN_02}: @p hv_arch_vcpu_run() shall load the
 *   VM again and restart it when its guest resets it.
 *   @traced_from{SRQ_HV_VM_007}
 *   @traces_to{LLRQ_SVM_HV_ARCH_VCPU_RUN_04}
 * - @hlrid{HLRQ_SVM_HV_ARCH_VCPU_RUN_03}: @p hv_arch_vcpu_run() shall stop only
 *   this VM, with a message, halting its CPU, when it must stop.
 *   @traced_from{SRQ_HV_ERR_001, SRQ_HV_ERR_002, SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_SVM_HV_ARCH_VCPU_RUN_05}
 *
 * @llr
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_RUN_01}: @p hv_arch_vcpu_run() shall, again
 *   and again without returning, call in this order @p deliver_ticks() with
 *   @p cpu and the VM of the vCPU of the CPU, @p inject_interrupt() with the
 *   vCPU, @p svm_vmrun() with the saved registers and @p vmcb_pa of the vCPU,
 *   and @p handle_exit() with @p cpu, and set @p event_inj of the control area
 *   of the VMCB of the vCPU to 0 between @p svm_vmrun() and @p handle_exit().
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_RUN_02}: If @p flush_tlb of the vCPU is true
 *   before @p svm_vmrun(), @p hv_arch_vcpu_run() shall set @p tlb_control of
 *   the control area to @p{SVM_TLB_FLUSH_ALL} and @p flush_tlb to false.
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_RUN_03}: If @p flush_tlb of the vCPU is false
 *   before @p svm_vmrun(), @p hv_arch_vcpu_run() shall set @p tlb_control of
 *   the control area to @p{SVM_TLB_DO_NOTHING} and leave @p flush_tlb false.
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_RUN_04}: If @p handle_exit() returns
 *   @p{HV_RESET}, @p hv_arch_vcpu_run() shall increment @p resets of the VM and
 *   call, in this order, @p vm_print() with the VM and @p{"reset"},
 *   @p vm_load() with the VM and @p hv_arch_vcpu_init() with the vCPU, before
 *   it runs the guest again.
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_RUN_02}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_RUN_05}: If @p handle_exit() returns
 *   @p{HV_STOP}, @p hv_arch_vcpu_run() shall call, in this order,
 *   @p lapic_timer_stop(), @p vm_print() with the VM and @p{"stopped"}, and
 *   @p hv_halt_forever().
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_RUN_03}
 * - @llrid{LLRQ_SVM_HV_ARCH_VCPU_RUN_06}: If @p handle_exit() returns neither
 *   @p{HV_RESET} nor @p{HV_STOP}, @p hv_arch_vcpu_run() shall run the guest
 *   again without calling @p vm_print().
 *   @traced_from{HLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 *
 * @design
 * 1. Set @p vcpu to the address of @p{cpu->vcpu}.
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_01},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_02},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_03},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_04}
 * 2. Set @p vm to @p{vcpu->vm}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_01},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_04},
 *    @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_05}
 * 3. While @p true is true: @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 *    1. Set @p c to the address of @p{vcpu->arch.vmcb->control}.
 *       @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_01},
 *       @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_02},
 *       @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_03}
 *    2. Call @p deliver_ticks() with the arguments @p cpu and @p vm.
 *       @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 *    3. Call @p inject_interrupt() with the argument @p vcpu.
 *       @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 *    4. If @p{vcpu->arch.flush_tlb} is true:
 *       @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_02}
 *       1. Set @p{c->tlb_control} to @p{SVM_TLB_FLUSH_ALL}.
 *    5. Otherwise: @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_03}
 *       1. Set @p{c->tlb_control} to @p{SVM_TLB_DO_NOTHING}.
 *    6. Set @p{vcpu->arch.flush_tlb} to @p false.
 *       @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_02},
 *       @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_03}
 *    7. Call @p svm_vmrun() with the arguments the address of
 *       @p{vcpu->arch.regs} and @p{vcpu->arch.vmcb_pa}.
 *       @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 *    8. Set @p{c->event_inj} to @p{0U}. @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 *    9. Call @p handle_exit() with the argument @p cpu, and store the result in
 *       @p action. @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_01}
 *    10. If @p action is equal to @p{HV_RESET}:
 *        @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_04}
 *        1. Increment @p{vm->resets}.
 *        2. Call @p vm_print() with the arguments @p vm and @p{"reset"}.
 *        3. Call @p vm_load() with the argument @p vm.
 *        4. Call @p hv_arch_vcpu_init() with the argument @p vcpu.
 *    11. Otherwise, if @p action is equal to @p{HV_STOP}:
 *        @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_05},
 *        @llrref{LLRQ_SVM_HV_ARCH_VCPU_RUN_06}
 *        1. Call @p lapic_timer_stop().
 *        2. Call @p vm_print() with the arguments @p vm and @p{"stopped"}.
 *        3. Call @p hv_halt_forever().
 *
 * @calls
 * - deliver_ticks()
 * - inject_interrupt()
 * - svm_vmrun()
 * - handle_exit()
 * - vm_print()
 * - vm_load()
 * - hv_arch_vcpu_init()
 * - lapic_timer_stop()
 * - hv_halt_forever()
 */
void hv_arch_vcpu_run(hv_cpu_t *cpu)
{
    hv_vcpu_t *vcpu = &cpu->vcpu;
    hv_vm_t *vm = vcpu->vm;

    while (true) {
        vmcb_control_t *c = &vcpu->arch.vmcb->control;
        hv_action_e action;

        // Timer ticks become IRQ 0, the next PIC interrupt goes to V_IRQ.
        deliver_ticks(cpu, vm);
        inject_interrupt(vcpu);
        // The guest's TLB is flushed after a (re)start only.
        if (vcpu->arch.flush_tlb) {
            c->tlb_control = SVM_TLB_FLUSH_ALL;
        } else {
            c->tlb_control = SVM_TLB_DO_NOTHING;
        }
        vcpu->arch.flush_tlb = false;

        svm_vmrun(&vcpu->arch.regs, vcpu->arch.vmcb_pa);

        // An injected event was delivered (or is in EXITINTINFO).
        c->event_inj = 0U;
        action = handle_exit(cpu);
        if (action == HV_RESET) {
            // As at power-on: the image is loaded again and restarts.
            vm->resets++;
            vm_print(vm, "reset");
            vm_load(vm);
            hv_arch_vcpu_init(vcpu);
        } else if (action == HV_STOP) {
            // Only this VM stops; the other CPUs go on.
            lapic_timer_stop();
            vm_print(vm, "stopped");
            hv_halt_forever();
        } else {
            // Run the guest again.
        }
    }
}
