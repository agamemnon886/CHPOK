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

// The checks of the functions that wait for a signal.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.

	MISRA C:2025 Rule 21.10 deviation (this file): the time-outs are those
	of <time.h>.
*/

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <arinc653/process.h>
#include "signals.h"

#define NANOSECONDS 1000000000L
#define MICROSECOND 1000LL
// How often main() sends a signal to a thread that takes them all.
#define SENT 200
// A bit more than the time that a call takes.
#define SOON (MILLISECOND / 2)

// Which one of several waiting threads gets a signal.
static void test_which_thread(void)
{
    const sigset_t users = set_of_two(SIGUSR1, SIGUSR2);

    worker_of('A')->set = users;
    worker_of('B')->set = users;
    worker_of('C')->set = users;
    worker_of('D')->set = set_of(SIGUSR2);
    worker_of('P')->set = users;
    start('A', LOWER, "i");
    settle();
    start('C', LOW, "i");
    settle();
    start('B', LOW, "i");
    settle();
    start('D', MIDDLE, "i");
    settle();
    start('P', LOWER, "i");
    settle();
    check_log("SRQ_LIBC_SIGNAL_019: five threads wait", "");
    check("SRQ_LIBC_SIGNAL_012: SIGUSR1", send(SIGUSR1, 1), 0);
    check_set("  it isn't pending", pending_signals(), 0U);
    settle();
    check_log("  the highest priority, the longest wait", "Ci:10=1");
    check("  SIGUSR1", send(SIGUSR1, 2) + send(SIGUSR1, 3), 0);
    settle();
    check_log("  the next ones", "Bi:10=2 Ai:10=3");
    check("  SIGUSR2", send(SIGUSR2, 4) + send(SIGUSR2, 5), 0);
    settle();
    check_log("  the thread for this signal, and a process of ARINC 653",
              "Di:12=4 Pi:12=5");
    check("  SIGUSR2, nobody waits", send(SIGUSR2, 6), 0);
    check_set("  it is pending", pending_signals(), set_of(SIGUSR2));
    start('A', HIGH, "w");
    check_log("SRQ_LIBC_SIGNAL_019: a thread takes it", "Aw:12");
}

// A thread that gets a signal runs at once if it has a higher priority.
static void test_at_once(void)
{
    worker_t *b = worker_of('B');

    worker_of('A')->set = set_of(SIGRTMIN);
    b->signo = SIGRTMIN;
    b->value = -1;
    start('A', HIGH, "in");
    start('B', LOW, "qnqn");
    settle();
    check_log("SRQ_LIBC_SIGNAL_012: the thread runs before the sender goes on",
              "Ai:32=-1 An Bq Bn Bq Bn");
    start('A', HIGH, "i");
    check_log("  the second signal", "Ai:32=-1");

    // A priority that has changed while the threads wait counts.
    b->set = set_of(SIGRTMIN);
    start('A', LOWER, "i");
    settle();
    start('B', LOW, "i");
    settle();
    (void) pthread_setschedprio(worker_of('A')->id, MIDDLE);
    check("  two threads wait", send(SIGRTMIN, 1) + send(SIGRTMIN, 2), 0);
    settle();
    check_log("  the new priority counts", "Ai:32=1 Bi:32=2");
}

/*
	Lets the thread A wait with a time-out for a signal that nobody sends,
	and checks how long it has waited. The partition may have no window at
	the end of this time.
*/
static void time_out(const char *name, int64_t length)
{
    const int64_t most = length + (MAJOR_FRAME - P1_WINDOW) + SOON;
    worker_t *a = worker_of('A');

    a->timeout = interval_of(length);
    start('A', HIGH, "t");
    if (length > 0) {
        check_log(name, "");
        for (int64_t i = 0; i <= (length / MAJOR_FRAME); i++) {
            settle();
        }
        check_log("  the time is over", "At:EAGAIN");
    } else {
        check_log(name, "At:EAGAIN");
    }
    (void) printf("     after %lld us\n",
                  (long long) (a->duration / MICROSECOND));
    check("  not too early", a->duration >= length, true);
    check("  not too late", a->duration < most, true);
}

static void test_time_outs(void)
{
    worker_t *a = worker_of('A');
    const struct timespec wrong[] = {
        { .tv_sec = 0, .tv_nsec = NANOSECONDS },
        { .tv_sec = 0, .tv_nsec = -1 }
    };
    const struct timespec longest = {
        .tv_sec = LLONG_MAX, .tv_nsec = NANOSECONDS - 1
    };

    a->set = set_of(SIGUSR1);
    time_out("SRQ_LIBC_SIGNAL_021: sigtimedwait(), 3 ms", 3 * MILLISECOND);
    time_out("  no time at all", 0);
    // The nanoseconds of the clock and of this time make more than a second.
    time_out("  nearly a second", SECOND - MILLISECOND);

    a->timeout = (struct timespec) { .tv_sec = -1, .tv_nsec = 0 };
    start('A', HIGH, "t");
    check_log("  a time that is over", "At:EAGAIN");

    for (size_t i = 0U; i < (sizeof(wrong) / sizeof(wrong[0])); i++) {
        a->timeout = wrong[i];
        start('A', HIGH, "t");
        check_log("SRQ_LIBC_SIGNAL_021: wrong nanoseconds", "At:EINVAL");
        check("  a signal is pending", send(SIGUSR1, 3), 0);
        start('A', HIGH, "t");
        check_log("  then they don't matter", "At:10=3");
    }

    a->timeout = longest;
    start('A', HIGH, "t");
    settle();
    check_log("SRQ_LIBC_SIGNAL_021: the longest time", "");
    check("  a signal comes in time", send(SIGUSR1, 4), 0);
    check_log("  the thread has it", "At:10=4");
    a->timeout = interval_of(SECOND);
    start('A', HIGH, "t");
    check("  a signal comes in time", send(SIGUSR1, 5), 0);
    check_log("  the thread has it", "At:10=5");
}

