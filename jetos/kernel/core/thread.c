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
 * Modified by Kirill Brazhnikov, 2026-10-31: pok_thread_create() rejects
 * a period that is not positive or not a multiple of the partition
 * period (INVALID_CONFIG for ARINC CREATE_PROCESS), a negative time
 * capacity, and reports an out-of-range priority as a parameter error
 * (INVALID_PARAM).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: the period is no longer
 * required to be a multiple of the partition period, which is always the
 * major frame here and so wrong for partitions with several windows per
 * frame (it rejected processes of existing benchmarks).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * discarded results are cast to void; if-else-if chains end with else;
 * deviations are documented where a guideline can't be followed. The time
 * parameters of pok_thread_sleep(), pok_thread_sleep_until() and
 * pok_thread_suspend() are renamed, so that they don't hide libpok's time().
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: one declarator per
 * declaration; increments and assignments are separate statements; operands of
 * mixed precedence are parenthesized; deviations are documented where a
 * guideline can't be followed; pok_thread_wq_add_prio() finds the insertion
 * point with a while loop that doesn't change the list. Long lines are wrapped
 * at 80 columns. Times from the user are added with pok_time_add(), which can't
 * overflow; pok_thread_sleep_until() compiles again; the msection wait queue
 * checks use assert_os().
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: jet_thread_shared_data_t, list_head_t, msection_t,
 * msection_wq_t.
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
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: an HLR of pok_thread_stop_target()
 * states the result POK_ERRNO_UNAVAILABLE for a caller that stops a process
 * which another one is already stopping; the design of
 * pok_thread_wq_get_nwaits() describes its loop; the checks of the data that
 * the partition gives (critical sections, wait queues, thread IDs) report a bad
 * value as an illegal request and refuse the call (POK_ERRNO_EFAULT or
 * POK_ERRNO_EINVAL), instead of assertions (assert_os());
 * pok_thread_sleep_until(), compiled only with POK_NEEDS_THREAD_SLEEP_UNTIL,
 * which no configuration defines, has no requirements and no design.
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
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e. A code of
 * two meanings becomes two error numbers, each with its own HLR: ESRCH and
 * ERANGE in pok_thread_set_priority(), ERANGE and EFAULT in
 * pok_thread_create(), ENOTSUP and EPERM in pok_thread_resume() and
 * pok_thread_suspend_target(), ENOTSUP and EDEADLK in pok_thread_suspend() and
 * pok_sched_end_period().
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: jet_msection_wq_notify() and
 * jet_msection_wq_size() look at no more threads than the partition has
 * created: a wait queue that goes on after them is an illegal request (EINVAL).
 * jet_msection_wq_size() never returned if the links of the queue, which the
 * partition writes, made a loop of waiting threads.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: pok_thread_create() creates no
 * more processes than the configuration gives. A partition without an error
 * handler could create one more: it took the place of the error handler, which
 * could no longer be created.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: pok_thread_create() creates
 * processes in a POSIX partition in NORMAL mode, too, and no other process of
 * the partition runs meanwhile.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: pok_thread_create() takes a stack
 * in memory that the partition gives, and pok_thread_get_status() returns its
 * address. jet_thread_cpu_time().
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: jet_thread_set_schedparam() and
 * jet_thread_set_schedprio() for the functions of POSIX, and
 * jet_msection_wait_until() for those with a time limit.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: a wait until a calendar time
 * follows the clock if a partition sets it. jet_socket_wait(): a wait for a
 * message of the sockets. jet_socket_wait_room(): a wait for room in a port.
 */

/**
 * @file
 * The ARINC 653 process (thread) services of the kernel: create, start,
 * stop, suspend and resume threads, priorities, periodic waits and
 * replenish, the msections (critical sections shared with user space) with
 * their wait queues, and the thread wait queues of the ports.
 */

#include <config.h>

#include <types.h>

#include <core/debug.h>
#include <core/error.h>
#include <core/thread.h>
#include <core/sched_arinc.h>
#include <core/partition.h>
#include <core/time.h>
#include <libc.h>

#include <core/instrumentation.h>

#include "thread_internal.h"
#include <core/uaccess.h>

#include <system_limits.h>
#include <core/syscall.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
 * helpers return the kernel address of user memory as a pointer to void,
 * which is converted to the type of the object the user passed.
 * MISRA C:2025 Rule 18.4 deviation (this file): thread and object IDs are
 * the index of an element, computed as the difference between its address
 * and the start of its array; the end of the thread array is its start plus
 * the number of threads used.
 */

/*
 * MISRA C:2025 Rule 15.1 deviation (this file): forward gotos to out
 * (and to suspend_timed) leave a function through its common exit path,
 * which restores the scheduler state in one place.
 */


/**
 * @funcname find_thread
 *
 * @description
 * Finds a thread of the current partition by name (case insensitive); the main
 * and error threads aren't searchable.
 *
 * @params
 * @table
 * @row{name, const char[MAX_NAME_LENGTH], [in] The name, in kernel memory.}
 * @endtable
 *
 * @return The thread, or NULL.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{t, pok_thread_t *, The thread looked at}
 * @row{t_end, pok_thread_t *, The end of the threads used}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_FIND_THREAD_01}: If a created process of the current
 *   partition other than the main process and the error handler has the name
 *   @p name, without regard to case, @p find_thread() shall return the address
 *   of the first such process.
 *   @traced_from{SRQ_JET_THR_003, SRQ_JET_CFG_004}
 *   @traces_to{LLRQ_THREAD_FIND_THREAD_01}
 * - @hlrid{HLRQ_THREAD_FIND_THREAD_02}: @p find_thread() shall not find the
 *   main process and the error handler.
 *   @traced_from{SRQ_JET_THR_015}
 *   @traces_to{LLRQ_THREAD_FIND_THREAD_01, LLRQ_THREAD_FIND_THREAD_03}
 * - @hlrid{HLRQ_THREAD_FIND_THREAD_03}: If no created process of the current
 *   partition other than the main process and the error handler has the name
 *   @p name, without regard to case, @p find_thread() shall return @p NULL.
 *   @traced_from{SRQ_JET_THR_003, SRQ_JET_CFG_004}
 *   @traces_to{LLRQ_THREAD_FIND_THREAD_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_FIND_THREAD_01}: If @p pok_compare_names() returns 0 for
 *   @p name of one of the threads from @p{POK_PARTITION_ARINC_MAIN_THREAD_ID}
 *   plus 1 below @p nthreads_used of the partition and @p name,
 *   @p find_thread() shall return the address of the first such thread.
 *   @traced_from{HLRQ_THREAD_FIND_THREAD_01, HLRQ_THREAD_FIND_THREAD_02}
 * - @llrid{LLRQ_THREAD_FIND_THREAD_02}: If @p pok_compare_names() returns a
 *   value other than 0 for each of these threads, @p find_thread() shall return
 *   NULL.
 *   @traced_from{HLRQ_THREAD_FIND_THREAD_03}
 * - @llrid{LLRQ_THREAD_FIND_THREAD_03}: With @p{POK_NEEDS_ERROR_HANDLING},
 *   @p find_thread() shall not compare the name of @p thread_error of the
 *   partition.
 *   @traced_from{HLRQ_THREAD_FIND_THREAD_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_FIND_THREAD_01}, @llrref{LLRQ_THREAD_FIND_THREAD_02}
 * 2. Set @p t_end to @p{part->threads + part->nthreads_used}.
 *    @llrref{LLRQ_THREAD_FIND_THREAD_01}, @llrref{LLRQ_THREAD_FIND_THREAD_02}
 * 3. Set @p t to the address of
 *    @p{part->threads[POK_PARTITION_ARINC_MAIN_THREAD_ID + 1U]}; then while
 *    @p t is not equal to @p t_end, repeat (after each pass: increment @p t):
 *    @llrref{LLRQ_THREAD_FIND_THREAD_01}, @llrref{LLRQ_THREAD_FIND_THREAD_02}
 *    1. If @p{part->thread_error} is equal to @p{t}:
 *       @llrref{LLRQ_THREAD_FIND_THREAD_03}
 *       1. Go on with the next pass of the loop.
 *    2. If @p{pok_compare_names(t->name, name)} is equal to @p 0:
 *       @llrref{LLRQ_THREAD_FIND_THREAD_01}
 *       1. Return @p t.
 * 4. Return @p NULL. @llrref{LLRQ_THREAD_FIND_THREAD_02}
 *
 * @calls
 * - pok_compare_names()
 */
static pok_thread_t* find_thread(const char name[MAX_NAME_LENGTH])
{
    pok_partition_arinc_t* part = current_partition_arinc;

    pok_thread_t* t;
    pok_thread_t* t_end = part->threads + part->nthreads_used;

    for(t = &part->threads[POK_PARTITION_ARINC_MAIN_THREAD_ID + 1U];
        t != t_end;
        t++)
    {
#ifdef POK_NEEDS_ERROR_HANDLING
		if(part->thread_error == t) {
		    continue; /* error thread is not searchable. */
		}
#endif
        if(pok_compare_names(t->name, name) == 0) {
            return t;
        }
    }

    return NULL;
}

/**
 * @funcname get_thread_by_id
 *
 * @description
 * Returns a thread of the current partition by its ID.
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The thread ID.}
 * @endtable
 *
 * @return The thread, or NULL for the main thread, the error thread or a thread
 *         not created.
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
 * - @hlrid{HLRQ_THREAD_GET_THREAD_BY_ID_01}: If @p id is the identifier of a
 *   created process of the current partition other than the main process and
 *   the error handler, @p get_thread_by_id() shall return the process.
 *   @traced_from{SRQ_JET_THR_003, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_GET_THREAD_BY_ID_02}
 * - @hlrid{HLRQ_THREAD_GET_THREAD_BY_ID_02}: If @p id is the identifier of the
 *   main process, of the error handler or of no created process of the current
 *   partition, @p get_thread_by_id() shall return @p NULL.
 *   @traced_from{SRQ_JET_THR_003, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_GET_THREAD_BY_ID_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_GET_THREAD_BY_ID_01}: If @p id is 0, or is not less than
 *   @p nthreads_used of the partition, or (with @p{POK_NEEDS_ERROR_HANDLING})
 *   @p{threads[id]} is @p thread_error, @p get_thread_by_id() shall return
 *   NULL.
 *   @traced_from{HLRQ_THREAD_GET_THREAD_BY_ID_02}
 * - @llrid{LLRQ_THREAD_GET_THREAD_BY_ID_02}: If @p id is not 0, is less than
 *   @p nthreads_used and @p{threads[id]} is not @p thread_error,
 *   @p get_thread_by_id() shall return the address of @p{threads[id]}.
 *   @traced_from{HLRQ_THREAD_GET_THREAD_BY_ID_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_GET_THREAD_BY_ID_01},
 *    @llrref{LLRQ_THREAD_GET_THREAD_BY_ID_02}
 * 2. If @p{(id == 0U) || (id >= part->nthreads_used) #ifdef}
 *    @p{POK_NEEDS_ERROR_HANDLING || (part->thread_error == &part->threads[id])}
 *    is true: @llrref{LLRQ_THREAD_GET_THREAD_BY_ID_01},
 *    @llrref{LLRQ_THREAD_GET_THREAD_BY_ID_02}
 *    1. Return @p NULL. @llrref{LLRQ_THREAD_GET_THREAD_BY_ID_01}
 * 3. Return the address of @p{part->threads[id]}.
 *    @llrref{LLRQ_THREAD_GET_THREAD_BY_ID_02}
 *
 * @calls
 * None.
 */
static pok_thread_t* get_thread_by_id(pok_thread_id_t id)
{
	pok_partition_arinc_t* part = current_partition_arinc;

	if((id == 0U) /* main thread have no id*/
		|| (id >= part->nthreads_used) /* thread is not created yet */
#ifdef POK_NEEDS_ERROR_HANDLING
		/* error thread has no id */
		|| (part->thread_error == &part->threads[id])
#endif
        ) {
        return NULL;
    }

	return &part->threads[id];
}


/**
 * @funcname pok_thread_create
 *
 * @description
 * Creates a thread (ARINC 653 CREATE_PROCESS; in NORMAL mode only in a POSIX
 * partition): checks the attributes, the name and the entry point, initializes
 * the thread and returns its ID. No other thread of the partition runs
 * meanwhile: in NORMAL mode, it could create one, too. One element of the array
 * of threads is for the error handler: until the partition has created it, the
 * last one stays free.
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name.}
 * @row{entry, void * JET_USER, [in] The entry point.}
 * @row{attr, const pok_thread_attr_t * JET_USER, [in] Partition address of the
 *   attributes.}
 * @row{thread_id, pok_thread_id_t * JET_USER, [out] Partition address of the
 *   result.}
 * @endtable
 *
 * @return EOK; EPERM in NORMAL mode, except in a POSIX partition; EFAULT for a
 *         bad address; EAGAIN if the partition has as many processes as its
 *         configuration gives; ERANGE
 *         for a bad priority or time capacity; EFAULT for an entry point
 *         outside the partition's code or for a stack that the partition
 *         may not write to; EINVAL for a bad period; EEXIST for a
 *         name in use; ENOMEM if the stack can't be allocated.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_attr, const pok_thread_attr_t *, Kernel address of the attributes}
 * @row{k_name, const char *, Kernel address of the name}
 * @row{k_thread_id, pok_thread_id_t *, Kernel address of the result}
 * @row{nthreads_max, uint32_t, The most threads that the partition may have
 *   with the new one}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{ret, int32_t, The result}
 * @row{t, pok_thread_t *, The new thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_01}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition), may read
 *   @p attr and @p name and write @p thread_id, and has fewer processes than
 *   its configuration gives, the attributes are valid, no other process of the
 *   partition has the name and a stack of the size given is left or the
 *   attributes give the memory for it, @p pok_thread_create() shall create a
 *   process with the name, entry point, priority, period, time capacity,
 *   deadline and stack size given, store its identifier at @p thread_id and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_001, SRQ_JET_PART_020}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_06,
 *     LLRQ_THREAD_POK_THREAD_CREATE_14, LLRQ_THREAD_POK_THREAD_CREATE_16,
 *     LLRQ_THREAD_POK_THREAD_CREATE_18}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_02}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition) and has fewer
 *   processes than its configuration gives, the addresses are valid, and the
 *   priority is outside 1 to 239, or, with a valid priority and period, the
 *   time capacity is neither positive nor infinite, or the process is periodic
 *   with an infinite time capacity or one greater than its period,
 *   @p pok_thread_create() shall return @p{ERANGE} without creating a process.
 *   @traced_from{SRQ_JET_THR_014, SRQ_JET_THR_002}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_07,
 *     LLRQ_THREAD_POK_THREAD_CREATE_09, LLRQ_THREAD_POK_THREAD_CREATE_10,
 *     LLRQ_THREAD_POK_THREAD_CREATE_11}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_03}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition) and the
 *   partition may not read the attributes at @p attr or @p{MAX_NAME_LENGTH}
 *   bytes at @p name, or may not write the identifier at @p thread_id,
 *   @p pok_thread_create() shall return @p{EFAULT} without creating a process.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_02,
 *     LLRQ_THREAD_POK_THREAD_CREATE_03, LLRQ_THREAD_POK_THREAD_CREATE_04}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_04}: If the current partition is an
 *   ARINC 653 partition in @p{NORMAL} mode, @p pok_thread_create() shall return
 *   @p{EPERM} without creating a process.
 *   @traced_from{SRQ_JET_THR_001}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_05}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition), the
 *   addresses are valid and the partition has as many processes as its
 *   configuration gives (its main process and its error handler don't count,
 *   whether it has created the error handler or not), @p pok_thread_create()
 *   shall return @p{EAGAIN} without creating a process.
 *   @traced_from{SRQ_JET_THR_025}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_05}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_06}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition) and has fewer
 *   processes than its configuration gives, the addresses are valid, the
 *   priority is from 1 to 239 and the period is neither positive nor infinite,
 *   @p pok_thread_create() shall return @p{EINVAL} without creating a process.
 *   @traced_from{SRQ_JET_THR_014}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_08}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_07}: If the arguments are valid and
 *   another process of the current partition has the name,
 *   @p pok_thread_create() shall return @p{EEXIST} without creating a
 *   process.
 *   @traced_from{SRQ_JET_THR_014}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_13}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_08}: If the arguments are valid, no
 *   other process of the current partition has the name, no stack of the size
 *   given is left and the attributes don't give the memory for one,
 *   @p pok_thread_create() shall return @p{ENOMEM} without creating a process.
 *   @traced_from{SRQ_JET_MEM_008}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_15}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_09}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition) and has fewer
 *   processes than its configuration gives, the addresses are valid, the
 *   attributes are valid and the entry point is not in code that the partition
 *   can execute, @p pok_thread_create() shall return @p{EFAULT} without
 *   creating a process.
 *   @traced_from{SRQ_JET_THR_014, SRQ_JET_MEM_007}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_12}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_10}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition) and the
 *   addresses are valid, @p pok_thread_create() shall let no other process of
 *   the partition run from its check for a free place until the process is
 *   created or refused.
 *   @traced_from{SRQ_JET_PART_021}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_17}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_11}: If @p stack_addr of the
 *   attributes is not NULL, the process that @p pok_thread_create() creates
 *   shall have the @p stack_size bytes from this address on as its stack, and
 *   nothing from the memory for the stacks of the partition.
 *   @traced_from{SRQ_JET_MEM_025}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_14,
 *     LLRQ_THREAD_POK_THREAD_CREATE_18}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_CREATE_12}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition) and has fewer
 *   processes than its configuration gives, the addresses are valid, the
 *   attributes but those of the stack are valid, the entry point is in code
 *   that the partition can execute, @p stack_addr of the attributes is not
 *   NULL, and @p stack_size is 0 or the partition may not write so many bytes
 *   there, @p pok_thread_create() shall return @p{EFAULT} without creating a
 *   process.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_MEM_025}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_CREATE_19}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_01}: If @p jet_partition_may_create()
 *   returns false, @p pok_thread_create() shall return @p{EPERM}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_04}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_02}: If @p jet_partition_may_create()
 *   returns true and @p jet_user_to_kernel_typed_ro() returns NULL for @p attr,
 *   @p pok_thread_create() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_03}: If @p attr is readable and
 *   @p jet_user_to_kernel_typed() returns NULL for @p thread_id,
 *   @p pok_thread_create() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_04}: If @p thread_id is writable and
 *   @p jet_user_to_kernel_ro() returns NULL for @p name and
 *   @p{MAX_NAME_LENGTH}, @p pok_thread_create() shall return
 *   @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_05}: If these conversions give
 *   addresses, and @p nthreads_used of the partition is not less than
 *   @p nthreads (if @p thread_error is not NULL) or @p nthreads minus 1 (if
 *   @p thread_error is NULL), @p pok_thread_create() shall return @p{EAGAIN}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_05}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_06}: If @p nthreads_used is less than
 *   @p nthreads (if @p thread_error is not NULL) or @p nthreads minus 1 (if
 *   @p thread_error is NULL), @p pok_thread_create() shall set, in
 *   @p{threads[nthreads_used]}, @p entry to @p entry, and @p base_priority,
 *   @p period, @p time_capacity and @p deadline to @p priority, @p period,
 *   @p time_capacity and @p deadline of @p attr.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_07}: If @p base_priority is then
 *   greater than @p{MAX_PRIORITY_VALUE} or less than @p{MIN_PRIORITY_VALUE},
 *   @p pok_thread_create() shall return @p{ERANGE}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_08}: If the priority is valid, and
 *   @p period is not @p{POK_TIME_INFINITY} and not greater than 0,
 *   @p pok_thread_create() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_06}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_09}: If the period is valid, and
 *   @p time_capacity is not @p{POK_TIME_INFINITY} and not greater than 0,
 *   @p pok_thread_create() shall return @p{ERANGE}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_10}: If these checks pass,
 *   @p pok_time_is_infinity() returns false for @p period and true for
 *   @p time_capacity, @p pok_thread_create() shall return @p{ERANGE}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_11}: If these checks pass, @p period
 *   and @p time_capacity are finite and @p time_capacity is greater than
 *   @p period, @p pok_thread_create() shall return @p{ERANGE}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_12}: If these checks pass and
 *   @p jet_check_access_exec() returns false for @p entry,
 *   @p pok_thread_create() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_09}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_13}: If @p user_stack_addr is NULL, or
 *   @p user_stack_size is not 0 and @p jet_user_to_kernel() returns an address
 *   for both, @p pok_thread_create() shall copy the @p{MAX_NAME_LENGTH} bytes
 *   of the name to @p name of the thread with @p memcpy(), and return
 *   @p{EEXIST} if @p find_thread() returns a thread for it.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_07}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_14}: If @p find_thread() returns NULL,
 *   @p pok_thread_create() shall call @p thread_create() once with the thread.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_01,
 *     HLRQ_THREAD_POK_THREAD_CREATE_11}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_15}: If @p find_thread() returns NULL
 *   and @p thread_create() returns false, @p pok_thread_create() shall return
 *   @p{ENOMEM}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_08}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_16}: If @p thread_create() returns
 *   true, @p pok_thread_create() shall store @p nthreads_used at @p thread_id,
 *   increment @p nthreads_used and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_17}: If these conversions give
 *   addresses, @p pok_thread_create() shall call
 *   @p pok_preemption_local_disable() once before it reads @p nthreads_used,
 *   and @p pok_preemption_local_enable() once before it returns.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_10}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_18}: If @p jet_check_access_exec()
 *   returns true, @p pok_thread_create() shall set @p user_stack_addr and
 *   @p user_stack_size of the thread to @p stack_addr and @p stack_size of
 *   @p attr.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_01,
 *     HLRQ_THREAD_POK_THREAD_CREATE_11}
 * - @llrid{LLRQ_THREAD_POK_THREAD_CREATE_19}: If @p user_stack_addr of the
 *   thread is then not NULL, and @p user_stack_size is 0 or
 *   @p jet_user_to_kernel() returns NULL for both, @p pok_thread_create() shall
 *   return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_CREATE_12}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_CREATE_06}
 * 2. If @p{jet_partition_may_create()} is false:
 *    @llrref{LLRQ_THREAD_POK_THREAD_CREATE_01}
 *    1. Return @p{EPERM}.
 * 3. Set @p k_attr to @p{jet_user_to_kernel_typed_ro(attr)}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_CREATE_02}
 * 4. If @p k_attr is NULL: @llrref{LLRQ_THREAD_POK_THREAD_CREATE_02}
 *    1. Return @p{EFAULT}.
 * 5. Set @p k_thread_id to @p{jet_user_to_kernel_typed(thread_id)}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_CREATE_03}
 * 6. If @p k_thread_id is NULL: @llrref{LLRQ_THREAD_POK_THREAD_CREATE_03}
 *    1. Return @p{EFAULT}.
 * 7. Call @p jet_user_to_kernel_ro() with the arguments @p name and
 *    @p{MAX_NAME_LENGTH}, and store the result in @p k_name.
 *    @llrref{LLRQ_THREAD_POK_THREAD_CREATE_04}
 * 8. If @p k_name is NULL: @llrref{LLRQ_THREAD_POK_THREAD_CREATE_04}
 *    1. Return @p{EFAULT}.
 * 9. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_CREATE_17}
 * 10. Set @p nthreads_max to @p{part->nthreads}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_05},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_06}
 * 11. If @p{part->thread_error} is NULL:
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_05},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_06}
 *     1. Decrement @p nthreads_max.
 * 12. If @p{part->nthreads_used} is greater than or equal to @p{nthreads_max}:
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_05}
 *     1. Set @p ret to @p{EAGAIN}.
 *     2. Go to the label @p out.
 * 13. Set @p t to the address of @p{part->threads[part->nthreads_used]}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_06}
 * 14. Set @p{t->entry} to @p entry. @llrref{LLRQ_THREAD_POK_THREAD_CREATE_06}
 * 15. Set @p{t->base_priority} to @p{k_attr->priority}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_06}
 * 16. Set @p{t->period} to @p{k_attr->period}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_06}
 * 17. Set @p{t->time_capacity} to @p{k_attr->time_capacity}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_06}
 * 18. Set @p{t->deadline} to @p{k_attr->deadline}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_06}
 * 19. If @p{t->base_priority} is greater than @p{MAX_PRIORITY_VALUE} or
 *     @p{t->base_priority} is less than @p{MIN_PRIORITY_VALUE}:
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_07}
 *     1. Set @p ret to @p{ERANGE}.
 *     2. Go to the label @p out.
 * 20. If @p{t->period} is not equal to @p{POK_TIME_INFINITY} and @p{t->period}
 *     is less than or equal to @p 0: @llrref{LLRQ_THREAD_POK_THREAD_CREATE_08}
 *     1. Set @p ret to @p{EINVAL}.
 *     2. Go to the label @p out.
 * 21. If @p{t->time_capacity} is not equal to @p{POK_TIME_INFINITY} and
 *     @p{t->time_capacity} is less than or equal to @p 0:
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_09}
 *     1. Set @p ret to @p{ERANGE}.
 *     2. Go to the label @p out.
 * 22. If @p{pok_time_is_infinity(t->period)} is false:
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_10},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_11}
 *     1. If @p{pok_time_is_infinity(t->time_capacity)} is true:
 *        @llrref{LLRQ_THREAD_POK_THREAD_CREATE_10}
 *        1. Set @p ret to @p{ERANGE}.
 *        2. Go to the label @p out.
 *     2. If @p{t->time_capacity} is greater than @p{t->period}:
 *        @llrref{LLRQ_THREAD_POK_THREAD_CREATE_11}
 *        1. Set @p ret to @p{ERANGE}.
 *        2. Go to the label @p out.
 * 23. If @p{jet_check_access_exec(t->entry)} is false:
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_12}
 *     1. Set @p ret to @p{EFAULT}.
 *     2. Go to the label @p out.
 * 24. Set @p{t->user_stack_addr} to @p{k_attr->stack_addr}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_18}
 * 25. Set @p{t->user_stack_size} to @p{k_attr->stack_size}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_18}
 * 26. If @p{t->user_stack_addr} is not NULL, and @p{t->user_stack_size} is
 *     equal to @p{0U} or
 *     @p{jet_user_to_kernel(t->user_stack_addr, t->user_stack_size)} is NULL:
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_19}
 *     1. Set @p ret to @p{EFAULT}.
 *     2. Go to the label @p out.
 * 27. Call @p memcpy() with the arguments @p{t->name}, @p k_name and
 *     @p{MAX_NAME_LENGTH}. @llrref{LLRQ_THREAD_POK_THREAD_CREATE_13}
 * 28. If @p{find_thread(t->name)} is not NULL:
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_13}
 *     1. Set @p ret to @p{EEXIST}.
 *     2. Go to the label @p out.
 * 29. If @p{thread_create(t)} is false:
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_14},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_15},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_16}
 *     1. Set @p ret to @p{ENOMEM}. @llrref{LLRQ_THREAD_POK_THREAD_CREATE_15}
 *     2. Go to the label @p out. @llrref{LLRQ_THREAD_POK_THREAD_CREATE_15}
 * 30. Set @p{*k_thread_id} to @p{part->nthreads_used}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_16}
 * 31. Increment @p{part->nthreads_used}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_16}
 * 32. Set @p ret to @p{EOK}. @llrref{LLRQ_THREAD_POK_THREAD_CREATE_16}
 * 33. Label @p{out}: @llrref{LLRQ_THREAD_POK_THREAD_CREATE_17}
 * 34. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_17}
 * 35. Return @p ret. @llrref{LLRQ_THREAD_POK_THREAD_CREATE_05},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_07},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_08},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_09},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_10},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_11},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_12},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_13},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_15},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_16},
 *     @llrref{LLRQ_THREAD_POK_THREAD_CREATE_19}
 *
 * @calls
 * - jet_partition_may_create()
 * - jet_user_to_kernel_ro()
 * - jet_user_to_kernel()
 * - pok_preemption_local_disable()
 * - pok_time_is_infinity()
 * - jet_check_access_exec()
 * - memcpy()
 * - find_thread()
 * - thread_create()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_create (const char* JET_USER name,
    void* JET_USER                    entry,
    const pok_thread_attr_t* JET_USER attr,
    pok_thread_id_t* JET_USER         thread_id)
{
    int32_t ret;
    pok_thread_t* t;
    pok_partition_arinc_t* part = current_partition_arinc;

    if (!jet_partition_may_create()) {
        return EPERM;
    }

    const pok_thread_attr_t* JET_KUSER k_attr =
        jet_user_to_kernel_typed_ro(attr);
    if(k_attr == NULL) {
        return EFAULT;
    }

    pok_thread_id_t* JET_KUSER k_thread_id =
        jet_user_to_kernel_typed(thread_id);
    if(k_thread_id == NULL) {
        return EFAULT;
    }

    const char* JET_KUSER k_name = jet_user_to_kernel_ro(name, MAX_NAME_LENGTH);
    if(k_name == NULL) {
        return EFAULT;
    }

    /*
     * In NORMAL mode, another process of the partition could take the same
     * place, or the same name, if it ran before this function has finished.
     */
    pok_preemption_local_disable();

    uint32_t nthreads_max = part->nthreads;

