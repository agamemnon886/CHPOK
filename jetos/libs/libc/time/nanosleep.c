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
 * Modified by Kirill Brazhnikov, 2026-12-31: a signal that comes just before a
 * wait ends the sleep, too.
 */

// nanosleep() and clock_nanosleep() of libc.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): it is a part of the
	library that provides <time.h>.
*/

/**
 * @file
 * nanosleep() and clock_nanosleep().
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "time_internal.h"

// How many threads sleep. Only the time or a signal ends the wait for it.
static unsigned int sleeping;

/**
 * @funcname sleep_until
 *
 * @description
 * Lets the calling thread sleep until a time of a clock, or until a function
 * has handled a signal in it.
 *
 * A signal interrupts the wait before its function runs, which happens when the
 * thread leaves the critical section. If another thread has taken the signal
 * meanwhile, this one goes on sleeping.
 *
 * @params
 * @table
 * @row{clock_id, clockid_t, [in] The clock: CLOCK_REALTIME or CLOCK_MONOTONIC.}
 * @row{limit, const struct timespec *, [in] The time.}
 * @endtable
 *
 * @return 0 if the time has come; EINTR if a function has handled a signal;
 *         EDEADLK if the thread may not wait (the error handler).
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{sleeping, unsigned int, How many threads sleep}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The result of the wait}
 * @row{handled, const uint32_t, How many signals the thread has handled at
 *   first}
 * @row{place, uint64_t, The place among the waiting threads}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01}: @p sleep_until() shall return 0
 *   as soon as the clock @p clock_id has reached the time at @p limit, but not
 *   before.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01,
 *     LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_03}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_02}: If a function handles a signal
 *   in the calling thread before that, @p sleep_until() shall return @p{EINTR}
 *   after it.
 *   @traced_from{SRQ_LIBC_TIMER_003}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_02,
 *     LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_05}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_03}: If the calling process may not
 *   wait, @p sleep_until() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01}: As long as the last result is
 *   @p{EINTR} and @p handled of the calling thread is the same as at the start,
 *   @p sleep_until() shall call @p{__libc_wait()} (again) in the critical
 *   section @p{__libc_thread_section}, with the address of @p{sleeping},
 *   @p clock_id, @p limit and the address of a number that is 0 at first.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_02}: If @p{__libc_wait()} returns
 *   @p{EINTR} and @p handled of the calling thread has changed after the
 *   section, @p sleep_until() shall return @p{EINTR}.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_02}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_03}: If @p{__libc_wait()} returns
 *   @p{ETIMEDOUT}, @p sleep_until() shall return 0.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_04}: If @p{__libc_wait()} returns
 *   another number than @p{EINTR} and @p{ETIMEDOUT}, @p sleep_until() shall
 *   return this number.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_03}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_05}: If @p handled of the calling
 *   thread has changed since the start when the thread has entered the section,
 *   @p sleep_until() shall return @p{EINTR} without calling @p{__libc_wait()}
 *   again.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_02}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_02}
 * 2. Set @p handled to @p{self->handled}.
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_02}
 * 3. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01}
 * 4. Repeat the following while @p error is equal to @p{EINTR} and
 *    @p{self->handled} is equal to @p handled (at least once):
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_02}
 *    1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    2. If @p{self->handled} is equal to @p handled:
 *       @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_01}
 *       1. Call @p{__libc_wait()} with the arguments the address of
 *          @p{sleeping}, @p clock_id, @p limit and the address of @p place, and
 *          store the result in @p error.
 *    3. Otherwise: @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_05}
 *       1. Set @p error to @p{EINTR}.
 *    4. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 * 5. If @p error is equal to @p{ETIMEDOUT}:
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_03}
 *    1. Set @p error to @p 0.
 * 6. Return @p error. @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_02},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_03},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_UNTIL_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_wait()`
 * - msection_leave()
 */
static int sleep_until(clockid_t clock_id, const struct timespec *limit)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    const uint32_t handled = self->handled;
    uint64_t place = 0U;
    int error;

    // The function that handles a signal runs in msection_leave().
    do {
        msection_enter(&__libc_thread_section);
        // A signal may have come since the last look at the number.
        if (self->handled == handled) {
            error = __libc_wait(&sleeping, clock_id, limit, &place);
        } else {
            error = EINTR;
        }
        msection_leave(&__libc_thread_section);
    } while ((error == EINTR) && (self->handled == handled));
    if (error == ETIMEDOUT) {
        error = 0;
    }

    return error;
}

