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
 * Modified by Kirill Brazhnikov, 2026-10-31: printf format fix for
 * 64-bit targets.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; if-else-if
 * chains end with else; deviations are documented where a guideline can't
 * be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of mixed
 * precedence are parenthesized; deviations are documented where a guideline
 * can't be followed; thread_set_eligible() finds the insertion point with a
 * while loop that doesn't change the list, without a goto; the deadline miss
 * message prints handler_id. Long lines are wrapped at 80 columns.
 * thread_suspend_timed() adds the time with pok_time_add(), which cannot
 * overflow.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: jet_thread_shared_data_t, list_head_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the string literals of the Design
 * steps are wrapped at their spaces, each in one code span (they were cut
 * inside names).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: thread_is_waiting_allowed()
 * reports a wait inside a critical section or during a stop as an illegal
 * request and refuses it, instead of assertions (assert_os()).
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
 * Modified by Kirill Brazhnikov, 2026-12-24: the types of the casts in
 * thread_deadline_occured() are written with the keyword signed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: thread_create() sets
 * thread_kernel_flags and priority of the thread's shared data. The main
 * process and the error handler had there what was in the RAM.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: a thread can have a stack in
 * memory that the partition gives. The processor time of a new thread is 0.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: thread_insert_eligible() is a part
 * of thread_set_eligible(), which begins a new time slice. thread_move_first()
 * and thread_move_last(). A new thread has no time slices, and no signal
 * interrupts it.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: thread_calendar_changed(). A
 * process that is woken or stopped no longer waits for a message
 * (socket_ports). Nor for room in a port (is_room_wanted).
 */

/**
 * @file
 * The kernel's internal operations on ARINC 653 threads: creation, the
 * eligible (ready) queue ordered by priority, waiting, waking up,
 * suspension, delayed events and deadlines. Called with local preemption
 * disabled unless noted.
 */

#include "thread_internal.h"
#include <core/sched_arinc.h>
#include <core/space.h>

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): thread and object IDs are
 * the index of an element, computed as the difference between its address
 * and the start of its array.
 */

/**
 * @funcname thread_create
 *
 * @description
 * Initializes a thread whose name, entry, priority, period, time capacity,
 * deadline, stack size and stack address are set already: allocates its user
 * stack, unless the partition gives the memory for it (the caller has checked
 * this memory), and puts it in the STOPPED state, in no queue. Sets the fields
 * of its shared data that the libraries read: for the main process and the
 * error handler, which aren't started by START or DELAYED_START, nothing else
 * does it.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @return TRUE on success, FALSE if the stack can't be allocated.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{tshd_t, jet_thread_shared_data_t *, The thread's shared data}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_CREATE_01}: If a user stack of the size
 *   of the process is left and the partition gives no memory for its stack,
 *   @p thread_create() shall make the process a created, stopped
 *   (@p{POK_STATE_STOPPED}) process with that stack, in no queue, and return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_THR_001, SRQ_JET_MEM_008}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_CREATE_01,
 *     LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_CREATE_02}: If no user stack of the size
 *   of the process is left and the partition gives no memory for its stack,
 *   @p thread_create() shall return @p{FALSE} without creating the process.
 *   @traced_from{SRQ_JET_MEM_008}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_CREATE_02}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_CREATE_03}: If the partition gives the
 *   memory for the stack of the process, @p thread_create() shall make the
 *   process a created, stopped (@p{POK_STATE_STOPPED}) process whose stack
 *   begins at the end of this memory, rounded down to a multiple of 16, in no
 *   queue, and return @p{TRUE}.
 *   @traced_from{SRQ_JET_THR_001, SRQ_JET_MEM_025}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03,
 *     LLRQ_THREAD_INTERNAL_THREAD_CREATE_04}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_CREATE_04}: @p thread_create() shall set
 *   the processor time of the process that it creates to 0.
 *   @traced_from{SRQ_JET_TIME_010}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_CREATE_05}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_CREATE_05}: @p thread_create() shall
 *   create a process without time slices.
 *   @traced_from{SRQ_JET_THR_028}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_CREATE_06}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_CREATE_06}: @p thread_create() shall
 *   create a process that cannot be interrupted for signals until its library
 *   allows it.
 *   @traced_from{SRQ_JET_SIG_002}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_CREATE_07}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_CREATE_01}: If @p user_stack_addr of
 *   @p t is NULL, @p thread_create() shall set @p init_stack_addr of @p t to
 *   the result of @p ja_ustack_alloc() for @p space_id of the base partition of
 *   @p{current_partition_arinc} and @p user_stack_size of @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_CREATE_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_CREATE_02}: If @p user_stack_addr of
 *   @p t is NULL and that result is 0, @p thread_create() shall return
 *   @p{FALSE} and change nothing else.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_CREATE_02}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}: If @p user_stack_addr of
 *   @p t is not NULL or that result is not 0, @p thread_create() shall set
 *   @p msection_count and @p thread_kernel_flags to 0, @p msection_entering to
 *   NULL and @p priority to @p base_priority of @p t in the shared data of the
 *   thread (@p{kshd->tshd} plus its index), set @p sp, @p entry_sp_user (with
 *   @p{POK_NEEDS_GDB}), @p donate_target, @p first_donator and @p next_donator
 *   of @p relations_stop, and @p msection_entering of @p t to NULL, its
 *   @p socket_ports to 0, its @p is_room_wanted to @p{FALSE}, its @p priority
 *   to its @p base_priority, its @p state to @p{POK_STATE_STOPPED} and
 *   @p suspended to @p{FALSE}, call @p delayed_event_init() for
 *   @p{thread_deadline_event} and @p{thread_delayed_event} and
 *   @p INIT_LIST_HEAD() for @p{wait_elem}, @p eligible_elem and @p error_elem,
 *   and return @p{TRUE}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_CREATE_01,
 *     HLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_CREATE_04}: If @p user_stack_addr of
 *   @p t is not NULL, @p thread_create() shall set @p init_stack_addr of @p t
 *   to @p user_stack_addr plus @p user_stack_size of @p t, rounded down to a
 *   multiple of @p{JA_STACK_ALIGN}, and not call @p ja_ustack_alloc().
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_CREATE_05}: If @p user_stack_addr of
 *   @p t is not NULL or the result of @p ja_ustack_alloc() is not 0,
 *   @p thread_create() shall set @p cpu_time of @p t to 0.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_CREATE_04}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_CREATE_06}: If @p user_stack_addr of
 *   @p t is not NULL or the result of @p ja_ustack_alloc() is not 0,
 *   @p thread_create() shall set @p is_round_robin of @p t to @p{FALSE}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_CREATE_05}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_CREATE_07}: If @p user_stack_addr of
 *   @p t is not NULL or the result of @p ja_ustack_alloc() is not 0,
 *   @p thread_create() shall set @p signals_on, @p signal_request and
 *   @p signal_raised in the shared data of the thread to 0.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_CREATE_06}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_01}
 * 2. If @p{t->user_stack_addr} is NULL:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_02}
 *    1. Call @p ja_ustack_alloc() with the arguments
 *       @p{part->base_part.space_id} and @p{t->user_stack_size}, and store the
 *       result in @p{t->init_stack_addr}.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_01}
 *    2. If @p{t->init_stack_addr} is equal to @p{0U}:
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_02}
 *       1. Return @p{FALSE}.
 * 3. Otherwise: @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_04}
 *    1. Set @p{t->init_stack_addr} to @p{((jet_ustack_t)t->user_stack_addr +
 *       t->user_stack_size) & ~((jet_ustack_t)JA_STACK_ALIGN - 1U)}.
 * 4. Set @p tshd_t to @p{part->kshd->tshd + (t - part->threads)}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 5. Set @p{tshd_t->msection_count} to @p 0.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 6. Set @p{tshd_t->msection_entering} to @p NULL.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 7. Set @p{tshd_t->thread_kernel_flags} to @p 0.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 8. Set @p{tshd_t->signals_on} to @p 0.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_07}
 * 9. Set @p{tshd_t->signal_request} to @p 0.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_07}
 * 10. Set @p{tshd_t->signal_raised} to @p 0.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_07}
 * 11. Set @p{tshd_t->priority} to @p{t->base_priority}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 12. Set @p{t->sp} to @p NULL. @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 13. Set @p{t->entry_sp_user} to @p NULL.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 14. Set @p{t->cpu_time} to @p 0.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_05}
 * 15. Set @p{t->is_round_robin} to @p{FALSE}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_06}
 * 16. Set @p{t->priority} to @p{t->base_priority}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 17. Set @p{t->state} to @p{POK_STATE_STOPPED}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 18. Set @p{t->suspended} to @p{FALSE}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 19. Set @p{t->relations_stop.donate_target} to @p NULL.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 20. Set @p{t->relations_stop.first_donator} to @p NULL.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 21. Set @p{t->relations_stop.next_donator} to @p NULL.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 22. Set @p{t->msection_entering} to @p NULL.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 23. Set @p{t->socket_ports} to @p{0U}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 24. Set @p{t->is_room_wanted} to @p{FALSE}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 25. Call @p delayed_event_init() with the address of
 *     @p{t->thread_deadline_event}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 26. Call @p delayed_event_init() with the address of
 *     @p{t->thread_delayed_event}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 27. Call @p INIT_LIST_HEAD() with the address of @p{t->wait_elem}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 28. Call @p INIT_LIST_HEAD() with the address of @p{t->eligible_elem}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 29. Call @p INIT_LIST_HEAD() with the address of @p{t->error_elem}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 * 30. Return @p{TRUE}. @llrref{LLRQ_THREAD_INTERNAL_THREAD_CREATE_03}
 *
 * @calls
 * - ja_ustack_alloc()
 * - delayed_event_init()
 * - INIT_LIST_HEAD()
 */
