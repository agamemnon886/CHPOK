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
 * This file also incorporates work covered by POK License.
 * Copyright (c) 2007-2009 POK team
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: a partition restarted by
 * the health monitor gets start condition HM_PARTITION_RESTART; added
 * pok_error_report_application_message() for REPORT_APPLICATION_MESSAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: RAISE_APPLICATION_ERROR
 * accepts an empty message (LENGTH 0) instead of silently ignoring the
 * request.
 *
 * Modified by Kirill Brazhnikov, 2026-11-01: added
 * pok_error_thread_configure() for CONFIGURE_ERROR_HANDLER.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * discarded results are cast to void; internal linkage for file-local
 * definitions; deviations are documented where a guideline can't be
 * followed; process_error_partition() no longer calls itself; switch-
 * clauses fall through no more.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025:
 * error_thread_name is defined in the function that uses it; unused
 * parameters are cast to void; operands of mixed precedence are
 * parenthesized; deviations are documented where a guideline can't be
 * followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro is moved to
 * kernel/include/core/error_arinc.h.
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
 * Modified by Kirill Brazhnikov, 2026-11-18: pok_thread_emit_os_error() reports
 * data of the partition that a check of the kernel refuses as an illegal
 * request of a thread; take_fixed_action() restarts a partition in COLD_START
 * mode for the action WARM_START during a cold start, instead of an assertion.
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
 * binary operators; the last clause of a switch ends with break, not with a
 * call that doesn't return.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: pok_error_thread_create() no
 * longer fails for want of a place: pok_thread_create() keeps one free for the
 * error handler.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: an application message, and the
 * line about the restart of a partition, are one text for the console, which no
 * other one splits; the partition waits for the console with interrupts
 * enabled. A POSIX partition creates and configures its error handler in
 * NORMAL mode, too; no other process of the partition runs meanwhile.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: the stack of the error handler
 * comes from the memory for the stacks of the partition (user_stack_addr).
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: an error that the partition itself
 * reports, a missed deadline and a wrong request to a service can be errors of
 * the module, too: process_error_partition() asks for it.
 */

/**
 * @file
 * Health monitoring of ARINC 653 partitions: the error handler thread, the
 * partition-level actions of the partition HM table (ignore, idle, cold or
 * warm restart), the errors the error handler gets (GET_ERROR_STATUS), and
 * application errors and messages.
 */

#include <config.h>

#ifdef POK_NEEDS_ERROR_HANDLING

#include <types.h>
#include <core/error_arinc.h>
#include <core/partition_arinc.h>
#include <core/debug.h>
#include <core/sched_arinc.h>

#include <assert.h>
#include <libc.h>
#include <core/uaccess.h>
#include "thread_internal.h"
#include <cons.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
 * helpers return the kernel address of user memory as a pointer to void,
 * which is converted to the type of the object the user passed.
 * MISRA C:2025 Rule 18.4 deviation (this file): thread and object IDs are
 * the index of an element, computed as the difference between its address
 * and the start of its array.
 */

/*
 * MISRA C:2025 Rule 15.1 deviation (this file): a forward goto to out
 * leaves the function through its common exit path.
 */

/**
 * @funcname get_error_kind
 *
 * @description
 * Returns the kind of an error, from the current partition's error map.
 *
 * @params
 * @table
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @endtable
 *
 * @return The error kind.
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
 * - @hlrid{HLRQ_ERROR_ARINC_GET_ERROR_KIND_01}: @p get_error_kind() shall give
 *   the kind of an error from the error map of the current partition.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_GET_ERROR_KIND_01}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_GET_ERROR_KIND_01}: @p get_error_kind() shall
 *   return @p error_kind of the error's entry in the map.
 *   @traced_from{HLRQ_ERROR_ARINC_GET_ERROR_KIND_01}
 *
 * @design
 * 1. Return
 *    @p{current_partition_arinc-> thread_error_info->map[error_id].error_kind}.
 *    @llrref{LLRQ_ERROR_ARINC_GET_ERROR_KIND_01}
 *
 * @calls
 * None.
 */
static inline pok_error_kind_t get_error_kind(pok_error_id_t error_id)
{
    return current_partition_arinc->
        thread_error_info->map[error_id].error_kind;
}

/**
 * @funcname get_error_description
 *
 * @description
 * Returns the description of an error, from the current partition's error map.
 *
 * @params
 * @table
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @endtable
 *
 * @return The description.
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
 * - @hlrid{HLRQ_ERROR_ARINC_GET_ERROR_DESCRIPTION_01}:
 *   @p get_error_description() shall give the description of an error from the
 *   error map of the current partition.
 *   @traced_from{SRQ_JET_HM_007, SRQ_JET_HM_011}
 *   @traces_to{LLRQ_ERROR_ARINC_GET_ERROR_DESCRIPTION_01}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_GET_ERROR_DESCRIPTION_01}:
 *   @p get_error_description() shall return @p error_description of the error's
 *   entry in the map.
 *   @traced_from{HLRQ_ERROR_ARINC_GET_ERROR_DESCRIPTION_01}
 *
 * @design
 * 1. Return @p{current_partition_arinc->}
 *    @p{thread_error_info->map[error_id].error_description}.
 *    @llrref{LLRQ_ERROR_ARINC_GET_ERROR_DESCRIPTION_01}
 *
 * @calls
 * None.
 */
static inline const char* get_error_description(pok_error_id_t error_id)
{
    return current_partition_arinc->
        thread_error_info->map[error_id].error_description;
}



/**
 * @funcname pok_error_thread_create
 *
 * @description
 * Creates the error handler thread of the current partition
 * (CREATE_ERROR_HANDLER; in NORMAL mode only in a POSIX partition), at priority
 * 254. There is always an element of the array of threads for it:
 * @p pok_thread_create() leaves the last one free. No other thread of the
 * partition runs meanwhile.
 *
 * @params
 * @table
 * @row{stack_size, uint32_t, [in] The thread's stack size.}
 * @row{entry, void * JET_USER, [in] The thread's entry point.}
 * @endtable
 *
 * @return EOK; EPERM in NORMAL mode, except in a POSIX partition; EEXIST if
 *         there is one; EFAULT for a bad entry; ENOMEM if the stack can't be
 *         allocated.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{error_thread_name, static const char[14], The thread's name:
 *   "Error_Handler"}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{ret, int32_t, The result}
 * @row{t, pok_thread_t *, The new thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_01}: If the current
 *   partition may create (it is not in @p{NORMAL} mode or is a POSIX partition)
 *   and has no error handler, @p entry is in code that the partition can
 *   execute and a stack of @p stack_size bytes is left,
 *   @p pok_error_thread_create() shall create the error handler of the
 *   partition at @p entry with that stack and a priority above all the
 *   priorities of the application, and return @p{EOK}.
 *   @traced_from{SRQ_JET_HM_006, SRQ_JET_PART_020}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04,
 *     LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_02}: If the current
 *   partition may create (it is not in @p{NORMAL} mode or is a POSIX partition)
 *   and has no error handler, and @p entry is not in code that the partition
 *   can execute, @p pok_error_thread_create() shall return @p{EFAULT} without
 *   creating a process.
 *   @traced_from{SRQ_JET_MEM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_03}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_03}: If the current
 *   partition is an ARINC 653 partition in @p{NORMAL} mode,
 *   @p pok_error_thread_create() shall return @p{EPERM} without creating a
 *   process.
 *   @traced_from{SRQ_JET_HM_006}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_01}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}: If the current
 *   partition may create (it is not in @p{NORMAL} mode or is a POSIX partition)
 *   and has an error handler, @p pok_error_thread_create() shall return
 *   @p{EEXIST} without creating a process.
 *   @traced_from{SRQ_JET_HM_006}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_02}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_05}: If the current
 *   partition may create (it is not in @p{NORMAL} mode or is a POSIX partition)
 *   and has no error handler, @p entry is in code that the partition can
 *   execute and no stack of @p stack_size bytes is left,
 *   @p pok_error_thread_create() shall return @p{ENOMEM} without creating a
 *   process.
 *   @traced_from{SRQ_JET_MEM_008}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_05}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}: If the current
 *   partition may create (it is not in @p{NORMAL} mode or is a POSIX
 *   partition), @p pok_error_thread_create() shall let no other process of the
 *   partition run from its check for an error handler until the error handler
 *   is created or refused.
 *   @traced_from{SRQ_JET_PART_021}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_07}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_01}: If
 *   @p jet_partition_may_create() returns false, @p pok_error_thread_create()
 *   shall return @p{EPERM}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_03}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_02}: If
 *   @p jet_partition_may_create() returns true and @p thread_error of the
 *   partition (@p{current_partition_arinc}) is not NULL,
 *   @p pok_error_thread_create() shall return @p{EEXIST}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_03}: If these checks pass
 *   and @p jet_check_access_exec() returns false for @p entry,
 *   @p pok_error_thread_create() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_02}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}: If
 *   @p jet_check_access_exec() returns true for @p entry,
 *   @p pok_error_thread_create() shall set, in @p{threads[nthreads_used]},
 *   @p name to @p{"Error_Handler"} (@p strncpy() with @p{MAX_NAME_LENGTH}),
 *   @p entry to @p entry, @p base_priority to @p{ERROR_THREAD_PRIORITY},
 *   @p period and @p time_capacity to @p{POK_TIME_INFINITY}, @p deadline to
 *   @p{DEADLINE_SOFT}, @p user_stack_size to @p stack_size and
 *   @p user_stack_addr to NULL, and call @p thread_create() once with that
 *   thread.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_05}: If @p thread_create()
 *   returns false, @p pok_error_thread_create() shall return
 *   @p{ENOMEM} and leave @p nthreads_used and @p thread_error as
 *   they are.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_05}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}: If @p thread_create()
 *   returns true, @p pok_error_thread_create() shall set @p error_thread_id of
 *   the shared data (@p kshd) to @p nthreads_used, increment @p nthreads_used,
 *   set @p thread_error to the thread, and return @p{EOK}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_07}: If
 *   @p jet_partition_may_create() returns true, @p pok_error_thread_create()
 *   shall call @p pok_preemption_local_disable() once before it reads
 *   @p thread_error, and @p pok_preemption_local_enable() once before it
 *   returns.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_01},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_02},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_05},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}
 * 2. If @p{jet_partition_may_create()} is false:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_01}
 *    1. Return @p{EPERM}.
 * 3. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_07}
 * 4. If @p{part->thread_error} is not NULL:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_02}
 *    1. Set @p ret to @p{EEXIST}.
 *    2. Go to the label @p out.
 * 5. If @p{jet_check_access_exec(entry)} is false:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_03}
 *    1. Set @p ret to @p{EFAULT}.
 *    2. Go to the label @p out.
 * 6. Set @p t to the address of @p{part->threads[part->nthreads_used]}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * 7. Call @p strncpy() with the arguments @p{t->name}, @p error_thread_name and
 *    @p{MAX_NAME_LENGTH}. @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * 8. Set @p{t->entry} to @p entry.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * 9. Set @p{t->base_priority} to @p{ERROR_THREAD_PRIORITY}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * 10. Set @p{t->period} to @p{POK_TIME_INFINITY}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * 11. Set @p{t->time_capacity} to @p{POK_TIME_INFINITY}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * 12. Set @p{t->deadline} to @p{DEADLINE_SOFT}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * 13. Set @p{t->user_stack_size} to @p stack_size.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * 14. Set @p{t->user_stack_addr} to @p NULL.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_04}
 * 15. If @p{thread_create(t)} is false:
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_05},
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}
 *     1. Set @p ret to @p{ENOMEM}.
 *     2. Go to the label @p out.
 * 16. Set @p{part->kshd->error_thread_id} to @p{part->nthreads_used}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}
 * 17. Increment @p{part->nthreads_used}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}
 * 18. Set @p{part->thread_error} to @p t.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}
 * 19. Set @p ret to @p{EOK}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}
 * 20. Label @p{out}: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_07}
 * 21. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_07}
 * 22. Return @p ret. @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_02},
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_03},
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_05},
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CREATE_06}
 *
 * @calls
 * - jet_partition_may_create()
 * - pok_preemption_local_disable()
 * - jet_check_access_exec()
 * - strncpy()
 * - thread_create()
 * - pok_preemption_local_enable()
 */
