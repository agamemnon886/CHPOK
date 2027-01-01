/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * flag_test_and_reset() takes the flag's address.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the backward
 * goto is replaced by a loop; operands of mixed precedence are
 * parenthesized; deviations are documented where a guideline can't be
 * followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: essentially
 * Boolean condition in the GDB code (built on x86_64 now).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: a switch to the idle context
 * ("do nothing", no thread) no longer reads the FP store of a NULL thread;
 * the current FP store stays that of the last thread. Doxygen headers for
 * the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct jet_context is used as the
 * typedef jet_context_t (declared in asp/cswitch.h); the structures and enums
 * are used by their typedef names: jet_partition_event_t,
 * jet_thread_shared_data_t, msection_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: select_thread() and
 * pok_sched_arinc_on_event() check the critical sections that the partition
 * gives (the owner, the chain of owners, the address) and report a bad one as
 * an illegal request, instead of assertions (assert_os()).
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
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; if and else instead of the conditional operator; the entry
 * point of a process is converted to a function pointer with a cast; the last
 * clause of a switch ends with break, not with a call that doesn't return.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: the processor time of the
 * processes: count_cpu_time().
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the processor time that a
 * partition has used: jet_partition_used_time(). The time slices of SCHED_RR:
 * jet_sched_new_slice(), set_slice() and slice_over(). A partition can set the
 * calendar time.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: a message in a port of the sockets
 * wakes the processes that wait for it (socket_fired()). Room in a port wakes
 * those that wait to send (socket_room_fired()).
 */

/**
 * @file
 * The scheduler inside an ARINC 653 partition: the choice of the thread to
 * run (error handler, locked thread, the first eligible thread), the
 * partition's events (timers, queuing ports), the msection hand-over and the
 * context switches.
 */

#include <core/sched_arinc.h>
#include <core/delayed_event.h>
#include <core/thread.h>
#include "thread_internal.h"

#include <cswitch.h>
#include <core/space.h>
#include <asp/arch.h>
#include <core/syscall.h>
#include <core/uaccess.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
 * helpers return the kernel address of user memory as a pointer to void,
 * which is converted to the type of the object the user passed.
 * MISRA C:2025 Rule 18.4 deviation (this file): thread and object IDs are
 * the index of an element, computed as the difference between its address
 * and the start of its array, and a thread is found from its ID the same
 * way.
 */

/**
 * @funcname thread_start_func
 *
 * @description
 * The first code of a thread in the kernel: jumps to the thread's entry point
 * in user mode, with its stack.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{thread_current, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_THREAD_START_FUNC_01}: @p thread_start_func() shall
 *   start the current process in user mode at its entry point, with its user
 *   stack.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_MEM_008}
 *   @traces_to{LLRQ_SCHED_ARINC_THREAD_START_FUNC_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_THREAD_START_FUNC_01}: @p thread_start_func() shall
 *   call @p pok_partition_jump_user() with the entry, the user stack address
 *   and the kernel stack of the current thread.
 *   @traced_from{HLRQ_SCHED_ARINC_THREAD_START_FUNC_01}
 *
 * @design
 * 1. Set @p thread_current to @p{current_thread}.
 *    @llrref{LLRQ_SCHED_ARINC_THREAD_START_FUNC_01}
 * 2. Call @p pok_partition_jump_user() with the arguments
 *    @p{thread_current->entry} (converted to a function pointer),
 *    @p{thread_current->init_stack_addr} and @p{thread_current->initial_sp}.
 *    @llrref{LLRQ_SCHED_ARINC_THREAD_START_FUNC_01}
 *
 * @calls
 * - pok_partition_jump_user()
 */
static void thread_start_func(void)
{
    pok_thread_t* thread_current = current_thread;

    /* MISRA C:2025 Rule 11.1 deviation: the entry point of a process comes from
     * user mode as an address (SYSTEM_ADDRESS_TYPE of ARINC 653). */
    pok_partition_jump_user(
        (void (* JET_USER)(void)) thread_current->entry,
        thread_current->init_stack_addr,
        thread_current->initial_sp);
}

/**
 * @funcname count_cpu_time
 *
 * @description
 * Adds the time since it was called last to the processor time of the current
 * process and to that which the partition has used: only the time in which the
 * partition has had the processor. If no process runs, the time isn't used. Has
 * to be called with local preemption disabled, before the current process
 * changes.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{now, pok_time_t, The processor time of the partition}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{passed, pok_time_t, The time since the last count}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_COUNT_CPU_TIME_01}: @p count_cpu_time() shall add
 *   the time in which the partition has had the processor since the last count
 *   to the processor time of the current process and to the processor time that
 *   the partition has used.
 *   @traced_from{SRQ_JET_TIME_010, SRQ_JET_TIME_012}
 *   @traces_to{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_01,
 *     LLRQ_SCHED_ARINC_COUNT_CPU_TIME_02, LLRQ_SCHED_ARINC_COUNT_CPU_TIME_03}
 * - @hlrid{HLRQ_SCHED_ARINC_COUNT_CPU_TIME_02}: If the partition runs no
 *   process, @p count_cpu_time() shall leave the processor time of each process
 *   and that which the partition has used as they are.
 *   @traced_from{SRQ_JET_TIME_010, SRQ_JET_TIME_012}
 *   @traces_to{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_01,
 *     LLRQ_SCHED_ARINC_COUNT_CPU_TIME_02, LLRQ_SCHED_ARINC_COUNT_CPU_TIME_03}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_01}: @p count_cpu_time() shall take
 *   the result of @p jet_partition_cpu_time() between
 *   @p pok_preemption_disable() and @p{__pok_preemption_enable()} as the
 *   present time.
 *   @traced_from{HLRQ_SCHED_ARINC_COUNT_CPU_TIME_01,
 *     HLRQ_SCHED_ARINC_COUNT_CPU_TIME_02}
 * - @llrid{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_02}: If and only if
 *   @p thread_current of the partition is not NULL, @p count_cpu_time() shall
 *   add this time minus @p cpu_time_counted of the partition to @p cpu_time of
 *   this thread and to @p used_time of the partition.
 *   @traced_from{HLRQ_SCHED_ARINC_COUNT_CPU_TIME_01,
 *     HLRQ_SCHED_ARINC_COUNT_CPU_TIME_02}
 * - @llrid{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_03}: @p count_cpu_time() shall then
 *   set @p cpu_time_counted to this time.
 *   @traced_from{HLRQ_SCHED_ARINC_COUNT_CPU_TIME_01,
 *     HLRQ_SCHED_ARINC_COUNT_CPU_TIME_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_02},
 *    @llrref{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_03}
 * 2. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_01}
 * 3. Call @p jet_partition_cpu_time(), and store the result in @p now.
 *    @llrref{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_01}
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_01}
 * 5. Set @p passed to @p{now - part->cpu_time_counted}.
 *    @llrref{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_02}
 * 6. If @p{part->thread_current} is not NULL:
 *    @llrref{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_02}
 *    1. Add @p passed to @p{part->thread_current->cpu_time}.
 *    2. Add @p passed to @p{part->used_time}.
 * 7. Set @p{part->cpu_time_counted} to @p now.
 *    @llrref{LLRQ_SCHED_ARINC_COUNT_CPU_TIME_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - jet_partition_cpu_time()
 * - `__pok_preemption_enable()`
 */
static void count_cpu_time(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    pok_time_t now;
    pok_time_t passed;

    pok_preemption_disable();
    now = jet_partition_cpu_time();
    __pok_preemption_enable();

    passed = now - part->cpu_time_counted;
    if(part->thread_current != NULL) {
        part->thread_current->cpu_time += passed;
        part->used_time += passed;
    }
    part->cpu_time_counted = now;
}

/**
 * @funcname jet_sched_new_slice
 *
 * @description
 * Begins a new time slice for a process that goes behind the others of its
 * priority. Has to be called with local preemption disabled.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The process.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_01}: If the process has time
 *   slices, @p jet_sched_new_slice() shall let its present time slice end when
 *   it has run for the length of a time slice from now on.
 *   @traced_from{SRQ_JET_THR_026, SRQ_JET_CFG_024}
 *   @traces_to{LLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_01}
 * - @hlrid{HLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_02}: If the process has no time
 *   slices, @p jet_sched_new_slice() shall leave it as it is.
 *   @traced_from{SRQ_JET_THR_026}
 *   @traces_to{LLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_02}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_01}: If @p is_round_robin of
 *   @p t is true, @p jet_sched_new_slice() shall call @p count_cpu_time() once
 *   and then set @p slice_end of @p t to its @p cpu_time plus @p time_slice of
 *   the partition.
 *   @traced_from{HLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_01}
 * - @llrid{LLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_02}: If @p is_round_robin of
 *   @p t is false, @p jet_sched_new_slice() shall call nothing and leave @p t
 *   as it is.
 *   @traced_from{HLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_02}
 *
 * @design
 * 1. If @p{t->is_round_robin} is true:
 *    @llrref{LLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_01},
 *    @llrref{LLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_02}
 *    1. Call @p count_cpu_time().
 *       @llrref{LLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_01}
 *    2. Set @p{t->slice_end} to
 *       @p{t->cpu_time + current_partition_arinc->time_slice}.
 *       @llrref{LLRQ_SCHED_ARINC_JET_SCHED_NEW_SLICE_01}
 *
 * @calls
 * - count_cpu_time()
 */
void jet_sched_new_slice(pok_thread_t* t)
{
    if(t->is_round_robin) {
        // If it is the current process, its time isn't counted yet.
        count_cpu_time();
        t->slice_end = t->cpu_time + current_partition_arinc->time_slice;
    }
}

/**
 * @funcname jet_partition_used_time
 *
 * @description
 * Gives the processor time that the current partition has used since it
 * started: how long its processes, with the main process and the error handler,
 * have run together. The time in which none of them runs isn't used. Has to be
 * called by a process of the partition, with preemption disabled.
 *
 * @return The time, in nanoseconds.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, const pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_JET_PARTITION_USED_TIME_01}:
 *   @p jet_partition_used_time() shall return how long the processes of the
 *   current partition have run together since it started, up to now, in
 *   nanoseconds.
 *   @traced_from{SRQ_JET_TIME_012, SRQ_JET_TIME_013}
 *   @traces_to{LLRQ_SCHED_ARINC_JET_PARTITION_USED_TIME_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_JET_PARTITION_USED_TIME_01}:
 *   @p jet_partition_used_time() shall return @p used_time of the partition
 *   plus the result of @p jet_partition_cpu_time() minus @p cpu_time_counted of
 *   the partition.
 *   @traced_from{HLRQ_SCHED_ARINC_JET_PARTITION_USED_TIME_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_JET_PARTITION_USED_TIME_01}
 * 2. Return @p{part->used_time + (jet_partition_cpu_time() -
 *    part->cpu_time_counted)}.
 *    @llrref{LLRQ_SCHED_ARINC_JET_PARTITION_USED_TIME_01}
 *
 * @calls
 * - jet_partition_cpu_time()
 */
