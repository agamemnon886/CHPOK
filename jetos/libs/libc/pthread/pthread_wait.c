/*
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-12-31: a wait can have a limit of the
 * monotonic clock, and the signals use it, too: __libc_is_before(),
 * __libc_limit_after() and __libc_wake(). A signal can end a wait:
 * __libc_interrupt(). time_of() uses __libc_time_nsecs().
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: __libc_wait() has two parts,
 * __libc_wait_begin() and __libc_wait_end(), which the waits of sockets use,
 * too.
 */

/*
	How a thread waits for another one: what the mutexes, the semaphores and
	the signals of libc have in common.

	A thread that waits notes in its element of posix_config_threads for
	what it waits, and the number of its wait. There is no list of the
	waiting threads: the one that wakes them looks at all threads of the
	partition, as many as its configuration gives, for the one with the
	highest priority. So a priority that changes while a thread waits
	counts, and an application that overwrites an object can't lead the
	library through a broken list.

	Each object has the number of threads that wait for it. The address of
	this number stands for the object.
*/

/*
	MISRA C:2025 Rule 21.10 deviation (this file): a time limit is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * The wait of a thread for another one in libc.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "pthread_internal.h"

msection_t __libc_thread_section = {
    .owner = JET_THREAD_ID_NONE,
    .msection_kernel_flags = 0U
};

/**
 * @funcname __libc_is_before
 *
 * @description
 * Tells which one of two waiting threads gets an object first: the one with the
 * higher priority, and with the same priority the one that has begun to wait
 * earlier. The priority is that with which the thread would run now. Called in
 * the critical section of the threads.
 *
 * @params
 * @table
 * @row{a, uint32_t, [in] The ID of one thread.}
 * @row{b, uint32_t, [in] The ID of the other one.}
 * @endtable
 *
 * @return true if the thread a is the first one, false if the thread b is.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{priority_a, const uint8_t, The priority of the thread a}
 * @row{priority_b, const uint8_t, The priority of the thread b}
 * @row{result, bool, The answer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01}: If the thread @p a has
 *   a higher priority than the thread @p b, or the same one and has begun to
 *   wait earlier, @p{__libc_is_before()} shall return true.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_013, SRQ_LIBC_SIGNAL_012}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}: If the thread @p a has
 *   a lower priority than the thread @p b, or the same one and has begun to
 *   wait later, @p{__libc_is_before()} shall return false.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_013, SRQ_LIBC_SIGNAL_012}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01}: If @p priority of both
 *   threads in @p{kshd.tshd} is not the same, @p{__libc_is_before()} shall
 *   return true if that of @p a is greater, and false if it is less.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}: If @p priority of both
 *   threads in @p{kshd.tshd} is the same, @p{__libc_is_before()} shall return
 *   true if @p wait_number of the element @p a of @p{posix_config_threads} is
 *   less than that of the element @p b, and false if it is not.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}
 *
 * @design
 * 1. Set @p priority_a to @p{kshd.tshd[a].priority}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}
 * 2. Set @p priority_b to @p{kshd.tshd[b].priority}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}
 * 3. Set @p result to @p{priority_a > priority_b}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01}
 * 4. If @p priority_a is equal to @p{priority_b}:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}
 *    1. Set @p result to @p{posix_config_threads[a].wait_number <
 *       posix_config_threads[b].wait_number}.
 * 5. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_BEFORE_02}
 *
 * @calls
 * None.
 */
bool __libc_is_before(uint32_t a, uint32_t b)
{
    const uint8_t priority_a = kshd.tshd[a].priority;
    const uint8_t priority_b = kshd.tshd[b].priority;
    bool result = priority_a > priority_b;

    if (priority_a == priority_b) {
        result = posix_config_threads[a].wait_number <
                 posix_config_threads[b].wait_number;
    }

    return result;
}

