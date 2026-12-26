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
 * hypervisor/arch/arm64/vectors.S (the code of the processor architecture is
 * in hypervisor/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the places in hv_guest_regs_t and in the
 * frame of hv_guest_enter(), the kinds of exits and of faults and the
 * layout of the vector table are macros of <arch/arch.h> and
 * <arch/internal.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines have a type and a
 * size.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The EL2 exception vectors of the hypervisor on arm64 and the switch to
 * and from a guest, in assembly.
 *
 * hv_guest_enter(regs) saves the hypervisor's callee-saved registers on
 * its stack and the stack pointer in regs->host_sp, loads the guest's
 * registers from regs (hv_guest_regs_t) and returns to the guest (eret).
 * TPIDR_EL2 points to the same regs (hv_arch_cpu_enable()).
 *
 * An exception from the guest (lower EL) saves the guest's x0-x30,
 * ELR_EL2 and SPSR_EL2 in regs, restores the hypervisor's registers and
 * returns from hv_guest_enter() with the kind of exit (HV_EXIT_*). The
 * hypervisor itself runs with all exceptions masked; an exception at EL2
 * is a fault, reported by hv_el2_exception().
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code. The entries of the table are
 * made by the assembler macros guest_exit and el2_fault, each documented
 * as one routine.
 */

/**
 * @file
 * Exception vectors of the hypervisor on arm64.
 */

#include <arch/arch.h>
#include <arch/internal.h>

#ifndef __DOXYGEN__
    .text
#endif

/**
 * @funcname hv_guest_enter
 *
 * @description
 * Runs the guest of a vCPU until its next exit: stores the registers of
 * the hypervisor that a function must preserve (x19 to x30) on its stack
 * and the stack pointer in @p regs, loads ELR_EL2, SPSR_EL2 and x0 to x30
 * of the guest from @p regs, and returns to the guest with eret. An
 * exception from the guest returns from it, through @p guest_exit_entry()
 * and @p guest_exit_common(), with the kind of the exit.
 *
 * @params
 * @table
 * @row{regs, hv_guest_regs_t *, [in,out] The registers of the guest, which
 *   TPIDR_EL2 points to too (in x0)}
 * @endtable
 *
 * @return The kind of the exit, @p{HV_EXIT_SYNC} to @p{HV_EXIT_AARCH32}
 * (@p guest_exit_common()).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VECTORS_HV_GUEST_ENTER_01}: @p hv_guest_enter() shall store
 *   x19 to x30 of the hypervisor on its stack and the stack pointer in
 *   @p regs, and run the guest at ELR_EL2 with SPSR_EL2 and x0 to x30 as
 *   @p regs holds them.
 *   @traced_from{SRQ_HV_CPU_005}
 *   @traces_to{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 *
 * @llr
 * - @llrid{LLRQ_VECTORS_HV_GUEST_ENTER_01}: @p hv_guest_enter() shall
 *   subtract @p{HV_HOST_FRAME_SIZE} from sp and store x29 and x30 at sp and
 *   each pair x19 and x20 to x27 and x28 at k times @p{HV_HOST_PAIR_SIZE}
 *   of sp, k from 1 to 5, store sp at @p{HV_GUEST_HOST_SP} of @p regs,
 *   load ELR_EL2 and SPSR_EL2 from @p{HV_GUEST_ELR}, each pair xn and xn+1,
 *   n even from 2 to 28, from n times @p{HV_GUEST_REG_SIZE}, x30 from
 *   @p{HV_GUEST_X30} and x0 and x1 from the start of @p regs, and execute
 *   eret.
 *   @traced_from{HLRQ_VECTORS_HV_GUEST_ENTER_01}
 *
 * @design
 * 1. Store the registers of the hypervisor on its stack:
 *    @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 *    1. Subtract @p{HV_HOST_FRAME_SIZE} from @p sp and store @p x29 and
 *       @p x30 at @p sp (pre-indexed @p{stp}).
 *    2. Store each pair @p x19 and @p x20 to @p x27 and @p x28 at k times
 *       @p{HV_HOST_PAIR_SIZE} of @p{sp}, k from 1 to 5.
 * 2. Set @p x1 to @p{sp}. @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 * 3. Store @p x1 at @p{HV_GUEST_HOST_SP} of @p regs (@p{x0}).
 *    @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 * 4. Load @p x1 and @p x2 from @p{HV_GUEST_ELR} of @p{regs}.
 *    @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 * 5. Write @p x1 to @p{elr_el2}. @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 * 6. Write @p x2 to @p{spsr_el2}. @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 * 7. Load each pair @p xn and @p{xn+1}, n even from 2 to 28, from n times
 *    @p{HV_GUEST_REG_SIZE} of @p{regs}.
 *    @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 * 8. Load @p x30 from @p{HV_GUEST_X30} of @p{regs}.
 *    @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 * 9. Load @p x0 and @p x1 from the start of @p regs, last, as @p x0
 *    points to it. @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 * 10. Execute @p{eret}. @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 * 11. Execute @p dsb nsh and @p isb, never reached: no speculation past
 *     @p{eret}. @llrref{LLRQ_VECTORS_HV_GUEST_ENTER_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
uint64_t hv_guest_enter(hv_guest_regs_t *regs);
#else
    .globl hv_guest_enter
    .type hv_guest_enter, %function
hv_guest_enter:
    stp x29, x30, [sp, #-HV_HOST_FRAME_SIZE]!
    stp x19, x20, [sp, #(1 * HV_HOST_PAIR_SIZE)]
    stp x21, x22, [sp, #(2 * HV_HOST_PAIR_SIZE)]
    stp x23, x24, [sp, #(3 * HV_HOST_PAIR_SIZE)]
    stp x25, x26, [sp, #(4 * HV_HOST_PAIR_SIZE)]
    stp x27, x28, [sp, #(5 * HV_HOST_PAIR_SIZE)]
    mov x1, sp
    str x1, [x0, #HV_GUEST_HOST_SP]

    ldp x1, x2, [x0, #HV_GUEST_ELR]
    msr elr_el2, x1
    msr spsr_el2, x2
    ldp x2, x3, [x0, #(2 * HV_GUEST_REG_SIZE)]
    ldp x4, x5, [x0, #(4 * HV_GUEST_REG_SIZE)]
    ldp x6, x7, [x0, #(6 * HV_GUEST_REG_SIZE)]
    ldp x8, x9, [x0, #(8 * HV_GUEST_REG_SIZE)]
    ldp x10, x11, [x0, #(10 * HV_GUEST_REG_SIZE)]
    ldp x12, x13, [x0, #(12 * HV_GUEST_REG_SIZE)]
    ldp x14, x15, [x0, #(14 * HV_GUEST_REG_SIZE)]
    ldp x16, x17, [x0, #(16 * HV_GUEST_REG_SIZE)]
    ldp x18, x19, [x0, #(18 * HV_GUEST_REG_SIZE)]
    ldp x20, x21, [x0, #(20 * HV_GUEST_REG_SIZE)]
    ldp x22, x23, [x0, #(22 * HV_GUEST_REG_SIZE)]
    ldp x24, x25, [x0, #(24 * HV_GUEST_REG_SIZE)]
    ldp x26, x27, [x0, #(26 * HV_GUEST_REG_SIZE)]
    ldp x28, x29, [x0, #(28 * HV_GUEST_REG_SIZE)]
    ldr x30, [x0, #HV_GUEST_X30]
    ldp x0, x1, [x0]
    eret
    dsb nsh
    isb
    .size hv_guest_enter, . - hv_guest_enter
#endif

/**
 * @funcname guest_exit_entry
 *
 * @description
 * The entries of the exceptions from the guest, made by the assembler macro
 * guest_exit: with the kinds @p{HV_EXIT_SYNC}, @p{HV_EXIT_IRQ},
 * @p{HV_EXIT_FIQ} and @p{HV_EXIT_SERROR} for the guest in AArch64 and
 * @p{HV_EXIT_AARCH32} for the guest in AArch32. x0 to x30 are the guest's;
 * the stack pointer is the one that @p hv_guest_enter() stored (the guest
 * doesn't use SP_EL2). An entry stores x0 to x30 of the guest in the
 * registers that TPIDR_EL2 points to (x0 and x1 through the stack, as x0
 * is needed for the address) and goes on at @p guest_exit_common() with
 * its kind.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VECTORS_GUEST_EXIT_ENTRY_01}: When an exception from the
 *   guest is taken, an entry of @p guest_exit_entry() shall store x0 to x30
 *   of the guest in the hv_guest_regs_t that TPIDR_EL2 points to and go on
 *   at @p guest_exit_common() with its kind.
 *   @traced_from{SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 *
 * @llr
 * - @llrid{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}: An entry of
 *   @p guest_exit_entry() shall push x0 and x1, set x0 to TPIDR_EL2, store
 *   each pair xn and xn+1, n even from 2 to 28, at n times
 *   @p{HV_GUEST_REG_SIZE} of x0 and x30 at @p{HV_GUEST_X30}, pop the pushed
 *   x0 and x1 into x2 and x3 and store them at the start of x0, set x1 to
 *   its kind and branch to @p guest_exit_common().
 *   @traced_from{HLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 *
 * @design
 * 1. Push @p x0 and @p x1 (pre-indexed @p{stp}).
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 * 2. Read @p tpidr_el2 into @p{x0}, the registers of the guest.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 * 3. Store each pair @p xn and @p{xn+1}, n even from 2 to 28, at n times
 *    @p{HV_GUEST_REG_SIZE} of @p{x0}.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 * 4. Store @p x30 at @p{HV_GUEST_X30} of @p{x0}.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 * 5. Pop the pushed @p x0 and @p x1 into @p x2 and @p x3 (post-indexed
 *    @p{ldp}). @llrref{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 * 6. Store @p x2 and @p x3 at the start of @p{x0}.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 * 7. Set @p x1 to the kind of the entry.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 * 8. Branch to @p guest_exit_common().
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_ENTRY_01}
 *
 * @calls
 * - guest_exit_common()
 */
#ifdef __DOXYGEN__
static void guest_exit_entry(void);
#else
/* An exit from the guest: saves its registers, then guest_exit_common. */
.macro guest_exit kind
    stp x0, x1, [sp, #-(2 * HV_GUEST_REG_SIZE)]!
    mrs x0, tpidr_el2
    stp x2, x3, [x0, #(2 * HV_GUEST_REG_SIZE)]
    stp x4, x5, [x0, #(4 * HV_GUEST_REG_SIZE)]
    stp x6, x7, [x0, #(6 * HV_GUEST_REG_SIZE)]
    stp x8, x9, [x0, #(8 * HV_GUEST_REG_SIZE)]
    stp x10, x11, [x0, #(10 * HV_GUEST_REG_SIZE)]
    stp x12, x13, [x0, #(12 * HV_GUEST_REG_SIZE)]
    stp x14, x15, [x0, #(14 * HV_GUEST_REG_SIZE)]
    stp x16, x17, [x0, #(16 * HV_GUEST_REG_SIZE)]
    stp x18, x19, [x0, #(18 * HV_GUEST_REG_SIZE)]
    stp x20, x21, [x0, #(20 * HV_GUEST_REG_SIZE)]
    stp x22, x23, [x0, #(22 * HV_GUEST_REG_SIZE)]
    stp x24, x25, [x0, #(24 * HV_GUEST_REG_SIZE)]
    stp x26, x27, [x0, #(26 * HV_GUEST_REG_SIZE)]
    stp x28, x29, [x0, #(28 * HV_GUEST_REG_SIZE)]
    str x30, [x0, #HV_GUEST_X30]
    ldp x2, x3, [sp], #(2 * HV_GUEST_REG_SIZE)
    stp x2, x3, [x0]
    mov x1, #\kind
    b guest_exit_common
.endm
#endif

/**
 * @funcname guest_exit_common
 *
 * @description
 * The part of an exit from the guest that all its kinds share, with the
 * registers of the guest in x0 and the kind in x1: stores ELR_EL2 and
 * SPSR_EL2 of the guest, takes back the stack pointer of the hypervisor
 * and the registers that @p hv_guest_enter() stored on its stack, and
 * returns from @p hv_guest_enter() with the kind.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VECTORS_GUEST_EXIT_COMMON_01}: When an entry of
 *   @p guest_exit_entry() goes on at it, @p guest_exit_common() shall store
 *   ELR_EL2 and SPSR_EL2 of the guest in its hv_guest_regs_t and make
 *   @p hv_guest_enter() return the kind of the exit, with the stack pointer
 *   and x19 to x30 of the hypervisor as they were at its call.
 *   @traced_from{SRQ_HV_CPU_010}
 *   @traces_to{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 *
 * @llr
 * - @llrid{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}: @p guest_exit_common() shall
 *   store ELR_EL2 and SPSR_EL2 at @p{HV_GUEST_ELR} of x0, set sp to the
 *   value at @p{HV_GUEST_HOST_SP} of x0, load each pair x19 and x20 to x27
 *   and x28 from k times @p{HV_HOST_PAIR_SIZE} of sp, k from 1 to 5, load
 *   x29 and x30 from sp and add @p{HV_HOST_FRAME_SIZE} to sp, set x0 to x1
 *   and return.
 *   @traced_from{HLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 *
 * @design
 * 1. Read @p elr_el2 into @p{x2}. @llrref{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 * 2. Read @p spsr_el2 into @p{x3}.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 * 3. Store @p x2 and @p x3 at @p{HV_GUEST_ELR} of @p{x0}.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 * 4. Load @p x2 from @p{HV_GUEST_HOST_SP} of @p{x0}.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 * 5. Set @p sp to @p{x2}. @llrref{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 * 6. Load each pair @p x19 and @p x20 to @p x27 and @p x28 from k times
 *    @p{HV_HOST_PAIR_SIZE} of @p{sp}, k from 1 to 5.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 * 7. Load @p x29 and @p x30 from @p sp and add @p{HV_HOST_FRAME_SIZE} to
 *    @p sp (post-indexed @p{ldp}).
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 * 8. Set @p x0 to @p{x1}, the kind of the exit.
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 * 9. Return (from @p hv_guest_enter()).
 *    @llrref{LLRQ_VECTORS_GUEST_EXIT_COMMON_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
static void guest_exit_common(void);
#else
    .type guest_exit_common, %function
guest_exit_common:
    mrs x2, elr_el2
    mrs x3, spsr_el2
    stp x2, x3, [x0, #HV_GUEST_ELR]
    ldr x2, [x0, #HV_GUEST_HOST_SP]
    mov sp, x2
    ldp x19, x20, [sp, #(1 * HV_HOST_PAIR_SIZE)]
    ldp x21, x22, [sp, #(2 * HV_HOST_PAIR_SIZE)]
    ldp x23, x24, [sp, #(3 * HV_HOST_PAIR_SIZE)]
    ldp x25, x26, [sp, #(4 * HV_HOST_PAIR_SIZE)]
    ldp x27, x28, [sp, #(5 * HV_HOST_PAIR_SIZE)]
    ldp x29, x30, [sp], #HV_HOST_FRAME_SIZE
    mov x0, x1
    ret
    .size guest_exit_common, . - guest_exit_common
#endif

/**
 * @funcname el2_fault_entry
 *
 * @description
 * The entries of the exceptions taken at EL2, faults of the hypervisor,
 * made by the assembler macro el2_fault: with the kinds @p{HV_EL2_SYNC},
 * @p{HV_EL2_IRQ}, @p{HV_EL2_FIQ} and @p{HV_EL2_SERROR}. An entry branches
 * to hv_el2_exception() with its kind, which reports the fault and halts
 * the CPU.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VECTORS_EL2_FAULT_ENTRY_01}: When an exception is taken at
 *   EL2, an entry of @p el2_fault_entry() shall go on at
 *   hv_el2_exception() with its kind.
 *   @traced_from{SRQ_HV_INT_012, SRQ_HV_ERR_003}
 *   @traces_to{LLRQ_VECTORS_EL2_FAULT_ENTRY_01}
 *
 * @llr
 * - @llrid{LLRQ_VECTORS_EL2_FAULT_ENTRY_01}: An entry of
 *   @p el2_fault_entry() shall set x0 to its kind and branch to
 *   hv_el2_exception().
 *   @traced_from{HLRQ_VECTORS_EL2_FAULT_ENTRY_01}
 *
 * @design
 * 1. Set @p x0 to the kind of the entry.
 *    @llrref{LLRQ_VECTORS_EL2_FAULT_ENTRY_01}
 * 2. Branch to hv_el2_exception(). @llrref{LLRQ_VECTORS_EL2_FAULT_ENTRY_01}
 *
 * @calls
 * - hv_el2_exception()
 */
#ifdef __DOXYGEN__
static void el2_fault_entry(void);
#else
/* A fault of the hypervisor: hv_el2_exception(kind). */
.macro el2_fault kind
    mov x0, #\kind
    b hv_el2_exception
.endm
#endif

/**
 * @funcname hv_el2_vectors
 *
 * @description
 * The vector table of EL2, aligned to @p{HV_VECTORS_ALIGN} bytes: sixteen
 * entries of @p{HV_VECTOR_ENTRY_SIZE} bytes (synchronous, IRQ, FIQ and
 * SError, for the current EL with SP_EL0, the current EL with SP_EL2, a
 * lower EL in AArch64 and a lower EL in AArch32). An exception at EL2 is a
 * fault (@p el2_fault_entry()); an exception from the guest is an exit
 * (@p guest_exit_entry()), with the kind @p{HV_EXIT_AARCH32} for any
 * exception from AArch32, which isn't supported.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VECTORS_HV_EL2_VECTORS_01}: When an exception is taken to
 *   EL2, @p hv_el2_vectors() shall go on at the entry of its kind: a fault
 *   of the hypervisor (synchronous, IRQ, FIQ or SError) for an exception at
 *   EL2, an exit with the kind synchronous, IRQ, FIQ or SError for an
 *   exception from the guest in AArch64, and an exit with the kind AArch32
 *   for any exception from the guest in AArch32.
 *   @traced_from{SRQ_HV_CPU_010, SRQ_HV_INT_012}
 *   @traces_to{LLRQ_VECTORS_HV_EL2_VECTORS_01}
 *
 * @llr
 * - @llrid{LLRQ_VECTORS_HV_EL2_VECTORS_01}: The entries 0 to 15 of
 *   @p hv_el2_vectors(), each aligned to @p{HV_VECTOR_ENTRY_SIZE}, shall be
 *   el2_fault with @p{HV_EL2_SYNC}, @p{HV_EL2_IRQ}, @p{HV_EL2_FIQ} and
 *   @p{HV_EL2_SERROR} (entries 0 to 3, and again 4 to 7), guest_exit with
 *   @p{HV_EXIT_SYNC}, @p{HV_EXIT_IRQ}, @p{HV_EXIT_FIQ} and
 *   @p{HV_EXIT_SERROR} (8 to 11), and guest_exit with @p{HV_EXIT_AARCH32}
 *   (12 to 15).
 *   @traced_from{HLRQ_VECTORS_HV_EL2_VECTORS_01}
 *
 * @design
 * 1. Align the table to @p{HV_VECTORS_ALIGN}.
 *    @llrref{LLRQ_VECTORS_HV_EL2_VECTORS_01}
 * 2. The current EL with SP_EL0 (never used): four entries of
 *    @p el2_fault_entry(), with the kinds @p{HV_EL2_SYNC}, @p{HV_EL2_IRQ},
 *    @p{HV_EL2_FIQ} and @p{HV_EL2_SERROR}.
 *    @llrref{LLRQ_VECTORS_HV_EL2_VECTORS_01}
 * 3. The current EL with SP_EL2 (faults of the hypervisor): the same four
 *    entries. @llrref{LLRQ_VECTORS_HV_EL2_VECTORS_01}
 * 4. A lower EL in AArch64 (the guest): four entries of
 *    @p guest_exit_entry(), with the kinds @p{HV_EXIT_SYNC},
 *    @p{HV_EXIT_IRQ}, @p{HV_EXIT_FIQ} and @p{HV_EXIT_SERROR}.
 *    @llrref{LLRQ_VECTORS_HV_EL2_VECTORS_01}
 * 5. A lower EL in AArch32 (not supported, the VM is stopped): four
 *    entries of @p guest_exit_entry() with the kind @p{HV_EXIT_AARCH32}.
 *    @llrref{LLRQ_VECTORS_HV_EL2_VECTORS_01}
 *
 * @calls
 * - el2_fault_entry()
 * - guest_exit_entry()
 */
#ifdef __DOXYGEN__
void hv_el2_vectors(void);
#else
    .balign HV_VECTORS_ALIGN
    .globl hv_el2_vectors
    .type hv_el2_vectors, %function
hv_el2_vectors:
    /* The current EL with SP_EL0 (never used). */
    .balign HV_VECTOR_ENTRY_SIZE
    el2_fault HV_EL2_SYNC
    .balign HV_VECTOR_ENTRY_SIZE
    el2_fault HV_EL2_IRQ
    .balign HV_VECTOR_ENTRY_SIZE
    el2_fault HV_EL2_FIQ
    .balign HV_VECTOR_ENTRY_SIZE
    el2_fault HV_EL2_SERROR
    /* The current EL with SP_EL2: faults of the hypervisor. */
    .balign HV_VECTOR_ENTRY_SIZE
    el2_fault HV_EL2_SYNC
    .balign HV_VECTOR_ENTRY_SIZE
    el2_fault HV_EL2_IRQ
    .balign HV_VECTOR_ENTRY_SIZE
    el2_fault HV_EL2_FIQ
    .balign HV_VECTOR_ENTRY_SIZE
    el2_fault HV_EL2_SERROR
    /* A lower EL in AArch64: the guest. */
    .balign HV_VECTOR_ENTRY_SIZE
    guest_exit HV_EXIT_SYNC
    .balign HV_VECTOR_ENTRY_SIZE
    guest_exit HV_EXIT_IRQ
    .balign HV_VECTOR_ENTRY_SIZE
    guest_exit HV_EXIT_FIQ
    .balign HV_VECTOR_ENTRY_SIZE
    guest_exit HV_EXIT_SERROR
    /* A lower EL in AArch32: not supported (the VM is stopped). */
    .balign HV_VECTOR_ENTRY_SIZE
    guest_exit HV_EXIT_AARCH32
    .balign HV_VECTOR_ENTRY_SIZE
    guest_exit HV_EXIT_AARCH32
    .balign HV_VECTOR_ENTRY_SIZE
    guest_exit HV_EXIT_AARCH32
    .balign HV_VECTOR_ENTRY_SIZE
    guest_exit HV_EXIT_AARCH32
    .balign HV_VECTOR_ENTRY_SIZE
    .size hv_el2_vectors, . - hv_el2_vectors
#endif
