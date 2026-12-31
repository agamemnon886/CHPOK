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
 * Modified by Kirill Brazhnikov, 2026-12-31: the priority ceilings of mutexes.
 */

/*
	The scheduling policy and the priority of threads that are there
	already: pthread_getschedparam(), pthread_setschedparam() and
	pthread_setschedprio() of libc.

	The kernel knows the priority of a thread and whether it has time
	slices. What an application has set is in posix_config_threads, for
	pthread_getschedparam() and for the threads that inherit it. A thread
	that changes both values does it in a critical section, so that no other
	one can read a new policy with an old priority.
*/

/**
 * @file
 * The scheduling policy and the priority of threads in libc.
 */

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdbool.h>
#include <stdint.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "pthread_internal.h"

/**
 * @funcname is_thread
 *
 * @description
 * Tells whether there is a thread with an ID: one of pthread_create(), or the
 * one that runs main().
 *
 * @params
 * @table
 * @row{thread, pthread_t, [in] The ID.}
 * @endtable
 *
 * @return true or false.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition: the largest number of threads}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, bool, The answer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_01}: If @p thread is the ID
 *   of a thread that @p pthread_create() has created, or of the one that runs
 *   @p main(), @p is_thread() shall return true.
 *   @traced_from{SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_02}: If @p thread is not the
 *   ID of such a thread, @p is_thread() shall return false.
 *   @traced_from{SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_02,
 *     LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_01}: If @p{__id} of @p thread
 *   is less than @p{kshd.max_n_threads} and @p priority of its element of
 *   @p{posix_config_threads} is not 0, @p is_thread() shall return true.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_02}: If @p{__id} of @p thread
 *   is less than @p{kshd.max_n_threads} and @p priority of its element of
 *   @p{posix_config_threads} is 0, @p is_thread() shall return false.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_03}: If @p{__id} of @p thread
 *   is not less than @p{kshd.max_n_threads}, @p is_thread() shall return false
 *   without reading @p{posix_config_threads}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_02}
 *
 * @design
 * 1. Set @p result to false. @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_03}
 * 2. If @p{thread.__id} is less than @p{kshd.max_n_threads}:
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_03}
 *    1. Set @p result to @p{posix_config_threads[thread.__id].priority != 0U}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_01},
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_02}
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_IS_THREAD_03}
 *
 * @calls
 * None.
 */
static bool is_thread(pthread_t thread)
{
    bool result = false;

    if (thread.__id < kshd.max_n_threads) {
        result = posix_config_threads[thread.__id].priority != 0U;
    }

    return result;
}