/**
 * @funcname first_waiting
 *
 * @description
 * Finds the thread that is the first one to get an object among those that wait
 * for it.
 *
 * @params
 * @table
 * @row{waiting, const unsigned int *, [in] The number of waiting threads that
 *   the object has.}
 * @endtable
 *
 * @return The ID of the thread, or PTHREAD_ID_NONE if none waits.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{first, uint32_t, The ID of the first one of the threads looked at so
 *   far}
 * @row{i, uint32_t, The ID of a thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_01}: If threads wait for the
 *   object with the number @p waiting, @p first_waiting() shall return the ID
 *   of the one with the highest priority, and of several that which has waited
 *   the longest.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02}: If no thread waits for the
 *   object with the number @p waiting, @p first_waiting() shall return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_01,
 *     LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_01}: If the number at
 *   @p waiting is 0, @p first_waiting() shall return @p{PTHREAD_ID_NONE}
 *   without looking at the threads.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02}: If the number at
 *   @p waiting is not 0, and @p waits_for of elements of
 *   @p{posix_config_threads} from 1 to @p{kshd.max_n_threads} minus 1 is
 *   @p{waiting}, @p first_waiting() shall return the index of that one of them
 *   for which @p{__libc_is_before()} returns true with each other one.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_03}: If the number at
 *   @p waiting is not 0, and @p waits_for of no such element is @p{waiting},
 *   @p first_waiting() shall return @p{PTHREAD_ID_NONE}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02}
 *
 * @design
 * 1. Set @p first to @p{PTHREAD_ID_NONE}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_03}
 * 2. If @p{*waiting} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_03}
 *    1. Set @p i to @p{1U}; then while @p i is less than
 *       @p{kshd.max_n_threads}, repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02},
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_03}
 *       1. If @p{posix_config_threads[i].waits_for} is equal to @p waiting, and
 *          @p first is equal to @p{PTHREAD_ID_NONE} or
 *          @p{__libc_is_before(i, first)}
 *          is true: @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02}
 *          1. Set @p first to @p i.
 * 3. Return @p first. @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_03}
 *
 * @calls
 * - `__libc_is_before()`
 */
static uint32_t first_waiting(const unsigned int *waiting)
{
    uint32_t first = PTHREAD_ID_NONE;

    if (*waiting > 0U) {
        for (uint32_t i = 1U; i < kshd.max_n_threads; i++) {
            if ((posix_config_threads[i].waits_for == waiting) &&
                ((first == PTHREAD_ID_NONE) || __libc_is_before(i, first))) {
                first = i;
            }
        }
    }

    return first;
}

/**
 * @funcname __libc_is_waited_for
 *
 * @description
 * Tells whether a thread waits for an object. It doesn't read the object, which
 * needn't be initialized. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{waiting, const unsigned int *, [in] The number of waiting threads that
 *   the object has: only its address counts.}
 * @endtable
 *
 * @return true if one does, false if not.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The ID of a thread}
 * @row{result, bool, The answer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_01}: If a thread waits
 *   for the object with the number @p waiting, @p{__libc_is_waited_for()} shall
 *   return true.
 *   @traced_from{SRQ_LIBC_PTHREAD_032, SRQ_LIBC_SEM_003}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_02}: If no thread waits
 *   for the object with the number @p waiting, @p{__libc_is_waited_for()} shall
 *   return false.
 *   @traced_from{SRQ_LIBC_PTHREAD_032, SRQ_LIBC_SEM_003}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_01}: If @p waits_for of
 *   an element of @p{posix_config_threads} from 1 to @p{kshd.max_n_threads}
 *   minus 1 is @p waiting, @p{__libc_is_waited_for()} shall return true.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_02}: If @p waits_for of
 *   no such element is @p waiting, @p{__libc_is_waited_for()} shall return
 *   false.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_02}
 *
 * @design
 * 1. Set @p result to false.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_02}
 * 2. Set @p i to @p{1U}; then while @p i is less than @p{kshd.max_n_threads},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_02}
 *    1. If @p{posix_config_threads[i].waits_for} is equal to @p waiting:
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_01}
 *       1. Set @p result to true.
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_IS_WAITED_FOR_02}
 *
 * @calls
 * None.
 */
