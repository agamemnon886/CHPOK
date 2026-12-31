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
	How the timers of a partition expire.

	A thread of the library waits for the next timer. It has a higher
	priority than all threads of the application, so it runs as soon as the
	timer expires, or, if the partition has no time window then, when its
	next window begins. It sends the signal of the timer, or lets the
	thread of the timer call its function.

	All timers use CLOCK_MONOTONIC. The standard wants that for relative
	times, since setting CLOCK_REALTIME doesn't change an interval, and
	the FACE Technical Standard doesn't allow a timer with an absolute time
	of CLOCK_REALTIME.
*/

/*
	MISRA C:2025 Rule 21.5 deviation (this file): a timer sends signals.

	MISRA C:2025 Rule 21.8 deviation (this file): it calls abort() of libc,
	of which it is a part.

	MISRA C:2025 Rule 21.10 deviation (this file): it is a part of the
	library that provides <time.h>.
*/

/**
 * @file
 * The thread of libc that waits for the timers.
 */

#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "../signal/signal_internal.h"
#include "timer_internal.h"

// Whether the thread waits: 1 or 0. Its address stands for all timers.
static unsigned int waiting;

/**
 * @funcname add_overruns
 *
 * @description
 * Adds expirations of a timer to its overruns. More than DELAYTIMER_MAX aren't
 * counted.
 *
 * @params
 * @table
 * @row{overruns, int, [in] The overruns until now, not negative.}
 * @row{more, int64_t, [in] How many are new, not negative.}
 * @endtable
 *
 * @return The sum, at most DELAYTIMER_MAX.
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
 * - @hlrid{HLRQ_LIBC_TIMER_ADD_OVERRUNS_01}: If the sum of @p overruns and
 *   @p more is less than @p{DELAYTIMER_MAX}, @p add_overruns() shall return it.
 *   @traced_from{SRQ_LIBC_TIMER_017}
 *   @traces_to{LLRQ_LIBC_TIMER_ADD_OVERRUNS_01}
 * - @hlrid{HLRQ_LIBC_TIMER_ADD_OVERRUNS_02}: If this sum is @p{DELAYTIMER_MAX}
 *   or more, @p add_overruns() shall return @p{DELAYTIMER_MAX}.
 *   @traced_from{SRQ_LIBC_TIMER_017}
 *   @traces_to{LLRQ_LIBC_TIMER_ADD_OVERRUNS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_ADD_OVERRUNS_01}: If @p more is less than
 *   @p{DELAYTIMER_MAX} minus @p overruns, @p add_overruns() shall return the
 *   sum of both.
 *   @traced_from{HLRQ_LIBC_TIMER_ADD_OVERRUNS_01}
 * - @llrid{LLRQ_LIBC_TIMER_ADD_OVERRUNS_02}: If @p more is not less than
 *   @p{DELAYTIMER_MAX} minus @p overruns, @p add_overruns() shall return
 *   @p{DELAYTIMER_MAX}.
 *   @traced_from{HLRQ_LIBC_TIMER_ADD_OVERRUNS_02}
 *
 * @design
 * 1. Set @p result to @p{DELAYTIMER_MAX}.
 *    @llrref{LLRQ_LIBC_TIMER_ADD_OVERRUNS_02}
 * 2. If @p more is less than @p{(int64_t) DELAYTIMER_MAX - overruns}:
 *    @llrref{LLRQ_LIBC_TIMER_ADD_OVERRUNS_01}
 *    1. Set @p result to @p{overruns + (int) more}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_TIMER_ADD_OVERRUNS_01},
 *    @llrref{LLRQ_LIBC_TIMER_ADD_OVERRUNS_02}
 *
 * @calls
 * None.
 */
static int add_overruns(int overruns, int64_t more)
{
    int result = DELAYTIMER_MAX;

    if (more < ((int64_t) DELAYTIMER_MAX - overruns)) {
        result = overruns + (int) more;
    }

    return result;
}

