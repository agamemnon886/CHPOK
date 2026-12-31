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

// The helpers of the test of timers.

/*
	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): the test is
	that of the timers of <time.h>, which send signals.
*/

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <arinc653/time.h>
#include <arinc653/types.h>
#include "timers.h"

int32_t fails;

void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

void check_error(const char *name, int result, int error)
{
    const int found = errno;

    check(name, result, -1);
    check("  errno", found, error);
    errno = 0;
}

void check_time(const char *name, int64_t got, int64_t want)
{
    check(name, (got >= want) && (got < (want + TOLERANCE)), true);
    if ((got < want) || (got >= (want + TOLERANCE))) {
        (void) printf("     got %lld, want %lld\n", (long long) got,
                      (long long) want);
    }
}

int64_t time_of(clockid_t clock_id)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(clock_id, &value);
    return nanoseconds_of(&value);
}

int64_t now(void)
{
    return time_of(CLOCK_MONOTONIC);
}

struct timespec spec_of(int64_t nanoseconds)
{
    const struct timespec value = {
        .tv_sec = nanoseconds / SECOND,
        .tv_nsec = (long) (nanoseconds % SECOND)
    };

    return value;
}

int64_t nanoseconds_of(const struct timespec *value)
{
    return ((int64_t) value->tv_sec * SECOND) + value->tv_nsec;
}

void wait_for_window(void)
{
    int64_t last = now();
    int64_t next = last;

    // Only the end of a window makes such a gap.
    while ((next - last) < (5 * MILLISECOND)) {
        last = next;
        next = now();
    }
}

void compute_until(int64_t end)
{
    while (now() < end) {
        // The time goes on.
    }
}

sigset_t set_of(int signo)
{
    sigset_t set;

    (void) sigemptyset(&set);
    (void) sigaddset(&set, signo);
    return set;
}

timer_t create_timer(int signo)
{
    struct sigevent event = {
        .sigev_notify = SIGEV_SIGNAL,
        .sigev_signo = signo,
        .sigev_value.sival_int = VALUE
    };
    timer_t timer = UNCHANGED;

    check("  timer_create()", timer_create(CLOCK_MONOTONIC, &event, &timer),
          0);
    return timer;
}

int set_timer(timer_t timer, int flags, int64_t first, int64_t period)
{
    const struct itimerspec value = {
        .it_value = spec_of(first),
        .it_interval = spec_of(period)
    };
    int error = 0;

    if (timer_settime(timer, flags, &value, NULL) != 0) {
        error = errno;
        errno = 0;
    }

    return error;
}

int64_t left_of(timer_t timer)
{
    struct itimerspec value = { .it_value.tv_sec = UNCHANGED };

    (void) timer_gettime(timer, &value);
    return nanoseconds_of(&value.it_value);
}

int64_t period_of(timer_t timer)
{
    struct itimerspec value = { .it_interval.tv_sec = UNCHANGED };

    (void) timer_gettime(timer, &value);
    return nanoseconds_of(&value.it_interval);
}

int await(int signo, int64_t timeout, siginfo_t *info)
{
    const sigset_t set = set_of(signo);
    const struct timespec limit = spec_of(timeout);
    int result = sigtimedwait(&set, info, &limit);

    if (result < 0) {
        result = 0;
        errno = 0;
    }

    return result;
}