bool __libc_is_waited_for(const unsigned int *waiting)
{
    bool result = false;

    for (uint32_t i = 1U; i < kshd.max_n_threads; i++) {
        if (posix_config_threads[i].waits_for == waiting) {
            result = true;
        }
    }

    return result;
}

/**
 * @funcname time_of
 *
 * @description
 * Gives a time limit as the kernel takes it: in nanoseconds since the time at
 * which its clock shows 0.
 *
 * @params
 * @table
 * @row{limit, const struct timespec *, [in] The time limit, whose nanoseconds
 *   are right, or NULL for none.}
 * @endtable
 *
 * @return The time; POK_TIME_INFINITY for no limit, and for one that is too far
 *         away to be counted in nanoseconds.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{nsecs, const int64_t, The nanoseconds of the limit}
 * @row{result, pok_time_t, The time}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01}: If @p limit is not NULL and its
 *   time is not negative and less than 9223372036 seconds, @p time_of() shall
 *   return this time in nanoseconds.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_SEM_012, SRQ_LIBC_SIGNAL_021,
 *     SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}: If @p limit is NULL, or its time
 *   is 9223372036 seconds or more, @p time_of() shall return an infinite time.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_036, SRQ_LIBC_SEM_010,
 *     SRQ_LIBC_SEM_012, SRQ_LIBC_SIGNAL_020, SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_03}: If @p limit is not NULL and its
 *   time is negative, @p time_of() shall return 0, a time that is over.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_SEM_012, SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01}: If @p limit is NULL, or
 *   @p{__libc_time_nsecs()} returns @p{TIME_NEVER} for it, @p time_of() shall
 *   return @p{POK_TIME_INFINITY}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}: If @p limit is not NULL, and
 *   @p{__libc_time_nsecs()} returns another number for it, @p time_of() shall
 *   return this number.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01,
 *     HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_03}
 *
 * @design
 * 1. Set @p result to @p{POK_TIME_INFINITY}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01}
 * 2. If @p limit is not NULL: @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}
 *    1. Set @p nsecs to @p{__libc_time_nsecs(limit)}.
 *    2. If @p nsecs is not equal to @p{TIME_NEVER}:
 *       1. Set @p result to @p nsecs.
 *          @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}
 *
 * @calls
 * - `__libc_time_nsecs()`
 */
static pok_time_t time_of(const struct timespec *limit)
{
    pok_time_t result = POK_TIME_INFINITY;

    if (limit != NULL) {
        const int64_t nsecs = __libc_time_nsecs(limit);

        if (nsecs != TIME_NEVER) {
            result = nsecs;
        }
    }

    return result;
}

