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
 */

/*
	Test of the calendar time, partition P2: a POSIX partition that may not
	set it. Its threads wait for times of CLOCK_REALTIME while P1 sets this
	clock: P2 doesn't run then.

	The last line is "P2 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 21.10 deviation (this file): it tests <time.h>.
*/

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "../../calendar.h"

// Higher than the priority of main().
#define HIGH 125
// How far P1 sets the clock, first forward, then back.
#define FORWARD HOUR
#define BACK (220 * MILLISECOND)

// When the thread went on (CLOCK_MONOTONIC), or 0.
static volatile int64_t ended;
static int64_t limit;

static void *wait_for_limit(void *arg)
{
    const struct timespec until = spec_of(limit);

    check("  clock_nanosleep() ends",
          clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &until, NULL), 0);
    ended = time_of(CLOCK_MONOTONIC);
    return arg;
}

// The thread waits when this returns.
static void create_waiter(void)
{
    const struct sched_param param = { .sched_priority = HIGH };
    pthread_attr_t attr;
    pthread_t thread;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    check("  pthread_create()",
          pthread_create(&thread, &attr, wait_for_limit, NULL), 0);
}

// Waits until a time window of P2 begins.
static void wait_for_window(void)
{
    int64_t last = time_of(CLOCK_MONOTONIC);
    int64_t next = last;

    while ((next - last) < (5 * MILLISECOND)) {
        last = next;
        next = time_of(CLOCK_MONOTONIC);
    }
}

static void test_permission(void)
{
    const int64_t before = offset();

    check("SRQ_JET_TIME_015: P2 may not set the clock", move_clock(HOUR),
          EPERM);
    check_offset("  it goes on as before", before);
    check("  a time that nobody can set",
          set_clock(CLOCK_REALTIME, -1, 0), EINVAL);
}

int main(void)
{
    const QUEUING_PORT_ID_TYPE to_p1 = create_port("TO_P1", SOURCE);
    const QUEUING_PORT_ID_TYPE from_p1 = create_port("FROM_P1", DESTINATION);
    const struct timespec interval = spec_of(400 * MILLISECOND);
    int64_t before;
    int64_t begin;

    test_permission();

    // P1 has finished its own checks.
    await_message(from_p1);
    before = offset();
    limit = time_of(CLOCK_REALTIME) + HOUR;
    create_waiter();
    send_message(to_p1);
    await_message(from_p1);
    check_offset("SRQ_JET_TIME_014: P2 has the time that P1 has set",
                 before + FORWARD);
    check("SRQ_JET_TIME_016: the wait of a thread of P2 has ended", ended > 0,
          true);

    // Nothing but the clock wakes P2: P1 sends no message.
    limit = time_of(CLOCK_REALTIME) + HOUR;
    send_message(to_p1);
    wait_for_change("SRQ_JET_TIME_016: all of P2 waits for a time", limit);

    // The time comes 5 ms after the begin of the next window of P1, which sets
    // the clock back 5 ms or more after that. Only then P2 runs again.
    wait_for_window();
    ended = 0;
    limit = time_of(CLOCK_REALTIME) + (35 * MILLISECOND);
    begin = time_of(CLOCK_MONOTONIC);
    create_waiter();
    send_message(to_p1);
    await_message(from_p1);
    check("SRQ_JET_TIME_016: the time that had come hasn't come any more",
          ended, 0);
    (void) nanosleep(&interval, NULL);
    check_time("  the thread goes on when the clock shows it", ended,
               begin + (35 * MILLISECOND) + BACK);
    send_message(to_p1);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