pok_time_t jet_partition_used_time(void)
{
    const pok_partition_arinc_t* part = current_partition_arinc;

    // A process asks: its time since the last switch isn't counted yet.
    return part->used_time
        + (jet_partition_cpu_time() - part->cpu_time_counted);
}

/**
 * @funcname sched_arinc_start
 *
 * @description
 * The start operation of an ARINC 653 partition: runs its main thread, with the
 * partition locked (initialization).
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{thread_main, pok_thread_t *, The main thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_START_01}: @p sched_arinc_start() shall
 *   run the main process of a partition that starts, with the preemption of the
 *   partition locked (lock level 1, held by the main process).
 *   @traced_from{SRQ_JET_PART_013}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_START_03}
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_START_02}: @p sched_arinc_start() shall
 *   show the main process as the current process in the area that the kernel
 *   shares with the partition.
 *   @traced_from{SRQ_JET_MEM_009}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_START_02}
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_START_03}: @p sched_arinc_start() shall
 *   let the processor time that the partition has used begin at 0 at the
 *   present time.
 *   @traced_from{SRQ_JET_TIME_012}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_START_04}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}: @p sched_arinc_start() shall
 *   clear the idle context and the main thread's saved user context, set the
 *   lock level to 1 with the main thread as the locking thread, make the main
 *   thread runnable and current, and make its FP store the current one.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_START_04}: @p sched_arinc_start() shall
 *   set @p used_time of the partition to 0 and then call @p count_cpu_time()
 *   once, before it makes the main thread current.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_START_03}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_START_02}: @p sched_arinc_start() shall
 *   store @p{POK_PARTITION_ARINC_MAIN_THREAD_ID} as the current thread in the
 *   shared data.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_START_02}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_START_03}: @p sched_arinc_start() shall
 *   restart the main thread's context on its kernel stack in
 *   @p thread_start_func() with @p ja_context_restart_and_save().
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * 2. Set @p{part->idle_sp} to @p NULL.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * 3. Set @p thread_main to the address of
 *    @p{part->threads[POK_PARTITION_ARINC_MAIN_THREAD_ID]}.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * 4. Set @p{thread_main->entry_sp_user} to @p NULL.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * 5. Set @p{part->lock_level} to @p 1.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * 6. Set @p{part->thread_locked} to @p thread_main.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * 7. Set @p{thread_main->state} to @p{POK_STATE_RUNNABLE}.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * 8. Set @p{part->used_time} to @p 0.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_04}
 * 9. Call @p count_cpu_time(). @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_04}
 * 10. Set @p{part->thread_current} to @p thread_main.
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * 11. Set @p{part->kshd->current_thread_id} to
 *     @p{POK_PARTITION_ARINC_MAIN_THREAD_ID}.
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_02}
 * 12. Set @p{part->base_part.fp_store_current} to @p{thread_main->fp_store}.
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_01}
 * 13. Call @p ja_context_restart_and_save() with the arguments
 *     @p{thread_main->initial_sp}, the address of @p{thread_start_func} and the
 *     address of @p{thread_main->sp}.
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_START_03}
 *
 * @calls
 * - count_cpu_time()
 * - ja_context_restart_and_save()
 */
void sched_arinc_start(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    part->idle_sp = NULL;

    pok_thread_t* thread_main
        = &part->threads[POK_PARTITION_ARINC_MAIN_THREAD_ID];
#ifdef POK_NEEDS_GDB
    thread_main->entry_sp_user = NULL;
#endif
    part->lock_level = 1;
	part->thread_locked = thread_main;

	thread_main->state = POK_STATE_RUNNABLE;
    // The partition has used no time yet: no process has run.
    part->used_time = 0;
    count_cpu_time();
    part->thread_current = thread_main;
    // Update kernel shared data.
    part->kshd->current_thread_id = POK_PARTITION_ARINC_MAIN_THREAD_ID;

	// Direct jump into main thread.
    part->base_part.fp_store_current = thread_main->fp_store;

	jet_context_restart_and_save(thread_main->initial_sp,
        &thread_start_func, &thread_main->sp);
}


/**
 * @funcname port_queuing_fired
 *
 * @description
 * Handles an event of a queuing port: wakes up the threads waiting on it while
 * there are messages to receive (IN port) or room to send (OUT port).
 *
 * @params
 * @table
 * @row{port_queuing, pok_port_queuing_t *, [in] The port.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message_size, pok_message_size_t, The size of a message (not used)}
 * @row{t, pok_thread_t *, The thread woken up}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01}: @p port_queuing_fired()
 *   shall wake the processes that wait on a queuing port of the current
 *   partition when the other end of the channel made it possible: for a
 *   destination port while messages can be received, for a source port while
 *   messages can be sent.
 *   @traced_from{SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01,
 *     LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_02,
 *     LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_03,
 *     LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_04}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01}: If @p direction of
 *   @p port_queuing is @p{POK_PORT_DIRECTION_IN}, @p port_queuing_fired()
 *   shall, while @p pok_thread_wq_is_empty() returns false for @p waiters of
 *   the port and @p pok_channel_queuing_r_get_message() returns a message for
 *   @p channel of the port (and @p{TRUE}), call @p pok_thread_wq_wake_up() with
 *   the waiters and then @p port_queuing_receive() with the port and the thread
 *   that it returns.
 *   @traced_from{HLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01}
 * - @llrid{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_02}: If @p direction is
 *   @p{POK_PORT_DIRECTION_IN} and @p pok_thread_wq_is_empty() returns true or
 *   @p pok_channel_queuing_r_get_message() returns NULL,
 *   @p port_queuing_fired() shall stop without waking a thread.
 *   @traced_from{HLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01}
 * - @llrid{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_03}: If @p direction is not
 *   @p{POK_PORT_DIRECTION_IN}, @p port_queuing_fired() shall, while
 *   @p pok_thread_wq_is_empty() returns false for the waiters and
 *   @p pok_channel_queuing_s_get_message() returns a message for the channel
 *   (and @p{TRUE}), call @p pok_thread_wq_wake_up() with the waiters and then
 *   @p port_queuing_send() with the port and the thread that it returns.
 *   @traced_from{HLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01}
 * - @llrid{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_04}: If @p direction is not
 *   @p{POK_PORT_DIRECTION_IN} and @p pok_thread_wq_is_empty() returns true or
 *   @p pok_channel_queuing_s_get_message() returns NULL,
 *   @p port_queuing_fired() shall stop without waking a thread.
 *   @traced_from{HLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01}
 *
 * @design
 * 1. If @p{port_queuing->direction} is equal to @p{POK_PORT_DIRECTION_IN}:
 *    @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01},
 *    @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_02}
 *    1. While @p{pok_thread_wq_is_empty(&port_queuing->waiters)} is false:
 *       @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01},
 *       @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_02}
 *       1. If @p{(pok_channel_queuing_r_get_message(port_queuing->channel,}
 *          @p{&message_size, TRUE))} is NULL:
 *          @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_02}
 *          1. Leave the loop.
 *       2. Call @p pok_thread_wq_wake_up() with the address of
 *          @p{port_queuing->waiters}, and store the result in @p t.
 *          @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01}
 *       3. Call @p port_queuing_receive() with the arguments @p port_queuing
 *          and @p t. @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_01}
 * 2. Otherwise: @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_03},
 *    @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_04}
 *    1. While @p{pok_thread_wq_is_empty(&port_queuing->waiters)} is false:
 *       @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_03},
 *       @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_04}
 *       1. If
 *          @p{pok_channel_queuing_s_get_message(port_queuing->channel, TRUE)}
 *          is NULL: @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_04}
 *          1. Leave the loop.
 *       2. Call @p pok_thread_wq_wake_up() with the address of
 *          @p{port_queuing->waiters}, and store the result in @p t.
 *          @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_03}
 *       3. Call @p port_queuing_send() with the arguments @p port_queuing and
 *          @p t. @llrref{LLRQ_SCHED_ARINC_PORT_QUEUING_FIRED_03}
 *
 * @calls
 * - pok_thread_wq_is_empty()
 * - pok_channel_queuing_r_get_message()
 * - pok_thread_wq_wake_up()
 * - port_queuing_receive()
 * - pok_channel_queuing_s_get_message()
 * - port_queuing_send()
 */
static void port_queuing_fired(pok_port_queuing_t* port_queuing)
{
    if(port_queuing->direction == POK_PORT_DIRECTION_IN)
    {
        while(!pok_thread_wq_is_empty(&port_queuing->waiters))
        {
            pok_thread_t* t;
            pok_message_size_t message_size; // Just for function's call.

            if((pok_channel_queuing_r_get_message(port_queuing->channel,
                &message_size, TRUE)) == NULL) {
                break; // wait again
            }

            t = pok_thread_wq_wake_up(&port_queuing->waiters);

            port_queuing_receive(port_queuing, t);
        }
    }
    else // if(port_queuing->direction == POK_PORT_DIRECTION_OUT)
    {
        while(!pok_thread_wq_is_empty(&port_queuing->waiters))
        {
            pok_thread_t* t;

            if(pok_channel_queuing_s_get_message(port_queuing->channel,
                                                 TRUE) == NULL) {
                break; // wait again
            }

            t = pok_thread_wq_wake_up(&port_queuing->waiters);

            port_queuing_send(port_queuing, t);
        }
    }
}

/**
 * @funcname socket_fired
 *
 * @description
 * Wakes the processes of the current partition that wait for a message at a
 * port of the sockets, when one has come.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The id of the port.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of the process}
 * @row{part, pok_partition_arinc_t *, The partition}
 * @row{t, pok_thread_t *, The process}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_SOCKET_FIRED_01}: @p socket_fired() shall end the
 *   wait of each process of the partition that waits for a message at @p{port},
 *   with the result @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_SCHED_ARINC_SOCKET_FIRED_01}
 * - @hlrid{HLRQ_SCHED_ARINC_SOCKET_FIRED_02}: @p socket_fired() shall let all
 *   other processes wait on.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_SCHED_ARINC_SOCKET_FIRED_02}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_SOCKET_FIRED_01}: For each of the first
 *   @p nthreads_used elements of @p threads of the partition whose @p state is
 *   @p{POK_STATE_WAITING} and whose @p socket_ports has the bit @p{port},
 *   @p socket_fired() shall call @p thread_wake_up() once and then set its
 *   @p wait_result to @p{EOK}.
 *   @traced_from{HLRQ_SCHED_ARINC_SOCKET_FIRED_01}
 * - @llrid{LLRQ_SCHED_ARINC_SOCKET_FIRED_02}: For an element whose @p state is
 *   not @p{POK_STATE_WAITING}, or whose @p socket_ports has not the bit
 *   @p{port}, @p socket_fired() shall do nothing.
 *   @traced_from{HLRQ_SCHED_ARINC_SOCKET_FIRED_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_SOCKET_FIRED_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{part->nthreads_used},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SCHED_ARINC_SOCKET_FIRED_01},
 *    @llrref{LLRQ_SCHED_ARINC_SOCKET_FIRED_02}
 *    1. Set @p t to the address of @p{part->threads[i]}.
 *    2. If @p{t->state} is equal to @p{POK_STATE_WAITING} and
 *       @p{(t->socket_ports & (1U << port))} is not equal to @p{0U}:
 *       1. Call @p thread_wake_up() with the argument @p t.
 *          @llrref{LLRQ_SCHED_ARINC_SOCKET_FIRED_01}
 *       2. Set @p{t->wait_result} to @p{EOK}.
 *          @llrref{LLRQ_SCHED_ARINC_SOCKET_FIRED_01}
 *
 * @calls
 * - thread_wake_up()
 */