/**
 * @funcname __libc_thread_get_sched
 *
 * @description
 * Reads the scheduling policy and the priority of a thread, both as they were
 * set together last.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the thread, less than the largest one.}
 * @row{policy, int *, [out] The policy.}
 * @row{priority, int *, [out] The priority. 0 if it isn't a thread of
 *   pthread_create() or main().}
 * @endtable
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}:
 *   @p{__libc_thread_get_sched()} shall store the policy and the priority that
 *   the thread with the number @p id has at @p policy and @p priority, both
 *   from the same setting.
 *   @traced_from{SRQ_LIBC_PTHREAD_021, SRQ_LIBC_PTHREAD_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}:
 *   @p{__libc_thread_get_sched()} shall read @p policy and @p priority of the
 *   element @p id of @p{posix_config_threads} in the critical section
 *   @p{__libc_thread_section} and store them at @p policy and @p priority.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 * 2. Set @p{*policy} to @p{(int) posix_config_threads[id].policy}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 * 3. Set @p{*priority} to @p{(int) posix_config_threads[id].priority}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 * 4. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
void __libc_thread_get_sched(uint32_t id, int *policy, int *priority)
{
    msection_enter(&__libc_thread_section);
    *policy = (int) posix_config_threads[id].policy;
    *priority = (int) posix_config_threads[id].priority;
    msection_leave(&__libc_thread_section);
}

/**
 * @funcname __libc_thread_ceiling
 *
 * @description
 * Gives the highest priority ceiling of the mutexes that a thread owns. Called
 * in the critical section of the threads.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The ID of the thread.}
 * @endtable
 *
 * @return The ceiling, or 0, less than every priority, if none of its mutexes
 *         has one.
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{highest, int, The highest ceiling so far}
 * @row{mutex, const pthread_mutex_t *, A mutex of the thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_01}: If the
 *   thread @p id owns mutexes with a priority ceiling,
 *   @p{__libc_thread_ceiling()} shall return the highest one of these ceilings.
 *   @traced_from{SRQ_LIBC_PTHREAD_039}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_02}: If the
 *   thread @p id owns no mutex with a priority ceiling,
 *   @p{__libc_thread_ceiling()} shall return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_039}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_01}: If
 *   @p ceilings of the element @p id of @p{posix_config_threads} is not NULL,
 *   @p{__libc_thread_ceiling()} shall return the greatest @p{__prioceiling} of
 *   the mutexes in the list that begins there and goes on with @p{__next}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_02}: If
 *   @p ceilings of this element is NULL, @p{__libc_thread_ceiling()} shall
 *   return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_02}
 *
 * @design
 * 1. Set @p mutex to @p{posix_config_threads[id].ceilings}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_02}
 * 2. Set @p highest to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_02}
 * 3. While @p mutex is not NULL:
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_01}
 *    1. If @p{mutex->__prioceiling} is greater than @p highest:
 *       1. Set @p highest to @p{mutex->__prioceiling}.
 *    2. Set @p mutex to @p{mutex->__next}.
 * 4. Return @p highest.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_CEILING_02}
 *
 * @calls
 * None.
 */
int __libc_thread_ceiling(uint32_t id)
{
    const pthread_mutex_t *mutex = posix_config_threads[id].ceilings;
    int highest = 0;

    while (mutex != NULL) {
        if (mutex->__prioceiling > highest) {
            highest = mutex->__prioceiling;
        }
        mutex = mutex->__next;
    }

    return highest;
}

/**
 * @funcname __libc_thread_update_priority
 *
 * @description
 * Gives a thread the priority with which it has to run: the higher one of its
 * own and of the ceilings of the mutexes that it owns. If this is lower than
 * before, the thread goes before the other ready threads of the priority.
 * Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The ID of the thread.}
 * @endtable
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{has_slices, uint32_t, Whether the thread has time slices: 0 or 1}
 * @row{priority, int, The priority}
 * @row{thread, const __libc_thread_t *, What libc keeps for the thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01}:
 *   @p{__libc_thread_update_priority()} shall let the thread @p id run with the
 *   highest priority of its own one and of the priority ceilings of the mutexes
 *   that it owns.
 *   @traced_from{SRQ_LIBC_PTHREAD_039}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01,
 *     LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02}: If
 *   the priority with which the thread @p id has to run is lower than before,
 *   @p{__libc_thread_update_priority()} shall put the thread before the other
 *   ready threads of this priority.
 *   @traced_from{SRQ_LIBC_PTHREAD_023, SRQ_LIBC_PTHREAD_040}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01,
 *     LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_03}: If
 *   the priority with which the thread @p id has to run is the same as before,
 *   @p{__libc_thread_update_priority()} shall leave its place among the ready
 *   threads as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_023, SRQ_LIBC_PTHREAD_041}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01,
 *     LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_04}: If
 *   the priority with which the thread @p id has to run is higher than before,
 *   @p{__libc_thread_update_priority()} shall put the thread behind the other
 *   ready threads of this priority.
 *   @traced_from{SRQ_LIBC_PTHREAD_023}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01,
 *     LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_05}:
 *   @p{__libc_thread_update_priority()} shall let the thread @p id have time
 *   slices if and only if its policy is @p{SCHED_RR}.
 *   @traced_from{SRQ_LIBC_PTHREAD_024}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01}: If
 *   the result of @p{__libc_thread_ceiling()} for @p id is less than
 *   @p priority of the element @p id of @p{posix_config_threads},
 *   @p{__libc_thread_update_priority()} shall call
 *   @p jet_thread_set_schedprio() once with @p id and this @p priority.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_03,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02}: If
 *   the result of @p{__libc_thread_ceiling()} for @p id is not less than this
 *   @p priority, @p{__libc_thread_update_priority()} shall call
 *   @p jet_thread_set_schedprio() once with @p id and this result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_03,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_03}: The
 *   third argument of this call shall be 1 if @p policy of the element is
 *   @p{SCHED_RR}, and 0 if it is not.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_05}
 *
 * @design
 * 1. Set @p thread to the address of @p{posix_config_threads[id]}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_03}
 * 2. Set @p priority to @p{__libc_thread_ceiling(id)}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02}
 * 3. Set @p has_slices to @p{0U}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_03}
 * 4. If @p priority is less than @p{(int) thread->priority}:
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01}
 *    1. Set @p priority to @p{(int) thread->priority}.
 * 5. If @p{(int) thread->policy} is equal to @p{SCHED_RR}:
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_03}
 *    1. Set @p has_slices to @p{1U}.
 * 6. Call @p jet_thread_set_schedprio() with the arguments
 *    @p{(pok_thread_id_t) id}, @p{(uint32_t) priority} and @p has_slices, and
 *    discard the result.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_UPDATE_PRIORITY_03}
 *
 * @calls
 * - `__libc_thread_ceiling()`
 * - lja_do_syscall()
 */