/**
 * @funcname __libc_limit_after
 *
 * @description
 * Makes a time limit of the time that a thread wants to wait: a time of
 * CLOCK_MONOTONIC. If the window of the partition ends before the wait has
 * begun, a limit doesn't come later for that.
 *
 * @params
 * @table
 * @row{interval, const struct timespec *, [in] How long the thread waits, with
 *   right nanoseconds, or NULL if there is no limit.}
 * @row{limit, struct timespec *, [out] Where the time limit is stored, if there
 *   is one.}
 * @endtable
 *
 * @return limit, or NULL if there is no limit or the time doesn't fit in it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, const struct timespec *, The address to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01}: If @p interval is not
 *   NULL and the time that @p{CLOCK_MONOTONIC} shows after it fits in a time
 *   structure, @p{__libc_limit_after()} shall store this time at @p limit and
 *   return @p{limit}.
 *   @traced_from{SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_02}: If @p interval is
 *   NULL, or this time does not fit in a time structure,
 *   @p{__libc_limit_after()} shall return NULL.
 *   @traced_from{SRQ_LIBC_SIGNAL_020, SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_03,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01}: If @p interval is not
 *   NULL and its @p tv_sec is less than @p{INT64_MAX} minus the seconds that
 *   @p{CLOCK_MONOTONIC} shows, @p{__libc_limit_after()} shall store the sum of
 *   the seconds and that of the nanoseconds of both at @p limit, and return
 *   @p{limit}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_02}: If and only if the
 *   sum of the nanoseconds is not less than @p{TIME_NSECS_PER_SEC},
 *   @p{__libc_limit_after()} shall subtract this number from it and add 1 to
 *   the seconds.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_03}: If @p interval is
 *   NULL, @p{__libc_limit_after()} shall return NULL without reading the clock.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_04}: If @p interval is not
 *   NULL and its @p tv_sec is not less than @p{INT64_MAX} minus the seconds
 *   that @p{CLOCK_MONOTONIC} shows, @p{__libc_limit_after()} shall return NULL.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_02}
 *
 * @design
 * 1. Set @p result to NULL.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_04}
 * 2. If @p interval is not NULL:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_03}
 *    1. Call @p clock_gettime() with the arguments @p{CLOCK_MONOTONIC} and
 *       @p limit.
 *    2. If @p{interval->tv_sec} is less than @p{INT64_MAX - limit->tv_sec}:
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01},
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_04}
 *       1. Add @p{interval->tv_sec} to @p{limit->tv_sec}.
 *          @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01}
 *       2. Add @p{interval->tv_nsec} to @p{limit->tv_nsec}.
 *          @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01}
 *       3. If @p{limit->tv_nsec} is not less than @p{TIME_NSECS_PER_SEC}:
 *          @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_02}
 *          1. Subtract @p{TIME_NSECS_PER_SEC} from @p{limit->tv_nsec}.
 *          2. Increment @p{limit->tv_sec}.
 *       4. Set @p result to @p limit.
 *          @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01}
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_LIMIT_AFTER_04}
 *
 * @calls
 * - clock_gettime()
 */
const struct timespec *__libc_limit_after(const struct timespec *interval,
                                          struct timespec *limit)
{
    const struct timespec *result = NULL;

    if (interval != NULL) {
        (void) clock_gettime(CLOCK_MONOTONIC, limit);
        if (interval->tv_sec < (INT64_MAX - limit->tv_sec)) {
            limit->tv_sec += interval->tv_sec;
            limit->tv_nsec += interval->tv_nsec;
            if (limit->tv_nsec >= TIME_NSECS_PER_SEC) {
                limit->tv_nsec -= TIME_NSECS_PER_SEC;
                limit->tv_sec++;
            }
            result = limit;
        }
    }

    return result;
}

