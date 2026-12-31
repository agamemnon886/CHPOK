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

// timer_settime(), timer_gettime() and timer_getoverrun() of libc.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): it is a part of the
	library that provides <time.h>.
*/

/**
 * @file
 * timer_settime(), timer_gettime() and timer_getoverrun().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "timer_internal.h"

/**
 * @funcname get_times
 *
 * @description
 * Reads how long a timer still runs, and its period. Called in the critical
 * section of the threads.
 *
 * @params
 * @table
 * @row{timer, const __libc_timer_t *, [in] The timer.}
 * @row{value, struct itimerspec *, [out] The times.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_GET_TIMES_01}: @p get_times() shall store at
 *   @p value how long the timer still runs, 0 if it is disarmed, and its
 *   period, 0 if it has none.
 *   @traced_from{SRQ_LIBC_TIMER_013}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_GET_TIMES_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_GET_TIMES_01}: @p get_times() shall store
 *   the result of @p{__libc_timer_left()} for @p timer in @p it_value at
 *   @p value, and @p period of @p timer in @p{it_interval}, each with
 *   @p{__libc_time_split()}.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_GET_TIMES_01}
 *
 * @design
 * 1. Call @p{__libc_time_split()} with the arguments
 *    @p{__libc_timer_left(timer)} and the address of @p{value->it_value}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_GET_TIMES_01}
 * 2. Call @p{__libc_time_split()} with the arguments @p{timer->period} and the
 *    address of @p{value->it_interval}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_GET_TIMES_01}
 *
 * @calls
 * - `__libc_timer_left()`
 * - `__libc_time_split()`
 */
static void get_times(const __libc_timer_t *timer, struct itimerspec *value)
{
    __libc_time_split(__libc_timer_left(timer), &value->it_value);
    __libc_time_split(timer->period, &value->it_interval);
}

/**
 * @funcname is_time
 *
 * @description
 * Tells whether a timer can have a time: it isn't negative, and its nanoseconds
 * are less than a second.
 *
 * @params
 * @table
 * @row{t, const struct timespec *, [in] The time.}
 * @endtable
 *
 * @return true if it can, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_IS_TIME_01}: If neither the seconds nor the
 *   nanoseconds at @p t are negative, and the nanoseconds are less than
 *   1000000000, @p is_time() shall return true.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_IS_TIME_01}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_IS_TIME_02}: If the seconds or the
 *   nanoseconds at @p t are negative, or the nanoseconds are 1000000000 or
 *   more, @p is_time() shall return false.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_IS_TIME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_IS_TIME_01}: If @p tv_sec at @p t is not
 *   negative and @p{__libc_is_limit()} returns true for @p t, @p is_time()
 *   shall return true.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_IS_TIME_01}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_IS_TIME_02}: If @p tv_sec at @p t is
 *   negative or @p{__libc_is_limit()} returns false for @p t, @p is_time()
 *   shall return false.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_IS_TIME_02}
 *
 * @design
 * 1. Return whether @p{t->tv_sec} is greater than or equal to @p{0} and
 *    @p{__libc_is_limit(t)} is true.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_IS_TIME_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_IS_TIME_02}
 *
 * @calls
 * - `__libc_is_limit()`
 */
static bool is_time(const struct timespec *t)
{
    return (t->tv_sec >= 0) && __libc_is_limit(t);
}