static void socket_fired(uint16_t port)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    for(uint32_t i = 0U; i < part->nthreads_used; i++)
    {
        pok_thread_t* t = &part->threads[i];

        if((t->state == POK_STATE_WAITING)
            && ((t->socket_ports & (1U << port)) != 0U))
        {
            thread_wake_up(t);
            t->wait_result = EOK;
        }
    }
}

/**
 * @funcname socket_room_fired
 *
 * @description
 * Wakes the processes of the current partition that wait for room in a port of
 * the sockets. They look at their ports again.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of the process}
 * @row{part, pok_partition_arinc_t *, The partition}
 * @row{t, pok_thread_t *, The process}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_01}: @p socket_room_fired() shall
 *   end the wait of each process of the partition that waits for room, with the
 *   result @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_01}
 * - @hlrid{HLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_02}: @p socket_room_fired() shall
 *   let all other processes wait on.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_02}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_01}: For each of the first
 *   @p nthreads_used elements of @p threads of the partition whose @p state is
 *   @p{POK_STATE_WAITING} and whose @p is_room_wanted is true,
 *   @p socket_room_fired() shall call @p thread_wake_up() once and then set its
 *   @p wait_result to @p{EOK}.
 *   @traced_from{HLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_01}
 * - @llrid{LLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_02}: For an element whose
 *   @p state is not @p{POK_STATE_WAITING}, or whose @p is_room_wanted is false,
 *   @p socket_room_fired() shall do nothing.
 *   @traced_from{HLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{part->nthreads_used},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_01},
 *    @llrref{LLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_02}
 *    1. Set @p t to the address of @p{part->threads[i]}.
 *    2. If @p{t->state} is equal to @p{POK_STATE_WAITING} and
 *       @p{t->is_room_wanted} is true:
 *       1. Call @p thread_wake_up() with the argument @p t.
 *          @llrref{LLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_01}
 *       2. Set @p{t->wait_result} to @p{EOK}.
 *          @llrref{LLRQ_SCHED_ARINC_SOCKET_ROOM_FIRED_01}
 *
 * @calls
 * - thread_wake_up()
 */
static void socket_room_fired(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    for(uint32_t i = 0U; i < part->nthreads_used; i++)
    {
        pok_thread_t* t = &part->threads[i];

        if((t->state == POK_STATE_WAITING) && t->is_room_wanted)
        {
            thread_wake_up(t);
            t->wait_result = EOK;
        }
    }
}

/**
 * @funcname do_nothing_func
 *
 * @description
 * The context of a partition when none of its threads can run: enables local
 * preemption and loops.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_DO_NOTHING_FUNC_01}: @p do_nothing_func() shall let
 *   the partition idle, with local preemption enabled so that events wake it,
 *   when none of its processes can run.
 *   @traced_from{SRQ_JET_SCHED_007}
 *   @traces_to{LLRQ_SCHED_ARINC_DO_NOTHING_FUNC_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_DO_NOTHING_FUNC_01}: @p do_nothing_func() shall
 *   call @p pok_preemption_local_enable() and then @p ja_inf_loop(), which does
 *   not return.
 *   @traced_from{HLRQ_SCHED_ARINC_DO_NOTHING_FUNC_01}
 *
 * @design
 * 1. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_SCHED_ARINC_DO_NOTHING_FUNC_01}
 * 2. Call @p ja_inf_loop(). @llrref{LLRQ_SCHED_ARINC_DO_NOTHING_FUNC_01}
 *
 * @calls
 * - pok_preemption_local_enable()
 * - ja_inf_loop()
 */
static void do_nothing_func(void)
{
    pok_preemption_local_enable();

    ja_inf_loop();
}

/**
 * @funcname select_thread
 *
 * @description
 * Selects a thread to run, and finds the thread that really runs: the one a
 * stopping thread waits for, or the owner of an msection that the thread is
 * entering.
 *
 * @params
 * @table
 * @row{selected_thread, pok_thread_t *, [in,out] The thread chosen, or NULL.}
 * @endtable
 *
 * @return The thread to run, or NULL for none.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{is_bad, pok_bool_t, Whether the owner is not a thread that can run}
 * @row{is_free, pok_bool_t, Whether the msection is free for the thread}
 * @row{n_attempts, int32_t, The number of owners followed at most}
 * @row{new_thread, pok_thread_t *, The thread to run}
 * @row{owner, pok_thread_id_t, The owner of the msection}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{waiting_section, msection_t *, The msection being entered}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_SELECT_THREAD_01}: If the scheduler selected a
 *   process, @p select_thread() shall return the process to run for it.
 *   @traced_from{SRQ_JET_THR_004}
 *   @traces_to{LLRQ_SCHED_ARINC_SELECT_THREAD_01,
 *     LLRQ_SCHED_ARINC_SELECT_THREAD_02, LLRQ_SCHED_ARINC_SELECT_THREAD_10}
 * - @hlrid{HLRQ_SCHED_ARINC_SELECT_THREAD_02}: @p select_thread() shall run, in
 *   place of a process that waits for the stop of another one, the process that
 *   it waits for.
 *   @traced_from{SRQ_JET_SYNC_005}
 *   @traces_to{LLRQ_SCHED_ARINC_SELECT_THREAD_04,
 *     LLRQ_SCHED_ARINC_SELECT_THREAD_05, LLRQ_SCHED_ARINC_SELECT_THREAD_10}
 * - @hlrid{HLRQ_SCHED_ARINC_SELECT_THREAD_03}: @p select_thread() shall run, in
 *   place of a process that enters a critical section owned by another process,
 *   the owner, and give the section to the entering process when it is free.
 *   @traced_from{SRQ_JET_SYNC_001, SRQ_JET_SYNC_006}
 *   @traces_to{LLRQ_SCHED_ARINC_SELECT_THREAD_06,
 *     LLRQ_SCHED_ARINC_SELECT_THREAD_07, LLRQ_SCHED_ARINC_SELECT_THREAD_08,
 *     LLRQ_SCHED_ARINC_SELECT_THREAD_09, LLRQ_SCHED_ARINC_SELECT_THREAD_10}
 * - @hlrid{HLRQ_SCHED_ARINC_SELECT_THREAD_04}: @p select_thread() shall give a
 *   critical section whose owner is not a created process other than the main
 *   one that can run, or whose chain of owners is longer than 5, to the process
 *   that enters it, and report it as an illegal request of that process.
 *   @traced_from{SRQ_JET_SYNC_001, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 * - @hlrid{HLRQ_SCHED_ARINC_SELECT_THREAD_05}: If the scheduler selected no
 *   process, @p select_thread() shall return @p NULL.
 *   @traced_from{SRQ_JET_THR_004}
 *   @traces_to{LLRQ_SCHED_ARINC_SELECT_THREAD_03}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_01}: @p select_thread() shall set
 *   @p thread_selected of the partition (@p{current_partition_arinc}) to
 *   @p selected_thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_01}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_02}: If and only if
 *   @p waiting_section of the partition is not NULL at entry,
 *   @p select_thread() shall set its @p msection_kernel_flags to 0 and
 *   @p waiting_section to NULL.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_01}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_03}: If @p selected_thread is NULL,
 *   @p select_thread() shall return NULL.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_05}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_04}: If @p donate_target of
 *   @p relations_stop of @p selected_thread is not NULL, @p select_thread()
 *   shall take that target as the thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_02}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_05}: If @p donate_target of
 *   @p relations_stop of @p selected_thread is NULL, @p select_thread() shall
 *   take @p selected_thread as the thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_02}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_06}: If @p msection_entering of the
 *   thread is not NULL and the @p owner of that section is
 *   @p{JET_THREAD_ID_NONE} or the index of the thread in @p threads of the
 *   partition, @p select_thread() shall set the @p owner to the index of the
 *   thread and @p msection_entering of the thread to NULL, and follow no
 *   further owner.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_03}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_07}: If @p msection_entering of the
 *   thread is not NULL, the @p owner of that section is the index of another
 *   thread, less than @p nthreads_used of the partition and greater than
 *   @p{POK_PARTITION_ARINC_MAIN_THREAD_ID}, whose @p state is
 *   @p{POK_STATE_RUNNABLE}, and fewer than 5 owners were followed,
 *   @p select_thread() shall take that thread (@p threads plus @p owner) in
 *   place of the thread, set @p waiting_section of the partition to the
 *   section, and go on in the same way with @p msection_entering of the new
 *   thread while it is not NULL.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_03}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_08}: If @p msection_entering of the
 *   thread first taken is NULL, @p select_thread() shall change the owner of no
 *   section.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_03}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_09}: If and only if
 *   @p waiting_section of the partition is then not NULL, @p select_thread()
 *   shall set its @p msection_kernel_flags to
 *   @p{MSECTION_KERNEL_FLAG_RESCHED_AFTER_LEAVE}.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_03}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_10}: @p select_thread() shall return
 *   the thread taken last.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_01,
 *     HLRQ_SCHED_ARINC_SELECT_THREAD_02, HLRQ_SCHED_ARINC_SELECT_THREAD_03}
 * - @llrid{LLRQ_SCHED_ARINC_SELECT_THREAD_11}: If @p msection_entering of the
 *   thread is not NULL, the @p owner of that section is neither
 *   @p{JET_THREAD_ID_NONE} nor the index of the thread, and the owner is not
 *   less than @p nthreads_used of the partition, or not greater than
 *   @p{POK_PARTITION_ARINC_MAIN_THREAD_ID}, or its @p state is not
 *   @p{POK_STATE_RUNNABLE}, or 5 owners were followed, @p select_thread() shall
 *   call @p pok_thread_emit_os_error() once with the thread, set @p is_event of
 *   the partition (@p flag_set()), set the @p owner to the index of the thread
 *   and @p msection_entering of the thread to NULL, and follow no further
 *   owner.
 *   @traced_from{HLRQ_SCHED_ARINC_SELECT_THREAD_04}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_01},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_02},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_03},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_04},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_05},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_08},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_09},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_10},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 * 2. Set @p{part->thread_selected} to @p selected_thread.
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_01}
 * 3. If @p{part->waiting_section} is not NULL:
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_02}
 *    1. Set @p{part->waiting_section->msection_kernel_flags} to @p 0.
 *    2. Set @p{part->waiting_section} to @p NULL.
 * 4. If @p selected_thread is NULL: @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_03}
 *    1. Return @p NULL.
 * 5. Set @p new_thread to @p selected_thread.
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_04},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_05}
 * 6. If @p{new_thread->relations_stop.donate_target} is not NULL:
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_04},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_05}
 *    1. Set @p new_thread to @p{new_thread->relations_stop.donate_target}.
 *       @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_04}
 * 7. Set @p waiting_section to @p{new_thread->msection_entering}.
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_08}
 * 8. If @p waiting_section is not NULL:
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_08},
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *    1. Set @p n_attempts to @p 5. @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07},
 *       @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *    2. Repeat the following while @p waiting_section is not NULL (at least
 *       once): @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *       @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07},
 *       @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *       1. Set @p owner to @p{waiting_section->owner}.
 *       2. Set @p is_free to @p{(owner == JET_THREAD_ID_NONE) ||}
 *          @p{(owner == (new_thread - part->threads))}.
 *          @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *          @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *       3. Set @p is_bad to @p{!is_free && ((owner >= part->nthreads_used) ||}
 *          @p{(owner <= POK_PARTITION_ARINC_MAIN_THREAD_ID) ||}
 *          @p{(part->threads[owner].state != POK_STATE_RUNNABLE) ||}
 *          @p{(n_attempts == 0))}. @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07},
 *          @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *       4. If @p is_free is true or @p is_bad is true:
 *          @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *          @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07},
 *          @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *          1. If @p is_bad is true: @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *             @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *             1. Call @p pok_thread_emit_os_error() with the argument
 *                @p new_thread. @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *             2. Use the macro @p flag_set() with the argument
 *                @p{part->base_part.is_event}.
 *                @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *          2. Set @p{waiting_section->owner} to
 *             @p{(new_thread - part->threads)}.
 *             @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *             @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *          3. Set @p{new_thread->msection_entering} to @p NULL.
 *             @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *             @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *          4. Leave the loop. @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_06},
 *             @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_11}
 *       5. Set @p new_thread to @p{part->threads + owner}.
 *          @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07}
 *       6. Set @p{part->waiting_section} to @p waiting_section.
 *          @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07}
 *       7. Set @p waiting_section to @p{new_thread->msection_entering}.
 *          @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07}
 *       8. Decrement @p n_attempts. @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_07}
 * 9. If @p{part->waiting_section} is not NULL:
 *    @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_09}
 *    1. Set @p{part->waiting_section->msection_kernel_flags} to
 *       @p{MSECTION_KERNEL_FLAG_RESCHED_AFTER_LEAVE}.
 * 10. Return @p new_thread. @llrref{LLRQ_SCHED_ARINC_SELECT_THREAD_10}
 *
 * @calls
 * - pok_thread_emit_os_error()
 */