int32_t pok_error_thread_create (uint32_t stack_size, void* JET_USER entry)
{
    static const char error_thread_name[] = "Error_Handler";

    int32_t ret;
    pok_thread_t* t;
    pok_partition_arinc_t* part = current_partition_arinc;

    if (!jet_partition_may_create()) {
        return EPERM;
    }

    // See pok_thread_create().
    pok_preemption_local_disable();

    if(part->thread_error != NULL) {
        ret = EEXIST;
        goto out;
    }

    // pok_thread_create() has left a place for the error handler.
    assert(part->nthreads_used < part->nthreads);

    // do at least basic check of entry point
    if (!jet_check_access_exec(entry)) {
        ret = EFAULT;
        goto out;
    }

    t = &part->threads[part->nthreads_used];

    (void) strncpy(t->name, error_thread_name, MAX_NAME_LENGTH);
    t->entry = entry;
    t->base_priority = ERROR_THREAD_PRIORITY;
    t->period = POK_TIME_INFINITY;
    t->time_capacity = POK_TIME_INFINITY; // TODO: support deadline for error handler
    t->deadline = DEADLINE_SOFT;
    t->user_stack_size = stack_size;
    t->user_stack_addr = NULL;

    if(!thread_create(t)) {
        ret = ENOMEM;
        goto out;
    }

    // Update kernel shared data
    part->kshd->error_thread_id = part->nthreads_used;

    part->nthreads_used++;

    part->thread_error = t;

    ret = EOK;

out:
    pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname pok_error_thread_configure
 *
 * @description
 * Configures the error handler (CONFIGURE_ERROR_HANDLER; in NORMAL mode only in
 * a POSIX partition): its concurrency control and processor core.
 *
 * @params
 * @table
 * @row{concurrency_control, uint32_t, [in] PROCESSES_PAUSE or
 *   PROCESSES_SCHEDULED.}
 * @row{processor_core_id, int32_t, [in] The core: no preference or 0 (one
 *   core).}
 * @endtable
 *
 * @return EOK; ESRCH without an error handler;
 *         EINVAL for a bad concurrency control; ERANGE for a
 *         bad core; EPERM in NORMAL mode, except in a POSIX
 *         partition.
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
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_01}: If the current
 *   partition has an error handler and may configure it (it is not in
 *   @p{NORMAL} mode or is a POSIX partition), @p concurrency_control is
 *   @p{POK_ERROR_HANDLER_PROCESSES_PAUSE} or
 *   @p{POK_ERROR_HANDLER_PROCESSES_SCHEDULED} and @p processor_core_id is
 *   @p{POK_CORE_AFFINITY_NO_PREFERENCE} or 0, @p pok_error_thread_configure()
 *   shall make them the concurrency control and the processor core of the error
 *   handler and return @p{EOK}.
 *   @traced_from{SRQ_JET_HM_006, SRQ_JET_PART_020}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_05}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_02}: If the current
 *   partition has no error handler, @p pok_error_thread_configure() shall
 *   return @p{ESRCH} without changing the configuration.
 *   @traced_from{SRQ_JET_HM_006}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_01}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_03}: If the current
 *   partition has an error handler and @p concurrency_control is neither
 *   @p{POK_ERROR_HANDLER_PROCESSES_PAUSE} nor
 *   @p{POK_ERROR_HANDLER_PROCESSES_SCHEDULED}, @p pok_error_thread_configure()
 *   shall return @p{EINVAL} without changing the configuration.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_02}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_04}: If the current
 *   partition has an error handler, @p concurrency_control is
 *   @p{POK_ERROR_HANDLER_PROCESSES_PAUSE} or
 *   @p{POK_ERROR_HANDLER_PROCESSES_SCHEDULED} and @p processor_core_id is
 *   neither @p{POK_CORE_AFFINITY_NO_PREFERENCE} nor 0,
 *   @p pok_error_thread_configure() shall return @p{ERANGE} without
 *   changing the configuration.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_03}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_05}: If the current
 *   partition is an ARINC 653 partition in @p{NORMAL} mode with an error
 *   handler, and @p concurrency_control and @p processor_core_id are valid,
 *   @p pok_error_thread_configure() shall return @p{EPERM} without changing the
 *   configuration.
 *   @traced_from{SRQ_JET_HM_006}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_04}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_01}: If @p thread_error
 *   of the partition is NULL, @p pok_error_thread_configure() shall return
 *   @p{ESRCH}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_02}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_02}: If @p thread_error
 *   is not NULL and @p concurrency_control is neither
 *   @p{POK_ERROR_HANDLER_PROCESSES_PAUSE} nor
 *   @p{POK_ERROR_HANDLER_PROCESSES_SCHEDULED}, @p pok_error_thread_configure()
 *   shall return @p{EINVAL}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_03}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_03}: If these checks
 *   pass and @p processor_core_id is neither
 *   @p{POK_CORE_AFFINITY_NO_PREFERENCE} nor 0, @p pok_error_thread_configure()
 *   shall return @p{ERANGE}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_04}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_04}: If these checks
 *   pass and @p jet_partition_may_create() returns false,
 *   @p pok_error_thread_configure() shall return @p{EPERM}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_05}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_05}: If these checks
 *   pass and @p jet_partition_may_create() returns true,
 *   @p pok_error_thread_configure() shall set @p error_handler_concurrency of
 *   the partition to @p concurrency_control and @p error_handler_core to
 *   @p processor_core_id, and return @p{EOK}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_01},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_02},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_04},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_05}
 * 2. If @p{part->thread_error} is NULL:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_01}
 *    1. Return @p{ESRCH}.
 * 3. If @p concurrency_control is not equal to
 *    @p{POK_ERROR_HANDLER_PROCESSES_PAUSE} and @p concurrency_control is not
 *    equal to @p{POK_ERROR_HANDLER_PROCESSES_SCHEDULED}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_02}
 *    1. Return @p{EINVAL}.
 * 4. If @p processor_core_id is not equal to
 *    @p{POK_CORE_AFFINITY_NO_PREFERENCE} and @p processor_core_id is not equal
 *    to @p 0: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_03}
 *    1. Return @p{ERANGE}.
 * 5. If @p{jet_partition_may_create()} is false:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_04}
 *    1. Return @p{EPERM}.
 * 6. Set @p{part->error_handler_concurrency} to @p concurrency_control.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_05}
 * 7. Set @p{part->error_handler_core} to @p processor_core_id.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_05}
 * 8. Return @p{EOK}. @llrref{LLRQ_ERROR_ARINC_POK_ERROR_THREAD_CONFIGURE_05}
 *
 * @calls
 * - jet_partition_may_create()
 */
int32_t pok_error_thread_configure (uint32_t concurrency_control,
                                      int32_t processor_core_id)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    // Checks follow the order of the error conditions in ARINC 653.
    if (part->thread_error == NULL) {
        return ESRCH;
    }

    if ((concurrency_control != POK_ERROR_HANDLER_PROCESSES_PAUSE)
        && (concurrency_control != POK_ERROR_HANDLER_PROCESSES_SCHEDULED)) {
        return EINVAL;
    }

    // The partition has one processor core, with partition-relative ID 0.
    if ((processor_core_id != POK_CORE_AFFINITY_NO_PREFERENCE)
        && (processor_core_id != 0)) {
        return ERANGE;
    }

    if (!jet_partition_may_create()) {
        return EPERM;
    }

    /*
     * On a single core both concurrency controls behave the same: the
     * error handler has the highest priority and isn't preempted, so no
     * other process of the partition runs until it finishes.
     */
    part->error_handler_concurrency = concurrency_control;
    part->error_handler_core = processor_core_id;

    return EOK;
}

/**
 * @funcname take_fixed_action
 *
 * @description
 * Takes a partition-level HM action: a restart is reported first (with the
 * error's description) and recorded as the start condition; IGNORE returns,
 * IDLE stops the partition, COLD_START and WARM_START restart it.
 *
 * @params
 * @table
 * @row{action, pok_error_action_t, [in] The action.}
 * @row{error_id, pok_error_id_t, [in] The error.}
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
 * - @hlrid{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_01}: If the action is
 *   @p{POK_ERROR_ACTION_IGNORE}, @p take_fixed_action() shall ignore the error.
 *   @traced_from{SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_02}
 * - @hlrid{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_02}: If the action is
 *   @p{POK_ERROR_ACTION_WARM_START} and the partition is in @p{COLD_START}
 *   mode, @p take_fixed_action() shall restart the partition in @p{COLD_START}
 *   mode (@p{POK_PARTITION_MODE_INIT_COLD}).
 *   @traced_from{SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_05}
 * - @hlrid{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_03}: If the action is
 *   @p{POK_ERROR_ACTION_IDLE}, @p take_fixed_action() shall stop the partition
 *   (@p{IDLE} mode).
 *   @traced_from{SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_03}
 * - @hlrid{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_04}: If the action is
 *   @p{POK_ERROR_ACTION_COLD_START}, @p take_fixed_action() shall restart the
 *   partition in @p{COLD_START} mode (@p{POK_PARTITION_MODE_INIT_COLD}).
 *   @traced_from{SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_04}
 * - @hlrid{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_05}: If the action is
 *   @p{POK_ERROR_ACTION_WARM_START} and the partition is not in @p{COLD_START}
 *   mode, @p take_fixed_action() shall restart the partition in @p{WARM_START}
 *   mode (@p{POK_PARTITION_MODE_INIT_WARM}).
 *   @traced_from{SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_06}
 * - @hlrid{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_06}: If the action is
 *   @p{POK_ERROR_ACTION_COLD_START} or @p{POK_ERROR_ACTION_WARM_START},
 *   @p take_fixed_action() shall first write on the console that the partition
 *   restarts because of the error, with the description of the error, and
 *   record a restart by health monitoring as the reason of the start.
 *   @traced_from{SRQ_JET_HM_011}
 *   @traces_to{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_01}
 * - @hlrid{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_07}: If the action is none of
 *   @p{POK_ERROR_ACTION_IGNORE}, @p{POK_ERROR_ACTION_IDLE},
 *   @p{POK_ERROR_ACTION_COLD_START} and @p{POK_ERROR_ACTION_WARM_START},
 *   @p take_fixed_action() shall stop the module with an assertion failure.
 *   @traced_from{SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_07}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_01}: If @p action is
 *   @p{POK_ERROR_ACTION_COLD_START} or @p{POK_ERROR_ACTION_WARM_START},
 *   @p take_fixed_action() shall first call @p printf() once with
 *   @p{"[KERNEL] Restarting partition %%s due to: %%s\n"}, @p name of the base
 *   partition and the result of @p get_error_description() for @p error_id, and
 *   then set @p start_condition of the base partition to
 *   @p{POK_START_CONDITION_HM_PARTITION_RESTART}.
 *   @traced_from{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_06}
 * - @llrid{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_02}: If @p action is
 *   @p{POK_ERROR_ACTION_IGNORE}, @p take_fixed_action() shall return without
 *   writing.
 *   @traced_from{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_01}
 * - @llrid{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_03}: If @p action is
 *   @p{POK_ERROR_ACTION_IDLE}, @p take_fixed_action() shall call
 *   @p pok_partition_arinc_idle() and then, if it returns,
 *   @p pok_assertion_fail() (@p unreachable()), without writing.
 *   @traced_from{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_03}
 * - @llrid{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_04}: If @p action is
 *   @p{POK_ERROR_ACTION_COLD_START}, @p take_fixed_action() shall call
 *   @p pok_partition_arinc_reset() with @p{POK_PARTITION_MODE_INIT_COLD} and
 *   then, if it returns, @p pok_assertion_fail() (@p unreachable()).
 *   @traced_from{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_04}
 * - @llrid{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_05}: If @p action is
 *   @p{POK_ERROR_ACTION_WARM_START} and @p mode of the current partition is
 *   @p{POK_PARTITION_MODE_INIT_COLD}, @p take_fixed_action() shall call
 *   @p pok_partition_arinc_reset() with @p{POK_PARTITION_MODE_INIT_COLD} and
 *   then, if it returns, @p pok_assertion_fail() (@p unreachable()).
 *   @traced_from{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_02}
 * - @llrid{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_06}: If @p action is
 *   @p{POK_ERROR_ACTION_WARM_START} and @p mode of the current partition is not
 *   @p{POK_PARTITION_MODE_INIT_COLD}, @p take_fixed_action() shall call
 *   @p pok_partition_arinc_reset() with @p{POK_PARTITION_MODE_INIT_WARM} and
 *   then, if it returns, @p pok_assertion_fail() (@p unreachable()).
 *   @traced_from{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_05}
 * - @llrid{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_07}: If @p action is none of
 *   @p{POK_ERROR_ACTION_IGNORE}, @p{POK_ERROR_ACTION_IDLE},
 *   @p{POK_ERROR_ACTION_COLD_START} and @p{POK_ERROR_ACTION_WARM_START},
 *   @p take_fixed_action() shall call @p pok_assertion_fail() (@p
 *   unreachable()) without writing.
 *   @traced_from{HLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_07}
 *
 * @design
 * 1. If @p action is equal to @p{POK_ERROR_ACTION_COLD_START} or @p action is
 *    equal to @p{POK_ERROR_ACTION_WARM_START}:
 *    @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_01}
 *    1. Set @p part to @p{current_partition_arinc}.
 *    2. Call @p printf() with the arguments
 *       @p{"[KERNEL] Restarting partition %%s due to: %%s\n"},
 *       @p{part->base_part.name} and @p{get_error_description(error_id)}.
 *    3. Set @p{part->base_part.start_condition} to
 *       @p{POK_START_CONDITION_HM_PARTITION_RESTART}.
 * 2. Depending on @p{action}: @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_02},
 *    @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_03},
 *    @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_04},
 *    @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_05},
 *    @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_06},
 *    @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_07}
 *    1. Case @p{POK_ERROR_ACTION_IGNORE}:
 *       @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_02}
 *       1. Return.
 *    2. Case @p{POK_ERROR_ACTION_IDLE}:
 *       @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_03}
 *       1. Call @p pok_partition_arinc_idle().
 *       2. Use the macro @p unreachable().
 *       3. Leave the switch.
 *    3. Case @p{POK_ERROR_ACTION_COLD_START}:
 *       @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_04}
 *       1. Call @p pok_partition_arinc_reset() with the argument
 *          @p{POK_PARTITION_MODE_INIT_COLD}.
 *       2. Use the macro @p unreachable().
 *       3. Leave the switch.
 *    4. Case @p{POK_ERROR_ACTION_WARM_START}:
 *       @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_05},
 *       @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_06}
 *       1. If @p{current_partition_arinc->mode} is equal to
 *          @p{POK_PARTITION_MODE_INIT_COLD}:
 *          @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_05}
 *          1. Call @p pok_partition_arinc_reset() with the argument
 *             @p{POK_PARTITION_MODE_INIT_COLD}.
 *       2. Otherwise: @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_06}
 *          1. Call @p pok_partition_arinc_reset() with the argument
 *             @p{POK_PARTITION_MODE_INIT_WARM}.
 *       3. Use the macro @p unreachable().
 *       4. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_ERROR_ARINC_TAKE_FIXED_ACTION_07}
 *       1. Use the macro @p unreachable().
 *       2. Leave the switch.
 *
 * @calls
 * - get_error_description()
 * - printf()
 * - pok_partition_arinc_idle()
 * - pok_assertion_fail()
 * - pok_partition_arinc_reset()
 */
