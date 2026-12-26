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
 * hypervisor/arch/x86_64/isr.S (the code of the processor architecture is in
 * hypervisor/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the constants are macros of
 * <arch/internal.h> and <cpu/regs.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines have a type and a
 * size.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The entries of the interrupts and exceptions of the hypervisor on
 * x86_64, in assembly (AT&T syntax): one stub of ISR_STUB_SIZE bytes for
 * each vector, from hv_isr_stubs on (idt.c computes the addresses). Each
 * stub pushes a zero error code if the CPU didn't push one, then the
 * vector, and jumps to the common code, which saves the registers that C
 * functions may change and calls hv_interrupt() (hv_int_frame_t). The
 * hypervisor runs only in ring 0 and doesn't use the FPU or SSE, so nothing
 * else is saved.
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Entries of the interrupts of the hypervisor on x86_64.
 */

/* Shared with the kernel. */
#include <cpu/regs.h>
#include <arch/internal.h>

#ifndef __DOXYGEN__
.section .text
#endif

/**
 * @funcname hv_isr_stubs
 *
 * @description
 * The stubs of the vectors 0 to 255 (@p{IDT_ENTRIES}), one after the
 * other, each aligned to @p{ISR_STUB_SIZE} bytes, from hv_isr_stubs on. A
 * stub pushes the error code 0 if the CPU pushes none for its vector, then
 * the vector, and jumps to @p hv_isr_common().
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ISR_HV_ISR_STUBS_01}: If the CPU pushes an error code for
 *   its vector, the stub of a vector shall go on at @p hv_isr_common() with
 *   the vector after that error code on the stack.
 *   @traced_from{SRQ_HV_INT_011, SRQ_HV_INT_012}
 *   @traces_to{LLRQ_ISR_HV_ISR_STUBS_01}
 * - @hlrid{HLRQ_ISR_HV_ISR_STUBS_02}: If the CPU pushes no error code for
 *   its vector, the stub of a vector shall go on at @p hv_isr_common() with
 *   the error code 0 and the vector on the stack.
 *   @traced_from{SRQ_HV_INT_005, SRQ_HV_INT_011, SRQ_HV_INT_012}
 *   @traces_to{LLRQ_ISR_HV_ISR_STUBS_02}
 *
 * @llr
 * - @llrid{LLRQ_ISR_HV_ISR_STUBS_01}: If @p{X86_HAS_ERROR_CODE()} holds for
 *   its vector, the stub shall push the vector and jump to
 *   @p hv_isr_common().
 *   @traced_from{HLRQ_ISR_HV_ISR_STUBS_01}
 * - @llrid{LLRQ_ISR_HV_ISR_STUBS_02}: If @p{X86_HAS_ERROR_CODE()} doesn't
 *   hold for its vector, the stub shall push 0 and then the vector and jump
 *   to @p hv_isr_common().
 *   @traced_from{HLRQ_ISR_HV_ISR_STUBS_02}
 *
 * @design
 * 1. Align the stubs to @p{ISR_STUB_SIZE}.
 *    @llrref{LLRQ_ISR_HV_ISR_STUBS_01}, @llrref{LLRQ_ISR_HV_ISR_STUBS_02}
 * 2. For each vector from 0 to @p{IDT_ENTRIES} minus 1, assemble a stub
 *    aligned to @p{ISR_STUB_SIZE}, which:
 *    @llrref{LLRQ_ISR_HV_ISR_STUBS_01}, @llrref{LLRQ_ISR_HV_ISR_STUBS_02}
 *    1. If @p{X86_HAS_ERROR_CODE()} doesn't hold for the vector:
 *       @llrref{LLRQ_ISR_HV_ISR_STUBS_02}
 *       1. Pushes 0, the error code.
 *    2. Pushes the vector.
 *    3. Jumps to @p hv_isr_common().
 *
 * @calls
 * - hv_isr_common()
 */
#ifdef __DOXYGEN__
void hv_isr_stubs(void);
#else
  .align ISR_STUB_SIZE
.globl hv_isr_stubs
.type hv_isr_stubs, @function
hv_isr_stubs:
  .set vec, 0
  .rept IDT_ENTRIES
  .align ISR_STUB_SIZE
  .if X86_HAS_ERROR_CODE(vec)
  .else
  pushq $0
  .endif
  pushq $vec
  jmp hv_isr_common
  .set vec, vec + 1
  .endr
.size hv_isr_stubs, . - hv_isr_stubs
#endif

/**
 * @funcname hv_isr_common
 *
 * @description
 * The part of the entry that every interrupt shares, entered from a stub
 * with the frame of the CPU, the error code and the vector on the stack:
 * pushes the registers that C functions may change, completing the frame
 * (hv_int_frame_t), calls hv_interrupt() with its address, pops the
 * registers, drops the vector and the error code and returns from the
 * interrupt.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ISR_HV_ISR_COMMON_01}: When a stub enters it,
 *   @p hv_isr_common() shall call hv_interrupt() with the address of a
 *   frame that holds rax, rcx, rdx, rsi, rdi and r8 to r11 of the
 *   interrupted code, the vector, the error code and the frame of the CPU,
 *   and then return from the interrupt with these registers as they were.
 *   @traced_from{SRQ_HV_INT_005, SRQ_HV_INT_011, SRQ_HV_INT_012}
 *   @traces_to{LLRQ_ISR_HV_ISR_COMMON_01}
 *
 * @llr
 * - @llrid{LLRQ_ISR_HV_ISR_COMMON_01}: @p hv_isr_common() shall push rax,
 *   rcx, rdx, rsi, rdi and r8 to r11, in this order, clear the direction
 *   flag, set rdi to rsp, call hv_interrupt() once, pop the registers in
 *   the reverse order, add @p{HV_ISR_WORDS_SIZE} to rsp and execute iretq.
 *   @traced_from{HLRQ_ISR_HV_ISR_COMMON_01}
 *
 * @design
 * 1. Push @p{rax}, @p{rcx}, @p{rdx}, @p{rsi}, @p rdi and @p r8 to
 *    @p{r11}, one after the other. @llrref{LLRQ_ISR_HV_ISR_COMMON_01}
 * 2. Clear the direction flag (@p{cld}). @llrref{LLRQ_ISR_HV_ISR_COMMON_01}
 * 3. Set @p rdi to @p{rsp}, the address of the frame.
 *    @llrref{LLRQ_ISR_HV_ISR_COMMON_01}
 * 4. Call hv_interrupt() with the argument @p{rdi}.
 *    @llrref{LLRQ_ISR_HV_ISR_COMMON_01}
 * 5. Pop @p r11 to @p{r8}, @p{rdi}, @p{rsi}, @p{rdx}, @p rcx and @p{rax},
 *    one after the other. @llrref{LLRQ_ISR_HV_ISR_COMMON_01}
 * 6. Add @p{HV_ISR_WORDS_SIZE} to @p{rsp}, which drops the vector and the
 *    error code. @llrref{LLRQ_ISR_HV_ISR_COMMON_01}
 * 7. Execute @p{iretq}. @llrref{LLRQ_ISR_HV_ISR_COMMON_01}
 *
 * @calls
 * - hv_interrupt()
 */
#ifdef __DOXYGEN__
static void hv_isr_common(void);
#else
.type hv_isr_common, @function
hv_isr_common:
  pushq %rax
  pushq %rcx
  pushq %rdx
  pushq %rsi
  pushq %rdi
  pushq %r8
  pushq %r9
  pushq %r10
  pushq %r11
  cld
  movq %rsp, %rdi
  call hv_interrupt
  popq %r11
  popq %r10
  popq %r9
  popq %r8
  popq %rdi
  popq %rsi
  popq %rdx
  popq %rcx
  popq %rax
  addq $HV_ISR_WORDS_SIZE, %rsp
  iretq
.size hv_isr_common, . - hv_isr_common
#endif
