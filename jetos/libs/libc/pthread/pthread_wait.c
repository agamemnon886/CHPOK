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
 */

/*
	How a thread waits for another one: what the mutexes and the semaphores
	of libc have in common.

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
 * @funcname is_before
 *
 * @description
 * Tells which one of two waiting threads gets an object first: the one with the
 * higher priority, and with the same priority the one that has begun to wait
 * earlier. The priority is that with which the thread would run now.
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01}: If the thread @p a has a
 *   higher priority than the thread @p b, or the same one and has begun to wait
 *   earlier, @p is_before() shall return true.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01,
 *     LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}: If the thread @p a has a lower
 *   priority than the thread @p b, or the same one and has begun to wait later,
 *   @p is_before() shall return false.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_SEM_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01,
 *     LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01}: If @p priority of both threads
 *   in @p{kshd.tshd} is not the same, @p is_before() shall return true if that
 *   of @p a is greater, and false if it is less.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01,
 *     HLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}: If @p priority of both threads
 *   in @p{kshd.tshd} is the same, @p is_before() shall return true if
 *   @p wait_number of the element @p a of @p{posix_config_threads} is less than
 *   that of the element @p b, and false if it is not.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01,
 *     HLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}
 *
 * @design
 * 1. Set @p priority_a to @p{kshd.tshd[a].priority}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}
 * 2. Set @p priority_b to @p{kshd.tshd[b].priority}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}
 * 3. Set @p result to @p{priority_a > priority_b}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01}
 * 4. If @p priority_a is equal to @p{priority_b}:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}
 *    1. Set @p result to @p{posix_config_threads[a].wait_number <
 *       posix_config_threads[b].wait_number}.
 * 5. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_IS_BEFORE_02}
 *
 * @calls
 * None.
 */
static bool is_before(uint32_t a, uint32_t b)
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
 *   for which @p is_before() returns true with each other one.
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
 *          @p first is equal to @p{PTHREAD_ID_NONE} or @p{is_before(i, first)}
 *          is true: @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02}
 *          1. Set @p first to @p i.
 * 3. Return @p first. @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_FIRST_WAITING_03}
 *
 * @calls
 * - is_before()
 */
static uint32_t first_waiting(const unsigned int *waiting)
{
    uint32_t first = PTHREAD_ID_NONE;

    if (*waiting > 0U) {
        for (uint32_t i = 1U; i < kshd.max_n_threads; i++) {
            if ((posix_config_threads[i].waits_for == waiting) &&
                ((first == PTHREAD_ID_NONE) || is_before(i, first))) {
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
 * Gives a time limit as the kernel takes it: in nanoseconds since the Epoch.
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
 * @row{result, pok_time_t, The time}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01}: If @p limit is not NULL and its
 *   time is not before the Epoch and less than 9223372036 seconds after it,
 *   @p time_of() shall return this time in nanoseconds since the Epoch.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_SEM_012}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}: If @p limit is NULL, or its time
 *   is 9223372036 seconds after the Epoch or later, @p time_of() shall return
 *   an infinite time.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_036, SRQ_LIBC_SEM_010,
 *     SRQ_LIBC_SEM_012}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_03}: If @p limit is not NULL and its
 *   time is before the Epoch, @p time_of() shall return 0, a time that is over.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_SEM_012}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01}: If @p limit is NULL, or its
 *   @p tv_sec is not less than @p{INT64_MAX} divided by @p{TIME_NSECS_PER_SEC},
 *   @p time_of() shall return @p{POK_TIME_INFINITY}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}: If @p limit is not NULL and its
 *   @p tv_sec is not less than 0 and less than this quotient, @p time_of()
 *   shall return @p tv_sec times @p{TIME_NSECS_PER_SEC} plus @p tv_nsec.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_03}: If @p limit is not NULL and its
 *   @p tv_sec is less than 0, @p time_of() shall return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT_TIME_OF_03}
 *
 * @design
 * 1. Set @p result to @p{POK_TIME_INFINITY}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01}
 * 2. If @p limit is not NULL and @p{limit->tv_sec} is less than
 *    @p{INT64_MAX / TIME_NSECS_PER_SEC}:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_03}
 *    1. If @p{limit->tv_sec} is less than @p 0:
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_03}
 *       1. Set @p result to @p 0.
 *    2. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02}
 *       1. Set @p result to
 *          @p{(limit->tv_sec * TIME_NSECS_PER_SEC) + limit->tv_nsec}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT_TIME_OF_03}
 *
 * @calls
 * None.
 */
static pok_time_t time_of(const struct timespec *limit)
{
    pok_time_t result = POK_TIME_INFINITY;

    if ((limit != NULL) && (limit->tv_sec < (INT64_MAX / TIME_NSECS_PER_SEC))) {
        if (limit->tv_sec < 0) {
            // Over long ago. A negative time would be infinite.
            result = 0;
        } else {
            result = (limit->tv_sec * TIME_NSECS_PER_SEC) + limit->tv_nsec;
        }
    }

    return result;
}

