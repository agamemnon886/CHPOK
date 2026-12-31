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
	Test of the calendar time, partition P1: a POSIX partition that may set
	it. First it checks clock_settime() alone, also with threads of its own
	that wait for a time of CLOCK_REALTIME. Then it sets the clock for the
	threads of P2, and waits itself for a time that P3 sets.

	The last line is "P1 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): it tests
	<time.h>, and a timer sends a signal.

	MISRA C:2025 Rule 11.4 deviation (this file): the kernel gets an address
	that is none of the partition.
*/

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <core/syscall.h>
#include "../../calendar.h"

#define NO_CLOCK 99
// Higher than the priority of main().
#define HIGH 125
// The latest time that can be set, in seconds.
#define LAST_SECOND 8589934592LL
// How far P2 wants the clock to go, first forward, then back.
#define FORWARD HOUR
#define BACK (220 * MILLISECOND)
// An address without memory.
#define NOWHERE 0x100U

static void test_clock(void)
{
    const int64_t before = offset();
    const struct timespec soon = spec_of(20 * MILLISECOND);
    int64_t begin;
    time_t seconds;

    check("SRQ_LIBC_TIME_025: one hour forward", move_clock(HOUR), 0);
    check_offset("  the clock has the new time", before + HOUR);
    seconds = time(NULL);
    check("  time(), too",
          (seconds == (time_t) (time_of(CLOCK_REALTIME) / SECOND)) ||
          (seconds == (time_t) ((time_of(CLOCK_REALTIME) / SECOND) - 1)), true);
    check("SRQ_LIBC_TIME_025: the Epoch", set_clock(CLOCK_REALTIME, 0, 0), 0);
    check("  the clock has this time",
          time_of(CLOCK_REALTIME) < (10 * MILLISECOND), true);
    begin = time_of(CLOCK_MONOTONIC);
    check("  a thread can wait for a time",
          clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &soon, NULL), 0);
    check("  20 ms after the Epoch",
          time_of(CLOCK_REALTIME) >= (20 * MILLISECOND), true);
    check("  it has waited for it",
          time_of(CLOCK_MONOTONIC) > (begin + (5 * MILLISECOND)), true);
    check("SRQ_JET_TIME_014: the last time that can be set",
          set_clock(CLOCK_REALTIME, LAST_SECOND, 0), 0);
    check("  the clock has this time",
          (time_of(CLOCK_REALTIME) / SECOND) == LAST_SECOND, true);
    check("SRQ_JET_TIME_015: a later one",
          set_clock(CLOCK_REALTIME, LAST_SECOND, 1), EINVAL);
    check("  the most seconds", set_clock(CLOCK_REALTIME, INT64_MAX, 0),
          EINVAL);
    check("  the time from before",
          set_clock(CLOCK_REALTIME,
                    (before + time_of(CLOCK_MONOTONIC)) / SECOND, 0), 0);
}

static void test_mistakes(void)
{
    const int64_t before = offset();
    const pok_time_t negative = -1;

    check("SRQ_LIBC_TIME_025: -1 ns", set_clock(CLOCK_REALTIME, 1, -1),
          EINVAL);
    check("  1000000000 ns", set_clock(CLOCK_REALTIME, 1, (long) SECOND),
          EINVAL);
    check("  a time before the Epoch", set_clock(CLOCK_REALTIME, -1, 0),
          EINVAL);
    check("SRQ_LIBC_TIME_025: CLOCK_MONOTONIC",
          set_clock(CLOCK_MONOTONIC, 1, 0), EINVAL);
    check("  a processor time", set_clock(CLOCK_PROCESS_CPUTIME_ID, 1, 0),
          EINVAL);
    check("  no clock", set_clock(NO_CLOCK, 1, 0), EINVAL);
    // The library lets no such time come to the kernel.
    check("SRQ_JET_TIME_015: the kernel refuses -1 ns, too",
          jet_clock_settime(CLOCK_REALTIME, &negative), EINVAL);
    check("SRQ_JET_MEM_006: no memory at the address of the time",
          jet_clock_settime(CLOCK_REALTIME, (const pok_time_t *) NOWHERE),
          EFAULT);
    check_offset("  the time is as before", before);
}

// The semaphore that nobody posts.
static sem_t never;

typedef struct {
    // How the thread waits, and until when (nanoseconds).
    void (*wait)(int64_t limit);
    int64_t limit;
    // When it went on (CLOCK_MONOTONIC), or 0.
    volatile int64_t ended;
} waiter_t;

static void sleep_realtime(int64_t limit)
{
    const struct timespec until = spec_of(limit);

    check("  clock_nanosleep() ends",
          clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &until, NULL), 0);
}

static void sleep_interval(int64_t limit)
{
    const struct timespec interval = spec_of(limit);

    check("  nanosleep() ends", nanosleep(&interval, NULL), 0);
}

static void sleep_monotonic(int64_t limit)
{
    const struct timespec until = spec_of(limit);

    check("  clock_nanosleep() ends",
          clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &until, NULL), 0);
}

static void wait_for_semaphore(int64_t limit)
{
    const struct timespec until = spec_of(limit);

    check("  sem_timedwait() ends", sem_timedwait(&never, &until), -1);
}

static void *run_waiter(void *arg)
{
    // MISRA C:2025 Rule 11.5 deviation: the argument of a thread is a void *.
    waiter_t *me = arg;

    me->wait(me->limit);
    me->ended = time_of(CLOCK_MONOTONIC);
    return NULL;
}

