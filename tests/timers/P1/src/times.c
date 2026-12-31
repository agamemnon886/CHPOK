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

// The checks of timer_settime() and timer_gettime().

/*
	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): it tests
	the timers of <time.h>, which send signals.
*/

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "timers.h"

/*
	Checks that a timer expires next exactly at a time: the time that is
	left is read between two looks at the clock.
*/
static void check_next(const char *name, timer_t timer, int64_t want)
{
    const int64_t before = now();
    const int64_t left = left_of(timer);
    const int64_t after = now();

    check(name, ((before + left) <= want) && ((after + left) >= want), true);
}

// The shortest period of a timer.
#define PERIOD_MIN (100 * MICROSECOND)
// 300 years: more nanoseconds than an int64_t can have.
#define TOO_LONG (300LL * 366 * 24 * 60 * 60)

static void test_first(timer_t timer)
{
    siginfo_t info;
    int64_t begin;

    wait_for_window();
    begin = now();
    check("SRQ_LIBC_TIMER_009: 5 ms from now on",
          set_timer(timer, 0, 5 * MILLISECOND, 0), 0);
    check("SRQ_LIBC_TIMER_013: the time that is left",
          (left_of(timer) > (4 * MILLISECOND)) &&
          (left_of(timer) <= (5 * MILLISECOND)), true);
    check("  no period", period_of(timer), 0);
    check("  the signal", await(SIGUSR1, SECOND, &info), SIGUSR1);
    check_time("SRQ_LIBC_TIMER_011: it comes after 5 ms", now(),
               begin + (5 * MILLISECOND));
    check("SRQ_LIBC_TIMER_009: then the timer is disarmed", left_of(timer), 0);
    check("  no other signal", await(SIGUSR1, 20 * MILLISECOND, NULL), 0);

    begin = now();
    check("SRQ_LIBC_TIMER_009: a time of the clock",
          set_timer(timer, TIMER_ABSTIME, begin + (5 * MILLISECOND), 0), 0);
    check("SRQ_LIBC_TIMER_013: how long it is until then",
          (left_of(timer) > (4 * MILLISECOND)) &&
          (left_of(timer) <= (5 * MILLISECOND)), true);
    check("  the signal", await(SIGUSR1, SECOND, NULL), SIGUSR1);
    check_time("SRQ_LIBC_TIMER_011: at this time", now(),
               begin + (5 * MILLISECOND));
    check("SRQ_LIBC_TIMER_009: a time that is over",
          set_timer(timer, TIMER_ABSTIME, 1, 0), 0);
    check("  the signal comes at once", await(SIGUSR1, 0, NULL), SIGUSR1);
    check("  the timer is disarmed", left_of(timer), 0);

    // The timer expires while P1 has no window.
    wait_for_window();
    begin = now();
    check("SRQ_LIBC_TIMER_011: outside the window",
          set_timer(timer, 0, P1_WINDOW + (5 * MILLISECOND), 0), 0);
    check("  the signal", await(SIGUSR1, SECOND, NULL), SIGUSR1);
    check_time("  when the next window begins", now(), begin + MAJOR_FRAME);
}

static void test_period(timer_t timer)
{
    int64_t begin;

    wait_for_window();
    begin = now();
    check("SRQ_LIBC_TIMER_009: a period of 3 ms",
          set_timer(timer, TIMER_ABSTIME, begin + (5 * MILLISECOND),
                    3 * MILLISECOND), 0);
    check("SRQ_LIBC_TIMER_013: the period", period_of(timer), 3 * MILLISECOND);
    for (int32_t i = 0; i < 4; i++) {
        check("  a signal", await(SIGUSR1, SECOND, NULL), SIGUSR1);
        check_time("SRQ_LIBC_TIMER_011: the times don't drift", now(),
                   begin + (5 * MILLISECOND) +
                   ((int64_t) i * 3 * MILLISECOND));
        check("SRQ_LIBC_TIMER_013: until the next one",
              (left_of(timer) > (2 * MILLISECOND)) &&
              (left_of(timer) <= (3 * MILLISECOND)), true);
    }
    check_next("SRQ_LIBC_TIMER_009: exactly a multiple of the period", timer,
               begin + (17 * MILLISECOND));

    // Another time takes the place of the old one.
    begin = now();
    check("SRQ_LIBC_TIMER_009: another time and period",
          set_timer(timer, 0, 7 * MILLISECOND, 10 * MILLISECOND), 0);
    check("  the signal", await(SIGUSR1, SECOND, NULL), SIGUSR1);
    check_time("  not the old one", now(), begin + (7 * MILLISECOND));
    check("SRQ_LIBC_TIMER_009: 0 disarms the timer",
          set_timer(timer, 0, 0, 2 * MILLISECOND), 0);
    check("SRQ_LIBC_TIMER_013: a disarmed one has no time", left_of(timer), 0);
    check("  but the period of the last call", period_of(timer),
          2 * MILLISECOND);
    check("  no signal", await(SIGUSR1, 20 * MILLISECOND, NULL), 0);

    wait_for_window();
    begin = now();
    check("SRQ_LIBC_TIMER_014: a period of 1 ns",
          set_timer(timer, 0, 1, 1), 0);
    check("SRQ_LIBC_TIMER_014: it is rounded up", period_of(timer), PERIOD_MIN);
    check("  the signals", await(SIGUSR1, SECOND, NULL), SIGUSR1);
    compute_until(begin + (5 * MILLISECOND));
    check("  another thread can run", set_timer(timer, 0, 0, 0), 0);
    (void) await(SIGUSR1, 0, NULL);
    check("  99999 ns", set_timer(timer, 0, SECOND, PERIOD_MIN - 1), 0);
    check("  the period", period_of(timer), PERIOD_MIN);
    check("SRQ_LIBC_TIMER_014: 100 us stay as they are",
          set_timer(timer, 0, SECOND, PERIOD_MIN), 0);
    check("  the period", period_of(timer), PERIOD_MIN);
}