/**
 * @funcname __libc_wait_begin
 *
 * @description
 * Notes that the calling thread waits for an object from now on. Called in the
 * critical section of the threads. The system call that lets it wait comes
 * next, and then __libc_wait_end().
 *
 * @params
 * @table
 * @row{waiting, unsigned int *, [in,out] The number of waiting threads that the
 *   object has.}
 * @row{place, uint64_t *, [in,out] The place of the thread among those that
 *   wait: the number of its wait. 0 for a new wait, which gets a number.}
 * @endtable
 *
 * @return Whether the thread may wait: not if a signal has come for it already.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{id, const uint32_t, The ID of the calling thread}
 * @row{may_wait, const bool, The result}
 * @row{next_number, static uint64_t, The number of the next wait}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01}: If no signal has come
 *   for the calling thread, @p{__libc_wait_begin()} shall make it one of those
 *   that wait for the object with the number @p waiting, behind all that have
 *   begun before, and return true.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_SEM_010, SRQ_LIBC_SIGNAL_019,
 *     SRQ_LIBC_SEM_017, SRQ_LIBC_NET_017, SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_03,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_02}: If a signal has come
 *   for it, @p{__libc_wait_begin()} shall return false.
 *   @traced_from{SRQ_LIBC_SIGNAL_024, SRQ_LIBC_NET_017, SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01}: If @p signal_request
 *   of the calling thread is 0, @p{__libc_wait_begin()} shall set @p waits_for
 *   of the thread to @p waiting, its @p wait_number to the number at @p place
 *   and its @p is_interrupted to false, increment the number at @p{waiting},
 *   and return true.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_02}: If @p signal_request
 *   of the calling thread is not 0, @p{__libc_wait_begin()} shall return false
 *   without changing the thread and the number at @p{waiting}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_03}: If the number at
 *   @p place is 0, @p{__libc_wait_begin()} shall store a number there that is
 *   greater than that of each wait before.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_04}: If the number at
 *   @p place is not 0, @p{__libc_wait_begin()} shall leave it as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01}
 *
 * @design
 * 1. Set @p id to @p{kshd.current_thread_id}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_02}
 * 2. Set @p self to the address of @p{posix_config_threads[id]}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01}
 * 3. Set @p may_wait to whether @p{kshd.tshd[id].signal_request} is equal to
 *    @p{0U}. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_02}
 * 4. If @p{*place} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_04}
 *    1. Set @p{*place} to @p next_number.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_03}
 *    2. Increment @p next_number.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_03}
 * 5. If @p may_wait is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01}
 *    1. Set @p{self->waits_for} to @p waiting.
 *    2. Set @p{self->wait_number} to @p{*place}.
 *    3. Set @p{self->is_interrupted} to @p{false}.
 *    4. Increment @p{*waiting}.
 * 6. Return @p may_wait. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_BEGIN_02}
 *
 * @calls
 * None.
 */
bool __libc_wait_begin(unsigned int *waiting, uint64_t *place)
{
    static uint64_t next_number = 1U;
    const uint32_t id = kshd.current_thread_id;
    __libc_thread_t *self = &posix_config_threads[id];
    // If a signal has come just before, the thread doesn't wait at all.
    const bool may_wait = kshd.tshd[id].signal_request == 0U;

    if (*place == 0U) {
        *place = next_number;
        next_number++;
    }
    if (may_wait) {
        self->waits_for = waiting;
        self->wait_number = *place;
        self->is_interrupted = false;
        (*waiting)++;
    }

    return may_wait;
}

/**
 * @funcname __libc_wait_end
 *
 * @description
 * Ends the wait that __libc_wait_begin() has begun. Called in the critical
 * section of the threads.
 *
 * @params
 * @table
 * @row{waiting, unsigned int *, [in,out] The number of waiting threads that the
 *   object has.}
 * @row{error, int32_t, [in] The result of the system call that has let the
 *   thread wait.}
 * @endtable
 *
 * @return The result of the wait: that of the system call, or EINTR if a signal
 *         has ended it.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int32_t, The result of the wait}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01}: If another thread has
 *   given the calling one what it has waited for, or the wait has ended by
 *   itself, @p{__libc_wait_end()} shall return @p{error}, and the thread is
 *   none of those that wait any more.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_SEM_010, SRQ_LIBC_SIGNAL_019,
 *     SRQ_LIBC_SEM_017, SRQ_LIBC_PTHREAD_036, SRQ_LIBC_PTHREAD_018,
 *     SRQ_LIBC_SEM_012, SRQ_LIBC_SIGNAL_021, SRQ_LIBC_NET_017,
 *     SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_02}: If a signal has ended
 *   the wait, @p{__libc_wait_end()} shall return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_024, SRQ_LIBC_NET_017, SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01}: If @p waits_for of the
 *   thread is not NULL, @p{__libc_wait_end()} shall set it to NULL, decrement
 *   the number at @p{waiting}, and return @p{error}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_02}: If @p waits_for of the
 *   thread is NULL and its @p is_interrupted is false, @p{__libc_wait_end()}
 *   shall leave the number at @p waiting as it is and return @p{error}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_03}: If @p waits_for of the
 *   thread is NULL and its @p is_interrupted is true, @p{__libc_wait_end()}
 *   shall leave the number at @p waiting as it is and return @p{EINTR}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_02}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_03}
 * 2. Set @p result to @p error.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_02}
 * 3. If @p{self->waits_for} is not NULL:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_02}
 *    1. Set @p{self->waits_for} to @p NULL.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01}
 *    2. Decrement @p{*waiting}.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01}
 * 4. Otherwise, if @p{self->is_interrupted} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_03}
 *    1. Set @p result to @p{EINTR}.
 * 5. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_END_03}
 *
 * @calls
 * None.
 */