pok_bool_t thread_create(pok_thread_t* t)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    if(t->user_stack_addr == NULL) {
        t->init_stack_addr = ja_ustack_alloc(
            part->base_part.space_id,
            t->user_stack_size);

        if(t->init_stack_addr == 0U) {
            return FALSE;
        }
    }
    else {
        /*
         * MISRA C:2025 Rule 11.6 deviation: the partition gives the lowest
         * address of the stack. It begins at its end, which is computed as an
         * integer.
         */
        t->init_stack_addr =
            ((jet_ustack_t)t->user_stack_addr + t->user_stack_size) &
            ~((jet_ustack_t)JA_STACK_ALIGN - 1U);
    }

    // Initialize thread shared data
    jet_thread_shared_data_t* tshd_t = part->kshd->tshd
	+ (t - part->threads);
    tshd_t->msection_count = 0;
    tshd_t->msection_entering = NULL;
    tshd_t->thread_kernel_flags = 0;
    tshd_t->signals_on = 0;
    tshd_t->signal_request = 0;
    tshd_t->signal_raised = 0;
    tshd_t->priority = t->base_priority;

    /*
     * Do not modify stack here: it will be filled when thread will run.
     */
    t->sp = NULL;
#ifdef POK_NEEDS_GDB
    t->entry_sp_user = NULL;
#endif

    t->cpu_time = 0;
    t->is_round_robin = FALSE;

    t->priority = t->base_priority;
    t->state = POK_STATE_STOPPED;

    t->suspended = FALSE;

    t->relations_stop.donate_target = NULL;
    t->relations_stop.first_donator = NULL;
    t->relations_stop.next_donator = NULL;

    t->msection_entering = NULL;
    t->socket_ports = 0U;
    t->is_room_wanted = FALSE;

    delayed_event_init(&t->thread_deadline_event);
    delayed_event_init(&t->thread_delayed_event);
    INIT_LIST_HEAD(&t->wait_elem);
    INIT_LIST_HEAD(&t->eligible_elem);
    INIT_LIST_HEAD(&t->error_elem);

    return TRUE;
}

/**
 * @funcname thread_is_eligible
 *
 * @description
 * Tells whether a thread is in the eligible queue (the main and error threads
 * never are).
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in] The thread.}
 * @endtable
 *
 * @return TRUE if it is eligible.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_01}: If a process is among
 *   the ready processes of its partition, @p thread_is_eligible() shall return
 *   true.
 *   @traced_from{SRQ_JET_THR_004}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_01}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_02}: If a process is not
 *   among the ready processes of its partition, @p thread_is_eligible() shall
 *   return false.
 *   @traced_from{SRQ_JET_THR_004}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_01}: If @p list_empty()
 *   returns false for @p eligible_elem of @p t, @p thread_is_eligible() shall
 *   return true.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_02}: If @p list_empty()
 *   returns true for @p eligible_elem of @p t, @p thread_is_eligible() shall
 *   return false.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_02}
 *
 * @design
 * 1. Return @p{!list_empty(&t->eligible_elem)}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_ELIGIBLE_02}
 *
 * @calls
 * - list_empty()
 */
static pok_bool_t thread_is_eligible(pok_thread_t* t)
{
    return !list_empty(&t->eligible_elem);
}

/**
 * @funcname thread_insert_eligible
 *
 * @description
 * Puts a thread into the eligible queue; asks for a reschedule if it becomes
 * first. The thread mustn't be eligible already (NORMAL mode only).
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @row{limit, uint32_t, [in] The thread goes before the first one whose
 *   priority is less: with its own priority behind the others of this priority,
 *   with one more before them.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{next, list_head_t *, The queue element the thread goes before}
 * @row{other_thread, const pok_thread_t *, A thread of the queue}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_01}:
 *   @p thread_insert_eligible() shall make a process of a partition in
 *   @p{NORMAL} mode ready, before the first ready process whose priority is
 *   less than @p limit, and make the partition choose again if it becomes the
 *   first.
 *   @traced_from{SRQ_JET_THR_004, SRQ_JET_THR_005}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_01,
 *     LLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_01}:
 *   @p thread_insert_eligible() shall insert @p eligible_elem of @p t into
 *   @p eligible_threads of the partition with @p list_add_tail(), before the
 *   first thread whose @p priority is less than @p limit, or at the end if
 *   there is none.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_02}: If and only if @p t
 *   is then the first thread of @p eligible_threads (@p{prev} of its
 *   @p eligible_elem is the head), @p thread_insert_eligible() shall call
 *   @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_01}
 * 2. Set @p{next} to @p{part->eligible_threads.next}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_01}
 * 3. While @p{next} is not equal to the address of @p{part->eligible_threads}:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_01}
 *    1. Set @p other_thread to
 *       @p{list_entry(next, pok_thread_t, eligible_elem)}.
 *    2. If @p{other_thread->priority} is less than @p{limit}:
 *       1. Leave the loop.
 *    3. Set @p{next} to @p{next->next}.
 * 4. Call @p list_add_tail() with the arguments the address of
 *    @p{t->eligible_elem} and @p{next}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_01}
 * 5. If @p{t->eligible_elem.prev} is equal to the address of
 *    @p{part->eligible_threads}:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_INSERT_ELIGIBLE_02}
 *    1. Call @p pok_sched_local_invalidate().
 *
 * @calls
 * - list_add_tail()
 * - pok_sched_local_invalidate()
 */