/**
 * @funcname sleep_for
 *
 * @description
 * Lets the calling thread sleep for an interval. It is measured by
 * CLOCK_MONOTONIC, also for CLOCK_REALTIME: the standard wants that a new
 * calendar time doesn't change it.
 *
 * @params
 * @table
 * @row{interval, const struct timespec *, [in] The interval. Its nanoseconds
 *   are from 0 to 999999999.}
 * @row{left, struct timespec *, [out] What is left of it if a function has
 *   handled a signal meanwhile, or NULL. It can be the same object as
 *   @p interval.}
 * @endtable
 *
 * @return 0; EINTR if a function has handled a signal; EDEADLK if the thread
 *         may not wait (the error handler).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{end, const int64_t, When the interval ends, in nanoseconds}
 * @row{error, int, The number to return}
 * @row{limit, struct timespec, The same time}
 * @row{rest, int64_t, The nanoseconds that are left}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_SLEEP_FOR_01}: @p sleep_for() shall return 0 as
 *   soon as the interval at @p interval is over, but not before.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_01}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_SLEEP_FOR_02}: If a function handles a signal in
 *   the calling thread before that, and @p left is not NULL, @p sleep_for()
 *   shall store the time that is left at @p left, 0 if it is over, and return
 *   @p{EINTR}.
 *   @traced_from{SRQ_LIBC_TIMER_003}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_02,
 *     LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_03}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_SLEEP_FOR_03}: If a function handles a signal in
 *   the calling thread before that, and @p left is NULL, @p sleep_for() shall
 *   return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_TIMER_003}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_04}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_SLEEP_FOR_04}: If the calling process may not
 *   wait, @p sleep_for() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_01}: @p sleep_for() shall call
 *   @p sleep_until() once with @p{CLOCK_MONOTONIC} and the sum of
 *   @p{__libc_time_now()} and the nanoseconds of @p interval, and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_SLEEP_FOR_01}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_02}: If @p sleep_until() returns
 *   @p{EINTR}, @p left is not NULL, and this sum is not less than
 *   @p{__libc_time_now()} then, @p sleep_for() shall store the difference at
 *   @p left.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_SLEEP_FOR_02}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_03}: If @p sleep_until() returns
 *   @p{EINTR}, @p left is not NULL, and this sum is less than
 *   @p{__libc_time_now()} then, @p sleep_for() shall store 0 seconds and 0
 *   nanoseconds at @p left.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_SLEEP_FOR_02}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_04}: If @p sleep_until() returns
 *   another number than @p{EINTR}, or @p left is NULL, @p sleep_for() shall
 *   write nothing at @p left.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_SLEEP_FOR_03,
 *     HLRQ_LIBC_NANOSLEEP_SLEEP_FOR_04}
 *
 * @design
 * 1. Set @p end to
 *    @p{__libc_time_add(__libc_time_now(), __libc_time_nsecs(interval))}.
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_01}
 * 2. Call @p{__libc_time_split()} with the arguments @p end and the address of
 *    @p limit. @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_01}
 * 3. Call @p sleep_until() with the arguments @p{CLOCK_MONOTONIC} and the
 *    address of @p limit, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_01}
 * 4. If @p error is equal to @p{EINTR} and @p left is not NULL:
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_02},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_03},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_04}
 *    1. Set @p rest to @p{end - __libc_time_now()}.
 *       @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_02},
 *       @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_03}
 *    2. If @p rest is less than @p{0}:
 *       @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_03}
 *       1. Set @p rest to @p 0.
 *    3. Call @p{__libc_time_split()} with the arguments @p rest and @p left.
 *       @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_02},
 *       @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_03}
 * 5. Return @p error. @llrref{LLRQ_LIBC_NANOSLEEP_SLEEP_FOR_01}
 *
 * @calls
 * - `__libc_time_now()`
 * - `__libc_time_nsecs()`
 * - `__libc_time_add()`
 * - `__libc_time_split()`
 * - sleep_until()
 */
static int sleep_for(const struct timespec *interval, struct timespec *left)
{
    // Setting CLOCK_REALTIME doesn't change an interval.
    const int64_t end = __libc_time_add(__libc_time_now(),
                                        __libc_time_nsecs(interval));
    struct timespec limit;
    int error;

    __libc_time_split(end, &limit);
    error = sleep_until(CLOCK_MONOTONIC, &limit);
    if ((error == EINTR) && (left != NULL)) {
        int64_t rest = end - __libc_time_now();

        if (rest < 0) {
            rest = 0;
        }
        __libc_time_split(rest, left);
    }

    return error;
}