int __libc_wait_end(unsigned int *waiting, int32_t error)
{
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    int32_t result = error;

    if (self->waits_for != NULL) {
        // The wait has ended by itself, and nobody has given it anything.
        self->waits_for = NULL;
        (*waiting)--;
    } else if (self->is_interrupted) {
        result = EINTR;
    } else {
        // Another thread has given it what it has waited for.
    }

    return result;
}

/**
 * @funcname __libc_wait
 *
 * @description
 * Lets the calling thread wait until another one wakes it for the same object,
 * or until a time. Called in the critical section of the threads, which the
 * thread leaves while it waits.
 *
 * The thread that wakes this one gives it what it has waited for. So nobody
 * else can take it before this thread runs.
 *
 * A signal for the thread ends the wait, too. The caller leaves the critical
 * section then, where a function of the application handles the signal, and may
 * wait again with the same place among the waiting threads.
 *
 * @params
 * @table
 * @row{waiting, unsigned int *, [in,out] The number of waiting threads that the
 *   object has.}
 * @row{clk_id, clockid_t, [in] The clock of the limit: CLOCK_REALTIME or
 *   CLOCK_MONOTONIC.}
 * @row{limit, const struct timespec *, [in] The time of this clock at which the
 *   wait ends, or NULL for none.}
 * @row{place, uint64_t *, [in,out] The place of the thread among those that
 *   wait: the number of its wait. 0 for a new wait, which gets a number.}
 * @endtable
 *
 * @return 0 if it was woken; ETIMEDOUT if the time has come before; EINTR if a
 *         signal has come before; EINVAL if it is another clock; EDEADLK if the
 *         thread may not wait (the error handler).
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The result of the wait}
 * @row{until, const pok_time_t, When the wait ends, as the kernel takes it}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}: If the calling thread may
 *   wait and no signal has come for it, @p{__libc_wait()} shall let it wait,
 *   outside the critical section of the threads, until another one wakes it for
 *   the object with the number @p waiting, and then return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_SEM_010, SRQ_LIBC_SIGNAL_019,
 *     SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}: If @p limit is not NULL and
 *   the clock @p clk_id reaches its time before another thread has woken the
 *   calling one, @p{__libc_wait()} shall end the wait and return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_SEM_012, SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_03}: If the calling thread may
 *   not wait, @p{__libc_wait()} shall return @p{EDEADLK} without waiting.
 *   @traced_from{SRQ_LIBC_PTHREAD_018, SRQ_LIBC_PTHREAD_034, SRQ_LIBC_SEM_010,
 *     SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_04}: If @p clk_id is neither
 *   @p{CLOCK_REALTIME} nor @p{CLOCK_MONOTONIC}, @p{__libc_wait()} shall return
 *   @p{EINVAL} without waiting.
 *   @traced_from{SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_05}: If a signal comes for the
 *   calling thread before another thread has woken it, or has come before the
 *   call, @p{__libc_wait()} shall end the wait and return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}: If @p{__libc_wait_begin()}
 *   returns true for @p waiting and @p{place}, @p{__libc_wait()} shall call
 *   @p jet_msection_wait_until() once with the section
 *   @p{__libc_thread_section}, @p clk_id and the time that @p time_of() gives
 *   for @p limit, and return what @p{__libc_wait_end()} gives for @p waiting
 *   and its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_03,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_04,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_05}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}: If @p{__libc_wait_begin()}
 *   returns false, @p{__libc_wait()} shall return @p{EINTR} without waiting.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_05}
 *
 * @design
 * 1. Set @p until to @p{time_of(limit)}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * 2. Set @p error to @p{EINTR}. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}
 * 3. If @p{__libc_wait_begin(waiting, place)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 *    1. Call @p jet_msection_wait_until() with the arguments the address of
 *       @p{__libc_thread_section}, @p clk_id and the address of @p{until}, call
 *       @p{__libc_wait_end()} with the arguments @p waiting and the result, and
 *       store its result in @p error.
 * 4. Return @p error. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}
 *
 * @calls
 * - time_of()
 * - `__libc_wait_begin()`
 * - lja_do_syscall()
 * - `__libc_wait_end()`
 */