static pok_thread_t* select_thread(pok_thread_t* selected_thread)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    part->thread_selected = selected_thread;
    if(part->waiting_section != NULL)
    {
        // Clear waiting section for possibly set it after.
        part->waiting_section->msection_kernel_flags = 0;
        part->waiting_section = NULL;
    }

    if(selected_thread == NULL) {
        return NULL;
    }

    pok_thread_t* new_thread = selected_thread;

    if(new_thread->relations_stop.donate_target != NULL)
    {
        /* We should wait for other thread to stop. */
        new_thread = new_thread->relations_stop.donate_target;
    }

    // Check that given thread is able to continue.
    msection_t* waiting_section = new_thread->msection_entering;
    if(waiting_section != NULL)
    {
        /* Limit number of attempts to determine current thread. TODO: this should be configurable constant. */
        int32_t n_attempts = 5;

        do {
            pok_thread_id_t owner = waiting_section->owner;
            pok_bool_t is_free = (owner == JET_THREAD_ID_NONE)
               || (owner == (new_thread - part->threads));

            /*
             * The owner must be a created thread other than the main one
             * (contention on msection is possible only in NORMAL mode, when
             * main thread is not executed) that can run, and the owners must
             * end within n_attempts. Otherwise the section is inconsistent:
             * the entering thread gets it, and the error is reported.
             */
            pok_bool_t is_bad = !is_free
               && ((owner >= part->nthreads_used)
                   || (owner <= POK_PARTITION_ARINC_MAIN_THREAD_ID)
                   || (part->threads[owner].state != POK_STATE_RUNNABLE)
                   || (n_attempts == 0));

            if(is_free || is_bad)
            {
                if(is_bad)
                {
                    pok_thread_emit_os_error(new_thread);
                    // Choose again at once (the error handler may run now).
                    flag_set(part->base_part.is_event);
                }
                waiting_section->owner = (new_thread - part->threads);
                new_thread->msection_entering = NULL;
                break;
            }

            new_thread = part->threads + owner;
            // TODO: other consistency checks
            part->waiting_section = waiting_section;

            waiting_section = new_thread->msection_entering;

            n_attempts--;

        } while(waiting_section != NULL);
    }

    if(part->waiting_section != NULL)
    {
        part->waiting_section->msection_kernel_flags = MSECTION_KERNEL_FLAG_RESCHED_AFTER_LEAVE;
    }

    return new_thread;
}

// The end of a time slice: its event calls it (set_slice()).
static void slice_over(uint16_t handler_id);

/**
 * @funcname set_slice
 *
 * @description
 * Arranges the end of the time slice of the process that runs next: an event of
 * the partition for the time at which the process will have used the rest of
 * its slice, if nothing interrupts it. Its processor time has to be counted up
 * to now.
 *
 * @params
 * @table
 * @row{t, const pok_thread_t *, [in] The process, or NULL if none runs.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_SET_SLICE_01}: If the process that runs next has
 *   time slices, @p set_slice() shall let the partition decide again when this
 *   process has run for the rest of its time slice.
 *   @traced_from{SRQ_JET_THR_026, SRQ_JET_THR_027}
 *   @traces_to{LLRQ_SCHED_ARINC_SET_SLICE_01}
 * - @hlrid{HLRQ_SCHED_ARINC_SET_SLICE_02}: If no process runs next, or one
 *   without time slices, @p set_slice() shall arrange no end of a time slice.
 *   @traced_from{SRQ_JET_THR_026}
 *   @traces_to{LLRQ_SCHED_ARINC_SET_SLICE_02}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_SET_SLICE_01}: If @p t is not NULL and its
 *   @p is_round_robin is true, @p set_slice() shall call @p delayed_event_add()
 *   once with @p partition_delayed_events and @p slice_event of the partition,
 *   the result of @p jet_system_time() plus @p slice_end of @p t minus its
 *   @p cpu_time, the index of @p t and @p{slice_over}, and then set @p is_event
 *   of the base partition to true, so that @p sched_arinc() sets the timer.
 *   @traced_from{HLRQ_SCHED_ARINC_SET_SLICE_01}
 * - @llrid{LLRQ_SCHED_ARINC_SET_SLICE_02}: If @p t is NULL or its
 *   @p is_round_robin is false, @p set_slice() shall call
 *   @p delayed_event_remove() once with @p partition_delayed_events and
 *   @p slice_event of the partition.
 *   @traced_from{HLRQ_SCHED_ARINC_SET_SLICE_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_SET_SLICE_01},
 *    @llrref{LLRQ_SCHED_ARINC_SET_SLICE_02}
 * 2. If @p t is not NULL and @p{t->is_round_robin} is true:
 *    @llrref{LLRQ_SCHED_ARINC_SET_SLICE_01}
 *    1. Call @p delayed_event_add() with the arguments the address of
 *       @p{part->partition_delayed_events}, the address of
 *       @p{part->slice_event},
 *       @p{jet_system_time() + (t->slice_end - t->cpu_time)},
 *       @p{t - part->threads} and the address of @p{slice_over}.
 *    2. Set @p{part->base_part.is_event} to true.
 * 3. Otherwise: @llrref{LLRQ_SCHED_ARINC_SET_SLICE_02}
 *    1. Call @p delayed_event_remove() with the arguments the address of
 *       @p{part->partition_delayed_events} and the address of
 *       @p{part->slice_event}.
 *
 * @calls
 * - ja_system_time()
 * - delayed_event_add()
 * - delayed_event_remove()
 */
static void set_slice(const pok_thread_t* t)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    if((t != NULL) && t->is_round_robin) {
        delayed_event_add(&part->partition_delayed_events, &part->slice_event,
            jet_system_time() + (t->slice_end - t->cpu_time),
            t - part->threads, &slice_over);
        // sched_arinc() goes through the events again and sets the timer.
        flag_set(part->base_part.is_event);
    }
    else {
        delayed_event_remove(&part->partition_delayed_events,
            &part->slice_event);
    }
}

/**
 * @funcname slice_over
 *
 * @description
 * The event for the end of the time slice of the current process
 * (@p set_slice()). If other partitions have run in the meantime, a rest of the
 * slice is left: only the processor time counts.
 *
 * @params
 * @table
 * @row{handler_id, uint16_t, [in] The index of the process.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, pok_thread_t *, The process}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_SLICE_OVER_01}: If the process has used its time
 *   slice, @p slice_over() shall put it behind the other ready processes of its
 *   priority, with a new time slice.
 *   @traced_from{SRQ_JET_THR_026}
 *   @traces_to{LLRQ_SCHED_ARINC_SLICE_OVER_01, LLRQ_SCHED_ARINC_SLICE_OVER_02}
 * - @hlrid{HLRQ_SCHED_ARINC_SLICE_OVER_02}: If the process has not used its
 *   time slice yet, because other partitions had the processor, @p slice_over()
 *   shall let it run for the rest of it.
 *   @traced_from{SRQ_JET_THR_027}
 *   @traces_to{LLRQ_SCHED_ARINC_SLICE_OVER_01, LLRQ_SCHED_ARINC_SLICE_OVER_03}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_SLICE_OVER_01}: @p slice_over() shall call
 *   @p count_cpu_time() once before it looks at @p cpu_time of the thread with
 *   the index @p handler_id.
 *   @traced_from{HLRQ_SCHED_ARINC_SLICE_OVER_01,
 *     HLRQ_SCHED_ARINC_SLICE_OVER_02}
 * - @llrid{LLRQ_SCHED_ARINC_SLICE_OVER_02}: If @p cpu_time of this thread is
 *   not less than its @p slice_end, @p slice_over() shall call
 *   @p thread_yield() once with the thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SLICE_OVER_01}
 * - @llrid{LLRQ_SCHED_ARINC_SLICE_OVER_03}: If @p cpu_time of this thread is
 *   less than its @p slice_end, @p slice_over() shall call @p set_slice() once
 *   with the thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SLICE_OVER_02}
 *
 * @design
 * 1. Set @p t to the address of
 *    @p{current_partition_arinc->threads[handler_id]}.
 *    @llrref{LLRQ_SCHED_ARINC_SLICE_OVER_01}
 * 2. Call @p count_cpu_time(). @llrref{LLRQ_SCHED_ARINC_SLICE_OVER_01}
 * 3. If @p{t->cpu_time} is less than @p{t->slice_end}:
 *    @llrref{LLRQ_SCHED_ARINC_SLICE_OVER_03}
 *    1. Call @p set_slice() with the argument @p t.
 * 4. Otherwise: @llrref{LLRQ_SCHED_ARINC_SLICE_OVER_02}
 *    1. Call @p thread_yield() with the argument @p t.
 *
 * @calls
 * - count_cpu_time()
 * - set_slice()
 * - thread_yield()
 */