static void thread_insert_eligible(pok_thread_t* t, uint32_t limit)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    /* t is inserted before this element (the list head: at the end). */
    list_head_t* next = part->eligible_threads.next;

    assert(part->mode == POK_PARTITION_MODE_NORMAL);
    assert(!thread_is_eligible(t));

    while(next != &part->eligible_threads)
    {
        const pok_thread_t* other_thread =
            list_entry(next, pok_thread_t, eligible_elem);

        if(other_thread->priority < limit)
        {
            break;
        }
        next = next->next;
    }
    list_add_tail(&t->eligible_elem, next);

    if(t->eligible_elem.prev == &part->eligible_threads)
    {
        // Thread is inserted into the first position.
        pok_sched_local_invalidate();
    }
}

/**
 * @funcname thread_set_eligible
 *
 * @description
 * Puts a thread into the eligible queue, after the threads of the same or a
 * higher priority, where a new time slice begins for it; asks for a reschedule
 * if it becomes first. The thread mustn't be eligible already (NORMAL mode
 * only).
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_01}:
 *   @p thread_set_eligible() shall make a process of a partition in @p{NORMAL}
 *   mode ready, after the ready processes of the same or a higher priority, and
 *   make the partition choose again if it becomes the first.
 *   @traced_from{SRQ_JET_THR_004, SRQ_JET_THR_005}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_01}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_02}: If the process has
 *   time slices, @p thread_set_eligible() shall begin a new one.
 *   @traced_from{SRQ_JET_THR_026}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_01}:
 *   @p thread_set_eligible() shall call @p thread_insert_eligible() once with
 *   @p t and its @p priority.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_02}:
 *   @p thread_set_eligible() shall call @p jet_sched_new_slice() once with
 *   @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_02}
 *
 * @design
 * 1. Call @p thread_insert_eligible() with the arguments @p t and
 *    @p{t->priority}. @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_01}
 * 2. Call @p jet_sched_new_slice() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_ELIGIBLE_02}
 *
 * @calls
 * - thread_insert_eligible()
 * - jet_sched_new_slice()
 */
static void thread_set_eligible(pok_thread_t* t)
{
    thread_insert_eligible(t, t->priority);
    jet_sched_new_slice(t);
}

/**
 * @funcname thread_yield
 *
 * @description
 * Moves an eligible thread after the other threads of its priority (after a
 * priority change, or a yield).
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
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
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_YIELD_01}: @p thread_yield() shall move
 *   a ready process after the ready processes of its priority.
 *   @traced_from{SRQ_JET_THR_006, SRQ_JET_THR_016, SRQ_JET_THR_021}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_YIELD_01,
 *     LLRQ_THREAD_INTERNAL_THREAD_YIELD_02,
 *     LLRQ_THREAD_INTERNAL_THREAD_YIELD_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_YIELD_01}: If @p thread_is_eligible()
 *   returns true for @p t, @p thread_yield() shall call @p list_del_init() for
 *   its @p eligible_elem and then @p thread_set_eligible() with @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_YIELD_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_YIELD_02}: If @p thread_is_eligible()
 *   returns true for @p t, @p thread_yield() shall first call
 *   @p pok_sched_local_invalidate() if and only if @p t is the first thread of
 *   @p eligible_threads.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_YIELD_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_YIELD_03}: If @p thread_is_eligible()
 *   returns false for @p t, @p thread_yield() shall leave the eligible threads
 *   as they are.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_YIELD_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_YIELD_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_YIELD_02},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_YIELD_03}
 * 2. If @p{thread_is_eligible(t)} is true:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_YIELD_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_YIELD_02},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_YIELD_03}
 *    1. If @p{t->eligible_elem.prev} is equal to the address of
 *       @p{part->eligible_threads}:
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_YIELD_02}
 *       1. Call @p pok_sched_local_invalidate().
 *    2. Call @p list_del_init() with the address of @p{t->eligible_elem}.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_YIELD_01}
 *    3. Call @p thread_set_eligible() with the argument @p t.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_YIELD_01}
 *
 * @calls
 * - thread_is_eligible()
 * - pok_sched_local_invalidate()
 * - list_del_init()
 * - thread_set_eligible()
 */
void thread_yield(pok_thread_t *t)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    if(thread_is_eligible(t))
    {
        // TODO: Improve performance
        if(t->eligible_elem.prev == &part->eligible_threads)
        {
            // Thread is removed from the first position.
            pok_sched_local_invalidate();
        }
        list_del_init(&t->eligible_elem);
        thread_set_eligible(t);
    }
}

/**
 * @funcname thread_set_uneligible
 *
 * @description
 * Removes a thread from the eligible queue, if it is there; asks for a
 * reschedule if it was first.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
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
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_01}:
 *   @p thread_set_uneligible() shall remove a process from the ready processes
 *   of its partition, making the partition choose again if it was the first.
 *   @traced_from{SRQ_JET_THR_004}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_01,
 *     LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_01}: If @p list_empty()
 *   returns false for @p eligible_elem of @p t, @p thread_set_uneligible()
 *   shall call @p list_del_init() for it, after calling
 *   @p pok_sched_local_invalidate() if and only if @p t is the first thread of
 *   @p eligible_threads.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_02}: If @p list_empty()
 *   returns true for @p eligible_elem of @p t, @p thread_set_uneligible() shall
 *   leave the eligible threads as they are.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_02}
 * 2. If @p{list_empty(&t->eligible_elem)} is false:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_02}
 *    1. If @p{t->eligible_elem.prev} is equal to the address of
 *       @p{part->eligible_threads}:
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_01}
 *       1. Call @p pok_sched_local_invalidate().
 *    2. Call @p list_del_init() with the address of @p{t->eligible_elem}.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_UNELIGIBLE_01}
 *
 * @calls
 * - list_empty()
 * - pok_sched_local_invalidate()
 * - list_del_init()
 */
static void thread_set_uneligible(pok_thread_t* t)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    if(!list_empty(&t->eligible_elem))
    {
        if(t->eligible_elem.prev == &part->eligible_threads)
        {
            // Thread is removed from the first position.
            pok_sched_local_invalidate();
        }
	list_del_init(&t->eligible_elem);
    }
}

/**
 * @funcname thread_move_first
 *
 * @description
 * Moves an eligible thread before the other threads of its priority (after its
 * priority was lowered). Its time slice goes on.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_01}: If the process is ready,
 *   @p thread_move_first() shall move it before the ready processes of its
 *   priority.
 *   @traced_from{SRQ_JET_THR_029}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_01}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_02}: If the process is not
 *   ready, @p thread_move_first() shall leave the ready processes as they are.
 *   @traced_from{SRQ_JET_THR_029}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_01}: If
 *   @p thread_is_eligible() returns true for @p t, @p thread_move_first() shall
 *   call @p thread_set_uneligible() once with @p t and then
 *   @p thread_insert_eligible() once with @p t and its @p priority plus 1.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_02}: If
 *   @p thread_is_eligible() returns false for @p t, @p thread_move_first()
 *   shall leave the eligible threads as they are.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_02}
 *
 * @design
 * 1. If @p{thread_is_eligible(t)} is true:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_02}
 *    1. Call @p thread_set_uneligible() with the argument @p t.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_01}
 *    2. Call @p thread_insert_eligible() with the arguments @p t and
 *       @p{(uint32_t)t->priority + 1U}.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_MOVE_FIRST_01}
 *
 * @calls
 * - thread_is_eligible()
 * - thread_set_uneligible()
 * - thread_insert_eligible()
 */
