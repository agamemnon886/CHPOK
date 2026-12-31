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
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/cswitch.S to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/cswitch.S (the CPU support packages are in kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the constants are macros of thread.h and
 * gdt.h; CONTEXT_RESTORE is renamed context_restore.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines have a type.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: user mode has the I/O privilege
 * level 0: a partition can no longer disable the interrupts.
 */

/*
 * The context switch of the kernel threads on x86_64, the start of a new
 * thread and the jump to user space, in assembly (AT&T syntax). The context
 * of a thread that isn't running (jet_context_t, thread.h) is on its kernel
 * stack.
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Context switch of the kernel threads on x86_64.
 */

#include "gdt.h"
#include "thread.h"

#ifndef __DOXYGEN__
    .text
#endif

/**
 * @funcname context_restore
 *
 * @description
 * Restores the context of a kernel thread (jet_context_t) from the top of
 * the stack and goes on in the thread: pops r15, r14, r13, r12, rbx, the
 * flags register and rbp, and returns to the address stored after them.
 * @p ja_context_switch() and @p ja_context_jump() jump to it with the stack
 * pointer at the context of the thread to run.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}: When it is entered with
 *   the stack pointer at a context of a kernel thread, @p context_restore()
 *   shall give r15, r14, r13, r12, rbx, the flags register and rbp the
 *   values stored in it and go on at the return address stored in it, with
 *   the stack pointer above the context.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}: @p context_restore()
 *   shall pop @p r15, @p r14, @p r13, @p r12, @p rbx, the flags register
 *   and @p rbp from the stack, in this order, and return.
 *   @traced_from{HLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 *
 * @design
 * 1. Pop @p r15. @llrref{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 * 2. Pop @p r14. @llrref{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 * 3. Pop @p r13. @llrref{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 * 4. Pop @p r12. @llrref{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 * 5. Pop @p rbx. @llrref{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 * 6. Pop the flags register. @llrref{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 * 7. Pop @p rbp. @llrref{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 * 8. Return. @llrref{LLRQ_CSWITCH_X86_64_CONTEXT_RESTORE_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
static void context_restore(void);
#else
    .type context_restore, @function
context_restore:
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbx
    popfq
    pop %rbp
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
 *   the running thread is stored (in rdi)}
 * @row{new_sp, jet_context_t *, [in] The context of the thread to run (in
 *   rsi)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}:
 *   @p ja_context_switch() shall store the context of the running thread
 *   (rbp, the flags register, rbx, r12, r13, r14, r15 and the address that
 *   it returns to) on its stack, store the address of that context at
 *   @p old_sp, and go on in the thread whose context is at @p new_sp, with
 *   the registers stored in it.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}:
 *   @p ja_context_switch() shall push @p rbp, the flags register, @p rbx,
 *   @p r12, @p r13, @p r14 and @p r15, in this order, store @p rsp at
 *   @p old_sp, set @p rsp to @p new_sp and jump to @p context_restore().
 *   @traced_from{HLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 *
 * @design
 * 1. Push @p rbp. @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 * 2. Push the flags register.
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 * 3. Push @p rbx. @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 * 4. Push @p r12. @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 * 5. Push @p r13. @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 * 6. Push @p r14. @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 * 7. Push @p r15. @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 * 8. Store @p rsp at @p old_sp (@p{rdi}).
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 * 9. Set @p rsp to @p new_sp (@p{rsi}).
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 * 10. Jump to @p context_restore().
 *     @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_SWITCH_01}
 *
 * @calls
 * - context_restore()
 */
#ifdef __DOXYGEN__
void ja_context_switch(jet_context_t **old_sp, jet_context_t *new_sp);
#else
    .globl ja_context_switch
    .type ja_context_switch, @function
ja_context_switch:
    push %rbp
    pushfq
    push %rbx
    push %r12
    push %r13
    push %r14
    push %r15
    mov %rsp, (%rdi)
    mov %rsi, %rsp
    jmp context_restore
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
 *   rdi)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_X86_64_JA_CONTEXT_JUMP_01}: @p ja_context_jump()
 *   shall go on in the thread whose context is at @p new_sp, with the
 *   registers stored in it, without storing the context of the running
 *   thread.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_CSWITCH_X86_64_JA_CONTEXT_JUMP_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_X86_64_JA_CONTEXT_JUMP_01}: @p ja_context_jump()
 *   shall set @p rsp to @p new_sp and jump to @p context_restore().
 *   @traced_from{HLRQ_CSWITCH_X86_64_JA_CONTEXT_JUMP_01}
 *
 * @design
 * 1. Set @p rsp to @p new_sp (@p{rdi}).
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_JUMP_01}
 * 2. Jump to @p context_restore().
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_JUMP_01}
 *
 * @calls
 * - context_restore()
 */
#ifdef __DOXYGEN__
void ja_context_jump(jet_context_t *new_sp);
#else
    .globl ja_context_jump
    .type ja_context_jump, @function