/**
 * @funcname send_signal
 *
 * @description
 * Sends the signal of a timer that has expired. If its last signal is still
 * pending, there is no other one: the timer counts an overrun for each
 * expiration. If it has expired more than once, all but the first one are
 * overruns, too.
 *
 * Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{timer, __libc_timer_t *, [in,out] The timer.}
 * @row{count, int64_t, [in] How often it has expired since the last time, at
 *   least once.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_SEND_SIGNAL_01}: If no signal of the timer is
 *   pending, @p send_signal() shall send its signal to the partition once, and
 *   count the expirations after the first one as overruns of this signal.
 *   @traced_from{SRQ_LIBC_TIMER_005, SRQ_LIBC_TIMER_012, SRQ_LIBC_TIMER_017}
 *   @traces_to{LLRQ_LIBC_TIMER_SEND_SIGNAL_02, LLRQ_LIBC_TIMER_SEND_SIGNAL_03}
 * - @hlrid{HLRQ_LIBC_TIMER_SEND_SIGNAL_02}: If a signal of the timer is
 *   pending, @p send_signal() shall send no other one, and add all expirations
 *   to the overruns of this signal.
 *   @traced_from{SRQ_LIBC_TIMER_012, SRQ_LIBC_TIMER_017}
 *   @traces_to{LLRQ_LIBC_TIMER_SEND_SIGNAL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_SEND_SIGNAL_01}: If @p is_pending of @p timer is
 *   true, @p send_signal() shall set its @p overruns to the result of
 *   @p add_overruns() for @p overruns and @p{count}, and send nothing.
 *   @traced_from{HLRQ_LIBC_TIMER_SEND_SIGNAL_02}
 * - @llrid{LLRQ_LIBC_TIMER_SEND_SIGNAL_02}: If @p is_pending is false,
 *   @p send_signal() shall first set @p overruns to the result of
 *   @p add_overruns() for 0 and @p count minus 1, and @p is_pending to true.
 *   @traced_from{HLRQ_LIBC_TIMER_SEND_SIGNAL_01}
 * - @llrid{LLRQ_LIBC_TIMER_SEND_SIGNAL_03}: If @p is_pending was false,
 *   @p send_signal() shall then call @p{__libc_signal_send()} once with the
 *   address of @p info of @p timer.
 *   @traced_from{HLRQ_LIBC_TIMER_SEND_SIGNAL_01}
 *
 * @design
 * 1. If @p{timer->is_pending} is true: @llrref{LLRQ_LIBC_TIMER_SEND_SIGNAL_01}
 *    1. Set @p{timer->overruns} to @p{add_overruns(timer->overruns, count)}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_TIMER_SEND_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_TIMER_SEND_SIGNAL_03}
 *    1. Set @p{timer->overruns} to @p{add_overruns(0, count - 1)}.
 *       @llrref{LLRQ_LIBC_TIMER_SEND_SIGNAL_02}
 *    2. Set @p{timer->is_pending} to true.
 *       @llrref{LLRQ_LIBC_TIMER_SEND_SIGNAL_02}
 *    3. Call @p{__libc_signal_send()} with the address of @p{timer->info}, and
 *       discard the result. @llrref{LLRQ_LIBC_TIMER_SEND_SIGNAL_03}
 *
 * @calls
 * - add_overruns()
 * - `__libc_signal_send()`
 */
static void send_signal(__libc_timer_t *timer, int64_t count)
{
    if (timer->is_pending) {
        timer->overruns = add_overruns(timer->overruns, count);
    } else {
        timer->overruns = add_overruns(0, count - 1);
        // Before the signal, which a thread may get at once.
        timer->is_pending = true;
        // The timer has a place for its signal: there is no error.
        (void) __libc_signal_send(&timer->info);
    }
}

/**
 * @funcname request_calls
 *
 * @description
 * Lets the thread of a timer that has expired call its function, once for each
 * expiration. If the function still runs, the calls wait.
 *
 * Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{timer, __libc_timer_t *, [in,out] The timer.}
 * @row{count, int64_t, [in] How often it has expired since the last time, at
 *   least once.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_REQUEST_CALLS_01}: @p request_calls() shall let the
 *   thread of the timer call its function @p count times more.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_REQUEST_CALLS_01,
 *     LLRQ_LIBC_TIMER_REQUEST_CALLS_03}
 * - @hlrid{HLRQ_LIBC_TIMER_REQUEST_CALLS_02}: If the calls that wait would be
 *   more than the largest @p{unsigned int}, @p request_calls() shall let this
 *   number wait.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_REQUEST_CALLS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_REQUEST_CALLS_01}: If @p count is less than
 *   @p{UINT_MAX} minus @p calls of @p timer, @p request_calls() shall add
 *   @p count to @p{calls}.
 *   @traced_from{HLRQ_LIBC_TIMER_REQUEST_CALLS_01}
 * - @llrid{LLRQ_LIBC_TIMER_REQUEST_CALLS_02}: If @p count is not less than
 *   @p{UINT_MAX} minus @p calls of @p timer, @p request_calls() shall set
 *   @p calls to @p{UINT_MAX}.
 *   @traced_from{HLRQ_LIBC_TIMER_REQUEST_CALLS_02}
 * - @llrid{LLRQ_LIBC_TIMER_REQUEST_CALLS_03}: Then @p request_calls() shall
 *   call @p{__libc_wake_first()} once with the address of @p waiting of
 *   @p{timer}.
 *   @traced_from{HLRQ_LIBC_TIMER_REQUEST_CALLS_01}
 *
 * @design
 * 1. If @p count is less than @p{(int64_t) (UINT_MAX - timer->calls)}:
 *    @llrref{LLRQ_LIBC_TIMER_REQUEST_CALLS_01}
 *    1. Set @p{timer->calls} to @p{timer->calls + (unsigned int) count}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_TIMER_REQUEST_CALLS_02}
 *    1. Set @p{timer->calls} to @p{UINT_MAX}.
 * 3. Call @p{__libc_wake_first()} with the address of @p{timer->waiting}, and
 *    discard the result. @llrref{LLRQ_LIBC_TIMER_REQUEST_CALLS_03}
 *
 * @calls
 * - `__libc_wake_first()`
 */