#ifdef POK_NEEDS_ERROR_HANDLING
    /*
     * Until the partition has created its error handler, the last place is
     * kept for it: a process that took it would leave the partition without
     * an error handler.
     */
    if (part->thread_error == NULL) {
        nthreads_max--;
    }
#endif

    if (part->nthreads_used >= nthreads_max) {
        ret = EAGAIN;
        goto out;
    }

    t = &part->threads[part->nthreads_used];

    t->entry = entry;
    t->base_priority = k_attr->priority;
    t->period = k_attr->period;
    t->time_capacity = k_attr->time_capacity;
    t->deadline = k_attr->deadline;

    /*
     * Error codes follow ARINC CREATE_PROCESS: ERANGE and EFAULT become
     * INVALID_PARAM (priority, time capacity, entry point) and EINVAL
     * becomes INVALID_CONFIG (period inconsistent with the configuration).
     */
    if ((t->base_priority > MAX_PRIORITY_VALUE) ||
        (t->base_priority < MIN_PRIORITY_VALUE)) {
        ret = ERANGE;
        goto out;
    }

    /*
     * INFINITE_TIME_VALUE (-1) is the only valid non-positive period or
     * time capacity. pok_time_is_infinity() treats every negative value as
     * infinite, so compare with POK_TIME_INFINITY explicitly.
     */
    if ((t->period != POK_TIME_INFINITY) && (t->period <= 0)) {
        ret = EINVAL;
        goto out;
    }
    if ((t->time_capacity != POK_TIME_INFINITY) && (t->time_capacity <= 0)) {
        ret = ERANGE;
        goto out;
    }

    if(!pok_time_is_infinity(t->period))
    {
        if(pok_time_is_infinity(t->time_capacity)) {
            // periodic process must have definite time capacity
            ret = ERANGE;
            goto out;
        }

        if(t->time_capacity > t->period) {
            // for periodic process, time capacity <= period
            ret = ERANGE;
            goto out;
        }

        /*
         * The period is not checked against the partition period: the
         * configuration cannot set a partition period (base_part.period is
         * always the major frame), and a partition with several windows per
         * major frame has a shorter real period.
         */
   }

    // do at least basic check of entry point
    if (!jet_check_access_exec(t->entry)) {
        ret = EFAULT;
        goto out;
    }

    // The memory of a stack that the partition gives itself.
    t->user_stack_addr = k_attr->stack_addr;
    t->user_stack_size = k_attr->stack_size;
    if ((t->user_stack_addr != NULL) &&
        ((t->user_stack_size == 0U) ||
         (jet_user_to_kernel(t->user_stack_addr,
                             t->user_stack_size) == NULL))) {
        ret = EFAULT;
        goto out;
    }

    (void) memcpy(t->name, k_name, MAX_NAME_LENGTH);

    if(find_thread(t->name) != NULL) {
        ret = EEXIST;
        goto out;
    }

    if(!thread_create(t)) {
        ret = ENOMEM;
        goto out;
    }

    *k_thread_id = part->nthreads_used;

    part->nthreads_used++;

    ret = EOK;

out:
    pok_preemption_local_enable();

    return ret;
}

#ifdef POK_NEEDS_THREAD_SLEEP

/**
 * @funcname pok_thread_sleep
 *
 * @description
 * Makes the current thread sleep for a duration (TIMED_WAIT); a duration of 0
 * yields.
 *
 * @params
 * @table
 * @row{duration, const pok_time_t * JET_USER, [in] Partition address of the
 *   duration.}
 * @endtable
 *
 * @return EOK; EDEADLK if the thread may not wait;
 *         EFAULT for a bad address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_time, const pok_time_t *, Kernel address of the duration}
 * @row{kernel_time, pok_time_t, The duration}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SLEEP_01}: If the current process may wait
 *   and the partition may read the duration at @p duration,
 *   @p pok_thread_sleep() shall make the process wait for the duration, a
 *   duration of 0 making it yield to the ready processes of its priority, and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_006, SRQ_JET_THR_016}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SLEEP_03,
 *     LLRQ_THREAD_POK_THREAD_SLEEP_04, LLRQ_THREAD_POK_THREAD_SLEEP_05}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SLEEP_02}: If the current process may not
 *   wait, @p pok_thread_sleep() shall return @p{EDEADLK} without
 *   waiting.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SLEEP_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SLEEP_03}: If the current process may wait
 *   and the partition may not read the duration at @p duration,
 *   @p pok_thread_sleep() shall return @p{EFAULT} without waiting.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SLEEP_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_SLEEP_01}: If @p thread_is_waiting_allowed()
 *   returns false, @p pok_thread_sleep() shall return @p{EDEADLK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SLEEP_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SLEEP_02}: If @p thread_is_waiting_allowed()
 *   returns true and @p jet_user_to_kernel_typed_ro() returns NULL for
 *   @p duration, @p pok_thread_sleep() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SLEEP_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SLEEP_03}: If both checks pass,
 *   @p pok_thread_sleep() shall call @p pok_preemption_local_disable(), then
 *   the function below, then @p pok_preemption_local_enable(), and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SLEEP_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SLEEP_04}: If the duration (the value at
 *   @p duration) is 0, @p pok_thread_sleep() shall call @p thread_yield() with
 *   the current thread.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SLEEP_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SLEEP_05}: If the duration is not 0,
 *   @p pok_thread_sleep() shall call @p thread_wait_common() with the current
 *   thread and the duration.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SLEEP_01}
 *
 * @design
 * 1. If @p thread_is_waiting_allowed() is false:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_01}
 *    1. Return @p{EDEADLK}.
 * 2. Set @p k_time to @p{jet_user_to_kernel_typed_ro(duration)}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_02}
 * 3. If @p k_time is NULL: @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_02}
 *    1. Return @p{EFAULT}.
 * 4. Set @p kernel_time to the value at @p k_time.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_04},
 *    @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_05}
 * 5. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_03}
 * 6. If @p kernel_time is equal to @p 0:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_04}
 *    1. Call @p thread_yield() with the argument @p{current_thread}.
 * 7. Otherwise: @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_05}
 *    1. Call @p thread_wait_common() with the arguments @p{current_thread} and
 *       @p kernel_time.
 * 8. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_03}
 * 9. Return @p{EOK}. @llrref{LLRQ_THREAD_POK_THREAD_SLEEP_03}
 *
 * @calls
 * - thread_is_waiting_allowed()
 * - jet_user_to_kernel_ro()
 * - pok_preemption_local_disable()
 * - thread_yield()
 * - thread_wait_common()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_sleep(const pok_time_t* JET_USER duration)
{
    if(!thread_is_waiting_allowed()) {
        return EDEADLK;
    }

    const pok_time_t* JET_KUSER k_time = jet_user_to_kernel_typed_ro(duration);
    if(k_time == NULL) {
        return EFAULT;
    }
    pok_time_t kernel_time = *k_time;

    pok_preemption_local_disable();

    if(kernel_time == 0) {
        thread_yield(current_thread);
    }
    else {
        thread_wait_common(current_thread, kernel_time);
    }

	pok_preemption_local_enable();

	return EOK;
}
#endif

#ifdef POK_NEEDS_THREAD_SLEEP_UNTIL
/**
 * @funcname pok_thread_sleep_until
 *
 * @description
 * Makes the current thread sleep until a time.
 *
 * @params
 * @table
 * @row{until, const pok_time_t * JET_USER, [in] Partition address of the time.}
 * @endtable
 *
 * @return EOK; EDEADLK if the thread may not wait;
 *         EFAULT for a bad address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_time, const pok_time_t *, Kernel address of the time}
 * @row{kernel_time, pok_time_t, The time}
 * @endtable
 *
 * @hlr
 * None.
 *
 * @llr
 * None.
 *
 * @design
 * None.
 *
 * @calls
 * - thread_is_waiting_allowed()
 * - jet_user_to_kernel_ro()
 * - pok_preemption_local_disable()
 * - thread_wait_timed()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_sleep_until(const pok_time_t* JET_USER until)
{
	if(!thread_is_waiting_allowed()) {
		return EDEADLK;
	}

    const pok_time_t* JET_KUSER k_time = jet_user_to_kernel_typed_ro(until);
    if(k_time == NULL) {
        return EFAULT;
    }
    pok_time_t kernel_time = *k_time;

	pok_preemption_local_disable();

	thread_wait_timed(current_thread, kernel_time);
	pok_preemption_local_enable();

	return EOK;
}
#endif

/**
 * @funcname pok_thread_yield
 *
 * @description
 * Moves the current thread after the other ready threads of its priority.
 *
 * @return EOK.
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
 * - @hlrid{HLRQ_THREAD_POK_THREAD_YIELD_01}: @p pok_thread_yield() shall move
 *   the current process after the other ready processes of its priority and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_006}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_YIELD_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_YIELD_01}: @p pok_thread_yield() shall call
 *   @p pok_preemption_local_disable(), then @p thread_yield() with the current
 *   thread, then @p pok_preemption_local_enable(), and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_YIELD_01}
 *
 * @design
 * 1. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_YIELD_01}
 * 2. Call @p thread_yield() with the argument @p{current_thread}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_YIELD_01}
 * 3. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_YIELD_01}
 * 4. Return @p{EOK}. @llrref{LLRQ_THREAD_POK_THREAD_YIELD_01}
 *
 * @calls
 * - pok_preemption_local_disable()
 * - thread_yield()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_yield (void)
{
	pok_preemption_local_disable();
	thread_yield(current_thread);
	pok_preemption_local_enable();

    return EOK;
}


/**
 * @funcname thread_delayed_start_internal
 *
 * @description
 * Starts a stopped thread after a delay: resets its state and shared data;
 * outside NORMAL mode it waits for NORMAL mode; in NORMAL mode an aperiodic
 * thread starts after the delay, a periodic one at its next periodic processing
 * start plus the delay, with its deadline set. Called with local preemption
 * disabled.
 *
 * @params
 * @table
 * @row{thread, pok_thread_t *, [in,out] The thread.}
 * @row{delay, pok_time_t, [in] The delay (not infinite).}
 * @endtable
 *
 * @return EOK; EALREADY if the thread isn't stopped;
 *         EINVAL if the delay isn't shorter than the period.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{thread_start_time, pok_time_t, When the thread starts}
 * @row{tshd, jet_thread_shared_data_t *, The thread's shared data}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_01}: If the process is
 *   stopped, the delay is shorter than its period or the process is aperiodic,
 *   and the current partition is in @p{NORMAL} mode,
 *   @p thread_delayed_start_internal() shall start the process after the delay,
 *   with its base priority and fresh state, and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03,
 *     LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_05,
 *     LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_08,
 *     LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_09}
 * - @hlrid{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_02}: If the process is not
 *   stopped, @p thread_delayed_start_internal() shall return
 *   @p{EALREADY} without starting it.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_01}
 * - @hlrid{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}: If the process is
 *   stopped, the delay is shorter than its period or the process is aperiodic,
 *   and the current partition is not in @p{NORMAL} mode,
 *   @p thread_delayed_start_internal() shall keep the process waiting
 *   (@p{POK_STATE_WAITING}) for @p{NORMAL} mode with its delay, and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_PART_006}
 *   @traces_to{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_04}
 * - @hlrid{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_04}:
 *   @p thread_delayed_start_internal() shall start a periodic process at the
 *   next start of periodic processing of the partition plus the delay, with its
 *   next activation one period later.
 *   @traced_from{SRQ_JET_SCHED_006, SRQ_JET_THR_011}
 *   @traces_to{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_06}
 * - @hlrid{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_05}:
 *   @p thread_delayed_start_internal() shall set the deadline of a process with
 *   a finite time capacity to its start time plus the capacity.
 *   @traced_from{SRQ_JET_THR_012}
 *   @traces_to{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_07}
 * - @hlrid{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_06}: If the process is
 *   stopped and periodic, and the delay is not shorter than its period,
 *   @p thread_delayed_start_internal() shall return @p{EINVAL}
 *   without starting it.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_01}: If @p state of
 *   @p thread is not @p{POK_STATE_STOPPED}, @p thread_delayed_start_internal()
 *   shall return @p{EALREADY}.
 *   @traced_from{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_02}
 * - @llrid{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_02}: If @p state is
 *   @p{POK_STATE_STOPPED}, @p pok_time_is_infinity() returns false for
 *   @p period of @p thread and @p delay is not less than @p period,
 *   @p thread_delayed_start_internal() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_06}
 * - @llrid{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}: If these checks pass,
 *   @p thread_delayed_start_internal() shall set @p priority of @p thread to
 *   its @p base_priority and its @p sp to NULL, and set, in its shared data
 *   (@p{kshd->tshd} plus its index), @p msection_count to 0,
 *   @p msection_entering to NULL, @p priority to the priority of the thread and
 *   @p thread_kernel_flags to 0.
 *   @traced_from{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_01}
 * - @llrid{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_04}: If these checks pass
 *   and @p mode of the partition is not @p{POK_PARTITION_MODE_NORMAL},
 *   @p thread_delayed_start_internal() shall set @p delayed_time of @p thread
 *   to @p delay and its @p state to @p{POK_STATE_WAITING}, and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}
 * - @llrid{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_05}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL} and @p pok_time_is_infinity() returns true
 *   for @p period, @p thread_delayed_start_internal() shall take as the start
 *   time the result of @p pok_time_add() for the result of @p jet_system_time()
 *   and @p delay.
 *   @traced_from{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_01}
 * - @llrid{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_06}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL} and @p period is finite,
 *   @p thread_delayed_start_internal() shall take as the start time the result
 *   of @p pok_time_add() for the result of
 *   @p get_next_periodic_processing_start() and @p delay, and set
 *   @p next_activation of @p thread to the result of @p pok_time_add() for the
 *   start time and @p period.
 *   @traced_from{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_04}
 * - @llrid{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_07}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL}, and if and only if @p pok_time_is_infinity()
 *   returns false for @p time_capacity, @p thread_delayed_start_internal()
 *   shall call @p thread_set_deadline() with @p thread and the result of
 *   @p pok_time_add() for the start time and @p time_capacity.
 *   @traced_from{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_05}
 * - @llrid{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_08}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL}, @p delay is 0 and @p period is infinite,
 *   @p thread_delayed_start_internal() shall call @p thread_start() with
 *   @p thread and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_01}
 * - @llrid{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_09}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL}, and @p delay is not 0 or @p period is
 *   finite, @p thread_delayed_start_internal() shall call
 *   @p thread_wait_timed() with @p thread and the start time, and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}
 * 2. Set @p tshd to @p{part->kshd->tshd + (thread - part->threads)}.
 *    @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}
 * 3. If @p{thread->state} is not equal to @p{POK_STATE_STOPPED}:
 *    @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_01}
 *    1. Return @p{EALREADY}.
 * 4. If @p{pok_time_is_infinity(thread->period)} is false and @p delay is
 *    greater than or equal to @p{thread->period}:
 *    @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_02}
 *    1. Return @p{EINVAL}.
 * 5. Set @p{thread->priority} to @p{thread->base_priority}.
 *    @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}
 * 6. Set @p{thread->sp} to @p NULL.
 *    @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}
 * 7. Set @p{tshd->msection_count} to @p 0.
 *    @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}
 * 8. Set @p{tshd->msection_entering} to @p NULL.
 *    @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}
 * 9. Set @p{tshd->priority} to @p{thread->priority}.
 *    @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}
 * 10. Set @p{tshd->thread_kernel_flags} to @p 0.
 *     @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_03}
 * 11. If @p{part->mode} is not equal to @p{POK_PARTITION_MODE_NORMAL}:
 *     @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_04}
 *     1. Set @p{thread->delayed_time} to @p delay.
 *     2. Set @p{thread->state} to @p{POK_STATE_WAITING}.
 *     3. Return @p{EOK}.
 * 12. If @p{pok_time_is_infinity(thread->period)} is true:
 *     @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_05}
 *     1. Call @p pok_time_add() with the arguments @p jet_system_time() and
 *        @p delay, and store the result in @p thread_start_time.
 * 13. Otherwise: @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_06}
 *     1. Call @p pok_time_add() with the arguments
 *        @p get_next_periodic_processing_start() and @p delay, and store the
 *        result in @p thread_start_time.
 *     2. Call @p pok_time_add() with the arguments @p thread_start_time and
 *        @p{thread->period}, and store the result in
 *        @p{thread->next_activation}.
 * 14. If @p{pok_time_is_infinity(thread->time_capacity)} is false:
 *     @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_07}
 *     1. Call @p thread_set_deadline() with the arguments @p thread and
 *        @p{pok_time_add(thread_start_time, thread->time_capacity)}.
 * 15. If @p delay is equal to @p 0 and @p{pok_time_is_infinity(thread->period)}
 *     is true: @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_08},
 *     @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_09}
 *     1. Call @p thread_start() with the argument @p thread.
 *        @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_08}
 * 16. Otherwise: @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_09}
 *     1. Call @p thread_wait_timed() with the arguments @p thread and
 *        @p thread_start_time.
 * 17. Return @p{EOK}.
 *     @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_08},
 *     @llrref{LLRQ_THREAD_THREAD_DELAYED_START_INTERNAL_09}
 *
 * @calls
 * - pok_time_is_infinity()
 * - pok_time_add()
 * - ja_system_time()
 * - get_next_periodic_processing_start()
 * - thread_set_deadline()
 * - thread_start()
 * - thread_wait_timed()
 */
static int32_t thread_delayed_start_internal (pok_thread_t* thread,
												pok_time_t delay)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    pok_time_t thread_start_time;

    jet_thread_shared_data_t* tshd = part->kshd->tshd
        + (thread - part->threads);

    assert(!pok_time_is_infinity(delay));

    if (thread->state != POK_STATE_STOPPED) {
        return EALREADY;
    }

    if (!pok_time_is_infinity(thread->period) && (delay >= thread->period)) {
        return EINVAL;
    }

    thread->priority = thread->base_priority;
	thread->sp = NULL;

    tshd->msection_count = 0;
    tshd->msection_entering = NULL;
    tshd->priority = thread->priority;
    tshd->thread_kernel_flags = 0;

	if(part->mode != POK_PARTITION_MODE_NORMAL)
	{
		/* Delay thread's starting until normal mode. */
		thread->delayed_time = delay;
		thread->state = POK_STATE_WAITING;

		return EOK;
	}

    // Normal mode.
    if (pok_time_is_infinity(thread->period)) {
        // aperiodic process
        thread_start_time = pok_time_add(jet_system_time(), delay);
    }
    else {
		// periodic process
		thread_start_time = pok_time_add(
		    get_next_periodic_processing_start(), delay);
		thread->next_activation =
		    pok_time_add(thread_start_time, thread->period);

	}

	if(!pok_time_is_infinity(thread->time_capacity))
    {
		thread_set_deadline(thread,
		    pok_time_add(thread_start_time, thread->time_capacity));
    }

	/* Only non-delayed aperiodic process starts immediately */
	if((delay == 0) && pok_time_is_infinity(thread->period)) {
        thread_start(thread);
	} else {
		thread_wait_timed(thread, thread_start_time);
	}

    return EOK;
}