static void slice_over(uint16_t handler_id)
{
    pok_thread_t* t = &current_partition_arinc->threads[handler_id];

    count_cpu_time();
    if(t->cpu_time < t->slice_end) {
        // Another partition has had the processor: a rest is left.
        set_slice(t);
    }
    else {
        thread_yield(t);
    }
}

/**
 * @funcname sched_arinc
 *
 * @description
 * The scheduler of the current partition: handles its events and timers, then,
 * if a recheck was asked for, chooses the thread to run and switches to it.
 * Called with local preemption disabled.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{calendar_start, const pok_time_t, The calendar time at the start of the
 *   module}
 * @row{event, jet_partition_event_t, An event of the partition}
 * @row{new_sp, jet_context_t *, The context to run}
 * @row{new_thread, pok_thread_t *, The thread to run}
 * @row{old_sp, jet_context_t **, Where the old context is saved}
 * @row{old_thread, pok_thread_t *, The thread that ran}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{recheck, pok_bool_t, Whether the events must be handled again}
 * @row{time_now, pok_time_t, The current time}
 * @row{timer_new, pok_time_t, The time of the next delayed event}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_01}: @p sched_arinc() shall handle the
 *   events of the current partition: its delayed events whose time has come and
 *   the events of its queuing ports, and set the timer of the partition to the
 *   time of its next delayed event.
 *   @traced_from{SRQ_JET_SCHED_005, SRQ_JET_TIME_008}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_01,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_02, LLRQ_SCHED_ARINC_SCHED_ARINC_03,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_04, LLRQ_SCHED_ARINC_SCHED_ARINC_05,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_06, LLRQ_SCHED_ARINC_SCHED_ARINC_07,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_08, LLRQ_SCHED_ARINC_SCHED_ARINC_34,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_35}
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_02}: @p sched_arinc() shall, when asked
 *   to choose again, run the first eligible process (the highest priority, the
 *   longest ready) of the partition in @p{NORMAL} mode, the process that holds
 *   the lock while preemption is locked, and the main process in an
 *   initialization mode.
 *   @traced_from{SRQ_JET_THR_004, SRQ_JET_THR_005, SRQ_JET_PART_017}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_09,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_11, LLRQ_SCHED_ARINC_SCHED_ARINC_12,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_15, LLRQ_SCHED_ARINC_SCHED_ARINC_16,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_17, LLRQ_SCHED_ARINC_SCHED_ARINC_18}
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_03}: @p sched_arinc() shall run the
 *   error handler before any other process while it runs or errors wait for it,
 *   starting it afresh when errors wait.
 *   @traced_from{SRQ_JET_HM_005}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_10,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_13, LLRQ_SCHED_ARINC_SCHED_ARINC_14,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_19, LLRQ_SCHED_ARINC_SCHED_ARINC_20}
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_04}: @p sched_arinc() shall run the
 *   idle context of the partition when no process can run.
 *   @traced_from{SRQ_JET_SCHED_007}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_24,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_25}
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_05}: @p sched_arinc() shall switch from
 *   the context of the old process to that of the new one, keeping each one's
 *   context, user registers and floating point store.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_THR_023}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_19,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_20, LLRQ_SCHED_ARINC_SCHED_ARINC_21,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_22, LLRQ_SCHED_ARINC_SCHED_ARINC_23,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_26, LLRQ_SCHED_ARINC_SCHED_ARINC_27,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_28, LLRQ_SCHED_ARINC_SCHED_ARINC_29}
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_06}: When it chooses the process to
 *   run, @p sched_arinc() shall count the time until then as processor time of
 *   the process that has run.
 *   @traced_from{SRQ_JET_TIME_010}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_30}
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_07}: When it chooses the process to
 *   run, @p sched_arinc() shall let the rest of the time slice of this process,
 *   if it has time slices, begin at this time.
 *   @traced_from{SRQ_JET_THR_026, SRQ_JET_THR_027}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_31}
 * - @hlrid{HLRQ_SCHED_ARINC_SCHED_ARINC_08}: If a partition has set the
 *   calendar time, @p sched_arinc() shall work out again when the waits of the
 *   processes of the current partition end, before it handles its delayed
 *   events.
 *   @traced_from{SRQ_JET_TIME_016}
 *   @traces_to{LLRQ_SCHED_ARINC_SCHED_ARINC_32,
 *     LLRQ_SCHED_ARINC_SCHED_ARINC_33}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_01}: If @p flag_test_and_reset()
 *   returns true for @p is_event of the partition
 *   (@p{current_partition_arinc}), @p sched_arinc() shall take the events of
 *   the partition with @p pok_partition_get_event() until it returns false.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_02}: For an event of the type
 *   @p{JET_PARTITION_EVENT_TYPE_TIMER}, @p sched_arinc() shall call
 *   @p delayed_event_queue_check() with the delayed events of the partition
 *   (@p partition_delayed_events) and the result of @p jet_system_time().
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_03}: For an event of the type
 *   @p{JET_PARTITION_EVENT_TYPE_PORT_SEND_AVAILABLE} or
 *   @p{JET_PARTITION_EVENT_TYPE_PORT_RECEIVE_AVAILABLE}, @p sched_arinc() shall
 *   call @p port_queuing_fired() with the element @p handler_id of the event of
 *   @p ports_queuing of the partition.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_34}: For an event of the type
 *   @p{JET_PARTITION_EVENT_TYPE_SOCKET}, @p sched_arinc() shall call
 *   @p socket_fired() with @p handler_id of the event.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_35}: For an event of the type
 *   @p{JET_PARTITION_EVENT_TYPE_SOCKET_ROOM}, @p sched_arinc() shall call
 *   @p socket_room_fired() once.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_04}: For an event of another type,
 *   @p sched_arinc() shall call @p pok_assertion_fail() (@p unreachable()).
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_05}: If @p flag_test_and_reset()
 *   returns false for @p is_event, @p sched_arinc() shall not call
 *   @p pok_partition_get_event().
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_06}: @p sched_arinc() shall then call
 *   @p pok_partition_set_timer() with the base partition and the result of
 *   @p delayed_event_queue_get_check_time() for the delayed events.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_07}: If that time is not 0 and the
 *   result of @p jet_system_time() is not less than it, @p sched_arinc() shall
 *   call @p delayed_event_queue_check() with the delayed events and that
 *   result, and then handle the events and the timer again.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_08}: If that time is 0, or the result
 *   of @p jet_system_time() is less than it, @p sched_arinc() shall go on
 *   without handling the events and the timer again.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_01}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_09}: If @p flag_test_and_reset() then
 *   returns false for @p sched_local_recheck_needed of the partition,
 *   @p sched_arinc() shall return without choosing a thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_02}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_10}: @p sched_arinc() shall set
 *   @p is_error_handler of the base partition to @p{FALSE} before it chooses a
 *   thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_03}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_11}: If @p mode of the partition is not
 *   @p{POK_PARTITION_MODE_NORMAL} and @p state of the main thread
 *   (@p{threads[POK_PARTITION_ARINC_MAIN_THREAD_ID]}) is not
 *   @p{POK_STATE_STOPPED}, @p sched_arinc() shall choose the main thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_02}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_12}: If @p mode of the partition is not
 *   @p{POK_PARTITION_MODE_NORMAL} and @p state of the main thread is
 *   @p{POK_STATE_STOPPED}, @p sched_arinc() shall choose no thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_02}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_13}: With @p{POK_NEEDS_ERROR_HANDLING},
 *   if @p mode is @p{POK_PARTITION_MODE_NORMAL}, @p thread_error of the
 *   partition is not NULL and its @p state is not @p{POK_STATE_STOPPED},
 *   @p sched_arinc() shall choose @p thread_error and set @p is_error_handler
 *   to @p{TRUE}.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_03}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_14}: With @p{POK_NEEDS_ERROR_HANDLING},
 *   if @p mode is @p{POK_PARTITION_MODE_NORMAL}, @p thread_error is NULL or
 *   stopped, and @p list_empty() returns false for @p error_list of the
 *   partition, @p sched_arinc() shall set @p priority of @p thread_error to its
 *   @p base_priority, its @p sp to NULL and its @p state to
 *   @p{POK_STATE_RUNNABLE}, set @p is_error_handler to @p{TRUE}, and choose
 *   @p thread_error.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_03}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_15}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL}, the error thread is not chosen as above and
 *   @p lock_level of the partition is not 0, @p sched_arinc() shall choose
 *   @p thread_locked of the partition.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_02}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_16}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL}, the error thread is not chosen,
 *   @p lock_level is 0 and @p list_empty() returns false for
 *   @p eligible_threads of the partition, @p sched_arinc() shall choose the
 *   first thread of @p eligible_threads.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_02}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_17}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL}, the error thread is not chosen,
 *   @p lock_level is 0 and @p list_empty() returns true for
 *   @p eligible_threads, @p sched_arinc() shall choose no thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_02}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_18}: @p sched_arinc() shall call
 *   @p select_thread() once with the thread chosen (or NULL) and take its
 *   result as the new thread.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_02}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_19}: If the new thread is
 *   @p thread_current of the partition, and it is NULL or its @p sp is not
 *   NULL, @p sched_arinc() shall return without a context switch.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_03,
 *     HLRQ_SCHED_ARINC_SCHED_ARINC_05}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_20}: If the new thread is
 *   @p thread_current, is not NULL and its @p sp is NULL, @p sched_arinc()
 *   shall set its @p entry_sp_user to NULL (with @p{POK_NEEDS_GDB}) and call
 *   @p ja_context_restart_and_save() with its @p initial_sp,
 *   @p{thread_start_func} and the address of its @p sp.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_03,
 *     HLRQ_SCHED_ARINC_SCHED_ARINC_05}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_30}: @p sched_arinc() shall call
 *   @p count_cpu_time() once after @p select_thread().
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_06}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_31}: @p sched_arinc() shall then call
 *   @p set_slice() once with the new thread, before it looks whether this is
 *   @p thread_current of the partition.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_07}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_32}: If @p calendar_start of the
 *   partition is not equal to the result of @p jet_calendar_start(),
 *   @p sched_arinc() shall set it to this result and call
 *   @p thread_calendar_changed() once, each time before it looks at @p is_event
 *   of the partition.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_08}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_33}: If both are equal,
 *   @p sched_arinc() shall not call @p thread_calendar_changed().
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_08}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_21}: @p sched_arinc() shall set
 *   @p thread_current of the partition to the new thread, and
 *   @p current_thread_id of the shared data of the partition (@p kshd) to the
 *   index of the new thread if and only if it is not NULL.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_05}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_22}: If the new thread is not NULL and
 *   its @p sp is NULL, @p sched_arinc() shall set its @p sp to the result of
 *   @p ja_context_init() for its @p initial_sp and @p{thread_start_func}, and
 *   take that as the new context.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_05}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_23}: If the new thread is not NULL and
 *   its @p sp is not NULL, @p sched_arinc() shall take its @p sp as the new
 *   context.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_05}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_24}: If the new thread is NULL and
 *   @p idle_sp of the partition is NULL, @p sched_arinc() shall set @p idle_sp
 *   to the result of @p ja_context_init() for @p initial_sp of the base
 *   partition and @p{do_nothing_func}, and take that as the new context.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_04}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_25}: If the new thread is NULL and
 *   @p idle_sp of the partition is not NULL, @p sched_arinc() shall take
 *   @p idle_sp as the new context.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_04}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_26}: With @p{POK_NEEDS_GDB}, if and
 *   only if the old thread (@p thread_current before the choice) is not NULL
 *   and @p entry_sp_user of the base partition is not NULL, @p sched_arinc()
 *   shall set @p entry_sp_user of the old thread to it and @p entry_sp_user of
 *   the base partition to NULL, before the switch.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_05}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_27}: If and only if the new thread is
 *   not NULL, @p sched_arinc() shall set @p fp_store_current of the base
 *   partition to @p fp_store of the new thread, before the switch.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_05}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_28}: If the context saved for the old
 *   thread (its @p sp, or @p idle_sp of the partition if there was no old
 *   thread) is not NULL, @p sched_arinc() shall call @p ja_context_switch()
 *   with the address of that saved context and the new context.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_05}
 * - @llrid{LLRQ_SCHED_ARINC_SCHED_ARINC_29}: If the context saved for the old
 *   thread is NULL, @p sched_arinc() shall call @p ja_context_jump() with the
 *   new context.
 *   @traced_from{HLRQ_SCHED_ARINC_SCHED_ARINC_05}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_01},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_06},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_09},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_10},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_21}
 * 2. Repeat the following while @p recheck is true (at least once):
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_01},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_02},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_03},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_04},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_05},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_06},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_07},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_08},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_32},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_33}
 *    1. Set @p recheck to @p{FALSE}. @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_07},
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_08}
 *    2. Set @p calendar_start to @p jet_calendar_start().
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_32},
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_33}
 *    3. If @p{part->calendar_start} is not equal to @p calendar_start:
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_32},
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_33}
 *       1. Set @p{part->calendar_start} to @p calendar_start.
 *          @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_32}
 *       2. Call @p thread_calendar_changed().
 *          @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_32}
 *    4. If @p{flag_test_and_reset(&part->base_part.is_event)} is true:
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_01},
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_05}
 *       1. While @p{pok_partition_get_event(&event)} is true:
 *          @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_01}
 *          1. Depending on @p{event.event_type}:
 *             @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_02},
 *             @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_03},
 *             @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_04}
 *             1. Case @p{JET_PARTITION_EVENT_TYPE_TIMER}:
 *                @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_02}
 *                1. Call @p delayed_event_queue_check() with the arguments the
 *                   address of @p{part->partition_delayed_events} and
 *                   @p jet_system_time().
 *                2. Leave the switch.
 *             2. Case @p{JET_PARTITION_EVENT_TYPE_PORT_SEND_AVAILABLE} or
 *                @p{JET_PARTITION_EVENT_TYPE_PORT_RECEIVE_AVAILABLE}:
 *                @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_03}
 *                1. Call @p port_queuing_fired() with the address of
 *                   @p{part->ports_queuing[event.handler_id]}.
 *                2. Leave the switch.
 *             3. Case @p{JET_PARTITION_EVENT_TYPE_SOCKET}:
 *                @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_34}
 *                1. Call @p socket_fired() with the argument
 *                   @p{event.handler_id}.
 *                2. Leave the switch.
 *             4. Case @p{JET_PARTITION_EVENT_TYPE_SOCKET_ROOM}:
 *                @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_35}
 *                1. Call @p socket_room_fired().
 *                2. Leave the switch.
 *             5. Otherwise (default): @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_04}
 *                1. Use the macro @p unreachable().
 *                2. Leave the switch.
 *    5. Call @p delayed_event_queue_get_check_time() with the address of
 *       @p{part->partition_delayed_events}, and store the result in
 *       @p timer_new. @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_06}
 *    6. Call @p pok_partition_set_timer() with the arguments the address of
 *       @p{part->base_part} and @p timer_new.
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_06}
 *    7. If @p timer_new is not equal to @p 0:
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_07},
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_08}
 *       1. Set @p time_now to @p jet_system_time().
 *       2. If @p time_now is greater than or equal to @p{timer_new}:
 *          1. Call @p delayed_event_queue_check() with the arguments the
 *             address of @p{part->partition_delayed_events} and @p time_now.
 *             @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_07}
 *          2. Set @p recheck to @p{TRUE}.
 *             @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_07}
 * 3. If @p{flag_test_and_reset(&part->sched_local_recheck_needed)} is false:
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_09}
 *    1. Return.
 * 4. Set @p{part->base_part.is_error_handler} to @p{FALSE}.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_10}
 * 5. Set @p old_thread to @p{part->thread_current}.
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_21},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_26},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_28},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_29}
 * 6. If @p{part->mode} is not equal to @p{POK_PARTITION_MODE_NORMAL}:
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_11},
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_12}
 *    1. Set @p new_thread to the address of
 *       @p{part->threads[POK_PARTITION_ARINC_MAIN_THREAD_ID]}.
 *    2. If @p{new_thread->state} is equal to @p{POK_STATE_STOPPED}:
 *       @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_12}
 *       1. Set @p new_thread to @p NULL.
 * 7. Otherwise, if @p{part->thread_error} is not NULL and
 *    @p{part->thread_error->state} is not equal to @p{POK_STATE_STOPPED}:
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_13}
 *    1. Set @p new_thread to @p{part->thread_error}.
 *    2. Set @p{part->base_part.is_error_handler} to @p{TRUE}.
 * 8. Otherwise, if @p{list_empty(&part->error_list)} is false:
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_14}
 *    1. Set @p new_thread to @p{part->thread_error}.
 *    2. Set @p{new_thread->priority} to @p{new_thread->base_priority}.
 *    3. Set @p{new_thread->sp} to @p NULL.
 *    4. Set @p{new_thread->state} to @p{POK_STATE_RUNNABLE}.
 *    5. Set @p{part->base_part.is_error_handler} to @p{TRUE}.
 * 9. Otherwise, if @p{part->lock_level} is not equal to @p{0U}:
 *    @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_15}
 *    1. Set @p new_thread to @p{part->thread_locked}.
 * 10. Otherwise, if @p{list_empty(&part->eligible_threads)} is false:
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_16}
 *     1. Set @p new_thread to
 *        @p{list_first_entry(&part->eligible_threads, pok_thread_t,}
 *        @p{eligible_elem)}.
 * 11. Otherwise: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_17}
 *     1. Set @p new_thread to @p NULL.
 * 12. Call @p select_thread() with the argument @p new_thread, and store the
 *     result in @p new_thread. @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_18}
 * 13. Call @p count_cpu_time(). @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_30}
 * 14. Call @p set_slice() with the argument @p new_thread.
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_31}
 * 15. If @p new_thread is equal to @p{old_thread}:
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_19},
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_20}
 *     1. If @p new_thread is NULL: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_19}
 *        1. Return.
 *     2. If @p{new_thread->sp} is not NULL:
 *        @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_19}
 *        1. Return.
 *     3. Set @p{new_thread->entry_sp_user} to @p NULL.
 *        @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_20}
 *     4. Call @p ja_context_restart_and_save() with the arguments
 *        @p{new_thread->initial_sp}, the address of @p{thread_start_func} and
 *        the address of @p{new_thread->sp}.
 *        @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_20}
 * 16. Set @p{part->thread_current} to @p new_thread.
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_21}
 * 17. If @p new_thread is not NULL: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_21}
 *     1. Set @p{part->kshd->current_thread_id} to
 *        @p{new_thread - part->threads}.
 * 18. If @p old_thread is not NULL: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_28},
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_29}
 *     1. Set @p old_sp to the address of @p{old_thread->sp}.
 * 19. Otherwise: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_28},
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_29}
 *     1. Set @p old_sp to the address of @p{part->idle_sp}.
 * 20. If @p new_thread is not NULL: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_22},
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_23}
 *     1. Set @p new_sp to @p{new_thread->sp}.
 *     2. If @p new_sp is NULL: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_22}
 *        1. Call @p ja_context_init() with the arguments
 *           @p{new_thread->initial_sp} and the address of
 *           @p{thread_start_func}, and store the result in @p new_sp.
 *        2. Set @p{new_thread->sp} to @p new_sp.
 * 21. Otherwise: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_24},
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_25}
 *     1. Set @p new_sp to @p{part->idle_sp}.
 *     2. If @p new_sp is NULL: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_24}
 *        1. Call @p ja_context_init() with the arguments
 *           @p{part->base_part.initial_sp} and the address of
 *           @p{do_nothing_func}, and store the result in @p new_sp.
 *        2. Set @p{part->idle_sp} to @p new_sp.
 * 22. If the value at @p old_sp is NULL:
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_28},
 *     @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_29}
 *     1. Set @p old_sp to @p NULL. @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_29}
 * 23. If @p old_thread is not NULL and @p{part->base_part.entry_sp_user} is not
 *     NULL: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_26}
 *     1. Set @p{old_thread->entry_sp_user} to
 *        @p{part->base_part.entry_sp_user}.
 *     2. Set @p{part->base_part.entry_sp_user} to @p NULL.
 * 24. If @p new_thread is not NULL: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_27}
 *     1. Set @p{part->base_part.fp_store_current} to @p{new_thread->fp_store}.
 * 25. If @p old_sp is not NULL: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_28}
 *     1. Call @p ja_context_switch() with the arguments @p old_sp and
 *        @p new_sp.
 * 26. Otherwise: @llrref{LLRQ_SCHED_ARINC_SCHED_ARINC_29}
 *     1. Call @p ja_context_jump() with the argument @p new_sp.
 *
 * @calls
 * - flag_test_and_reset()
 * - pok_partition_get_event()
 * - delayed_event_queue_check()
 * - ja_system_time()
 * - port_queuing_fired()
 * - socket_fired()
 * - socket_room_fired()
 * - pok_assertion_fail()
 * - delayed_event_queue_get_check_time()
 * - pok_partition_set_timer()
 * - list_empty()
 * - select_thread()
 * - count_cpu_time()
 * - set_slice()
 * - ja_context_restart_and_save()
 * - ja_context_init()
 * - ja_context_switch()
 * - ja_context_jump()
 */