static void request_calls(__libc_timer_t *timer, int64_t count)
{
    if (count < (int64_t) (UINT_MAX - timer->calls)) {
        timer->calls += (unsigned int) count;
    } else {
        timer->calls = UINT_MAX;
    }
    (void) __libc_wake_first(&timer->waiting);
}

/**
 * @funcname expire
 *
 * @description
 * Does what a timer has to do when it expires, and sets when it expires next. A
 * timer with a period can have expired more than once before the thread of the
 * library could run. The next time is a multiple of the period after the first
 * one, so that the times don't drift.
 *
 * Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{timer, __libc_timer_t *, [in,out] The timer.}
 * @row{now, int64_t, [in] The time in nanoseconds, not before that of the
 *   timer.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, int64_t, How often it has expired}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_EXPIRE_01}: If the timer has a period, @p expire()
 *   shall let it expire next at the first time after @p now that is a multiple
 *   of the period after its last one.
 *   @traced_from{SRQ_LIBC_TIMER_009, SRQ_LIBC_TIMER_011}
 *   @traces_to{LLRQ_LIBC_TIMER_EXPIRE_01}
 * - @hlrid{HLRQ_LIBC_TIMER_EXPIRE_02}: If the timer has no period, @p expire()
 *   shall disarm it.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER_EXPIRE_02}
 * - @hlrid{HLRQ_LIBC_TIMER_EXPIRE_03}: If the timer sends a signal, @p expire()
 *   shall let it be sent, or count overruns, for all expirations until @p{now}.
 *   @traced_from{SRQ_LIBC_TIMER_005, SRQ_LIBC_TIMER_012, SRQ_LIBC_TIMER_017}
 *   @traces_to{LLRQ_LIBC_TIMER_EXPIRE_03}
 * - @hlrid{HLRQ_LIBC_TIMER_EXPIRE_04}: If the timer calls a function,
 *   @p expire() shall let the function be called once for each expiration until
 *   @p{now}.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_EXPIRE_04}
 * - @hlrid{HLRQ_LIBC_TIMER_EXPIRE_05}: If the timer tells nobody, @p expire()
 *   shall only do the first of this.
 *   @traced_from{SRQ_LIBC_TIMER_007}
 *   @traces_to{LLRQ_LIBC_TIMER_EXPIRE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_EXPIRE_01}: If @p period of @p timer is greater than
 *   0, @p expire() shall count the expirations as 1 plus the whole periods from
 *   its @p expiry to @p now, and set @p expiry to the sum of @p expiry and this
 *   number of periods, at most @p{TIME_NEVER}.
 *   @traced_from{HLRQ_LIBC_TIMER_EXPIRE_01}
 * - @llrid{LLRQ_LIBC_TIMER_EXPIRE_02}: If @p period of @p timer is 0,
 *   @p expire() shall count one expiration, and set @p expiry to 0.
 *   @traced_from{HLRQ_LIBC_TIMER_EXPIRE_02}
 * - @llrid{LLRQ_LIBC_TIMER_EXPIRE_03}: If @p notify of @p timer is
 *   @p{SIGEV_SIGNAL}, @p expire() shall call @p send_signal() once with
 *   @p timer and the number of expirations.
 *   @traced_from{HLRQ_LIBC_TIMER_EXPIRE_03}
 * - @llrid{LLRQ_LIBC_TIMER_EXPIRE_04}: If @p notify of @p timer is
 *   @p{SIGEV_THREAD}, @p expire() shall call @p request_calls() once with
 *   @p timer and the number of expirations.
 *   @traced_from{HLRQ_LIBC_TIMER_EXPIRE_04}
 * - @llrid{LLRQ_LIBC_TIMER_EXPIRE_05}: If @p notify of @p timer is neither of
 *   them, @p expire() shall call neither function.
 *   @traced_from{HLRQ_LIBC_TIMER_EXPIRE_05}
 *
 * @design
 * 1. Set @p count to @p 1. @llrref{LLRQ_LIBC_TIMER_EXPIRE_01},
 *    @llrref{LLRQ_LIBC_TIMER_EXPIRE_02}
 * 2. If @p{timer->period} is greater than @p{0}:
 *    @llrref{LLRQ_LIBC_TIMER_EXPIRE_01}
 *    1. Set @p count to @p{count + ((now - timer->expiry) / timer->period)}.
 *    2. Set @p{timer->expiry} to
 *       @p{__libc_time_add(timer->expiry, (count - 1) * timer->period)}.
 *    3. Set @p{timer->expiry} to
 *       @p{__libc_time_add(timer->expiry, timer->period)}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_TIMER_EXPIRE_02}
 *    1. Set @p{timer->expiry} to @p 0.
 * 4. If @p{timer->notify} is equal to @p{SIGEV_SIGNAL}:
 *    @llrref{LLRQ_LIBC_TIMER_EXPIRE_03}, @llrref{LLRQ_LIBC_TIMER_EXPIRE_05}
 *    1. Call @p send_signal() with the arguments @p timer and @p count.
 *       @llrref{LLRQ_LIBC_TIMER_EXPIRE_03}
 * 5. Otherwise, if @p{timer->notify} is equal to @p{SIGEV_THREAD}:
 *    @llrref{LLRQ_LIBC_TIMER_EXPIRE_04}, @llrref{LLRQ_LIBC_TIMER_EXPIRE_05}
 *    1. Call @p request_calls() with the arguments @p timer and @p count.
 *       @llrref{LLRQ_LIBC_TIMER_EXPIRE_04}
 *
 * @calls
 * - `__libc_time_add()`
 * - send_signal()
 * - request_calls()
 */