/**
 * @funcname clock_nanosleep
 *
 * @description
 * Lets the calling thread sleep for an interval, or until a time of a clock
 * (POSIX).
 *
 * A function that handles a signal in the thread ends the sleep, also with the
 * flag SA_RESTART. An application that wants to go on sleeping calls the
 * function again, with the time that is left or with the same absolute time.
 *
 * @params
 * @table
 * @row{clock_id, clockid_t, [in] The clock: CLOCK_REALTIME or CLOCK_MONOTONIC.}
 * @row{flags, int, [in] TIMER_ABSTIME if @p rqtp is a time of the clock, 0 if
 *   it is an interval.}
 * @row{rqtp, const struct timespec *, [in] The interval or the time.}
 * @row{rmtp, struct timespec *, [out] What is left of the interval if a
 *   function has handled a signal, or NULL. It can be the same object as
 *   @p rqtp.}
 * @endtable
 *
 * @return 0; EINTR if a function has handled a signal; EINVAL if there is no
 *         such clock, if it counts the processor time of the calling thread, or
 *         if the time is not a possible one; ENOTSUP if the clock counts
 *         another processor time; EDEADLK if the thread may not wait (the error
 *         handler).
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number to return}
 * @row{own_clock, const clockid_t, The clock of the processor time of the
 *   calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_01}: If @p flags does not have
 *   @p{TIMER_ABSTIME}, @p clock_nanosleep() shall return 0 as soon as the
 *   interval at @p rqtp is over, but not before.
 *   @traced_from{SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_03}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_02}: If @p flags has
 *   @p{TIMER_ABSTIME}, @p clock_nanosleep() shall return 0 as soon as the clock
 *   @p clock_id has reached the time at @p rqtp, but not before.
 *   @traced_from{SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_04}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_03}: If a function handles a
 *   signal in the calling thread before that, and @p flags does not have
 *   @p{TIMER_ABSTIME}, @p clock_nanosleep() shall store the time that is left
 *   at @p rmtp unless this is NULL, and return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_TIMER_003}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_03}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_04}: If a function handles a
 *   signal in the calling thread before that, and @p flags has
 *   @p{TIMER_ABSTIME}, @p clock_nanosleep() shall return @p{EINTR} and leave
 *   the object at @p rmtp as it is.
 *   @traced_from{SRQ_LIBC_TIMER_003}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_04}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_05}: If @p clock_id is not a
 *   clock, or the one that counts the processor time of the calling thread,
 *   @p clock_nanosleep() shall return @p{EINVAL} without sleeping.
 *   @traced_from{SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_01,
 *     LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_02}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_06}: If @p clock_id counts
 *   another processor time, @p clock_nanosleep() shall return @p{ENOTSUP}
 *   without sleeping.
 *   @traced_from{SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_02}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_07}: If the nanoseconds at
 *   @p rqtp are negative or 1000000000 or more, @p clock_nanosleep() shall
 *   return @p{EINVAL} without sleeping.
 *   @traced_from{SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_01}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_08}: If @p flags has
 *   @p{TIMER_ABSTIME} and the seconds at @p rqtp are negative,
 *   @p clock_nanosleep() shall return @p{EINVAL} without sleeping.
 *   @traced_from{SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_05}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_09}: If the calling process may
 *   not wait, @p clock_nanosleep() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_03,
 *     LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_01}: If @p clock_id is
 *   @p{CLOCK_THREAD_CPUTIME_FIRST} plus the ID of the calling thread, or
 *   @p{__libc_is_limit()} returns false for @p rqtp, @p clock_nanosleep() shall
 *   return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_05,
 *     HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_07}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_02}: If neither is the case, and
 *   @p{__libc_time_check_clock()} does not return 0 for @p clock_id,
 *   @p clock_nanosleep() shall return its result.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_05,
 *     HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_06}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_03}: If none of this is the
 *   case, and the bit @p{TIMER_ABSTIME} of @p flags is 0, @p clock_nanosleep()
 *   shall call @p sleep_for() once with @p rqtp and @p rmtp, and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_01,
 *     HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_03,
 *     HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_09}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_04}: If none of this is the
 *   case, the bit is 1, and @p tv_sec at @p rqtp is not negative,
 *   @p clock_nanosleep() shall call @p sleep_until() once with @p clock_id and
 *   @p rqtp, and return its result.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_02,
 *     HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_04,
 *     HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_09}
 * - @llrid{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_05}: If none of this is the
 *   case, the bit is 1, and @p tv_sec at @p rqtp is negative,
 *   @p clock_nanosleep() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_08}
 *
 * @design
 * 1. Set @p own_clock to
 *    @p{(clockid_t) kshd.current_thread_id + CLOCK_THREAD_CPUTIME_FIRST}.
 *    @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_01}
 * 2. Set @p error to @p{__libc_time_check_clock(clock_id)}.
 *    @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_02}
 * 3. If @p clock_id is equal to @p own_clock or @p{__libc_is_limit(rqtp)} is
 *    false: @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_01}
 *    1. Set @p error to @p{EINVAL}.
 * 4. If @p error is equal to @p{0}:
 *    @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_03},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_04},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_05}
 *    1. If @p{(unsigned int) flags & (unsigned int) TIMER_ABSTIME} is equal to
 *       @p{0U}: @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_03}
 *       1. Call @p sleep_for() with the arguments @p rqtp and @p rmtp, and
 *          store the result in @p error.
 *    2. Otherwise, if @p{rqtp->tv_sec} is greater than or equal to @p{0}:
 *       @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_04}
 *       1. Call @p sleep_until() with the arguments @p clock_id and @p rqtp,
 *          and store the result in @p error.
 *    3. Otherwise: @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_05}
 *       1. Set @p error to @p{EINVAL}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_01},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_02},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_03},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_04},
 *    @llrref{LLRQ_LIBC_NANOSLEEP_CLOCK_NANOSLEEP_05}
 *
 * @calls
 * - `__libc_time_check_clock()`
 * - `__libc_is_limit()`
 * - sleep_for()
 * - sleep_until()
 */
