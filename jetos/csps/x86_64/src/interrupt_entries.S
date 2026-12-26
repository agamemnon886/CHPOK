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
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/interrupt_entries.S (the CPU support packages are in
 * kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the vectors and the layout of the stubs are
 * macros of interrupt.h, the exceptions with an error code of
 * <cpu/regs.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines have a type and a
 * size.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The entries of the interrupts and exceptions on x86_64, in assembly (AT&T
 * syntax). Every stub pushes an error code (if the processor doesn't) and
 * the vector, so that all interrupts share the layout of interrupt_frame
 * (arch/interrupt_frame.h).
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Entries of the interrupts on x86_64.
 */

#include "interrupt.h"
#include <cpu/regs.h>

#ifndef __DOXYGEN__
  .text
#endif

/**
 * @funcname interrupt_common
 *
 * @description
 * The part of the entry that every interrupt shares, entered from a stub
 * with the frame of the processor, the error code and the vector on the
 * stack: pushes the general registers, completing the interrupt frame,
 * calls ja_interrupt_handler() with its address, pops the registers (as the
 * handler left them in the frame), drops the vector and the error code and
 * returns from the interrupt.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}: When a stub enters
 *   it, @p interrupt_common() shall call ja_interrupt_handler() with the
 *   address of an interrupt frame that holds the general registers of the
 *   interrupted code, the vector, the error code and the frame of the
 *   processor, and then return from the interrupt with the registers and
 *   the frame of the processor as the handler left them in the frame.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_INT_003, SRQ_JET_INT_004,
 *     SRQ_JET_THR_023}
 *   @traces_to{LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}:
 *   @p interrupt_common() shall push rax, rbx, rcx, rdx, rsi, rdi, rbp and
 *   r8 to r15, in this order, set rdi to rsp, clear the direction flag,
 *   call ja_interrupt_handler() once, pop the registers in the reverse
 *   order, add @p{JA_STUB_WORDS_SIZE} to rsp and execute iretq.
 *   @traced_from{HLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}
 *
 * @design
 * 1. Push @p{rax}, @p{rbx}, @p{rcx}, @p{rdx}, @p{rsi}, @p{rdi}, @p rbp and
 *    @p r8 to @p r15, one after the other.
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}
 * 2. Set @p rdi to @p rsp, the address of the interrupt frame (the
 *    processor has aligned the stack to 16 before pushing its part).
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}
 * 3. Clear the direction flag (@p{cld}).
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}
 * 4. Call ja_interrupt_handler() with the argument @p{rdi}.
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}
 * 5. Pop @p r15 to @p{r8}, @p{rbp}, @p{rdi}, @p{rsi}, @p{rdx}, @p{rcx},
 *    @p rbx and @p{rax}, one after the other.
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}
 * 6. Add @p{JA_STUB_WORDS_SIZE} to @p{rsp}, which drops the vector and the
 *    error code. @llrref{LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}
 * 7. Execute @p{iretq}.
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01}
 *
 * @calls
 * - ja_interrupt_handler()
 */
#ifdef __DOXYGEN__
static void interrupt_common(void);
#else
  .type interrupt_common, @function
interrupt_common:
  pushq %rax
  pushq %rbx
  pushq %rcx
  pushq %rdx
  pushq %rsi
  pushq %rdi
  pushq %rbp
  pushq %r8
  pushq %r9
  pushq %r10
  pushq %r11
  pushq %r12
  pushq %r13
  pushq %r14
  pushq %r15
  movq %rsp, %rdi
  cld
  call ja_interrupt_handler
  popq %r15
  popq %r14
  popq %r13
  popq %r12
  popq %r11
  popq %r10
  popq %r9
  popq %r8
  popq %rbp
  popq %rdi
  popq %rsi
  popq %rdx
  popq %rcx
  popq %rbx
  popq %rax
  addq $JA_STUB_WORDS_SIZE, %rsp
  iretq
  .size interrupt_common, . - interrupt_common
#endif

/**
 * @funcname ja_interrupt_stub_vector
 *
 * @description
 * The stubs of the vectors 0 to 47 (@p{JA_INTERRUPT_VECTORS}), one for
 * each, named ja_interrupt_stub_ followed by the vector, each aligned to
 * @p{JA_STUB_ALIGN} bytes; the IDT points to them (ja_interrupt_stubs).
 * A stub pushes the error code 0 if the processor pushes none for its
 * vector, then the vector, and jumps to @p interrupt_common().
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_01}: If the
 *   processor pushes an error code for its vector, the stub of a vector
 *   shall go on at @p interrupt_common() with the vector after that error
 *   code on the stack.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_INT_004}
 *   @traces_to{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_01}
 * - @hlrid{HLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_02}: If the
 *   processor pushes no error code for its vector, the stub of a vector
 *   shall go on at @p interrupt_common() with the error code 0 and the
 *   vector on the stack.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_INT_003, SRQ_JET_INT_004}
 *   @traces_to{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_02}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_01}: If
 *   @p{X86_HAS_ERROR_CODE()} holds for its vector, the stub shall push the
 *   vector and jump to @p interrupt_common().
 *   @traced_from{HLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_01}
 * - @llrid{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_02}: If
 *   @p{X86_HAS_ERROR_CODE()} doesn't hold for its vector, the stub shall
 *   push 0 and then the vector and jump to @p interrupt_common().
 *   @traced_from{HLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_02}
 *
 * @design
 * 1. For each vector of @p{JA_INTERRUPT_VECTORS}, assemble a stub aligned
 *    to @p{JA_STUB_ALIGN}, which:
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_01},
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_02}
 *    1. If @p{X86_HAS_ERROR_CODE()} doesn't hold for the vector:
 *       @llrref{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_VECTOR_02}
 *       1. Pushes 0, the error code.
 *    2. Pushes the vector.
 *    3. Jumps to @p interrupt_common().
 *
 * @calls
 * - interrupt_common()
 */
#ifdef __DOXYGEN__
void ja_interrupt_stub_vector(void);
#else
.irp vector, JA_INTERRUPT_VECTORS
  .balign JA_STUB_ALIGN
  .type ja_interrupt_stub_\vector, @function
ja_interrupt_stub_\vector:
  .if X86_HAS_ERROR_CODE(\vector)
  .else
  pushq $0
  .endif
  pushq $\vector
  jmp interrupt_common
  .size ja_interrupt_stub_\vector, . - ja_interrupt_stub_\vector
.endr
#endif

/**
 * @funcname ja_interrupt_stub_syscall
 *
 * @description
 * The stub of the syscall gate (int $0x80, @p{EXCEPTION_SYSCALL}): pushes
 * the error code 0 and the vector and jumps to @p interrupt_common().
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_SYSCALL_01}:
 *   @p ja_interrupt_stub_syscall() shall go on at @p interrupt_common()
 *   with the error code 0 and the vector of the syscall gate, 0x80, on the
 *   stack.
 *   @traced_from{SRQ_JET_SYS_002}
 *   @traces_to{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_SYSCALL_01}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_SYSCALL_01}:
 *   @p ja_interrupt_stub_syscall() shall push 0 and then
 *   @p{EXCEPTION_SYSCALL} and jump to @p interrupt_common().
 *   @traced_from{HLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_SYSCALL_01}
 *
 * @design
 * 1. Push 0, the error code.
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_SYSCALL_01}
 * 2. Push @p{EXCEPTION_SYSCALL}.
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_SYSCALL_01}
 * 3. Jump to @p interrupt_common().
 *    @llrref{LLRQ_INTERRUPT_ENTRIES_JA_INTERRUPT_STUB_SYSCALL_01}
 *
 * @calls
 * - interrupt_common()
 */
#ifdef __DOXYGEN__
void ja_interrupt_stub_syscall(void);
#else
  .balign JA_STUB_ALIGN
  .globl ja_interrupt_stub_syscall
  .type ja_interrupt_stub_syscall, @function
ja_interrupt_stub_syscall:
  pushq $0
  pushq $EXCEPTION_SYSCALL
  jmp interrupt_common
  .size ja_interrupt_stub_syscall, . - ja_interrupt_stub_syscall

/* The addresses of the stubs, indexed by vector (the IDT, interrupt.c). */
  .section .rodata
  .balign JA_STUB_ADDR_SIZE
  .globl ja_interrupt_stubs
ja_interrupt_stubs:
.irp vector, JA_INTERRUPT_VECTORS
  .quad ja_interrupt_stub_\vector
.endr
#endif
