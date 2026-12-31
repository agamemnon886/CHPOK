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
 * Modified by Kirill Brazhnikov, 2026-12-31: pthread_setschedprio() tells the
 * kernel whether the thread has time slices.
 */

/*
	The scheduling policy and the priority of threads that are there already:
	pthread_getschedparam(), pthread_setschedparam() and pthread_setschedprio()
	of libc.

	The kernel knows the priority of a thread and whether it has time slices.
	What an application has set is in posix_config_threads, for
	pthread_getschedparam() and for the threads that inherit it. A thread that
	changes both values does it in a critical section, so that no other one can
	read a new policy with an old priority.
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

static msection_t sched_section = {
    .owner = JET_THREAD_ID_NONE,
    .msection_kernel_flags = 0U
};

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
 * @row{sched_section, msection_t, The critical section of the policies and
 *   priorities in posix_config_threads}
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
 *   @p{sched_section} and store them at @p policy and @p priority.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{sched_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 * 2. Set @p{*policy} to @p{(int) posix_config_threads[id].policy}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 * 3. Set @p{*priority} to @p{(int) posix_config_threads[id].priority}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 * 4. Call @p msection_leave() with the address of @p{sched_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM___LIBC_THREAD_GET_SCHED_01}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
void __libc_thread_get_sched(uint32_t id, int *policy, int *priority)
{
    msection_enter(&sched_section);
    *policy = (int) posix_config_threads[id].policy;
    *priority = (int) posix_config_threads[id].priority;
    msection_leave(&sched_section);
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
 * @row{sched_section, msection_t, The critical section of the policies and
 *   priorities in posix_config_threads}
 * @endtable
 *
 * @locals
 * @table
 * @row{has_slices, uint32_t, Whether the thread gets time slices: 0 or 1}
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01}: If @p thread
 *   is the ID of a thread, @p policy is @p{SCHED_FIFO}, @p{SCHED_RR} or
 *   @p{SCHED_OTHER}, and @p sched_priority of @p param is from 1 to 238,
 *   @p pthread_setschedparam() shall make them the policy and the priority of
 *   the thread, put it behind the ready threads of this priority, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_022}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03,
 *     LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_02}: If @p policy
 *   is @p{SCHED_RR}, the thread shall have time slices after a successful call
 *   of @p pthread_setschedparam(), and none if it is another policy.
 *   @traced_from{SRQ_LIBC_PTHREAD_024}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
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
 *   @p sched_priority of @p param, in the critical section @p{sched_section},
 *   and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}: In the case
 *   of @p{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03},
 *   @p pthread_setschedparam() shall call @p jet_thread_set_schedparam() once,
 *   in the critical section @p{sched_section}, with @p{__id} of @p thread, the
 *   priority, and 1 if @p policy is @p{SCHED_RR} or 0 if it is not.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_01,
 *     HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_02}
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
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 *    1. Set @p has_slices to @p{0U}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 *    2. If @p policy is equal to @p{SCHED_RR}:
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 *       1. Set @p has_slices to @p{1U}.
 *    3. Call @p msection_enter() with the address of @p{sched_section}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 *    4. Set @p{posix_config_threads[thread.__id].policy} to
 *       @p{(uint8_t) policy}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 *    5. Set @p{posix_config_threads[thread.__id].priority} to
 *       @p{(uint8_t) param->sched_priority}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
 *    6. Call @p jet_thread_set_schedparam() with the arguments @p{thread.__id},
 *       @p{(uint32_t) param->sched_priority} and @p has_slices, and discard the
 *       result. @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_04}
 *    7. Call @p msection_leave() with the address of @p{sched_section}.
 *       @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPARAM_03}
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
        uint32_t has_slices = 0U;

        if (policy == SCHED_RR) {
            has_slices = 1U;
        }
        msection_enter(&sched_section);
        posix_config_threads[thread.__id].policy = (uint8_t) policy;
        posix_config_threads[thread.__id].priority =
            (uint8_t) param->sched_priority;
        // All values are checked: the kernel has no reason to refuse them.
        (void) jet_thread_set_schedparam(thread.__id,
                                         (uint32_t) param->sched_priority,
                                         has_slices);
        msection_leave(&sched_section);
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
 * @row{sched_section, msection_t, The critical section of the policies and
 *   priorities in posix_config_threads}
 * @endtable
 *
 * @locals
 * @table
 * @row{has_slices, uint32_t, Whether the thread has time slices: 0 or 1}
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_01}: If @p thread
 *   is the ID of a thread and @p prio is from 1 to 238,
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
 *   @p pthread_setschedprio() shall, in the critical section @p{sched_section},
 *   set @p priority of the element of @p{posix_config_threads} for the thread
 *   to @p prio and call @p jet_thread_set_schedprio() once with @p{__id} of
 *   @p thread, @p prio, and 1 if @p policy of the element is @p{SCHED_RR} or 0
 *   if it is not, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_01}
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
 *    1. Set @p has_slices to @p{0U}.
 *    2. Call @p msection_enter() with the address of @p{sched_section}.
 *    3. Set @p{posix_config_threads[thread.__id].priority} to
 *       @p{(uint8_t) prio}.
 *    4. If @p{(int) posix_config_threads[thread.__id].policy} is equal to
 *       @p{SCHED_RR}:
 *       1. Set @p has_slices to @p{1U}.
 *    5. Call @p jet_thread_set_schedprio() with the arguments @p{thread.__id},
 *       @p{(uint32_t) prio} and @p has_slices, and discard the result.
 *    6. Call @p msection_leave() with the address of @p{sched_section}.
 * 5. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_SCHEDPARAM_PTHREAD_SETSCHEDPRIO_03}
 *
 * @calls
 * - is_thread()
 * - `__libc_is_priority()`
 * - msection_enter()
 * - lja_do_syscall()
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
        uint32_t has_slices = 0U;

        msection_enter(&sched_section);
        posix_config_threads[thread.__id].priority = (uint8_t) prio;
        if ((int) posix_config_threads[thread.__id].policy == SCHED_RR) {
            has_slices = 1U;
        }
        // The kernel has no reason to refuse it: both values are checked.
        (void) jet_thread_set_schedprio(thread.__id, (uint32_t) prio,
                                        has_slices);
        msection_leave(&sched_section);
    }

    return result;
}