void __libc_thread_update_priority(uint32_t id)
{
    const __libc_thread_t *thread = &posix_config_threads[id];
    int priority = __libc_thread_ceiling(id);
    uint32_t has_slices = 0U;

    if (priority < (int) thread->priority) {
        priority = (int) thread->priority;
    }
    if ((int) thread->policy == SCHED_RR) {
        has_slices = 1U;
    }
    // The kernel has no reason to refuse it: only a thread of POSIX, which has
    // a priority of its own, can own a mutex with a ceiling.
    (void) jet_thread_set_schedprio((pok_thread_id_t) id, (uint32_t) priority,
                                    has_slices);
}

/**
 * @funcname pthread_getschedparam
 *
 * @description
 * Gives the scheduling policy and the priority of a thread (POSIX.1-2024), as
 * they were set last by pthread_create(), pthread_setschedparam() or
 * pthread_setschedprio().
 *
 * @params
 * @table
 * @row{thread, pthread_t, [in] The ID of the thread.}
 * @row{policy, int *, [out] The policy.}
 * @row{param, struct sched_param *, [out] The parameters: the priority.}
 * @endtable
 *
 * @return 0, or ESRCH if there is no thread with this ID.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_01}: If @p thread
 *   is the ID of a thread, @p pthread_getschedparam() shall store its policy at
 *   @p policy and its priority in @p sched_priority of @p param, as they were
 *   set last, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_021}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_02}: If @p thread
 *   is not the ID of a thread, @p pthread_getschedparam() shall return
 *   @p{ESRCH} without storing anything.
 *   @traced_from{SRQ_LIBC_PTHREAD_021, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_01}: If
 *   @p is_thread() returns true for @p thread, @p pthread_getschedparam() shall
 *   call @p{__libc_thread_get_sched()} once with @p{__id} of @p thread,
 *   @p policy and the address of @p sched_priority of @p param, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_02}: If
 *   @p is_thread() returns false for @p thread, @p pthread_getschedparam()
 *   shall return @p{ESRCH} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_02}
 *
 * @design
 * 1. Set @p result to @p{ESRCH}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_02}
 * 2. If @p{is_thread(thread)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_02}
 *    1. Call @p{__libc_thread_get_sched()} with the arguments @p{thread.__id},
 *       @p policy and the address of @p{param->sched_priority}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_GETSCHEDPARAM_02}
 *
 * @calls
 * - is_thread()
 * - `__libc_thread_get_sched()`
 */
