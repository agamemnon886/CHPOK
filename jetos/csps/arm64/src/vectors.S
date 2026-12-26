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
 * Modified by Kirill Brazhnikov, 2026-11-05: debug exceptions are masked
 * while the return state is loaded (the GDB server).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/vectors.S (the CPU support packages are in kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the constants are macros of
 * arch/interrupt_frame.h, interrupt.h and <cpu/sysreg.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines have a type and a
 * size.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The exception vectors of the kernel on arm64 (VBAR_EL1), in assembly.
 * Every handled exception saves an interrupt frame (arch/interrupt_frame.h)
 * on the current stack (SP_EL1), calls a C handler with its address and
 * restores it; an unexpected one calls ja_exception_unexpected(), which
 * doesn't return. Exceptions from EL0 are taken on the kernel stack that
 * ja_arm64_user_jump() set.
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code. The entries are made by the
 * assembler macros HANDLER and UNEXPECTED, each documented as one routine.
 */

/**
 * @file
 * Exception vectors of the kernel on arm64.
 */

#include <cpu/sysreg.h>
#include <arch/interrupt_frame.h>
#include "interrupt.h"

#ifndef __DOXYGEN__
/* Saves an interrupt frame on the stack (see the entries below). */
.macro SAVE_FRAME
    sub sp, sp, #JA_FRAME_SIZE
    stp x0, x1, [sp, #(0 * JA_FRAME_REG_SIZE)]
    stp x2, x3, [sp, #(2 * JA_FRAME_REG_SIZE)]
    stp x4, x5, [sp, #(4 * JA_FRAME_REG_SIZE)]
    stp x6, x7, [sp, #(6 * JA_FRAME_REG_SIZE)]
    stp x8, x9, [sp, #(8 * JA_FRAME_REG_SIZE)]
    stp x10, x11, [sp, #(10 * JA_FRAME_REG_SIZE)]
    stp x12, x13, [sp, #(12 * JA_FRAME_REG_SIZE)]
    stp x14, x15, [sp, #(14 * JA_FRAME_REG_SIZE)]
    stp x16, x17, [sp, #(16 * JA_FRAME_REG_SIZE)]
    stp x18, x19, [sp, #(18 * JA_FRAME_REG_SIZE)]
    stp x20, x21, [sp, #(20 * JA_FRAME_REG_SIZE)]
    stp x22, x23, [sp, #(22 * JA_FRAME_REG_SIZE)]
    stp x24, x25, [sp, #(24 * JA_FRAME_REG_SIZE)]
    stp x26, x27, [sp, #(26 * JA_FRAME_REG_SIZE)]
    stp x28, x29, [sp, #(28 * JA_FRAME_REG_SIZE)]
    mrs x21, sp_el0
    stp x30, x21, [sp, #JA_FRAME_X30]
    mrs x22, elr_el1
    mrs x23, spsr_el1
    stp x22, x23, [sp, #JA_FRAME_ELR]
    mov x29, #0
.endm

/* Restores the interrupt frame and returns (see the entries below). */
.macro RESTORE_FRAME_AND_RETURN
    msr daifset, #DAIFSET_D
    ldp x22, x23, [sp, #JA_FRAME_ELR]
    msr elr_el1, x22
    msr spsr_el1, x23
    ldp x30, x21, [sp, #JA_FRAME_X30]
    msr sp_el0, x21
    ldp x0, x1, [sp, #(0 * JA_FRAME_REG_SIZE)]
    ldp x2, x3, [sp, #(2 * JA_FRAME_REG_SIZE)]
    ldp x4, x5, [sp, #(4 * JA_FRAME_REG_SIZE)]
    ldp x6, x7, [sp, #(6 * JA_FRAME_REG_SIZE)]
    ldp x8, x9, [sp, #(8 * JA_FRAME_REG_SIZE)]
    ldp x10, x11, [sp, #(10 * JA_FRAME_REG_SIZE)]
    ldp x12, x13, [sp, #(12 * JA_FRAME_REG_SIZE)]
    ldp x14, x15, [sp, #(14 * JA_FRAME_REG_SIZE)]
    ldp x16, x17, [sp, #(16 * JA_FRAME_REG_SIZE)]
    ldp x18, x19, [sp, #(18 * JA_FRAME_REG_SIZE)]
    ldp x20, x21, [sp, #(20 * JA_FRAME_REG_SIZE)]
    ldp x22, x23, [sp, #(22 * JA_FRAME_REG_SIZE)]
    ldp x24, x25, [sp, #(24 * JA_FRAME_REG_SIZE)]
    ldp x26, x27, [sp, #(26 * JA_FRAME_REG_SIZE)]
    ldp x28, x29, [sp, #(28 * JA_FRAME_REG_SIZE)]
    add sp, sp, #JA_FRAME_SIZE
    eret
.endm

/* An entry of the vector table: a branch to the entry of its kind. */
.macro VENTRY target
    .balign JA_VECTOR_ENTRY_SIZE
    b \target
.endm

    .text
#endif

/**
 * @funcname ja_exception_vectors
 *
 * @description
 * The vector table of the kernel, aligned to @p{JA_VECTORS_ALIGN} bytes:
 * sixteen entries of @p{JA_VECTOR_ENTRY_SIZE} bytes (synchronous, IRQ, FIQ
 * and SError, for the current EL with SP_EL0, the current EL with SP_EL1,
 * a lower EL in AArch64 and a lower EL in AArch32), each a branch to the
 * entry of its kind: el1_sync, el1_irq, el0_sync and el0_irq
 * (@p handler_entry()) for the exceptions that the kernel handles,
 * el1_sp0, el1_fiq, el1_serror, el0_fiq, el0_serror and el0_aarch32
 * (@p unexpected_entry()) for the others.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VECTORS_JA_EXCEPTION_VECTORS_01}: When an exception is
 *   taken to EL1, @p ja_exception_vectors() shall go on at the entry of its
 *   kind: el1_sync and el1_irq for a synchronous exception and an IRQ in
 *   the kernel, el0_sync and el0_irq for a synchronous exception and an
 *   IRQ in user space in AArch64, el1_sp0 for any exception with SP_EL0,
 *   el1_fiq and el1_serror for an FIQ and an SError in the kernel, el0_fiq
 *   and el0_serror for an FIQ and an SError in user space, and el0_aarch32
 *   for any exception from user space in AArch32.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_INT_003, SRQ_JET_INT_004,
 *     SRQ_JET_SYS_002}
 *   @traces_to{LLRQ_VECTORS_JA_EXCEPTION_VECTORS_01}
 *
 * @llr
 * - @llrid{LLRQ_VECTORS_JA_EXCEPTION_VECTORS_01}: The entries 0 to 15 of
 *   @p ja_exception_vectors(), each @p{JA_VECTOR_ENTRY_SIZE} bytes, shall
 *   branch to el1_sp0 (entries 0 to 3), el1_sync, el1_irq, el1_fiq,
 *   el1_serror (4 to 7), el0_sync, el0_irq, el0_fiq, el0_serror (8 to 11)
 *   and el0_aarch32 (12 to 15).
 *   @traced_from{HLRQ_VECTORS_JA_EXCEPTION_VECTORS_01}
 *
 * @design
 * 1. Align the table to @p{JA_VECTORS_ALIGN}.
 *    @llrref{LLRQ_VECTORS_JA_EXCEPTION_VECTORS_01}
 * 2. The current EL with SP_EL0 (never used by the kernel): four entries
 *    that branch to el1_sp0. @llrref{LLRQ_VECTORS_JA_EXCEPTION_VECTORS_01}
 * 3. The current EL with SP_EL1 (the kernel): entries that branch to
 *    el1_sync, el1_irq, el1_fiq and el1_serror.
 *    @llrref{LLRQ_VECTORS_JA_EXCEPTION_VECTORS_01}
 * 4. A lower EL in AArch64 (user space): entries that branch to el0_sync,
 *    el0_irq, el0_fiq and el0_serror.
 *    @llrref{LLRQ_VECTORS_JA_EXCEPTION_VECTORS_01}
 * 5. A lower EL in AArch32 (not supported): four entries that branch to
 *    el0_aarch32. @llrref{LLRQ_VECTORS_JA_EXCEPTION_VECTORS_01}
 *
 * @calls
 * - handler_entry()
 * - unexpected_entry()
 */
#ifdef __DOXYGEN__
void ja_exception_vectors(void);
#else
    .balign JA_VECTORS_ALIGN
    .globl ja_exception_vectors
    .type ja_exception_vectors, %function
ja_exception_vectors:
    VENTRY el1_sp0
    VENTRY el1_sp0
    VENTRY el1_sp0
    VENTRY el1_sp0
    VENTRY el1_sync
    VENTRY el1_irq
    VENTRY el1_fiq
    VENTRY el1_serror
    VENTRY el0_sync
    VENTRY el0_irq
    VENTRY el0_fiq
    VENTRY el0_serror
    VENTRY el0_aarch32
    VENTRY el0_aarch32
    VENTRY el0_aarch32
    VENTRY el0_aarch32
    .size ja_exception_vectors, . - ja_exception_vectors
#endif

/**
 * @funcname handler_entry
 *
 * @description
 * The entries of the exceptions that the kernel handles, made by the
 * assembler macro HANDLER: el1_sync and el1_irq (a synchronous exception
 * and an IRQ in the kernel), el0_sync and el0_irq (in user space), which
 * call ja_exception_sync_kernel(), ja_exception_irq_kernel(),
 * ja_exception_sync_user() and ja_exception_irq_user(). An entry saves an
 * interrupt frame on the stack (SAVE_FRAME: x0 to x30, SP_EL0, ELR_EL1
 * and SPSR_EL1, then x29 0 to end the frame chain), calls its handler with
 * the address of the frame, and restores the frame and returns from the
 * exception (RESTORE_FRAME_AND_RETURN). The kernel runs with debug
 * exceptions unmasked (the GDB server); they are masked before ELR_EL1 and
 * SPSR_EL1 are loaded, which an exception before eret would destroy.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VECTORS_HANDLER_ENTRY_01}: When it is entered, an entry of
 *   @p handler_entry() shall call its handler with the address of an
 *   interrupt frame that holds x0 to x30, SP_EL0, ELR_EL1 and SPSR_EL1 of
 *   the code that the exception interrupted, and then return from the
 *   exception with these registers as the handler left them in the frame
 *   and debug exceptions masked until the return.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_INT_003, SRQ_JET_INT_004,
 *     SRQ_JET_SYS_002, SRQ_JET_THR_023}
 *   @traces_to{LLRQ_VECTORS_HANDLER_ENTRY_01}
 *
 * @llr
 * - @llrid{LLRQ_VECTORS_HANDLER_ENTRY_01}: An entry of
 *   @p handler_entry() shall subtract @p{JA_FRAME_SIZE} from sp, store the
 *   pairs xn and xn+1, n even from 0 to 28, at n times
 *   @p{JA_FRAME_REG_SIZE} of sp, x30 and SP_EL0 at @p{JA_FRAME_X30}, and
 *   ELR_EL1 and SPSR_EL1 at @p{JA_FRAME_ELR}, set x29 to 0, call its
 *   handler once with x0 set to sp, mask debug exceptions with
 *   @p{msr daifset, #DAIFSET_D}, load ELR_EL1, SPSR_EL1, x30 and SP_EL0 and
 *   the pairs of x0 to x29 from the same places, add @p{JA_FRAME_SIZE} to
 *   sp and execute eret.
 *   @traced_from{HLRQ_VECTORS_HANDLER_ENTRY_01}
 *
 * @design
 * 1. Save the interrupt frame (SAVE_FRAME):
 *    @llrref{LLRQ_VECTORS_HANDLER_ENTRY_01}
 *    1. Subtract @p{JA_FRAME_SIZE} from @p{sp}.
 *    2. Store each pair @p xn and @p{xn+1}, n even from 0 to 28, at n
 *       times @p{JA_FRAME_REG_SIZE} of @p{sp}.
 *    3. Read @p sp_el0 into @p{x21}.
 *    4. Store @p x30 and @p x21 at @p{JA_FRAME_X30} of @p{sp}.
 *    5. Read @p elr_el1 into @p{x22}.
 *    6. Read @p spsr_el1 into @p{x23}.
 *    7. Store @p x22 and @p x23 at @p{JA_FRAME_ELR} of @p{sp}.
 *    8. Set @p x29 to 0, which ends the frame chain for the handler.
 * 2. Set @p x0 to @p{sp}. @llrref{LLRQ_VECTORS_HANDLER_ENTRY_01}
 * 3. Call the handler of the entry. @llrref{LLRQ_VECTORS_HANDLER_ENTRY_01}
 * 4. Restore the interrupt frame and return (RESTORE_FRAME_AND_RETURN):
 *    @llrref{LLRQ_VECTORS_HANDLER_ENTRY_01}
 *    1. Mask debug exceptions: @p{msr daifset, #DAIFSET_D}.
 *    2. Load @p x22 and @p x23 from @p{JA_FRAME_ELR} of @p{sp}.
 *    3. Write @p x22 to @p{elr_el1}.
 *    4. Write @p x23 to @p{spsr_el1}.
 *    5. Load @p x30 and @p x21 from @p{JA_FRAME_X30} of @p{sp}.
 *    6. Write @p x21 to @p{sp_el0}.
 *    7. Load each pair @p xn and @p{xn+1}, n even from 0 to 28, from n
 *       times @p{JA_FRAME_REG_SIZE} of @p{sp}.
 *    8. Add @p{JA_FRAME_SIZE} to @p{sp}.
 *    9. Execute @p{eret}.
 *
 * @calls
 * - ja_exception_sync_kernel()
 * - ja_exception_irq_kernel()
 * - ja_exception_sync_user()
 * - ja_exception_irq_user()
 */
#ifdef __DOXYGEN__
static void handler_entry(void);
#else
/* A handled exception: calls 'handler(frame)', then returns. */
.macro HANDLER name, handler
    .type \name, %function
\name:
    SAVE_FRAME
    mov x0, sp
    bl \handler
    RESTORE_FRAME_AND_RETURN
    .size \name, . - \name
.endm

HANDLER el1_sync, ja_exception_sync_kernel
HANDLER el1_irq, ja_exception_irq_kernel
HANDLER el0_sync, ja_exception_sync_user
HANDLER el0_irq, ja_exception_irq_user
#endif

/**
 * @funcname unexpected_entry
 *
 * @description
 * The entries of the exceptions that the kernel doesn't expect, made by
 * the assembler macro UNEXPECTED: el1_sp0, el1_fiq, el1_serror, el0_fiq,
 * el0_serror and el0_aarch32, with the kinds @p{JA_KIND_EL1_SP0},
 * @p{JA_KIND_EL1_FIQ}, @p{JA_KIND_EL1_SERR}, @p{JA_KIND_EL0_FIQ},
 * @p{JA_KIND_EL0_SERR} and @p{JA_KIND_EL0_A32}. An entry saves an
 * interrupt frame on the stack (SAVE_FRAME, as @p handler_entry() does)
 * and calls ja_exception_unexpected() with its address and the kind, which
 * reports the exception and stops the module; it never returns.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VECTORS_UNEXPECTED_ENTRY_01}: When it is entered, an entry
 *   of @p unexpected_entry() shall call ja_exception_unexpected() with the
 *   address of an interrupt frame that holds x0 to x30, SP_EL0, ELR_EL1
 *   and SPSR_EL1 of the code that the exception interrupted and with its
 *   kind, and never return.
 *   @traced_from{SRQ_JET_INT_004}
 *   @traces_to{LLRQ_VECTORS_UNEXPECTED_ENTRY_01}
 *
 * @llr
 * - @llrid{LLRQ_VECTORS_UNEXPECTED_ENTRY_01}: An entry of
 *   @p unexpected_entry() shall save the frame as @p handler_entry() does,
 *   set x0 to sp and x1 to its kind, call ja_exception_unexpected() once,
 *   and then branch to itself forever.
 *   @traced_from{HLRQ_VECTORS_UNEXPECTED_ENTRY_01}
 *
 * @design
 * 1. Save the interrupt frame (SAVE_FRAME, as in @p handler_entry()).
 *    @llrref{LLRQ_VECTORS_UNEXPECTED_ENTRY_01}
 * 2. Set @p x0 to @p{sp}. @llrref{LLRQ_VECTORS_UNEXPECTED_ENTRY_01}
 * 3. Set @p x1 to the kind of the entry.
 *    @llrref{LLRQ_VECTORS_UNEXPECTED_ENTRY_01}
 * 4. Call ja_exception_unexpected(). @llrref{LLRQ_VECTORS_UNEXPECTED_ENTRY_01}
 * 5. Branch to this instruction, forever.
 *    @llrref{LLRQ_VECTORS_UNEXPECTED_ENTRY_01}
 *
 * @calls
 * - ja_exception_unexpected()
 */
#ifdef __DOXYGEN__
static void unexpected_entry(void);
#else
/* An unexpected exception: calls ja_exception_unexpected(frame, kind). */
.macro UNEXPECTED name, kind
    .type \name, %function
\name:
    SAVE_FRAME
    mov x0, sp
    mov x1, #\kind
    bl ja_exception_unexpected
0:  b 0b
    .size \name, . - \name
.endm

UNEXPECTED el1_sp0, JA_KIND_EL1_SP0
UNEXPECTED el1_fiq, JA_KIND_EL1_FIQ
UNEXPECTED el1_serror, JA_KIND_EL1_SERR
UNEXPECTED el0_fiq, JA_KIND_EL0_FIQ
UNEXPECTED el0_serror, JA_KIND_EL0_SERR
UNEXPECTED el0_aarch32, JA_KIND_EL0_A32
#endif