// The thread waits when this returns.
static void create_waiter(waiter_t *waiter)
{
    const struct sched_param param = { .sched_priority = HIGH };
    pthread_attr_t attr;
    pthread_t thread;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    check("  pthread_create()",
          pthread_create(&thread, &attr, run_waiter, waiter), 0);
}

static void sleep_for(int64_t nanoseconds)
{
    const struct timespec interval = spec_of(nanoseconds);

    (void) nanosleep(&interval, NULL);
}

static void test_waiting(void)
{
    static waiter_t far = { .wait = sleep_realtime };
    static waiter_t semaphore = { .wait = wait_for_semaphore };
    static waiter_t near = { .wait = sleep_realtime };
    static waiter_t interval = { .wait = sleep_interval };
    static waiter_t monotonic = { .wait = sleep_monotonic };
    const struct itimerspec after = { .it_value = spec_of(150 * MILLISECOND) };
    struct sigevent event = {
        .sigev_notify = SIGEV_SIGNAL,
        .sigev_signo = SIGUSR1
    };
    const struct timespec no_time = { .tv_sec = 0, .tv_nsec = 0 };
    sigset_t set;
    timer_t timer = 0;
    int64_t begin;

    check("  sem_init()", sem_init(&never, 0, 0U), 0);
    (void) sigemptyset(&set);
    (void) sigaddset(&set, SIGUSR1);
    (void) pthread_sigmask(SIG_BLOCK, &set, NULL);
    check("  timer_create()", timer_create(CLOCK_REALTIME, &event, &timer), 0);

    // The clock goes forward over the time of two threads.
    begin = time_of(CLOCK_MONOTONIC);
    far.limit = time_of(CLOCK_REALTIME) + HOUR;
    semaphore.limit = time_of(CLOCK_REALTIME) + (HOUR / 2);
    interval.limit = 100 * MILLISECOND;
    monotonic.limit = begin + (100 * MILLISECOND);
    create_waiter(&far);
    create_waiter(&semaphore);
    create_waiter(&interval);
    create_waiter(&monotonic);
    check("  timer_settime()", timer_settime(timer, 0, &after, NULL), 0);
    check("SRQ_JET_TIME_016: the clock comes closer to the times",
          move_clock(HOUR / 4), 0);
    check("  the threads still wait", far.ended + semaphore.ended, 0);
    check("SRQ_JET_TIME_016: the clock goes over the time of a thread",
          move_clock(HOUR), 0);
    // They have a higher priority: they have run before main() goes on.
    check("  clock_nanosleep() has ended", far.ended > begin, true);
    check("  sem_timedwait(), too", semaphore.ended > begin, true);
    check("SRQ_LIBC_TIMER_001: but no interval", interval.ended, 0);
    check("SRQ_LIBC_TIMER_002: nor a time of CLOCK_MONOTONIC", monotonic.ended,
          0);
    sleep_for(110 * MILLISECOND);
    check("  they end when their time comes",
          (interval.ended >= (begin + (100 * MILLISECOND))) &&
          (monotonic.ended >= (begin + (100 * MILLISECOND))), true);
    check("SRQ_LIBC_TIMER_009: nor a timer of CLOCK_REALTIME",
          sigtimedwait(&set, NULL, &no_time), -1);
    sleep_for(MAJOR_FRAME);
    check("  it expires when its time comes",
          sigtimedwait(&set, NULL, &no_time), SIGUSR1);
    errno = 0;

    // The clock goes back: the thread has to wait longer.
    begin = time_of(CLOCK_MONOTONIC);
    near.limit = time_of(CLOCK_REALTIME) + (50 * MILLISECOND);
    create_waiter(&near);
    check("SRQ_JET_TIME_016: the clock goes back by 100 ms",
          move_clock(-100 * MILLISECOND), 0);
    sleep_for(100 * MILLISECOND);
    check("  the thread still waits", near.ended, 0);
    sleep_for(100 * MILLISECOND);
    check("  it ends when the clock shows its time",
          near.ended >= (begin + (150 * MILLISECOND)), true);
    check("  timer_delete()", timer_delete(timer), 0);
}

// Computes until a time of CLOCK_MONOTONIC.
static void compute_until(int64_t end)
{
    while (time_of(CLOCK_MONOTONIC) < end) {
        // The time goes on.
    }
}

int main(void)
{
    const QUEUING_PORT_ID_TYPE to_p2 = create_port("TO_P2", SOURCE);
    const QUEUING_PORT_ID_TYPE to_p3 = create_port("TO_P3", SOURCE);
    const QUEUING_PORT_ID_TYPE from_p2 = create_port("FROM_P2", DESTINATION);

    test_clock();
    test_mistakes();
    test_waiting();

    // A thread of P2 waits for the time in an hour.
    send_message(to_p2);
    await_message(from_p2);
    check("one hour forward for P2", move_clock(FORWARD), 0);
    send_message(to_p2);

    // Now all of P2 waits: only the clock can let it go on.
    await_message(from_p2);
    check("one hour forward for all of P2", move_clock(FORWARD), 0);

    // A thread of P2 waits for a time that comes in this window of P1.
    await_message(from_p2);
    compute_until(time_of(CLOCK_MONOTONIC) + (10 * MILLISECOND));
    check("220 ms back for P2", move_clock(-BACK), 0);
    send_message(to_p2);

    // P3 also sets the clock: P2 has to be ready before.
    await_message(from_p2);
    send_message(to_p3);
    wait_for_change("SRQ_JET_TIME_016: P1 waits for a time that P3 sets",
                    time_of(CLOCK_REALTIME) + HOUR);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