static void test_old(timer_t timer)
{
    struct itimerspec value = {
        .it_value = spec_of(9 * MILLISECOND),
        .it_interval = spec_of(2 * MILLISECOND)
    };
    struct itimerspec old = { .it_value.tv_sec = UNCHANGED };

    (void) set_timer(timer, 0, 0, 0);
    check("SRQ_LIBC_TIMER_009: the times before",
          timer_settime(timer, 0, &value, &old), 0);
    check("  it was disarmed", nanoseconds_of(&old.it_value), 0);
    check("  without a period", nanoseconds_of(&old.it_interval), 0);
    check("  one object for both", timer_settime(timer, 0, &value, &value), 0);
    check("  the time that was left",
          (nanoseconds_of(&value.it_value) > (8 * MILLISECOND)) &&
          (nanoseconds_of(&value.it_value) <= (9 * MILLISECOND)), true);
    check("  the period", nanoseconds_of(&value.it_interval), 2 * MILLISECOND);
}

static void check_values(const char *name, timer_t timer, struct timespec first,
                         struct timespec period, int error)
{
    const struct itimerspec value = {
        .it_value = first,
        .it_interval = period
    };
    struct itimerspec old = { .it_value.tv_sec = UNCHANGED };

    if (error == 0) {
        check(name, timer_settime(timer, 0, &value, &old), 0);
    } else {
        check_error(name, timer_settime(timer, 0, &value, &old), error);
        check("  ovalue isn't changed", old.it_value.tv_sec, UNCHANGED);
        check("  the timer still has its time", left_of(timer) > 0, true);
    }
}

static void test_wrong_times(timer_t timer)
{
    const struct timespec good = { .tv_sec = 1, .tv_nsec = 0 };
    const struct timespec zero = { .tv_sec = 0, .tv_nsec = 0 };
    const struct timespec negative = { .tv_sec = 1, .tv_nsec = -1 };
    const struct timespec large = { .tv_sec = 1, .tv_nsec = (long) SECOND };
    const struct timespec past = { .tv_sec = -1, .tv_nsec = 0 };
    const struct timespec last = { .tv_sec = 0, .tv_nsec = (long) SECOND - 1 };
    const struct timespec endless = { .tv_sec = TOO_LONG, .tv_nsec = 0 };
    struct itimerspec value = { .it_interval = zero };

    (void) set_timer(timer, 0, SECOND, 0);
    check_values("SRQ_LIBC_TIMER_009: -1 ns", timer, negative, zero, EINVAL);
    check_values("  1000000000 ns", timer, large, zero, EINVAL);
    check_values("  a negative time", timer, past, zero, EINVAL);
    check_values("  the period: -1 ns", timer, good, negative, EINVAL);
    check_values("  1000000000 ns", timer, good, large, EINVAL);
    check_values("  a negative one", timer, good, past, EINVAL);
    check_values("  999999999 ns", timer, last, last, 0);
    check("  the period", period_of(timer), SECOND - 1);
    check_values("SRQ_LIBC_TIMER_009: 0 with a wrong period", timer, zero,
                 negative, 0);
    check("  the timer is disarmed", left_of(timer), 0);
    check("  it has no period", period_of(timer), 0);
    check_values("SRQ_LIBC_TIMER_009: 300 years", timer, endless, endless, 0);
    check("  it is armed", left_of(timer) > (365 * 24 * 60 * 60 * SECOND),
          true);
    check("  no signal", await(SIGUSR1, 10 * MILLISECOND, NULL), 0);
    value.it_value = endless;
    check("  as a time of the clock",
          timer_settime(timer, TIMER_ABSTIME, &value, NULL), 0);
    check("  it is armed", left_of(timer) > (365 * 24 * 60 * 60 * SECOND),
          true);
    check("  no signal", await(SIGUSR1, 10 * MILLISECOND, NULL), 0);
}