void thread_move_first(pok_thread_t* t)
{
    if(thread_is_eligible(t)) {
        thread_set_uneligible(t);
        thread_insert_eligible(t, (uint32_t)t->priority + 1U);
    }
}

/**
 * @funcname thread_move_last
 *
 * @description
 * Moves an eligible thread behind the other threads of its priority (after its
 * priority was raised). Its time slice goes on, while thread_yield() begins a
 * new one.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_01}: If the process is ready,
 *   @p thread_move_last() shall move it behind the ready processes of its
 *   priority without beginning a new time slice.
 *   @traced_from{SRQ_JET_THR_029, SRQ_JET_THR_031}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_01}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_02}: If the process is not
 *   ready, @p thread_move_last() shall leave the ready processes as they are.
 *   @traced_from{SRQ_JET_THR_029}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_01}: If
 *   @p thread_is_eligible() returns true for @p t, @p thread_move_last() shall
 *   call @p thread_set_uneligible() once with @p t and then
 *   @p thread_insert_eligible() once with @p t and its @p priority.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_02}: If
 *   @p thread_is_eligible() returns false for @p t, @p thread_move_last() shall
 *   leave the eligible threads as they are.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_02}
 *
 * @design
 * 1. If @p{thread_is_eligible(t)} is true:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_02}
 *    1. Call @p thread_set_uneligible() with the argument @p t.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_01}
 *    2. Call @p thread_insert_eligible() with the arguments @p t and
 *       @p{t->priority}. @llrref{LLRQ_THREAD_INTERNAL_THREAD_MOVE_LAST_01}
 *
 * @calls
 * - thread_is_eligible()
 * - thread_set_uneligible()
 * - thread_insert_eligible()
 */
void thread_move_last(pok_thread_t* t)
{
    if(thread_is_eligible(t)) {
        thread_set_uneligible(t);
        thread_insert_eligible(t, t->priority);
    }
}

/**
 * @funcname thread_process_delayed_event
 *
 * @description
 * The callback of a thread's delayed event: calls the function the event was
 * set for.
 *
 * @params
 * @table
 * @row{handler_id, uint16_t, [in] The thread's ID.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_PROCESS_DELAYED_EVENT_01}:
 *   @p thread_process_delayed_event() shall run the action that a delayed event
 *   of a process was set for, at its time.
 *   @traced_from{SRQ_JET_TIME_008}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_PROCESS_DELAYED_EVENT_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_PROCESS_DELAYED_EVENT_01}:
 *   @p thread_process_delayed_event() shall call the thread's
 *   @p thread_delayed_func for the thread of the handler ID.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_PROCESS_DELAYED_EVENT_01}
 *
 * @design
 * 1. Set @p t to the address of
 *    @p{current_partition_arinc->threads[handler_id]}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_PROCESS_DELAYED_EVENT_01}
 * 2. Call the function @p{t->thread_delayed_func} with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_PROCESS_DELAYED_EVENT_01}
 *
 * @calls
 * - @p{t->thread_delayed_func()} (indirect)
 */
static void thread_process_delayed_event(uint16_t handler_id)
{
    pok_thread_t* t = &current_partition_arinc->threads[handler_id];
    t->thread_delayed_func(t);
}

/**
 * @funcname thread_delay_event
 *
 * @description
 * Sets a thread's delayed event: a function called for the thread at a system
 * time.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @row{delay_time, pok_time_t, [in] The system time.}
 * @row{thread_delayed_func, void (*)(pok_thread_t* t), [in] The function.}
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
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_01}: @p thread_delay_event()
 *   shall arrange for an action to be done for a process at a time, replacing
 *   the action set before.
 *   @traced_from{SRQ_JET_TIME_005}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_01}: @p thread_delay_event()
 *   shall set @p thread_delayed_func of @p t to @p thread_delayed_func and its
 *   @p calendar_limit to @p{POK_TIME_INFINITY}, and call @p delayed_event_add()
 *   once with @p partition_delayed_events of the partition,
 *   @p{thread_delayed_event} of @p t, @p delay_time, the index of @p t in
 *   @p threads and @p{thread_process_delayed_event}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_01}
 * 2. Set @p{t->thread_delayed_func} to @p thread_delayed_func.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_01}
 * 3. Set @p{t->calendar_limit} to @p{POK_TIME_INFINITY}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_01}
 * 4. Call @p delayed_event_add() with the arguments the address of
 *    @p{part->partition_delayed_events}, the address of
 *    @p{t->thread_delayed_event}, @p delay_time, @p{t - part->threads} and the
 *    address of @p{thread_process_delayed_event}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_01}
 *
 * @calls
 * - delayed_event_add()
 */
void thread_delay_event(pok_thread_t* t, pok_time_t delay_time,
	void (*thread_delayed_func)(pok_thread_t* t))
{
    pok_partition_arinc_t* part = current_partition_arinc;

    t->thread_delayed_func = thread_delayed_func;
    // A system time, unless the caller knows better.
    t->calendar_limit = POK_TIME_INFINITY;

    delayed_event_add(&part->partition_delayed_events,
	&t->thread_delayed_event, delay_time,
	t - part->threads,
	&thread_process_delayed_event);
}

/**
 * @funcname thread_deadline_occured
 *
 * @description
 * The callback of a thread's deadline event: reports the missed deadline (debug
 * output) and raises the deadline missed error.
 *
 * @params
 * @table
 * @row{handler_id, uint16_t, [in] The thread's ID.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{thread, pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_DEADLINE_OCCURED_01}:
 *   @p thread_deadline_occured() shall report that a process missed its
 *   deadline, as a deadline missed error.
 *   @traced_from{SRQ_JET_THR_012}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_DEADLINE_OCCURED_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_DEADLINE_OCCURED_01}:
 *   @p thread_deadline_occured() shall call @p printf_debug() (@p printf() with
 *   @p{POK_NEEDS_DEBUG}) with
 *   @p{"[%%lld] Deadline miss occured for thread %%s (Id: %%d, Part: %%d)\n"},
 *   the result of @p jet_system_time(), @p name of the thread
 *   @p{threads[handler_id]}, @p handler_id and @p partition_id of
 *   @p current_partition, and then @p pok_thread_emit_deadline_missed() with
 *   that thread.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_DEADLINE_OCCURED_01}
 *
 * @design
 * 1. Set @p thread to the address of
 *    @p{current_partition_arinc->threads[handler_id]}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_DEADLINE_OCCURED_01}
 * 2. Evaluate @p{printf_debug("[%%lld] Deadline miss occured for thread %%s
 *    (Id: %%d, Part: %%d)\n", (signed long long)jet_system_time(),
 *    thread->name, (signed int)handler_id, current_partition->partition_id)}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_DEADLINE_OCCURED_01}
 * 3. Call @p pok_thread_emit_deadline_missed() with the argument @p thread.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_DEADLINE_OCCURED_01}
 *
 * @calls
 * - printf()
 * - ja_system_time()
 * - pok_thread_emit_deadline_missed()
 */