/**
 * @funcname set_times
 *
 * @description
 * Sets the times of a timer. An absolute time of CLOCK_REALTIME is refused,
 * although POSIX allows it: the FACE Technical Standard 3.2 (4.1.1.3) requires
 * that, as another partition can set this clock.
 *
 * Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{timer, __libc_timer_t *, [in,out] The timer.}
 * @row{flags, int, [in] TIMER_ABSTIME if the time is one of the clock, 0 if it
 *   is an interval.}
 * @row{value, const struct itimerspec *, [in] The times.}
 * @endtable
 *
 * @return 0, or EINVAL if the timer can't have these times.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The number to return}
 * @row{first, const struct timespec *, When the timer expires first}
 * @row{period, int64_t, The period in nanoseconds}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01}: If @p it_value at @p value is
 *   0, @p set_times() shall disarm the timer and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01,
 *     LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_02}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_02}: If @p it_value is greater
 *   than 0, both times are possible ones, and @p flags does not have
 *   @p{TIMER_ABSTIME}, @p set_times() shall let the timer expire after this
 *   interval and then with the period @p it_interval, and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_04}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_03}: If @p it_value is greater
 *   than 0, both times are possible ones, @p flags has @p{TIMER_ABSTIME}, and
 *   the clock of the timer is @p{CLOCK_MONOTONIC}, @p set_times() shall let the
 *   timer expire at this time of the clock, at once if it is over, and then
 *   with the period @p it_interval, and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_05}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_04}: If @p it_value is greater
 *   than 0, @p flags has @p{TIMER_ABSTIME}, and the clock of the timer is
 *   @p{CLOCK_REALTIME}, @p set_times() shall return @p{EINVAL} and leave the
 *   timer as it is.
 *   @traced_from{SRQ_LIBC_TIMER_010}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_06}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_05}: If @p it_value is not 0, and
 *   one of both times is not a possible one, @p set_times() shall return
 *   @p{EINVAL} and leave the timer as it is.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01}: If @p tv_sec and @p tv_nsec
 *   of @p it_value at @p value are 0, and @p is_time() returns true for
 *   @p it_interval, @p set_times() shall call @p{__libc_timer_arm()} once with
 *   @p timer, 0 and the nanoseconds of @p it_interval, and return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_02}: If both are 0, and
 *   @p is_time() returns false for @p it_interval, @p set_times() shall call
 *   @p{__libc_timer_arm()} once with @p timer, 0 and 0, and return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_03}: If one of them is not 0, and
 *   @p is_time() returns false for @p it_value or for @p it_interval,
 *   @p set_times() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_05}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_04}: If one of them is not 0,
 *   @p is_time() returns true for both, and the bit @p{TIMER_ABSTIME} of
 *   @p flags is 0, @p set_times() shall call @p{__libc_timer_arm()} once with
 *   @p timer, the sum of @p{__libc_time_now()} and the nanoseconds of
 *   @p it_value, and the nanoseconds of @p it_interval, and return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_02}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_05}: If the same is the case, but
 *   the bit is 1, and @p clock_id of @p timer is @p{CLOCK_MONOTONIC},
 *   @p set_times() shall call @p{__libc_timer_arm()} once with @p timer and the
 *   nanoseconds of both, and return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_03}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_06}: If the same is the case, but
 *   the bit is 1, and @p clock_id of @p timer is not @p{CLOCK_MONOTONIC},
 *   @p set_times() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_SET_TIMES_04}
 *
 * @design
 * 1. Set @p first to the address of @p{value->it_value}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_02},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_03}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_02},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_04},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_05}
 * 3. If @p{first->tv_sec} is equal to @p{0} and @p{first->tv_nsec} is equal to
 *    @p{0}: @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_02}
 *    1. Set @p period to @p 0. @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_02}
 *    2. If @p{is_time(&value->it_interval)} is true:
 *       @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01}
 *       1. Set @p period to @p{__libc_time_nsecs(&value->it_interval)}.
 *    3. Call @p{__libc_timer_arm()} with the arguments @p timer, @p 0 and
 *       @p period.
 * 4. Otherwise, if @p{is_time(first)} is false or
 *    @p{is_time(&value->it_interval)} is false:
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_03}
 *    1. Set @p error to @p{EINVAL}.
 * 5. Otherwise, if @p{(unsigned int) flags & (unsigned int) TIMER_ABSTIME} is
 *    equal to @p{0U}: @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_04}
 *    1. Call @p{__libc_timer_arm()} with the arguments @p timer,
 *       @p{__libc_time_add(__libc_time_now(), __libc_time_nsecs(first))} and
 *       @p{__libc_time_nsecs(&value->it_interval)}.
 * 6. Otherwise, if @p{timer->clock_id} is equal to @p{CLOCK_MONOTONIC}:
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_05}
 *    1. Call @p{__libc_timer_arm()} with the arguments @p timer,
 *       @p{__libc_time_nsecs(first)} and
 *       @p{__libc_time_nsecs(&value->it_interval)}.
 * 7. Otherwise: @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_06}
 *    1. Set @p error to @p{EINVAL}.
 * 8. Return @p error. @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_02},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_03},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_04},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_05},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_SET_TIMES_06}
 *
 * @calls
 * - is_time()
 * - `__libc_time_nsecs()`
 * - `__libc_timer_arm()`
 * - `__libc_time_now()`
 * - `__libc_time_add()`
 */
static int set_times(__libc_timer_t *timer, int flags,
                     const struct itimerspec *value)
{
    const struct timespec *first = &value->it_value;
    int error = 0;

    if ((first->tv_sec == 0) && (first->tv_nsec == 0)) {
        // It is disarmed. Then the standard doesn't look at the period.
        int64_t period = 0;

        if (is_time(&value->it_interval)) {
            period = __libc_time_nsecs(&value->it_interval);
        }
        __libc_timer_arm(timer, 0, period);
    } else if (!is_time(first) || !is_time(&value->it_interval)) {
        error = EINVAL;
    } else if (((unsigned int) flags & (unsigned int) TIMER_ABSTIME) == 0U) {
        __libc_timer_arm(timer,
                         __libc_time_add(__libc_time_now(),
                                         __libc_time_nsecs(first)),
                         __libc_time_nsecs(&value->it_interval));
    } else if (timer->clock_id == CLOCK_MONOTONIC) {
        __libc_timer_arm(timer, __libc_time_nsecs(first),
                         __libc_time_nsecs(&value->it_interval));
    } else {
        // The FACE Technical Standard forbids it: another partition can set
        // CLOCK_REALTIME.
        error = EINVAL;
    }

    return error;
}