static void expire(__libc_timer_t *timer, int64_t now)
{
    int64_t count = 1;

    if (timer->period > 0) {
        // It may have expired more than once before this thread could run.
        count += (now - timer->expiry) / timer->period;
        timer->expiry = __libc_time_add(timer->expiry,
                                        (count - 1) * timer->period);
        timer->expiry = __libc_time_add(timer->expiry, timer->period);
    } else {
        timer->expiry = 0;
    }
    if (timer->notify == SIGEV_SIGNAL) {
        send_signal(timer, count);
    } else if (timer->notify == SIGEV_THREAD) {
        request_calls(timer, count);
    } else {
        // SIGEV_NONE: only timer_gettime() shows it.
    }
}

/**
 * @funcname expire_all
 *
 * @description
 * Lets all timers expire whose time has come. Called in the critical section of
 * the threads.
 *
 * @return true if there was one, false if not.
 *
 * @globals
 * @table
 * @row{posix_config_timers, __libc_timer_t[], The timers of the partition}
 * @row{posix_config_timers_n, const uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a timer}
 * @row{now, const int64_t, The time in nanoseconds}
 * @row{result, bool, Whether one has expired}
 * @row{timer, __libc_timer_t *, A timer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_EXPIRE_ALL_01}: If the time of at least one timer
 *   has come, @p expire_all() shall let all these timers expire and return
 *   true.
 *   @traced_from{SRQ_LIBC_TIMER_011}
 *   @traces_to{LLRQ_LIBC_TIMER_EXPIRE_ALL_01, LLRQ_LIBC_TIMER_EXPIRE_ALL_02}
 * - @hlrid{HLRQ_LIBC_TIMER_EXPIRE_ALL_02}: If the time of no timer has come,
 *   @p expire_all() shall return false.
 *   @traced_from{SRQ_LIBC_TIMER_011}
 *   @traces_to{LLRQ_LIBC_TIMER_EXPIRE_ALL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_EXPIRE_ALL_01}: @p expire_all() shall call
 *   @p expire() with the time that @p{__libc_time_now()} has given once at the
 *   start, once for each of the first @p{posix_config_timers_n} timers whose
 *   @p expiry is not 0 and not after this time.
 *   @traced_from{HLRQ_LIBC_TIMER_EXPIRE_ALL_01}
 * - @llrid{LLRQ_LIBC_TIMER_EXPIRE_ALL_02}: If it has called @p expire(),
 *   @p expire_all() shall return true.
 *   @traced_from{HLRQ_LIBC_TIMER_EXPIRE_ALL_01}
 * - @llrid{LLRQ_LIBC_TIMER_EXPIRE_ALL_03}: If @p expiry of each timer is 0 or
 *   after this time, @p expire_all() shall return false.
 *   @traced_from{HLRQ_LIBC_TIMER_EXPIRE_ALL_02}
 *
 * @design
 * 1. Set @p now to @p{__libc_time_now()}.
 *    @llrref{LLRQ_LIBC_TIMER_EXPIRE_ALL_01}
 * 2. Set @p result to false. @llrref{LLRQ_LIBC_TIMER_EXPIRE_ALL_03}
 * 3. Set @p i to @p{0U}; then while @p i is less than
 *    @p{posix_config_timers_n}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_TIMER_EXPIRE_ALL_01},
 *    @llrref{LLRQ_LIBC_TIMER_EXPIRE_ALL_03}
 *    1. Set @p timer to the address of @p{posix_config_timers[i]}.
 *    2. If @p{timer->expiry} is not equal to @p{0} and is less than or equal to
 *       @p now:
 *       1. Call @p expire() with the arguments @p timer and @p now.
 *          @llrref{LLRQ_LIBC_TIMER_EXPIRE_ALL_01}
 *       2. Set @p result to true. @llrref{LLRQ_LIBC_TIMER_EXPIRE_ALL_02}
 * 4. Return @p result. @llrref{LLRQ_LIBC_TIMER_EXPIRE_ALL_02},
 *    @llrref{LLRQ_LIBC_TIMER_EXPIRE_ALL_03}
 *
 * @calls
 * - `__libc_time_now()`
 * - expire()
 */