int clock_nanosleep(clockid_t clock_id, int flags, const struct timespec *rqtp,
                    struct timespec *rmtp)
{
    const clockid_t own_clock =
        (clockid_t) kshd.current_thread_id + CLOCK_THREAD_CPUTIME_FIRST;
    int error = __libc_time_check_clock(clock_id);

    if ((clock_id == own_clock) || !__libc_is_limit(rqtp)) {
        error = EINVAL;
    }
    if (error == 0) {
        if (((unsigned int) flags & (unsigned int) TIMER_ABSTIME) == 0U) {
            error = sleep_for(rqtp, rmtp);
        } else if (rqtp->tv_sec >= 0) {
            error = sleep_until(clock_id, rqtp);
        } else {
            // No clock has such a time.
            error = EINVAL;
        }
    }

    return error;
}

/**
 * @funcname nanosleep
 *
 * @description
 * Lets the calling thread sleep for an interval (POSIX). A function that
 * handles a signal in the thread ends the sleep, also with the flag SA_RESTART.
 *
 * @params
 * @table
 * @row{rqtp, const struct timespec *, [in] The interval.}
 * @row{rmtp, struct timespec *, [out] What is left of the interval if a
 *   function has handled a signal, or NULL. It can be the same object as
 *   @p rqtp.}
 * @endtable
 *
 * @return 0, or -1 with errno set to EINTR if a function has handled a signal,
 *         EINVAL if the interval is not a possible one, or EDEADLK if the
 *         thread may not wait (the error handler).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_NANOSLEEP_01}: @p nanosleep() shall return 0 as
 *   soon as the interval at @p rqtp is over, but not before.
 *   @traced_from{SRQ_LIBC_TIMER_001}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_NANOSLEEP_01}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_NANOSLEEP_02}: If a function handles a signal in
 *   the calling thread before that, @p nanosleep() shall store the time that is
 *   left at @p rmtp unless this is NULL, set @p errno to @p{EINTR} and return
 *   -1.
 *   @traced_from{SRQ_LIBC_TIMER_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_NANOSLEEP_01}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_NANOSLEEP_03}: If the nanoseconds at @p rqtp are
 *   negative or 1000000000 or more, @p nanosleep() shall set @p errno to
 *   @p{EINVAL} and return -1 without sleeping.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_NANOSLEEP_01}
 * - @hlrid{HLRQ_LIBC_NANOSLEEP_NANOSLEEP_04}: If the calling process may not
 *   wait, @p nanosleep() shall set @p errno to @p{EDEADLK} and return -1.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_NANOSLEEP_NANOSLEEP_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NANOSLEEP_NANOSLEEP_01}: @p nanosleep() shall call
 *   @p clock_nanosleep() once with @p{CLOCK_REALTIME}, 0, @p rqtp and @p rmtp,
 *   and return what @p{__libc_result()} makes of its result.
 *   @traced_from{HLRQ_LIBC_NANOSLEEP_NANOSLEEP_01,
 *     HLRQ_LIBC_NANOSLEEP_NANOSLEEP_02, HLRQ_LIBC_NANOSLEEP_NANOSLEEP_03,
 *     HLRQ_LIBC_NANOSLEEP_NANOSLEEP_04}
 *
 * @design
 * 1. Return @p{__libc_result(clock_nanosleep(CLOCK_REALTIME, 0, rqtp, rmtp))}.
 *    @llrref{LLRQ_LIBC_NANOSLEEP_NANOSLEEP_01}
 *
 * @calls
 * - clock_nanosleep()
 * - `__libc_result()`
 */
int nanosleep(const struct timespec *rqtp, struct timespec *rmtp)
{
    return __libc_result(clock_nanosleep(CLOCK_REALTIME, 0, rqtp, rmtp));
}