ja_context_jump:
    mov %rdi, %rsp
    jmp context_restore
    .size ja_context_jump, . - ja_context_jump
#endif

/**
 * @funcname ja_kernel_thread
 *
 * @description
 * The first routine of a new kernel thread: calls the function whose
 * address is in rbx, which ja_context_init() (thread.c) stores in the
 * context of the thread and @p ja_context_restart() sets. It is entered
 * with the stack pointer at the start of the stack (a multiple of 16) and
 * rbp 0, so that it is the first frame of the thread. The function should
 * never return; if it does, the processor halts.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_01}: When it is entered,
 *   @p ja_kernel_thread() shall call the function whose address is in rbx.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_PART_013}
 *   @traces_to{LLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_01}
 * - @hlrid{HLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_02}: If that function
 *   returns, @p ja_kernel_thread() shall halt the processor and never
 *   return.
 *   @traced_from{SRQ_JET_THR_013}
 *   @traces_to{LLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_02}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_01}:
 *   @p ja_kernel_thread() shall call the function at the address in
 *   @p rbx once.
 *   @traced_from{HLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_01}
 * - @llrid{LLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_02}: After that call
 *   returns, @p ja_kernel_thread() shall execute @p hlt in an endless loop.
 *   @traced_from{HLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_02}
 *
 * @design
 * 1. Call the function at the address in @p{rbx}.
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_01}
 * 2. Repeat forever: @llrref{LLRQ_CSWITCH_X86_64_JA_KERNEL_THREAD_02}
 *    1. Execute @p{hlt}.
 *
 * @calls
 * - `rbx()` (indirect)
 */
#ifdef __DOXYGEN__
void ja_kernel_thread(void);
#else
    .globl ja_kernel_thread
    .type ja_kernel_thread, @function
ja_kernel_thread:
    call *%rbx
    // TODO: assert "no return"
1:  hlt
    jmp 1b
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
 *   multiple of 16 (in rdi)}
 * @row{entry, void (*)(void), [in] The function that the thread runs (in
 *   rsi)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_01}:
 *   @p ja_context_restart() shall call @p entry with the stack pointer at
 *   @p sp and rbp 0, as the first function of a thread, without storing the
 *   context of the running thread.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_PART_013}
 *   @traces_to{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_01}:
 *   @p ja_context_restart() shall set @p rsp to @p sp, @p rbx to @p entry
 *   and @p ebp to 0, and jump to @p ja_kernel_thread().
 *   @traced_from{HLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_01}
 *
 * @design
 * 1. Set @p rsp to @p sp (@p{rdi}).
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_01}
 * 2. Set @p rbx to @p entry (@p{rsi}), the function that
 *    @p ja_kernel_thread() calls.
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_01}
 * 3. Set @p ebp to 0, which marks the first frame of the thread.
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_01}
 * 4. Jump to @p ja_kernel_thread().
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_01}
 *
 * @calls
 * - ja_kernel_thread()
 */
#ifdef __DOXYGEN__
void ja_context_restart(jet_stack_t sp, void (*entry)(void));
#else
    .globl ja_context_restart
    .type ja_context_restart, @function
ja_context_restart:
    mov %rdi, %rsp
    mov %rsi, %rbx
    xor %ebp, %ebp
    jmp ja_kernel_thread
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
 *   multiple of 16 (in rdi)}
 * @row{entry, void (*)(void), [in] The function that the thread runs (in
 *   rsi)}
 * @row{new_context_p, jet_context_t **, [out] Where the address is stored
 *   (in rdx)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_AND_SAVE_01}:
 *   @p ja_context_restart_and_save() shall store at @p new_context_p the
 *   address 64 bytes below @p sp and call @p entry with the stack pointer
 *   at @p sp and rbp 0, as the first function of a thread, without storing
 *   the context of the running thread.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_PART_013}
 *   @traces_to{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_AND_SAVE_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_AND_SAVE_01}:
 *   @p ja_context_restart_and_save() shall store @p sp minus
 *   @p{JA_CONTEXT_SIZE} at @p new_context_p and jump to
 *   @p ja_context_restart(), with @p sp and @p entry as they are.
 *   @traced_from{HLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_AND_SAVE_01}
 *
 * @design
 * 1. Set @p rax to @p sp (@p{rdi}) minus @p{JA_CONTEXT_SIZE}.
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_AND_SAVE_01}
 * 2. Store @p rax at @p new_context_p (@p{rdx}).
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_AND_SAVE_01}
 * 3. Jump to @p ja_context_restart().
 *    @llrref{LLRQ_CSWITCH_X86_64_JA_CONTEXT_RESTART_AND_SAVE_01}
 *
 * @calls
 * - ja_context_restart()
 */
#ifdef __DOXYGEN__
void ja_context_restart_and_save(jet_stack_t sp, void (*entry)(void),
        jet_context_t **new_context_p);