static bool expire_all(void)
{
    const int64_t now = __libc_time_now();
    bool result = false;

    for (uint32_t i = 0U; i < posix_config_timers_n; i++) {
        __libc_timer_t *timer = &posix_config_timers[i];

        if ((timer->expiry != 0) && (timer->expiry <= now)) {
            expire(timer, now);
            result = true;
        }
    }

    return result;
}

/**
 * @funcname wait_for_next
 *
 * @description
 * Waits until the next timer expires, or until __libc_timer_arm() gives a timer
 * another time. Without an armed timer, only this ends the wait. Called in the
 * critical section of the threads, which the thread leaves while it waits.
 *
 * @globals
 * @table
 * @row{posix_config_timers, __libc_timer_t[], The timers of the partition}
 * @row{posix_config_timers_n, const uint32_t, How many there are}
 * @row{waiting, unsigned int, Whether the thread waits}
 * @endtable
 *
 * @locals
 * @table
 * @row{expiry, const int64_t, When a timer expires}
 * @row{i, uint32_t, The index of a timer}
 * @row{limit, struct timespec, When the next one expires}
 * @row{next, int64_t, The same in nanoseconds}
 * @row{place, uint64_t, The place among the waiting threads: there is only one}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_WAIT_FOR_NEXT_01}: @p wait_for_next() shall return
 *   when the first of the armed timers expires, or when a timer gets another
 *   time.
 *   @traced_from{SRQ_LIBC_TIMER_011}
 *   @traces_to{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_01}
 * - @hlrid{HLRQ_LIBC_TIMER_WAIT_FOR_NEXT_02}: If no timer is armed,
 *   @p wait_for_next() shall return when a timer gets a time.
 *   @traced_from{SRQ_LIBC_TIMER_011}
 *   @traces_to{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_01}: @p wait_for_next() shall call
 *   @p{__libc_wait()} once with the address of @p{waiting},
 *   @p{CLOCK_MONOTONIC}, the least @p expiry of the first
 *   @p{posix_config_timers_n} timers that is not 0, and the address of a number
 *   that is 0.
 *   @traced_from{HLRQ_LIBC_TIMER_WAIT_FOR_NEXT_01}
 * - @llrid{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_02}: If @p expiry of all timers is 0,
 *   the time that @p wait_for_next() gives to @p{__libc_wait()} shall be
 *   @p{TIME_NEVER}.
 *   @traced_from{HLRQ_LIBC_TIMER_WAIT_FOR_NEXT_02}
 *
 * @design
 * 1. Set @p next to @p{TIME_NEVER}. @llrref{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_02}
 * 2. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_01}
 * 3. Set @p i to @p{0U}; then while @p i is less than
 *    @p{posix_config_timers_n}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_01},
 *    @llrref{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_02}
 *    1. Set @p expiry to @p{posix_config_timers[i].expiry}.
 *    2. If @p expiry is not equal to @p{0} and is less than @p next:
 *       @llrref{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_01}
 *       1. Set @p next to @p expiry.
 * 4. Call @p{__libc_time_split()} with the arguments @p next and the address of
 *    @p limit. @llrref{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_01},
 *    @llrref{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_02}
 * 5. Call @p{__libc_wait()} with the arguments the address of @p{waiting},
 *    @p{CLOCK_MONOTONIC}, the address of @p limit and the address of @p place,
 *    and discard the result. @llrref{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_01},
 *    @llrref{LLRQ_LIBC_TIMER_WAIT_FOR_NEXT_02}
 *
 * @calls
 * - `__libc_time_split()`
 * - `__libc_wait()`
 */
static void wait_for_next(void)
{
    int64_t next = TIME_NEVER;
    struct timespec limit;
    uint64_t place = 0U;

    for (uint32_t i = 0U; i < posix_config_timers_n; i++) {
        const int64_t expiry = posix_config_timers[i].expiry;

        if ((expiry != 0) && (expiry < next)) {
            next = expiry;
        }
    }
    __libc_time_split(next, &limit);
    (void) __libc_wait(&waiting, CLOCK_MONOTONIC, &limit, &place);
}

