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
 * Modified by Kirill Brazhnikov, 2027-01-01: the timer of a signal is in
 * __source of its siginfo_t.
 */

// alarm() of libc.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): a timer sends SIGALRM.

	MISRA C:2025 Rule 21.10 deviation (this file): alarm() uses a timer of
	<time.h>.
*/

/**
 * @file
 * alarm().
 */

#include <signal.h>
#include <stdint.h>
#include <unistd.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "../time/timer_internal.h"

/**
 * @funcname alarm
 *
 * @description
 * Lets the partition get the signal SIGALRM after some seconds (POSIX). There
 * is one alarm: a new one takes the place of the last.
 *
 * The function has no error to return. So it needs the element Timers in the
 * configuration of the partition: without it, the linker finds no
 * @p{posix_config_alarm}.
 *
 * @params
 * @table
 * @row{seconds, unsigned int, [in] The seconds, or 0 to cancel the last alarm.}
 * @endtable
 *
 * @return The seconds that were left until the last alarm, rounded up, or 0 if
 *         there was none.
 *
 * @globals
 * @table
 * @row{posix_config_timers, __libc_timer_t[], The timers of the partition}
 * @row{posix_config_alarm, const uint32_t, The index of the timer for alarm()}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{expiry, int64_t, When the signal is sent, or 0}
 * @row{left, int64_t, The nanoseconds that were left, then the seconds}
 * @row{timer, __libc_timer_t *, The timer for alarm()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ALARM_ALARM_01}: If @p seconds is not 0, @p alarm() shall
 *   let the signal @p{SIGALRM} with the code @p{SI_ALARM} be sent to the
 *   partition once, after @p seconds seconds.
 *   @traced_from{SRQ_LIBC_TIMER_015}
 *   @traces_to{LLRQ_LIBC_ALARM_ALARM_02, LLRQ_LIBC_ALARM_ALARM_03,
 *     LLRQ_LIBC_ALARM_ALARM_05}
 * - @hlrid{HLRQ_LIBC_ALARM_ALARM_02}: If @p seconds is 0, @p alarm() shall let
 *   no such signal be sent any more.
 *   @traced_from{SRQ_LIBC_TIMER_015}
 *   @traces_to{LLRQ_LIBC_ALARM_ALARM_04}
 * - @hlrid{HLRQ_LIBC_ALARM_ALARM_03}: If the signal of the last call of
 *   @p alarm() has not been sent yet, @p alarm() shall return the seconds that
 *   were left until then, rounded up, and let it not be sent.
 *   @traced_from{SRQ_LIBC_TIMER_015, SRQ_LIBC_TIMER_018}
 *   @traces_to{LLRQ_LIBC_ALARM_ALARM_01, LLRQ_LIBC_ALARM_ALARM_02}
 * - @hlrid{HLRQ_LIBC_ALARM_ALARM_04}: If there was no call of @p alarm()
 *   before, or its signal has been sent, or it was canceled, @p alarm() shall
 *   return 0.
 *   @traced_from{SRQ_LIBC_TIMER_018}
 *   @traces_to{LLRQ_LIBC_ALARM_ALARM_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ALARM_ALARM_01}: @p alarm() shall return the result that
 *   @p{__libc_timer_left()} has given for the timer @p{posix_config_alarm}
 *   before the change, divided by @p{TIME_NSECS_PER_SEC} and rounded up.
 *   @traced_from{HLRQ_LIBC_ALARM_ALARM_03, HLRQ_LIBC_ALARM_ALARM_04}
 * - @llrid{LLRQ_LIBC_ALARM_ALARM_02}: If @p seconds is not 0, @p alarm() shall
 *   call @p{__libc_timer_arm()} once for this timer, with @p{__libc_time_now()}
 *   plus @p seconds times @p{TIME_NSECS_PER_SEC}, and 0.
 *   @traced_from{HLRQ_LIBC_ALARM_ALARM_01, HLRQ_LIBC_ALARM_ALARM_03}
 * - @llrid{LLRQ_LIBC_ALARM_ALARM_03}: Before that, @p alarm() shall set
 *   @p notify of the timer to @p{SIGEV_SIGNAL}, and its @p info to the signal
 *   @p{SIGALRM} with the code @p{SI_ALARM} and the timer @p{posix_config_alarm}
 *   plus 1.
 *   @traced_from{HLRQ_LIBC_ALARM_ALARM_01}
 * - @llrid{LLRQ_LIBC_ALARM_ALARM_04}: If @p seconds is 0, @p alarm() shall call
 *   @p{__libc_timer_arm()} once for this timer with 0 and 0.
 *   @traced_from{HLRQ_LIBC_ALARM_ALARM_02}
 * - @llrid{LLRQ_LIBC_ALARM_ALARM_05}: @p alarm() shall do all this in the
 *   critical section @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_ALARM_ALARM_01}
 *
 * @design
 * 1. Set @p timer to the address of
 *    @p{posix_config_timers[posix_config_alarm]}.
 *    @llrref{LLRQ_LIBC_ALARM_ALARM_01}
 * 2. Set @p expiry to @p 0. @llrref{LLRQ_LIBC_ALARM_ALARM_04}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_ALARM_ALARM_05}
 * 4. Set @p left to @p{__libc_timer_left(timer)}.
 *    @llrref{LLRQ_LIBC_ALARM_ALARM_01}
 * 5. Set @p{timer->notify} to @p{SIGEV_SIGNAL}.
 *    @llrref{LLRQ_LIBC_ALARM_ALARM_03}
 * 6. Set @p{timer->info} to a @p{siginfo_t} whose @p si_signo is @p{SIGALRM},
 *    whose @p si_code is @p{SI_ALARM}, whose @p{__source} is
 *    @p{posix_config_alarm + 1U}, and whose other members are 0.
 *    @llrref{LLRQ_LIBC_ALARM_ALARM_03}
 * 7. If @p seconds is not equal to @p{0U}: @llrref{LLRQ_LIBC_ALARM_ALARM_02},
 *    @llrref{LLRQ_LIBC_ALARM_ALARM_04}
 *    1. Set @p expiry to
 *       @p{__libc_time_now() + ((int64_t) seconds * TIME_NSECS_PER_SEC)}.
 *       @llrref{LLRQ_LIBC_ALARM_ALARM_02}
 * 8. Call @p{__libc_timer_arm()} with the arguments @p timer, @p expiry and
 *    @p 0. @llrref{LLRQ_LIBC_ALARM_ALARM_02}, @llrref{LLRQ_LIBC_ALARM_ALARM_04}
 * 9. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_ALARM_ALARM_05}
 * 10. Set @p left to @p{(left + TIME_NSECS_PER_SEC - 1) / TIME_NSECS_PER_SEC}.
 *     @llrref{LLRQ_LIBC_ALARM_ALARM_01}
 * 11. Return @p{(unsigned int) left}. @llrref{LLRQ_LIBC_ALARM_ALARM_01}
 *
 * @calls
 * - msection_enter()
 * - `__libc_timer_left()`
 * - `__libc_time_now()`
 * - `__libc_timer_arm()`
 * - msection_leave()
 */
unsigned int alarm(unsigned int seconds)
{
    __libc_timer_t *timer = &posix_config_timers[posix_config_alarm];
    int64_t left;
    int64_t expiry = 0;

    msection_enter(&__libc_thread_section);
    left = __libc_timer_left(timer);
    timer->notify = SIGEV_SIGNAL;
    timer->info = (siginfo_t) {
        .si_signo = SIGALRM,
        .si_code = SI_ALARM,
        .__source = posix_config_alarm + 1U
    };
    if (seconds != 0U) {
        expiry = __libc_time_now() + ((int64_t) seconds * TIME_NSECS_PER_SEC);
    }
    __libc_timer_arm(timer, expiry, 0);
    msection_leave(&__libc_thread_section);

    // The next whole second: 0 would mean that there was no alarm.
    left = (left + TIME_NSECS_PER_SEC - 1) / TIME_NSECS_PER_SEC;

    return (unsigned int) left;
}