/**
 * @funcname pok_thread_delayed_start
 *
 * @description
 * Starts a thread after a delay (DELAYED_START).
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The thread ID.}
 * @row{delay_time, const pok_time_t * JET_USER, [in] Partition address of the
 *   delay.}
 * @endtable
 *
 * @return As thread_delayed_start_internal(); ESRCH for a bad ID;
 *         EFAULT for a bad address; EINVAL for an infinite
 *         delay.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_delay_time, const pok_time_t *, Kernel address of the delay}
 * @row{kernel_delay_time, pok_time_t, The delay}
 * @row{ret, int32_t, The result}
 * @row{thread, pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_DELAYED_START_01}: If @p id is a created
 *   process of the current partition other than the main process and the error
 *   handler, the partition may read the delay at @p delay_time, the delay is
 *   finite, the process is stopped and the delay is shorter than its period or
 *   the process is aperiodic, @p pok_thread_delayed_start() shall start the
 *   process after the delay and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_DELAYED_START_04}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_DELAYED_START_02}: If @p id is not a created
 *   process of the current partition other than the main process and the error
 *   handler, @p pok_thread_delayed_start() shall return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_DELAYED_START_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_DELAYED_START_03}: If @p id is a created
 *   process of the current partition other than the main process and the error
 *   handler and the partition may not read the delay at @p delay_time,
 *   @p pok_thread_delayed_start() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_DELAYED_START_02}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_DELAYED_START_04}: If @p id is a created
 *   process of the current partition, the partition may read the delay, and the
 *   delay is infinite, or the process is stopped and periodic and the delay is
 *   not shorter than its period, @p pok_thread_delayed_start() shall return
 *   @p{EINVAL} without starting it.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_DELAYED_START_03,
 *     LLRQ_THREAD_POK_THREAD_DELAYED_START_04}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_DELAYED_START_05}: If @p id is a created
 *   process of the current partition, the partition may read the delay, the
 *   delay is finite and the process is not stopped,
 *   @p pok_thread_delayed_start() shall return @p{EALREADY}
 *   without starting it.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_DELAYED_START_04}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_DELAYED_START_01}: If @p get_thread_by_id()
 *   returns NULL for @p id, @p pok_thread_delayed_start() shall return
 *   @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_DELAYED_START_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_DELAYED_START_02}: If the thread exists and
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p delay_time,
 *   @p pok_thread_delayed_start() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_DELAYED_START_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_DELAYED_START_03}: If both give an address
 *   and @p pok_time_is_infinity() returns true for the delay (the value at
 *   @p delay_time), @p pok_thread_delayed_start() shall return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_DELAYED_START_04}
 * - @llrid{LLRQ_THREAD_POK_THREAD_DELAYED_START_04}: If the delay is finite,
 *   @p pok_thread_delayed_start() shall call @p pok_preemption_local_disable(),
 *   then @p thread_delayed_start_internal() with the thread and the delay, then
 *   @p pok_preemption_local_enable(), and return the result of
 *   @p thread_delayed_start_internal().
 *   @traced_from{HLRQ_THREAD_POK_THREAD_DELAYED_START_01,
 *     HLRQ_THREAD_POK_THREAD_DELAYED_START_04,
 *     HLRQ_THREAD_POK_THREAD_DELAYED_START_05}
 *
 * @design
 * 1. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p thread. @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_01}
 * 2. If @p thread is NULL: @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_01}
 *    1. Return @p{ESRCH}.
 * 3. Set @p k_delay_time to @p{jet_user_to_kernel_typed_ro(delay_time)}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_02}
 * 4. If @p k_delay_time is NULL:
 *    @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_02}
 *    1. Return @p{EFAULT}.
 * 5. Set @p kernel_delay_time to the value at @p k_delay_time.
 *    @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_03},
 *    @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_04}
 * 6. If @p{pok_time_is_infinity(kernel_delay_time)} is true:
 *    @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_03}
 *    1. Return @p{EINVAL}.
 * 7. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_04}
 * 8. Call @p thread_delayed_start_internal() with the arguments @p thread and
 *    @p kernel_delay_time, and store the result in @p ret.
 *    @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_04}
 * 9. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_04}
 * 10. Return @p ret. @llrref{LLRQ_THREAD_POK_THREAD_DELAYED_START_04}
 *
 * @calls
 * - get_thread_by_id()
 * - jet_user_to_kernel_ro()
 * - pok_time_is_infinity()
 * - pok_preemption_local_disable()
 * - thread_delayed_start_internal()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_delayed_start (pok_thread_id_t id,
    const pok_time_t* JET_USER delay_time)
{
    int32_t ret;

    pok_thread_t *thread = get_thread_by_id(id);
    if(thread == NULL) {
        return ESRCH;
    }

    const pok_time_t* JET_KUSER k_delay_time =
        jet_user_to_kernel_typed_ro(delay_time);
    if(k_delay_time == NULL) {
        return EFAULT;
    }
    pok_time_t kernel_delay_time = *k_delay_time;

    if (pok_time_is_infinity(kernel_delay_time)) {
        return EINVAL;
    }

    pok_preemption_local_disable();
    ret = thread_delayed_start_internal(thread, kernel_delay_time);
    pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname pok_thread_start
 *
 * @description
 * Starts a thread (START).
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The thread ID.}
 * @endtable
 *
 * @return As thread_delayed_start_internal(); ESRCH for a bad ID.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, int32_t, The result}
 * @row{thread, pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_START_01}: If @p id is a created process of
 *   the current partition other than the main process and the error handler,
 *   and the process is stopped, @p pok_thread_start() shall start it with no
 *   delay and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_START_02}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_START_02}: If @p id is not a created process
 *   of the current partition other than the main process and the error handler,
 *   @p pok_thread_start() shall return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_START_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_START_03}: If @p id is a created process of
 *   the current partition other than the main process and the error handler,
 *   and the process is not stopped, @p pok_thread_start() shall return
 *   @p{EALREADY} without starting it.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_START_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_START_01}: If @p get_thread_by_id() returns
 *   NULL for @p id, @p pok_thread_start() shall return @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_START_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_START_02}: If @p get_thread_by_id() returns a
 *   thread, @p pok_thread_start() shall call @p pok_preemption_local_disable(),
 *   then @p thread_delayed_start_internal() with the thread and 0, then
 *   @p pok_preemption_local_enable(), and return the result of
 *   @p thread_delayed_start_internal().
 *   @traced_from{HLRQ_THREAD_POK_THREAD_START_01,
 *     HLRQ_THREAD_POK_THREAD_START_03}
 *
 * @design
 * 1. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p thread. @llrref{LLRQ_THREAD_POK_THREAD_START_01}
 * 2. If @p thread is NULL: @llrref{LLRQ_THREAD_POK_THREAD_START_01}
 *    1. Return @p{ESRCH}.
 * 3. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_START_02}
 * 4. Call @p thread_delayed_start_internal() with the arguments @p thread and
 *    @p 0, and store the result in @p ret.
 *    @llrref{LLRQ_THREAD_POK_THREAD_START_02}
 * 5. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_START_02}
 * 6. Return @p ret. @llrref{LLRQ_THREAD_POK_THREAD_START_02}
 *
 * @calls
 * - get_thread_by_id()
 * - pok_preemption_local_disable()
 * - thread_delayed_start_internal()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_start (pok_thread_id_t id)
{
	int32_t ret;

    pok_thread_t *thread = get_thread_by_id(id);
    if(thread == NULL) {
        return ESRCH;
    }

	pok_preemption_local_disable();
	ret = thread_delayed_start_internal(thread, 0);
	pok_preemption_local_enable();

	return ret;
}


/**
 * @funcname pok_thread_get_status
 *
 * @description
 * Gives the name, entry point and status of a thread (GET_PROCESS_STATUS):
 * attributes, current priority, state (a suspended thread is WAITING, the
 * current one RUNNING) and deadline time.
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The thread ID.}
 * @row{name, char * JET_USER, [out] Partition address of the name.}
 * @row{entry, void * JET_USER *, [out] Partition address of the entry point.}
 * @row{status, pok_thread_status_t * JET_USER, [out] Partition address of the
 *   status.}
 * @endtable
 *
 * @return EOK; ESRCH for a bad ID; EFAULT for a
 *         bad address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_entry, void **, Kernel address of the entry point}
 * @row{k_name, char *, Kernel address of the name}
 * @row{k_status, pok_thread_status_t *, Kernel address of the status}
 * @row{t, pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_GET_STATUS_01}: If @p id is a created process
 *   of the current partition other than the main process and the error handler,
 *   and the partition may write the status at @p status, the entry point at
 *   @p entry and @p{MAX_NAME_LENGTH} bytes at @p name,
 *   @p pok_thread_get_status() shall store there the name, entry point,
 *   attributes, current priority, state and deadline time of the process, and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_003}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_GET_STATUS_05,
 *     LLRQ_THREAD_POK_THREAD_GET_STATUS_06}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_GET_STATUS_02}: If @p id is not a created
 *   process of the current partition other than the main process and the error
 *   handler, @p pok_thread_get_status() shall return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_GET_STATUS_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_GET_STATUS_03}: If @p id is a created process
 *   of the current partition and the partition may not write the status at
 *   @p status, the entry point at @p entry or @p{MAX_NAME_LENGTH} bytes at
 *   @p name, @p pok_thread_get_status() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_GET_STATUS_02,
 *     LLRQ_THREAD_POK_THREAD_GET_STATUS_03,
 *     LLRQ_THREAD_POK_THREAD_GET_STATUS_04}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_GET_STATUS_04}: If the process is ready but
 *   suspended, @p pok_thread_get_status() shall give its state as
 *   @p{POK_STATE_WAITING}.
 *   @traced_from{SRQ_JET_THR_003}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_GET_STATUS_07}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_GET_STATUS_05}: If the process is ready, not
 *   suspended and the current process, @p pok_thread_get_status() shall give
 *   its state as @p{POK_STATE_RUNNING}.
 *   @traced_from{SRQ_JET_THR_003}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_GET_STATUS_08}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_GET_STATUS_06}: If the process is not ready,
 *   or is ready, not suspended and not the current process,
 *   @p pok_thread_get_status() shall give its own state.
 *   @traced_from{SRQ_JET_THR_003}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_GET_STATUS_09,
 *     LLRQ_THREAD_POK_THREAD_GET_STATUS_10}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_GET_STATUS_07}: If the time capacity of the
 *   process is infinite, @p pok_thread_get_status() shall give
 *   @p{POK_TIME_INFINITY} as its deadline time.
 *   @traced_from{SRQ_JET_THR_003}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_GET_STATUS_11}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_GET_STATUS_08}: If the time capacity of the
 *   process is finite, @p pok_thread_get_status() shall give the time of its
 *   deadline as its deadline time.
 *   @traced_from{SRQ_JET_THR_003}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_GET_STATUS_12}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_01}: If @p get_thread_by_id()
 *   returns NULL for @p id, @p pok_thread_get_status() shall return
 *   @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_02}: If the thread exists and
 *   @p jet_user_to_kernel_typed() returns NULL for @p status,
 *   @p pok_thread_get_status() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_03}: If @p status is writable and
 *   @p jet_user_to_kernel_typed() returns NULL for @p entry,
 *   @p pok_thread_get_status() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_04}: If @p entry is writable and
 *   @p jet_user_to_kernel() returns NULL for @p name and @p{MAX_NAME_LENGTH},
 *   @p pok_thread_get_status() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_05}: If these conversions give
 *   addresses, @p pok_thread_get_status() shall copy the @p{MAX_NAME_LENGTH}
 *   bytes of @p name of the thread to the name with @p memcpy(), store its
 *   @p entry at @p entry, and set @p priority, @p period, @p deadline,
 *   @p time_capacity, @p stack_size and @p stack_addr of @p attributes of the
 *   status to its @p base_priority, @p period, @p deadline, @p time_capacity,
 *   @p user_stack_size and @p user_stack_addr.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_06}: @p pok_thread_get_status()
 *   shall then call @p pok_preemption_local_disable(), set @p current_priority
 *   of the status to @p priority of the thread, set its @p state and
 *   @p deadline_time as below, call @p pok_preemption_local_enable(), and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_07}: If @p state of the thread is
 *   @p{POK_STATE_RUNNABLE} and its @p suspended is true,
 *   @p pok_thread_get_status() shall set @p state of the status to
 *   @p{POK_STATE_WAITING}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_04}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_08}: If @p state of the thread is
 *   @p{POK_STATE_RUNNABLE}, its @p suspended is false and it is
 *   @p thread_current of the partition, @p pok_thread_get_status() shall set
 *   @p state of the status to @p{POK_STATE_RUNNING}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_05}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_09}: If @p state of the thread is
 *   @p{POK_STATE_RUNNABLE}, its @p suspended is false and it is not
 *   @p thread_current, @p pok_thread_get_status() shall set @p state of the
 *   status to @p state of the thread.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_06}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_10}: If @p state of the thread is
 *   not @p{POK_STATE_RUNNABLE}, @p pok_thread_get_status() shall set @p state
 *   of the status to @p state of the thread.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_06}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_11}: If @p pok_time_is_infinity()
 *   returns true for @p time_capacity of the thread, @p pok_thread_get_status()
 *   shall set @p deadline_time of the status to @p{POK_TIME_INFINITY}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_07}
 * - @llrid{LLRQ_THREAD_POK_THREAD_GET_STATUS_12}: If @p pok_time_is_infinity()
 *   returns false for @p time_capacity, @p pok_thread_get_status() shall set
 *   @p deadline_time of the status to @p timepoint of @p{thread_deadline_event}
 *   of the thread.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_GET_STATUS_08}
 *
 * @design
 * 1. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p t. @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_01}
 * 2. If @p t is NULL: @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_01}
 *    1. Return @p{ESRCH}.
 * 3. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_02}
 * 4. If @p k_status is NULL: @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_02}
 *    1. Return @p{EFAULT}.
 * 5. Set @p k_entry to @p{jet_user_to_kernel_typed(entry)}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_03}
 * 6. If @p k_entry is NULL: @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_03}
 *    1. Return @p{EFAULT}.
 * 7. Call @p jet_user_to_kernel() with the arguments @p name and
 *    @p{MAX_NAME_LENGTH}, and store the result in @p k_name.
 *    @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_04}
 * 8. If @p k_name is NULL: @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_04}
 *    1. Return @p{EFAULT}.
 * 9. Call @p memcpy() with the arguments @p k_name, @p{t->name} and
 *    @p{MAX_NAME_LENGTH}. @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_05}
 * 10. Set @p{*k_entry} to @p{t->entry}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_05}
 * 11. Set @p{k_status->attributes.priority} to @p{t->base_priority}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_05}
 * 12. Set @p{k_status->attributes.period} to @p{t->period}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_05}
 * 13. Set @p{k_status->attributes.deadline} to @p{t->deadline}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_05}
 * 14. Set @p{k_status->attributes.time_capacity} to @p{t->time_capacity}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_05}
 * 15. Set @p{k_status->attributes.stack_size} to @p{t->user_stack_size}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_05}
 * 16. Set @p{k_status->attributes.stack_addr} to @p{t->user_stack_addr}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_05}
 * 17. Call @p pok_preemption_local_disable().
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_06}
 * 18. Set @p{k_status->current_priority} to @p{t->priority}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_06}
 * 19. If @p{t->state} is equal to @p{POK_STATE_RUNNABLE}:
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_07},
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_08},
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_09}
 *     1. If @p{t->suspended} is true:
 *        @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_07}
 *        1. Set @p{k_status->state} to @p{POK_STATE_WAITING}.
 *     2. Otherwise, if @p{current_partition_arinc->thread_current} is equal to
 *        @p{t}: @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_08}
 *        1. Set @p{k_status->state} to @p{POK_STATE_RUNNING}.
 *     3. Otherwise: @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_09}
 *        1. Set @p{k_status->state} to @p{t->state}.
 * 20. Otherwise: @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_10}
 *     1. Set @p{k_status->state} to @p{t->state}.
 * 21. If @p{pok_time_is_infinity(t->time_capacity)} is true:
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_11}
 *     1. Set @p{k_status->deadline_time} to @p{POK_TIME_INFINITY}.
 * 22. Otherwise: @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_12}
 *     1. Set @p{k_status->deadline_time} to
 *        @p{t->thread_deadline_event.timepoint}.
 * 23. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_06}
 * 24. Return @p{EOK}. @llrref{LLRQ_THREAD_POK_THREAD_GET_STATUS_06}
 *
 * @calls
 * - get_thread_by_id()
 * - jet_user_to_kernel()
 * - memcpy()
 * - pok_preemption_local_disable()
 * - pok_time_is_infinity()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_get_status (pok_thread_id_t id,
    char* JET_USER name,
    void* JET_USER *entry,
    pok_thread_status_t* JET_USER status)
{
    pok_thread_t *t = get_thread_by_id(id);
    if(t == NULL) {
        return ESRCH;
    }

    pok_thread_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);
    if(k_status == NULL) {
        return EFAULT;
    }

    void* JET_KUSER *k_entry = jet_user_to_kernel_typed(entry);
    if(k_entry == NULL) {
        return EFAULT;
    }

    char* JET_KUSER k_name = jet_user_to_kernel(name, MAX_NAME_LENGTH);
    if(k_name == NULL) {
        return EFAULT;
    }

    (void) memcpy(k_name, t->name, MAX_NAME_LENGTH);
    *k_entry = t->entry;

    k_status->attributes.priority = t->base_priority;
	k_status->attributes.period = t->period;
	k_status->attributes.deadline = t->deadline;
	k_status->attributes.time_capacity = t->time_capacity;
	k_status->attributes.stack_size = t->user_stack_size;
	k_status->attributes.stack_addr = t->user_stack_addr;

    pok_preemption_local_disable();

	k_status->current_priority = t->priority;

	if(t->state == POK_STATE_RUNNABLE)
    {
        if(t->suspended) {
            k_status->state = POK_STATE_WAITING;
        } else if(current_partition_arinc->thread_current == t) {
            k_status->state = POK_STATE_RUNNING;
        } else {
            k_status->state = t->state;
        }
	}
    else
    {
        k_status->state = t->state;
    }

	if(pok_time_is_infinity(t->time_capacity)) {
		k_status->deadline_time = POK_TIME_INFINITY;
	} else {
		k_status->deadline_time = t->thread_deadline_event.timepoint;
	}

	pok_preemption_local_enable();

	return EOK;
}

/**
 * @funcname pok_thread_set_priority
 *
 * @description
 * Sets the current priority of a thread (SET_PRIORITY); it moves after the
 * ready threads of its new priority.
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The thread ID.}
 * @row{priority, uint32_t, [in] The priority.}
 * @endtable
 *
 * @return EOK; ESRCH for a bad ID; ERANGE for a bad priority; EPERM for a
 *         stopped thread.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{ret, int32_t, The result}
 * @row{t, pok_thread_t *, The thread}
 * @row{tshd, jet_thread_shared_data_t *, The thread's shared data}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_01}: If @p id is a created
 *   process of the current partition other than the main process and the error
 *   handler, @p priority is from 1 to 239 and the process is not stopped,
 *   @p pok_thread_set_priority() shall make @p priority its current priority,
 *   the process taking its place after the ready processes of that priority,
 *   and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_010, SRQ_JET_THR_021, SRQ_JET_THR_002}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_04,
 *     LLRQ_THREAD_POK_THREAD_SET_PRIORITY_06}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_02}: If @p id is not a created
 *   process of the current partition other than the main process and the error
 *   handler, @p pok_thread_set_priority() shall return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_THR_002}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_03}: If @p id is a created
 *   process of the current partition, @p priority is from 1 to 239 and the
 *   process is stopped, @p pok_thread_set_priority() shall return
 *   @p{EPERM} without changing its priority.
 *   @traced_from{SRQ_JET_THR_010}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_05}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_04}: If @p id is a created
 *   process of the current partition other than the main process and the error
 *   handler and @p priority is outside 1 to 239, @p pok_thread_set_priority()
 *   shall return @p{ERANGE}.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_THR_002}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_02,
 *     LLRQ_THREAD_POK_THREAD_SET_PRIORITY_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_01}: If @p get_thread_by_id()
 *   returns NULL for @p id, @p pok_thread_set_priority() shall return
 *   @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_02}: If the thread exists and
 *   @p priority is greater than @p{MAX_PRIORITY_VALUE},
 *   @p pok_thread_set_priority() shall return @p{ERANGE}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_04}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_03}: If @p priority is not
 *   greater than @p{MAX_PRIORITY_VALUE} and is less than
 *   @p{MIN_PRIORITY_VALUE}, @p pok_thread_set_priority() shall return
 *   @p{ERANGE}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_04}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_04}: If these checks pass,
 *   @p pok_thread_set_priority() shall call @p pok_preemption_local_disable()
 *   before it reads the state of the thread and
 *   @p pok_preemption_local_enable() before it returns.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_05}: If @p state of the thread
 *   is @p{POK_STATE_STOPPED}, @p pok_thread_set_priority() shall return
 *   @p{EPERM} and leave its priority as it is.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_06}: If @p state of the thread
 *   is not @p{POK_STATE_STOPPED}, @p pok_thread_set_priority() shall set
 *   @p priority of the thread and @p priority of its shared data
 *   (@p{kshd->tshd} plus its index) to @p priority, call @p thread_yield() with
 *   the thread, and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SET_PRIORITY_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_06}
 * 2. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p t. @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_01}
 * 3. If @p t is NULL: @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_01}
 *    1. Return @p{ESRCH}.
 * 4. If @p priority is greater than @p{MAX_PRIORITY_VALUE}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_02}
 *    1. Return @p{ERANGE}.
 * 5. If @p priority is less than @p{MIN_PRIORITY_VALUE}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_03}
 *    1. Return @p{ERANGE}.
 * 6. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_04}
 * 7. Set @p ret to @p{EPERM}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_05}
 * 8. If @p{t->state} is equal to @p{POK_STATE_STOPPED}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_05}
 *    1. Go to the label @p out.
 * 9. Set @p{t->priority} to @p priority.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_06}
 * 10. Set @p tshd to @p{part->kshd->tshd + (t - part->threads)}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_06}
 * 11. Set @p{tshd->priority} to @p priority.
 *     @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_06}
 * 12. Call @p thread_yield() with the argument @p t.
 *     @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_06}
 * 13. Set @p ret to @p{EOK}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_06}
 * 14. Label @p{out}: @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_04}
 * 15. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_04}
 * 16. Return @p ret. @llrref{LLRQ_THREAD_POK_THREAD_SET_PRIORITY_04}
 *
 * @calls
 * - get_thread_by_id()
 * - pok_preemption_local_disable()
 * - thread_yield()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_set_priority(pok_thread_id_t id, uint32_t priority)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    int32_t ret;

    pok_thread_t *t = get_thread_by_id(id);
    if(t == NULL) {
        return ESRCH;
    }

    if(priority > MAX_PRIORITY_VALUE) {
        return ERANGE;
    }
    if(priority < MIN_PRIORITY_VALUE) {
        return ERANGE;
    }

    pok_preemption_local_disable();

    ret = EPERM;
    if (t->state == POK_STATE_STOPPED) {
        goto out;
    }

    t->priority = priority;

    jet_thread_shared_data_t* tshd = part->kshd->tshd
        + (t - part->threads);
    tshd->priority = priority;

    thread_yield(t);

	ret = EOK;
out:
	pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname set_current_priority
 *
 * @description
 * Sets the current priority of a process, also in the data that the kernel
 * shares with the partition. Its place among the ready processes is left to the
 * caller.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [in,out] The process.}
 * @row{priority, uint32_t, [in] The priority, a valid one.}
 * @endtable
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
 * - @hlrid{HLRQ_THREAD_SET_CURRENT_PRIORITY_01}: @p set_current_priority()
 *   shall make @p priority the current priority of the process, also in the
 *   area that the kernel shares with the partition.
 *   @traced_from{SRQ_JET_THR_010, SRQ_JET_MEM_009}
 *   @traces_to{LLRQ_THREAD_SET_CURRENT_PRIORITY_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_SET_CURRENT_PRIORITY_01}: @p set_current_priority()
 *   shall set @p priority of @p t and @p priority of its shared data
 *   (@p{kshd->tshd} plus its index) to @p priority.
 *   @traced_from{HLRQ_THREAD_SET_CURRENT_PRIORITY_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_SET_CURRENT_PRIORITY_01}
 * 2. Set @p{t->priority} to @p{(uint8_t)priority}.
 *    @llrref{LLRQ_THREAD_SET_CURRENT_PRIORITY_01}
 * 3. Set @p{part->kshd->tshd[t - part->threads].priority} to
 *    @p{(uint8_t)priority}. @llrref{LLRQ_THREAD_SET_CURRENT_PRIORITY_01}
 *
 * @calls
 * None.
 */
static void set_current_priority(pok_thread_t* t, uint32_t priority)
{
    const pok_partition_arinc_t* part = current_partition_arinc;

    t->priority = (uint8_t)priority;
    part->kshd->tshd[t - part->threads].priority = (uint8_t)priority;
}

/**
 * @funcname jet_thread_set_schedparam
 *
 * @description
 * Sets the current priority of a process and whether it has time slices
 * (pthread_setschedparam() of POSIX): it goes behind the ready processes of its
 * new priority, where a new time slice begins. A stopped process gets its base
 * priority again when it is started, but keeps the time slices.
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The ID of the process.}
 * @row{priority, uint32_t, [in] The priority.}
 * @row{is_round_robin, uint32_t, [in] 0: no time slices; another value: time
 *   slices.}
 * @endtable
 *
 * @return EOK; ESRCH if there is no such process; ERANGE for a bad priority;
 *         ENOTSUP for time slices in an ARINC 653 partition.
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
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_01}: If @p id is the ID of a
 *   process of the current partition, @p priority is from 1 to 239, and
 *   @p is_round_robin is 0 or the partition has time slices,
 *   @p jet_thread_set_schedparam() shall make @p priority its current priority,
 *   give it time slices if @p is_round_robin is not 0 and take them from it if
 *   it is 0, put it behind the ready processes of this priority, and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_THR_028, SRQ_JET_THR_002}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_04,
 *     LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_05,
 *     LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_06}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_02}: If the current partition
 *   has no process with the ID @p id, @p jet_thread_set_schedparam() shall
 *   return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_01}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_03}: If @p id is the ID of a
 *   process of the current partition and @p priority is outside 1 to 239,
 *   @p jet_thread_set_schedparam() shall return @p{ERANGE} without changing the
 *   process.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_THR_002}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_02}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_04}: If @p id is the ID of a
 *   process of the current partition, @p priority is from 1 to 239,
 *   @p is_round_robin is not 0 and the partition is an ARINC 653 partition,
 *   which has no time slices, @p jet_thread_set_schedparam() shall return
 *   @p{ENOTSUP} without changing the process.
 *   @traced_from{SRQ_JET_THR_030}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_01}: If @p get_thread_by_id()
 *   returns NULL for @p id, @p jet_thread_set_schedparam() shall return
 *   @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_02}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_02}: If the thread exists and
 *   @p priority is less than @p{MIN_PRIORITY_VALUE} or greater than
 *   @p{MAX_PRIORITY_VALUE}, @p jet_thread_set_schedparam() shall return
 *   @p{ERANGE} and leave the thread as it is.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_03}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_03}: If the thread exists,
 *   @p priority is in this range, @p is_round_robin is not 0 and @p time_slice
 *   of the partition is 0, @p jet_thread_set_schedparam() shall return
 *   @p{ENOTSUP} and leave the thread as it is.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_04}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_04}: If the thread exists,
 *   @p priority is in this range, and @p is_round_robin is 0 or @p time_slice
 *   of the partition is not 0, @p jet_thread_set_schedparam() shall set
 *   @p is_round_robin of the thread to true if @p is_round_robin is not 0 and
 *   to false if it is 0.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_01}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_05}: In the case of
 *   @p{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_04},
 *   @p jet_thread_set_schedparam() shall then call @p set_current_priority()
 *   once with the thread and @p priority and @p thread_yield() once with the
 *   thread, and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_01}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_06}: In the case of
 *   @p{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_04},
 *   @p jet_thread_set_schedparam() shall call @p pok_preemption_local_disable()
 *   before it changes the thread and @p pok_preemption_local_enable() before it
 *   returns.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_01}
 *
 * @design
 * 1. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p t. @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_01}
 * 2. If @p t is NULL: @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_01}
 *    1. Return @p{ESRCH}.
 * 3. If @p priority is less than @p{MIN_PRIORITY_VALUE} or @p priority is
 *    greater than @p{MAX_PRIORITY_VALUE}:
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_02}
 *    1. Return @p{ERANGE}.
 * 4. If @p is_round_robin is not equal to @p{0U} and
 *    @p{current_partition_arinc->time_slice} is equal to @p{0}:
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_03}
 *    1. Return @p{ENOTSUP}.
 * 5. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_06}
 * 6. Set @p{t->is_round_robin} to @p{is_round_robin != 0U}.
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_04}
 * 7. Call @p set_current_priority() with the arguments @p t and @p priority.
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_05}
 * 8. Call @p thread_yield() with the argument @p t.
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_05}
 * 9. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_06}
 * 10. Return @p{EOK}. @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_05}
 *
 * @calls
 * - get_thread_by_id()
 * - pok_preemption_local_disable()
 * - set_current_priority()
 * - thread_yield()
 * - pok_preemption_local_enable()
 */
int32_t jet_thread_set_schedparam(pok_thread_id_t id, uint32_t priority,
    uint32_t is_round_robin)
{
    pok_thread_t* t = get_thread_by_id(id);

    if(t == NULL) {
        return ESRCH;
    }
    if((priority < MIN_PRIORITY_VALUE) || (priority > MAX_PRIORITY_VALUE)) {
        return ERANGE;
    }
    if((is_round_robin != 0U) && (current_partition_arinc->time_slice == 0)) {
        return ENOTSUP;
    }

    pok_preemption_local_disable();
    t->is_round_robin = (is_round_robin != 0U);
    set_current_priority(t, priority);
    thread_yield(t);
    pok_preemption_local_enable();

    return EOK;
}

/**
 * @funcname jet_thread_set_schedprio
 *
 * @description
 * Sets the current priority of a process, and whether it has time slices, so
 * that its place among the ready processes depends on the direction: with a
 * higher priority it goes behind those of the new priority, with a lower one
 * before them, and with the same priority it keeps its place.
 * pthread_setschedprio() of POSIX is built on it, and so are the mutexes with a
 * priority ceiling: a thread that locks one runs on with another priority. So
 * the time slice of the calling process goes on.
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The ID of the process.}
 * @row{priority, uint32_t, [in] The priority.}
 * @row{is_round_robin, uint32_t, [in] 0: no time slices; another value: time
 *   slices.}
 * @endtable
 *
 * @return EOK; ESRCH if there is no such process; ERANGE for a bad priority;
 *         ENOTSUP for time slices in an ARINC 653 partition.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{has_slices, const pok_bool_t, Whether the process gets time slices}
 * @row{old_priority, uint32_t, Its priority before}
 * @row{t, pok_thread_t *, The process}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_01}: If @p id is the ID of a
 *   process of the current partition, @p priority is from 1 to 239 and higher
 *   than its current priority, and @p is_round_robin is 0 or the partition has
 *   time slices, @p jet_thread_set_schedprio() shall make @p priority its
 *   current priority, put it behind the ready processes of this priority, and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_029, SRQ_JET_THR_002}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03,
 *     LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_04,
 *     LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_07}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_02}: If @p id is the ID of a
 *   process of the current partition, @p priority is from 1 to 239 and lower
 *   than its current priority, and @p is_round_robin is 0 or the partition has
 *   time slices, @p jet_thread_set_schedprio() shall make @p priority its
 *   current priority, put it before the ready processes of this priority, and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_029}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03,
 *     LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03}: If @p id is the ID of a
 *   process of the current partition, @p priority is its current priority, and
 *   @p is_round_robin is 0 or the partition has time slices,
 *   @p jet_thread_set_schedprio() shall leave its place as it is and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_THR_029}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03,
 *     LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_06}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_04}: If the current partition
 *   has no process with the ID @p id, @p jet_thread_set_schedprio() shall
 *   return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_01}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05}: If @p id is the ID of a
 *   process of the current partition and @p priority is outside 1 to 239,
 *   @p jet_thread_set_schedprio() shall return @p{ERANGE} without changing the
 *   process.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_THR_002}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_02}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_06}: If @p id is the ID of a
 *   process of the current partition, @p priority is from 1 to 239,
 *   @p is_round_robin is not 0 and the partition is an ARINC 653 partition,
 *   which has no time slices, @p jet_thread_set_schedprio() shall return
 *   @p{ENOTSUP} without changing the process.
 *   @traced_from{SRQ_JET_THR_030}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_10}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_07}: If @p id is the ID of the
 *   calling process, which has time slices already, and @p is_round_robin is
 *   not 0, @p jet_thread_set_schedprio() shall let its present time slice go
 *   on.
 *   @traced_from{SRQ_JET_THR_031}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05,
 *     LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_07,
 *     LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_09}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08}: If @p is_round_robin is
 *   not 0 and the process has no time slices yet, @p jet_thread_set_schedprio()
 *   shall give it time slices, of which the first one begins with the call.
 *   @traced_from{SRQ_JET_THR_029}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_09}: If @p is_round_robin is 0
 *   and the process has time slices, @p jet_thread_set_schedprio() shall take
 *   them from it.
 *   @traced_from{SRQ_JET_THR_029}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_01}: If @p get_thread_by_id()
 *   returns NULL for @p id, @p jet_thread_set_schedprio() shall return
 *   @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_04}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_02}: If the thread exists and
 *   @p priority is less than @p{MIN_PRIORITY_VALUE} or greater than
 *   @p{MAX_PRIORITY_VALUE}, @p jet_thread_set_schedprio() shall return
 *   @p{ERANGE} and leave the thread as it is.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_10}: If the thread exists,
 *   @p priority is in this range, @p is_round_robin is not 0 and @p time_slice
 *   of the partition is 0, @p jet_thread_set_schedprio() shall return
 *   @p{ENOTSUP} and leave the thread as it is.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_06}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03}: If the thread exists,
 *   @p priority is in this range, and @p is_round_robin is 0 or @p time_slice
 *   of the partition is not 0, @p jet_thread_set_schedprio() shall call
 *   @p set_current_priority() once with the thread and @p priority, between
 *   @p pok_preemption_local_disable() and @p pok_preemption_local_enable(), and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_01,
 *     HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_02,
 *     HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08}: If in this case
 *   @p is_round_robin of the thread is not the same as whether the argument
 *   @p is_round_robin is not 0, @p jet_thread_set_schedprio() shall set it to
 *   this, and then call @p jet_sched_new_slice() once with the thread and
 *   @p pok_sched_local_invalidate() once.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08,
 *     HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_09}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_09}: If in this case
 *   @p is_round_robin of the thread is the same as whether the argument
 *   @p is_round_robin is not 0, @p jet_thread_set_schedprio() shall not call
 *   @p jet_sched_new_slice().
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_07}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_04}: If in this case
 *   @p priority is greater than @p priority of the thread before, and the
 *   thread is not the current one, @p jet_thread_set_schedprio() shall then
 *   call @p thread_yield() once with the thread.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_01}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_07}: If in this case
 *   @p priority is greater than @p priority of the thread before, and the
 *   thread is the current one, @p jet_thread_set_schedprio() shall then call
 *   @p thread_move_last() once with the thread.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_01,
 *     HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_07}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05}: If in this case
 *   @p priority is less than @p priority of the thread before,
 *   @p jet_thread_set_schedprio() shall then call @p thread_move_first() once
 *   with the thread.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_02,
 *     HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_07}
 * - @llrid{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_06}: If @p priority is equal to
 *   @p priority of the thread before, @p jet_thread_set_schedprio() shall call
 *   none of @p thread_yield(), @p thread_move_last() and
 *   @p thread_move_first().
 *   @traced_from{HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03}
 *
 * @design
 * 1. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p t. @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_01}
 * 2. Set @p has_slices to @p{is_round_robin != 0U}.
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08},
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_10}
 * 3. If @p t is NULL: @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_01}
 *    1. Return @p{ESRCH}.
 * 4. If @p priority is less than @p{MIN_PRIORITY_VALUE} or @p priority is
 *    greater than @p{MAX_PRIORITY_VALUE}:
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_02}
 *    1. Return @p{ERANGE}.
 * 5. If @p has_slices is true and @p{current_partition_arinc->time_slice} is
 *    equal to @p 0: @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_10}
 *    1. Return @p{ENOTSUP}.
 * 6. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03}
 * 7. Set @p old_priority to @p{t->priority}.
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_04},
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05},
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_06}
 * 8. Call @p set_current_priority() with the arguments @p t and @p priority.
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03}
 * 9. If @p{t->is_round_robin} is not equal to @p has_slices:
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08},
 *    @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_09}
 *    1. Set @p{t->is_round_robin} to @p has_slices.
 *       @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08}
 *    2. Call @p jet_sched_new_slice() with the argument @p t.
 *       @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08}
 *    3. Call @p pok_sched_local_invalidate().
 *       @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_08}
 * 10. If @p priority is greater than @p{old_priority}:
 *     @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_04},
 *     @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_07}
 *     1. If @p t is equal to @p{current_thread}:
 *        @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_07}
 *        1. Call @p thread_move_last() with the argument @p t.
 *     2. Otherwise: @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_04}
 *        1. Call @p thread_yield() with the argument @p t.
 * 11. Otherwise, if @p priority is less than @p{old_priority}:
 *     @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05},
 *     @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_06}
 *     1. Call @p thread_move_first() with the argument @p t.
 *        @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05}
 * 12. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03}
 * 13. Return @p{EOK}. @llrref{LLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03}
 *
 * @calls
 * - get_thread_by_id()
 * - pok_preemption_local_disable()
 * - set_current_priority()
 * - jet_sched_new_slice()
 * - pok_sched_local_invalidate()
 * - thread_move_last()
 * - thread_yield()
 * - thread_move_first()
 * - pok_preemption_local_enable()
 */