// Two armed timers, the first of which expires first, or the second.
static void test_two(timer_t first)
{
    const timer_t second = create_timer(SIGUSR2);
    int64_t begin;

    wait_for_window();
    begin = now();
    (void) set_timer(first, 0, 3 * MILLISECOND, 0);
    (void) set_timer(second, 0, 6 * MILLISECOND, 0);
    check("  the first timer", await(SIGUSR1, SECOND, NULL), SIGUSR1);
    check_time("SRQ_LIBC_TIMER_011: it doesn't wait for the second", now(),
               begin + (3 * MILLISECOND));
    check("  the second one", await(SIGUSR2, SECOND, NULL), SIGUSR2);
    check_time("  after 6 ms", now(), begin + (6 * MILLISECOND));
    begin = now();
    (void) set_timer(first, 0, 6 * MILLISECOND, 0);
    (void) set_timer(second, 0, 3 * MILLISECOND, 0);
    check("  the second timer", await(SIGUSR2, SECOND, NULL), SIGUSR2);
    check_time("SRQ_LIBC_TIMER_011: it doesn't wait for the first", now(),
               begin + (3 * MILLISECOND));
    check("  the first one", await(SIGUSR1, SECOND, NULL), SIGUSR1);
    check_time("  after 6 ms", now(), begin + (6 * MILLISECOND));
    check("  timer_delete()", timer_delete(second), 0);
}

static void test_realtime(void)
{
    struct sigevent event = {
        .sigev_notify = SIGEV_SIGNAL,
        .sigev_signo = SIGUSR1
    };
    timer_t timer = UNCHANGED;
    int64_t begin;

    check("  timer_create()", timer_create(CLOCK_REALTIME, &event, &timer), 0);
    wait_for_window();
    begin = now();
    check("SRQ_LIBC_TIMER_009: CLOCK_REALTIME, 5 ms from now on",
          set_timer(timer, 0, 5 * MILLISECOND, 0), 0);
    check("  the signal", await(SIGUSR1, SECOND, NULL), SIGUSR1);
    check_time("  after 5 ms", now(), begin + (5 * MILLISECOND));
    check("SRQ_LIBC_TIMER_010: a time of CLOCK_REALTIME",
          set_timer(timer, TIMER_ABSTIME,
                    time_of(CLOCK_REALTIME) + (5 * MILLISECOND), 0), EINVAL);
    check("  no signal", await(SIGUSR1, 10 * MILLISECOND, NULL), 0);
    check("SRQ_LIBC_TIMER_010: but 0 disarms it",
          set_timer(timer, TIMER_ABSTIME, 0, 0), 0);
    check("  timer_delete()", timer_delete(timer), 0);
}

static void test_none(void)
{
    struct sigevent event = { .sigev_notify = SIGEV_NONE };
    timer_t timer = UNCHANGED;

    check("  timer_create()", timer_create(CLOCK_MONOTONIC, &event, &timer), 0);
    wait_for_window();
    check("SRQ_LIBC_TIMER_007: a timer that tells nobody",
          set_timer(timer, 0, 3 * MILLISECOND, 4 * MILLISECOND), 0);
    compute_until(now() + (5 * MILLISECOND));
    check("  timer_gettime() shows its time",
          (left_of(timer) > MILLISECOND) &&
          (left_of(timer) <= (2 * MILLISECOND)), true);
    check("SRQ_LIBC_TIMER_007: once", set_timer(timer, 0, MILLISECOND, 0), 0);
    compute_until(now() + (2 * MILLISECOND));
    check("  it is disarmed", left_of(timer), 0);
    check("  no signal", await(SIGUSR1, 0, NULL), 0);
    check("  timer_delete()", timer_delete(timer), 0);
}

void test_times(void)
{
    const timer_t timer = create_timer(SIGUSR1);

    test_first(timer);
    test_period(timer);
    test_old(timer);
    test_wrong_times(timer);
    test_two(timer);
    check("SRQ_LIBC_TIMER_008: an armed timer",
          set_timer(timer, 0, MILLISECOND, 0), 0);
    check("  timer_delete()", timer_delete(timer), 0);
    check("  no signal", await(SIGUSR1, 10 * MILLISECOND, NULL), 0);
    test_realtime();
    test_none();
}