static void sched_arinc(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    pok_bool_t recheck;

    do {
        recheck = FALSE;
        /*
         * If a partition has set the calendar time, this comes first: an event
         * of the timer may be for a time that hasn't come any more.
         */
        const pok_time_t calendar_start = jet_calendar_start();
        if(part->calendar_start != calendar_start)
        {
            part->calendar_start = calendar_start;
            thread_calendar_changed();
        }
        if(flag_test_and_reset(&part->base_part.is_event))
        {
            jet_partition_event_t event;

            while(pok_partition_get_event(&event))
            {
                switch(event.event_type) {
                    case JET_PARTITION_EVENT_TYPE_TIMER:
                        delayed_event_queue_check(
                            &part->partition_delayed_events, jet_system_time());
                        break;
                    case JET_PARTITION_EVENT_TYPE_PORT_SEND_AVAILABLE:
                    case JET_PARTITION_EVENT_TYPE_PORT_RECEIVE_AVAILABLE:
                        port_queuing_fired(
                            &part->ports_queuing[event.handler_id]);
                        break;
                    case JET_PARTITION_EVENT_TYPE_SOCKET:
                        socket_fired(event.handler_id);
                        break;
                    case JET_PARTITION_EVENT_TYPE_SOCKET_ROOM:
                        socket_room_fired();
                        break;
                    default:
                        unreachable();
                        break;
                }
            }
        }

        // Update timer.
        pok_time_t timer_new = delayed_event_queue_get_check_time(
            &part->partition_delayed_events);

        pok_partition_set_timer(&part->base_part, timer_new);

        if(timer_new != 0) {
            /* 
             * Check wether timer is not expired before we set it.
             * 
             * Such a way we eliminate consiquenses of possible race between
             * setting the timer and checking it in the global scheduler.
             */
            pok_time_t time_now = jet_system_time();
            if(time_now >= timer_new) {
                // Recheck delayed events.
                delayed_event_queue_check(&part->partition_delayed_events,
                                          time_now);
                // Need to redrain events before setting timer again.
                recheck = TRUE;
            }
        }
    } while(recheck);

    if(!flag_test_and_reset(&part->sched_local_recheck_needed)) {
        return;
    }

    part->base_part.is_error_handler = FALSE; // Will be set if needed.

    pok_thread_t* old_thread = part->thread_current;
    pok_thread_t* new_thread;

    assert(part->mode != POK_PARTITION_MODE_IDLE); // Idle mode is implemented via function with preemption disabled.

    if(part->mode != POK_PARTITION_MODE_NORMAL)
    {
        new_thread = &part->threads[POK_PARTITION_ARINC_MAIN_THREAD_ID];
        if(new_thread->state == POK_STATE_STOPPED)
        {
            /*
             * Stopped main thread means that partition can do nothing.
             * 
             * But ARINC doesn't specify this state as IDLE.
             * 
             * So we treat this case as general "none of the threads are ready now".
             */
            new_thread = NULL;
        }
    }
#ifdef POK_NEEDS_ERROR_HANDLING
    else if((part->thread_error != NULL)
            && (part->thread_error->state != POK_STATE_STOPPED))
    {
        // Continue error handler
        new_thread = part->thread_error;
        part->base_part.is_error_handler = TRUE;
    }
    else if(!list_empty(&part->error_list))
    {
        // Start error handler (aperiodic, no timeout).
        new_thread = part->thread_error;

        new_thread->priority = new_thread->base_priority;
        new_thread->sp = NULL;

        new_thread->state = POK_STATE_RUNNABLE;

        part->base_part.is_error_handler = TRUE;
    }
#endif
    else if(part->lock_level != 0U)
    {
        new_thread = part->thread_locked;
    }
    else if(!list_empty(&part->eligible_threads))
    {
        new_thread = list_first_entry(&part->eligible_threads,
            pok_thread_t, eligible_elem);
    }
    else
    {
        new_thread = NULL;
    }

    new_thread = select_thread(new_thread);

    count_cpu_time(); // The time until now is that of the old thread.
    set_slice(new_thread);

    if(new_thread == old_thread)
    {
        if(new_thread == NULL) {
            return; // "do_nothing" continues
        }

        if(new_thread->sp != NULL) {
            return; // Thread continues its execution.
        }

        /* 
         * None common thread can restart itself: someone *other* should
         * call START function for it.
         * 
         * The only exception is error handler: If it calls STOP and
         * error list is not empty, error handler is automatically restarted.
         */
        assert(new_thread == part->thread_error);

#ifdef POK_NEEDS_GDB
        new_thread->entry_sp_user = NULL;
#endif
        jet_context_restart_and_save(new_thread->initial_sp,
            &thread_start_func, &new_thread->sp);
    }

    // Switch between different threads
    part->thread_current = new_thread;
    // Update kernel shared data
    if(new_thread != NULL) {
        part->kshd->current_thread_id = new_thread - part->threads;
    }

    jet_context_t** old_sp;
    jet_context_t* new_sp;

    if(old_thread != NULL) {
        old_sp = &old_thread->sp;
    } else {
        old_sp = &part->idle_sp;
    }

    if(new_thread != NULL)
    {
        new_sp = new_thread->sp;
        if(new_sp == NULL)
        {
            new_sp = jet_context_init(new_thread->initial_sp,
                &thread_start_func);
            new_thread->sp = new_sp;
        }
    }
    else
    {
        // New thread is "do_nothing"
        new_sp = part->idle_sp;
        if(new_sp == NULL)
        {
            new_sp = jet_context_init(part->base_part.initial_sp,
                &do_nothing_func);
            part->idle_sp = new_sp;
        }
    }

    /*
     * If old_thread->sp is 0, this should be processed upon
     * returning to given thread, not now.
     */
    if(*old_sp == NULL) {
        old_sp = NULL;
    }

#ifdef POK_NEEDS_GDB
    if((old_thread != NULL) && (part->base_part.entry_sp_user != NULL))
    {
        /*
         * Copy address of frame with user space addresses locally
         * and clear original.
         */
        old_thread->entry_sp_user = part->base_part.entry_sp_user;
        part->base_part.entry_sp_user = NULL;
    }
#endif /* POK_NEEDS_GDB */
    // The idle context has no FP store: the last thread's stays current.
    if(new_thread != NULL)
    {
        part->base_part.fp_store_current = new_thread->fp_store;
    }

    if(old_sp != NULL)
    {
        jet_context_switch(old_sp, new_sp);
    }
    else
    {
        jet_context_jump(new_sp);
    }
}