/**
 * @funcname run_timers
 *
 * @description
 * The thread of the library that waits for the timers. It never ends.
 *
 * After timers have expired, it leaves the critical section as a function does
 * that has sent signals. So the threads that get them can run before it waits.
 * Then it looks at all timers again, as they may have changed meanwhile.
 *
 * @params
 * @table
 * @row{arg, void *, [in] The argument of a thread, which isn't used.}
 * @endtable
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_RUN_TIMERS_01}: @p run_timers() shall let each timer
 *   expire as soon as its time has come and the thread can run.
 *   @traced_from{SRQ_LIBC_TIMER_011}
 *   @traces_to{LLRQ_LIBC_TIMER_RUN_TIMERS_01, LLRQ_LIBC_TIMER_RUN_TIMERS_02}
 * - @hlrid{HLRQ_LIBC_TIMER_RUN_TIMERS_02}: When it has let timers expire,
 *   @p run_timers() shall let their signals take effect.
 *   @traced_from{SRQ_LIBC_TIMER_005}
 *   @traces_to{LLRQ_LIBC_TIMER_RUN_TIMERS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_RUN_TIMERS_01}: If @p expire_all() returns true in
 *   the critical section @p{__libc_thread_section}, @p run_timers() shall leave
 *   the section with @p{__libc_signal_leave()}, and enter it again.
 *   @traced_from{HLRQ_LIBC_TIMER_RUN_TIMERS_01, HLRQ_LIBC_TIMER_RUN_TIMERS_02}
 * - @llrid{LLRQ_LIBC_TIMER_RUN_TIMERS_02}: If @p expire_all() returns false,
 *   @p run_timers() shall call @p wait_for_next() once, leave the section with
 *   @p msection_leave(), and enter it again.
 *   @traced_from{HLRQ_LIBC_TIMER_RUN_TIMERS_01}
 *
 * @design
 * 1. Repeat forever: @llrref{LLRQ_LIBC_TIMER_RUN_TIMERS_01},
 *    @llrref{LLRQ_LIBC_TIMER_RUN_TIMERS_02}
 *    1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    2. If @p expire_all() returns true: @llrref{LLRQ_LIBC_TIMER_RUN_TIMERS_01}
 *       1. Call @p{__libc_signal_leave()}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_TIMER_RUN_TIMERS_02}
 *       1. Call @p wait_for_next().
 *       2. Call @p msection_leave() with the address of
 *          @p{__libc_thread_section}.
 *
 * @calls
 * - msection_enter()
 * - expire_all()
 * - `__libc_signal_leave()`
 * - wait_for_next()
 * - msection_leave()
 */
static void *run_timers(void *arg)
{
    (void) arg;
    for (;;) {
        msection_enter(&__libc_thread_section);
        if (expire_all()) {
            // The threads that get the signals.
            __libc_signal_leave();
        } else {
            wait_for_next();
            msection_leave(&__libc_thread_section);
        }
    }
}

/**
 * @funcname __libc_timer_start
 *
 * @description
 * Creates the thread of the library that waits for the timers. The main process
 * of the partition does that before the partition enters the mode NORMAL.
 *
 * The thread blocks all signals, as it gets those that the creating process
 * blocks: no function that handles a signal runs in it.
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
 * @row{attr, pthread_attr_t, The attributes of the thread}
 * @row{thread, pthread_t, The ID of the thread, which nobody needs}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_START_01}: @p{__libc_timer_start()}
 *   shall create a thread that waits for the timers, with a higher priority
 *   than each thread of the application can have.
 *   @traced_from{SRQ_LIBC_TIMER_011, SRQ_LIBC_TIMER_016}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_START_01}
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_START_02}: @p{__libc_timer_start()}
 *   shall let this thread block all signals.
 *   @traced_from{SRQ_LIBC_TIMER_016}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_START_02}
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_START_03}: If the thread can't be
 *   created, @p{__libc_timer_start()} shall end the partition as @p abort()
 *   does.
 *   @traced_from{SRQ_LIBC_TIMER_016}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_START_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_START_01}: @p{__libc_timer_start()}
 *   shall call @p pthread_create() once for the function @p run_timers() with
 *   the argument NULL, with the policy @p{SCHED_FIFO}, the priority
 *   @p{PTHREAD_PRIORITY_SERVICE}, and the other attributes of
 *   @p pthread_attr_init().
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_START_01}
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_START_02}: Before that,
 *   @p{__libc_timer_start()} shall set @p blocked of the calling process in
 *   @p{posix_config_threads} to @p{SIGNALS_ALL}.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_START_02}
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_START_03}: If and only if
 *   @p pthread_create() does not return 0, @p{__libc_timer_start()} shall call
 *   @p abort().
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_START_03}
 *
 * @design
 * 1. Call @p pthread_attr_init() with the address of @p attr, and discard the
 *    result. @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_START_01}
 * 2. Set @p{attr.__inheritsched} to @p{PTHREAD_EXPLICIT_SCHED}.
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_START_01}
 * 3. Set @p{attr.__policy} to @p{SCHED_FIFO}.
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_START_01}
 * 4. Set @p{attr.__priority} to @p{PTHREAD_PRIORITY_SERVICE}.
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_START_01}
 * 5. Set @p{posix_config_threads[kshd.current_thread_id].blocked} to
 *    @p{SIGNALS_ALL}. @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_START_02}
 * 6. If @p{pthread_create(&thread, &attr, run_timers, NULL)} is not equal to
 *    @p{0}: @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_START_01},
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_START_03}
 *    1. Call @p abort(). @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_START_03}
 *
 * @calls
 * - pthread_attr_init()
 * - pthread_create()
 * - abort()
 */
