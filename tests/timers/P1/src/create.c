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

// The checks of timer_create() and timer_delete().

/*
	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): it tests
	the timers of <time.h>, which send signals.
*/

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "timers.h"

#define NO_CLOCK 99
#define NO_WAY 7
// An ID with the index of a timer that doesn't exist (TIMER_ID_STEP).
#define NO_INDEX (1024 + TIMERS + 1)

static void check_unknown(const char *name, timer_t timer)
{
    const struct itimerspec value = { .it_value.tv_sec = 1 };
    struct itimerspec found;

    check_error(name, timer_delete(timer), EINVAL);
    check_error("  timer_settime()", timer_settime(timer, 0, &value, NULL),
                EINVAL);
    check_error("  timer_gettime()", timer_gettime(timer, &found), EINVAL);
    check_error("  timer_getoverrun()", timer_getoverrun(timer), EINVAL);
}

static void test_ids(void)
{
    timer_t timers[TIMERS];
    timer_t other = UNCHANGED;
    timer_t deleted;
    bool are_different = true;

    for (uint32_t i = 0U; i < (uint32_t) TIMERS; i++) {
        timers[i] = create_timer(SIGUSR1);
        for (uint32_t k = 0U; k < i; k++) {
            if (timers[k] == timers[i]) {
                are_different = false;
            }
        }
    }
    check("SRQ_LIBC_TIMER_004: the timers have different IDs", are_different,
          true);
    check_error("SRQ_LIBC_TIMER_004: no more timers than in config.xml",
                timer_create(CLOCK_MONOTONIC, NULL, &other), EAGAIN);
    check("  times for a timer", set_timer(timers[1], 0, SECOND, SECOND), 0);
    check("SRQ_LIBC_TIMER_008: timer_delete()", timer_delete(timers[1]), 0);
    check_unknown("SRQ_LIBC_TIMER_008: a deleted timer", timers[1]);
    deleted = timers[1];
    timers[1] = create_timer(SIGUSR1);
    check("SRQ_LIBC_TIMER_004: its place has a new ID", timers[1] != deleted,
          true);
    check_unknown("  the old one isn't valid", deleted);
    check("  the new one is disarmed", left_of(timers[1]), 0);
    check("  it has no period", period_of(timers[1]), 0);
    check_unknown("SRQ_LIBC_TIMER_008: 0", 0);
    check_unknown("  -1", -1);
    check_unknown("  a number without a timer", NO_INDEX);
    for (uint32_t i = 0U; i < (uint32_t) TIMERS; i++) {
        check("  timer_delete()", timer_delete(timers[i]), 0);
    }
}

static void never_called(union sigval value)
{
    (void) value;
    check("a function that no timer has", 1, 0);
}

static void check_event(const char *name, struct sigevent *event)
{
    timer_t timer = UNCHANGED;

    check_error(name, timer_create(CLOCK_MONOTONIC, event, &timer), EINVAL);
    check("  no ID", timer, UNCHANGED);
}

static void test_events(void)
{
    struct sigevent event = { .sigev_notify = SIGEV_SIGNAL };
    pthread_attr_t attr;
    clockid_t own_clock = UNCHANGED;
    timer_t timer = UNCHANGED;

    (void) pthread_getcpuclockid(pthread_self(), &own_clock);
    check_error("SRQ_LIBC_TIMER_004: no such clock",
                timer_create(NO_CLOCK, NULL, &timer), EINVAL);
    check_error("SRQ_LIBC_TIMER_004: a processor time",
                timer_create(CLOCK_PROCESS_CPUTIME_ID, NULL, &timer), ENOTSUP);
    check_error("  that of a thread", timer_create(own_clock, NULL, &timer),
                ENOTSUP);
    check_event("SRQ_LIBC_TIMER_005: the signal 0", &event);
    event.sigev_signo = NSIG_MAX;
    check_event("  NSIG_MAX", &event);
    event.sigev_signo = SIGUSR1;
    event.sigev_notify = NO_WAY;
    check_event("SRQ_LIBC_TIMER_005: another way than these three", &event);
    event.sigev_notify = SIGEV_THREAD;
    check_event("SRQ_LIBC_TIMER_006: no function", &event);
    event.sigev_notify_function = never_called;
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_destroy(&attr);
    event.sigev_notify_attributes = &attr;
    check_event("  attributes that nobody has initialized", &event);
    event.sigev_notify = SIGEV_NONE;
    event.sigev_signo = 0;
    check("SRQ_LIBC_TIMER_007: SIGEV_NONE needs no signal",
          timer_create(CLOCK_REALTIME, &event, &timer), 0);
    check("  timer_delete()", timer_delete(timer), 0);
}

void test_create(void)
{
    test_ids();
    test_events();
}