/**
 * @funcname pok_preemption_local_disable
 *
 * @description
 * Disables local preemption in the current partition.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_DISABLE_01}:
 *   @p pok_preemption_local_disable() shall disable the local preemption of the
 *   current partition (its scheduler and the handling of its events), which
 *   must be enabled.
 *   @traced_from{SRQ_JET_PART_017, SRQ_JET_SCHED_005}
 *   @traces_to{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_DISABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_DISABLE_01}:
 *   @p pok_preemption_local_disable() shall set @p preempt_local_disabled of
 *   the base partition of @p{current_partition_arinc} (@p flag_set()).
 *   @traced_from{HLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_DISABLE_01}
 *
 * @design
 * 1. Use the macro @p flag_set() with the argument
 *    @p{current_partition_arinc->base_part.preempt_local_disabled}.
 *    @llrref{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_DISABLE_01}
 *
 * @calls
 * None.
 */
void pok_preemption_local_disable(void)
{
    assert(!current_partition_arinc->base_part.preempt_local_disabled);

    flag_set(current_partition_arinc->base_part.preempt_local_disabled);
}

/**
 * @funcname pok_preemption_local_enable
 *
 * @description
 * Enables local preemption in the current partition, running its scheduler
 * first and again for each event that comes meanwhile.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_01}:
 *   @p pok_preemption_local_enable() shall enable the local preemption of the
 *   current partition after it has run its scheduler, and run the scheduler
 *   again for each event that arrives meanwhile.
 *   @traced_from{SRQ_JET_PART_017, SRQ_JET_SCHED_005}
 *   @traces_to{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_01,
 *     LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_02}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_01}:
 *   @p pok_preemption_local_enable() shall call @p sched_arinc() and
 *   @p barrier(), and then clear @p preempt_local_disabled of the base
 *   partition of @p{current_partition_arinc} (@p flag_reset()).
 *   @traced_from{HLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_01}
 * - @llrid{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_02}: While @p is_event
 *   of the base partition, read once (@p ACCESS_ONCE()), is true,
 *   @p pok_preemption_local_enable() shall set @p preempt_local_disabled
 *   (@p flag_set()), call @p sched_arinc() and @p barrier(), and clear
 *   @p preempt_local_disabled again.
 *   @traced_from{HLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_01},
 *    @llrref{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_02}
 * 2. Call @p sched_arinc().
 *    @llrref{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_01}
 * 3. Execute the assembly code @p barrier().
 *    @llrref{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_01}
 * 4. Use the macro @p flag_reset() with the argument
 *    @p{part->base_part.preempt_local_disabled}.
 *    @llrref{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_01}
 * 5. While @p{ACCESS_ONCE(part->base_part.is_event)} holds:
 *    @llrref{LLRQ_SCHED_ARINC_POK_PREEMPTION_LOCAL_ENABLE_02}
 *    1. Use the macro @p flag_set() with the argument
 *       @p{part->base_part.preempt_local_disabled}.
 *    2. Call @p sched_arinc().
 *    3. Execute the assembly code @p barrier().
 *    4. Use the macro @p flag_reset() with the argument
 *       @p{current_partition_arinc->base_part.preempt_local_disabled}.
 *
 * @calls
 * - sched_arinc()
 */
void pok_preemption_local_enable(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    assert(part->base_part.preempt_local_disabled);

    sched_arinc();

    barrier();

    flag_reset(part->base_part.preempt_local_disabled);

    // Check that we do not miss events since sched_arinc() starts.

    while(ACCESS_ONCE(part->base_part.is_event))
    {
        flag_set(part->base_part.preempt_local_disabled);

        sched_arinc();

        barrier();

        flag_reset(current_partition_arinc->base_part.preempt_local_disabled);
    }
}