int32_t jet_thread_set_schedprio(pok_thread_id_t id, uint32_t priority,
    uint32_t is_round_robin)
{
    pok_thread_t* t = get_thread_by_id(id);
    const pok_bool_t has_slices = (is_round_robin != 0U);
    uint32_t old_priority;

    if(t == NULL) {
        return ESRCH;
    }
    if((priority < MIN_PRIORITY_VALUE) || (priority > MAX_PRIORITY_VALUE)) {
        return ERANGE;
    }
    if(has_slices && (current_partition_arinc->time_slice == 0)) {
        return ENOTSUP;
    }

    pok_preemption_local_disable();
    old_priority = t->priority;
    set_current_priority(t, priority);
    if(t->is_round_robin != has_slices)
    {
        t->is_round_robin = has_slices;
        jet_sched_new_slice(t);
        // The scheduler arranges the end of the time slice, or removes it.
        pok_sched_local_invalidate();
    }
    if(priority > old_priority)
    {
        if(t == current_thread) {
            // It runs on, and so does its time slice.
            thread_move_last(t);
        } else {
            thread_yield(t);
        }
    }
    else if(priority < old_priority) {
        thread_move_first(t);
    }
    else {
        // It keeps its place.
    }
    pok_preemption_local_enable();

    return EOK;
}

/**
 * @funcname jet_thread_cpu_time
 *
 * @description
 * Gives the processor time of a process of the current partition: how long it
 * has run since its creation. The clock of the process
 * (@p{CLOCK_THREAD_CPUTIME_FIRST}) shows it. Has to be called with preemption
 * disabled.
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The ID of the process.}
 * @row{cpu_time, pok_time_t *, [out] The time, in nanoseconds.}
 * @endtable
 *
 * @return EOK, or ESRCH if there is no such process.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, const pok_partition_arinc_t *, The current partition}
 * @row{t, const pok_thread_t *, The process}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_THREAD_CPU_TIME_01}: If @p id is the ID of a process
 *   of the current partition, @p jet_thread_cpu_time() shall store at
 *   @p cpu_time how long the process has run since its creation, up to now, in
 *   nanoseconds, and return @p{EOK}.
 *   @traced_from{SRQ_JET_TIME_010, SRQ_JET_TIME_011}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_CPU_TIME_01,
 *     LLRQ_THREAD_JET_THREAD_CPU_TIME_03}
 * - @hlrid{HLRQ_THREAD_JET_THREAD_CPU_TIME_02}: If the current partition has no
 *   process with the ID @p id, @p jet_thread_cpu_time() shall return @p{ESRCH}
 *   without storing a time.
 *   @traced_from{SRQ_JET_TIME_007}
 *   @traces_to{LLRQ_THREAD_JET_THREAD_CPU_TIME_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_THREAD_CPU_TIME_01}: If @p get_thread_by_id()
 *   returns @p thread_current of the partition for @p id,
 *   @p jet_thread_cpu_time() shall store @p cpu_time of this thread plus the
 *   result of @p jet_partition_cpu_time() minus @p cpu_time_counted of the
 *   partition at @p cpu_time, and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_CPU_TIME_01}
 * - @llrid{LLRQ_THREAD_JET_THREAD_CPU_TIME_02}: If @p get_thread_by_id()
 *   returns NULL for @p id, @p jet_thread_cpu_time() shall return @p{ESRCH} and
 *   store nothing.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_CPU_TIME_02}
 * - @llrid{LLRQ_THREAD_JET_THREAD_CPU_TIME_03}: If @p get_thread_by_id()
 *   returns another thread for @p id, @p jet_thread_cpu_time() shall store
 *   @p cpu_time of this thread at @p cpu_time and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_JET_THREAD_CPU_TIME_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_01},
 *    @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_03}
 * 2. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p t. @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_01},
 *    @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_02},
 *    @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_03}
 * 3. If @p t is NULL: @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_02}
 *    1. Return @p{ESRCH}.
 * 4. Set @p{*cpu_time} to @p{t->cpu_time}.
 *    @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_01},
 *    @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_03}
 * 5. If @p t is equal to @p{part->thread_current}:
 *    @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_01}
 *    1. Add @p{jet_partition_cpu_time() - part->cpu_time_counted} to
 *       @p{*cpu_time}.
 * 6. Return @p{EOK}. @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_01},
 *    @llrref{LLRQ_THREAD_JET_THREAD_CPU_TIME_03}
 *
 * @calls
 * - get_thread_by_id()
 * - jet_partition_cpu_time()
 */
int32_t jet_thread_cpu_time(pok_thread_id_t id, pok_time_t* cpu_time)
{
    const pok_partition_arinc_t* part = current_partition_arinc;
    const pok_thread_t* t = get_thread_by_id(id);

    if(t == NULL) {
        return ESRCH;
    }

    *cpu_time = t->cpu_time;
    if(t == part->thread_current) {
        // Its time since the last switch isn't counted yet.
        *cpu_time += jet_partition_cpu_time() - part->cpu_time_counted;
    }

    return EOK;
}

/**
 * @funcname pok_thread_resume
 *
 * @description
 * Resumes a suspended thread (RESUME).
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The thread ID.}
 * @endtable
 *
 * @return EOK; ESRCH for a bad ID; EINVAL for
 *         the current thread; ENOTSUP for a periodic thread; EPERM for a
 *         stopped thread; EALREADY if it isn't suspended.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{ret, int32_t, The result}
 * @row{t, pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_RESUME_01}: If @p id is a created aperiodic
 *   process of the current partition other than the caller, and the process is
 *   suspended and not stopped, @p pok_thread_resume() shall resume it and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_RESUME_04,
 *     LLRQ_THREAD_POK_THREAD_RESUME_07}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_RESUME_02}: If @p id is not a created process
 *   of the current partition other than the main process and the error handler,
 *   @p pok_thread_resume() shall return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_RESUME_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_RESUME_03}: If @p id is the calling process,
 *   @p pok_thread_resume() shall return @p{EINVAL}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_RESUME_02}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_RESUME_04}: If @p id is another created
 *   process of the current partition that is periodic, @p pok_thread_resume()
 *   shall return @p{ENOTSUP}.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_RESUME_03}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_RESUME_05}: If @p id is another created
 *   aperiodic process of the current partition that is neither stopped nor
 *   suspended, @p pok_thread_resume() shall return @p{EALREADY}.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_RESUME_06}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_RESUME_06}: If @p id is another created
 *   aperiodic process of the current partition that is stopped,
 *   @p pok_thread_resume() shall return @p{EPERM}.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_RESUME_05}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_RESUME_01}: If @p get_thread_by_id() returns
 *   NULL for @p id, @p pok_thread_resume() shall return @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_RESUME_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_RESUME_02}: If the thread exists and is the
 *   current thread, @p pok_thread_resume() shall return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_RESUME_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_RESUME_03}: If the thread is another one and
 *   @p pok_thread_is_periodic() returns true for it, @p pok_thread_resume()
 *   shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_RESUME_04}
 * - @llrid{LLRQ_THREAD_POK_THREAD_RESUME_04}: If these checks pass,
 *   @p pok_thread_resume() shall call @p pok_preemption_local_disable() before
 *   it reads the state of the thread and @p pok_preemption_local_enable()
 *   before it returns.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_RESUME_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_RESUME_05}: If @p state of the thread is
 *   @p{POK_STATE_STOPPED}, @p pok_thread_resume() shall return
 *   @p{EPERM}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_RESUME_06}
 * - @llrid{LLRQ_THREAD_POK_THREAD_RESUME_06}: If the thread is not stopped and
 *   its @p suspended is false, @p pok_thread_resume() shall return
 *   @p{EALREADY}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_RESUME_05}
 * - @llrid{LLRQ_THREAD_POK_THREAD_RESUME_07}: If the thread is not stopped and
 *   its @p suspended is true, @p pok_thread_resume() shall call
 *   @p thread_resume() with it and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_RESUME_01}
 *
 * @design
 * 1. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p t. @llrref{LLRQ_THREAD_POK_THREAD_RESUME_01}
 * 2. If @p t is NULL: @llrref{LLRQ_THREAD_POK_THREAD_RESUME_01}
 *    1. Return @p{ESRCH}.
 * 3. If @p t is equal to @p{current_thread}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_RESUME_02}
 *    1. Return @p{EINVAL}.
 * 4. If @p{pok_thread_is_periodic(t)} is true:
 *    @llrref{LLRQ_THREAD_POK_THREAD_RESUME_03}
 *    1. Return @p{ENOTSUP}.
 * 5. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_RESUME_04}
 * 6. Set @p ret to @p{EPERM}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_RESUME_05}
 * 7. If @p{t->state} is equal to @p{POK_STATE_STOPPED}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_RESUME_05}
 *    1. Go to the label @p out.
 * 8. Set @p ret to @p{EALREADY}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_RESUME_06}
 * 9. If @p{t->suspended} is false: @llrref{LLRQ_THREAD_POK_THREAD_RESUME_06}
 *    1. Go to the label @p out.
 * 10. Call @p thread_resume() with the argument @p t.
 *     @llrref{LLRQ_THREAD_POK_THREAD_RESUME_07}
 * 11. Set @p ret to @p{EOK}. @llrref{LLRQ_THREAD_POK_THREAD_RESUME_07}
 * 12. Label @p{out}: @llrref{LLRQ_THREAD_POK_THREAD_RESUME_04}
 * 13. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_POK_THREAD_RESUME_04}
 * 14. Return @p ret. @llrref{LLRQ_THREAD_POK_THREAD_RESUME_04}
 *
 * @calls
 * - get_thread_by_id()
 * - pok_thread_is_periodic()
 * - pok_preemption_local_disable()
 * - thread_resume()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_resume(pok_thread_id_t id)
{
    int32_t ret;

    pok_thread_t *t = get_thread_by_id(id);
    if(t == NULL) {
        return ESRCH;
    }

    // can't resume self, lol
    if (t == current_thread) {
        return EINVAL;
    }

	// although periodic process can never be suspended anyway,
	// ARINC-653 requires different error code
    if (pok_thread_is_periodic(t)) {
        return ENOTSUP;
    }

    pok_preemption_local_disable();

    ret = EPERM;
    if (t->state == POK_STATE_STOPPED) {
        goto out;
    }

	ret = EALREADY;
    if (!t->suspended) {
        goto out;
    }

    thread_resume(t);

	ret = EOK;
out:
	pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname pok_thread_suspend_target
 *
 * @description
 * Suspends another thread (SUSPEND).
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The thread ID.}
 * @endtable
 *
 * @return EOK; ESRCH for a bad ID; EINVAL for the current thread; ENOTSUP
 *         for a periodic thread; EPERM for a stopped thread or the thread
 *         holding the partition's lock; EALREADY if it is suspended
 *         already.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{ret, int32_t, The result}
 * @row{t, pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_01}: If @p id is a created
 *   aperiodic process of the current partition other than the caller, and the
 *   process is not stopped, does not hold the lock of preemption and is not
 *   suspended, @p pok_thread_suspend_target() shall suspend it and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_04,
 *     LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_08}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_02}: If @p id is not a created
 *   process of the current partition other than the main process and the error
 *   handler, @p pok_thread_suspend_target() shall return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_03}: If @p id is the calling
 *   process, @p pok_thread_suspend_target() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_02}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_04}: If @p id is another
 *   created process of the current partition that is periodic,
 *   @p pok_thread_suspend_target() shall return @p{ENOTSUP} without suspending
 *   it.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_03}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_05}: If @p id is another
 *   created aperiodic process of the current partition that is not stopped,
 *   does not hold the lock of preemption and is already suspended,
 *   @p pok_thread_suspend_target() shall return @p{EALREADY}.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_07}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_06}: If @p id is another
 *   created aperiodic process of the current partition that is stopped or
 *   holds the lock of preemption, @p pok_thread_suspend_target() shall return
 *   @p{EPERM} without suspending it.
 *   @traced_from{SRQ_JET_THR_008}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_05,
 *     LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_06}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_01}: If @p get_thread_by_id()
 *   returns NULL for @p id, @p pok_thread_suspend_target() shall return
 *   @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_02}: If the thread exists and
 *   is the current thread, @p pok_thread_suspend_target() shall return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_03}: If the thread is another
 *   one and @p pok_thread_is_periodic() returns true for it,
 *   @p pok_thread_suspend_target() shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_04}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_04}: If these checks pass,
 *   @p pok_thread_suspend_target() shall call @p pok_preemption_local_disable()
 *   before it reads the state of the thread and
 *   @p pok_preemption_local_enable() before it returns.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_05}: If @p state of the thread
 *   is @p{POK_STATE_STOPPED}, @p pok_thread_suspend_target() shall return
 *   @p{EPERM}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_06}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_06}: If the thread is not
 *   stopped, @p lock_level of the partition is greater than 0 and
 *   @p thread_locked is the thread, @p pok_thread_suspend_target() shall return
 *   @p{EPERM}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_06}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_07}: If the thread is not
 *   stopped, is not the locking thread (or the lock level is 0) and its
 *   @p suspended is true, @p pok_thread_suspend_target() shall return
 *   @p{EALREADY}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_05}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_08}: If the thread is not
 *   stopped, is not the locking thread (or the lock level is 0) and its
 *   @p suspended is false, @p pok_thread_suspend_target() shall call
 *   @p thread_suspend() with it and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_01}
 *
 * @design
 * 1. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p t. @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_01}
 * 2. If @p t is NULL: @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_01}
 *    1. Return @p{ESRCH}.
 * 3. If @p t is equal to @p{current_thread}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_02}
 *    1. Return @p{EINVAL}.
 * 4. If @p{pok_thread_is_periodic(t)} is true:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_03}
 *    1. Return @p{ENOTSUP}.
 * 5. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_04}
 * 6. Set @p ret to @p{EPERM}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_05}
 * 7. If @p{t->state} is equal to @p{POK_STATE_STOPPED}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_05}
 *    1. Go to the label @p out.
 * 8. If @p{current_partition_arinc->lock_level} is greater than @p{0U} and
 *    @p{current_partition_arinc->thread_locked} is equal to @p{t}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_06}
 *    1. Go to the label @p out.
 * 9. Set @p ret to @p{EALREADY}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_07}
 * 10. If @p{t->suspended} is true:
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_07}
 *     1. Go to the label @p out.
 * 11. Call @p thread_suspend() with the argument @p t.
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_08}
 * 12. Set @p ret to @p{EOK}.
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_08}
 * 13. Label @p{out}: @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_04}
 * 14. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_04}
 * 15. Return @p ret. @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_TARGET_04}
 *
 * @calls
 * - get_thread_by_id()
 * - pok_thread_is_periodic()
 * - pok_preemption_local_disable()
 * - thread_suspend()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_suspend_target(pok_thread_id_t id)
{
    int32_t ret;

    pok_thread_t *t = get_thread_by_id(id);
    if(t == NULL) {
        return ESRCH;
    }

	// can't suspend current process
	// _using this function_
	// (use pok_thread_suspend instead)
    if (t == current_thread) {
        return EINVAL;
    }

	// although periodic process can never be suspended anyway,
	// ARINC-653 requires different error code
    if (pok_thread_is_periodic(t)) {
        return ENOTSUP;
    }

    pok_preemption_local_disable();

    ret = EPERM;
    // can't suspend stopped (dormant) process
    if (t->state == POK_STATE_STOPPED) {
        goto out;
    }

    // Cannot suspend process holded preemption lock.
    if ((current_partition_arinc->lock_level > 0U)
		&& (current_partition_arinc->thread_locked == t)) {
        goto out;
    }

	ret = EALREADY;
    if (t->suspended) {
        goto out;
    }

    thread_suspend(t);

	ret = EOK;
out:
	pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname pok_thread_suspend
 *
 * @description
 * Suspends the current thread, for a time or forever (SUSPEND_SELF); a timeout
 * of 0 does nothing.
 *
 * @params
 * @table
 * @row{timeout, const pok_time_t * JET_USER, [in] Partition address of the
 *   timeout.}
 * @endtable
 *
 * @return EOK (resumed, or timeout 0), the wait result of a timed
 *         suspension (ETIMEDOUT); EFAULT for a bad address;
 *         ENOTSUP for a periodic thread; EDEADLK if it may not wait.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_time, const pok_time_t *, Kernel address of the timeout}
 * @row{kernel_time, pok_time_t, The timeout}
 * @row{t, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_01}: If the partition may read the
 *   time-out at @p timeout, the current process is aperiodic and may wait, and
 *   the time-out is infinite, @p pok_thread_suspend() shall suspend the process
 *   until it is resumed and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_006, SRQ_JET_THR_017}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_04,
 *     LLRQ_THREAD_POK_THREAD_SUSPEND_06}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_02}: If the partition may read the
 *   time-out at @p timeout and the current process is periodic,
 *   @p pok_thread_suspend() shall return @p{ENOTSUP} without suspending it.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_02}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_03}: If the partition may not read
 *   the time-out at @p timeout, @p pok_thread_suspend() shall return
 *   @p{EFAULT} without suspending the current process.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_04}: If the partition may read the
 *   time-out, the current process is aperiodic and may wait, and the time-out
 *   is 0, @p pok_thread_suspend() shall return @p{EOK} without
 *   suspending the process.
 *   @traced_from{SRQ_JET_THR_017}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_05}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_05}: If the partition may read the
 *   time-out, the current process is aperiodic and may wait, and the time-out
 *   is neither 0 nor infinite, @p pok_thread_suspend() shall suspend the
 *   process until it is resumed or the time-out ends.
 *   @traced_from{SRQ_JET_THR_006}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_06}: If a process suspended with a
 *   finite time-out is resumed before the time-out ends,
 *   @p pok_thread_suspend() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_006}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_07}: If the time-out of a suspension
 *   ends before the process is resumed, @p pok_thread_suspend() shall return
 *   @p{ETIMEDOUT}.
 *   @traced_from{SRQ_JET_THR_006}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_SUSPEND_08}: If the partition may read the
 *   time-out at @p timeout and the current process is aperiodic and may not
 *   wait, @p pok_thread_suspend() shall return @p{EDEADLK} without suspending
 *   it.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_SUSPEND_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_01}: If
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p timeout,
 *   @p pok_thread_suspend() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_02}: If @p timeout is readable and
 *   @p pok_thread_is_periodic() returns true for the current thread,
 *   @p pok_thread_suspend() shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_03}: If the thread is aperiodic and
 *   @p thread_is_waiting_allowed() returns false, @p pok_thread_suspend() shall
 *   return @p{EDEADLK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_08}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_04}: If these checks pass,
 *   @p pok_thread_suspend() shall call @p pok_preemption_local_disable() before
 *   it suspends the thread and @p pok_preemption_local_enable() before it
 *   returns.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_05}: If the time-out (the value at
 *   @p timeout) is 0, @p pok_thread_suspend() shall return @p{EOK}
 *   without suspending the thread.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_04}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_06}: If @p pok_time_is_infinity()
 *   returns true for the time-out, @p pok_thread_suspend() shall call
 *   @p thread_suspend() with the current thread and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_SUSPEND_07}: If the time-out is neither 0 nor
 *   infinite, @p pok_thread_suspend() shall call @p thread_suspend() and then
 *   @p thread_suspend_timed() with the current thread and the time-out, and
 *   return @p wait_result of the thread.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_SUSPEND_05,
 *     HLRQ_THREAD_POK_THREAD_SUSPEND_06, HLRQ_THREAD_POK_THREAD_SUSPEND_07}
 *
 * @design
 * 1. Set @p t to @p{current_thread}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_04},
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_05},
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_06},
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 * 2. Set @p k_time to @p{jet_user_to_kernel_typed_ro(timeout)}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_01}
 * 3. If @p k_time is NULL: @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_01}
 *    1. Return @p{EFAULT}.
 * 4. Set @p kernel_time to the value at @p k_time.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_01}
 * 5. If @p{pok_thread_is_periodic(t)} is true:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_02}
 *    1. Return @p{ENOTSUP}.
 * 6. If @p thread_is_waiting_allowed() is false:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_03}
 *    1. Return @p{EDEADLK}.
 * 7. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_04}
 * 8. If @p kernel_time is equal to @p 0:
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_05}
 *    1. Go to the label @p out.
 * 9. Call @p thread_suspend() with the argument @p t.
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_06},
 *    @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 * 10. If @p{pok_time_is_infinity(kernel_time)} is false:
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_06},
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 *     1. Go to the label @p suspend_timed.
 *        @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 * 11. Label @p{out}: @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_05},
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_06}
 * 12. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_04}
 * 13. Return @p{EOK}. @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_05},
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_06}
 * 14. Label @p{suspend_timed}: @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 * 15. Call @p thread_suspend_timed() with the arguments @p t and
 *     @p kernel_time. @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 * 16. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_04}
 * 17. Return @p{t->wait_result}. @llrref{LLRQ_THREAD_POK_THREAD_SUSPEND_07}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - pok_thread_is_periodic()
 * - thread_is_waiting_allowed()
 * - pok_preemption_local_disable()
 * - thread_suspend()
 * - pok_time_is_infinity()
 * - pok_preemption_local_enable()
 * - thread_suspend_timed()
 */
int32_t pok_thread_suspend(const pok_time_t* JET_USER timeout)
{
    pok_thread_t *t = current_thread;

	const pok_time_t* JET_KUSER k_time =
	    jet_user_to_kernel_typed_ro(timeout);
    if(k_time == NULL) {
        return EFAULT;
    }

    pok_time_t kernel_time = *k_time;

    // although periodic process can never be suspended anyway,
	// ARINC-653 requires different error code
    if (pok_thread_is_periodic(t)) {
        return ENOTSUP;
    }

    if (!thread_is_waiting_allowed()) {
        return EDEADLK;
    }

    pok_preemption_local_disable();

	if(kernel_time == 0) {
	    goto out; // Nothing to do with 0 timeout.
	}

    thread_suspend(t);

	if(!pok_time_is_infinity(kernel_time)) {
	    goto suspend_timed;
	}

out:
	pok_preemption_local_enable();

    return EOK;

suspend_timed:
    thread_suspend_timed(t, kernel_time);

    pok_preemption_local_enable();

    return t->wait_result;
}

/**
 * @funcname pok_thread_stop_target
 *
 * @description
 * Stops another thread (STOP). A thread in an msection can't be stopped at
 * once: the caller waits for it (donation) until it leaves its msections, or
 * joins the threads already waiting for it.
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The thread ID.}
 * @endtable
 *
 * @return EOK; ESRCH for a bad ID; EINVAL for
 *         the current thread; EALREADY for a stopped thread.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{ret, int32_t, The result}
 * @row{t, pok_thread_t *, The target thread}
 * @row{thread_current, pok_thread_t *, The current thread}
 * @row{tshd_target, jet_thread_shared_data_t *, The target's shared data}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_TARGET_01}: If @p id is a created
 *   process of the current partition other than the caller that is not stopped,
 *   that no process is stopping, that waits for the stop of no process and that
 *   is in no critical section, @p pok_thread_stop_target() shall stop it at
 *   once and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_TARGET_03,
 *     LLRQ_THREAD_POK_THREAD_STOP_TARGET_10}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_TARGET_02}: If the process is not
 *   stopped, no process is stopping it, and it is in a critical section or
 *   waits for the stop of another process, @p pok_thread_stop_target() shall
 *   delay its stop until it can stop, the caller waiting for it and giving it
 *   its time, and return @p{EOK}.
 *   @traced_from{SRQ_JET_SYNC_005, SRQ_JET_THR_020}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_TARGET_03,
 *     LLRQ_THREAD_POK_THREAD_STOP_TARGET_05,
 *     LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_TARGET_03}: If
 *   @p pok_thread_stop_target() delays the stop of a waiting process, it shall
 *   wake the process with the result of its wait @p{ECANCELED}.
 *   @traced_from{SRQ_JET_SYNC_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_TARGET_09}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_TARGET_04}: If @p id is not a created
 *   process of the current partition other than the main process and the error
 *   handler, @p pok_thread_stop_target() shall return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_TARGET_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_TARGET_05}: If another process is
 *   already stopping the process, @p pok_thread_stop_target() shall make the
 *   caller wait for that stop too and then return @p{EALREADY}.
 *   @traced_from{SRQ_JET_SYNC_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_TARGET_06,
 *     LLRQ_THREAD_POK_THREAD_STOP_TARGET_07}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_TARGET_06}: If @p id is the calling
 *   process, @p pok_thread_stop_target() shall return @p{EINVAL}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_TARGET_02}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_TARGET_07}: If @p id is another created
 *   process of the current partition that is stopped,
 *   @p pok_thread_stop_target() shall return @p{EALREADY}.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_TARGET_04}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_01}: If @p get_thread_by_id()
 *   returns NULL for @p id, @p pok_thread_stop_target() shall return
 *   @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_04}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_02}: If the thread (the target)
 *   exists and is @p thread_current of the partition,
 *   @p pok_thread_stop_target() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_06}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_03}: If these checks pass,
 *   @p pok_thread_stop_target() shall call @p pok_preemption_local_disable()
 *   before it reads the state of the target and
 *   @p pok_preemption_local_enable() before it returns.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_01,
 *     HLRQ_THREAD_POK_THREAD_STOP_TARGET_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_04}: If @p state of the target is
 *   @p{POK_STATE_STOPPED}, @p pok_thread_stop_target() shall return
 *   @p{EALREADY}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_07}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_05}: If the target is not
 *   stopped, its @p donate_target is not NULL and its @p first_donator is NULL,
 *   @p pok_thread_stop_target() shall set its @p first_donator to the current
 *   thread, set @p donate_target and @p next_donator of the current thread to
 *   @p donate_target and @p next_donator of the target, set @p next_donator of
 *   the target to the current thread, call @p pok_sched_local_invalidate() and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_06}: If the target is not
 *   stopped, its @p donate_target is not NULL and its @p first_donator is not
 *   NULL, @p pok_thread_stop_target() shall set @p donate_target and
 *   @p next_donator of the current thread to @p donate_target and
 *   @p next_donator of the target, set @p next_donator of the target to the
 *   current thread, call @p pok_sched_local_invalidate() and return
 *   @p{EALREADY}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_05}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_07}: If the target is not
 *   stopped, its @p donate_target is NULL and its @p first_donator is not NULL,
 *   @p pok_thread_stop_target() shall set @p donate_target of the current
 *   thread to the target and its @p next_donator to @p first_donator of the
 *   target, set @p first_donator of the target to the current thread, call
 *   @p pok_sched_local_invalidate() and return @p{EALREADY}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_05}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}: If the target is not
 *   stopped, has no @p donate_target and no @p first_donator, and
 *   @p msection_count of its shared data is not 0, @p pok_thread_stop_target()
 *   shall set @p donate_target of the current thread to the target and its
 *   @p next_donator to NULL, set @p first_donator of the target to the current
 *   thread and @p thread_kernel_flags of its shared data to
 *   @p{THREAD_KERNEL_FLAG_KILLED}, call @p pok_sched_local_invalidate() and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_09}: In that case, if and only if
 *   @p state of the target is @p{POK_STATE_WAITING},
 *   @p pok_thread_stop_target() shall first call @p thread_wake_up() with it
 *   and set its @p wait_result to @p{ECANCELED}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_TARGET_10}: If the target is not
 *   stopped, has no @p donate_target and no @p first_donator, and
 *   @p msection_count of its shared data is 0, @p pok_thread_stop_target()
 *   shall call @p thread_stop() with it and return @p{EOK}, without
 *   calling @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_TARGET_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_05},
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_06},
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_07},
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}
 * 2. Set @p ret to @p{ESRCH}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_01}
 * 3. Call @p get_thread_by_id() with the argument @p id, and store the result
 *    in @p t. @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_01}
 * 4. If @p t is NULL: @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_01}
 *    1. Return @p{ESRCH}.
 * 5. Set @p thread_current to @p{part->thread_current}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_02}
 * 6. If @p t is equal to @p{thread_current}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_02}
 *    1. Return @p{EINVAL}.
 * 7. Set @p tshd_target to @p{part->kshd->tshd + (t - part->threads)}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}
 * 8. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_03}
 * 9. Set @p ret to @p{EALREADY}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_04},
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_06},
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_07}
 * 10. If @p{t->state} is equal to @p{POK_STATE_STOPPED}:
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_04}
 *     1. Go to the label @p out.
 * 11. If @p{t->relations_stop.donate_target} is not NULL:
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_05},
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_06}
 *     1. If @p{t->relations_stop.first_donator} is NULL:
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_05}
 *        1. Set @p{t->relations_stop.first_donator} to @p thread_current.
 *        2. Set @p ret to @p{EOK}.
 *     2. Set @p{thread_current->relations_stop.donate_target} to
 *        @p{t->relations_stop.donate_target}.
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_05},
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_06}
 *     3. Set @p{thread_current->relations_stop.next_donator} to
 *        @p{t->relations_stop.next_donator}.
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_05},
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_06}
 *     4. Set @p{t->relations_stop.next_donator} to @p thread_current.
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_05},
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_06}
 * 12. Otherwise, if @p{t->relations_stop.first_donator} is not NULL:
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_07}
 *     1. Set @p{thread_current->relations_stop.donate_target} to @p t.
 *     2. Set @p{thread_current->relations_stop.next_donator} to
 *        @p{t->relations_stop.first_donator}.
 *     3. Set @p{t->relations_stop.first_donator} to @p thread_current.
 * 13. Otherwise, if @p{tshd_target->msection_count} is not equal to @p{0U}:
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08},
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_09}
 *     1. If @p{t->state} is equal to @p{POK_STATE_WAITING}:
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_09}
 *        1. Call @p thread_wake_up() with the argument @p t.
 *        2. Set @p{t->wait_result} to @p{ECANCELED}.
 *     2. Set @p{thread_current->relations_stop.donate_target} to @p t.
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}
 *     3. Set @p{thread_current->relations_stop.next_donator} to @p NULL.
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}
 *     4. Set @p{t->relations_stop.first_donator} to @p thread_current.
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}
 *     5. Set @p ret to @p{EOK}.
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}
 *     6. Set @p{tshd_target->thread_kernel_flags} to
 *        @p{THREAD_KERNEL_FLAG_KILLED}.
 *        @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}
 * 14. Otherwise: @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_10}
 *     1. Set @p ret to @p{EOK}.
 *     2. Call @p thread_stop() with the argument @p t.
 *     3. Go to the label @p out.
 * 15. Call @p pok_sched_local_invalidate().
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_05},
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_06},
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_07},
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_08}
 * 16. Label @p{out}: @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_03}
 * 17. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_03}
 * 18. Return @p ret. @llrref{LLRQ_THREAD_POK_THREAD_STOP_TARGET_03}
 *
 * @calls
 * - get_thread_by_id()
 * - pok_preemption_local_disable()
 * - thread_wake_up()
 * - thread_stop()
 * - pok_sched_local_invalidate()
 * - pok_preemption_local_enable()
 */