int __libc_wait(unsigned int *waiting, clockid_t clk_id,
                const struct timespec *limit, uint64_t *place)
{
    const pok_time_t until = time_of(limit);
    int error = EINTR;

    if (__libc_wait_begin(waiting, place)) {
        error = __libc_wait_end(waiting,
                                jet_msection_wait_until(&__libc_thread_section,
                                                        clk_id, &until));
    }

    return error;
}

/**
 * @funcname __libc_wake
 *
 * @description
 * Wakes a thread that waits for an object. Called in the critical section of
 * the threads: the thread goes on when the caller has left it, and what the
 * caller has given to it until then is there.
 *
 * If the time limit of the thread has ended its wait, but it hasn't run yet, it
 * isn't woken any more. From now on, it counts as one that doesn't wait.
 *
 * @params
 * @table
 * @row{waiting, unsigned int *, [in,out] The number of waiting threads that the
 *   object has.}
 * @row{id, uint32_t, [in] The ID of the thread, whose waits_for is waiting.}
 * @endtable
 *
 * @return true if the thread was woken, false if its wait had ended.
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_01}: If the thread @p id waits,
 *   @p{__libc_wake()} shall wake it and return true.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_013, SRQ_LIBC_SIGNAL_012}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_02}: If the wait of the thread
 *   @p id has ended by its time limit, but the thread has not run yet,
 *   @p{__libc_wake()} shall return false and no longer count the thread as
 *   waiting.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_012,
 *     SRQ_LIBC_SEM_013, SRQ_LIBC_SIGNAL_012}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_01}: @p{__libc_wake()} shall set
 *   @p waits_for of the element @p id of @p{posix_config_threads} to NULL and
 *   decrement the number at @p{waiting}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_01,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_02}: @p{__libc_wake()} shall call
 *   @p msection_notify() once with @p{__libc_thread_section} and @p{id}, and
 *   return true if this gives @p{EOK}, and false if it gives anything else.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_01,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_02}
 *
 * @design
 * 1. Set @p{posix_config_threads[id].waits_for} to @p NULL.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_01}
 * 2. Decrement @p{*waiting}. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_01}
 * 3. Return @p{msection_notify(&__libc_thread_section, id) == EOK}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_02}
 *
 * @calls
 * - msection_notify()
 */
bool __libc_wake(unsigned int *waiting, uint32_t id)
{
    posix_config_threads[id].waits_for = NULL;
    (*waiting)--;

    return msection_notify(&__libc_thread_section, (pok_thread_id_t) id) == EOK;
}