int pthread_getschedparam(pthread_t thread, int *policy,
                          struct sched_param *param)
{
    int result = ESRCH;

    if (is_thread(thread)) {
        __libc_thread_get_sched(thread.__id, policy, &param->sched_priority);
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_setschedparam
 *
 * @description
 * Sets the scheduling policy and the priority of a thread (POSIX.1-2024). The
 * thread goes behind the ready threads of its new priority, also if both stay
 * the same.
 *
 * While a priority ceiling raises the thread, only its own policy and priority
 * change: it runs on with the ceiling, at its place.
 *
 * @params
 * @table
 * @row{thread, pthread_t, [in] The ID of the thread.}
 * @row{policy, int, [in] The policy: @p{SCHED_FIFO}, @p{SCHED_RR} or
 *   @p{SCHED_OTHER}.}
 * @row{param, const struct sched_param *, [in] The parameters: the priority,
 *   from 1 to 238.}
 * @endtable
 *
 * @return 0; ESRCH if there is no thread with this ID; ENOTSUP if the library
 *         doesn't support the policy or the priority.
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{ceiling, int, The highest priority ceiling of the mutexes of the thread,
 *   or 0}
 * @row{has_slices, uint32_t, Whether the thread gets time slices: 0 or 1}
 * @row{is_raised, bool, Whether this ceiling is higher than the old or the new
 *   priority}
 * @row{result, int, The number to return}
 * @row{target, __libc_thread_t *, What libc keeps for the thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01}: If @p thread
 *   is the ID of a thread, @p policy is @p{SCHED_FIFO}, @p{SCHED_RR} or
 *   @p{SCHED_OTHER}, and @p sched_priority of @p param is from 1 to 238, and
 *   the thread owns no mutex whose priority ceiling is higher than its old or
 *   its new priority, @p pthread_setschedparam() shall make them the policy and
 *   the priority of the thread, put it behind the ready threads of this
 *   priority, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_022}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03,
 *     LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_02}: If @p policy
 *   is @p{SCHED_RR}, the thread shall have time slices after a successful call
 *   of @p pthread_setschedparam(), and none if it is another policy.
 *   @traced_from{SRQ_LIBC_PTHREAD_024}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04,
 *     LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}: If @p thread
 *   is not the ID of a thread, @p pthread_setschedparam() shall return
 *   @p{ESRCH}.
 *   @traced_from{SRQ_LIBC_PTHREAD_022, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}: If @p thread
 *   is the ID of a thread, and @p policy is another one or @p sched_priority of
 *   @p param is outside 1 to 238, @p pthread_setschedparam() shall return
 *   @p{ENOTSUP} and leave the thread as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_022, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}: If @p thread
 *   is the ID of a thread, @p policy is @p{SCHED_FIFO}, @p{SCHED_RR} or
 *   @p{SCHED_OTHER}, and @p sched_priority of @p param is from 1 to 238, and
 *   the thread owns a mutex whose priority ceiling is higher than its old or
 *   its new priority, @p pthread_setschedparam() shall make them its own policy
 *   and its own priority, let it run with the higher one of this priority and
 *   the highest ceiling of its mutexes, leave its place among the ready threads
 *   as it is if this priority is the same as before, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_039, SRQ_LIBC_PTHREAD_041}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03,
 *     LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01}: If
 *   @p is_thread() returns false for @p thread, @p pthread_setschedparam()
 *   shall return @p{ESRCH} and change nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_02}: If
 *   @p is_thread() returns true for @p thread, and @p{__libc_is_policy()}
 *   returns false for @p policy or @p{__libc_is_priority()} false for
 *   @p sched_priority of @p param, @p pthread_setschedparam() shall return
 *   @p{ENOTSUP} and change nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}: If
 *   @p is_thread(), @p{__libc_is_policy()} and @p{__libc_is_priority()} return
 *   true, @p pthread_setschedparam() shall set @p policy and @p priority of the
 *   element of @p{posix_config_threads} for the thread to @p policy and
 *   @p sched_priority of @p param, in the critical section
 *   @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}: If in this
 *   case the result of @p{__libc_thread_ceiling()} for the thread is greater
 *   neither than the @p priority of the element before nor than the new one,
 *   @p pthread_setschedparam() shall call @p jet_thread_set_schedparam() once,
 *   in this critical section, with @p{__id} of @p thread, the priority, and 1
 *   if @p policy is @p{SCHED_RR} or 0 if it is not.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}: If in this
 *   case the result of @p{__libc_thread_ceiling()} for the thread is greater
 *   than the @p priority of the element before or than the new one,
 *   @p pthread_setschedparam() shall call @p{__libc_thread_update_priority()}
 *   once, in this critical section, with @p{__id} of @p thread, after it has
 *   set both members.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_02,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 * 2. If @p{is_thread(thread)} is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01}
 *    1. Set @p result to @p{ESRCH}.
 * 3. Otherwise, if @p{__libc_is_policy(policy)} is false or
 *    @p{__libc_is_priority(param->sched_priority)} is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_02}
 *    1. Set @p result to @p{ENOTSUP}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}
 *    1. Set @p target to the address of @p{posix_config_threads[thread.__id]}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 *    2. Set @p has_slices to @p{0U}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 *    3. If @p policy is equal to @p{SCHED_RR}:
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 *       1. Set @p has_slices to @p{1U}.
 *    4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 *    5. Set @p ceiling to @p{__libc_thread_ceiling(thread.__id)}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04},
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}
 *    6. Set @p is_raised to @p{(ceiling > (int) target->priority) || (ceiling >
 *       param->sched_priority)}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04},
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}
 *    7. Set @p{target->policy} to @p{(uint8_t) policy}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 *    8. Set @p{target->priority} to @p{(uint8_t) param->sched_priority}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 *    9. If @p is_raised is true:
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_05}
 *       1. Call @p{__libc_thread_update_priority()} with the argument
 *          @p{thread.__id}.
 *    10. Otherwise:
 *        @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 *        1. Call @p jet_thread_set_schedparam() with the arguments
 *           @p{thread.__id}, @p{(uint32_t) param->sched_priority} and
 *           @p has_slices, and discard the result.
 *    11. Call @p msection_leave() with the address of
 *        @p{__libc_thread_section}.
 *        @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 * 5. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 *
 * @calls
 * - is_thread()
 * - `__libc_is_policy()`
 * - `__libc_is_priority()`
 * - msection_enter()
 * - `__libc_thread_ceiling()`
 * - `__libc_thread_update_priority()`
 * - lja_do_syscall()
 * - msection_leave()
 */