void __libc_timer_start(void)
{
    pthread_attr_t attr;
    pthread_t thread;

    (void) pthread_attr_init(&attr);
    attr.__inheritsched = PTHREAD_EXPLICIT_SCHED;
    attr.__policy = SCHED_FIFO;
    attr.__priority = PTHREAD_PRIORITY_SERVICE;
    // The new thread blocks the same signals as this one: no function that
    // handles a signal runs in it.
    posix_config_threads[kshd.current_thread_id].blocked = SIGNALS_ALL;
    if (pthread_create(&thread, &attr, run_timers, NULL) != 0) {
        // The configuration has the place and the stack: this can't happen.
        abort();
    }
}

/**
 * @funcname __libc_timer_arm
 *
 * @description
 * Sets when a timer expires, and its period. The thread that waits for the
 * timers looks at them again.
 *
 * A period of some nanoseconds would leave no processor time for the other
 * threads, so a short one is rounded up. Called in the critical section of the
 * threads.
 *
 * @params
 * @table
 * @row{timer, __libc_timer_t *, [out] The timer.}
 * @row{expiry, int64_t, [in] The time of CLOCK_MONOTONIC in nanoseconds, or 0
 *   to disarm the timer.}
 * @row{period, int64_t, [in] The period in nanoseconds, or 0 if it has none.}
 * @endtable
 *
 * @globals
 * @table
 * @row{waiting, unsigned int, Whether the thread of the timers waits}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_ARM_01}: If @p expiry is not 0,
 *   @p{__libc_timer_arm()} shall let the timer expire at this time.
 *   @traced_from{SRQ_LIBC_TIMER_009, SRQ_LIBC_TIMER_011}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_01,
 *     LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_04}
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_ARM_02}: If @p expiry is 0,
 *   @p{__libc_timer_arm()} shall let the timer not expire any more.
 *   @traced_from{SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_01}
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_ARM_03}: If @p period is 100000 or
 *   more, or 0, @p{__libc_timer_arm()} shall give the timer this period.
 *   @traced_from{SRQ_LIBC_TIMER_009, SRQ_LIBC_TIMER_014}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_02}
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_ARM_04}: If @p period is greater than 0
 *   and less than 100000, @p{__libc_timer_arm()} shall give the timer the
 *   period 100000.
 *   @traced_from{SRQ_LIBC_TIMER_014}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_01}: @p{__libc_timer_arm()} shall
 *   set @p expiry of @p timer to @p{expiry}.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_ARM_01,
 *     HLRQ_LIBC_TIMER___LIBC_TIMER_ARM_02}
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_02}: If @p period is 0, or
 *   @p{TIMER_PERIOD_MIN} or more, @p{__libc_timer_arm()} shall set @p period of
 *   @p timer to @p{period}.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_ARM_03}
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_03}: If @p period is greater than 0
 *   and less than @p{TIMER_PERIOD_MIN}, @p{__libc_timer_arm()} shall set
 *   @p period of @p timer to @p{TIMER_PERIOD_MIN}.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_ARM_04}
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_04}: If and only if @p expiry is
 *   not 0, @p{__libc_timer_arm()} shall call @p{__libc_wake_first()} once with
 *   the address of @p{waiting}.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_ARM_01}
 *
 * @design
 * 1. Set @p{timer->expiry} to @p expiry.
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_01}
 * 2. Set @p{timer->period} to @p period.
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_02}
 * 3. If @p period is greater than @p{0} and less than @p{TIMER_PERIOD_MIN}:
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_02},
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_03}
 *    1. Set @p{timer->period} to @p{TIMER_PERIOD_MIN}.
 *       @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_03}
 * 4. If @p expiry is not equal to @p{0}:
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_ARM_04}
 *    1. Call @p{__libc_wake_first()} with the address of @p{waiting}, and
 *       discard the result.
 *
 * @calls
 * - `__libc_wake_first()`
 */
void __libc_timer_arm(__libc_timer_t *timer, int64_t expiry, int64_t period)
{
    timer->expiry = expiry;
    timer->period = period;
    if ((period > 0) && (period < TIMER_PERIOD_MIN)) {
        timer->period = TIMER_PERIOD_MIN;
    }
    if (expiry != 0) {
        // It may be the next one now.
        (void) __libc_wake_first(&waiting);
    }
}

