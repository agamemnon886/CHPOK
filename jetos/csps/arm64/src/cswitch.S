/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: adapted from
 * kernel/arch/x86/cswitch.S for arm64.
 *
 * Modified by Kirill Brazhnikov, 2026-11-05: ja_arm64_user_jump() masks
 * debug exceptions while it loads the return state (the GDB server).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the constants are macros of thread.h and
 * <cpu/sysreg.h>; CONTEXT_RESTORE is renamed context_restore; the SPSR of
 * user mode is written from SPSR_EL0T.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines have a type.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The context switch of the kernel threads on arm64, the start of a new
 * thread and the jump to user space, in assembly. The context of a thread
 * that isn't running (jet_context_t, thread.h) is on its kernel stack.
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Context switch of the kernel threads on arm64.
 */

#include <cpu/sysreg.h>
#include "thread.h"

#ifndef __DOXYGEN__
    .text
#endif

/**
 * @funcname context_restore
 *
 * @description
 * Restores the context of a kernel thread (jet_context_t) from the top of
 * the stack and goes on in the thread: loads x19 to x30 and the interrupt
 * mask DAIF, moves the stack pointer above the context and returns to the
 * address loaded into x30. @p ja_context_switch() and @p ja_context_jump()
 * jump to it with the stack pointer at the context of the thread to run.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_ARM64_CONTEXT_RESTORE_01}: When it is entered with
 *   the stack pointer at a context of a kernel thread, @p context_restore()
 *   shall give x19 to x30 and DAIF the values stored in it and go on at the
 *   address stored for x30, with the stack pointer above the context.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_CSWITCH_ARM64_CONTEXT_RESTORE_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_ARM64_CONTEXT_RESTORE_01}: @p context_restore()
 *   shall load the pairs x19 and x20, x21 and x22, x23 and x24, x25 and
 *   x26, x27 and x28, and x29 and x30 from the offsets @p{JA_CONTEXT_X19},
 *   @p{JA_CONTEXT_X21}, @p{JA_CONTEXT_X23}, @p{JA_CONTEXT_X25},
 *   @p{JA_CONTEXT_X27} and @p{JA_CONTEXT_FP} of the stack, load x9 from
 *   the offset @p{JA_CONTEXT_DAIF}, add @p{JA_CONTEXT_SIZE} to sp, write
 *   x9 to DAIF and return.
 *   @traced_from{HLRQ_CSWITCH_ARM64_CONTEXT_RESTORE_01}
 *
 * @design
 * 1. Load the registers of the context from the stack:
 *    @llrref{LLRQ_CSWITCH_ARM64_CONTEXT_RESTORE_01}
 *    1. Load @p x19 and @p x20 from the offset @p{JA_CONTEXT_X19} of
 *       @p{sp}.
 *    2. Load @p x21 and @p x22 from the offset @p{JA_CONTEXT_X21} of
 *       @p{sp}.
 *    3. Load @p x23 and @p x24 from the offset @p{JA_CONTEXT_X23} of
 *       @p{sp}.
 *    4. Load @p x25 and @p x26 from the offset @p{JA_CONTEXT_X25} of
 *       @p{sp}.
 *    5. Load @p x27 and @p x28 from the offset @p{JA_CONTEXT_X27} of
 *       @p{sp}.
 *    6. Load @p x29 and @p x30 from the offset @p{JA_CONTEXT_FP} of
 *       @p{sp}.
 *    7. Load @p x9 from the offset @p{JA_CONTEXT_DAIF} of @p{sp}.
 * 2. Add @p{JA_CONTEXT_SIZE} to @p{sp}.
 *    @llrref{LLRQ_CSWITCH_ARM64_CONTEXT_RESTORE_01}
 * 3. Write @p x9 to @p{daif}. @llrref{LLRQ_CSWITCH_ARM64_CONTEXT_RESTORE_01}
 * 4. Return. @llrref{LLRQ_CSWITCH_ARM64_CONTEXT_RESTORE_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
static void context_restore(void);
#else
    .type context_restore, %function
context_restore:
    ldp x19, x20, [sp, #JA_CONTEXT_X19]
    ldp x21, x22, [sp, #JA_CONTEXT_X21]
    ldp x23, x24, [sp, #JA_CONTEXT_X23]
    ldp x25, x26, [sp, #JA_CONTEXT_X25]
    ldp x27, x28, [sp, #JA_CONTEXT_X27]
    ldp x29, x30, [sp, #JA_CONTEXT_FP]
    ldr x9, [sp, #JA_CONTEXT_DAIF]
    add sp, sp, #JA_CONTEXT_SIZE
    msr daif, x9
    ret
    .size context_restore, . - context_restore
#endif

/**
 * @funcname ja_context_switch
 *
 * @description
 * Switches from the running kernel thread to another: stores the context
 * of the running thread (jet_context_t) on its stack, stores the address of
 * that context at @p old_sp, and restores the context at @p new_sp
 * (@p context_restore()). The running thread goes on, returning from this
 * call, when its context is restored.
 *
 * @params
 * @table
 * @row{old_sp, jet_context_t **, [out] Where the address of the context of
 *   the running thread is stored (in x0)}
 * @row{new_sp, jet_context_t *, [in] The context of the thread to run (in
 *   x1)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}:
 *   @p ja_context_switch() shall store the context of the running thread
 *   (x19 to x28, the frame pointer x29, the address that it returns to,
 *   x30, and DAIF) on its stack, store the address of that context at
 *   @p old_sp, and go on in the thread whose context is at @p new_sp, with
 *   the registers stored in it.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}:
 *   @p ja_context_switch() shall subtract @p{JA_CONTEXT_SIZE} from sp,
 *   store the pairs x19 and x20, x21 and x22, x23 and x24, x25 and x26,
 *   x27 and x28, and x29 and x30 at the offsets @p{JA_CONTEXT_X19},
 *   @p{JA_CONTEXT_X21}, @p{JA_CONTEXT_X23}, @p{JA_CONTEXT_X25},
 *   @p{JA_CONTEXT_X27} and @p{JA_CONTEXT_FP} of sp and DAIF at the offset
 *   @p{JA_CONTEXT_DAIF}, store sp at @p old_sp, set sp to @p new_sp and
 *   jump to @p context_restore().
 *   @traced_from{HLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}
 *
 * @design
 * 1. Subtract @p{JA_CONTEXT_SIZE} from @p{sp}.
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}
 * 2. Store the registers of the context on the stack:
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}
 *    1. Store @p x19 and @p x20 at the offset @p{JA_CONTEXT_X19} of
 *       @p{sp}.
 *    2. Store @p x21 and @p x22 at the offset @p{JA_CONTEXT_X21} of
 *       @p{sp}.
 *    3. Store @p x23 and @p x24 at the offset @p{JA_CONTEXT_X23} of
 *       @p{sp}.
 *    4. Store @p x25 and @p x26 at the offset @p{JA_CONTEXT_X25} of
 *       @p{sp}.
 *    5. Store @p x27 and @p x28 at the offset @p{JA_CONTEXT_X27} of
 *       @p{sp}.
 *    6. Store @p x29 and @p x30 at the offset @p{JA_CONTEXT_FP} of
 *       @p{sp}.
 *    7. Read @p daif into @p{x9}.
 *    8. Store @p x9 at the offset @p{JA_CONTEXT_DAIF} of @p{sp}.
 * 3. Set @p x9 to @p{sp}. @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}
 * 4. Store @p x9 at @p old_sp (@p{x0}).
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}
 * 5. Set @p sp to @p new_sp (@p{x1}).
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}
 * 6. Jump to @p context_restore().
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_SWITCH_01}
 *
 * @calls
 * - context_restore()
 */