#else
    .globl ja_context_restart_and_save
    .type ja_context_restart_and_save, @function
ja_context_restart_and_save:
    lea -JA_CONTEXT_SIZE(%rdi), %rax
    mov %rax, (%rdx)
    jmp ja_context_restart
    .size ja_context_restart_and_save, . - ja_context_restart_and_save
#endif

/**
 * @funcname ja_x86_64_user_jump
 *
 * @description
 * Enters user space at @p entry_user, as if the entry had been called,
 * with the user stack @p stack_user: builds on the kernel stack
 * @p stack_kernel the frame that @p iretq takes (the user data and code
 * selectors, the stack pointer, the flags with interrupts enabled and I/O
 * privilege level 0, and the entry), sets ds and es to the user data
 * selector and clears the general registers, so that no kernel value
 * reaches user space. With this privilege level, user mode can't disable
 * the interrupts. The caller has set the kernel stack in the TSS.
 *
 * @params
 * @table
 * @row{stack_kernel, jet_stack_t, [in] The top of the kernel stack of the
 *   thread (in rdi)}
 * @row{entry_user, void (*)(void), [in] The entry in user space (in rsi)}
 * @row{stack_user, jet_ustack_t, [in] The top of the user stack, a
 *   multiple of 16 (in rdx)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}:
 *   @p ja_x86_64_user_jump() shall go on at @p entry_user in user mode,
 *   with the user code and data selectors, the stack pointer 8 bytes below
 *   @p stack_user, the flags register with interrupts enabled and I/O
 *   privilege level 0, ds and es the user data selector, and every other
 *   general register 0.
 *   @traced_from{SRQ_JET_MEM_012, SRQ_JET_MEM_026, SRQ_JET_INT_008,
 *     SRQ_JET_THR_013}
 *   @traces_to{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 *
 * @llr
 * - @llrid{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}:
 *   @p ja_x86_64_user_jump() shall set @p rsp to @p stack_kernel, push
 *   @p{GDT_USER_DATA}, @p stack_user minus @p{JA_RETURN_ADDRESS_SIZE},
 *   @p{JA_USER_RFLAGS}, @p{GDT_USER_CODE} and @p entry_user, set @p ds and
 *   @p es to @p{GDT_USER_DATA}, set @p rax, @p rbx, @p rcx, @p rdx,
 *   @p rsi, @p rdi, @p rbp and @p r8 to @p r15 to 0, and execute
 *   @p{iretq}.
 *   @traced_from{HLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 *
 * @design
 * 1. Set @p rsp to @p stack_kernel (@p{rdi}).
 *    @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 2. Subtract @p{JA_RETURN_ADDRESS_SIZE} from @p stack_user (@p{rdx}), so
 *    that the entry starts as if called.
 *    @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 3. Push @p{GDT_USER_DATA}, the stack selector.
 *    @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 4. Push @p rdx, the stack pointer.
 *    @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 5. Push @p{JA_USER_RFLAGS}, the flags register.
 *    @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 6. Push @p{GDT_USER_CODE}, the code selector.
 *    @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 7. Push @p entry_user (@p{rsi}), the instruction pointer.
 *    @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 8. Set @p ax to @p{GDT_USER_DATA}.
 *    @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 9. Set @p ds to @p{ax}.
 *    @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 10. Set @p es to @p{ax}.
 *     @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 11. Set @p eax, @p ebx, @p ecx, @p edx, @p esi, @p edi, @p ebp and
 *     @p r8d to @p r15d to 0, each with @p xor of itself, which clears the
 *     whole 64-bit register.
 *     @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 * 12. Execute @p iretq, which loads the frame built above.
 *     @llrref{LLRQ_CSWITCH_JA_X86_64_USER_JUMP_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void ja_x86_64_user_jump(jet_stack_t stack_kernel,
    void (*entry_user)(void), jet_ustack_t stack_user);
#else
    .globl ja_x86_64_user_jump
    .type ja_x86_64_user_jump, @function
ja_x86_64_user_jump:
    mov %rdi, %rsp
    sub $JA_RETURN_ADDRESS_SIZE, %rdx
    pushq $GDT_USER_DATA
    pushq %rdx
    pushq $JA_USER_RFLAGS
    pushq $GDT_USER_CODE
    pushq %rsi
    mov $GDT_USER_DATA, %ax
    mov %ax, %ds
    mov %ax, %es
    xor %eax, %eax
    xor %ebx, %ebx
    xor %ecx, %ecx
    xor %edx, %edx
    xor %esi, %esi
    xor %edi, %edi
    xor %ebp, %ebp
    xor %r8d, %r8d
    xor %r9d, %r9d
    xor %r10d, %r10d
    xor %r11d, %r11d
    xor %r12d, %r12d
    xor %r13d, %r13d
    xor %r14d, %r14d
    xor %r15d, %r15d
    iretq
    .size ja_x86_64_user_jump, . - ja_x86_64_user_jump
#endif