int32_t pok_thread_stop_target(pok_thread_id_t id)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    int32_t ret = ESRCH;

    pok_thread_t *t = get_thread_by_id(id);
    if(t == NULL) {
        return ESRCH;
    }

	pok_thread_t* thread_current = part->thread_current;

    // can's stop self
	// use pok_thread_stop to do that
    if (t == thread_current) {
        return EINVAL;
    }

    jet_thread_shared_data_t* tshd_target = part->kshd->tshd
        + (t - part->threads);

    pok_preemption_local_disable();

    ret = EALREADY;
    if (t->state == POK_STATE_STOPPED)
    {
        // Target process is already stopped.
        goto out;
    }

    if(t->relations_stop.donate_target != NULL)
    {
        /* target waits other thread to stop. */
        if(t->relations_stop.first_donator == NULL)
        {
            t->relations_stop.first_donator = thread_current;
            ret = EOK;
        }

        // Add ourselves into the list of "donators" *after* the target.
        thread_current->relations_stop.donate_target = t->relations_stop.donate_target;
        thread_current->relations_stop.next_donator = t->relations_stop.next_donator;
        t->relations_stop.next_donator = thread_current;
    }
    else if(t->relations_stop.first_donator != NULL)
    {
        /* Someone else waits for the target. */
        // Add ourselves into the beginning of the list of "donators".
        thread_current->relations_stop.donate_target = t;
        thread_current->relations_stop.next_donator = t->relations_stop.first_donator;
        t->relations_stop.first_donator = thread_current;
    }
    else if(tshd_target->msection_count != 0U)
    {
        /* target currently owners the section. Cannot kill it immediately. */
        if(t->state == POK_STATE_WAITING)
        {
            // Interrupt waiting on msection.
            thread_wake_up(t);
            t->wait_result = ECANCELED;
        }

        thread_current->relations_stop.donate_target = t;
        thread_current->relations_stop.next_donator = NULL;
        t->relations_stop.first_donator = thread_current;

        ret = EOK;

        tshd_target->thread_kernel_flags = THREAD_KERNEL_FLAG_KILLED;
    }
    else
    {
        // Target thread can be stopped immediately.
        ret = EOK;
        thread_stop(t);

        goto out;
    }
    // Notify scheduler that threads cannot continue its execution now.
    pok_sched_local_invalidate();

out:
	pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname pok_thread_stop
 *
 * @description
 * Stops the current thread (STOP_SELF); for the error handler, finishes the
 * handling of the error.
 *
 * @return EOK; EINVAL if another thread is stopping this
 *         one.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{t, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_01}: If no other process is stopping the
 *   current process, @p pok_thread_stop() shall stop the current process and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_009}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_02}: @p pok_thread_stop() shall, for the
 *   error handler, end the handling of the current error and handle the errors
 *   that remain.
 *   @traced_from{SRQ_JET_HM_007, SRQ_JET_HM_009}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_02}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_STOP_03}: If another process is already
 *   stopping the current process, @p pok_thread_stop() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EINVAL} without stopping it.
 *   @traced_from{SRQ_JET_SYNC_005, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_STOP_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_01}: If @p first_donator of
 *   @p thread_current of the partition is NULL, @p pok_thread_stop() shall call
 *   @p pok_preemption_local_disable(), then @p thread_stop() with the thread,
 *   then @p pok_sched_local_invalidate() and @p pok_preemption_local_enable(),
 *   and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_02}: With @p{POK_NEEDS_ERROR_HANDLING},
 *   if and only if the thread is @p thread_error of the partition,
 *   @p pok_thread_stop() shall call @p error_check_after_handler() and then
 *   @p error_ignore_sync() after @p thread_stop().
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_STOP_03}: If @p first_donator of
 *   @p thread_current of the partition is not NULL, @p pok_thread_stop() shall
 *   call @p pok_preemption_local_disable(), then @p pok_thread_emit_os_error()
 *   once with the thread, then @p pok_preemption_local_enable(), and return
 *   @p{EINVAL} without calling @p thread_stop().
 *   @traced_from{HLRQ_THREAD_POK_THREAD_STOP_03}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_01}
 * 2. Set @p t to @p{part->thread_current}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_01}
 * 3. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_01},
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_03}
 * 4. If @p{t->relations_stop.first_donator} is not NULL:
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_01},
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_03}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p t.
 *       @llrref{LLRQ_THREAD_POK_THREAD_STOP_03}
 *    2. Call @p pok_preemption_local_enable().
 *       @llrref{LLRQ_THREAD_POK_THREAD_STOP_03}
 *    3. Return @p{EINVAL}. @llrref{LLRQ_THREAD_POK_THREAD_STOP_03}
 * 5. Call @p thread_stop() with the argument @p t.
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_01}
 * 6. If @p t is equal to @p{part->thread_error}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_02}
 *    1. Call @p error_check_after_handler().
 *    2. Call @p error_ignore_sync().
 * 7. Call @p pok_sched_local_invalidate().
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_01}
 * 8. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_THREAD_POK_THREAD_STOP_01}
 * 9. Return @p{EOK}. @llrref{LLRQ_THREAD_POK_THREAD_STOP_01}
 *
 * @calls
 * - pok_preemption_local_disable()
 * - pok_thread_emit_os_error()
 * - pok_preemption_local_enable()
 * - thread_stop()
 * - error_check_after_handler()
 * - error_ignore_sync()
 * - pok_sched_local_invalidate()
 */
int32_t pok_thread_stop(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* t = part->thread_current;

    pok_preemption_local_disable();

    // Thread cannot executed anything in donation state.
    assert(t->relations_stop.donate_target == NULL);
    // While already stopped, thread shouldn't stop itself.
    if(t->relations_stop.first_donator != NULL)
    {
        pok_thread_emit_os_error(t);
        pok_preemption_local_enable();
        return EINVAL;
    }
    /*
     * It is *possible* for thread to be stopped while in msection.
     * But this cannot hurt kernel.
     *
     * TODO: Should additional os-check to be added?
     */
    thread_stop(t);

#ifdef POK_NEEDS_ERROR_HANDLING
    if(t == part->thread_error)
    {
        error_check_after_handler();

        error_ignore_sync();
    }
#endif
    // Stopping current thread always change scheduling.
    pok_sched_local_invalidate();
	pok_preemption_local_enable();

	return EOK;
}

/**
 * @funcname pok_thread_find
 *
 * @description
 * Gives the ID of a thread by its name (GET_PROCESS_ID).
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name.}
 * @row{id, pok_thread_id_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return EOK; EFAULT for a bad address; ESRCH if
 *         there is no such thread.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_id, pok_thread_id_t *, Kernel address of the result}
 * @row{k_name, const char *, Kernel address of the name}
 * @row{kernel_name, char[30], A copy of the name}
 * @row{t, pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_FIND_01}: If the partition may read @p name
 *   and write @p id, and a process of the current partition other than the main
 *   process and the error handler has the name, @p pok_thread_find() shall
 *   store its identifier at @p id and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_003}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_FIND_04}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_FIND_02}: If the partition may not read
 *   @p{MAX_NAME_LENGTH} bytes at @p name or may not write the identifier at
 *   @p id, @p pok_thread_find() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_FIND_01, LLRQ_THREAD_POK_THREAD_FIND_02}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_FIND_03}: If the partition may read @p name
 *   and write @p id, and no process of the current partition other than the
 *   main process and the error handler has the name, @p pok_thread_find() shall
 *   return @p{ESRCH}.
 *   @traced_from{SRQ_JET_THR_003}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_FIND_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_FIND_01}: If @p jet_user_to_kernel_ro()
 *   returns NULL for @p name and @p{MAX_NAME_LENGTH}, @p pok_thread_find()
 *   shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_FIND_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_FIND_02}: If the name is readable and
 *   @p jet_user_to_kernel_typed() returns NULL for @p id, @p pok_thread_find()
 *   shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_FIND_02}
 * - @llrid{LLRQ_THREAD_POK_THREAD_FIND_03}: If both give an address,
 *   @p pok_thread_find() shall copy the @p{MAX_NAME_LENGTH} bytes of the name
 *   to a kernel buffer with @p memcpy() and return @p{ESRCH} if
 *   @p find_thread() returns NULL for it.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_FIND_03}
 * - @llrid{LLRQ_THREAD_POK_THREAD_FIND_04}: If @p find_thread() returns a
 *   thread, @p pok_thread_find() shall store its index in @p threads of the
 *   partition at @p id and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_FIND_01}
 *
 * @design
 * 1. Call @p jet_user_to_kernel_ro() with the arguments @p name and
 *    @p{MAX_NAME_LENGTH}, and store the result in @p k_name.
 *    @llrref{LLRQ_THREAD_POK_THREAD_FIND_01}
 * 2. If @p k_name is NULL: @llrref{LLRQ_THREAD_POK_THREAD_FIND_01}
 *    1. Return @p{EFAULT}.
 * 3. Set @p k_id to @p{jet_user_to_kernel_typed(id)}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_FIND_02}
 * 4. If @p k_id is NULL: @llrref{LLRQ_THREAD_POK_THREAD_FIND_02}
 *    1. Return @p{EFAULT}.
 * 5. Call @p memcpy() with the arguments @p kernel_name, @p k_name and
 *    @p{MAX_NAME_LENGTH}. @llrref{LLRQ_THREAD_POK_THREAD_FIND_03},
 *    @llrref{LLRQ_THREAD_POK_THREAD_FIND_04}
 * 6. Call @p find_thread() with the argument @p kernel_name, and store the
 *    result in @p t. @llrref{LLRQ_THREAD_POK_THREAD_FIND_03},
 *    @llrref{LLRQ_THREAD_POK_THREAD_FIND_04}
 * 7. If @p t is NULL: @llrref{LLRQ_THREAD_POK_THREAD_FIND_03}
 *    1. Return @p{ESRCH}.
 * 8. Set @p{*k_id} to @p{t - current_partition_arinc->threads}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_FIND_04}
 * 9. Return @p{EOK}. @llrref{LLRQ_THREAD_POK_THREAD_FIND_04}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_user_to_kernel()
 * - memcpy()
 * - find_thread()
 */
int32_t pok_thread_find(const char* JET_USER name,
                          pok_thread_id_t* JET_USER id)
{
    char kernel_name[MAX_NAME_LENGTH];
    pok_thread_t* t;

    const char* JET_KUSER k_name = jet_user_to_kernel_ro(name, MAX_NAME_LENGTH);
    if(k_name == NULL) {
        return EFAULT;
    }

    pok_thread_id_t* JET_KUSER k_id = jet_user_to_kernel_typed(id);
    if(k_id == NULL) {
        return EFAULT;
    }

    (void) memcpy(kernel_name, k_name, MAX_NAME_LENGTH);

    t = find_thread(kernel_name);

    if(t == NULL) {
        return ESRCH; // TODO: INVALID_CONFIG for ARINC
    }

    *k_id = t - current_partition_arinc->threads;

	return EOK;
}

/**
 * @funcname pok_sched_end_period
 *
 * @description
 * Ends the current activation of a periodic thread (PERIODIC_WAIT): it waits
 * for its next activation, with its deadline moved.
 *
 * @return EOK; ENOTSUP for an aperiodic thread; EDEADLK if it may not
 *         wait.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_SCHED_END_PERIOD_01}: If the current process is
 *   periodic and may wait, @p pok_sched_end_period() shall make it wait for its
 *   next activation and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_011}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 * - @hlrid{HLRQ_THREAD_POK_SCHED_END_PERIOD_02}: @p pok_sched_end_period()
 *   shall move the deadline of the process to its next activation plus its time
 *   capacity.
 *   @traced_from{SRQ_JET_THR_011}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 * - @hlrid{HLRQ_THREAD_POK_SCHED_END_PERIOD_03}: If the current process is
 *   aperiodic, @p pok_sched_end_period() shall return @p{ENOTSUP} without
 *   waiting.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_END_PERIOD_01}
 * - @hlrid{HLRQ_THREAD_POK_SCHED_END_PERIOD_04}: If the current process is
 *   periodic and may not wait, @p pok_sched_end_period() shall return
 *   @p{EDEADLK} without waiting.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_END_PERIOD_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_SCHED_END_PERIOD_01}: If @p pok_thread_is_periodic()
 *   returns false for the current thread, @p pok_sched_end_period() shall
 *   return @p{ENOTSUP}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 * - @llrid{LLRQ_THREAD_POK_SCHED_END_PERIOD_02}: If the thread is periodic and
 *   @p thread_is_waiting_allowed() returns false, @p pok_sched_end_period()
 *   shall return @p{EDEADLK}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_END_PERIOD_04}
 * - @llrid{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}: If both checks pass,
 *   @p pok_sched_end_period() shall call @p pok_preemption_local_disable(), set
 *   @p next_activation of the thread to the result of @p pok_time_add() for it
 *   and @p period, call @p thread_wait_timed() with the thread and
 *   @p next_activation, then @p thread_set_deadline() with the thread and the
 *   result of @p pok_time_add() for @p next_activation and @p time_capacity,
 *   then @p pok_preemption_local_enable(), and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_END_PERIOD_01,
 *     HLRQ_THREAD_POK_SCHED_END_PERIOD_02}
 *
 * @design
 * 1. Set @p t to @p{current_thread}.
 *    @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_01},
 *    @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_02},
 *    @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 * 2. If @p{pok_thread_is_periodic(t)} is false:
 *    @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_01}
 *    1. Return @p{ENOTSUP}.
 * 3. If @p thread_is_waiting_allowed() is false:
 *    @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_02}
 *    1. Return @p{EDEADLK}.
 * 4. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 * 5. Call @p pok_time_add() with the arguments @p{t->next_activation} and
 *    @p{t->period}, and store the result in @p{t->next_activation}.
 *    @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 * 6. Call @p thread_wait_timed() with the arguments @p t and
 *    @p{t->next_activation}. @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 * 7. Call @p thread_set_deadline() with the arguments @p t and
 *    @p{pok_time_add(t->next_activation, t->time_capacity)}.
 *    @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 * 8. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 * 9. Return @p{EOK}. @llrref{LLRQ_THREAD_POK_SCHED_END_PERIOD_03}
 *
 * @calls
 * - pok_thread_is_periodic()
 * - thread_is_waiting_allowed()
 * - pok_preemption_local_disable()
 * - pok_time_add()
 * - thread_wait_timed()
 * - thread_set_deadline()
 * - pok_preemption_local_enable()
 */
int32_t pok_sched_end_period(void)
{
    pok_thread_t* t = current_thread;

    if(!pok_thread_is_periodic(t)) {
        return ENOTSUP;
    }

	if(!thread_is_waiting_allowed()) {
	    return EDEADLK;
	}

    pok_preemption_local_disable();

    t->next_activation = pok_time_add(t->next_activation, t->period);
	thread_wait_timed(t, t->next_activation);
	thread_set_deadline(t,
	    pok_time_add(t->next_activation, t->time_capacity));

	pok_preemption_local_enable();

    return EOK;
}

/**
 * @funcname pok_sched_replenish
 *
 * @description
 * Moves the current thread's deadline to now plus a budget (REPLENISH); an
 * infinite budget removes the deadline of an aperiodic thread.
 *
 * @params
 * @table
 * @row{budget, const pok_time_t * JET_USER, [in] Partition address of the
 *   budget.}
 * @endtable
 *
 * @return EOK; EFAULT for a bad address;
 *         EALREADY in the error handler or outside NORMAL mode;
 *         ERANGE if the deadline would pass the next activation (or an
 *         infinite budget of a periodic thread).
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{calculated_deadline, pok_time_t, The new deadline}
 * @row{k_budget, const pok_time_t *, Kernel address of the budget}
 * @row{kernel_budget, pok_time_t, The budget}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{ret, int32_t, The result}
 * @row{t, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_SCHED_REPLENISH_01}: If the current process is not
 *   the error handler, the partition is in @p{NORMAL} mode, the time capacity
 *   of the process is finite, the budget is finite, and the process is
 *   aperiodic or the present time plus the budget is before its next
 *   activation, @p pok_sched_replenish() shall move its deadline to the present
 *   time plus the budget and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_022}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_REPLENISH_05,
 *     LLRQ_THREAD_POK_SCHED_REPLENISH_09}
 * - @hlrid{HLRQ_THREAD_POK_SCHED_REPLENISH_02}: If the partition may read the
 *   budget at @p budget, and the current process is the error handler or the
 *   partition is not in @p{NORMAL} mode, @p pok_sched_replenish() shall return
 *   @p{EALREADY} without changing the deadline.
 *   @traced_from{SRQ_JET_THR_022}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_REPLENISH_02,
 *     LLRQ_THREAD_POK_SCHED_REPLENISH_03}
 * - @hlrid{HLRQ_THREAD_POK_SCHED_REPLENISH_03}: If the partition may not read
 *   the budget at @p budget, @p pok_sched_replenish() shall return
 *   @p{EFAULT} without changing the deadline.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_REPLENISH_01}
 * - @hlrid{HLRQ_THREAD_POK_SCHED_REPLENISH_04}: If the current process is not
 *   the error handler, the partition is in @p{NORMAL} mode, the time capacity
 *   of the process is finite, the process is aperiodic and the budget is
 *   infinite, @p pok_sched_replenish() shall remove the deadline of the process
 *   and return @p{EOK}.
 *   @traced_from{SRQ_JET_THR_022}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_REPLENISH_07}
 * - @hlrid{HLRQ_THREAD_POK_SCHED_REPLENISH_05}: If the current process is not
 *   the error handler, the partition is in @p{NORMAL} mode and the time
 *   capacity of the process is infinite, @p pok_sched_replenish() shall return
 *   @p{EOK} without changing the deadline.
 *   @traced_from{SRQ_JET_THR_022}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_REPLENISH_04}
 * - @hlrid{HLRQ_THREAD_POK_SCHED_REPLENISH_06}: If the current process is not
 *   the error handler, the partition is in @p{NORMAL} mode, the time capacity
 *   of the process is finite, the process is periodic, and the budget is
 *   infinite or the present time plus the budget is not before its next
 *   activation, @p pok_sched_replenish() shall return @p{ERANGE}
 *   without changing the deadline.
 *   @traced_from{SRQ_JET_THR_022}
 *   @traces_to{LLRQ_THREAD_POK_SCHED_REPLENISH_06,
 *     LLRQ_THREAD_POK_SCHED_REPLENISH_08}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_SCHED_REPLENISH_01}: If
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p budget,
 *   @p pok_sched_replenish() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_REPLENISH_03}
 * - @llrid{LLRQ_THREAD_POK_SCHED_REPLENISH_02}: If @p budget is readable and
 *   (with @p{POK_NEEDS_ERROR_HANDLING}) the current thread is @p thread_error,
 *   @p pok_sched_replenish() shall return @p{EALREADY}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_REPLENISH_02}
 * - @llrid{LLRQ_THREAD_POK_SCHED_REPLENISH_03}: If the current thread is not
 *   @p thread_error and @p mode of the partition is not
 *   @p{POK_PARTITION_MODE_NORMAL}, @p pok_sched_replenish() shall return
 *   @p{EALREADY}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_REPLENISH_02}
 * - @llrid{LLRQ_THREAD_POK_SCHED_REPLENISH_04}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL} and @p pok_time_is_infinity() returns true
 *   for @p time_capacity of the thread, @p pok_sched_replenish() shall return
 *   @p{EOK} without changing the deadline.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_REPLENISH_05}
 * - @llrid{LLRQ_THREAD_POK_SCHED_REPLENISH_05}: If @p time_capacity is finite,
 *   @p pok_sched_replenish() shall call @p pok_preemption_local_disable()
 *   before it changes the deadline and @p pok_preemption_local_enable() before
 *   it returns.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_REPLENISH_01}
 * - @llrid{LLRQ_THREAD_POK_SCHED_REPLENISH_06}: If the budget (the value at
 *   @p budget) is infinite and @p period of the thread is finite,
 *   @p pok_sched_replenish() shall return @p{ERANGE}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_REPLENISH_06}
 * - @llrid{LLRQ_THREAD_POK_SCHED_REPLENISH_07}: If the budget and @p period are
 *   infinite, @p pok_sched_replenish() shall call @p delayed_event_remove()
 *   with the delayed events of the partition and @p{thread_deadline_event} of
 *   the thread, and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_REPLENISH_04}
 * - @llrid{LLRQ_THREAD_POK_SCHED_REPLENISH_08}: If the budget is finite,
 *   @p period is finite and the result of @p pok_time_add() for the result of
 *   @p jet_system_time() and the budget is not less than @p next_activation of
 *   the thread, @p pok_sched_replenish() shall return @p{ERANGE}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_REPLENISH_06}
 * - @llrid{LLRQ_THREAD_POK_SCHED_REPLENISH_09}: If the budget is finite, and
 *   @p period is infinite or that deadline is less than @p next_activation,
 *   @p pok_sched_replenish() shall call @p thread_set_deadline() with the
 *   thread and the deadline, and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_POK_SCHED_REPLENISH_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_02},
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_03},
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_07}
 * 2. Set @p k_budget to @p{jet_user_to_kernel_typed_ro(budget)}.
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_01}
 * 3. If @p k_budget is NULL: @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_01}
 *    1. Return @p{EFAULT}.
 * 4. Set @p kernel_budget to the value at @p k_budget.
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_01}
 * 5. Set @p t to @p{current_thread}.
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_02},
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_03},
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_04},
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_05},
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_06},
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_07},
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_08},
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_09}
 * 6. If @p t is equal to @p{part->thread_error}:
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_02}
 *    1. Return @p{EALREADY}.
 * 7. If @p{part->mode} is not equal to @p{POK_PARTITION_MODE_NORMAL}:
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_03}
 *    1. Return @p{EALREADY}.
 * 8. If @p{pok_time_is_infinity(t->time_capacity)} is true:
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_04}
 *    1. Return @p{EOK}.
 * 9. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_05}
 * 10. If @p{pok_time_is_infinity(kernel_budget)} is true:
 *     @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_06},
 *     @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_07}
 *     1. If @p{pok_time_is_infinity(t->period)} is false:
 *        @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_06}
 *        1. Set @p ret to @p{ERANGE}.
 *        2. Go to the label @p out.
 *     2. Call @p delayed_event_remove() with the arguments the address of
 *        @p{part->partition_delayed_events} and the address of
 *        @p{t->thread_deadline_event}.
 *        @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_07}
 *     3. Set @p ret to @p{EOK}.
 *        @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_07}
 * 11. Otherwise: @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_08},
 *     @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_09}
 *     1. Call @p pok_time_add() with the arguments @p jet_system_time() and
 *        @p kernel_budget, and store the result in @p calculated_deadline.
 *     2. If @p{pok_time_is_infinity(t->period)} is false and
 *        @p calculated_deadline is greater than or equal to
 *        @p{t->next_activation}: @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_08}
 *        1. Set @p ret to @p{ERANGE}.
 *        2. Go to the label @p out.
 *     3. Call @p thread_set_deadline() with the arguments @p t and
 *        @p calculated_deadline. @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_09}
 *     4. Set @p ret to @p{EOK}.
 *        @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_09}
 * 12. Label @p{out}: @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_06},
 *     @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_08}
 * 13. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_05}
 * 14. Return @p ret. @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_06},
 *     @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_07},
 *     @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_08},
 *     @llrref{LLRQ_THREAD_POK_SCHED_REPLENISH_09}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - pok_time_is_infinity()
 * - pok_preemption_local_disable()
 * - delayed_event_remove()
 * - pok_time_add()
 * - ja_system_time()
 * - thread_set_deadline()
 * - pok_preemption_local_enable()
 */
int32_t pok_sched_replenish(const pok_time_t* JET_USER budget)
{
    int32_t ret;

    pok_partition_arinc_t* part = current_partition_arinc;

    const pok_time_t* JET_KUSER k_budget = jet_user_to_kernel_typed_ro(budget);
    if(k_budget == NULL) {
        return EFAULT;
    }
    pok_time_t kernel_budget = *k_budget;

    pok_thread_t* t = current_thread;

#ifdef POK_NEEDS_ERROR_HANDLING
    if(t == part->thread_error) {
        return EALREADY;
    }
#endif

    if(part->mode != POK_PARTITION_MODE_NORMAL) {
		return EALREADY;
    }

    if(pok_time_is_infinity(t->time_capacity)) {
        return EOK; //nothing to do
    }

    pok_preemption_local_disable();

    if(pok_time_is_infinity(kernel_budget))
    {
        if(!pok_time_is_infinity(t->period))
        {
            ret = ERANGE;
            goto out;
        }

        delayed_event_remove(&part->partition_delayed_events,
            &t->thread_deadline_event);
        ret = EOK;
    }
    else
    {
        pok_time_t calculated_deadline =
            pok_time_add(jet_system_time(), kernel_budget);

        if(!pok_time_is_infinity(t->period)
            && (calculated_deadline >= t->next_activation))
        {
            ret = ERANGE;
            goto out;
        }
        thread_set_deadline(t, calculated_deadline);
        ret = EOK;
    }
out:
    pok_preemption_local_enable();

    return ret;
}


/**
 * @funcname thread_id_is_used
 *
 * @description
 * Tells whether a thread ID read from shared memory is a thread of the
 * partition that was created.
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The thread ID.}
 * @endtable
 *
 * @return TRUE if the ID is that of a created thread, FALSE otherwise.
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
 * - @hlrid{HLRQ_THREAD_THREAD_ID_IS_USED_01}: If a process identifier @p id
 *   read from the memory of the partition is less than the number of created
 *   processes of the current partition, @p thread_id_is_used() shall return
 *   true.
 *   @traced_from{SRQ_JET_SYNC_001, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_THREAD_ID_IS_USED_01}
 * - @hlrid{HLRQ_THREAD_THREAD_ID_IS_USED_02}: If a process identifier @p id
 *   read from the memory of the partition is not less than the number of
 *   created processes of the current partition, @p thread_id_is_used() shall
 *   return false.
 *   @traced_from{SRQ_JET_SYNC_001, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_THREAD_ID_IS_USED_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_THREAD_ID_IS_USED_01}: If @p id is less than
 *   @p nthreads_used of the current partition, @p thread_id_is_used() shall
 *   return true.
 *   @traced_from{HLRQ_THREAD_THREAD_ID_IS_USED_01}
 * - @llrid{LLRQ_THREAD_THREAD_ID_IS_USED_02}: If @p id is not less than
 *   @p nthreads_used of the current partition, @p thread_id_is_used() shall
 *   return false.
 *   @traced_from{HLRQ_THREAD_THREAD_ID_IS_USED_02}
 *
 * @design
 * 1. Return @p{id < current_partition_arinc->nthreads_used}.
 *    @llrref{LLRQ_THREAD_THREAD_ID_IS_USED_01},
 *    @llrref{LLRQ_THREAD_THREAD_ID_IS_USED_02}
 *
 * @calls
 * None.
 */
static pok_bool_t thread_id_is_used(pok_thread_id_t id)
{
    return id < current_partition_arinc->nthreads_used;
}