static void thread_deadline_occured(uint16_t handler_id)
{
    pok_thread_t* thread = &current_partition_arinc->threads[handler_id];
    printf_debug("[%lld] Deadline miss occured for thread %s (Id: %d, Part: %d)\n",
                 (signed long long)jet_system_time(), thread->name,
                 (signed int)handler_id,
             current_partition->partition_id);
    pok_thread_emit_deadline_missed(thread);

    // TODO: if error was ignored, what to do?
}

/**
 * @funcname thread_set_deadline
 *
 * @description
 * Sets (or moves) a thread's deadline event.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @row{deadline_time, pok_time_t, [in] The deadline.}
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
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_SET_DEADLINE_01}:
 *   @p thread_set_deadline() shall set or move the deadline of a process to a
 *   time.
 *   @traced_from{SRQ_JET_THR_012, SRQ_JET_THR_011, SRQ_JET_THR_022}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_SET_DEADLINE_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_SET_DEADLINE_01}:
 *   @p thread_set_deadline() shall call @p delayed_event_add() once with
 *   @p partition_delayed_events of the partition, @p{thread_deadline_event} of
 *   @p t, @p deadline_time, the index of @p t in @p threads and
 *   @p{thread_deadline_occured}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_SET_DEADLINE_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_DEADLINE_01}
 * 2. Call @p delayed_event_add() with the arguments the address of
 *    @p{part->partition_delayed_events}, the address of
 *    @p{t->thread_deadline_event}, @p deadline_time, @p{t - part->threads} and
 *    the address of @p{thread_deadline_occured}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SET_DEADLINE_01}
 *
 * @calls
 * - delayed_event_add()
 */
void thread_set_deadline(pok_thread_t* t, pok_time_t deadline_time)
{

    pok_partition_arinc_t* part = current_partition_arinc;
    delayed_event_add(&part->partition_delayed_events,
	&t->thread_deadline_event, deadline_time,
        t - part->threads,
	&thread_deadline_occured);
}

/**
 * @funcname thread_calendar_changed
 *
 * @description
 * Works out again at which system time the waits of the current partition end
 * that last until a calendar time, after a partition has set the calendar time.
 * Called with local preemption disabled.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a thread}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{t, pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_01}: For each process
 *   of the current partition that waits until a calendar time,
 *   @p thread_calendar_changed() shall let the wait end at the system time at
 *   which the calendar time is this one now.
 *   @traced_from{SRQ_JET_TIME_016}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_01}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_02}:
 *   @p thread_calendar_changed() shall leave all other delayed events of the
 *   processes as they are.
 *   @traced_from{SRQ_JET_TIME_016}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_01}: For each of the
 *   first @p nthreads_used threads of the partition for which
 *   @p delayed_event_is_active() returns true for @p thread_delayed_event and
 *   whose @p calendar_limit is not infinite, @p thread_calendar_changed() shall
 *   call @p delayed_event_add() once with @p partition_delayed_events of the
 *   partition, this event, the result of @p jet_calendar_to_system() for this
 *   @p{calendar_limit}, the index of the thread and
 *   @p{thread_process_delayed_event}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_02}: If
 *   @p delayed_event_is_active() returns false for @p thread_delayed_event of a
 *   thread, or its @p calendar_limit is infinite, @p thread_calendar_changed()
 *   shall not change the thread.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{part->nthreads_used},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_02}
 *    1. Set @p t to the address of @p{part->threads[i]}.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_01}
 *    2. If @p{delayed_event_is_active(&t->thread_delayed_event)} is true and
 *       @p{pok_time_is_infinity(t->calendar_limit)} is false:
 *       1. Call @p delayed_event_add() with the arguments the address of
 *          @p{part->partition_delayed_events}, the address of
 *          @p{t->thread_delayed_event},
 *          @p{jet_calendar_to_system(t->calendar_limit)}, @p{(uint16_t) i} and
 *          the address of @p{thread_process_delayed_event}.
 *          @llrref{LLRQ_THREAD_INTERNAL_THREAD_CALENDAR_CHANGED_01}
 *
 * @calls
 * - delayed_event_is_active()
 * - jet_calendar_to_system()
 * - delayed_event_add()
 */
void thread_calendar_changed(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    for(uint32_t i = 0U; i < part->nthreads_used; i++) {
        pok_thread_t* t = &part->threads[i];

        if(delayed_event_is_active(&t->thread_delayed_event)
            && !pok_time_is_infinity(t->calendar_limit)) {
            delayed_event_add(&part->partition_delayed_events,
                &t->thread_delayed_event,
                jet_calendar_to_system(t->calendar_limit),
                (uint16_t) i, &thread_process_delayed_event);
        }
    }
}

/**
 * @funcname thread_delay_event_cancel
 *
 * @description
 * Cancels a thread's delayed event, if it is set.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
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
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_CANCEL_01}:
 *   @p thread_delay_event_cancel() shall cancel the delayed action of a
 *   process, if it is set.
 *   @traced_from{SRQ_JET_TIME_005}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_CANCEL_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_CANCEL_01}:
 *   @p thread_delay_event_cancel() shall call @p delayed_event_remove() once
 *   with @p partition_delayed_events of the partition and
 *   @p{thread_delayed_event} of @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_CANCEL_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_CANCEL_01}
 * 2. Call @p delayed_event_remove() with the arguments the address of
 *    @p{part->partition_delayed_events} and the address of
 *    @p{t->thread_delayed_event}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_DELAY_EVENT_CANCEL_01}
 *
 * @calls
 * - delayed_event_remove()
 */
void thread_delay_event_cancel(pok_thread_t* t)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    delayed_event_remove(&part->partition_delayed_events,
	&t->thread_delayed_event);
}