/*
	A signal that is sent when the time of a waiting thread is over, but the
	thread hasn't run yet.
*/
static void test_late_signal(void)
{
    const int64_t begin = now();

    worker_of('A')->set = set_of(SIGUSR1);
    worker_of('A')->timeout = interval_of(2 * MILLISECOND);
    worker_of('B')->set = set_of(SIGUSR1);
    start('B', LOWER, "i");
    start('A', LOW, "t");
    settle();
    check_log("SRQ_LIBC_SIGNAL_021: the time is over", "At:EAGAIN");

    worker_of('A')->timeout = interval_of(MAJOR_FRAME + (2 * MILLISECOND));
    start('A', LOW, "t");
    settle();
    while (now() < (begin + (3 * MAJOR_FRAME))) {
        // The time of A ends, but main() runs.
    }
    check("SRQ_LIBC_SIGNAL_012: a signal after that", send(SIGUSR1, 7), 0);
    check_set("  it isn't pending", pending_signals(), 0U);
    settle();
    check_log("  the other thread has it", "At:EAGAIN Bi:10=7");

    worker_of('A')->timeout = interval_of(MAJOR_FRAME + (2 * MILLISECOND));
    start('A', LOW, "t");
    settle();
    while (now() < (begin + (6 * MAJOR_FRAME))) {
        // The time of A ends, but main() runs.
    }
    check("  a signal, nobody else waits", send(SIGUSR1, 8), 0);
    check_set("  it is pending", pending_signals(), set_of(SIGUSR1));
    settle();
    check_log("  the thread doesn't have it", "At:EAGAIN");
    start('A', HIGH, "i");
    check_log("  now it takes it", "Ai:10=8");
}

// Without a place for the information, without a limit, and SIGKILL.
static void test_arguments(void)
{
    const sigset_t set = set_of(SIGUSR1);
    int signo = UNCHANGED;

    check("SRQ_LIBC_SIGNAL_020: three signals", send(SIGUSR1, 1) +
          send(SIGUSR1, 2) + send(SIGUSR1, 3), 0);
    check("  sigwaitinfo() without a place", sigwaitinfo(&set, NULL), SIGUSR1);
    check("  sigtimedwait() without a place, without a limit",
          sigtimedwait(&set, NULL, NULL), SIGUSR1);
    check("  sigwait()", sigwait(&set, &signo), 0);
    check("  the number", signo, SIGUSR1);
    check_set("  nothing is pending", pending_signals(), 0U);
}

// A thread that is stopped while it waits doesn't get a signal any more.
static void test_stopped(void)
{
    const sigset_t set = set_of(SIGUSR1);
    RETURN_CODE_TYPE ret;

    worker_of('A')->set = set;
    start('A', LOW, "i");
    settle();
    STOP(process_of(worker_of('A')), &ret);
    check("STOP() of a thread that waits", (int64_t) ret, (int64_t) NO_ERROR);
    check("SRQ_LIBC_SIGNAL_012: a signal", send(SIGUSR1, 9), 0);
    check_set("  it is pending", pending_signals(), set);
    check("  main() takes it", sigwaitinfo(&set, NULL), SIGUSR1);
    start_again('A');
    check_log("  the thread did nothing", "");
}

// Signals come at any time to a thread that takes one after the other.
static void test_many(void)
{
    const sigset_t set = set_of(SIGRTMIN);
    const struct timespec no_time = { .tv_sec = 0, .tv_nsec = 0 };
    int32_t wrong = 0;
    int32_t next = 0;
    int32_t late = 0;

    worker_of('A')->signo = SIGRTMIN;
    for (int32_t i = 0; i < SENT; i++) {
        // It ends before, while or after the thread sends the signal.
        const struct timespec soon = interval_of(i * MICROSECOND);
        siginfo_t info = { .si_signo = 0 };

        worker_of('A')->value = (int) i;
        start('A', LOW, "x");
        if (sigtimedwait(&set, &info, &soon) != SIGRTMIN) {
            late++;
        }
        wait_for('A');
        if (info.si_signo == 0) {
            (void) sigtimedwait(&set, &info, &no_time);
        }
        if (info.si_value.sival_int != (int) next) {
            wrong++;
        }
        next++;
    }
    (void) printf("     %d of %d came after the time-out\n", (int) late,
                  (int) SENT);
    check("SRQ_LIBC_SIGNAL_021: many signals, each one once", wrong, 0);
    check("  some in time, some later", (late > 0) && (late < SENT), true);
    check_set("  nothing is pending", pending_signals(), 0U);
}

void test_waiting(void)
{
    test_which_thread();
    test_at_once();
    test_time_outs();
    test_late_signal();
    test_arguments();
    test_stopped();
    test_many();
}