/**
 * @funcname jet_msection_enter_helper
 *
 * @description
 * Helps the current thread enter an msection that another thread owns: marks it
 * entering, so that the scheduler runs the owner until it leaves.
 *
 * @params
 * @table
 * @row{section, msection_t * JET_USER, [in,out] Partition address of the
 *   msection.}
 * @endtable
 *
 * @return EOK; EFAULT for a bad address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{msection_entering, msection_t *, Kernel address of the msection}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{thread_current, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01}: If the partition may
 *   access the section at @p section and another process owns it,
 *   @p jet_msection_enter_helper() shall make the current process an entering
 *   process, so that the owner runs until it leaves the section, and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_SYNC_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01,
 *     LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_02}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_ENTER_HELPER_02}: If the partition may not
 *   access the section at @p section, @p jet_msection_enter_helper() shall
 *   report the error @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process
 *   and return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_ENTER_HELPER_03}: If the partition may
 *   access the section at @p section and no other process owns it,
 *   @p jet_msection_enter_helper() shall return @p{EOK} without making
 *   the current process an entering process.
 *   @traced_from{SRQ_JET_SYNC_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01,
 *     LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01}: If
 *   @p jet_user_to_kernel_typed() returns an address for @p section,
 *   @p jet_msection_enter_helper() shall call
 *   @p pok_preemption_local_disable(), and @p pok_preemption_local_enable() at
 *   the end, and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01,
 *     HLRQ_THREAD_JET_MSECTION_ENTER_HELPER_03}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_02}: If @p owner of the
 *   section is neither @p{JET_THREAD_ID_NONE} nor the index of
 *   @p thread_current of the partition, @p jet_msection_enter_helper() shall
 *   set @p msection_entering of the current thread to the section and call
 *   @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_03}: If @p owner of the
 *   section is @p{JET_THREAD_ID_NONE} or the index of the current thread,
 *   @p jet_msection_enter_helper() shall leave @p msection_entering of the
 *   thread as it is and not call @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_ENTER_HELPER_03}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_04}: If
 *   @p jet_user_to_kernel_typed() returns NULL for @p section,
 *   @p jet_msection_enter_helper() shall call @p pok_thread_emit_os_error()
 *   once with the current thread and return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_ENTER_HELPER_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01}
 * 2. Set @p thread_current to @p{part->thread_current}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01}
 * 3. Set @p msection_entering to @p{jet_user_to_kernel_typed(section)}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_04}
 * 4. If @p msection_entering is NULL:
 *    @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_04}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *    2. Return @p{EFAULT}.
 * 5. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01}
 * 6. If @p{msection_entering->owner} is not equal to @p{JET_THREAD_ID_NONE} and
 *    @p{msection_entering->owner} is not equal to
 *    @p{(thread_current - part->threads)}:
 *    @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_02},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_03}
 *    1. Set @p{thread_current->msection_entering} to @p msection_entering.
 *       @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_02}
 *    2. Call @p pok_sched_local_invalidate().
 *       @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_02}
 * 7. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01}
 * 8. Return @p{EOK}. @llrref{LLRQ_THREAD_JET_MSECTION_ENTER_HELPER_01}
 *
 * @calls
 * - jet_user_to_kernel()
 * - pok_thread_emit_os_error()
 * - pok_preemption_local_disable()
 * - pok_sched_local_invalidate()
 * - pok_preemption_local_enable()
 */
int32_t jet_msection_enter_helper(msection_t* JET_USER section)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* thread_current = part->thread_current;

    msection_t* JET_KUSER msection_entering =
        jet_user_to_kernel_typed(section);

    if(msection_entering == NULL)
    {
        pok_thread_emit_os_error(thread_current);
        return EFAULT;
    }

    pok_preemption_local_disable();

    if((msection_entering->owner != JET_THREAD_ID_NONE)
        && (msection_entering->owner != (thread_current - part->threads)))
    {
        // Set thread as entering into the section ...
        thread_current->msection_entering = msection_entering;
        // And let scheduler to do all the work.
        pok_sched_local_invalidate();
    }

    pok_preemption_local_enable();

    return EOK;
}

/**
 * @funcname wait_in_msection
 *
 * @description
 * Makes the current thread, owner of an msection, release it and wait until it
 * is notified, or until a time; it then enters the msection again. The common
 * part of jet_msection_wait() and jet_msection_wait_until().
 *
 * @params
 * @table
 * @row{section, msection_t * JET_USER, [in,out] Partition address of the
 *   msection.}
 * @row{until, pok_time_t, [in] The time at which the wait ends, or an infinite
 *   one.}
 * @row{is_calendar_time, pok_bool_t, [in] Whether this is a calendar time, not
 *   a system time.}
 * @row{socket_wait, const jet_socket_wait_t *, [in] The message or the room in
 *   a port of the sockets that ends the wait, too, or NULL.}
 * @endtable
 *
 * @return The wait result (EOK when notified or when a message is there,
 *         ETIMEDOUT,
 *         ECANCELED if the thread is being stopped); EFAULT
 *         for a bad address; EINVAL if the thread isn't the owner of
 *         the section only; EDEADLK if the thread may not wait.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{calendar_limit, pok_time_t, The calendar time at which the wait ends, or
 *   an infinite one}
 * @row{msection_entering, msection_t *, Kernel address of the msection}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{system_limit, pok_time_t, The system time at which the wait ends, or an
 *   infinite one}
 * @row{thread_current, pok_thread_t *, The current thread}
 * @row{tshd_current, jet_thread_shared_data_t *, The current thread's shared
 *   data}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_01}: If the section is valid, the
 *   partition is not locked, the current process is not the error handler, no
 *   process is stopping it, and the system time @p until is infinite or to
 *   come, @p wait_in_msection() shall make the process release the section and
 *   wait, up to this time, until another process wakes it or there is what it
 *   waits for.
 *   @traced_from{SRQ_JET_SYNC_002, SRQ_JET_SYNC_008}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_05,
 *     LLRQ_THREAD_WAIT_IN_MSECTION_06, LLRQ_THREAD_WAIT_IN_MSECTION_07,
 *     LLRQ_THREAD_WAIT_IN_MSECTION_08, LLRQ_THREAD_WAIT_IN_MSECTION_12,
 *     LLRQ_THREAD_WAIT_IN_MSECTION_14}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_02}: @p wait_in_msection() shall make
 *   the process enter the section again when it wakes up.
 *   @traced_from{SRQ_JET_SYNC_007}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_03}: If the section is valid, and the
 *   partition is locked or the current process is the error handler,
 *   @p wait_in_msection() shall return @p{EDEADLK} without waiting.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_03}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_04}: If the partition may not access
 *   the section at @p section, @p wait_in_msection() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_01}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_05}: If the section is accessible, and
 *   the current process does not own it or has entered another one,
 *   @p wait_in_msection() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_02}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_06}: If the waiting process is woken by
 *   a notification, @p wait_in_msection() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_SYNC_002, SRQ_JET_SYNC_008}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_07}: If the system time @p until comes
 *   before a notification, @p wait_in_msection() shall return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_JET_SYNC_002, SRQ_JET_SYNC_008}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_08}: If a stop of the waiting process
 *   cancels the wait, @p wait_in_msection() shall return @p{ECANCELED}.
 *   @traced_from{SRQ_JET_SYNC_005}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_09}: If the section is valid, the
 *   partition is not locked, the current process is not the error handler and
 *   another process is stopping it, @p wait_in_msection() shall return
 *   @p{ECANCELED} without waiting.
 *   @traced_from{SRQ_JET_SYNC_005}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_04}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_10}: If the section is valid, the
 *   partition is not locked, the current process is not the error handler, no
 *   process is stopping it, there is not what @p socket_wait is for, and the
 *   system time @p until has come already, @p wait_in_msection() shall return
 *   @p{ETIMEDOUT} without releasing the section.
 *   @traced_from{SRQ_JET_SYNC_008}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_09}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_11}: If @p is_calendar_time is true,
 *   @p wait_in_msection() shall take the time @p until as a calendar time: the
 *   system time of the other requirements is then the one at which the calendar
 *   time reaches it, also if a partition sets the calendar time during the
 *   wait.
 *   @traced_from{SRQ_JET_SYNC_008, SRQ_JET_TIME_016}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_10,
 *     LLRQ_THREAD_WAIT_IN_MSECTION_11}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_12}: If the section is valid, the
 *   process may wait, and the message or the room that @p socket_wait is for is
 *   there, @p wait_in_msection() shall return @p{EOK} without releasing the
 *   section.
 *   @traced_from{SRQ_JET_IPC_030, SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_13}
 * - @hlrid{HLRQ_THREAD_WAIT_IN_MSECTION_13}: If the message or the room that
 *   @p socket_wait is for comes during the wait, @p wait_in_msection() shall
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_030, SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_THREAD_WAIT_IN_MSECTION_05,
 *     LLRQ_THREAD_WAIT_IN_MSECTION_14}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_01}: If @p jet_user_to_kernel_typed()
 *   returns NULL for @p section, @p wait_in_msection() shall call
 *   @p pok_thread_emit_os_error() once with the current thread and return
 *   @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_04}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_02}: If the section is accessible, and
 *   its @p owner is not the index of the current thread or @p msection_count of
 *   the shared data of the thread is not 1, @p wait_in_msection() shall call
 *   @p pok_thread_emit_os_error() once with the current thread and return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_05}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_03}: If these checks pass, and
 *   @p lock_level of the partition is not 0 or (with
 *   @p{POK_NEEDS_ERROR_HANDLING}) @p thread_error is the current thread,
 *   @p wait_in_msection() shall return @p{EDEADLK}.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_03}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_04}: If these checks pass and
 *   @p first_donator of the current thread is not NULL, @p wait_in_msection()
 *   shall set its @p wait_result to @p{ECANCELED} and return it, without
 *   waiting.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_09}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_09}: If these checks pass,
 *   @p first_donator of the current thread is NULL, @p socket_wait is NULL or
 *   @p jet_socket_subscribe() returns false for it, the system time at which
 *   the wait ends is not infinite, and it is not greater than the result of
 *   @p jet_system_time(), @p wait_in_msection() shall set @p wait_result of the
 *   thread to @p{ETIMEDOUT} and return it, without changing the section.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_10}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_10}: If these checks pass,
 *   @p is_calendar_time is true and @p until is not infinite,
 *   @p wait_in_msection() shall use the result of @p jet_calendar_to_system()
 *   for @p until as the system time at which the wait ends, and call this
 *   function after @p pok_preemption_local_disable() and before it reads
 *   @p first_donator.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_11}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_11}: If the thread waits and the system
 *   time at which the wait ends is not infinite, @p wait_in_msection() shall
 *   set @p calendar_limit of the thread, after @p thread_wait_timed(), to
 *   @p until if @p is_calendar_time is true, and to @p{POK_TIME_INFINITY} if it
 *   is false.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_11}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_12}: If these checks pass, and
 *   @p is_calendar_time is false or @p until is infinite, @p wait_in_msection()
 *   shall use @p until as the system time at which the wait ends.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_01}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_13}: If these checks pass,
 *   @p first_donator of the current thread is NULL, @p socket_wait is not NULL
 *   and @p jet_socket_subscribe() returns true for it, @p wait_in_msection()
 *   shall set @p wait_result of the thread to @p{EOK} and return it, without
 *   changing the section.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_12}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_14}: If the thread waits and
 *   @p socket_wait is not NULL, @p wait_in_msection() shall set @p socket_ports
 *   of the thread to @p ports of @p socket_wait and its @p is_room_wanted to
 *   whether @p full of @p socket_wait is not NULL, before it calls
 *   @p thread_wait() or @p{thread_wait_timed()}.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_01,
 *     HLRQ_THREAD_WAIT_IN_MSECTION_13}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_05}: If these checks pass,
 *   @p first_donator of the current thread is NULL, @p socket_wait is NULL or
 *   @p jet_socket_subscribe() returns false for it, and the system time at
 *   which the wait ends is infinite or greater than the result of
 *   @p jet_system_time(), @p wait_in_msection() shall set @p msection_entering
 *   of the thread to the section (the result of @p jet_user_to_kernel_typed()
 *   for @p section) and the @p owner of the section to @p{JET_THREAD_ID_NONE},
 *   let the thread wait, then call @p pok_sched_local_invalidate(), and return
 *   @p wait_result of the thread.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_01,
 *     HLRQ_THREAD_WAIT_IN_MSECTION_02, HLRQ_THREAD_WAIT_IN_MSECTION_06,
 *     HLRQ_THREAD_WAIT_IN_MSECTION_07, HLRQ_THREAD_WAIT_IN_MSECTION_08,
 *     HLRQ_THREAD_WAIT_IN_MSECTION_13}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_06}: If the thread waits and the system
 *   time at which the wait ends is infinite, @p wait_in_msection() shall call
 *   @p thread_wait() once with the thread.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_01}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_07}: If the thread waits and the system
 *   time at which the wait ends is not infinite, @p wait_in_msection() shall
 *   call @p thread_wait_timed() once with the thread and this time.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_01}
 * - @llrid{LLRQ_THREAD_WAIT_IN_MSECTION_08}: If these checks pass,
 *   @p wait_in_msection() shall call @p pok_preemption_local_disable() before
 *   it reads @p first_donator and @p pok_preemption_local_enable() before it
 *   returns.
 *   @traced_from{HLRQ_THREAD_WAIT_IN_MSECTION_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_03},
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_04},
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 * 2. Set @p thread_current to @p{part->thread_current}.
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_03},
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_04},
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 * 3. Set @p msection_entering to @p{jet_user_to_kernel_typed(section)}.
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_01},
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 * 4. If @p msection_entering is NULL: @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_01}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *    2. Return @p{EFAULT}.
 * 5. Set @p tshd_current to
 *    @p{part->kshd->tshd + (thread_current - part->threads)}.
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_02}
 * 6. If @p{msection_entering->owner} is not equal to
 *    @p{(thread_current - part->threads)} or @p{tshd_current->msection_count}
 *    is not equal to @p{1U}: @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_02}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *    2. Return @p{EINVAL}.
 * 7. If @p{(part->lock_level != 0U) #ifdef POK_NEEDS_ERROR_HANDLING ||}
 *    @p{(part->thread_error == thread_current)} is true:
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_03}
 *    1. Return @p{EDEADLK}.
 * 8. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_08}
 * 9. Set @p calendar_limit to @p{POK_TIME_INFINITY}.
 *    @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_11}
 * 10. Set @p system_limit to @p until. @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_12}
 * 11. If @p is_calendar_time is true and @p{pok_time_is_infinity(until)} is
 *     false: @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_10},
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_11}
 *     1. Set @p calendar_limit to @p until.
 *        @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_11}
 *     2. Set @p system_limit to @p{jet_calendar_to_system(until)}.
 *        @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_10}
 * 12. If @p{thread_current->relations_stop.first_donator} is not NULL:
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_04}
 *     1. Set @p{thread_current->wait_result} to @p{ECANCELED}.
 * 13. Otherwise, if @p socket_wait is not NULL and
 *     @p{jet_socket_subscribe(socket_wait)} is true:
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_13}
 *     1. Set @p{thread_current->wait_result} to @p{EOK}.
 * 14. Otherwise, if @p{pok_time_is_infinity(system_limit)} is false and
 *     @p system_limit is less than or equal to @p{jet_system_time()}:
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_09}
 *     1. Set @p{thread_current->wait_result} to @p{ETIMEDOUT}.
 * 15. Otherwise: @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_05},
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_06},
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_07},
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_14}
 *     1. Set @p{thread_current->msection_entering} to @p msection_entering.
 *        @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 *     2. If @p socket_wait is not NULL:
 *        @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_14}
 *        1. Set @p{thread_current->socket_ports} to @p{socket_wait->ports}.
 *        2. Set @p{thread_current->is_room_wanted} to whether
 *           @p{socket_wait->full} is not NULL.
 *     3. Set @p{msection_entering->owner} to @p{JET_THREAD_ID_NONE}.
 *        @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 *     4. If @p{pok_time_is_infinity(system_limit)} is true:
 *        @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_06}
 *        1. Call @p thread_wait() with the argument @p thread_current.
 *     5. Otherwise: @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_07}
 *        1. Call @p thread_wait_timed() with the arguments @p thread_current
 *           and @p system_limit.
 *        2. Set @p{thread_current->calendar_limit} to @p calendar_limit.
 *           @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_11}
 *     6. Call @p pok_sched_local_invalidate().
 *        @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_05}
 * 16. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_08}
 * 17. Return @p{thread_current->wait_result}.
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_04},
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_05},
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_09},
 *     @llrref{LLRQ_THREAD_WAIT_IN_MSECTION_13}
 *
 * @calls
 * - jet_user_to_kernel()
 * - pok_thread_emit_os_error()
 * - pok_preemption_local_disable()
 * - jet_calendar_to_system()
 * - jet_socket_subscribe()
 * - ja_system_time()
 * - thread_wait()
 * - thread_wait_timed()
 * - pok_sched_local_invalidate()
 * - pok_preemption_local_enable()
 */
static int32_t wait_in_msection(msection_t* JET_USER section, pok_time_t until,
    pok_bool_t is_calendar_time, const jet_socket_wait_t* socket_wait)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* thread_current = part->thread_current;

    msection_t* JET_KUSER msection_entering =
        jet_user_to_kernel_typed(section);

    // Passing wrong section is OS error, not a user.
    if(msection_entering == NULL)
    {
        pok_thread_emit_os_error(thread_current);
        return EFAULT;
    }

    jet_thread_shared_data_t* tshd_current = part->kshd->tshd
        + (thread_current - part->threads);
    // The thread should be a section's owner, which entered no other section.
    if((msection_entering->owner != (thread_current - part->threads))
       || (tshd_current->msection_count != 1U))
    {
        pok_thread_emit_os_error(thread_current);
        return EINVAL;
    }

    // Cannot use thread_is_waiting_allowed for wait on msection.
    // In the INIT_* mode lock level is positive, no need to check it
    // explicitely.
    if((part->lock_level != 0U)
#ifdef POK_NEEDS_ERROR_HANDLING
        || (part->thread_error == thread_current) /* error thread cannot wait */
#endif
    ) {
        return EDEADLK;
    }

    pok_preemption_local_disable();

    /*
     * If a partition sets the calendar time after that, sched_arinc() works out
     * the system time again.
     */
    pok_time_t calendar_limit = POK_TIME_INFINITY;
    pok_time_t system_limit = until;
    if(is_calendar_time && !pok_time_is_infinity(until))
    {
        calendar_limit = until;
        system_limit = jet_calendar_to_system(until);
    }

    if(thread_current->relations_stop.first_donator != NULL)
    {
        thread_current->wait_result = ECANCELED;
    }
    else if((socket_wait != NULL) && jet_socket_subscribe(socket_wait))
    {
        // A message or room is there: the thread keeps the section.
        thread_current->wait_result = EOK;
    }
    else if(!pok_time_is_infinity(system_limit)
        && (system_limit <= jet_system_time()))
    {
        // There is nothing to wait for: the thread keeps the section.
        thread_current->wait_result = ETIMEDOUT;
    }
    else
    {
        thread_current->msection_entering = msection_entering;
        if(socket_wait != NULL)
        {
            thread_current->socket_ports = socket_wait->ports;
            thread_current->is_room_wanted = (socket_wait->full != NULL);
        }
        // Release section...
        msection_entering->owner = JET_THREAD_ID_NONE;
        // ... And wait.
        if(pok_time_is_infinity(system_limit)) {
            thread_wait(thread_current);
        } else {
            thread_wait_timed(thread_current, system_limit);
            thread_current->calendar_limit = calendar_limit;
        }

        /*
         * It is possible, that current thread wasn't the highest-priority
         * thread. Because of that, the wait may do not cause scheduling
         * invalidation.
         *
         * From the other side, waiting on msection and leaving msection
         * are the only possible state-modifications for non-highest-priority
         * thread. Normal msection leaving is followed by jet_resched(),
         * which invalidates scheduling.
         *
         * So, explicitely invalidate scheduling here.
         */
        pok_sched_local_invalidate();
        // After the releasing we will be in common 'msection_entering' state.
    }

    pok_preemption_local_enable();

    return thread_current->wait_result;
}

/**
 * @funcname jet_msection_wait
 *
 * @description
 * Makes the current thread, owner of an msection, release it and wait (with a
 * timeout) until it is notified; it then enters the msection again.
 *
 * @params
 * @table
 * @row{section, msection_t * JET_USER, [in,out] Partition address of the
 *   msection.}
 * @row{timeout, const pok_time_t * JET_USER, [in] Partition address of the
 *   timeout.}
 * @endtable
 *
 * @return The wait result (EOK when notified, ETIMEDOUT,
 *         ECANCELED if the thread is being stopped); EFAULT
 *         for a bad address; EINVAL if the thread isn't the owner of
 *         the section only; EDEADLK if the thread may not wait.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{kernel_timeout, const pok_time_t *, Kernel address of the timeout}
 * @row{until, pok_time_t, The system time at which the wait ends, or an
 *   infinite one}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_01}: If the arguments are valid, the
 *   partition is not locked, the current process is not the error handler and
 *   no process is stopping it, @p jet_msection_wait() shall make the process
 *   release the section and wait, up to the time-out, until another process
 *   wakes it.
 *   @traced_from{SRQ_JET_SYNC_002}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_02,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_02}: @p jet_msection_wait() shall make
 *   the process enter the section again when it wakes up.
 *   @traced_from{SRQ_JET_SYNC_007}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_02,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_03}: If the arguments are valid, and
 *   the partition is locked or the current process is the error handler,
 *   @p jet_msection_wait() shall return @p{EDEADLK} without waiting.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_02,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_04}: If the partition may not read the
 *   time-out at @p timeout, @p jet_msection_wait() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_01}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_05}: If the partition may read the
 *   time-out and may not access the section at @p section,
 *   @p jet_msection_wait() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_02,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_06}: If the time-out and the section
 *   are accessible, and the current process does not own the section or has
 *   entered another one, @p jet_msection_wait() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_02,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_07}: If the waiting process is woken
 *   by a notification, @p jet_msection_wait() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_SYNC_002}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_02,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_08}: If the time-out of the wait ends
 *   before a notification, @p jet_msection_wait() shall return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_JET_SYNC_002}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_09}: If a stop of the waiting process
 *   cancels the wait, @p jet_msection_wait() shall return @p{ECANCELED}.
 *   @traced_from{SRQ_JET_SYNC_005}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_02,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_10}: If the arguments are valid, the
 *   partition is not locked, the current process is not the error handler and
 *   another process is stopping it, @p jet_msection_wait() shall return
 *   @p{ECANCELED} without waiting.
 *   @traced_from{SRQ_JET_SYNC_005}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_02,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WAIT_01}: If
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p timeout,
 *   @p jet_msection_wait() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WAIT_04}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WAIT_02}: If the value at @p timeout is
 *   infinite, @p jet_msection_wait() shall call @p wait_in_msection() once with
 *   @p{section}, this value, @p{FALSE} and NULL, and return its result.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WAIT_01,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_02, HLRQ_THREAD_JET_MSECTION_WAIT_03,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_05, HLRQ_THREAD_JET_MSECTION_WAIT_06,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_07, HLRQ_THREAD_JET_MSECTION_WAIT_09,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_10}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WAIT_03}: If the value at @p timeout is not
 *   infinite, @p jet_msection_wait() shall call @p wait_in_msection() once with
 *   @p{section}, the sum that @p pok_time_add() gives for the result of
 *   @p jet_system_time() and this value, @p{FALSE} and NULL, and return its
 *   result.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WAIT_01,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_02, HLRQ_THREAD_JET_MSECTION_WAIT_03,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_05, HLRQ_THREAD_JET_MSECTION_WAIT_06,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_07, HLRQ_THREAD_JET_MSECTION_WAIT_08,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_09, HLRQ_THREAD_JET_MSECTION_WAIT_10}
 *
 * @design
 * 1. Set @p kernel_timeout to @p{jet_user_to_kernel_typed_ro(timeout)}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_01}
 * 2. If @p kernel_timeout is NULL: @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_01}
 *    1. Return @p{EFAULT}.
 * 3. Set @p until to the value at @p kernel_timeout.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_02}
 * 4. If @p{pok_time_is_infinity(until)} is false:
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_03}
 *    1. Set @p until to @p{pok_time_add(jet_system_time(), until)}.
 * 5. Call @p wait_in_msection() with the arguments @p section, @p until,
 *    @p{FALSE} and @p NULL, and return its result.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_02},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_03}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - ja_system_time()
 * - wait_in_msection()
 */
int32_t jet_msection_wait(msection_t* JET_USER section,
    const pok_time_t* JET_USER timeout)
{
    const pok_time_t* JET_KUSER kernel_timeout =
        jet_user_to_kernel_typed_ro(timeout);
    pok_time_t until;

    if(kernel_timeout == NULL) {
        return EFAULT;
    }

    until = *kernel_timeout;
    if(!pok_time_is_infinity(until)) {
        until = pok_time_add(jet_system_time(), until);
    }

    return wait_in_msection(section, until, FALSE, NULL);
}

/**
 * @funcname jet_msection_wait_until
 *
 * @description
 * Makes the current thread, owner of an msection, release it and wait until it
 * is notified or a clock reaches a time; it then enters the msection again. The
 * functions of POSIX with a time limit are built on it: such a limit is a time
 * of a clock. If the caller made a time-out of it, the wait would be too long
 * by a major frame whenever the window of the partition ended between the
 * reading of the clock and the call. A wait until a time of CLOCK_REALTIME also
 * ends at this time if a partition sets the clock meanwhile.
 *
 * @params
 * @table
 * @row{section, msection_t * JET_USER, [in,out] Partition address of the
 *   msection.}
 * @row{clk_id, clockid_t, [in] The clock: CLOCK_REALTIME or CLOCK_MONOTONIC.}
 * @row{limit, const pok_time_t * JET_USER, [in] Partition address of the time
 *   of this clock, in nanoseconds, or of an infinite one.}
 * @endtable
 *
 * @return The wait result (EOK when notified, ETIMEDOUT,
 *         ECANCELED if the thread is being stopped); EFAULT
 *         for a bad address; EINVAL if the thread isn't the owner of
 *         the section only, or for another clock; EDEADLK if the thread
 *         may not wait.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{kernel_time, const pok_time_t *, Kernel address of the time}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_01}: If the arguments are valid,
 *   @p clk_id is @p{CLOCK_MONOTONIC}, the partition is not locked, the current
 *   process is not the error handler, no process is stopping it, and the time
 *   at @p limit is infinite or to come, @p jet_msection_wait_until() shall make
 *   the process release the section and wait, until the system time is this
 *   time at the latest, until another process wakes it.
 *   @traced_from{SRQ_JET_SYNC_008}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_02}: If @p clk_id is
 *   @p{CLOCK_REALTIME} instead, @p jet_msection_wait_until() shall let the
 *   process wait until the calendar time is this time at the latest.
 *   @traced_from{SRQ_JET_SYNC_008}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03}: If the partition may not
 *   read the time at @p limit, @p jet_msection_wait_until() shall return
 *   @p{EFAULT} without waiting.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_01}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}: If the partition may read
 *   the time at @p limit, and @p clk_id is neither @p{CLOCK_REALTIME} nor
 *   @p{CLOCK_MONOTONIC}, @p jet_msection_wait_until() shall return @p{EINVAL}
 *   without waiting.
 *   @traced_from{SRQ_JET_TIME_007}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_02}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_05}:
 *   @p jet_msection_wait_until() shall make the process enter the section again
 *   when it wakes up.
 *   @traced_from{SRQ_JET_SYNC_007}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_06}: If the arguments are valid,
 *   and the partition is locked or the current process is the error handler,
 *   @p jet_msection_wait_until() shall return @p{EDEADLK} without waiting.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_07}: If the time and the clock
 *   are valid, and the partition may not access the section at @p section,
 *   @p jet_msection_wait_until() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_08}: If the time and the clock
 *   are valid, the section is accessible, and the current process does not own
 *   the section or has entered another one, @p jet_msection_wait_until() shall
 *   report the error @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process
 *   and return @p{EINVAL}.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_09}: If the waiting process is
 *   woken by a notification, @p jet_msection_wait_until() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_SYNC_008}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_10}: If the clock, also one that
 *   a partition sets meanwhile, reaches the time at @p limit before a
 *   notification, @p jet_msection_wait_until() shall return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_JET_SYNC_008, SRQ_JET_TIME_016}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_11}: If the arguments are valid,
 *   the process may wait, and the clock has reached the time at @p limit
 *   already, @p jet_msection_wait_until() shall return @p{ETIMEDOUT} without
 *   releasing the section.
 *   @traced_from{SRQ_JET_SYNC_008}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_12}: If a stop of the waiting
 *   process cancels the wait, @p jet_msection_wait_until() shall return
 *   @p{ECANCELED}.
 *   @traced_from{SRQ_JET_SYNC_005}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_13}: If the arguments are valid,
 *   the partition is not locked, the current process is not the error handler
 *   and another process is stopping it, @p jet_msection_wait_until() shall
 *   return @p{ECANCELED} without waiting.
 *   @traced_from{SRQ_JET_SYNC_005}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03,
 *     LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_01}: If
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p limit,
 *   @p jet_msection_wait_until() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_02}: If @p limit is readable,
 *   and @p clk_id is neither @p{CLOCK_REALTIME} nor @p{CLOCK_MONOTONIC},
 *   @p jet_msection_wait_until() shall return @p{EINVAL} without calling
 *   @p wait_in_msection().
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03}: If @p clk_id is
 *   @p{CLOCK_MONOTONIC}, @p jet_msection_wait_until() shall call
 *   @p wait_in_msection() once with @p{section}, the value at @p{limit},
 *   @p{FALSE} and NULL, and return its result.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_01,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_02,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_05,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_06,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_07,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_08,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_09,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_10,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_11,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_12,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_13}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}: If @p clk_id is
 *   @p{CLOCK_REALTIME}, @p jet_msection_wait_until() shall call
 *   @p wait_in_msection() once with @p{section}, the value at @p{limit},
 *   @p{TRUE} and NULL, and return its result.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_02,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_05,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_06,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_07,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_08,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_09,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_10,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_11,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_12,
 *     HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_13}
 *
 * @design
 * 1. Set @p kernel_time to @p{jet_user_to_kernel_typed_ro(limit)}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_01}
 * 2. If @p kernel_time is NULL: @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_01}
 *    1. Return @p{EFAULT}.
 * 3. If @p clk_id is not equal to @p{CLOCK_REALTIME} and not equal to
 *    @p{CLOCK_MONOTONIC}: @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_02}
 *    1. Return @p{EINVAL}.
 * 4. Call @p wait_in_msection() with the arguments @p section,
 *    @p{*kernel_time}, whether @p clk_id is equal to @p{CLOCK_REALTIME}, and
 *    @p NULL, and return its result.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_03},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_04}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - wait_in_msection()
 */