#ifdef __DOXYGEN__
void ja_context_switch(jet_context_t **old_sp, jet_context_t *new_sp);
#else
    .globl ja_context_switch
    .type ja_context_switch, %function
ja_context_switch:
    sub sp, sp, #JA_CONTEXT_SIZE
    stp x19, x20, [sp, #JA_CONTEXT_X19]
    stp x21, x22, [sp, #JA_CONTEXT_X21]
    stp x23, x24, [sp, #JA_CONTEXT_X23]
    stp x25, x26, [sp, #JA_CONTEXT_X25]
    stp x27, x28, [sp, #JA_CONTEXT_X27]
    stp x29, x30, [sp, #JA_CONTEXT_FP]
    mrs x9, daif
    str x9, [sp, #JA_CONTEXT_DAIF]
    mov x9, sp
    str x9, [x0]
    mov sp, x1
    b context_restore
    .size ja_context_switch, . - ja_context_switch
#endif

/**
 * @funcname ja_context_jump
 *
 * @description
 * Goes on in the kernel thread whose context is at @p new_sp
 * (@p context_restore()), without storing the context of the running one,
 * which is lost.
 *
 * @params
 * @table
 * @row{new_sp, jet_context_t *, [in] The context of the thread to run (in
 *   x0)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_ARM64_JA_CONTEXT_JUMP_01}: @p ja_context_jump()
 *   shall go on in the thread whose context is at @p new_sp, with the
 *   registers stored in it, without storing the context of the running
 *   thread.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_CSWITCH_ARM64_JA_CONTEXT_JUMP_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_ARM64_JA_CONTEXT_JUMP_01}: @p ja_context_jump()
 *   shall set sp to @p new_sp and jump to @p context_restore().
 *   @traced_from{HLRQ_CSWITCH_ARM64_JA_CONTEXT_JUMP_01}
 *
 * @design
 * 1. Set @p sp to @p new_sp (@p{x0}).
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_JUMP_01}
 * 2. Jump to @p context_restore().
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_JUMP_01}
 *
 * @calls
 * - context_restore()
 */
#ifdef __DOXYGEN__
void ja_context_jump(jet_context_t *new_sp);
#else
    .globl ja_context_jump
    .type ja_context_jump, %function
ja_context_jump:
    mov sp, x0
    b context_restore
    .size ja_context_jump, . - ja_context_jump
#endif

/**
 * @funcname ja_kernel_thread
 *
 * @description
 * The first routine of a new kernel thread: calls the function whose
 * address is in x19, which ja_context_init() (thread.c) stores in the
 * context of the thread and @p ja_context_restart() sets. It is entered
 * with the stack pointer at the start of the stack and x29 0, so that it
 * is the first frame of the thread. The function should never return; if
 * it does, the processor waits for interrupts forever.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_01}: When it is entered,
 *   @p ja_kernel_thread() shall call the function whose address is in x19.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_PART_013}
 *   @traces_to{LLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_01}
 * - @hlrid{HLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_02}: If that function
 *   returns, @p ja_kernel_thread() shall wait for interrupts forever and
 *   never return.
 *   @traced_from{SRQ_JET_THR_013}
 *   @traces_to{LLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_02}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_01}:
 *   @p ja_kernel_thread() shall call the function at the address in x19
 *   once.
 *   @traced_from{HLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_01}
 * - @llrid{LLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_02}: After that call
 *   returns, @p ja_kernel_thread() shall execute @p wfi in an endless loop.
 *   @traced_from{HLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_02}
 *
 * @design
 * 1. Call the function at the address in @p{x19}.
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_01}
 * 2. Repeat forever: @llrref{LLRQ_CSWITCH_ARM64_JA_KERNEL_THREAD_02}
 *    1. Execute @p{wfi}.
 *
 * @calls
 * - `x19()` (indirect)
 */
#ifdef __DOXYGEN__
void ja_kernel_thread(void);
#else
    .globl ja_kernel_thread
    .type ja_kernel_thread, %function
ja_kernel_thread:
    blr x19
    // TODO: assert "no return"
0:  wfi
    b 0b
    .size ja_kernel_thread, . - ja_kernel_thread
#endif

/**
 * @funcname ja_context_restart
 *
 * @description
 * Starts @p entry as the first function of a new kernel thread on the
 * stack whose top is @p sp (@p ja_kernel_thread()), and leaves the running
 * thread and its context, which are lost: used to restart the current
 * context.
 *
 * @params
 * @table
 * @row{sp, jet_stack_t, [in] The top of the stack of the new thread, a
 *   multiple of 16 (in x0)}
 * @row{entry, void (*)(void), [in] The function that the thread runs (in
 *   x1)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_01}:
 *   @p ja_context_restart() shall call @p entry with the stack pointer at
 *   @p sp and x29 and x30 0, as the first function of a thread, without
 *   storing the context of the running thread.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_PART_013}
 *   @traces_to{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_01}:
 *   @p ja_context_restart() shall set sp to @p sp, x19 to @p entry and x29
 *   and x30 to 0, and jump to @p ja_kernel_thread().
 *   @traced_from{HLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_01}
 *
 * @design
 * 1. Set @p sp to @p sp (@p{x0}).
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_01}
 * 2. Set @p x19 to @p entry (@p{x1}), the function that
 *    @p ja_kernel_thread() calls.
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_01}
 * 3. Set @p x29 to 0, which marks the first frame of the thread.
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_01}
 * 4. Set @p x30 to 0. @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_01}
 * 5. Jump to @p ja_kernel_thread().
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_01}
 *
 * @calls
 * - ja_kernel_thread()
 */
#ifdef __DOXYGEN__
void ja_context_restart(jet_stack_t sp, void (*entry)(void));
#else
    .globl ja_context_restart
    .type ja_context_restart, %function
ja_context_restart:
    mov sp, x0
    mov x19, x1
    mov x29, #0
    mov x30, #0
    b ja_kernel_thread
    .size ja_context_restart, . - ja_context_restart
#endif

/**
 * @funcname ja_context_restart_and_save
 *
 * @description
 * As @p ja_context_restart(), and stores at @p new_context_p an address
 * that isn't NULL, @p{JA_CONTEXT_SIZE} bytes below @p sp, as if a context
 * had been stored there: the scheduler takes a NULL context to mean a
 * thread that never ran.
 *
 * @params
 * @table
 * @row{sp, jet_stack_t, [in] The top of the stack of the new thread, a
 *   multiple of 16 (in x0)}
 * @row{entry, void (*)(void), [in] The function that the thread runs (in
 *   x1)}
 * @row{new_context_p, jet_context_t **, [out] Where the address is stored
 *   (in x2)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_AND_SAVE_01}:
 *   @p ja_context_restart_and_save() shall store at @p new_context_p the
 *   address 112 bytes below @p sp and call @p entry with the stack pointer
 *   at @p sp and x29 and x30 0, as the first function of a thread, without
 *   storing the context of the running thread.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_PART_013}
 *   @traces_to{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_AND_SAVE_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_AND_SAVE_01}:
 *   @p ja_context_restart_and_save() shall store @p sp minus
 *   @p{JA_CONTEXT_SIZE} at @p new_context_p and jump to
 *   @p ja_context_restart(), with @p sp and @p entry as they are.
 *   @traced_from{HLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_AND_SAVE_01}
 *
 * @design
 * 1. Set @p x9 to @p sp (@p{x0}) minus @p{JA_CONTEXT_SIZE}.
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_AND_SAVE_01}
 * 2. Store @p x9 at @p new_context_p (@p{x2}).
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_AND_SAVE_01}
 * 3. Jump to @p ja_context_restart().
 *    @llrref{LLRQ_CSWITCH_ARM64_JA_CONTEXT_RESTART_AND_SAVE_01}
 *
 * @calls
 * - ja_context_restart()
 */
#ifdef __DOXYGEN__
void ja_context_restart_and_save(jet_stack_t sp, void (*entry)(void),
        jet_context_t **new_context_p);
#else
    .globl ja_context_restart_and_save
    .type ja_context_restart_and_save, %function
ja_context_restart_and_save:
    sub x9, x0, #JA_CONTEXT_SIZE
    str x9, [x2]
    b ja_context_restart
    .size ja_context_restart_and_save, . - ja_context_restart_and_save
#endif

/**
 * @funcname ja_arm64_user_jump
 *
 * @description
 * Enters user space at @p entry_user with the user stack @p stack_user:
 * masks debug exceptions (the kernel runs with them unmasked, for the GDB
 * server; an exception before eret would destroy ELR_EL1 and SPSR_EL1),
 * makes @p stack_kernel the stack of the exceptions taken from user space
 * (SP_EL1), sets SP_EL0, ELR_EL1 and SPSR_EL1 (EL0t, nothing masked),
 * clears the general registers, so that no kernel value reaches user
 * space, and returns from the exception level with eret.
 *
 * @params
 * @table
 * @row{stack_kernel, jet_stack_t, [in] The top of the kernel stack of the
 *   thread (in x0)}
 * @row{entry_user, void (*)(void), [in] The entry in user space (in x1)}
 * @row{stack_user, jet_ustack_t, [in] The top of the user stack (in x2)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}:
 *   @p ja_arm64_user_jump() shall go on at @p entry_user at EL0 with the
 *   stack pointer @p stack_user, no exception masked, every general
 *   register 0, and @p stack_kernel as the stack of the exceptions taken
 *   from user space.
 *   @traced_from{SRQ_JET_MEM_012, SRQ_JET_THR_013}
 *   @traces_to{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}:
 *   @p ja_arm64_user_jump() shall mask debug exceptions with
 *   @p{msr daifset, #DAIFSET_D}, set sp to @p stack_kernel, SP_EL0 to
 *   @p stack_user, ELR_EL1 to @p entry_user and SPSR_EL1 to
 *   @p{SPSR_EL0T}, set x0 to x30 to 0 and execute eret.
 *   @traced_from{HLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 *
 * @design
 * 1. Mask debug exceptions: @p{msr daifset, #DAIFSET_D}.
 *    @llrref{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 * 2. Set @p sp to @p stack_kernel (@p{x0}).
 *    @llrref{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 * 3. Write @p stack_user (@p{x2}) to @p{sp_el0}.
 *    @llrref{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 * 4. Write @p entry_user (@p{x1}) to @p{elr_el1}.
 *    @llrref{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 * 5. Set @p x9 to @p{SPSR_EL0T}.
 *    @llrref{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 * 6. Write @p x9 to @p{spsr_el1}.
 *    @llrref{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 * 7. Set @p x0 to @p x30 to 0, one after the other.
 *    @llrref{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 * 8. Execute @p{eret}. @llrref{LLRQ_CSWITCH_JA_ARM64_USER_JUMP_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void ja_arm64_user_jump(jet_stack_t stack_kernel,
    void (*entry_user)(void), jet_ustack_t stack_user);
#else
    .globl ja_arm64_user_jump
    .type ja_arm64_user_jump, %function
ja_arm64_user_jump:
    msr daifset, #DAIFSET_D
    mov sp, x0
    msr sp_el0, x2
    msr elr_el1, x1
    mov x9, #SPSR_EL0T
    msr spsr_el1, x9
    mov x0, #0
    mov x1, #0
    mov x2, #0
    mov x3, #0
    mov x4, #0
    mov x5, #0
    mov x6, #0
    mov x7, #0
    mov x8, #0
    mov x9, #0
    mov x10, #0
    mov x11, #0
    mov x12, #0
    mov x13, #0
    mov x14, #0
    mov x15, #0
    mov x16, #0
    mov x17, #0
    mov x18, #0
    mov x19, #0
    mov x20, #0
    mov x21, #0
    mov x22, #0
    mov x23, #0
    mov x24, #0
    mov x25, #0
    mov x26, #0
    mov x27, #0
    mov x28, #0
    mov x29, #0
    mov x30, #0
    eret
    .size ja_arm64_user_jump, . - ja_arm64_user_jump
#endif