/**
 * @funcname thread_stop
 *
 * @description
 * Stops a thread in NORMAL mode: it leaves every queue (except the error
 * handler's), its events are cancelled, and it releases the partition's lock if
 * it held it.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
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
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_STOP_01}: @p thread_stop() shall set the
 *   state of a process to @p{POK_STATE_STOPPED} and take it out of the ready
 *   processes and of every wait queue.
 *   @traced_from{SRQ_JET_THR_009, SRQ_JET_THR_019}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_STOP_01,
 *     LLRQ_THREAD_INTERNAL_THREAD_STOP_03, LLRQ_THREAD_INTERNAL_THREAD_STOP_04}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_STOP_02}: @p thread_stop() shall cancel
 *   the delayed action and the deadline of the process.
 *   @traced_from{SRQ_JET_THR_009, SRQ_JET_THR_019}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_STOP_01}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_STOP_03}: @p thread_stop() shall release
 *   the lock of preemption that the process holds.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_STOP_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_STOP_01}: @p thread_stop() shall set
 *   @p state of @p t to @p{POK_STATE_STOPPED}, and call
 *   @p thread_set_uneligible() and @p thread_delay_event_cancel() with @p t,
 *   @p delayed_event_remove() with the delayed events of the partition and
 *   @p{thread_deadline_event} of @p t, and @p pok_thread_wq_remove() with @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_STOP_01,
 *     HLRQ_THREAD_INTERNAL_THREAD_STOP_02}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_STOP_02}: If and only if @p lock_level
 *   of the partition is not 0 and @p thread_locked is @p t, @p thread_stop()
 *   shall set @p lock_level to 0 and call @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_STOP_03}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_STOP_03}: If and only if
 *   @p is_unrecoverable of @p t is true, @p thread_stop() shall set it to
 *   @p{FALSE} and decrement @p nthreads_unrecoverable of the partition.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_STOP_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_STOP_04}: @p thread_stop() shall set
 *   @p msection_entering of @p t to NULL, its @p socket_ports to 0 and its
 *   @p is_room_wanted to @p{FALSE}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_STOP_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_02},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_03}
 * 2. Set @p{t->state} to @p{POK_STATE_STOPPED}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_01}
 * 3. Call @p thread_set_uneligible() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_01}
 * 4. Call @p thread_delay_event_cancel() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_01}
 * 5. Call @p delayed_event_remove() with the arguments the address of
 *    @p{part->partition_delayed_events} and the address of
 *    @p{t->thread_deadline_event}. @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_01}
 * 6. Call @p pok_thread_wq_remove() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_01}
 * 7. If @p{part->lock_level} is not equal to @p{0U} and @p{part->thread_locked}
 *    is equal to @p{t}: @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_02}
 *    1. Set @p{current_partition_arinc->lock_level} to @p 0.
 *    2. Call @p pok_sched_local_invalidate().
 * 8. If @p{t->is_unrecoverable} is true:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_03}
 *    1. Set @p{t->is_unrecoverable} to @p{FALSE}.
 *    2. Decrement @p{part->nthreads_unrecoverable}.
 * 9. Set @p{t->msection_entering} to @p NULL.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_04}
 * 10. Set @p{t->socket_ports} to @p{0U}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_04}
 * 11. Set @p{t->is_room_wanted} to @p{FALSE}.
 *     @llrref{LLRQ_THREAD_INTERNAL_THREAD_STOP_04}
 *
 * @calls
 * - thread_set_uneligible()
 * - thread_delay_event_cancel()
 * - delayed_event_remove()
 * - pok_thread_wq_remove()
 * - pok_sched_local_invalidate()
 */
void thread_stop(pok_thread_t* t)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    assert(t->state != POK_STATE_STOPPED);
    t->state = POK_STATE_STOPPED;

    thread_set_uneligible(t);

    // Remove thread from all queues except one for error handler.
    thread_delay_event_cancel(t);

    delayed_event_remove(&part->partition_delayed_events,
	&t->thread_deadline_event);

    pok_thread_wq_remove(t);

    if((part->lock_level != 0U) && (part->thread_locked == t))
    {
        current_partition_arinc->lock_level = 0;
	pok_sched_local_invalidate(); // Thread could be non-highest priority thread when stopped.
    }

    if(t->is_unrecoverable)
    {
        t->is_unrecoverable = FALSE;
        part->nthreads_unrecoverable--;
    }

    t->msection_entering = NULL;
    t->socket_ports = 0U;
    t->is_room_wanted = FALSE;
}

/**
 * @funcname thread_is_waiting_allowed
 *
 * @description
 * Tells whether the current thread may wait: not while the partition is locked
 * (or in an init mode), not in the error handler. Waiting inside an msection,
 * or while another thread waits for this one to stop, is refused as an illegal
 * request of the thread.
 *
 * @return TRUE if the current thread may wait.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{kshd_current, jet_thread_shared_data_t *, The current thread's shared
 *   data}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{thread_current, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_01}: If the partition
 *   is not locked, the current process is not the error handler, it is in no
 *   critical section and no other process is stopping it,
 *   @p thread_is_waiting_allowed() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02}: If the partition
 *   is not locked, the current process is not the error handler, and it is in a
 *   critical section or another process is stopping it,
 *   @p thread_is_waiting_allowed() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_SYNC_005, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}: If the partition
 *   is locked or the current process is the error handler,
 *   @p thread_is_waiting_allowed() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_01}: If @p lock_level
 *   of the partition is not 0, or (with @p{POK_NEEDS_ERROR_HANDLING})
 *   @p thread_error of the partition is @p thread_current,
 *   @p thread_is_waiting_allowed() shall return @p{FALSE}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02}: If @p lock_level
 *   of the partition is 0, @p thread_error is not @p thread_current,
 *   @p msection_count of the shared data of the thread is 0 and its
 *   @p first_donator is NULL, @p thread_is_waiting_allowed() shall return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}: If @p lock_level
 *   of the partition is 0, @p thread_error is not @p thread_current, and
 *   @p msection_count of the shared data of the thread is not 0 or its
 *   @p first_donator is not NULL, @p thread_is_waiting_allowed() shall call
 *   @p pok_thread_emit_os_error() once with the thread and return @p{FALSE}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}
 * 2. Set @p thread_current to @p{part->thread_current}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}
 * 3. If @p{(part->lock_level != 0U) #ifdef POK_NEEDS_ERROR_HANDLING ||}
 *    @p{(part->thread_error == thread_current)} is true:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_01},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}
 *    1. Return @p{FALSE}.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_01}
 * 4. Set @p kshd_current to
 *    @p{part->kshd->tshd + (thread_current - part->threads)}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}
 * 5. If @p{kshd_current->msection_count} is not equal to @p{0U} or
 *    @p{thread_current->relations_stop.first_donator} is not NULL:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}
 *    2. Return @p{FALSE}.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_03}
 * 6. Return @p{TRUE}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_IS_WAITING_ALLOWED_02}
 *
 * @calls
 * - pok_thread_emit_os_error()
 */
pok_bool_t thread_is_waiting_allowed(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* thread_current = part->thread_current;

    // In the INIT_* mode lock level is positive, no need to check it
    // explicitely.
    if((part->lock_level != 0U)
#ifdef POK_NEEDS_ERROR_HANDLING
	|| (part->thread_error == thread_current) /* error thread cannot wait */
#endif
    ) {
        return FALSE;
    }

    jet_thread_shared_data_t* kshd_current = part->kshd->tshd
	+ (thread_current - part->threads);

    /*
     * It is prohibited to call waiting function inside msection, and when
     * someone waits us for terminate.
     *
     * Yes, we doesn't trust 'msection_count', which can be set from user space.
     */
    if((kshd_current->msection_count != 0U)
       || (thread_current->relations_stop.first_donator != NULL))
    {
        pok_thread_emit_os_error(thread_current);
        return FALSE;
    }

    return TRUE;
}


/**
 * @funcname thread_start
 *
 * @description
 * Makes a thread runnable in NORMAL mode, and eligible unless it is suspended.
 * The thread mustn't wait for anything.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_START_01}: @p thread_start() shall set
 *   the state of a process to @p{POK_STATE_RUNNABLE}.
 *   @traced_from{SRQ_JET_THR_009, SRQ_JET_THR_019}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_START_01}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_START_02}: If the process is not
 *   suspended, @p thread_start() shall make it ready.
 *   @traced_from{SRQ_JET_THR_009, SRQ_JET_THR_019}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_START_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_START_01}: @p thread_start() shall set
 *   @p state of @p t to @p{POK_STATE_RUNNABLE}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_START_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_START_02}: If and only if @p suspended
 *   of @p t is false, @p thread_start() shall call @p thread_set_eligible()
 *   with @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_START_02}
 *
 * @design
 * 1. Set @p{t->state} to @p{POK_STATE_RUNNABLE}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_START_01}
 * 2. If @p{t->suspended} is false:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_START_02}
 *    1. Call @p thread_set_eligible() with the argument @p t.
 *
 * @calls
 * - thread_set_eligible()
 */
void thread_start(pok_thread_t* t)
{
    t->state = POK_STATE_RUNNABLE;

    if(!t->suspended)
    {
        thread_set_eligible(t);
    }
}