int32_t jet_msection_wait_until(msection_t* JET_USER section, clockid_t clk_id,
    const pok_time_t* JET_USER limit)
{
    const pok_time_t* JET_KUSER kernel_time =
        jet_user_to_kernel_typed_ro(limit);

    if(kernel_time == NULL) {
        return EFAULT;
    }
    if((clk_id != CLOCK_REALTIME) && (clk_id != CLOCK_MONOTONIC)) {
        return EINVAL;
    }

    // CLOCK_MONOTONIC shows the system time.
    return wait_in_msection(section, *kernel_time, clk_id == CLOCK_REALTIME,
        NULL);
}

/**
 * @funcname jet_socket_wait
 *
 * @description
 * Makes the current thread, owner of an msection, release it and wait until a
 * message is in one of its ports, it is notified, or the system time reaches a
 * limit; it then enters the msection again (a syscall). If a message is there
 * already, it does not wait. Since the same call looks for a message and begins
 * the wait, none can come unnoticed in between. A message wakes all threads
 * that wait for it, and only one of them gets it: the others find nothing and
 * wait again.
 *
 * @params
 * @table
 * @row{section, msection_t * JET_USER, [in,out] Partition address of the
 *   msection.}
 * @row{ports, uint32_t, [in] The open ports: a bit for the id of each one, as
 *   jet_socket_open() has given it.}
 * @row{limit, const pok_time_t * JET_USER, [in] Partition address of the system
 *   time at which the wait ends, or of an infinite one.}
 * @endtable
 *
 * @return The result of wait_in_msection() (EOK if a message is there, or when
 *         notified; ETIMEDOUT; ECANCELED; EFAULT; EINVAL; EDEADLK); EFAULT if
 *         limit is not a partition address; EBADF if ports is 0 or has a port
 *         that is not open.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{kernel_time, const pok_time_t *, Kernel address of the time}
 * @row{wait, const jet_socket_wait_t, What the process waits for}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_SOCKET_WAIT_01}: If a message is in one of the
 *   ports, @p jet_socket_wait() shall return @p{EOK} without releasing the
 *   section.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_THREAD_JET_SOCKET_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_SOCKET_WAIT_02}: If no message is in any of the
 *   ports, @p jet_socket_wait() shall make the process release the section and
 *   wait, and return @p{EOK} when a message comes to one of them or another
 *   process wakes it, with the section entered again.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_THREAD_JET_SOCKET_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_SOCKET_WAIT_03}: If the system time reaches the time
 *   at @p limit before a message comes, @p jet_socket_wait() shall return
 *   @p{ETIMEDOUT}.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_THREAD_JET_SOCKET_WAIT_03}
 * - @hlrid{HLRQ_THREAD_JET_SOCKET_WAIT_04}: If the partition may not read the
 *   time at @p limit, @p jet_socket_wait() shall return @p{EFAULT} without
 *   waiting.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_JET_SOCKET_WAIT_01}
 * - @hlrid{HLRQ_THREAD_JET_SOCKET_WAIT_05}: If @p ports is 0, or has a bit that
 *   is not that of an open port of the partition, @p jet_socket_wait() shall
 *   return @p{EBADF} without waiting.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_THREAD_JET_SOCKET_WAIT_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_SOCKET_WAIT_01}: If @p jet_user_to_kernel_typed_ro()
 *   returns NULL for @p{limit}, @p jet_socket_wait() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_JET_SOCKET_WAIT_04}
 * - @llrid{LLRQ_THREAD_JET_SOCKET_WAIT_02}: If @p limit is readable, and
 *   @p ports is 0 or @p jet_socket_are_open() returns false for it,
 *   @p jet_socket_wait() shall return @p{EBADF} without calling
 *   @p{wait_in_msection()}.
 *   @traced_from{HLRQ_THREAD_JET_SOCKET_WAIT_05}
 * - @llrid{LLRQ_THREAD_JET_SOCKET_WAIT_03}: If @p limit is readable, @p ports
 *   is not 0 and @p jet_socket_are_open() returns true for it,
 *   @p jet_socket_wait() shall call @p wait_in_msection() once with
 *   @p{section}, the value at @p{limit}, @p{FALSE} and a @p{jet_socket_wait_t}
 *   with @p ports and no port in @p{full}, and return its result.
 *   @traced_from{HLRQ_THREAD_JET_SOCKET_WAIT_01,
 *     HLRQ_THREAD_JET_SOCKET_WAIT_02, HLRQ_THREAD_JET_SOCKET_WAIT_03}
 *
 * @design
 * 1. Set @p kernel_time to @p{jet_user_to_kernel_typed_ro(limit)}.
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_01}
 * 2. If @p kernel_time is NULL: @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_01}
 *    1. Return @p{EFAULT}.
 * 3. If @p ports is equal to @p{0U} or @p{jet_socket_are_open(ports)} is false:
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_02}
 *    1. Return @p{EBADF}.
 * 4. Set @p wait to @p{{ .ports = ports, .full = NULL, .size = 0U }}.
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_03}
 * 5. Call @p wait_in_msection() with the arguments @p section,
 *    @p{*kernel_time}, @p{FALSE} and the address of @p{wait}, and return its
 *    result. @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_03}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_socket_are_open()
 * - wait_in_msection()
 */
int32_t jet_socket_wait(msection_t* JET_USER section, uint32_t ports,
    const pok_time_t* JET_USER limit)
{
    const pok_time_t* JET_KUSER kernel_time =
        jet_user_to_kernel_typed_ro(limit);

    if(kernel_time == NULL) {
        return EFAULT;
    }
    if((ports == 0U) || !jet_socket_are_open(ports)) {
        return EBADF;
    }

    const jet_socket_wait_t wait = { .ports = ports, .full = NULL, .size = 0U };

    return wait_in_msection(section, *kernel_time, FALSE, &wait);
}

/**
 * @funcname jet_socket_wait_room
 *
 * @description
 * Makes the current thread, owner of an msection, release it and wait until a
 * message that it wants to send would no longer fail with ENOBUFS, it is
 * notified, or the system time reaches a limit; it then enters the msection
 * again (a syscall). Somebody else may take the room first: the thread sends
 * the message and, if this fails again, waits again. If the port is closed or
 * not allowed, or is a multicast group, it does not wait: jet_socket_send()
 * gives the result.
 *
 * @params
 * @table
 * @row{section, msection_t * JET_USER, [in,out] Partition address of the
 *   msection.}
 * @row{route, const jet_socket_route_t * JET_USER, [in] Partition address of
 *   where the message goes.}
 * @row{size, size_t, [in] How many bytes it has.}
 * @row{limit, const pok_time_t * JET_USER, [in] Partition address of the system
 *   time at which the wait ends, or of an infinite one.}
 * @endtable
 *
 * @return The result of wait_in_msection() (EOK if there may be room, or when
 *         notified; ETIMEDOUT; ECANCELED; EFAULT; EINVAL; EDEADLK); EOK if the
 *         message would not fail because of room; EFAULT if route or limit is
 *         not a partition address.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_route, const jet_socket_route_t *, Kernel address of the route}
 * @row{kernel_time, const pok_time_t *, Kernel address of the time}
 * @row{to, const jet_socket_route_t, A copy of the route}
 * @row{wait, jet_socket_wait_t, What the process waits for}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_SOCKET_WAIT_ROOM_01}: If the message can go into the
 *   port, or would not be refused because of room, @p jet_socket_wait_room()
 *   shall return @p{EOK} without releasing the section.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_02,
 *     LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_03}
 * - @hlrid{HLRQ_THREAD_JET_SOCKET_WAIT_ROOM_02}: If the port is open and has no
 *   room for the message, @p jet_socket_wait_room() shall make the process
 *   release the section and wait, and return @p{EOK} when there may be room,
 *   the port is closed or another process wakes it, with the section entered
 *   again.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_03}
 * - @hlrid{HLRQ_THREAD_JET_SOCKET_WAIT_ROOM_03}: If the system time reaches the
 *   time at @p limit before that, @p jet_socket_wait_room() shall return
 *   @p{ETIMEDOUT}.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_03}
 * - @hlrid{HLRQ_THREAD_JET_SOCKET_WAIT_ROOM_04}: If the partition may not read
 *   what is at @p route or @p{limit}, @p jet_socket_wait_room() shall return
 *   @p{EFAULT} without waiting.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_01}: If
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p route or for
 *   @p{limit}, @p jet_socket_wait_room() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_JET_SOCKET_WAIT_ROOM_04}
 * - @llrid{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_02}: If @p size is greater than
 *   @p{UINT16_MAX}, or @p jet_socket_find_receiver() returns NULL for a copy of
 *   the route, @p jet_socket_wait_room() shall return @p{EOK} without calling
 *   @p{wait_in_msection()}.
 *   @traced_from{HLRQ_THREAD_JET_SOCKET_WAIT_ROOM_01}
 * - @llrid{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_03}: If @p size is not greater than
 *   @p{UINT16_MAX} and @p jet_socket_find_receiver() returns a port for a copy
 *   of the route, @p jet_socket_wait_room() shall call @p wait_in_msection()
 *   once with @p{section}, the value at @p{limit}, @p{FALSE} and a
 *   @p{jet_socket_wait_t} with no @p{ports}, this port in @p full and @p{size},
 *   and return its result.
 *   @traced_from{HLRQ_THREAD_JET_SOCKET_WAIT_ROOM_01,
 *     HLRQ_THREAD_JET_SOCKET_WAIT_ROOM_02, HLRQ_THREAD_JET_SOCKET_WAIT_ROOM_03}
 *
 * @design
 * 1. Set @p k_route to @p{jet_user_to_kernel_typed_ro(route)}.
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_01}
 * 2. Set @p kernel_time to @p{jet_user_to_kernel_typed_ro(limit)}.
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_01}
 * 3. Set @p wait to @p{{ .ports = 0U, .full = NULL, .size = 0U }}.
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_02},
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_03}
 * 4. If @p k_route is NULL or @p kernel_time is NULL:
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_01}
 *    1. Return @p{EFAULT}.
 * 5. If @p size is less than or equal to @p{(size_t) UINT16_MAX}:
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_02},
 *    @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_03}
 *    1. Set @p to to @p{*k_route}.
 *    2. Set @p{wait.full} to @p{jet_socket_find_receiver(&to)}.
 *    3. Set @p{wait.size} to @p{(uint32_t) size}.
 * 6. If @p{wait.full} is NULL: @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_02}
 *    1. Return @p{EOK}.
 * 7. Call @p wait_in_msection() with the arguments @p section,
 *    @p{*kernel_time}, @p{FALSE} and the address of @p{wait}, and return its
 *    result. @llrref{LLRQ_THREAD_JET_SOCKET_WAIT_ROOM_03}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_socket_find_receiver()
 * - wait_in_msection()
 */
int32_t jet_socket_wait_room(msection_t* JET_USER section,
    const jet_socket_route_t* JET_USER route, size_t size,
    const pok_time_t* JET_USER limit)
{
    const jet_socket_route_t* JET_KUSER k_route =
        jet_user_to_kernel_typed_ro(route);
    const pok_time_t* JET_KUSER kernel_time =
        jet_user_to_kernel_typed_ro(limit);
    jet_socket_wait_t wait = { .ports = 0U, .full = NULL, .size = 0U };

    if((k_route == NULL) || (kernel_time == NULL)) {
        return EFAULT;
    }
    if(size <= (size_t) UINT16_MAX)
    {
        // The partition may change the route meanwhile.
        const jet_socket_route_t to = *k_route;

        wait.full = jet_socket_find_receiver(&to);
        wait.size = (uint32_t) size;
    }
    if(wait.full == NULL) {
        // jet_socket_send() doesn't fail because of room.
        return EOK;
    }

    return wait_in_msection(section, *kernel_time, FALSE, &wait);
}

/**
 * @funcname jet_msection_notify
 *
 * @description
 * Wakes up a thread that waits on the msection the current thread owns.
 *
 * @params
 * @table
 * @row{section, msection_t * JET_USER, [in] Partition address of the msection.}
 * @row{thread_id, pok_thread_id_t, [in] The thread to wake up.}
 * @endtable
 *
 * @return EOK, or ESRCH if the thread doesn't wait;
 *         EFAULT for a bad address; EINVAL for a bad
 *         thread or section.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{msection_entering, msection_t *, The msection the thread waits on}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{ret, int32_t, The result}
 * @row{section_kernel, msection_t *, Kernel address of the msection}
 * @row{t, pok_thread_t *, The thread to wake up}
 * @row{thread_current, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_NOTIFY_01}: If the section is accessible,
 *   @p thread_id is a created process that waits on the section and the current
 *   process owns the section, @p jet_msection_notify() shall wake that process
 *   with the result @p{EOK} and return @p{EOK}.
 *   @traced_from{SRQ_JET_SYNC_003}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_NOTIFY_01,
 *     LLRQ_THREAD_JET_MSECTION_NOTIFY_03}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_NOTIFY_02}: If the partition may not access
 *   the section at @p section, @p jet_msection_notify() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_NOTIFY_04}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_NOTIFY_03}: If the section is accessible,
 *   and @p thread_id is not a created process, or the process waits on another
 *   section or the current process does not own the section,
 *   @p jet_msection_notify() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EINVAL} without waking a process.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_NOTIFY_05,
 *     LLRQ_THREAD_JET_MSECTION_NOTIFY_06}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_NOTIFY_04}: If the section is accessible
 *   and @p thread_id is a created process that does not wait,
 *   @p jet_msection_notify() shall return @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYNC_003}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_NOTIFY_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_MSECTION_NOTIFY_01}: If
 *   @p jet_user_to_kernel_typed() returns an address for @p section and
 *   @p thread_id_is_used() returns true for @p thread_id,
 *   @p jet_msection_notify() shall call @p pok_preemption_local_disable(), and
 *   @p pok_preemption_local_enable() before it returns.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_NOTIFY_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_NOTIFY_02}: If these checks pass and
 *   @p state of @p{threads[thread_id]} of the partition is not
 *   @p{POK_STATE_WAITING}, @p jet_msection_notify() shall return
 *   @p{ESRCH}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_NOTIFY_04}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_NOTIFY_03}: If these checks pass, @p state
 *   of @p{threads[thread_id]} is @p{POK_STATE_WAITING}, its
 *   @p msection_entering is the section and @p owner of the section is the
 *   index of the current thread, @p jet_msection_notify() shall call
 *   @p thread_wake_up() with that thread, set its @p wait_result to
 *   @p{EOK} and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_NOTIFY_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_NOTIFY_04}: If
 *   @p jet_user_to_kernel_typed() returns NULL for @p section,
 *   @p jet_msection_notify() shall call @p pok_thread_emit_os_error() once with
 *   the current thread and return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_NOTIFY_02}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_NOTIFY_05}: If the section is accessible
 *   and @p thread_id_is_used() returns false for @p thread_id,
 *   @p jet_msection_notify() shall call @p pok_thread_emit_os_error() once with
 *   the current thread and return @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_NOTIFY_03}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_NOTIFY_06}: If these checks pass, @p state
 *   of @p{threads[thread_id]} is @p{POK_STATE_WAITING}, and its
 *   @p msection_entering is not the section or @p owner of the section is not
 *   the index of the current thread, @p jet_msection_notify() shall call
 *   @p pok_thread_emit_os_error() once with the current thread and return
 *   @p{EINVAL}, without waking the thread.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_NOTIFY_03}
 *
 * @design
 * 1. Set @p ret to @p{ESRCH}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_02}
 * 2. Set @p section_kernel to @p{jet_user_to_kernel_typed(section)}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_04}
 * 3. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_01}
 * 4. Set @p thread_current to @p{part->thread_current}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_01}
 * 5. If @p section_kernel is NULL: @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_04}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *    2. Return @p{EFAULT}.
 * 6. If @p{thread_id_is_used(thread_id)} is false:
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_05}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *       @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_05}
 *    2. Return @p{EINVAL}.
 *       @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_05}
 * 7. Set @p t to the address of @p{part->threads[thread_id]}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_01}
 * 8. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_01}
 * 9. If @p{t->state} is not equal to @p{POK_STATE_WAITING}:
 *    @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_02}
 *    1. Go to the label @p out.
 * 10. Set @p msection_entering to @p{t->msection_entering}.
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_03},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_06}
 * 11. If @p section_kernel is not equal to @p msection_entering or
 *     @p{section_kernel->owner} is not equal to
 *     @p{(thread_current - part->threads)}:
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_03},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_06}
 *     1. Call @p pok_thread_emit_os_error() with the argument
 *        @p thread_current. @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_06}
 *     2. Set @p ret to @p{EINVAL}.
 *        @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_06}
 *     3. Go to the label @p out. @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_06}
 * 12. Call @p thread_wake_up() with the argument @p t.
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_03}
 * 13. Set @p{t->wait_result} to @p{EOK}.
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_03}
 * 14. Set @p ret to @p{EOK}.
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_03}
 * 15. Label @p{out}: @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_02},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_03},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_06}
 * 16. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_01}
 * 17. Return @p ret. @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_02},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_03},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_NOTIFY_06}
 *
 * @calls
 * - jet_user_to_kernel()
 * - pok_thread_emit_os_error()
 * - thread_id_is_used()
 * - pok_preemption_local_disable()
 * - thread_wake_up()
 * - pok_preemption_local_enable()
 */
int32_t jet_msection_notify(msection_t* JET_USER section,
    pok_thread_id_t thread_id)
{
    int32_t ret = ESRCH;

    msection_t* JET_KUSER section_kernel =
        jet_user_to_kernel_typed(section);

    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* thread_current = part->thread_current;

    if(section_kernel == NULL)
    {
        pok_thread_emit_os_error(thread_current);
        return EFAULT;
    }

    if(!thread_id_is_used(thread_id))
    {
        pok_thread_emit_os_error(thread_current);
        return EINVAL;
    }

    pok_thread_t* t = &part->threads[thread_id];

    pok_preemption_local_disable();

    if(t->state != POK_STATE_WAITING) {
        goto out;
    }

    msection_t* JET_KUSER msection_entering = t->msection_entering;

    /*
     * Currently we require that msection should corresponds to
     * both current and awoken thread.
     */
    if((section_kernel != msection_entering)
       || (section_kernel->owner != (thread_current - part->threads)))
    {
        pok_thread_emit_os_error(thread_current);
        ret = EINVAL;
        goto out;
    }

    thread_wake_up(t);

    t->wait_result = EOK;
    ret = EOK;

out:
    pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname msection_wq_del
 *
 * @description
 * Removes a thread from an msection wait queue (a list of thread IDs in shared
 * memory).
 *
 * @params
 * @table
 * @row{wq, msection_wq_t *, [out] The wait queue.}
 * @row{tshd_t, jet_thread_shared_data_t *, [in,out] The thread's shared data.}
 * @endtable
 *
 * @return TRUE if the thread is removed; FALSE if the ID of a thread next to it
 *         in the queue isn't that of a created thread.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{next_id, pok_thread_id_t, The next thread in the queue}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{pnext, pok_thread_id_t *, The link that points back to the thread}
 * @row{pprev, pok_thread_id_t *, The link that points to the thread}
 * @row{prev_id, pok_thread_id_t, The previous thread in the queue}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_MSECTION_WQ_DEL_01}: If the processes next to the
 *   process in the wait queue of a critical section kept in the memory of the
 *   partition are created processes, or there are none, @p msection_wq_del()
 *   shall remove the process from the queue and return true.
 *   @traced_from{SRQ_JET_SYNC_003}
 *   @traces_to{LLRQ_THREAD_MSECTION_WQ_DEL_02, LLRQ_THREAD_MSECTION_WQ_DEL_03,
 *     LLRQ_THREAD_MSECTION_WQ_DEL_04, LLRQ_THREAD_MSECTION_WQ_DEL_05,
 *     LLRQ_THREAD_MSECTION_WQ_DEL_06}
 * - @hlrid{HLRQ_THREAD_MSECTION_WQ_DEL_02}: If a process next to the process in
 *   the wait queue is not a created process, @p msection_wq_del() shall leave
 *   the queue as it is and return false.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_THREAD_MSECTION_WQ_DEL_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_MSECTION_WQ_DEL_01}: If @p wq_next of @p tshd_t is not
 *   @p{JET_THREAD_ID_NONE} and @p thread_id_is_used() returns false for it, or
 *   @p wq_prev of @p tshd_t is not @p{JET_THREAD_ID_NONE} and
 *   @p thread_id_is_used() returns false for it, @p msection_wq_del() shall
 *   return false and leave @p wq and the shared data of the threads as they
 *   are.
 *   @traced_from{HLRQ_THREAD_MSECTION_WQ_DEL_02}
 * - @llrid{LLRQ_THREAD_MSECTION_WQ_DEL_02}: If these checks pass and @p wq_next
 *   of @p tshd_t is @p{JET_THREAD_ID_NONE}, @p msection_wq_del() shall set
 *   @p last of @p wq to @p wq_prev of @p tshd_t.
 *   @traced_from{HLRQ_THREAD_MSECTION_WQ_DEL_01}
 * - @llrid{LLRQ_THREAD_MSECTION_WQ_DEL_03}: If these checks pass and @p wq_next
 *   of @p tshd_t is not @p{JET_THREAD_ID_NONE}, @p msection_wq_del() shall set
 *   @p wq_prev of the shared data of that thread to @p wq_prev of @p tshd_t.
 *   @traced_from{HLRQ_THREAD_MSECTION_WQ_DEL_01}
 * - @llrid{LLRQ_THREAD_MSECTION_WQ_DEL_04}: If these checks pass and @p wq_prev
 *   of @p tshd_t is @p{JET_THREAD_ID_NONE}, @p msection_wq_del() shall set
 *   @p first of @p wq to @p wq_next of @p tshd_t.
 *   @traced_from{HLRQ_THREAD_MSECTION_WQ_DEL_01}
 * - @llrid{LLRQ_THREAD_MSECTION_WQ_DEL_05}: If these checks pass and @p wq_prev
 *   of @p tshd_t is not @p{JET_THREAD_ID_NONE}, @p msection_wq_del() shall set
 *   @p wq_next of the shared data of that thread to @p wq_next of @p tshd_t.
 *   @traced_from{HLRQ_THREAD_MSECTION_WQ_DEL_01}
 * - @llrid{LLRQ_THREAD_MSECTION_WQ_DEL_06}: If these checks pass,
 *   @p msection_wq_del() shall then set @p wq_prev and @p wq_next of @p tshd_t
 *   to @p{JET_THREAD_ID_NONE} and return true.
 *   @traced_from{HLRQ_THREAD_MSECTION_WQ_DEL_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_03},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_05}
 * 2. Set @p next_id to @p{tshd_t->wq_next}.
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_01},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_02},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_03},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_04},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_05}
 * 3. Set @p prev_id to @p{tshd_t->wq_prev}.
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_01},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_02},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_03},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_04},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_05}
 * 4. If @p next_id is not equal to @p{JET_THREAD_ID_NONE} and
 *    @p{thread_id_is_used(next_id)} is false, or @p prev_id is not equal to
 *    @p{JET_THREAD_ID_NONE} and @p{thread_id_is_used(prev_id)} is false:
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_01}
 *    1. Return @p{FALSE}.
 * 5. If @p next_id is equal to @p{JET_THREAD_ID_NONE}:
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_02}
 *    1. Set @p pnext to the address of @p{wq->last}.
 * 6. Otherwise: @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_03}
 *    1. Set @p pnext to the address of @p{part->kshd->tshd[next_id].wq_prev}.
 * 7. If @p prev_id is equal to @p{JET_THREAD_ID_NONE}:
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_04}
 *    1. Set @p pprev to the address of @p{wq->first}.
 * 8. Otherwise: @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_05}
 *    1. Set @p pprev to the address of @p{part->kshd->tshd[prev_id].wq_next}.
 * 9. Set @p{*pnext} to @p prev_id. @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_02},
 *    @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_03}
 * 10. Set @p{*pprev} to @p next_id. @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_04},
 *     @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_05}
 * 11. Set @p{tshd_t->wq_prev} to @p{JET_THREAD_ID_NONE}.
 *     @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_06}
 * 12. Set @p{tshd_t->wq_next} to @p{JET_THREAD_ID_NONE}.
 *     @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_06}
 * 13. Return @p{TRUE}. @llrref{LLRQ_THREAD_MSECTION_WQ_DEL_06}
 *
 * @calls
 * - thread_id_is_used()
 */
static pok_bool_t msection_wq_del(msection_wq_t* wq,
    jet_thread_shared_data_t* tshd_t)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    pok_thread_id_t next_id = tshd_t->wq_next;
    pok_thread_id_t prev_id = tshd_t->wq_prev;

    pok_thread_id_t *pnext;
    pok_thread_id_t *pprev;

    // The queue is in shared memory, written by the user.
    if(((next_id != JET_THREAD_ID_NONE) && !thread_id_is_used(next_id))
       || ((prev_id != JET_THREAD_ID_NONE) && !thread_id_is_used(prev_id)))
    {
        return FALSE;
    }

    if(next_id == JET_THREAD_ID_NONE)
    {
        pnext = &wq->last;
    }
    else
    {
        pnext = &part->kshd->tshd[next_id].wq_prev;
    }

    if(prev_id == JET_THREAD_ID_NONE)
    {
        pprev = &wq->first;
    }
    else
    {
        pprev = &part->kshd->tshd[prev_id].wq_next;
    }

    *pnext = prev_id;
    *pprev = next_id;

    tshd_t->wq_prev = JET_THREAD_ID_NONE;
    tshd_t->wq_next = JET_THREAD_ID_NONE;

    return TRUE;
}