static void take_fixed_action(pok_error_action_t action, pok_error_id_t error_id)
{
    /*************Modified JB****************/
    //If the partition restarts, write the reason why
    if((action == POK_ERROR_ACTION_COLD_START)
       || (action == POK_ERROR_ACTION_WARM_START)){
        pok_partition_arinc_t* part = current_partition_arinc;
        (void) printf("[KERNEL] Restarting partition %s due to: %s\n",
                      part->base_part.name, get_error_description(error_id));

        // Reported by GET_PARTITION_STATUS after the restart.
        part->base_part.start_condition = POK_START_CONDITION_HM_PARTITION_RESTART;
    }
    /****************************************/

    switch (action) {
        case POK_ERROR_ACTION_IGNORE:
            // TODO not all kinds of errors can be ignored just like that
            return;
        case POK_ERROR_ACTION_IDLE:
            pok_partition_arinc_idle();
            unreachable();
            break;
        case POK_ERROR_ACTION_COLD_START:
            pok_partition_arinc_reset(POK_PARTITION_MODE_INIT_COLD);
            unreachable(); // pok_partition_arinc_reset() doesn't return.
            break;
        case POK_ERROR_ACTION_WARM_START:
            // A partition that hasn't completed a cold start restarts cold.
            if(current_partition_arinc->mode == POK_PARTITION_MODE_INIT_COLD) {
                pok_partition_arinc_reset(POK_PARTITION_MODE_INIT_COLD);
            } else {
                pok_partition_arinc_reset(POK_PARTITION_MODE_INIT_WARM);
            }
            unreachable();
            break;
        default:
            unreachable();
            break;
    }
}

/**
 * @funcname take_partition_action
 *
 * @description
 * Takes the action of the current partition's HM table for an error in a system
 * state.
 *
 * @params
 * @table
 * @row{system_state, pok_system_state_t, [in] The system state.}
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{action, pok_error_action_t, The action}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_TAKE_PARTITION_ACTION_01}:
 *   @p take_partition_action() shall take the action of the health monitoring
 *   table of the current partition for an error in a system state.
 *   @traced_from{SRQ_JET_HM_004, SRQ_JET_CFG_006, SRQ_JET_CFG_012}
 *   @traces_to{LLRQ_ERROR_ARINC_TAKE_PARTITION_ACTION_01}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_TAKE_PARTITION_ACTION_01}:
 *   @p take_partition_action() shall call @p take_fixed_action() with the
 *   table's action for the state and the error.
 *   @traced_from{HLRQ_ERROR_ARINC_TAKE_PARTITION_ACTION_01}
 *
 * @design
 * 1. Set @p action to @p{current_partition_arinc->partition_hm_table}
 *    @p{->actions[system_state][error_id]}.
 *    @llrref{LLRQ_ERROR_ARINC_TAKE_PARTITION_ACTION_01}
 * 2. Call @p take_fixed_action() with the arguments @p action and @p error_id.
 *    @llrref{LLRQ_ERROR_ARINC_TAKE_PARTITION_ACTION_01}
 *
 * @calls
 * - take_fixed_action()
 */
static void take_partition_action(pok_system_state_t system_state,
    pok_error_id_t error_id)
{
    pok_error_action_t action = current_partition_arinc->partition_hm_table
        ->actions[system_state][error_id];

    take_fixed_action(action, error_id);
}

/**
 * @funcname process_error_partition
 *
 * @description
 * Handles an error that arises in the partition. If the configuration makes it
 * an error of the module, the module handles it. A process-level error in user
 * code (NORMAL mode, with an error handler) is left to the error handler;
 * otherwise the partition HM table's action is taken (and repeated while
 * unrecoverable threads remain). For an exception, pok_raise_error() has asked
 * for the level of the module before: the answer is the same here.
 *
 * @params
 * @table
 * @row{system_state, pok_system_state_t, [in] USER, ERROR_HANDLER or OS_PART.}
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @endtable
 *
 * @return FALSE if the error handler must handle it, TRUE if it was handled.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{is_module_error, pok_bool_t, Whether the module has handled the error}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_01}: If an error that is
 *   not an error of the module arises in a user process, the partition selector
 *   selects the process level for it, and the partition is in @p{NORMAL} mode
 *   and has an error handler, @p process_error_partition() shall leave the
 *   error to the error handler and return @p{FALSE}.
 *   @traced_from{SRQ_JET_HM_005}
 *   @traces_to{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_01}
 * - @hlrid{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_02}: If an error that is
 *   not an error of the module arises in the error handler or in the operating
 *   system of the partition, or in a user process while the partition selector
 *   selects the partition level for it, the partition is not in @p{NORMAL} mode
 *   or it has no error handler, @p process_error_partition() shall take the
 *   action of the table of the partition for the error.
 *   @traced_from{SRQ_JET_HM_004, SRQ_JET_HM_012}
 *   @traces_to{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03}
 * - @hlrid{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03}: If, after the action
 *   of the partition or of the module, no process of the partition has an
 *   unrecoverable error, @p process_error_partition() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_05}
 * - @hlrid{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_04}: If, after the action
 *   of the partition or of the module, processes of the partition have
 *   unrecoverable errors, @p process_error_partition() shall take the action of
 *   the table of the partition for @p{POK_ERROR_ID_UNHANDLED_INT} again and
 *   again, without returning.
 *   @traced_from{SRQ_JET_HM_009}
 *   @traces_to{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_04}
 * - @hlrid{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_05}: If the system state of
 *   the error is none of the states of a user process, of the error handler and
 *   of the operating system of the partition, @p process_error_partition()
 *   shall stop the module with a fatal error.
 *   @traced_from{SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_02}
 * - @hlrid{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_06}: If the configuration
 *   makes an error in the system state in which it arises an error of the
 *   module, @p process_error_partition() shall leave it to the module, without
 *   the action of the table of the partition for it.
 *   @traced_from{SRQ_JET_HM_002, SRQ_JET_HM_003}
 *   @traces_to{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_06}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_01}: If
 *   @p pok_raise_error_by_partition() returns false for @p system_state and
 *   @p error_id, @p system_state is @p{POK_SYSTEM_STATE_USER} and, with
 *   @p{POK_NEEDS_ERROR_HANDLING}, @p pok_error_level_select() returns true for
 *   @p partition_hm_selector of the partition, @p system_state and
 *   @p error_id, @p mode is @p{POK_PARTITION_MODE_NORMAL} and @p thread_error
 *   is not NULL, @p process_error_partition() shall return @p{FALSE} without
 *   calling @p take_partition_action().
 *   @traced_from{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_01}
 * - @llrid{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_02}: If @p system_state is
 *   none of @p{POK_SYSTEM_STATE_USER}, @p{POK_SYSTEM_STATE_ERROR_HANDLER} (with
 *   @p{POK_NEEDS_ERROR_HANDLING}) and @p{POK_SYSTEM_STATE_OS_PART},
 *   @p process_error_partition() shall call @p pok_fatal() with
 *   @p{"Unexpected partition state while error"}.
 *   @traced_from{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_05}
 * - @llrid{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03}: If
 *   @p pok_raise_error_by_partition() returns false for @p system_state and
 *   @p error_id, and @p system_state is @p{POK_SYSTEM_STATE_USER} and
 *   @p pok_error_level_select() returns false, or @p mode is not
 *   @p{POK_PARTITION_MODE_NORMAL}, or @p thread_error is NULL, or
 *   @p system_state is @p{POK_SYSTEM_STATE_ERROR_HANDLER} or
 *   @p{POK_SYSTEM_STATE_OS_PART}, @p process_error_partition() shall call
 *   @p take_partition_action() once with @p system_state and @p error_id.
 *   @traced_from{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_02}
 * - @llrid{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_04}: If
 *   @p nthreads_unrecoverable of the partition is then not 0,
 *   @p process_error_partition() shall set it to 0 and call
 *   @p take_partition_action() with @p{POK_SYSTEM_STATE_OS_PART} and
 *   @p{POK_ERROR_ID_UNHANDLED_INT} again and again, without returning.
 *   @traced_from{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_04}
 * - @llrid{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_05}: If
 *   @p nthreads_unrecoverable of the partition is then 0,
 *   @p process_error_partition() shall return @p{TRUE}.
 *   @traced_from{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03}
 * - @llrid{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_06}: If
 *   @p pok_raise_error_by_partition() returns true for @p system_state and
 *   @p error_id, @p process_error_partition() shall not call
 *   @p take_partition_action() with them.
 *   @traced_from{HLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_06}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_01},
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03},
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_04},
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_05}
 * 2. Call @p pok_raise_error_by_partition() with the arguments
 *    @p system_state and @p error_id, and store the result in
 *    @p is_module_error.
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_01},
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03},
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_06}
 * 3. Depending on @p{system_state}:
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_01},
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_02},
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03}
 *    1. Case @p{POK_SYSTEM_STATE_USER}:
 *       @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_01},
 *       @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03}
 *       1. If @p{!is_module_error &&}
 *          @p{pok_error_level_select(part->partition_hm_selector,
 *          system_state,}
 *          @p{error_id) && (part->mode == POK_PARTITION_MODE_NORMAL) &&}
 *          @p{(part->thread_error != NULL)} holds:
 *          @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_01}
 *          1. Return @p{FALSE}.
 *       2. Leave the switch.
 *    2. Case @p{POK_SYSTEM_STATE_ERROR_HANDLER}:
 *       @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03}
 *       1. Leave the switch.
 *    3. Case @p{POK_SYSTEM_STATE_OS_PART}:
 *       @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03}
 *       1. Leave the switch.
 *    4. Otherwise (default):
 *       @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_02}
 *       1. Call @p pok_fatal() with the argument
 *          @p{"Unexpected partition state while error"}.
 *       2. Leave the switch.
 * 4. If @p is_module_error is false:
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03},
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_06}
 *    1. Call @p take_partition_action() with the arguments @p system_state and
 *       @p error_id. @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_03}
 * 5. If @p{part->nthreads_unrecoverable} is not equal to @p{0U}:
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_04},
 *    @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_05}
 *    1. Set @p{part->nthreads_unrecoverable} to @p 0.
 *       @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_04}
 *    2. While @p true is true:
 *       @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_04}
 *       1. Call @p take_partition_action() with the arguments
 *          @p{POK_SYSTEM_STATE_OS_PART} and @p{POK_ERROR_ID_UNHANDLED_INT}.
 * 6. Return @p{TRUE}. @llrref{LLRQ_ERROR_ARINC_PROCESS_ERROR_PARTITION_05}
 *
 * @calls
 * - pok_raise_error_by_partition()
 * - pok_error_level_select()
 * - pok_fatal()
 * - take_partition_action()
 */