/**
 * @funcname thread_wait
 *
 * @description
 * Makes a thread wait (for anything but suspension): it leaves the eligible
 * queue.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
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
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_WAIT_01}: @p thread_wait() shall set the
 *   state of a process of a partition in @p{NORMAL} mode to
 *   @p{POK_STATE_WAITING}, so that it is no longer ready.
 *   @traced_from{SRQ_JET_THR_006}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_WAIT_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_WAIT_01}: @p thread_wait() shall set
 *   @p state of @p t to @p{POK_STATE_WAITING} and call
 *   @p thread_set_uneligible() with @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_WAIT_01}
 *
 * @design
 * 1. Set @p{t->state} to @p{POK_STATE_WAITING}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAIT_01}
 * 2. Call @p thread_set_uneligible() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAIT_01}
 *
 * @calls
 * - thread_set_uneligible()
 */
void thread_wait(pok_thread_t* t)
{
    assert(current_partition_arinc->mode == POK_PARTITION_MODE_NORMAL);

    t->state = POK_STATE_WAITING;
    thread_set_uneligible(t);
}

/**
 * @funcname thread_wake_up
 *
 * @description
 * Wakes a waiting thread up: when its sleep is over, when the object it waits
 * for is available (it left the object's queue already), when its timeout fires
 * (the wait result is then TIMEOUT), or when its partition goes to NORMAL mode.
 * Usable as a callback.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_01}: @p thread_wake_up() shall
 *   set the state of a waiting process to @p{POK_STATE_RUNNABLE} and cancel the
 *   time-out of its wait.
 *   @traced_from{SRQ_JET_THR_006, SRQ_JET_IPC_020, SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_01}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_02}: If the process is still in
 *   a wait queue or entering a critical section, @p thread_wake_up() shall set
 *   the result of its wait to @p{ETIMEDOUT}.
 *   @traced_from{SRQ_JET_THR_006, SRQ_JET_IPC_020, SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_02,
 *     LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_03}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_03}: If the process is in no
 *   wait queue and is not entering a critical section, @p thread_wake_up()
 *   shall leave the result of its wait as it is.
 *   @traced_from{SRQ_JET_THR_006, SRQ_JET_IPC_020, SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_04}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_04}: If the process is not
 *   suspended, @p thread_wake_up() shall make it eligible to run.
 *   @traced_from{SRQ_JET_THR_006, SRQ_JET_IPC_020, SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_05}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_01}: @p thread_wake_up() shall
 *   set @p state of @p t to @p{POK_STATE_RUNNABLE} and its @p socket_ports to 0
 *   and its @p is_room_wanted to @p{FALSE}, and call
 *   @p thread_delay_event_cancel() with @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_02}: If @p list_empty() returns
 *   false for @p{wait_elem} of @p t, @p thread_wake_up() shall call
 *   @p list_del_init() for it and set @p wait_result of @p t to
 *   @p{ETIMEDOUT}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_02}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_03}: If @p list_empty() returns
 *   true for @p{wait_elem} of @p t and its @p msection_entering is not NULL,
 *   @p thread_wake_up() shall set @p wait_result of @p t to
 *   @p{ETIMEDOUT}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_02}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_04}: If @p list_empty() returns
 *   true for @p{wait_elem} of @p t and its @p msection_entering is NULL,
 *   @p thread_wake_up() shall leave @p wait_result of @p t as it is.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_03}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_05}: If and only if @p suspended
 *   of @p t is false, @p thread_wake_up() shall call @p thread_set_eligible()
 *   with @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_04}
 *
 * @design
 * 1. Set @p{t->state} to @p{POK_STATE_RUNNABLE}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_01}
 * 2. Set @p{t->socket_ports} to @p{0U}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_01}
 * 3. Set @p{t->is_room_wanted} to @p{FALSE}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_01}
 * 4. Call @p thread_delay_event_cancel() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_01}
 * 5. If @p{list_empty(&t->wait_elem)} is false:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_02}
 *    1. Call @p list_del_init() with the address of @p{t->wait_elem}.
 *    2. Set @p{t->wait_result} to @p{ETIMEDOUT}.
 * 6. Otherwise, if @p{t->msection_entering} is not NULL:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_03},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_04}
 *    1. Set @p{t->wait_result} to @p{ETIMEDOUT}.
 * 7. If @p{t->suspended} is false:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAKE_UP_05}
 *    1. Call @p thread_set_eligible() with the argument @p t.
 *
 * @calls
 * - thread_delay_event_cancel()
 * - list_empty()
 * - list_del_init()
 * - thread_set_eligible()
 */
void thread_wake_up(pok_thread_t* t)
{
    assert(t->state == POK_STATE_WAITING);

    t->state = POK_STATE_RUNNABLE;
    t->socket_ports = 0U;
    t->is_room_wanted = FALSE;

    // For the case 3. Cancel possible timeout.
    thread_delay_event_cancel(t);

    if(!list_empty(&t->wait_elem))
    {
        // Case 2.

        // Cancel wait on object.
        list_del_init(&t->wait_elem);
        // Set flag that we has been interrupted by timeout.
        t->wait_result = ETIMEDOUT;
    }
    else if(t->msection_entering != NULL)
    {
	t->wait_result = ETIMEDOUT;
    }
    else
    {
        // Neither waiting on an object nor entering a section.
    }

    if(!t->suspended)
    {
        thread_set_eligible(t);
    }
}


/**
 * @funcname thread_wait_timed
 *
 * @description
 * Makes a thread wait until a time, when it is woken up.
 *
 * @params
 * @table
 * @row{thread, pok_thread_t *, [in,out] The thread.}
 * @row{time, pok_time_t, [in] The time (not infinite).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_WAIT_TIMED_01}: @p thread_wait_timed()
 *   shall make a process wait until a finite time, when it is woken.
 *   @traced_from{SRQ_JET_THR_006, SRQ_JET_TIME_005}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_WAIT_TIMED_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_WAIT_TIMED_01}: @p thread_wait_timed()
 *   shall call @p thread_wait() with @p thread and then @p thread_delay_event()
 *   with @p thread, @p{time} and @p{thread_wake_up}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_WAIT_TIMED_01}
 *
 * @design
 * 1. Call @p thread_wait() with the argument @p thread.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAIT_TIMED_01}
 * 2. Call @p thread_delay_event() with the arguments @p thread, @p{time} and
 *    the address of @p{thread_wake_up}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_WAIT_TIMED_01}
 *
 * @calls
 * - thread_wait()
 * - thread_delay_event()
 */
void thread_wait_timed(pok_thread_t *thread, pok_time_t time)
{
    assert(thread != NULL);
    assert(!pok_time_is_infinity(time));

    thread_wait(thread);
    thread_delay_event(thread, time, &thread_wake_up);
}


/**
 * @funcname thread_suspend
 *
 * @description
 * Suspends a thread (not suspended already): it leaves the eligible queue.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_SUSPEND_01}: @p thread_suspend() shall
 *   suspend a process, so that it is no longer ready.
 *   @traced_from{SRQ_JET_THR_008, SRQ_JET_THR_018, SRQ_JET_THR_006}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_01}: @p thread_suspend() shall
 *   set @p suspended of @p t to @p{TRUE} and call @p thread_set_uneligible()
 *   once with @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_SUSPEND_01}
 *
 * @design
 * 1. Set @p{t->suspended} to @p{TRUE}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_01}
 * 2. Call @p thread_set_uneligible() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_01}
 *
 * @calls
 * - thread_set_uneligible()
 */