/**
 * @funcname __libc_interrupt
 *
 * @description
 * Ends the wait of a thread for which a signal has come. If the thread doesn't
 * wait, or if its time limit has just ended the wait, nothing happens: it takes
 * the signal without that. Called in the critical section of the threads.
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
 * @row{thread, __libc_thread_t *, What libc keeps for the thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_01}: If the thread @p id
 *   waits in @p{__libc_wait()}, @p{__libc_interrupt()} shall end its wait, so
 *   that @p{__libc_wait()} returns @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_02}: If the thread @p id
 *   does not wait in @p{__libc_wait()}, @p{__libc_interrupt()} shall change
 *   nothing.
 *   @traced_from{SRQ_LIBC_SIGNAL_033}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_01}: If @p waits_for of the
 *   element @p id of @p{posix_config_threads} is not NULL,
 *   @p{__libc_interrupt()} shall call @p{__libc_wake()} once with it and @p id,
 *   and set @p is_interrupted of the element to the result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_02}: If @p waits_for of this
 *   element is NULL, @p{__libc_interrupt()} shall leave the element as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_02}
 *
 * @design
 * 1. Set @p thread to the address of @p{posix_config_threads[id]}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_01}
 * 2. If @p{thread->waits_for} is not NULL:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_02}
 *    1. Set @p{thread->is_interrupted} to
 *       @p{__libc_wake(thread->waits_for, id)}.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_INTERRUPT_01}
 *
 * @calls
 * - `__libc_wake()`
 */
void __libc_interrupt(uint32_t id)
{
    __libc_thread_t *thread = &posix_config_threads[id];

    if (thread->waits_for != NULL) {
        // Not if its time limit has just ended the wait.
        thread->is_interrupted = __libc_wake(thread->waits_for, id);
    }
}

/**
 * @funcname __libc_wake_first
 *
 * @description
 * Wakes the thread that is the first one to get an object among those that wait
 * for it. Called in the critical section of the threads: the woken thread goes
 * on when the caller has left it, and what the caller has given to it until
 * then is there.
 *
 * @params
 * @table
 * @row{waiting, unsigned int *, [in,out] The number of waiting threads that the
 *   object has.}
 * @endtable
 *
 * @return The ID of the thread, or PTHREAD_ID_NONE if none waits.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{first, uint32_t, The ID of the thread}
 * @row{is_awake, bool, Whether it was woken}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}: If threads wait for
 *   the object with the number @p waiting, @p{__libc_wake_first()} shall wake
 *   the one with the highest priority, and of several that which has waited the
 *   longest, and return its ID.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_02}: If the wait of a
 *   thread has ended by its time limit, but the thread has not run yet,
 *   @p{__libc_wake_first()} shall pass over it as if it did not wait.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_012,
 *     SRQ_LIBC_SEM_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_03}: If no thread waits for
 *   the object with the number @p waiting, @p{__libc_wake_first()} shall return
 *   0.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}: While
 *   @p first_waiting() returns a thread for @p waiting, and none is woken,
 *   @p{__libc_wake_first()} shall call @p{__libc_wake()} once with @p waiting
 *   and the thread.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_02}: If @p{__libc_wake()}
 *   returns true, @p{__libc_wake_first()} shall return the ID of this thread.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_03}: If @p{__libc_wake()}
 *   returns false, @p{__libc_wake_first()} shall go on with the next result of
 *   @p first_waiting().
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_04}: If @p first_waiting()
 *   returns @p{PTHREAD_ID_NONE}, @p{__libc_wake_first()} shall return it
 *   without calling @p{__libc_wake()} again.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_03}
 *
 * @design
 * 1. Set @p first to @p{first_waiting(waiting)}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_04}
 * 2. Set @p is_awake to false.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}
 * 3. While @p first is not equal to @p{PTHREAD_ID_NONE} and @p is_awake is
 *    false: @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_04}
 *    1. Set @p is_awake to @p{__libc_wake(waiting, first)}.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}
 *    2. If @p is_awake is false:
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_03}
 *       1. Set @p first to @p{first_waiting(waiting)}.
 * 4. Return @p first. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_04}
 *
 * @calls
 * - first_waiting()
 * - `__libc_wake()`
 */
uint32_t __libc_wake_first(unsigned int *waiting)
{
    uint32_t first = first_waiting(waiting);
    bool is_awake = false;

    while ((first != PTHREAD_ID_NONE) && !is_awake) {
        is_awake = __libc_wake(waiting, first);
        if (!is_awake) {
            // Its time limit has just ended the wait: it gets nothing.
            first = first_waiting(waiting);
        }
    }

    return first;
}