static pok_bool_t process_error_partition(pok_system_state_t system_state,
    pok_error_id_t error_id)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    pok_bool_t is_module_error = pok_raise_error_by_partition(system_state,
        error_id);

    switch(system_state)
    {
    case POK_SYSTEM_STATE_USER:
#ifdef POK_NEEDS_ERROR_HANDLING
        if(!is_module_error
            && pok_error_level_select(part->partition_hm_selector,
                system_state, error_id)
            && (part->mode == POK_PARTITION_MODE_NORMAL)
            && (part->thread_error != NULL)) {
            return FALSE;
        }
#endif /* POK_NEEDS_ERROR_HANDLING */
        break;      // Processed at partition level, as below.
#ifdef POK_NEEDS_ERROR_HANDLING
    case POK_SYSTEM_STATE_ERROR_HANDLER: // This state can only be viewed with error handling enabled.
        break;
#endif /* POK_NEEDS_ERROR_HANDLING */
    case POK_SYSTEM_STATE_OS_PART:
        break;
    default:
        pok_fatal("Unexpected partition state while error");
        break;
    }

    if(!is_module_error) {
        take_partition_action(system_state, error_id);
    }

    if(part->nthreads_unrecoverable != 0U)
    {
        part->nthreads_unrecoverable = 0;
        while(true) {
            take_partition_action(POK_SYSTEM_STATE_OS_PART,
                POK_ERROR_ID_UNHANDLED_INT);
        }
    }

    return TRUE;
}

/**
 * @funcname thread_set_unrecoverable
 *
 * @description
 * Marks a thread as having an unrecoverable error, and counts it.
 *
 * @params
 * @table
 * @row{thread, pok_thread_t *, [in,out] The thread.}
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
 * - @hlrid{HLRQ_ERROR_ARINC_THREAD_SET_UNRECOVERABLE_01}:
 *   @p thread_set_unrecoverable() shall mark a process as having an error that
 *   the error handler cannot recover, once.
 *   @traced_from{SRQ_JET_HM_009}
 *   @traces_to{LLRQ_ERROR_ARINC_THREAD_SET_UNRECOVERABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_THREAD_SET_UNRECOVERABLE_01}: If and only if
 *   @p is_unrecoverable of @p thread is false, @p thread_set_unrecoverable()
 *   shall set it to @p{TRUE} and increment @p nthreads_unrecoverable of the
 *   partition.
 *   @traced_from{HLRQ_ERROR_ARINC_THREAD_SET_UNRECOVERABLE_01}
 *
 * @design
 * 1. If @p{thread->is_unrecoverable} is false:
 *    @llrref{LLRQ_ERROR_ARINC_THREAD_SET_UNRECOVERABLE_01}
 *    1. Set @p{thread->is_unrecoverable} to @p{TRUE}.
 *    2. Increment @p{current_partition_arinc->nthreads_unrecoverable}.
 *
 * @calls
 * None.
 */
static void thread_set_unrecoverable(pok_thread_t* thread)
{
    if(!thread->is_unrecoverable)
    {
        thread->is_unrecoverable = TRUE;
        current_partition_arinc->nthreads_unrecoverable++;
    }
}

#ifdef POK_NEEDS_ERROR_HANDLING

/**
 * @funcname thread_add_error_bit
 *
 * @description
 * Adds an error of a thread for the error handler: sets its bit and puts the
 * thread in the partition's error list (the error handler then runs).
 *
 * @params
 * @table
 * @row{thread, pok_thread_t *, [in,out] The thread.}
 * @row{bit, pok_thread_error_bits_t, [in] The error bit (not set yet).}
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
 * - @hlrid{HLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_01}: @p thread_add_error_bit()
 *   shall record an error of a process in the error bits of the process.
 *   @traced_from{SRQ_JET_HM_005}
 *   @traces_to{LLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_01}
 * - @hlrid{HLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_02}: @p thread_add_error_bit()
 *   shall add a process without recorded errors to the processes that the error
 *   handler handles, and make the partition schedule again.
 *   @traced_from{SRQ_JET_HM_005}
 *   @traces_to{LLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_02}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_01}: @p thread_add_error_bit()
 *   shall set @p bit in @p error_bits of @p thread.
 *   @traced_from{HLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_01}
 * - @llrid{LLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_02}: If and only if
 *   @p list_empty() returns true for @p error_elem of @p thread,
 *   @p thread_add_error_bit() shall add it at the end of @p error_list of the
 *   partition with @p list_add_tail() and call @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_02}
 *
 * @design
 * 1. Set the bits @p bit in @p{thread->error_bits}.
 *    @llrref{LLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_01}
 * 2. If @p{list_empty(&thread->error_elem)} is true:
 *    @llrref{LLRQ_ERROR_ARINC_THREAD_ADD_ERROR_BIT_02}
 *    1. Call @p list_add_tail() with the arguments the address of
 *       @p{thread->error_elem} and the address of
 *       @p{current_partition_arinc->error_list}.
 *    2. Call @p pok_sched_local_invalidate().
 *
 * @calls
 * - list_empty()
 * - list_add_tail()
 * - pok_sched_local_invalidate()
 */
static void thread_add_error_bit(pok_thread_t* thread,
    pok_thread_error_bits_t bit)
{
    assert((thread->error_bits & bit) == 0U);

    thread->error_bits |= bit;

    if(list_empty(&thread->error_elem))
    {
        list_add_tail(&thread->error_elem, &current_partition_arinc->error_list);
        pok_sched_local_invalidate();
    }
}

/**
 * @funcname thread_clear_error_bit
 *
 * @description
 * Clears an error bit of a thread; without errors left it leaves the error
 * list.
 *
 * @params
 * @table
 * @row{thread, pok_thread_t *, [in,out] The thread.}
 * @row{bit, pok_thread_error_bits_t, [in] The error bit (set).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_THREAD_CLEAR_ERROR_BIT_01}:
 *   @p thread_clear_error_bit() shall remove an error of a process that the
 *   error handler took, and take the process out of the list when it has no
 *   error left.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_THREAD_CLEAR_ERROR_BIT_01,
 *     LLRQ_ERROR_ARINC_THREAD_CLEAR_ERROR_BIT_02}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_THREAD_CLEAR_ERROR_BIT_01}:
 *   @p thread_clear_error_bit() shall subtract @p bit from @p error_bits of
 *   @p thread.
 *   @traced_from{HLRQ_ERROR_ARINC_THREAD_CLEAR_ERROR_BIT_01}
 * - @llrid{LLRQ_ERROR_ARINC_THREAD_CLEAR_ERROR_BIT_02}: If and only if
 *   @p error_bits is then 0, @p thread_clear_error_bit() shall call
 *   @p list_del_init() for @p error_elem of @p thread.
 *   @traced_from{HLRQ_ERROR_ARINC_THREAD_CLEAR_ERROR_BIT_01}
 *
 * @design
 * 1. Subtract @p bit from @p{thread->error_bits}.
 *    @llrref{LLRQ_ERROR_ARINC_THREAD_CLEAR_ERROR_BIT_01}
 * 2. If @p{thread->error_bits} is equal to @p{0U}:
 *    @llrref{LLRQ_ERROR_ARINC_THREAD_CLEAR_ERROR_BIT_02}
 *    1. Call @p list_del_init() with the address of @p{thread->error_elem}.
 *
 * @calls
 * - list_del_init()
 */
static void thread_clear_error_bit(pok_thread_t* thread,
    pok_thread_error_bits_t bit)
{
    assert((thread->error_bits & bit) == bit);
    assert(!list_empty(&thread->error_elem));

    thread->error_bits -= bit;

    if(thread->error_bits == 0U)
    {
        list_del_init(&thread->error_elem);
    }
}


/**
 * @funcname thread_emit_sync_error
 *
 * @description
 * Reports a synchronous error of a thread to the error handler, with the failed
 * address.
 *
 * @params
 * @table
 * @row{thread, pok_thread_t *, [in,out] The thread.}
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @row{failed_addr, void * JET_USER, [in] The faulting address, or NULL.}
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
 * - @hlrid{HLRQ_ERROR_ARINC_THREAD_EMIT_SYNC_ERROR_01}:
 *   @p thread_emit_sync_error() shall record a synchronous error of a process
 *   with the failed address for the error handler.
 *   @traced_from{SRQ_JET_HM_005, SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_THREAD_EMIT_SYNC_ERROR_01}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_THREAD_EMIT_SYNC_ERROR_01}:
 *   @p thread_emit_sync_error() shall store the error ID and the address in the
 *   partition and set @p{POK_THREAD_ERROR_BIT_SYNC} with
 *   @p thread_add_error_bit().
 *   @traced_from{HLRQ_ERROR_ARINC_THREAD_EMIT_SYNC_ERROR_01}
 *
 * @design
 * 1. Set @p{current_partition_arinc->sync_error} to @p error_id.
 *    @llrref{LLRQ_ERROR_ARINC_THREAD_EMIT_SYNC_ERROR_01}
 * 2. Set @p{current_partition_arinc->sync_error_failed_addr} to @p failed_addr.
 *    @llrref{LLRQ_ERROR_ARINC_THREAD_EMIT_SYNC_ERROR_01}
 * 3. Call @p thread_add_error_bit() with the arguments @p thread and
 *    @p{POK_THREAD_ERROR_BIT_SYNC}.
 *    @llrref{LLRQ_ERROR_ARINC_THREAD_EMIT_SYNC_ERROR_01}
 *
 * @calls
 * - thread_add_error_bit()
 */
static void thread_emit_sync_error(pok_thread_t* thread,
    pok_error_id_t error_id, void* JET_USER failed_addr)
{
    current_partition_arinc->sync_error = error_id;
    current_partition_arinc->sync_error_failed_addr = failed_addr;

    thread_add_error_bit(thread, POK_THREAD_ERROR_BIT_SYNC);
}

#endif /* POK_NEEDS_ERROR_HANDLING */

/**
 * @funcname pok_partition_arinc_process_error
 *
 * @description
 * The error processing operation of ARINC 653 partitions: handles the error at
 * the partition level, or reports it to the error handler as a synchronous
 * error of the current thread.
 *
 * @params
 * @table
 * @row{partition_state, pok_system_state_t, [in] The system state.}
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @row{preempt_local_disabled_old, pok_bool_t, [in] Whether local preemption
 *   was disabled (not used).}
 * @row{failed_address, void *, [in] The faulting address, if any.}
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
 * - @hlrid{HLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_01}:
 *   @p pok_partition_arinc_process_error() shall handle an error of an ARINC
 *   653 partition: at the partition level, or as a synchronous error of the
 *   current process for the error handler.
 *   @traced_from{SRQ_JET_HM_004, SRQ_JET_HM_005, SRQ_JET_HM_012}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_01,
 *     LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_02}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_01}: If
 *   @p process_error_partition() returns true for @p partition_state and
 *   @p error_id, @p pok_partition_arinc_process_error() shall return without
 *   calling @p thread_emit_sync_error().
 *   @traced_from{HLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_02}: If
 *   @p process_error_partition() returns false,
 *   @p pok_partition_arinc_process_error() shall call, with
 *   @p{POK_NEEDS_ERROR_HANDLING}, @p pok_preemption_local_disable(), then
 *   @p thread_emit_sync_error() with @p thread_current of the partition,
 *   @p error_id and @p failed_address, and then
 *   @p pok_preemption_local_enable().
 *   @traced_from{HLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_02}
 * 2. If @p{process_error_partition(partition_state, error_id)} is true:
 *    @llrref{LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_01},
 *    @llrref{LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_02}
 *    1. Return.
 * 3. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_02}
 * 4. Call @p thread_emit_sync_error() with the arguments
 *    @p{part->thread_current}, @p error_id and
 *    @p{(JET_USER void*)failed_address}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_02}
 * 5. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_ERROR_ARINC_POK_PARTITION_ARINC_PROCESS_ERROR_02}
 *
 * @calls
 * - process_error_partition()
 * - pok_preemption_local_disable()
 * - thread_emit_sync_error()
 * - pok_preemption_local_enable()
 */