/**
 * @funcname pok_sched_arinc_on_event
 *
 * @description
 * The on_event operation of an ARINC 653 partition: takes the msection the
 * current thread is entering from the shared data, and runs the scheduler.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{msection_entering, msection_t *, The kernel address of the msection it
 *   enters}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{thread_current, pok_thread_t *, The current thread}
 * @row{tshd_current, jet_thread_shared_data_t *, Its shared data}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01}:
 *   @p pok_sched_arinc_on_event() shall handle the events of an ARINC 653
 *   partition, taking into account the critical section that its current
 *   process is entering.
 *   @traced_from{SRQ_JET_SCHED_005, SRQ_JET_SYNC_001}
 *   @traces_to{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01,
 *     LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_02,
 *     LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_03}
 * - @hlrid{HLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_02}:
 *   @p pok_sched_arinc_on_event() shall report a critical section that the
 *   current process enters at an address that the partition may not access as
 *   an illegal request of the process, which then enters no section.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_04}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01}: If @p thread_current
 *   of the partition is not NULL and @p msection_entering of its shared data
 *   (@p{kshd->tshd} plus its index) is not NULL, @p pok_sched_arinc_on_event()
 *   shall set @p msection_entering of the thread to the result of
 *   @p jet_user_to_kernel_typed() for it.
 *   @traced_from{HLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01}
 * - @llrid{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_02}: If @p thread_current
 *   of the partition is NULL, or @p msection_entering of its shared data is
 *   NULL, @p pok_sched_arinc_on_event() shall leave @p msection_entering of the
 *   thread as it is.
 *   @traced_from{HLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01}
 * - @llrid{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_03}:
 *   @p pok_sched_arinc_on_event() shall then call @p sched_arinc() once.
 *   @traced_from{HLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01}
 * - @llrid{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_04}: If @p thread_current
 *   of the partition is not NULL, @p msection_entering of its shared data is
 *   not NULL and @p jet_user_to_kernel_typed() returns NULL for it,
 *   @p pok_sched_arinc_on_event() shall call @p pok_thread_emit_os_error() once
 *   with the thread, before it sets @p msection_entering of the thread.
 *   @traced_from{HLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01},
 *    @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_02}
 * 2. Set @p thread_current to @p{part->thread_current}.
 *    @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01},
 *    @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_02}
 * 3. If @p thread_current is not NULL:
 *    @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01},
 *    @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_02}
 *    1. Set @p tshd_current to
 *       @p{part->kshd->tshd + (thread_current - part->threads)}.
 *    2. If @p{tshd_current->msection_entering} is not NULL:
 *       1. Set @p msection_entering to
 *          @p{jet_user_to_kernel_typed(tshd_current->msection_entering)}.
 *          @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01},
 *          @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_04}
 *       2. If @p msection_entering is NULL:
 *          @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_04}
 *          1. Call @p pok_thread_emit_os_error() with the argument
 *             @p thread_current.
 *       3. Set @p{thread_current->msection_entering} to @p msection_entering.
 *          @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_01}
 * 4. Call @p sched_arinc().
 *    @llrref{LLRQ_SCHED_ARINC_POK_SCHED_ARINC_ON_EVENT_03}
 *
 * @calls
 * - jet_user_to_kernel()
 * - pok_thread_emit_os_error()
 * - sched_arinc()
 */
void pok_sched_arinc_on_event(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* thread_current = part->thread_current;

    if(thread_current != NULL)
    {
        //Update information according to current kernel shared data.
        jet_thread_shared_data_t* tshd_current = part->kshd->tshd
            + (thread_current - part->threads);

        if(tshd_current->msection_entering != NULL)
        {
            msection_t * JET_KUSER msection_entering =
                jet_user_to_kernel_typed(tshd_current->msection_entering);

            // An address outside the partition's memory enters nothing.
            if(msection_entering == NULL) {
                pok_thread_emit_os_error(thread_current);
            }

            thread_current->msection_entering = msection_entering;
        }
    }
    sched_arinc();
}

/**
 * @funcname pok_sched_local_invalidate
 *
 * @description
 * Asks the current partition's scheduler to choose the thread again.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_POK_SCHED_LOCAL_INVALIDATE_01}:
 *   @p pok_sched_local_invalidate() shall make the scheduler of the current
 *   partition choose the process to run again.
 *   @traced_from{SRQ_JET_THR_004}
 *   @traces_to{LLRQ_SCHED_ARINC_POK_SCHED_LOCAL_INVALIDATE_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_POK_SCHED_LOCAL_INVALIDATE_01}:
 *   @p pok_sched_local_invalidate() shall set the flag
 *   @p sched_local_recheck_needed of the partition.
 *   @traced_from{HLRQ_SCHED_ARINC_POK_SCHED_LOCAL_INVALIDATE_01}
 *
 * @design
 * 1. Use the macro @p flag_set() with the argument
 *    @p{current_partition_arinc->sched_local_recheck_needed}.
 *    @llrref{LLRQ_SCHED_ARINC_POK_SCHED_LOCAL_INVALIDATE_01}
 *
 * @calls
 * None.
 */
void pok_sched_local_invalidate(void)
{
    flag_set(current_partition_arinc->sched_local_recheck_needed);
}

/**
 * @funcname jet_resched
 *
 * @description
 * The reschedule syscall: lets the partition choose the thread again after a
 * change in user space (an msection left), and finishes stopping a thread that
 * waited to leave its msections.
 *
 * @return EOK.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{donator, pok_thread_t *, A thread that waits for the current one to
 *   stop}
 * @row{next_donator, pok_thread_t *, The next such thread}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{thread_current, pok_thread_t *, The current thread}
 * @row{tshd_current, jet_thread_shared_data_t *, Its shared data}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_ARINC_JET_RESCHED_01}: @p jet_resched() shall let the
 *   current partition ask the kernel to choose the process to run again after
 *   it left a critical section that another process waited for, and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_SYNC_004, SRQ_JET_SYNC_006}
 *   @traces_to{LLRQ_SCHED_ARINC_JET_RESCHED_01,
 *     LLRQ_SCHED_ARINC_JET_RESCHED_02}
 * - @hlrid{HLRQ_SCHED_ARINC_JET_RESCHED_02}: @p jet_resched() shall complete
 *   the stop of the current process when it has left its last critical section,
 *   and the stops of the processes that waited for it, and let them run again.
 *   @traced_from{SRQ_JET_SYNC_005, SRQ_JET_THR_020}
 *   @traces_to{LLRQ_SCHED_ARINC_JET_RESCHED_03,
 *     LLRQ_SCHED_ARINC_JET_RESCHED_04, LLRQ_SCHED_ARINC_JET_RESCHED_05,
 *     LLRQ_SCHED_ARINC_JET_RESCHED_06}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_ARINC_JET_RESCHED_01}: @p jet_resched() shall call
 *   @p pok_preemption_local_disable() first and
 *   @p pok_preemption_local_enable() at the end, and return @p{EOK}.
 *   @traced_from{HLRQ_SCHED_ARINC_JET_RESCHED_01}
 * - @llrid{LLRQ_SCHED_ARINC_JET_RESCHED_02}: If and only if @p waiting_section
 *   of the partition is not NULL and its @p owner is @p{JET_THREAD_ID_NONE},
 *   @p jet_resched() shall call @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_SCHED_ARINC_JET_RESCHED_01}
 * - @llrid{LLRQ_SCHED_ARINC_JET_RESCHED_03}: If @p first_donator of
 *   @p relations_stop of @p thread_current is not NULL and @p msection_count of
 *   its shared data is 0, @p jet_resched() shall set @p first_donator to NULL,
 *   call @p thread_stop() with @p thread_current, and then, for each donator of
 *   its list (from the first one on, following @p next_donator), set
 *   @p donate_target and @p next_donator of the donator to NULL.
 *   @traced_from{HLRQ_SCHED_ARINC_JET_RESCHED_02}
 * - @llrid{LLRQ_SCHED_ARINC_JET_RESCHED_04}: For such a donator that is
 *   @p thread_selected of the partition, @p jet_resched() shall call
 *   @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_SCHED_ARINC_JET_RESCHED_02}
 * - @llrid{LLRQ_SCHED_ARINC_JET_RESCHED_05}: For such a donator whose
 *   @p first_donator is not NULL, @p jet_resched() shall set its
 *   @p first_donator to NULL and call @p thread_stop() with it.
 *   @traced_from{HLRQ_SCHED_ARINC_JET_RESCHED_02}
 * - @llrid{LLRQ_SCHED_ARINC_JET_RESCHED_06}: If @p first_donator of
 *   @p thread_current is NULL or @p msection_count of its shared data is not 0,
 *   @p jet_resched() shall call @p thread_stop() for no thread.
 *   @traced_from{HLRQ_SCHED_ARINC_JET_RESCHED_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_01},
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_02},
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_03},
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_06}
 * 2. Set @p thread_current to @p{part->thread_current}.
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_03},
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_06}
 * 3. Set @p tshd_current to
 *    @p{part->kshd->tshd + (thread_current - part->threads)}.
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_03},
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_06}
 * 4. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_01}
 * 5. If @p{part->waiting_section} is not NULL and
 *    @p{part->waiting_section->owner} is equal to @p{JET_THREAD_ID_NONE}:
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_02}
 *    1. Call @p pok_sched_local_invalidate().
 * 6. If @p{thread_current->relations_stop.first_donator} is not NULL and
 *    @p{tshd_current->msection_count} is equal to @p{0U}:
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_03},
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_06}
 *    1. Set @p donator to @p{thread_current->relations_stop.first_donator}.
 *       @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_03}
 *    2. Set @p{thread_current->relations_stop.first_donator} to @p NULL.
 *       @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_03}
 *    3. Call @p thread_stop() with the argument @p thread_current.
 *       @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_03}
 *    4. Repeat the following while @p donator is not NULL (at least once):
 *       @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_03},
 *       @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_04},
 *       @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_05}
 *       1. Set @p{donator->relations_stop.donate_target} to @p NULL.
 *       2. If @p donator is equal to @p{part->thread_selected}:
 *          @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_04}
 *          1. Call @p pok_sched_local_invalidate().
 *       3. Set @p next_donator to @p{donator->relations_stop.next_donator}.
 *       4. If @p{donator->relations_stop.first_donator} is not NULL:
 *          @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_05}
 *          1. Set @p{donator->relations_stop.first_donator} to @p NULL.
 *          2. Call @p thread_stop() with the argument @p donator.
 *       5. Set @p{donator->relations_stop.next_donator} to @p NULL.
 *       6. Set @p donator to @p next_donator.
 * 7. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_01}
 * 8. Return @p{EOK}. @llrref{LLRQ_SCHED_ARINC_JET_RESCHED_01}
 *
 * @calls
 * - pok_preemption_local_disable()
 * - pok_sched_local_invalidate()
 * - thread_stop()
 * - pok_preemption_local_enable()
 */
int32_t jet_resched(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    pok_thread_t* thread_current = part->thread_current;

    jet_thread_shared_data_t* tshd_current = part->kshd->tshd
        + (thread_current - part->threads);

    pok_preemption_local_disable();

    if((part->waiting_section != NULL)
       && (part->waiting_section->owner == JET_THREAD_ID_NONE)) {
        pok_sched_local_invalidate(); // msecation we await for has been released.
    }

    if((thread_current->relations_stop.first_donator != NULL)
        && (tshd_current->msection_count == 0U))
    {
        // It is safe to terminate thread now and resume all its donators.
        pok_thread_t* donator = thread_current->relations_stop.first_donator;

        thread_current->relations_stop.first_donator = NULL;
        thread_stop(thread_current);

        // Resume donators.
        do {
            pok_thread_t* next_donator;

            donator->relations_stop.donate_target = NULL;
            if(donator == part->thread_selected) {
                pok_sched_local_invalidate();
            }

            next_donator = donator->relations_stop.next_donator;

            if(donator->relations_stop.first_donator != NULL)
            {
                donator->relations_stop.first_donator = NULL;
                thread_stop(donator); // Donator itself needs to be terminated.
            }
            donator->relations_stop.next_donator = NULL;
            donator = next_donator;
        } while(donator != NULL);
    }

    pok_preemption_local_enable();

    return EOK;
}