/**
 * @funcname __libc_wait
 *
 * @description
 * Lets the calling thread wait until __libc_wake_first() wakes it for the same
 * object, or until a time. Called in the critical section of the threads, which
 * the thread leaves while it waits.
 *
 * The thread that wakes this one gives it what it has waited for. So nobody
 * else can take it before this thread runs.
 *
 * @params
 * @table
 * @row{waiting, unsigned int *, [in,out] The number of waiting threads that the
 *   object has.}
 * @row{limit, const struct timespec *, [in] The time of CLOCK_REALTIME at which
 *   the wait ends, or NULL for none.}
 * @endtable
 *
 * @return 0 if it was woken; ETIMEDOUT if the time has come before; EDEADLK if
 *         the thread may not wait (the error handler).
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int32_t, The result of the wait}
 * @row{next_number, static uint64_t, The number of the next wait}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @row{until, const pok_time_t, When the wait ends, as the kernel takes it}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}: If the calling thread may
 *   wait, @p{__libc_wait()} shall let it wait, outside the critical section of
 *   the threads, until another one wakes it for the object with the number
 *   @p waiting, and then return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_SEM_010}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}: If @p limit is not NULL and
 *   the clock @p{CLOCK_REALTIME} reaches its time before another thread has
 *   woken the calling one, @p{__libc_wait()} shall end the wait and return
 *   @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_SEM_012}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_03}: If the calling thread may
 *   not wait, @p{__libc_wait()} shall return @p{EDEADLK} without waiting.
 *   @traced_from{SRQ_LIBC_PTHREAD_018, SRQ_LIBC_PTHREAD_034, SRQ_LIBC_SEM_010}
 *   @traces_to{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02,
 *     LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}: @p{__libc_wait()} shall set
 *   @p waits_for of the calling thread to @p waiting and its @p wait_number to
 *   a number that is greater than that of each wait before, and increment the
 *   number at @p waiting, before the thread waits.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}: @p{__libc_wait()} shall call
 *   @p jet_msection_wait_until() once with the section
 *   @p{__libc_thread_section}, @p{CLOCK_REALTIME} and the time that
 *   @p time_of() gives for @p limit, and return its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_03}: If @p waits_for of the
 *   thread is NULL after the wait, @p{__libc_wait()} shall leave the number at
 *   @p waiting as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_04}: If @p waits_for of the
 *   thread is not NULL after the wait, @p{__libc_wait()} shall set it to NULL
 *   and decrement the number at @p waiting.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02,
 *     HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_03}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * 2. Set @p until to @p{time_of(limit)}.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}
 * 3. Set @p{self->waits_for} to @p waiting.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * 4. Set @p{self->wait_number} to @p next_number.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * 5. Increment @p next_number. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * 6. Increment @p{*waiting}. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_01}
 * 7. Call @p jet_msection_wait_until() with the arguments the address of
 *    @p{__libc_thread_section}, @p{CLOCK_REALTIME} and the address of @p until,
 *    and store the result in @p error.
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}
 * 8. If @p{self->waits_for} is not NULL:
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_04}
 *    1. Set @p{self->waits_for} to @p NULL.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_04}
 *    2. Decrement @p{*waiting}. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_04}
 * 9. Return @p error. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAIT_02}
 *
 * @calls
 * - time_of()
 * - lja_do_syscall()
 */
int __libc_wait(unsigned int *waiting, const struct timespec *limit)
{
    static uint64_t next_number = 0U;
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    const pok_time_t until = time_of(limit);
    int32_t error;

    self->waits_for = waiting;
    self->wait_number = next_number;
    next_number++;
    (*waiting)++;
    error = jet_msection_wait_until(&__libc_thread_section, CLOCK_REALTIME,
                                    &until);
    if (self->waits_for != NULL) {
        // The wait has ended by itself, and nobody has given it anything.
        self->waits_for = NULL;
        (*waiting)--;
    }

    return error;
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
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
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
 *   @p{__libc_wake_first()} shall set @p waits_for of this thread to NULL,
 *   decrement the number at @p waiting and call @p msection_notify() once with
 *   @p{__libc_thread_section} and the thread.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_02}: If
 *   @p msection_notify() returns @p{EOK}, @p{__libc_wake_first()} shall return
 *   the ID of this thread.
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_03}: If
 *   @p msection_notify() doesn't return @p{EOK}, @p{__libc_wake_first()} shall
 *   go on with the next result of @p first_waiting().
 *   @traced_from{HLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_04}: If @p first_waiting()
 *   returns @p{PTHREAD_ID_NONE}, @p{__libc_wake_first()} shall return it
 *   without calling @p msection_notify() again.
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
 *    1. Set @p{posix_config_threads[first].waits_for} to @p NULL.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}
 *    2. Decrement @p{*waiting}.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}
 *    3. Set @p is_awake to
 *       @p{msection_notify(&__libc_thread_section, first) == EOK}.
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_01}
 *    4. If @p is_awake is false:
 *       @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_03}
 *       1. Set @p first to @p{first_waiting(waiting)}.
 * 4. Return @p first. @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_WAIT___LIBC_WAKE_FIRST_04}
 *
 * @calls
 * - first_waiting()
 * - msection_notify()
 */
uint32_t __libc_wake_first(unsigned int *waiting)
{
    uint32_t first = first_waiting(waiting);
    bool is_awake = false;

    while ((first != PTHREAD_ID_NONE) && !is_awake) {
        posix_config_threads[first].waits_for = NULL;
        (*waiting)--;
        is_awake = msection_notify(&__libc_thread_section,
                                   (pok_thread_id_t) first) == EOK;
        if (!is_awake) {
            // Its time limit has just ended the wait: it gets nothing.
            first = first_waiting(waiting);
        }
    }

    return first;
}