void pok_partition_arinc_process_error(
    pok_system_state_t partition_state,
    pok_error_id_t error_id,
    pok_bool_t preempt_local_disabled_old,
    void* failed_address)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    // TODO: Take into account `preempt_local_disabled_old`
    (void) preempt_local_disabled_old;

    if(process_error_partition(partition_state, error_id)) {
        return;
    }

#ifdef POK_NEEDS_ERROR_HANDLING

    assert(partition_state == POK_SYSTEM_STATE_USER);
    assert(part->thread_current != part->thread_error);

    pok_preemption_local_disable();

    thread_emit_sync_error(part->thread_current, error_id,
                           (JET_USER void*)failed_address);

    pok_preemption_local_enable();
#else
    assert(FALSE); // Unreachable
#endif /* POK_NEEDS_ERROR_HANDLING */
}

/**
 * @funcname pok_thread_emit_deadline_missed
 *
 * @description
 * Reports a missed deadline of a thread: handled at the level of the module or
 * of the partition, or by the error handler.
 *
 * @params
 * @table
 * @row{thread, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_01}:
 *   @p pok_thread_emit_deadline_missed() shall report that a process missed its
 *   deadline, at the level of the module or of the partition or to the error
 *   handler.
 *   @traced_from{SRQ_JET_THR_012, SRQ_JET_HM_005, SRQ_JET_HM_012}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_01,
 *     LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_02}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_01}: If
 *   @p process_error_partition() returns true for @p{POK_SYSTEM_STATE_USER} and
 *   @p{POK_ERROR_ID_DEADLINE_MISSED}, @p pok_thread_emit_deadline_missed()
 *   shall return without calling @p thread_add_error_bit().
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_02}: If
 *   @p process_error_partition() returns false,
 *   @p pok_thread_emit_deadline_missed() shall call @p thread_add_error_bit()
 *   with @p thread and @p{POK_THREAD_ERROR_BIT_DEADLINE} (with
 *   @p{POK_NEEDS_ERROR_HANDLING}).
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_01}
 *
 * @design
 * 1. If @p{process_error_partition(POK_SYSTEM_STATE_USER,}
 *    @p{POK_ERROR_ID_DEADLINE_MISSED)} is true:
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_01},
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_02}
 *    1. Return.
 * 2. Call @p thread_add_error_bit() with the arguments @p thread and
 *    @p{POK_THREAD_ERROR_BIT_DEADLINE}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_MISSED_02}
 *
 * @calls
 * - process_error_partition()
 * - thread_add_error_bit()
 */
void pok_thread_emit_deadline_missed(pok_thread_t* thread)
{
    if(process_error_partition(POK_SYSTEM_STATE_USER,
        POK_ERROR_ID_DEADLINE_MISSED)) {
        return;
    }

#ifdef POK_NEEDS_ERROR_HANDLING
    thread_add_error_bit(thread, POK_THREAD_ERROR_BIT_DEADLINE);
#else
    assert(FALSE); // Unreachable
#endif /* POK_NEEDS_ERROR_HANDLING */
}

/**
 * @funcname pok_thread_emit_deadline_oor
 *
 * @description
 * Reports a deadline out of range of a thread (an unrecoverable illegal
 * request): handled at the level of the module or of the partition, or by the
 * error handler.
 *
 * @params
 * @table
 * @row{thread, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_01}:
 *   @p pok_thread_emit_deadline_oor() shall report a deadline of a process out
 *   of range as an unrecoverable illegal request, at the level of the module or
 *   of the partition or to the error handler.
 *   @traced_from{SRQ_JET_HM_005, SRQ_JET_HM_012, SRQ_JET_HM_009}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_01,
 *     LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_02,
 *     LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_03}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_01}:
 *   @p pok_thread_emit_deadline_oor() shall first call
 *   @p thread_set_unrecoverable() with @p thread.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_02}: If
 *   @p process_error_partition() returns true for @p{POK_SYSTEM_STATE_USER} and
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST}, @p pok_thread_emit_deadline_oor() shall
 *   return without calling @p thread_add_error_bit().
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_03}: If
 *   @p process_error_partition() returns false,
 *   @p pok_thread_emit_deadline_oor() shall call @p thread_add_error_bit() with
 *   @p thread and @p{POK_THREAD_ERROR_BIT_DEADLINE_OOR} (with
 *   @p{POK_NEEDS_ERROR_HANDLING}).
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_01}
 *
 * @design
 * 1. Call @p thread_set_unrecoverable() with the argument @p thread.
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_01}
 * 2. If @p{process_error_partition(POK_SYSTEM_STATE_USER,}
 *    @p{POK_ERROR_ID_ILLEGAL_REQUEST)} is true:
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_02},
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_03}
 *    1. Return.
 * 3. Call @p thread_add_error_bit() with the arguments @p thread and
 *    @p{POK_THREAD_ERROR_BIT_DEADLINE_OOR}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_DEADLINE_OOR_03}
 *
 * @calls
 * - thread_set_unrecoverable()
 * - process_error_partition()
 * - thread_add_error_bit()
 */
void pok_thread_emit_deadline_oor(pok_thread_t* thread)
{
    thread_set_unrecoverable(thread);

    if(process_error_partition(POK_SYSTEM_STATE_USER,
        POK_ERROR_ID_ILLEGAL_REQUEST)) {
        return;
    }

#ifdef POK_NEEDS_ERROR_HANDLING
    thread_add_error_bit(thread, POK_THREAD_ERROR_BIT_DEADLINE_OOR);
#else
    assert(FALSE); // Unreachable
#endif /* POK_NEEDS_ERROR_HANDLING */
}

/**
 * @funcname pok_thread_emit_os_error
 *
 * @description
 * Reports data that the partition gave the kernel and that a check of the
 * kernel refuses (the shared data of a thread, a critical section, a wait
 * queue): an illegal request of a thread, handled at the level of the module or
 * of the partition, or by the error handler. Called with or without local
 * preemption disabled.
 *
 * @params
 * @table
 * @row{thread, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{local_enabled, pok_bool_t, Whether local preemption was enabled}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{state, pok_system_state_t, The system state of the error}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01}: If the process is the
 *   error handler of its partition, @p pok_thread_emit_os_error() shall report
 *   the error @p{POK_ERROR_ID_ILLEGAL_REQUEST} to the error processing of the
 *   partition in the state of the error handler.
 *   @traced_from{SRQ_JET_HM_001, SRQ_JET_HM_005, SRQ_JET_HM_012}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01,
 *     LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_02}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_02}: If the process is not
 *   the error handler of its partition, @p pok_thread_emit_os_error() shall
 *   report the error @p{POK_ERROR_ID_ILLEGAL_REQUEST} to the error processing
 *   of the partition in the state of a user process.
 *   @traced_from{SRQ_JET_HM_001, SRQ_JET_HM_012}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01,
 *     LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_03}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_03}: If the error
 *   processing of the partition leaves the error to the error handler,
 *   @p pok_thread_emit_os_error() shall give it to the error handler as an
 *   error of the process.
 *   @traced_from{SRQ_JET_HM_005}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_04}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_04}: If the error
 *   processing of the partition handles the error,
 *   @p pok_thread_emit_os_error() shall not give it to the error handler.
 *   @traced_from{SRQ_JET_HM_012}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_05}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01}: If and only if
 *   @p preempt_local_disabled of the current partition is false,
 *   @p pok_thread_emit_os_error() shall call @p pok_preemption_local_disable()
 *   once before it processes the error and @p pok_preemption_local_enable()
 *   once after.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01,
 *     HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_02}
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_02}: If @p thread is
 *   @p thread_error of the partition, @p pok_thread_emit_os_error() shall call
 *   @p process_error_partition() once with @p{POK_SYSTEM_STATE_ERROR_HANDLER}
 *   and @p{POK_ERROR_ID_ILLEGAL_REQUEST}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_03}: If @p thread is not
 *   @p thread_error of the partition, @p pok_thread_emit_os_error() shall call
 *   @p process_error_partition() once with @p{POK_SYSTEM_STATE_USER} and
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_02}
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_04}: If
 *   @p process_error_partition() returns false, @p pok_thread_emit_os_error()
 *   shall call @p thread_emit_sync_error() once with @p thread,
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} and NULL.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_03}
 * - @llrid{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_05}: If
 *   @p process_error_partition() returns true, @p pok_thread_emit_os_error()
 *   shall not call @p thread_emit_sync_error().
 *   @traced_from{HLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_04}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01},
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_02},
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_03}
 * 2. Set @p local_enabled to @p{!part->base_part.preempt_local_disabled}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01}
 * 3. Set @p state to @p{POK_SYSTEM_STATE_USER}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_03}
 * 4. If @p local_enabled is true:
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01}
 *    1. Call @p pok_preemption_local_disable().
 * 5. If @p thread is equal to @p{part->thread_error}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_02},
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_03}
 *    1. Set @p state to @p{POK_SYSTEM_STATE_ERROR_HANDLER}.
 * 6. If @p{process_error_partition(state, POK_ERROR_ID_ILLEGAL_REQUEST)} is
 *    false: @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_02},
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_04},
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_05}
 *    1. Call @p thread_emit_sync_error() with the arguments @p thread,
 *       @p{POK_ERROR_ID_ILLEGAL_REQUEST} and @p NULL.
 *       @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_04}
 * 7. If @p local_enabled is true:
 *    @llrref{LLRQ_ERROR_ARINC_POK_THREAD_EMIT_OS_ERROR_01}
 *    1. Call @p pok_preemption_local_enable().
 *
 * @calls
 * - pok_preemption_local_disable()
 * - process_error_partition()
 * - thread_emit_sync_error()
 * - pok_preemption_local_enable()
 */
void pok_thread_emit_os_error(pok_thread_t* thread)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    // The error is processed with local preemption disabled.
    pok_bool_t local_enabled = !part->base_part.preempt_local_disabled;
    pok_system_state_t state = POK_SYSTEM_STATE_USER;

    if(local_enabled) {
        pok_preemption_local_disable();
    }

#ifdef POK_NEEDS_ERROR_HANDLING
    if(thread == part->thread_error) {
        state = POK_SYSTEM_STATE_ERROR_HANDLER;
    }
#endif /* POK_NEEDS_ERROR_HANDLING */

    if(!process_error_partition(state, POK_ERROR_ID_ILLEGAL_REQUEST)) {
#ifdef POK_NEEDS_ERROR_HANDLING
        thread_emit_sync_error(thread, POK_ERROR_ID_ILLEGAL_REQUEST, NULL);
#endif /* POK_NEEDS_ERROR_HANDLING */
    }

    if(local_enabled) {
        pok_preemption_local_enable();
    }
}