/**
 * @funcname __libc_timer_left
 *
 * @description
 * Tells how long a timer still runs. The time of an armed timer may have come
 * before the thread of the library runs: then 1 nanosecond is left, as 0 would
 * mean that it is disarmed. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{timer, const __libc_timer_t *, [in] The timer.}
 * @endtable
 *
 * @return The nanoseconds, at least 1, or 0 if the timer is disarmed.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{left, int64_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_01}: If the timer is armed and its
 *   time has not come, @p{__libc_timer_left()} shall return the nanoseconds
 *   until then.
 *   @traced_from{SRQ_LIBC_TIMER_013}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_01}
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_02}: If the timer is armed and its
 *   time has come, @p{__libc_timer_left()} shall return 1.
 *   @traced_from{SRQ_LIBC_TIMER_013}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_02}
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_03}: If the timer is disarmed,
 *   @p{__libc_timer_left()} shall return 0.
 *   @traced_from{SRQ_LIBC_TIMER_013}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_01}: If @p expiry of @p timer is
 *   not 0 and after the time that @p{__libc_time_now()} gives,
 *   @p{__libc_timer_left()} shall return the difference.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_01}
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_02}: If @p expiry of @p timer is
 *   not 0 and not after this time, @p{__libc_timer_left()} shall return 1.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_02}
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_03}: If @p expiry of @p timer is
 *   0, @p{__libc_timer_left()} shall return 0.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_03}
 *
 * @design
 * 1. Set @p left to @p 0. @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_03}
 * 2. If @p{timer->expiry} is not equal to @p{0}:
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_01},
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_02}
 *    1. Set @p left to @p{timer->expiry - __libc_time_now()}.
 *       @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_01}
 *    2. If @p left is less than @p{1}:
 *       @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_02}
 *       1. Set @p left to @p 1.
 * 3. Return @p left. @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_01},
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_02},
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_LEFT_03}
 *
 * @calls
 * - `__libc_time_now()`
 */
int64_t __libc_timer_left(const __libc_timer_t *timer)
{
    int64_t left = 0;

    if (timer->expiry != 0) {
        left = timer->expiry - __libc_time_now();
        if (left < 1) {
            // It expires as soon as its thread runs, but isn't disarmed yet.
            left = 1;
        }
    }

    return left;
}

/**
 * @funcname __libc_timer_find
 *
 * @description
 * Finds a timer by its ID. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{timerid, timer_t, [in] The ID, any number.}
 * @endtable
 *
 * @return The timer, or NULL if no timer has this ID.
 *
 * @globals
 * @table
 * @row{posix_config_timers, __libc_timer_t[], The timers of the partition}
 * @row{posix_config_timers_n, const uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{index, const unsigned int, The index in the ID}
 * @row{result, __libc_timer_t *, The timer to return}
 * @row{step, const unsigned int, TIMER_ID_STEP}
 * @row{timer, __libc_timer_t *, The timer with this index}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_FIND_01}: If @p timer_create() has
 *   returned the ID @p timerid, and the timer is not deleted,
 *   @p{__libc_timer_find()} shall return this timer.
 *   @traced_from{SRQ_LIBC_TIMER_004, SRQ_LIBC_TIMER_008}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_01}
 * - @hlrid{HLRQ_LIBC_TIMER___LIBC_TIMER_FIND_02}: If @p timerid is another
 *   number, @p{__libc_timer_find()} shall return NULL.
 *   @traced_from{SRQ_LIBC_TIMER_004, SRQ_LIBC_TIMER_008}
 *   @traces_to{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_01}: If @p timerid modulo
 *   @p{TIMER_ID_STEP} is less than @p{posix_config_timers_n}, @p is_used of the
 *   timer with this index is true, and its @p uses is @p timerid divided by
 *   @p{TIMER_ID_STEP}, @p{__libc_timer_find()} shall return the address of this
 *   timer.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_FIND_01}
 * - @llrid{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_02}: If the index is not less than
 *   @p{posix_config_timers_n}, or @p is_used of the timer is false, or its
 *   @p uses is another number, @p{__libc_timer_find()} shall return NULL.
 *   @traced_from{HLRQ_LIBC_TIMER___LIBC_TIMER_FIND_02}
 *
 * @design
 * 1. Set @p step to @p{(unsigned int) TIMER_ID_STEP}.
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_01}
 * 2. Set @p index to @p{(unsigned int) timerid % step}.
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_01}
 * 3. Set @p result to NULL. @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_02}
 * 4. If @p index is less than @p{posix_config_timers_n}:
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_01},
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_02}
 *    1. Set @p timer to the address of @p{posix_config_timers[index]}.
 *    2. If @p{timer->is_used} is true and @p{timer->uses} is equal to
 *       @p{(unsigned int) timerid / step}:
 *       1. Set @p result to @p timer.
 *          @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_01}
 * 5. Return @p result. @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_01},
 *    @llrref{LLRQ_LIBC_TIMER___LIBC_TIMER_FIND_02}
 *
 * @calls
 * None.
 */
__libc_timer_t *__libc_timer_find(timer_t timerid)
{
    const unsigned int step = (unsigned int) TIMER_ID_STEP;
    const unsigned int index = (unsigned int) timerid % step;
    __libc_timer_t *result = NULL;

    if (index < posix_config_timers_n) {
        __libc_timer_t *timer = &posix_config_timers[index];

        if (timer->is_used &&
            (timer->uses == ((unsigned int) timerid / step))) {
            result = timer;
        }
    }

    return result;
}