/**
 * @funcname jet_msection_wq_notify
 *
 * @description
 * Wakes up the waiting threads of an msection wait queue (the first one, or
 * all); threads in the queue that don't wait are removed from it. Only the
 * owner of the msection may call it. The partition writes the links of the
 * queue: the walk looks at no more threads than the partition has created, so
 * that it ends for any links.
 *
 * @params
 * @table
 * @row{section, msection_t * JET_USER, [in] Partition address of the msection.}
 * @row{wq, msection_wq_t * JET_USER, [in,out] Partition address of the wait
 *   queue.}
 * @row{is_all, pok_bool_t, [in] TRUE to wake up every waiting thread.}
 * @endtable
 *
 * @return EOK if a thread was woken up, ESRCH otherwise;
 *         EFAULT for a bad address; EINVAL for a section
 *         or queue that isn't consistent.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{done, pok_bool_t, Whether the walk is over}
 * @row{n_left, uint32_t, How many threads the walk may still look at}
 * @row{ret, int32_t, The result}
 * @row{section_kernel, msection_t *, Kernel address of the msection}
 * @row{t, pok_thread_t *, The thread looked at}
 * @row{thread_current, pok_thread_t *, The current thread}
 * @row{thread_id, pok_thread_id_t, The thread looked at}
 * @row{tshd_t, jet_thread_shared_data_t *, Its shared data}
 * @row{wq_kernel, msection_wq_t *, Kernel address of the wait queue}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01}: If the section and the queue
 *   are accessible, the current process owns the section and the queue holds
 *   only created processes that are entering the section, each of them once,
 *   @p jet_msection_wq_notify() shall wake the first, or with @p is_all all, of
 *   the processes of the queue that wait, with the result @p{EOK}, removing
 *   from the queue those that no longer wait.
 *   @traced_from{SRQ_JET_SYNC_003}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03,
 *     LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_04,
 *     LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_05,
 *     LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_06,
 *     LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_07}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_02}: If the partition may not
 *   access the section at @p section or the queue at @p wq,
 *   @p jet_msection_wq_notify() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}: If the section and the queue
 *   are accessible, and the current process does not own the section or the
 *   walk along the queue meets an identifier of no created process, a process
 *   that is not entering the section or more processes than the partition has
 *   created, @p jet_msection_wq_notify() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_02,
 *     LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_04}: If such a walk of the queue
 *   wakes a process, @p jet_msection_wq_notify() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_SYNC_003}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_09}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_05}: If such a walk of the queue
 *   wakes no process, @p jet_msection_wq_notify() shall return
 *   @p{ESRCH}.
 *   @traced_from{SRQ_JET_SYNC_003}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_09}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01}: If
 *   @p jet_user_to_kernel_typed() returns NULL for @p section or for @p wq,
 *   @p jet_msection_wq_notify() shall call @p pok_thread_emit_os_error() once
 *   with the current thread and return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_02}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_02}: If these addresses are
 *   accessible and @p owner of the section is not the index of the current
 *   thread, @p jet_msection_wq_notify() shall call
 *   @p pok_thread_emit_os_error() once with the current thread and return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}: If these checks pass,
 *   @p jet_msection_wq_notify() shall call @p pok_preemption_local_disable()
 *   before it walks the queue and @p pok_preemption_local_enable() after it.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_04}: For each thread of the queue
 *   (from @p first of the queue on, following @p wq_next of the shared data of
 *   each thread) for which @p thread_id_is_used() returns true, whose
 *   @p msection_entering is the section and whose @p state is not
 *   @p{POK_STATE_WAITING}, @p jet_msection_wq_notify() shall call
 *   @p msection_wq_del() with the queue and the shared data of the thread.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_05}: For each such thread whose
 *   @p state is @p{POK_STATE_WAITING}, @p jet_msection_wq_notify() shall call
 *   @p thread_wake_up() with it and set its @p wait_result to @p{EOK}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_06}: If @p is_all is false,
 *   @p jet_msection_wq_notify() shall stop the walk after the first thread that
 *   it wakes.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_07}: If @p is_all is true,
 *   @p jet_msection_wq_notify() shall go on with the walk after a thread that
 *   it wakes.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}: If @p thread_id_is_used()
 *   returns false for a thread of the queue, or its @p msection_entering is not
 *   the section, or @p msection_wq_del() returns false for it, or the queue has
 *   not ended after as many threads as @p nthreads_used of the partition,
 *   @p jet_msection_wq_notify() shall call @p pok_thread_emit_os_error() once
 *   with the current thread, stop the walk and return @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_09}: If the walk ends without a
 *   failed check, @p jet_msection_wq_notify() shall return @p{EOK} if
 *   it woke a thread, and @p{ESRCH} if it woke none.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_04,
 *     HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_05}
 *
 * @design
 * 1. Set @p ret to @p{ESRCH}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_09}
 * 2. Set @p done to @p{FALSE}. @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_06},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_07},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}
 * 3. Set @p section_kernel to @p{jet_user_to_kernel_typed(section)}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}
 * 4. Set @p wq_kernel to @p{jet_user_to_kernel_typed(wq)}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}
 * 5. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_02},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}
 * 6. Set @p thread_current to @p{part->thread_current}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_02},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}
 * 7. If @p section_kernel is NULL or @p wq_kernel is NULL:
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *    2. Return @p{EFAULT}.
 * 8. If @p{section_kernel->owner} is not equal to
 *    @p{(thread_current - part->threads)}:
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_02}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *    2. Return @p{EINVAL}.
 * 9. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}
 * 10. Set @p thread_id to @p{wq_kernel->first}.
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_04},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_05},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}
 * 11. Set @p n_left to @p{part->nthreads_used}.
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}
 * 12. While @p thread_id is not equal to @p{JET_THREAD_ID_NONE} and @p done is
 *     false: @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_04},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_05},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_06},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_07},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}
 *     1. If @p n_left is equal to @p 0, @p{thread_id_is_used(thread_id)} is
 *        false or @p{part->threads[thread_id].msection_entering} is not equal
 *        to @p{section_kernel}: @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}
 *        1. Call @p pok_thread_emit_os_error() with the argument
 *           @p thread_current.
 *        2. Set @p ret to @p{EINVAL}.
 *        3. Set @p done to @p{TRUE}.
 *     2. Otherwise: @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_04},
 *        @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_05}
 *        1. Set @p t to the address of @p{part->threads[thread_id]}.
 *        2. Set @p tshd_t to the address of @p{part->kshd->tshd[thread_id]}.
 *        3. Set @p thread_id to @p{tshd_t->wq_next}.
 *        4. Decrement @p n_left. @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}
 *        5. If @p{t->state} is not equal to @p{POK_STATE_WAITING}:
 *           @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_04},
 *           @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}
 *           1. If @p{msection_wq_del(wq_kernel, tshd_t)} is false:
 *              @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08}
 *              1. Call @p pok_thread_emit_os_error() with the argument
 *                 @p thread_current.
 *              2. Set @p ret to @p{EINVAL}.
 *              3. Set @p done to @p{TRUE}.
 *        6. Otherwise: @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_05},
 *           @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_06},
 *           @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_07}
 *           1. Call @p thread_wake_up() with the argument @p t.
 *           2. Set @p{t->wait_result} to @p{EOK}.
 *           3. Set @p ret to @p{EOK}.
 *           4. Set @p done to @p{!is_all}.
 *              @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_06},
 *              @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_07}
 * 13. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03}
 * 14. Return @p ret. @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_08},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_09}
 *
 * @calls
 * - jet_user_to_kernel()
 * - pok_thread_emit_os_error()
 * - pok_preemption_local_disable()
 * - thread_id_is_used()
 * - msection_wq_del()
 * - thread_wake_up()
 * - pok_preemption_local_enable()
 */
int32_t jet_msection_wq_notify(msection_t* JET_USER section,
   msection_wq_t* JET_USER wq,
   pok_bool_t is_all)
{
    int32_t ret = ESRCH;
    pok_bool_t done = FALSE;

    msection_t* JET_KUSER section_kernel =
        jet_user_to_kernel_typed(section);
    msection_wq_t* JET_KUSER wq_kernel = jet_user_to_kernel_typed(wq);

    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* thread_current = part->thread_current;

    if((section_kernel == NULL) || (wq_kernel == NULL))
    {
        pok_thread_emit_os_error(thread_current);
        return EFAULT;
    }

    if(section_kernel->owner != (thread_current - part->threads))
    {
        pok_thread_emit_os_error(thread_current);
        return EINVAL;
    }

    pok_preemption_local_disable();

    pok_thread_id_t thread_id = wq_kernel->first;
    // A correct queue has each created thread at most once.
    uint32_t n_left = part->nthreads_used;

    while((thread_id != JET_THREAD_ID_NONE) && !done)
    {
        /*
         * The queue is in shared memory, written by the user. If it goes on
         * after as many threads as were created, its links lead back to a
         * thread that was already looked at.
         */
        if((n_left == 0U)
           || !thread_id_is_used(thread_id)
           || (part->threads[thread_id].msection_entering != section_kernel))
        {
            pok_thread_emit_os_error(thread_current);
            ret = EINVAL;
            done = TRUE;
        }
        else
        {
            pok_thread_t* t = &part->threads[thread_id];

            jet_thread_shared_data_t* tshd_t = &part->kshd->tshd[thread_id];

            thread_id = tshd_t->wq_next;
            n_left--;

            if(t->state != POK_STATE_WAITING)
            {
                if(!msection_wq_del(wq_kernel, tshd_t))
                {
                    pok_thread_emit_os_error(thread_current);
                    ret = EINVAL;
                    done = TRUE;
                }
            }
            else
            {
                thread_wake_up(t);
                t->wait_result = EOK;
                ret = EOK;

                // Only the first waiting thread, unless all are notified.
                done = !is_all;
            }
        }
    }

    pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname jet_msection_wq_size
 *
 * @description
 * Counts the waiting threads of an msection wait queue; threads in the queue
 * that don't wait are removed from it. Only the owner of the msection may call
 * it. The partition writes the links of the queue: the walk looks at no more
 * threads than the partition has created, so that it ends for any links.
 *
 * @params
 * @table
 * @row{section, msection_t * JET_USER, [in] Partition address of the msection.}
 * @row{wq, msection_wq_t * JET_USER, [in,out] Partition address of the wait
 *   queue.}
 * @row{size, size_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return EOK; EFAULT for a bad address; EINVAL
 *         for a section or queue that isn't consistent.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{count, size_t, The number of waiting threads}
 * @row{n_left, uint32_t, How many threads the walk may still look at}
 * @row{ret, int32_t, The result}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{section_kernel, msection_t *, Kernel address of the msection}
 * @row{size_kernel, size_t *, Kernel address of the result}
 * @row{t, pok_thread_t *, The thread looked at}
 * @row{thread_current, pok_thread_t *, The current thread}
 * @row{thread_id, pok_thread_id_t, The thread looked at}
 * @row{tshd_t, jet_thread_shared_data_t *, Its shared data}
 * @row{wq_kernel, msection_wq_t *, Kernel address of the wait queue}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_01}: If the section, the queue and
 *   the result at @p size are accessible, the current process owns the section
 *   and the queue holds only created processes that are entering the section,
 *   each of them once, @p jet_msection_wq_size() shall store at @p size the
 *   number of the processes of the queue that wait, removing from the queue
 *   those that no longer wait, and return @p{EOK}.
 *   @traced_from{SRQ_JET_SYNC_003}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_03,
 *     LLRQ_THREAD_JET_MSECTION_WQ_SIZE_04, LLRQ_THREAD_JET_MSECTION_WQ_SIZE_05,
 *     LLRQ_THREAD_JET_MSECTION_WQ_SIZE_07}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_02}: If the partition may not
 *   access the section at @p section, the queue at @p wq or the result at
 *   @p size, @p jet_msection_wq_size() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_01}
 * - @hlrid{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}: If these addresses are
 *   accessible, and the current process does not own the section or the walk
 *   along the queue meets an identifier of no created process, a process that
 *   is not entering the section or more processes than the partition has
 *   created, @p jet_msection_wq_size() shall report the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the current process and return
 *   @p{EINVAL} without storing a number.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_02,
 *     LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_01}: If
 *   @p jet_user_to_kernel_typed() returns NULL for @p section, for @p wq or for
 *   @p size, @p jet_msection_wq_size() shall call @p pok_thread_emit_os_error()
 *   once with the current thread and return @p{EFAULT}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_02}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_02}: If these addresses are
 *   accessible and @p owner of the section is not the index of the current
 *   thread, @p jet_msection_wq_size() shall call @p pok_thread_emit_os_error()
 *   once with the current thread and return @p{EINVAL}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}: If these checks pass,
 *   @p jet_msection_wq_size() shall call @p pok_preemption_local_disable()
 *   before it walks the queue and @p pok_preemption_local_enable() after it.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_04}: For each thread of the queue
 *   (from @p first of the queue on, following @p wq_next of the shared data of
 *   each thread) for which @p thread_id_is_used() returns true, whose
 *   @p msection_entering is the section and whose @p state is not
 *   @p{POK_STATE_WAITING}, @p jet_msection_wq_size() shall call
 *   @p msection_wq_del() with the queue and the shared data of the thread.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_05}: For each such thread whose
 *   @p state is @p{POK_STATE_WAITING}, @p jet_msection_wq_size() shall count
 *   it.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_01}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06}: If @p thread_id_is_used()
 *   returns false for a thread of the queue, or its @p msection_entering is not
 *   the section, or @p msection_wq_del() returns false for it, or the queue has
 *   not ended after as many threads as @p nthreads_used of the partition,
 *   @p jet_msection_wq_size() shall call @p pok_thread_emit_os_error() once
 *   with the current thread, stop the walk and return @p{EINVAL} without
 *   storing at @p size.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}
 * - @llrid{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_07}: If the walk ends at the end of
 *   the queue, @p jet_msection_wq_size() shall store the number of the waiting
 *   threads at @p size and return @p{EOK}.
 *   @traced_from{HLRQ_THREAD_JET_MSECTION_WQ_SIZE_01}
 *
 * @design
 * 1. Set @p ret to @p{EOK}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_07}
 * 2. Set @p count to @p 0. @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_05}
 * 3. Set @p section_kernel to @p{jet_user_to_kernel_typed(section)}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}
 * 4. Set @p wq_kernel to @p{jet_user_to_kernel_typed(wq)}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}
 * 5. Set @p size_kernel to @p{jet_user_to_kernel_typed(size)}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_07}
 * 6. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_02},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}
 * 7. Set @p thread_current to @p{part->thread_current}.
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_01},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_02},
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}
 * 8. If @p section_kernel is NULL, @p wq_kernel is NULL or @p size_kernel is
 *    NULL: @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_01}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *    2. Return @p{EFAULT}.
 * 9. If @p{section_kernel->owner} is not equal to
 *    @p{(thread_current - part->threads)}:
 *    @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_02}
 *    1. Call @p pok_thread_emit_os_error() with the argument @p thread_current.
 *    2. Return @p{EINVAL}.
 * 10. Call @p pok_preemption_local_disable().
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}
 * 11. Set @p thread_id to @p{wq_kernel->first}.
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_04},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_05},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06}
 * 12. Set @p n_left to @p{part->nthreads_used}.
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06}
 * 13. While @p thread_id is not equal to @p{JET_THREAD_ID_NONE} and @p ret is
 *     equal to @p{EOK}: @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_04},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_05},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06}
 *     1. If @p n_left is equal to @p 0, @p{thread_id_is_used(thread_id)} is
 *        false or @p{part->threads[thread_id].msection_entering} is not equal
 *        to @p{section_kernel}: @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06}
 *        1. Call @p pok_thread_emit_os_error() with the argument
 *           @p thread_current.
 *        2. Set @p ret to @p{EINVAL}.
 *     2. Otherwise: @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_04},
 *        @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_05}
 *        1. Set @p t to the address of @p{part->threads[thread_id]}.
 *        2. Set @p tshd_t to the address of @p{part->kshd->tshd[thread_id]}.
 *        3. Set @p thread_id to @p{tshd_t->wq_next}.
 *        4. Decrement @p n_left. @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06}
 *        5. If @p{t->state} is not equal to @p{POK_STATE_WAITING}:
 *           @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_04},
 *           @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06}
 *           1. If @p{msection_wq_del(wq_kernel, tshd_t)} is false:
 *              @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06}
 *              1. Call @p pok_thread_emit_os_error() with the argument
 *                 @p thread_current.
 *              2. Set @p ret to @p{EINVAL}.
 *        6. Otherwise: @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_05}
 *           1. Increment @p count.
 * 14. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_03}
 * 15. If @p ret is equal to @p{EOK}:
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_07}
 *     1. Set @p{*size_kernel} to @p count.
 * 16. Return @p ret. @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_06},
 *     @llrref{LLRQ_THREAD_JET_MSECTION_WQ_SIZE_07}
 *
 * @calls
 * - jet_user_to_kernel()
 * - pok_thread_emit_os_error()
 * - pok_preemption_local_disable()
 * - thread_id_is_used()
 * - msection_wq_del()
 * - pok_preemption_local_enable()
 */
int32_t jet_msection_wq_size(msection_t* JET_USER section,
   msection_wq_t* JET_USER wq,
   size_t* JET_USER size)
{
    int32_t ret = EOK;
    size_t count = 0;

    msection_t* JET_KUSER section_kernel =
        jet_user_to_kernel_typed(section);
    msection_wq_t* JET_KUSER wq_kernel = jet_user_to_kernel_typed(wq);
    size_t* size_kernel = jet_user_to_kernel_typed(size);

    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* thread_current = part->thread_current;

    if((section_kernel == NULL) || (wq_kernel == NULL)
       || (size_kernel == NULL))
    {
        pok_thread_emit_os_error(thread_current);
        return EFAULT;
    }

    if(section_kernel->owner != (thread_current - part->threads))
    {
        pok_thread_emit_os_error(thread_current);
        return EINVAL;
    }

    pok_preemption_local_disable();

    pok_thread_id_t thread_id = wq_kernel->first;
    // A correct queue has each created thread at most once.
    uint32_t n_left = part->nthreads_used;

    while((thread_id != JET_THREAD_ID_NONE) && (ret == EOK))
    {
        /*
         * The queue is in shared memory, written by the user. If it goes on
         * after as many threads as were created, its links lead back to a
         * thread that was already looked at: the walk might never end.
         */
        if((n_left == 0U)
           || !thread_id_is_used(thread_id)
           || (part->threads[thread_id].msection_entering != section_kernel))
        {
            pok_thread_emit_os_error(thread_current);
            ret = EINVAL;
        }
        else
        {
            pok_thread_t* t = &part->threads[thread_id];

            jet_thread_shared_data_t* tshd_t = &part->kshd->tshd[thread_id];

            thread_id = tshd_t->wq_next;
            n_left--;

            if(t->state != POK_STATE_WAITING)
            {
                if(!msection_wq_del(wq_kernel, tshd_t))
                {
                    pok_thread_emit_os_error(thread_current);
                    ret = EINVAL;
                }
            }
            else
            {
                count++;
            }
        }
    }

    pok_preemption_local_enable();

    if(ret == EOK) {
        *size_kernel = count;
    }

    return ret;
}


/**
 * @funcname pok_thread_wq_init
 *
 * @description
 * Initializes a thread wait queue (of a port), empty.
 *
 * @params
 * @table
 * @row{wq, pok_thread_wq_t *, [out] The wait queue.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_WQ_INIT_01}: @p pok_thread_wq_init() shall
 *   make a wait queue of a port empty.
 *   @traced_from{SRQ_JET_IPC_012}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_WQ_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_WQ_INIT_01}: @p pok_thread_wq_init() shall
 *   call @p INIT_LIST_HEAD() once with the address of @p waits of @p wq.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_WQ_INIT_01}
 *
 * @design
 * 1. Call @p INIT_LIST_HEAD() with the address of @p{wq->waits}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_WQ_INIT_01}
 *
 * @calls
 * - INIT_LIST_HEAD()
 */
void pok_thread_wq_init(pok_thread_wq_t* wq)
{
    INIT_LIST_HEAD(&wq->waits);
}

/**
 * @funcname pok_thread_wq_add
 *
 * @description
 * Adds a thread at the end of a wait queue (FIFO order).
 *
 * @params
 * @table
 * @row{wq, pok_thread_wq_t *, [in,out] The wait queue.}
 * @row{t, pok_thread_t *, [out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_WQ_ADD_01}: @p pok_thread_wq_add() shall add
 *   a process at the end of a wait queue, for the order in which processes
 *   began to wait.
 *   @traced_from{SRQ_JET_IPC_012}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_WQ_ADD_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_WQ_ADD_01}: @p pok_thread_wq_add() shall call
 *   @p list_add_tail() once with the address of @p{wait_elem} of @p t and the
 *   address of @p waits of @p wq.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_WQ_ADD_01}
 *
 * @design
 * 1. Call @p list_add_tail() with the arguments the address of @p{t->wait_elem}
 *    and the address of @p{wq->waits}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_WQ_ADD_01}
 *
 * @calls
 * - list_add_tail()
 */
void pok_thread_wq_add(pok_thread_wq_t* wq, pok_thread_t* t)
{
    list_add_tail(&t->wait_elem, &wq->waits);
}

/**
 * @funcname pok_thread_wq_add_prio
 *
 * @description
 * Adds a thread to a wait queue in priority order, after the threads of the
 * same or a higher priority.
 *
 * @params
 * @table
 * @row{wq, pok_thread_wq_t *, [in,out] The wait queue.}
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{next, list_head_t *, The queue element the thread goes before}
 * @row{other_thread, const pok_thread_t *, A thread of the queue}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_WQ_ADD_PRIO_01}: @p pok_thread_wq_add_prio()
 *   shall add a process to a wait queue in the order of priority, after the
 *   processes of the same or a higher priority.
 *   @traced_from{SRQ_JET_IPC_012}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_WQ_ADD_PRIO_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_WQ_ADD_PRIO_01}: @p pok_thread_wq_add_prio()
 *   shall set @p wait_priority of @p t to its @p priority and call
 *   @p list_add_tail() once with the address of @p{wait_elem} of @p t and the
 *   element of @p waits of @p wq before which it goes: that of the first thread
 *   whose @p wait_priority is less than that of @p t, or the head of @p waits
 *   if there is none.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_WQ_ADD_PRIO_01}
 *
 * @design
 * 1. Set @p{next} to @p{wq->waits.next}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_WQ_ADD_PRIO_01}
 * 2. Set @p{t->wait_priority} to @p{t->priority}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_WQ_ADD_PRIO_01}
 * 3. While @p{next} is not equal to the address of @p{wq->waits}:
 *    @llrref{LLRQ_THREAD_POK_THREAD_WQ_ADD_PRIO_01}
 *    1. Set @p other_thread to @p{list_entry(next, pok_thread_t, wait_elem)}.
 *    2. If @p{other_thread->wait_priority} is less than @p{t->wait_priority}:
 *       1. Leave the loop.
 *    3. Set @p{next} to @p{next->next}.
 * 4. Call @p list_add_tail() with the arguments the address of @p{t->wait_elem}
 *    and @p{next}. @llrref{LLRQ_THREAD_POK_THREAD_WQ_ADD_PRIO_01}
 *
 * @calls
 * - list_add_tail()
 */
void pok_thread_wq_add_prio(pok_thread_wq_t* wq, pok_thread_t* t)
{
    /* t is inserted before this element (the list head: at the end). */
    list_head_t* next = wq->waits.next;
    t->wait_priority = t->priority;
    while(next != &wq->waits)
    {
        const pok_thread_t* other_thread =
            list_entry(next, pok_thread_t, wait_elem);

        if(other_thread->wait_priority < t->wait_priority)
        {
            break;
        }
        next = next->next;
    }

    list_add_tail(&t->wait_elem, next);
}

/**
 * @funcname pok_thread_wq_remove
 *
 * @description
 * Removes a thread from the wait queue it is in, if any.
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
 * - @hlrid{HLRQ_THREAD_POK_THREAD_WQ_REMOVE_01}: @p pok_thread_wq_remove()
 *   shall remove a process from the wait queue that it is in, if any.
 *   @traced_from{SRQ_JET_IPC_012}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_WQ_REMOVE_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_WQ_REMOVE_01}: @p pok_thread_wq_remove()
 *   shall call @p list_del_init() once with the address of @p{wait_elem} of
 *   @p t.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_WQ_REMOVE_01}
 *
 * @design
 * 1. Call @p list_del_init() with the address of @p{t->wait_elem}.
 *    @llrref{LLRQ_THREAD_POK_THREAD_WQ_REMOVE_01}
 *
 * @calls
 * - list_del_init()
 */
void pok_thread_wq_remove(pok_thread_t* t)
{
    list_del_init(&t->wait_elem);
}

/**
 * @funcname pok_thread_wq_wake_up
 *
 * @description
 * Wakes up the first thread of a wait queue.
 *
 * @params
 * @table
 * @row{wq, pok_thread_wq_t *, [in] The wait queue.}
 * @endtable
 *
 * @return The thread woken up, or NULL if the queue is empty.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{t, pok_thread_t *, The first thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_01}: If a wait queue is not empty,
 *   @p pok_thread_wq_wake_up() shall wake its first process and return it.
 *   @traced_from{SRQ_JET_IPC_012, SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_02}: If a wait queue is empty,
 *   @p pok_thread_wq_wake_up() shall return @p NULL.
 *   @traced_from{SRQ_JET_IPC_012, SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_02}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_01}: If @p list_empty() returns
 *   false for @p waits of @p wq, @p pok_thread_wq_wake_up() shall call
 *   @p list_del_init() for @p{wait_elem} of the first thread of the list and
 *   @p thread_wake_up() with it, and return it.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_01}
 * - @llrid{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_02}: If @p list_empty() returns
 *   true for @p waits of @p wq, @p pok_thread_wq_wake_up() shall return NULL.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_02}
 *
 * @design
 * 1. If @p{list_empty(&wq->waits)} is false:
 *    @llrref{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_01},
 *    @llrref{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_02}
 *    1. Set @p t to @p{list_first_entry(&wq->waits, pok_thread_t, wait_elem)}.
 *       @llrref{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_01}
 *    2. Call @p list_del_init() with the address of @p{t->wait_elem}.
 *       @llrref{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_01}
 *    3. Call @p thread_wake_up() with the argument @p t.
 *       @llrref{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_01}
 *    4. Return @p t. @llrref{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_01}
 * 2. Return @p NULL. @llrref{LLRQ_THREAD_POK_THREAD_WQ_WAKE_UP_02}
 *
 * @calls
 * - list_empty()
 * - list_del_init()
 * - thread_wake_up()
 */
pok_thread_t* pok_thread_wq_wake_up(pok_thread_wq_t* wq)
{
    if(!list_empty(&wq->waits))
    {
        pok_thread_t* t = list_first_entry(&wq->waits, pok_thread_t, wait_elem);
        /*
         * First, remove thread from the waiters list.
         *
         * So futher thread_wake_up() will not interpret it as timeouted.
         */
        list_del_init(&t->wait_elem);
        thread_wake_up(t);

        return t;
    }

    return NULL;
}


/**
 * @funcname pok_thread_wq_get_nwaits
 *
 * @description
 * Returns the number of threads in a wait queue.
 *
 * @params
 * @table
 * @row{wq, pok_thread_wq_t *, [in] The wait queue.}
 * @endtable
 *
 * @return The number of threads.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, int32_t, The number counted}
 * @row{elem, list_head_t *, The queue element looked at}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_WQ_GET_NWAITS_01}:
 *   @p pok_thread_wq_get_nwaits() shall give the number of processes in a wait
 *   queue.
 *   @traced_from{SRQ_JET_IPC_003}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_WQ_GET_NWAITS_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_WQ_GET_NWAITS_01}:
 *   @p pok_thread_wq_get_nwaits() shall count the elements of the list and
 *   return the count.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_WQ_GET_NWAITS_01}
 *
 * @design
 * 1. Set @p count to @p 0. @llrref{LLRQ_THREAD_POK_THREAD_WQ_GET_NWAITS_01}
 * 2. Set @p elem to @p{wq->waits.next}; then while @p elem is not equal to
 *    @p{&wq->waits}, repeat (after each pass: set @p elem to @p{elem->next})
 *    (the macro @p list_for_each() with the arguments @p elem and
 *    @p{&wq->waits}): @llrref{LLRQ_THREAD_POK_THREAD_WQ_GET_NWAITS_01}
 *    1. Increment @p count.
 * 3. Return @p count. @llrref{LLRQ_THREAD_POK_THREAD_WQ_GET_NWAITS_01}
 *
 * @calls
 * None.
 */
int32_t pok_thread_wq_get_nwaits(pok_thread_wq_t* wq)
{
    int32_t count = 0;
    list_head_t* elem;
    list_for_each(elem, &wq->waits)
    {
        count++;
    }

    return count;
}


/**
 * @funcname pok_thread_wq_is_empty
 *
 * @description
 * Tells whether a wait queue is empty.
 *
 * @params
 * @table
 * @row{wq, pok_thread_wq_t *, [in] The wait queue.}
 * @endtable
 *
 * @return TRUE if no thread waits.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_POK_THREAD_WQ_IS_EMPTY_01}: If no process waits in a
 *   wait queue, @p pok_thread_wq_is_empty() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_010, SRQ_JET_IPC_020, SRQ_JET_IPC_011,
 *     SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_WQ_IS_EMPTY_01}
 * - @hlrid{HLRQ_THREAD_POK_THREAD_WQ_IS_EMPTY_02}: If a process waits in a wait
 *   queue, @p pok_thread_wq_is_empty() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_010, SRQ_JET_IPC_020, SRQ_JET_IPC_011,
 *     SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_THREAD_POK_THREAD_WQ_IS_EMPTY_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_POK_THREAD_WQ_IS_EMPTY_01}: @p pok_thread_wq_is_empty()
 *   shall return the result of @p list_empty() for the list.
 *   @traced_from{HLRQ_THREAD_POK_THREAD_WQ_IS_EMPTY_01,
 *     HLRQ_THREAD_POK_THREAD_WQ_IS_EMPTY_02}
 *
 * @design
 * 1. Call @p list_empty() with the address of @p{wq->waits}, and return its
 *    result. @llrref{LLRQ_THREAD_POK_THREAD_WQ_IS_EMPTY_01}
 *
 * @calls
 * - list_empty()
 */
pok_bool_t pok_thread_wq_is_empty(pok_thread_wq_t* wq)
{
    return list_empty(&wq->waits);
}