#ifdef POK_NEEDS_ERROR_HANDLING
/**
 * @funcname pok_error_raise_application_error
 *
 * @description
 * Raises an application error with a message (RAISE_APPLICATION_ERROR): handled
 * at the level of the module or of the partition, or by the error handler, which
 * gets the message.
 *
 * @params
 * @table
 * @row{msg, const char * JET_USER, [in] Partition address of the message.}
 * @row{msg_size, size_t, [in] The message's size.}
 * @endtable
 *
 * @return EOK; EINVAL for a message too long;
 *         EFAULT for a bad address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_msg, const char *, Kernel address of the message, or ""}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{partition_state, pok_system_state_t, ERROR_HANDLER in the error handler,
 *   USER otherwise}
 * @row{thread, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_01}: If
 *   @p msg_size is at most @p{POK_ERROR_MAX_MSG_SIZE} and the partition may
 *   read @p msg_size bytes at @p msg, @p pok_error_raise_application_error()
 *   shall report the error @p{POK_ERROR_ID_APPLICATION_ERROR} of the current
 *   process to the error processing of the partition.
 *   @traced_from{SRQ_JET_HM_008, SRQ_JET_HM_012}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_03,
 *     LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_04}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_02}: If the error
 *   processing of the partition leaves the application error to the error
 *   handler, @p pok_error_raise_application_error() shall give it to the error
 *   handler with the message and return @p{EOK}.
 *   @traced_from{SRQ_JET_HM_008, SRQ_JET_HM_005}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_03}: If
 *   @p msg_size is greater than @p{POK_ERROR_MAX_MSG_SIZE},
 *   @p pok_error_raise_application_error() shall return @p{EINVAL}
 *   without raising an error.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_01}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_04}: If the error
 *   processing of the partition handles the application error,
 *   @p pok_error_raise_application_error() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_HM_008}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_05}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_05}: If
 *   @p msg_size is from 1 to @p{POK_ERROR_MAX_MSG_SIZE} and the partition may
 *   not read @p msg_size bytes at @p msg,
 *   @p pok_error_raise_application_error() shall return @p{EFAULT}
 *   without raising an error.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_02}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_01}: If
 *   @p msg_size is greater than @p{POK_ERROR_MAX_MSG_SIZE},
 *   @p pok_error_raise_application_error() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_03}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_02}: If
 *   @p msg_size is greater than 0 and not greater than
 *   @p{POK_ERROR_MAX_MSG_SIZE} and @p jet_user_to_kernel_ro() returns NULL for
 *   @p msg and @p msg_size, @p pok_error_raise_application_error() shall return
 *   @p{EFAULT}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_05}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_03}: If the
 *   message passes these checks and @p thread_current of the partition is
 *   @p thread_error, @p pok_error_raise_application_error() shall call
 *   @p process_error_partition() once with @p{POK_SYSTEM_STATE_ERROR_HANDLER}
 *   and @p{POK_ERROR_ID_APPLICATION_ERROR}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_04}: If the
 *   message passes these checks and @p thread_current is not @p thread_error,
 *   @p pok_error_raise_application_error() shall call
 *   @p process_error_partition() once with @p{POK_SYSTEM_STATE_USER} and
 *   @p{POK_ERROR_ID_APPLICATION_ERROR}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_05}: If
 *   @p process_error_partition() returns true,
 *   @p pok_error_raise_application_error() shall return @p{EOK}
 *   without calling @p thread_emit_sync_error().
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_04}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}: If
 *   @p process_error_partition() returns false,
 *   @p pok_error_raise_application_error() shall set @p wait_buffer.src of
 *   @p thread_current to the kernel address of the message (@p{""} if
 *   @p msg_size is 0) and its @p wait_len to @p msg_size, call
 *   @p pok_preemption_local_disable(), @p thread_emit_sync_error() with the
 *   thread, @p{POK_ERROR_ID_APPLICATION_ERROR} and NULL, and
 *   @p pok_preemption_local_enable(), and return @p{EOK}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_04},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 * 2. Set @p thread to @p{part->thread_current}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_04},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 * 3. If @p msg_size is greater than @p{POK_ERROR_MAX_MSG_SIZE}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_01}
 *    1. Return @p{EINVAL}.
 * 4. If @p msg_size is greater than @p{0U}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_02},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 *    1. Call @p jet_user_to_kernel_ro() with the arguments @p msg and
 *       @p msg_size, and store the result in @p k_msg.
 *    2. If @p k_msg is NULL:
 *       @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_02}
 *       1. Return @p{EFAULT}.
 * 5. Otherwise: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 *    1. Set @p k_msg to @p{""}.
 * 6. If @p thread is equal to @p{part->thread_error}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_03}
 *    1. Set @p partition_state to @p{POK_SYSTEM_STATE_ERROR_HANDLER}.
 * 7. Otherwise: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_04}
 *    1. Set @p partition_state to @p{POK_SYSTEM_STATE_USER}.
 * 8. If @p{process_error_partition(partition_state,}
 *    @p{POK_ERROR_ID_APPLICATION_ERROR)} is true:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_05},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 *    1. Return @p{EOK}.
 *       @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_05}
 * 9. Set @p{thread->wait_buffer.src} to @p k_msg.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 * 10. Set @p{thread->wait_len} to @p msg_size.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 * 11. Call @p pok_preemption_local_disable().
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 * 12. Call @p thread_emit_sync_error() with the arguments @p thread,
 *     @p{POK_ERROR_ID_APPLICATION_ERROR} and @p NULL.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 * 13. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 * 14. Return @p{EOK}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_APPLICATION_ERROR_06}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - process_error_partition()
 * - pok_preemption_local_disable()
 * - thread_emit_sync_error()
 * - pok_preemption_local_enable()
 */
int32_t pok_error_raise_application_error (const char* JET_USER msg,
                                             size_t msg_size)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* thread = part->thread_current;

    pok_system_state_t partition_state;
    const char* JET_KUSER k_msg;

    if (msg_size > POK_ERROR_MAX_MSG_SIZE) {
        return EINVAL;
    }

    if (msg_size > 0U) {
        k_msg = jet_user_to_kernel_ro(msg, msg_size);
        if (k_msg == NULL) {
            return EFAULT;
        }
    } else {
        // An empty message is valid; GET_ERROR_STATUS reports LENGTH 0.
        k_msg = "";
    }

    if(thread == part->thread_error)
    {
        partition_state = POK_SYSTEM_STATE_ERROR_HANDLER;
    }
    else
    {
        partition_state = POK_SYSTEM_STATE_USER;
    }

    if(process_error_partition(partition_state,
                               POK_ERROR_ID_APPLICATION_ERROR)) {
        return EOK;
    }

    assert(part->thread_error != NULL);
    assert(part->thread_current != part->thread_error);

    thread->wait_buffer.src = k_msg;
    thread->wait_len = msg_size;

    pok_preemption_local_disable();

    thread_emit_sync_error(thread, POK_ERROR_ID_APPLICATION_ERROR, NULL);

    pok_preemption_local_enable();

    return EOK;
}

/**
 * @funcname pok_error_report_application_message
 *
 * @description
 * Writes an application message to the console, with the partition's name
 * (REPORT_APPLICATION_MESSAGE).
 *
 * @params
 * @table
 * @row{msg, const char * JET_USER, [in] Partition address of the message.}
 * @row{msg_size, size_t, [in] The message's size.}
 * @endtable
 *
 * @return EOK; EINVAL for a message too long;
 *         EFAULT for a bad address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{line, char[CONS_WRITE_SIZE], The line for the console}
 * @row{k_msg, const char *, Kernel address of the message}
 * @row{length, size_t, The number of characters in the line}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_01}: If
 *   @p msg_size is at most @p{POK_ERROR_MAX_MSG_SIZE} and the partition may
 *   read @p msg_size bytes at @p msg, @p pok_error_report_application_message()
 *   shall write the message on the console after the name of the partition, as
 *   one line, and return @p{EOK}.
 *   @traced_from{SRQ_JET_HM_008, SRQ_JET_CONS_001, SRQ_JET_CONS_008}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03,
 *     LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_02}: If
 *   @p msg_size is greater than @p{POK_ERROR_MAX_MSG_SIZE},
 *   @p pok_error_report_application_message() shall return @p{EINVAL}
 *   without writing.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_01}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03}: If
 *   @p msg_size is from 1 to @p{POK_ERROR_MAX_MSG_SIZE} and the partition may
 *   not read @p msg_size bytes at @p msg,
 *   @p pok_error_report_application_message() shall return @p{EFAULT}
 *   without writing.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_02}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_01}: If
 *   @p msg_size is greater than @p{POK_ERROR_MAX_MSG_SIZE},
 *   @p pok_error_report_application_message() shall return @p{EINVAL}
 *   without writing.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_02}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_02}: If
 *   @p msg_size is greater than 0 and not greater than
 *   @p{POK_ERROR_MAX_MSG_SIZE} and @p jet_user_to_kernel_ro() returns NULL for
 *   @p msg and @p msg_size, @p pok_error_report_application_message() shall
 *   return @p{EFAULT} without writing.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03}: If
 *   @p msg_size is 0, @p pok_error_report_application_message() shall call
 *   @p jet_console_write_partition() once with the text
 *   @p{"[HM] Application message from partition <name>: \n"} and its length,
 *   with @p name of the base partition for @p{<name>}, and return @p{EOK},
 *   without calling @p jet_user_to_kernel_ro().
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}: If
 *   @p msg_size is greater than 0 and not greater than
 *   @p{POK_ERROR_MAX_MSG_SIZE} and @p jet_user_to_kernel_ro() returns an
 *   address, @p pok_error_report_application_message() shall write the same
 *   text in the same way, with the @p msg_size bytes at that address between
 *   @p{": "} and @p{"\n"}, and return @p{EOK}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_01}
 *
 * @design
 * 1. Set @p k_msg to @p NULL.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03}
 * 2. If @p msg_size is greater than @p{POK_ERROR_MAX_MSG_SIZE}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_01}
 *    1. Return @p{EINVAL}.
 * 3. If @p msg_size is greater than @p{0U}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_02},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 *    1. Call @p jet_user_to_kernel_ro() with the arguments @p msg and
 *       @p msg_size, and store the result in @p k_msg.
 *    2. If @p k_msg is NULL:
 *       @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_02}
 *       1. Return @p{EFAULT}.
 * 4. Call @p snprintf() with the arguments @p line, @p{sizeof(line)},
 *    @p{"[HM] Application message from partition %%s: "} and
 *    @p{current_partition_arinc->base_part.name}, and store the result in
 *    @p length.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 * 5. If @p msg_size is greater than @p{0U}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 *    1. Call @p memcpy() with the arguments the address of @p{line[length]},
 *       @p k_msg and @p msg_size.
 *       @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 *    2. Add @p msg_size to @p length.
 *       @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 * 6. Set @p{line[length]} to @p{'\n'}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 * 7. Increment @p length.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 * 8. Call @p jet_console_write_partition() with the arguments @p line and
 *    @p length.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 * 9. Return @p{EOK}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_REPORT_APPLICATION_MESSAGE_04}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - snprintf()
 * - memcpy()
 * - jet_console_write_partition()
 */
int32_t pok_error_report_application_message (const char* JET_USER msg,
                                                size_t msg_size)
{
    char line[CONS_WRITE_SIZE];
    const char* JET_KUSER k_msg = NULL;
    size_t length;

    if (msg_size > POK_ERROR_MAX_MSG_SIZE) {
        return EINVAL;
    }

    // An empty message is valid; don't touch user memory for it.
    if (msg_size > 0U) {
        k_msg = jet_user_to_kernel_ro(msg, msg_size);
        if (k_msg == NULL) {
            return EFAULT;
        }
    }

    // One text, so that it stays on one line even if other partitions print.
    length = (size_t) snprintf(line, sizeof(line),
        "[HM] Application message from partition %s: ",
        current_partition_arinc->base_part.name);
    if (msg_size > 0U) {
        (void) memcpy(&line[length], k_msg, msg_size);
        length += msg_size;
    }
    line[length] = '\n';
    length++;
    jet_console_write_partition(line, length);

    return EOK;
}