int pthread_setschedparam(pthread_t thread, int policy,
                          const struct sched_param *param)
{
    int result = 0;

    if (!is_thread(thread)) {
        result = ESRCH;
    } else if (!__libc_is_policy(policy) ||
               !__libc_is_priority(param->sched_priority)) {
        result = ENOTSUP;
    } else {
        __libc_thread_t *target = &posix_config_threads[thread.__id];
        uint32_t has_slices = 0U;
        int ceiling;
        bool is_raised;

        if (policy == SCHED_RR) {
            has_slices = 1U;
        }
        msection_enter(&__libc_thread_section);
        ceiling = __libc_thread_ceiling(thread.__id);
        is_raised = (ceiling > (int) target->priority) ||
                    (ceiling > param->sched_priority);
        target->policy = (uint8_t) policy;
        target->priority = (uint8_t) param->sched_priority;
        if (is_raised) {
            __libc_thread_update_priority(thread.__id);
        } else {
            // All values are checked: the kernel has no reason to refuse them.
            (void) jet_thread_set_schedparam(thread.__id,
                                             (uint32_t) param->sched_priority,
                                             has_slices);
        }
        msection_leave(&__libc_thread_section);
    }

    return result;
}

/**
 * @funcname pthread_setschedprio
 *
 * @description
 * Sets the priority of a thread and leaves its scheduling policy as it is
 * (POSIX.1-2024). With a lower priority, the thread goes before the ready
 * threads of the new priority, with a higher one behind them. With the same
 * one, it keeps its place.
 *
 * While a priority ceiling raises the thread, only its own priority changes: it
 * runs on with the ceiling, at its place.
 *
 * @params
 * @table
 * @row{thread, pthread_t, [in] The ID of the thread.}
 * @row{prio, int, [in] The priority, from 1 to 238.}
 * @endtable
 *
 * @return 0; ESRCH if there is no thread with this ID; EINVAL for a wrong
 *         priority.
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_01}: If @p thread
 *   is the ID of a thread, @p prio is from 1 to 238, and the thread owns no
 *   mutex whose priority ceiling is higher than its old or its new priority,
 *   @p pthread_setschedprio() shall make @p prio the priority of the thread,
 *   put it before the ready threads of this priority if it is lower than before
 *   and behind them if it is higher, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_023}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_02}: If @p thread
 *   is not the ID of a thread, @p pthread_setschedprio() shall return
 *   @p{ESRCH}.
 *   @traced_from{SRQ_LIBC_PTHREAD_023, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_03}: If @p thread
 *   is the ID of a thread and @p prio is outside 1 to 238,
 *   @p pthread_setschedprio() shall return @p{EINVAL} and leave the thread as
 *   it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_023, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_04}: If @p thread
 *   is the ID of a thread, @p prio is from 1 to 238, and the thread owns a
 *   mutex whose priority ceiling is higher than its old or its new priority,
 *   @p pthread_setschedprio() shall make @p prio its own priority, let it run
 *   with the higher one of this priority and the highest ceiling of its
 *   mutexes, leave its place among the ready threads as it is if this priority
 *   is the same as before, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_039, SRQ_LIBC_PTHREAD_041}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_01}: If
 *   @p is_thread() returns false for @p thread, @p pthread_setschedprio() shall
 *   return @p{ESRCH} and change nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_02}: If
 *   @p is_thread() returns true for @p thread and @p{__libc_is_priority()}
 *   false for @p prio, @p pthread_setschedprio() shall return @p{EINVAL} and
 *   change nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_03}: If
 *   @p is_thread() and @p{__libc_is_priority()} return true,
 *   @p pthread_setschedprio() shall, in the critical section
 *   @p{__libc_thread_section}, set @p priority of the element of
 *   @p{posix_config_threads} for the thread to @p prio, then call
 *   @p{__libc_thread_update_priority()} once with @p{__id} of @p thread, and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_01,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_04}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_03}
 * 2. If @p{is_thread(thread)} is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_01}
 *    1. Set @p result to @p{ESRCH}.
 * 3. Otherwise, if @p{__libc_is_priority(prio)} is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_02}
 *    1. Set @p result to @p{EINVAL}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_03}
 *    1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    2. Set @p{posix_config_threads[thread.__id].priority} to
 *       @p{(uint8_t) prio}.
 *    3. Call @p{__libc_thread_update_priority()} with the argument
 *       @p{thread.__id}.
 *    4. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 * 5. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_03}
 *
 * @calls
 * - is_thread()
 * - `__libc_is_priority()`
 * - msection_enter()
 * - `__libc_thread_update_priority()`
 * - msection_leave()
 */
int pthread_setschedprio(pthread_t thread, int prio)
{
    int result = 0;

    if (!is_thread(thread)) {
        result = ESRCH;
    } else if (!__libc_is_priority(prio)) {
        result = EINVAL;
    } else {
        msection_enter(&__libc_thread_section);
        posix_config_threads[thread.__id].priority = (uint8_t) prio;
        __libc_thread_update_priority(thread.__id);
        msection_leave(&__libc_thread_section);
    }

    return result;
}