void thread_suspend(pok_thread_t* t)
{
    t->suspended = TRUE;
    thread_set_uneligible(t);
}

/**
 * @funcname thread_resume_waited
 *
 * @description
 * The callback of a timed suspension that ran out: the thread is runnable
 * again, with the wait result TIMEOUT.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_RESUME_WAITED_01}:
 *   @p thread_resume_waited() shall end the timed suspension of a process whose
 *   time ran out, making it ready again in the state @p{POK_STATE_RUNNABLE}
 *   with the result of its wait @p{ETIMEDOUT}.
 *   @traced_from{SRQ_JET_THR_006}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_RESUME_WAITED_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_RESUME_WAITED_01}:
 *   @p thread_resume_waited() shall set @p suspended of @p t to @p{FALSE}, its
 *   @p state to @p{POK_STATE_RUNNABLE} and its @p wait_result to
 *   @p{ETIMEDOUT}, and call @p thread_set_eligible() with @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_RESUME_WAITED_01}
 *
 * @design
 * 1. Set @p{t->suspended} to @p{FALSE}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_WAITED_01}
 * 2. Set @p{t->state} to @p{POK_STATE_RUNNABLE}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_WAITED_01}
 * 3. Set @p{t->wait_result} to @p{ETIMEDOUT}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_WAITED_01}
 * 4. Call @p thread_set_eligible() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_WAITED_01}
 *
 * @calls
 * - thread_set_eligible()
 */
static void thread_resume_waited(pok_thread_t* t)
{
    assert(t->state == POK_STATE_WAITING);

    t->suspended = FALSE;
    t->state = POK_STATE_RUNNABLE;

    // Set flag that we has been interrupted by timeout.
    t->wait_result = ETIMEDOUT;

    thread_set_eligible(t);
}

/**
 * @funcname thread_suspend_timed
 *
 * @description
 * Suspends the current thread for a duration (ARINC 653 allows a timed
 * suspension of the current thread only, which waits for nothing else).
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @row{time, pok_time_t, [in] The duration.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_SUSPEND_TIMED_01}:
 *   @p thread_suspend_timed() shall suspend the current process until the end
 *   of a duration.
 *   @traced_from{SRQ_JET_THR_006}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_TIMED_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_TIMED_01}:
 *   @p thread_suspend_timed() shall set @p suspended of @p t to @p{TRUE}, and
 *   then call @p thread_set_uneligible() with @p t, @p thread_wait() with @p t,
 *   and @p thread_delay_event() with @p t, the result of @p pok_time_add() for
 *   the result of @p jet_system_time() and @p{time}, and
 *   @p{thread_resume_waited}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_SUSPEND_TIMED_01}
 *
 * @design
 * 1. Set @p{t->suspended} to @p{TRUE}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_TIMED_01}
 * 2. Call @p thread_set_uneligible() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_TIMED_01}
 * 3. Call @p thread_wait() with the argument @p t.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_TIMED_01}
 * 4. Call @p thread_delay_event() with the arguments @p t,
 *    @p{pok_time_add(jet_system_time(), time)} and the address of
 *    @p{thread_resume_waited}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_SUSPEND_TIMED_01}
 *
 * @calls
 * - thread_set_uneligible()
 * - thread_wait()
 * - thread_delay_event()
 * - pok_time_add()
 * - ja_system_time()
 */
void thread_suspend_timed(pok_thread_t* t, pok_time_t time)
{
    t->suspended = TRUE;
    thread_set_uneligible(t);
    thread_wait(t);
    thread_delay_event(t, pok_time_add(jet_system_time(), time),
        &thread_resume_waited);
}


/**
 * @funcname thread_resume
 *
 * @description
 * Resumes a suspended thread: a timed suspension is cancelled (wait result OK),
 * and a runnable thread becomes eligible.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_RESUME_01}: @p thread_resume() shall end
 *   the suspension of a process and, if the process is then runnable, make it
 *   ready again.
 *   @traced_from{SRQ_JET_THR_008, SRQ_JET_THR_018}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_RESUME_01,
 *     LLRQ_THREAD_INTERNAL_THREAD_RESUME_04}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_RESUME_02}: If the process is in a timed
 *   suspension, @p thread_resume() shall end it, setting the state of the
 *   process to @p{POK_STATE_RUNNABLE} and the result of its wait to
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_RESUME_02}
 * - @hlrid{HLRQ_THREAD_INTERNAL_THREAD_RESUME_03}: If the process is not in a
 *   timed suspension, @p thread_resume() shall leave its state and the result
 *   of its wait as they are.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_INTERNAL_THREAD_RESUME_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_RESUME_01}: @p thread_resume() shall set
 *   @p suspended of @p t to @p{FALSE}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_RESUME_01}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_RESUME_02}: If
 *   @p delayed_event_is_active() returns true for @p{thread_delayed_event} of
 *   @p t and its @p thread_delayed_func is @p{thread_resume_waited},
 *   @p thread_resume() shall set @p state of @p t to @p{POK_STATE_RUNNABLE},
 *   call @p thread_delay_event_cancel() with @p t and set its @p wait_result to
 *   @p{EOK}.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_RESUME_02}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_RESUME_03}: If
 *   @p delayed_event_is_active() returns false for @p{thread_delayed_event} of
 *   @p t, or its @p thread_delayed_func is another function, @p thread_resume()
 *   shall leave its @p state, its delayed event and its @p wait_result as they
 *   are.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_RESUME_03}
 * - @llrid{LLRQ_THREAD_INTERNAL_THREAD_RESUME_04}: If and only if @p state of
 *   @p t is then @p{POK_STATE_RUNNABLE}, @p thread_resume() shall call
 *   @p thread_set_eligible() with @p t.
 *   @traced_from{HLRQ_THREAD_INTERNAL_THREAD_RESUME_01}
 *
 * @design
 * 1. Set @p{t->suspended} to @p{FALSE}.
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_01}
 * 2. If @p{delayed_event_is_active(&t->thread_delayed_event) &&}
 *    @p{(t->thread_delayed_func == &thread_resume_waited)} holds:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_02},
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_03}
 *    1. Set @p{t->state} to @p{POK_STATE_RUNNABLE}.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_02}
 *    2. Call @p thread_delay_event_cancel() with the argument @p t.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_02}
 *    3. Set @p{t->wait_result} to @p{EOK}.
 *       @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_02}
 * 3. If @p{t->state} is equal to @p{POK_STATE_RUNNABLE}:
 *    @llrref{LLRQ_THREAD_INTERNAL_THREAD_RESUME_04}
 *    1. Call @p thread_set_eligible() with the argument @p t.
 *
 * @calls
 * - delayed_event_is_active()
 * - thread_delay_event_cancel()
 * - thread_set_eligible()
 */
void thread_resume(pok_thread_t* t)
{
    t->suspended = FALSE;
    if(delayed_event_is_active(&t->thread_delayed_event)
	&& (t->thread_delayed_func == &thread_resume_waited))
    {
	// We are waited on timer for suspencion. Cancel that waiting.
	t->state = POK_STATE_RUNNABLE;

	thread_delay_event_cancel(t);

        // Set flag that we doesn't hit timeout.
        t->wait_result = EOK;
    }

    if(t->state == POK_STATE_RUNNABLE)
    {
        thread_set_eligible(t);
    }
}