/**
 * @funcname pok_error_raise_os_error
 *
 * @description
 * Raises an error found by the partition's OS code: writes its message to the
 * console and handles an application error at the level of the partition, or of
 * the module if the configuration says so (an unhandled error if that doesn't
 * end it).
 *
 * @params
 * @table
 * @row{msg, const char * JET_USER, [in] Partition address of the message.}
 * @row{msg_size, size_t, [in] The message's size.}
 * @endtable
 *
 * @return EOK if the error was handled.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_msg, const char *, Kernel address of the message}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_01}: If @p msg_size is not
 *   0 and the partition may read @p msg_size bytes at @p msg,
 *   @p pok_error_raise_os_error() shall write the message on the console.
 *   @traced_from{SRQ_JET_HM_008}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_01}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_02}: If the error
 *   processing of the partition handles the error as an application error of
 *   the operating system of the partition, @p pok_error_raise_os_error() shall
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_HM_008, SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_03}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_03}: If the error
 *   processing of the partition does not handle the application error,
 *   @p pok_error_raise_os_error() shall report the error
 *   @p{POK_ERROR_ID_UNHANDLED_INT} at the partition level again and again,
 *   without returning.
 *   @traced_from{SRQ_JET_HM_004}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_04}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_04}: If @p msg_size is 0
 *   or the partition may not read @p msg_size bytes at @p msg,
 *   @p pok_error_raise_os_error() shall write nothing on the console.
 *   @traced_from{SRQ_JET_HM_008}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_02}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_01}: If @p msg_size is not
 *   0 and @p jet_user_to_kernel_ro() returns an address for @p msg and
 *   @p msg_size, @p pok_error_raise_os_error() shall call
 *   @p jet_console_write_partition() once with that address and @p msg_size.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_01}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_02}: If @p msg_size is 0,
 *   or @p jet_user_to_kernel_ro() returns NULL, @p pok_error_raise_os_error()
 *   shall not call @p jet_console_write_partition().
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_04}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_03}: If
 *   @p process_error_partition() then returns true for
 *   @p{POK_SYSTEM_STATE_OS_PART} and @p{POK_ERROR_ID_APPLICATION_ERROR},
 *   @p pok_error_raise_os_error() shall return @p{EOK}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_02}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_04}: If
 *   @p process_error_partition() returns false, @p pok_error_raise_os_error()
 *   shall call @p process_error_partition() with @p{POK_SYSTEM_STATE_OS_PART}
 *   and @p{POK_ERROR_ID_UNHANDLED_INT} again and again, without returning.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_03}
 *
 * @design
 * 1. If @p msg_size is equal to @p{0U}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_01},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_02}
 *    1. Go to the label @p out.
 *       @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_02}
 * 2. Call @p jet_user_to_kernel_ro() with the arguments @p msg and @p msg_size,
 *    and store the result in @p k_msg.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_01},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_02}
 * 3. If @p k_msg is NULL:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_01},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_02}
 *    1. Go to the label @p out.
 *       @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_02}
 * 4. Call @p jet_console_write_partition() with the arguments @p k_msg and
 *    @p msg_size. @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_01}
 * 5. Label @p{out}: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_04}
 * 6. If @p{process_error_partition(POK_SYSTEM_STATE_OS_PART,}
 *    @p{POK_ERROR_ID_APPLICATION_ERROR)} is true:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_04}
 *    1. Return @p{EOK}.
 *       @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_03}
 * 7. While @p true is true:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_RAISE_OS_ERROR_04}
 *    1. Call @p process_error_partition() with the arguments
 *       @p{POK_SYSTEM_STATE_OS_PART} and @p{POK_ERROR_ID_UNHANDLED_INT}.
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_console_write_partition()
 * - process_error_partition()
 */
int32_t pok_error_raise_os_error (const char* JET_USER msg, size_t msg_size)
{
    const char* JET_KUSER k_msg;

    if (msg_size == 0U) {
        goto out; // Cannot return. Just ignore message.
    }

    k_msg = jet_user_to_kernel_ro(msg, msg_size);

    if (k_msg == NULL) {
        goto out; // Cannot return. Just ignore message.
    }

    jet_console_write_partition(k_msg, msg_size);

out:
    if(process_error_partition(POK_SYSTEM_STATE_OS_PART,
                               POK_ERROR_ID_APPLICATION_ERROR)) {
        return EOK;
    }

    // Should never return.
    while(true) {
        (void) process_error_partition(POK_SYSTEM_STATE_OS_PART,
            POK_ERROR_ID_UNHANDLED_INT);
    }
}


/**
 * @funcname error_check_after_handler
 *
 * @description
 * Called when the error handler stops: if unrecoverable errors remain, the
 * partition handles them (UNHANDLED_INT).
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
 * - @hlrid{HLRQ_ERROR_ARINC_ERROR_CHECK_AFTER_HANDLER_01}: If processes of the
 *   partition have unrecoverable errors when the error handler stops,
 *   @p error_check_after_handler() shall report the error
 *   @p{POK_ERROR_ID_UNHANDLED_INT} to the error processing of the partition in
 *   the state of the error handler.
 *   @traced_from{SRQ_JET_HM_009}
 *   @traces_to{LLRQ_ERROR_ARINC_ERROR_CHECK_AFTER_HANDLER_01}
 * - @hlrid{HLRQ_ERROR_ARINC_ERROR_CHECK_AFTER_HANDLER_02}: If no process of the
 *   partition has an unrecoverable error when the error handler stops,
 *   @p error_check_after_handler() shall report no error.
 *   @traced_from{SRQ_JET_HM_009}
 *   @traces_to{LLRQ_ERROR_ARINC_ERROR_CHECK_AFTER_HANDLER_01}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_ERROR_CHECK_AFTER_HANDLER_01}: If and only if
 *   @p nthreads_unrecoverable of the partition is not 0,
 *   @p error_check_after_handler() shall call @p process_error_partition() once
 *   with @p{POK_SYSTEM_STATE_ERROR_HANDLER} and @p{POK_ERROR_ID_UNHANDLED_INT}.
 *   @traced_from{HLRQ_ERROR_ARINC_ERROR_CHECK_AFTER_HANDLER_01,
 *     HLRQ_ERROR_ARINC_ERROR_CHECK_AFTER_HANDLER_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_ERROR_ARINC_ERROR_CHECK_AFTER_HANDLER_01}
 * 2. If @p{part->nthreads_unrecoverable} is not equal to @p{0U}:
 *    @llrref{LLRQ_ERROR_ARINC_ERROR_CHECK_AFTER_HANDLER_01}
 *    1. Call @p process_error_partition() with the arguments
 *       @p{POK_SYSTEM_STATE_ERROR_HANDLER} and @p{POK_ERROR_ID_UNHANDLED_INT}.
 *
 * @calls
 * - process_error_partition()
 */
void error_check_after_handler(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    if(part->nthreads_unrecoverable != 0U)
    {
        /*
         * Note, that we do not reset unrecoverable counter.
         *
         * Such a way partition's error processing mechanism treats
         * error as unrecoverable too.
         */
        (void) process_error_partition(POK_SYSTEM_STATE_ERROR_HANDLER,
            POK_ERROR_ID_UNHANDLED_INT);
    }
}


/**
 * @funcname copy_error_to_user
 *
 * @description
 * Copies an error's description and kind into the error status of the error
 * handler.
 *
 * @params
 * @table
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @row{k_status, pok_error_status_t * JET_KUSER, [out] Kernel address of the
 *   error status.}
 * @row{k_msg, void * JET_KUSER, [out] Kernel address of the message buffer.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{msg, const char *, The description}
 * @row{msg_size, size_t, Its size, with the NUL if it fits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01}: @p copy_error_to_user()
 *   shall give the error handler the description and the kind of an error.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01,
 *     LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_02,
 *     LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_03}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01}: If the result of
 *   @p strnlen() for the description of the error (@p get_error_description())
 *   and @p{POK_ERROR_MAX_MSG_SIZE} is less than @p{POK_ERROR_MAX_MSG_SIZE},
 *   @p copy_error_to_user() shall copy that many bytes plus 1 (with the
 *   @p{'\0'}) to @p k_msg with @p memcpy() and set @p msg_size of @p k_status
 *   to that number plus 1.
 *   @traced_from{HLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01}
 * - @llrid{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_02}: If that result is
 *   @p{POK_ERROR_MAX_MSG_SIZE}, @p copy_error_to_user() shall copy
 *   @p{POK_ERROR_MAX_MSG_SIZE} bytes to @p k_msg with @p memcpy() and set
 *   @p msg_size of @p k_status to @p{POK_ERROR_MAX_MSG_SIZE}.
 *   @traced_from{HLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01}
 * - @llrid{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_03}: @p copy_error_to_user()
 *   shall set @p error_kind of @p k_status to the result of @p get_error_kind()
 *   for @p error_id.
 *   @traced_from{HLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01}
 *
 * @design
 * 1. Call @p get_error_description() with the argument @p error_id, and store
 *    the result in @p msg. @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01},
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_02}
 * 2. Call @p strnlen() with the arguments @p msg and
 *    @p{POK_ERROR_MAX_MSG_SIZE}, and store the result in @p msg_size.
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01},
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_02}
 * 3. If @p msg_size is not equal to @p{POK_ERROR_MAX_MSG_SIZE}:
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01},
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_02}
 *    1. Increment @p msg_size. @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01}
 * 4. Call @p memcpy() with the arguments @p k_msg, @p msg and @p msg_size.
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01},
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_02}
 * 5. Set @p{k_status->msg_size} to @p msg_size.
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_01},
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_02}
 * 6. Call @p get_error_kind() with the argument @p error_id, and store the
 *    result in @p{k_status->error_kind}.
 *    @llrref{LLRQ_ERROR_ARINC_COPY_ERROR_TO_USER_03}
 *
 * @calls
 * - get_error_description()
 * - strnlen()
 * - memcpy()
 * - get_error_kind()
 */
static void copy_error_to_user(pok_error_id_t error_id,
    pok_error_status_t* JET_KUSER k_status, void* JET_KUSER k_msg)
{
    const char* msg = get_error_description(error_id);
    size_t msg_size;

    msg_size = strnlen(msg, POK_ERROR_MAX_MSG_SIZE);
    if(msg_size != POK_ERROR_MAX_MSG_SIZE) {
        msg_size++;
    }

    (void) memcpy(k_msg, msg, msg_size);
    k_status->msg_size = msg_size;
    k_status->error_kind = get_error_kind(error_id);
}