/**
 * @funcname timer_settime
 *
 * @description
 * Sets when a timer expires, and its period, or disarms it (POSIX). A signal of
 * the timer that is pending stays so.
 *
 * A period of less than 100 microseconds is rounded up to that.
 *
 * @params
 * @table
 * @row{timerid, timer_t, [in] The ID of the timer.}
 * @row{flags, int, [in] TIMER_ABSTIME if the time is one of the clock, 0 if it
 *   is an interval.}
 * @row{value, const struct itimerspec *, [in] The time, 0 to disarm the timer,
 *   and the period, 0 if it has none.}
 * @row{ovalue, struct itimerspec *, [out] How long the timer would still have
 *   run, and its last period, or NULL. It can be the same object as @p value.}
 * @endtable
 *
 * @return 0, or -1 with errno set to EINVAL if there is no such timer, or if it
 *         can't have these times.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{old, struct itimerspec, The times before}
 * @row{timer, __libc_timer_t *, The timer}
 * @row{times, const struct itimerspec, The new times}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01}: If @p timerid is the ID
 *   of a timer that can have the times at @p value, @p timer_settime() shall
 *   set them, disarm the timer if @p it_value is 0, and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_02}: If it does that and
 *   @p ovalue is not NULL, @p timer_settime() shall store at @p ovalue how long
 *   the timer would still have run before, 0 if it was disarmed, and its
 *   period.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_02}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_03}: If @p timerid is no such
 *   ID, @p timer_settime() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_TIMER_009, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_03}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_04}: If the timer can't have
 *   the times at @p value, @p timer_settime() shall set @p errno to @p{EINVAL},
 *   return -1 and leave the timer and the object at @p ovalue as they are.
 *   @traced_from{SRQ_LIBC_TIMER_009, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01,
 *     LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_04}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_05}: If @p flags has
 *   @p{TIMER_ABSTIME}, @p it_value at @p value is not 0, and the clock of the
 *   timer is @p{CLOCK_REALTIME}, @p timer_settime() shall set @p errno to
 *   @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_TIMER_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01}: If
 *   @p{__libc_timer_find()} returns a timer, @p timer_settime() shall call
 *   @p set_times() once with it, @p flags and a copy of the times at @p value,
 *   in the critical section @p{__libc_thread_section}, and return what
 *   @p{__libc_result()} makes of the result.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01,
 *     HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_04,
 *     HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_05}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_02}: If @p set_times() returns
 *   0 and @p ovalue is not NULL, @p timer_settime() shall store at @p ovalue
 *   what @p get_times() has given for the timer before.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_02}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_03}: If
 *   @p{__libc_timer_find()} returns NULL, @p timer_settime() shall store
 *   @p{EINVAL} in @p errno and return -1.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_03}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_04}: If @p set_times() does
 *   not return 0, or @p ovalue is NULL, @p timer_settime() shall write nothing
 *   at @p ovalue.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_04}
 *
 * @design
 * 1. Set @p times to the structure at @p value.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01}
 * 2. Set @p error to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_03}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01}
 * 4. Set @p timer to @p{__libc_timer_find(timerid)}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_03}
 * 5. If @p timer is not NULL:
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_02}
 *    1. Call @p get_times() with the arguments @p timer and the address of
 *       @p old. @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_02}
 *    2. Set @p error to @p{set_times(timer, flags, &times)}.
 *       @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01}
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01}
 * 7. If @p error is equal to @p{0} and @p ovalue is not NULL:
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_02},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_04}
 *    1. Set the structure at @p ovalue to @p old.
 *       @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_02}
 * 8. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_SETTIME_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_timer_find()`
 * - get_times()
 * - set_times()
 * - msection_leave()
 * - `__libc_result()`
 */
int timer_settime(timer_t timerid, int flags, const struct itimerspec *value,
                  struct itimerspec *ovalue)
{
    const struct itimerspec times = *value;
    struct itimerspec old;
    __libc_timer_t *timer;
    int error = EINVAL;

    msection_enter(&__libc_thread_section);
    timer = __libc_timer_find(timerid);
    if (timer != NULL) {
        get_times(timer, &old);
        error = set_times(timer, flags, &times);
    }
    msection_leave(&__libc_thread_section);
    if ((error == 0) && (ovalue != NULL)) {
        *ovalue = old;
    }

    return __libc_result(error);
}

