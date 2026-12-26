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
 * arch/x86_64/.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/svm_run.S (the code of the processor architecture is
 * in hypervisor/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: svm_vmrun() has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the places of the registers are macros of
 * <arch/svm.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines have a type and a
 * size; HV_GUEST_REG_SIZE is in <hv/hv.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The run of a guest on x86_64 (AMD SVM), in assembly (AT&T syntax).
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Run of a guest on x86_64.
 */

#include <arch/svm.h>
#include <hv/hv.h>

#ifndef __DOXYGEN__
.section .text
#endif

/**
 * @funcname svm_vmrun
 *
 * @description
 * Runs the guest until its next \#VMEXIT. VMRUN keeps RAX, RSP and RIP of
 * the guest in the VMCB; the other general-purpose registers are loaded
 * from and stored to @p regs here (hv_guest_regs_t). The guest's FS, GS,
 * TR, LDTR and system-call MSRs are loaded with VMLOAD and saved with
 * VMSAVE, so the VMCB always holds them; the hypervisor doesn't use them
 * itself.
 *
 * Interrupts: with V_INTR_MASKING, physical interrupts reach the host
 * while the guest runs only if the host's IF is set, and then cause an
 * INTR \#VMEXIT. So GIF is cleared, IF set, and the guest run; \#VMEXIT
 * leaves GIF clear, and STGI then lets the pending interrupt be taken by
 * the host's handler before IF is cleared again. The registers that the
 * caller expects to keep (rbx, rbp, r12 to r15) are saved on the stack.
 *
 * @params
 * @table
 * @row{regs, hv_guest_regs_t *, [in,out] The registers of the guest (in
 *   rdi)}
 * @row{vmcb_pa, uint64_t, [in] The physical address of the VMCB of the
 *   guest (in rsi)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SVM_RUN_SVM_VMRUN_01}: @p svm_vmrun() shall run the guest
 *   of the VMCB at @p vmcb_pa until its next \#VMEXIT, with the
 *   general-purpose registers other than RAX and RSP loaded from @p regs,
 *   and store them in @p regs at the \#VMEXIT, and load the guest's FS,
 *   GS, TR, LDTR and system-call MSRs from the VMCB and save them in it.
 *   @traced_from{SRQ_HV_CPU_005, SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * - @hlrid{HLRQ_SVM_RUN_SVM_VMRUN_02}: After the \#VMEXIT, @p svm_vmrun()
 *   shall return to its caller with GIF set, the interrupt flag clear and
 *   rbx, rbp, r12, r13, r14 and r15 as they were at the call, once a
 *   physical interrupt pending at the \#VMEXIT has been taken by the
 *   handler of the host.
 *   @traced_from{SRQ_HV_CPU_010, SRQ_HV_INT_005}
 *   @traces_to{LLRQ_SVM_RUN_SVM_VMRUN_01, LLRQ_SVM_RUN_SVM_VMRUN_02}
 *
 * @llr
 * - @llrid{LLRQ_SVM_RUN_SVM_VMRUN_01}: @p svm_vmrun() shall push rbx, rbp,
 *   r12, r13, r14, r15 and @p regs, set rax to @p vmcb_pa, load rbx, rcx,
 *   rdx, rsi, rbp, r8 to r15 and then rdi from the places @p{HV_GUEST_RBX}
 *   to @p{HV_GUEST_R15} of @p regs, execute clgi, sti, vmload, vmrun and
 *   vmsave with rax, push rdi, load rdi from @p{HV_GUEST_REG_SIZE} above
 *   the stack pointer (@p regs), store rbx, rcx, rdx, rsi, rbp and r8 to
 *   r15 at their places of @p regs, pop rax, store it at @p{HV_GUEST_RDI}
 *   of @p regs and add @p{HV_GUEST_REG_SIZE} to rsp.
 *   @traced_from{HLRQ_SVM_RUN_SVM_VMRUN_01, HLRQ_SVM_RUN_SVM_VMRUN_02}
 * - @llrid{LLRQ_SVM_RUN_SVM_VMRUN_02}: After that, @p svm_vmrun() shall
 *   execute stgi, nop and cli, pop r15, r14, r13, r12, rbp and rbx, and
 *   return.
 *   @traced_from{HLRQ_SVM_RUN_SVM_VMRUN_02}
 *
 * @design
 * 1. Push @p{rbx}, @p{rbp}, @p{r12}, @p{r13}, @p r14 and @p{r15}, which
 *    the caller keeps. @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 2. Push @p regs (@p{rdi}). @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 3. Set @p rax to @p vmcb_pa (@p{rsi}). @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 4. Load the registers of the guest from @p{regs}:
 *    @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 *    1. Load @p{rbx}, @p{rcx}, @p{rdx}, @p{rsi}, @p rbp and @p r8 to
 *       @p r15 from @p{HV_GUEST_RBX}, @p{HV_GUEST_RCX}, @p{HV_GUEST_RDX},
 *       @p{HV_GUEST_RSI}, @p{HV_GUEST_RBP} and @p{HV_GUEST_R8} to
 *       @p{HV_GUEST_R15} of @p{regs}, one after the other.
 *    2. Load @p rdi from @p{HV_GUEST_RDI} of @p{regs}.
 * 5. Clear GIF (@p{clgi}). @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 6. Set the interrupt flag (@p{sti}). @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 7. Execute @p vmload with @p{rax}. @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 8. Execute @p vmrun with @p rax, which runs the guest until its
 *    \#VMEXIT. @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 9. Execute @p vmsave with @p{rax}. @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 10. Push @p rdi of the guest. @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 11. Load @p rdi from @p{HV_GUEST_REG_SIZE} above @p{rsp}, the pushed
 *     @p{regs}. @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 12. Store the registers of the guest in @p{regs}:
 *     @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 *     1. Store @p{rbx}, @p{rcx}, @p{rdx}, @p{rsi}, @p rbp and @p r8 to
 *        @p r15 at their places of @p{regs}, one after the other.
 *     2. Pop @p{rax}, the rdi of the guest.
 *     3. Store @p rax at @p{HV_GUEST_RDI} of @p{regs}.
 * 13. Add @p{HV_GUEST_REG_SIZE} to @p{rsp}, which drops the pushed
 *     @p{regs}. @llrref{LLRQ_SVM_RUN_SVM_VMRUN_01}
 * 14. Set GIF (@p{stgi}), so that a pending interrupt is taken.
 *     @llrref{LLRQ_SVM_RUN_SVM_VMRUN_02}
 * 15. Execute @p{nop}. @llrref{LLRQ_SVM_RUN_SVM_VMRUN_02}
 * 16. Clear the interrupt flag (@p{cli}). @llrref{LLRQ_SVM_RUN_SVM_VMRUN_02}
 * 17. Pop @p{r15}, @p{r14}, @p{r13}, @p{r12}, @p rbp and @p{rbx}.
 *     @llrref{LLRQ_SVM_RUN_SVM_VMRUN_02}
 * 18. Return. @llrref{LLRQ_SVM_RUN_SVM_VMRUN_02}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void svm_vmrun(hv_guest_regs_t *regs, uint64_t vmcb_pa);
#else
.globl svm_vmrun
.type svm_vmrun, @function
svm_vmrun:
  pushq %rbx
  pushq %rbp
  pushq %r12
  pushq %r13
  pushq %r14
  pushq %r15
  pushq %rdi

  movq %rsi, %rax
  movq HV_GUEST_RBX(%rdi), %rbx
  movq HV_GUEST_RCX(%rdi), %rcx
  movq HV_GUEST_RDX(%rdi), %rdx
  movq HV_GUEST_RSI(%rdi), %rsi
  movq HV_GUEST_RBP(%rdi), %rbp
  movq HV_GUEST_R8(%rdi), %r8
  movq HV_GUEST_R9(%rdi), %r9
  movq HV_GUEST_R10(%rdi), %r10
  movq HV_GUEST_R11(%rdi), %r11
  movq HV_GUEST_R12(%rdi), %r12
  movq HV_GUEST_R13(%rdi), %r13
  movq HV_GUEST_R14(%rdi), %r14
  movq HV_GUEST_R15(%rdi), %r15
  movq HV_GUEST_RDI(%rdi), %rdi

  clgi
  sti
  vmload %rax
  vmrun %rax
  vmsave %rax

  pushq %rdi
  movq HV_GUEST_REG_SIZE(%rsp), %rdi
  movq %rbx, HV_GUEST_RBX(%rdi)
  movq %rcx, HV_GUEST_RCX(%rdi)
  movq %rdx, HV_GUEST_RDX(%rdi)
  movq %rsi, HV_GUEST_RSI(%rdi)
  movq %rbp, HV_GUEST_RBP(%rdi)
  movq %r8, HV_GUEST_R8(%rdi)
  movq %r9, HV_GUEST_R9(%rdi)
  movq %r10, HV_GUEST_R10(%rdi)
  movq %r11, HV_GUEST_R11(%rdi)
  movq %r12, HV_GUEST_R12(%rdi)
  movq %r13, HV_GUEST_R13(%rdi)
  movq %r14, HV_GUEST_R14(%rdi)
  movq %r15, HV_GUEST_R15(%rdi)
  popq %rax
  movq %rax, HV_GUEST_RDI(%rdi)
  addq $HV_GUEST_REG_SIZE, %rsp

  stgi
  nop
  cli

  popq %r15
  popq %r14
  popq %r13
  popq %r12
  popq %rbp
  popq %rbx
  ret
.size svm_vmrun, . - svm_vmrun
#endif