/**
 * @funcname pok_error_get
 *
 * @description
 * Gives the error handler the next error (GET_ERROR_STATUS): of the first
 * thread in the error list, a synchronous error first, then a missed deadline,
 * then a deadline out of range; with its message, kind, thread and failed
 * address.
 *
 * @params
 * @table
 * @row{status, pok_error_status_t * JET_USER, [out] Partition address of the
 *   error status.}
 * @row{msg, void * JET_USER, [out] Partition address of the message buffer.}
 * @endtable
 *
 * @return EOK; EPERM outside the error handler;
 *         ENOMSG with no error; EFAULT for a bad
 *         address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{error_bits, pok_thread_error_bits_t, Its error bits}
 * @row{failed_addr, void *, The failed address}
 * @row{k_msg, void *, Kernel address of the message buffer}
 * @row{k_status, pok_error_status_t *, Kernel address of the error status}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{thread, pok_thread_t *, The thread with the error}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_GET_01}: If the caller is the error
 *   handler, an error is waiting and the partition may write the status and
 *   @p{POK_ERROR_MAX_MSG_SIZE} bytes of the message, @p pok_error_get() shall
 *   give the next error of the first process of the error list, with the
 *   process and the failed address, and return @p{EOK}.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_GET_10}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_GET_02}: If the caller is not the error
 *   handler, @p pok_error_get() shall return @p{EPERM}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_GET_01}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_GET_03}: If the caller is the error
 *   handler and no error is waiting, @p pok_error_get() shall return
 *   @p{ENOMSG}.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_GET_02}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_GET_04}: If the caller is the error
 *   handler, an error is waiting and the partition may not write the status or
 *   @p{POK_ERROR_MAX_MSG_SIZE} bytes of the message, @p pok_error_get() shall
 *   return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_GET_03,
 *     LLRQ_ERROR_ARINC_POK_ERROR_GET_04}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_GET_05}: If the first process of the
 *   error list has a synchronous application error, @p pok_error_get() shall
 *   give the error @p{POK_ERROR_ID_APPLICATION_ERROR} with the message of the
 *   process.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_GET_05}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_GET_06}: If the first process of the
 *   error list has another synchronous error, @p pok_error_get() shall give
 *   that error with its message.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_GET_06}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_GET_07}: If the first process of the
 *   error list has no synchronous error and missed a deadline,
 *   @p pok_error_get() shall give the error @p{POK_ERROR_ID_DEADLINE_MISSED},
 *   without a failed address.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_GET_07}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_GET_08}: If the first process of the
 *   error list has neither a synchronous error nor a missed deadline, and its
 *   deadline is out of range, @p pok_error_get() shall give the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST}, without a failed address.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_GET_08}
 * - @hlrid{HLRQ_ERROR_ARINC_POK_ERROR_GET_09}: If the first process of the
 *   error list has none of these errors, @p pok_error_get() shall stop the
 *   module with an assertion failure.
 *   @traced_from{SRQ_JET_HM_007}
 *   @traces_to{LLRQ_ERROR_ARINC_POK_ERROR_GET_09}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_01}: If @p thread_current of the
 *   partition is not @p thread_error, @p pok_error_get() shall return
 *   @p{EPERM}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_02}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_02}: If @p thread_current is
 *   @p thread_error and @p list_empty() returns true for @p error_list,
 *   @p pok_error_get() shall return @p{ENOMSG}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_03}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_03}: If these checks pass and
 *   @p jet_user_to_kernel_typed() returns NULL for @p status,
 *   @p pok_error_get() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_04}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_04}: If these checks pass and
 *   @p jet_user_to_kernel() returns NULL for @p msg and
 *   @p{POK_ERROR_MAX_MSG_SIZE}, @p pok_error_get() shall return
 *   @p{EFAULT}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_04}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_05}: If @p{POK_THREAD_ERROR_BIT_SYNC}
 *   is set in @p error_bits of the first thread of @p error_list and
 *   @p sync_error of the partition is @p{POK_ERROR_ID_APPLICATION_ERROR},
 *   @p pok_error_get() shall call @p thread_clear_error_bit() with the thread
 *   and @p{POK_THREAD_ERROR_BIT_SYNC}, set @p msg_size of the status to
 *   @p wait_len of the thread and @p error_kind to the result of
 *   @p get_error_kind() for @p{POK_ERROR_ID_APPLICATION_ERROR}, copy
 *   @p wait_len bytes of @p wait_buffer.src to the message with @p memcpy(),
 *   and take @p sync_error_failed_addr as the failed address.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_05}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_06}: If @p{POK_THREAD_ERROR_BIT_SYNC}
 *   is set and @p sync_error is not @p{POK_ERROR_ID_APPLICATION_ERROR},
 *   @p pok_error_get() shall call @p thread_clear_error_bit() with the thread
 *   and @p{POK_THREAD_ERROR_BIT_SYNC} and @p copy_error_to_user() with
 *   @p sync_error, the status and the message, and take
 *   @p sync_error_failed_addr as the failed address.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_06}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_07}: If @p{POK_THREAD_ERROR_BIT_SYNC}
 *   is not set and @p{POK_THREAD_ERROR_BIT_DEADLINE} is set, @p pok_error_get()
 *   shall call @p thread_clear_error_bit() with the thread and
 *   @p{POK_THREAD_ERROR_BIT_DEADLINE} and @p copy_error_to_user() with
 *   @p{POK_ERROR_ID_DEADLINE_MISSED}, the status and the message, and take NULL
 *   as the failed address.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_07}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_08}: If neither
 *   @p{POK_THREAD_ERROR_BIT_SYNC} nor @p{POK_THREAD_ERROR_BIT_DEADLINE} is set
 *   and @p{POK_THREAD_ERROR_BIT_DEADLINE_OOR} is set, @p pok_error_get() shall
 *   call @p thread_clear_error_bit() with the thread and
 *   @p{POK_THREAD_ERROR_BIT_DEADLINE_OOR} and @p copy_error_to_user() with
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST}, the status and the message, and take NULL
 *   as the failed address.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_08}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_09}: If none of the three bits is
 *   set, @p pok_error_get() shall call @p pok_assertion_fail() (@p
 *   unreachable()).
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_09}
 * - @llrid{LLRQ_ERROR_ARINC_POK_ERROR_GET_10}: @p pok_error_get() shall then
 *   set @p failed_thread of the status to the index of the thread and
 *   @p failed_addr to the failed address, and return @p{EOK}.
 *   @traced_from{HLRQ_ERROR_ARINC_POK_ERROR_GET_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_01},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_02},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_03},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_04},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_05},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_06},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_07},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_08},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_09},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_10}
 * 2. Set @p failed_addr to @p NULL. @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_10}
 * 3. If @p{part->thread_current} is not equal to @p{part->thread_error}:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_01}
 *    1. Return @p{EPERM}.
 * 4. If @p{list_empty(&part->error_list)} is true:
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_02}
 *    1. Return @p{ENOMSG}.
 * 5. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_03}
 * 6. If @p k_status is NULL: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_03}
 *    1. Return @p{EFAULT}.
 * 7. Call @p jet_user_to_kernel() with the arguments @p msg and
 *    @p{POK_ERROR_MAX_MSG_SIZE}, and store the result in @p k_msg.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_04}
 * 8. If @p k_msg is NULL: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_04}
 *    1. Return @p{EFAULT}.
 * 9. Set @p thread to
 *    @p{list_first_entry(&part->error_list, pok_thread_t, error_elem)}.
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_05},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_06},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_07},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_08},
 *    @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_09}
 * 10. Set @p error_bits to @p{thread->error_bits}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_05},
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_06},
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_07},
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_08},
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_09}
 * 11. If @p{(error_bits & POK_THREAD_ERROR_BIT_SYNC)} is not equal to @p{0U}:
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_05},
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_06}
 *     1. Call @p thread_clear_error_bit() with the arguments @p thread and
 *        @p{POK_THREAD_ERROR_BIT_SYNC}.
 *     2. If @p{part->sync_error} is equal to
 *        @p{POK_ERROR_ID_APPLICATION_ERROR}:
 *        @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_05},
 *        @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_06}
 *        1. Set @p{k_status->msg_size} to @p{thread->wait_len}.
 *           @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_05}
 *        2. Call @p get_error_kind() with the argument
 *           @p{POK_ERROR_ID_APPLICATION_ERROR}, and store the result in
 *           @p{k_status->error_kind}.
 *           @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_05}
 *        3. Call @p memcpy() with the arguments @p k_msg,
 *           @p{thread->wait_buffer.src} and @p{thread->wait_len}.
 *           @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_05}
 *     3. Otherwise: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_06}
 *        1. Call @p copy_error_to_user() with the arguments
 *           @p{part->sync_error}, @p k_status and @p k_msg.
 *     4. Set @p failed_addr to @p{part->sync_error_failed_addr}.
 *        @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_05},
 *        @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_06}
 * 12. Otherwise, if @p{(error_bits & POK_THREAD_ERROR_BIT_DEADLINE)} is not
 *     equal to @p{0U}: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_07}
 *     1. Call @p thread_clear_error_bit() with the arguments @p thread and
 *        @p{POK_THREAD_ERROR_BIT_DEADLINE}.
 *     2. Call @p copy_error_to_user() with the arguments
 *        @p{POK_ERROR_ID_DEADLINE_MISSED}, @p k_status and @p k_msg.
 * 13. Otherwise, if @p{(error_bits & POK_THREAD_ERROR_BIT_DEADLINE_OOR)} is not
 *     equal to @p{0U}: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_08}
 *     1. Call @p thread_clear_error_bit() with the arguments @p thread and
 *        @p{POK_THREAD_ERROR_BIT_DEADLINE_OOR}.
 *     2. Call @p copy_error_to_user() with the arguments
 *        @p{POK_ERROR_ID_ILLEGAL_REQUEST}, @p k_status and @p k_msg.
 * 14. Otherwise: @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_09}
 *     1. Use the macro @p unreachable().
 * 15. Set @p{k_status->failed_thread} to @p{thread - part->threads}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_10}
 * 16. Set @p{k_status->failed_addr} to @p{(uintptr_t)failed_addr}.
 *     @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_10}
 * 17. Return @p{EOK}. @llrref{LLRQ_ERROR_ARINC_POK_ERROR_GET_10}
 *
 * @calls
 * - list_empty()
 * - jet_user_to_kernel()
 * - thread_clear_error_bit()
 * - get_error_kind()
 * - memcpy()
 * - copy_error_to_user()
 * - pok_assertion_fail()
 */
int32_t pok_error_get (pok_error_status_t* JET_USER status,
    void* JET_USER msg)
{
    pok_partition_arinc_t* part = current_partition_arinc;
    pok_thread_t* thread;
    pok_thread_error_bits_t error_bits;

    void* JET_USER failed_addr = NULL;

    if (part->thread_current != part->thread_error) {
        return EPERM;
    }

    if(list_empty(&part->error_list)) {
        return ENOMSG;
    }

    pok_error_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);
    if(k_status == NULL) {
        return EFAULT;
    }

    void* JET_KUSER k_msg = jet_user_to_kernel(msg, POK_ERROR_MAX_MSG_SIZE);
    if(k_msg == NULL) {
        return EFAULT;
    }

    thread = list_first_entry(&part->error_list, pok_thread_t, error_elem);

    error_bits = thread->error_bits;

    if((error_bits & POK_THREAD_ERROR_BIT_SYNC) != 0U)
    {
         thread_clear_error_bit(thread, POK_THREAD_ERROR_BIT_SYNC);

         if(part->sync_error == POK_ERROR_ID_APPLICATION_ERROR)
         {
             k_status->msg_size = thread->wait_len;
             k_status->error_kind = get_error_kind(POK_ERROR_ID_APPLICATION_ERROR);
             (void) memcpy(k_msg, thread->wait_buffer.src, thread->wait_len);
         }
         else
         {
             copy_error_to_user(part->sync_error, k_status, k_msg);
         }

         failed_addr = part->sync_error_failed_addr;
    }
    else if((error_bits & POK_THREAD_ERROR_BIT_DEADLINE) != 0U)
    {
        thread_clear_error_bit(thread, POK_THREAD_ERROR_BIT_DEADLINE);

        copy_error_to_user(POK_ERROR_ID_DEADLINE_MISSED, k_status, k_msg);
    }

    else if((error_bits & POK_THREAD_ERROR_BIT_DEADLINE_OOR) != 0U)
    {
        thread_clear_error_bit(thread, POK_THREAD_ERROR_BIT_DEADLINE_OOR);

        copy_error_to_user(POK_ERROR_ID_ILLEGAL_REQUEST, k_status, k_msg);
    }
    else
    {
        unreachable();
    }

    k_status->failed_thread = thread - part->threads;
    /* MISRA C:2025 Rule 11.6 deviation: the failed address is reported as a
     * number. */
    k_status->failed_addr = (uintptr_t)failed_addr;

    return EOK;
}

/**
 * @funcname error_ignore_sync
 *
 * @description
 * Called when the error handler stops: the synchronous error of the first
 * thread in the error list is dropped.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{thread, pok_thread_t *, The first thread in the error list}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_01}: @p error_ignore_sync() shall
 *   drop, when the error handler stops, the synchronous error of the first
 *   process in the error list.
 *   @traced_from{SRQ_JET_HM_007, SRQ_JET_HM_009}
 *   @traces_to{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_01,
 *     LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_02,
 *     LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_03}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_01}: If @p list_empty() returns
 *   true for @p error_list of the partition, @p error_ignore_sync() shall
 *   return without clearing a bit.
 *   @traced_from{HLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_01}
 * - @llrid{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_02}: If @p error_list is not
 *   empty and @p{POK_THREAD_ERROR_BIT_SYNC} is set in @p error_bits of its
 *   first thread, @p error_ignore_sync() shall call @p thread_clear_error_bit()
 *   once with that thread and @p{POK_THREAD_ERROR_BIT_SYNC}.
 *   @traced_from{HLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_01}
 * - @llrid{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_03}: If @p error_list is not
 *   empty and @p{POK_THREAD_ERROR_BIT_SYNC} is not set in @p error_bits of its
 *   first thread, @p error_ignore_sync() shall clear no bit.
 *   @traced_from{HLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_01},
 *    @llrref{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_02},
 *    @llrref{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_03}
 * 2. If @p{list_empty(&part->error_list)} is true:
 *    @llrref{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_01}
 *    1. Return.
 * 3. Set @p thread to
 *    @p{list_first_entry(&part->error_list, pok_thread_t, error_elem)}.
 *    @llrref{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_02},
 *    @llrref{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_03}
 * 4. If @p{(thread->error_bits & POK_THREAD_ERROR_BIT_SYNC)} is not equal to
 *    @p{0U}: @llrref{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_02},
 *    @llrref{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_03}
 *    1. Call @p thread_clear_error_bit() with the arguments @p thread and
 *       @p{POK_THREAD_ERROR_BIT_SYNC}.
 *       @llrref{LLRQ_ERROR_ARINC_ERROR_IGNORE_SYNC_02}
 *
 * @calls
 * - list_empty()
 * - thread_clear_error_bit()
 */
void error_ignore_sync(void)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    if(list_empty(&part->error_list)) {
        return;
    }

    // Synchronous error could be only the first in the list.
    pok_thread_t* thread = list_first_entry(&part->error_list, pok_thread_t, error_elem);

    if((thread->error_bits & POK_THREAD_ERROR_BIT_SYNC) != 0U) {
        thread_clear_error_bit(thread, POK_THREAD_ERROR_BIT_SYNC);
    }
}
#endif /* POK_NEEDS_ERROR_HANDLING */

#endif