/**
 * @funcname timer_gettime
 *
 * @description
 * Tells how long a timer still runs, and its period (POSIX), also if it was set
 * with an absolute time.
 *
 * @params
 * @table
 * @row{timerid, timer_t, [in] The ID of the timer.}
 * @row{value, struct itimerspec *, [out] The time that is left, 0 if the timer
 *   is disarmed, and the period, 0 if it has none.}
 * @endtable
 *
 * @return 0, or -1 with errno set to EINVAL if there is no such timer.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{timer, const __libc_timer_t *, The timer}
 * @row{times, struct itimerspec, The times}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01}: If @p timerid is the ID
 *   of a timer, @p timer_gettime() shall store at @p value how long the timer
 *   still runs, 0 if it is disarmed, and the period that it got last, 0 if it
 *   has none, and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_013}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_02}: If @p timerid is no such
 *   ID, @p timer_gettime() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_TIMER_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01}: If
 *   @p{__libc_timer_find()} returns a timer, @p timer_gettime() shall store at
 *   @p value what @p get_times() gives for it in the critical section
 *   @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_02}: If
 *   @p{__libc_timer_find()} returns NULL, @p timer_gettime() shall store
 *   @p{EINVAL} in @p errno, return -1 and write nothing at @p value.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_02}
 *
 * @design
 * 1. Set @p error to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_02}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01}
 * 3. Set @p timer to @p{__libc_timer_find(timerid)}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_02}
 * 4. If @p timer is not NULL: @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01}
 *    1. Call @p get_times() with the arguments @p timer and the address of
 *       @p times.
 *    2. Set @p error to @p 0.
 * 5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01}
 * 6. If @p error is equal to @p{0}:
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_02}
 *    1. Set the structure at @p value to @p times.
 *       @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01}
 * 7. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETTIME_02}
 *
 * @calls
 * - msection_enter()
 * - `__libc_timer_find()`
 * - get_times()
 * - msection_leave()
 * - `__libc_result()`
 */
int timer_gettime(timer_t timerid, struct itimerspec *value)
{
    struct itimerspec times;
    const __libc_timer_t *timer;
    int error = EINVAL;

    msection_enter(&__libc_thread_section);
    timer = __libc_timer_find(timerid);
    if (timer != NULL) {
        get_times(timer, &times);
        error = 0;
    }
    msection_leave(&__libc_thread_section);
    if (error == 0) {
        *value = times;
    }

    return __libc_result(error);
}

/**
 * @funcname timer_getoverrun
 *
 * @description
 * Tells how often a timer has expired between the moment in which it sent its
 * last signal and the one in which a thread got it (POSIX). These expirations
 * have sent no signals of their own.
 *
 * @params
 * @table
 * @row{timerid, timer_t, [in] The ID of the timer.}
 * @endtable
 *
 * @return The number, at most DELAYTIMER_MAX; -1 with errno set to EINVAL if
 *         there is no such timer.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @row{timer, const __libc_timer_t *, The timer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01}: If @p timerid is the
 *   ID of a timer, @p timer_getoverrun() shall return the overruns of the last
 *   signal of the timer that a thread got, and 0 if none got one.
 *   @traced_from{SRQ_LIBC_TIMER_017}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01}
 * - @hlrid{HLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_02}: If @p timerid is no
 *   such ID, @p timer_getoverrun() shall set @p errno to @p{EINVAL} and return
 *   -1.
 *   @traced_from{SRQ_LIBC_TIMER_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01}: If
 *   @p{__libc_timer_find()} returns a timer, @p timer_getoverrun() shall return
 *   its @p delivered, read in the critical section @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01}
 * - @llrid{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_02}: If
 *   @p{__libc_timer_find()} returns NULL, @p timer_getoverrun() shall store
 *   @p{EINVAL} in @p errno and return -1.
 *   @traced_from{HLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_02}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01}
 * 3. Set @p timer to @p{__libc_timer_find(timerid)}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_02}
 * 4. If @p timer is not NULL:
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01}
 *    1. Set @p result to @p{timer->delivered}.
 * 5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01}
 * 6. If @p timer is NULL: @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_02}
 *    1. Set @p result to @p{__libc_result(EINVAL)}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_01},
 *    @llrref{LLRQ_LIBC_TIMER_SETTIME_TIMER_GETOVERRUN_02}
 *
 * @calls
 * - msection_enter()
 * - `__libc_timer_find()`
 * - msection_leave()
 * - `__libc_result()`
 */
int timer_getoverrun(timer_t timerid)
{
    const __libc_timer_t *timer;
    int result = 0;

    msection_enter(&__libc_thread_section);
    timer = __libc_timer_find(timerid);
    if (timer != NULL) {
        result = timer->delivered;
    }
    msection_leave(&__libc_thread_section);
    if (timer == NULL) {
        result = __libc_result(EINVAL);
    }

    return result;
}
