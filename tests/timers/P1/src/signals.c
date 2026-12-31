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

// The checks of the signals of timers and of their overruns.

/*
	MISRA C:2025 Rule 19.2 deviation (this file): the value of a signal is a
	union in the standard.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): it tests
	the timers of <time.h>, which send signals.
*/

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <posix_config.h>
#include "timers.h"

// The highest priority that a thread can have.
#define HIGHEST 238
// The place of a timer in its ID (TIMER_ID_STEP).
#define ID_STEP 1024

static void test_info(void)
{
    const timer_t with_value = create_timer(SIGRTMIN);
    timer_t by_default = UNCHANGED;
    siginfo_t info;

    check("SRQ_LIBC_TIMER_005: without a struct sigevent",
          timer_create(CLOCK_MONOTONIC, NULL, &by_default), 0);
    check("  its time", set_timer(by_default, 0, MILLISECOND, 0), 0);
    check("  SIGALRM comes", await(SIGALRM, SECOND, &info), SIGALRM);
    check("  si_code", info.si_code, SI_TIMER);
    check("  si_value is the ID", info.si_value.sival_int, by_default);
    check("  its time", set_timer(with_value, 0, MILLISECOND, 0), 0);
    check("SRQ_LIBC_TIMER_005: the signal", await(SIGRTMIN, SECOND, &info),
          SIGRTMIN);
    check("  si_signo", info.si_signo, SIGRTMIN);
    check("  si_code", info.si_code, SI_TIMER);
    check("  si_value", info.si_value.sival_int, VALUE);
    check("SRQ_LIBC_TIMER_017: no overrun", timer_getoverrun(with_value), 0);
    check("  timer_delete()", timer_delete(with_value), 0);
    check("  timer_delete()", timer_delete(by_default), 0);
}

static void test_overruns(void)
{
    const timer_t timer = create_timer(SIGUSR1);
    int64_t begin;

    // It expires after 1 ms, 2 ms, ..., 10 ms.
    wait_for_window();
    begin = now();
    check("  1 ms", set_timer(timer, TIMER_ABSTIME, begin + MILLISECOND,
                              MILLISECOND), 0);
    compute_until(begin + (10 * MILLISECOND) + (500 * MICROSECOND));
    check("SRQ_LIBC_TIMER_012: the signal is pending",
          await(SIGUSR1, 0, NULL), SIGUSR1);
    check("SRQ_LIBC_TIMER_017: nine overruns", timer_getoverrun(timer), 9);
    check("  there is no other signal", await(SIGUSR1, 0, NULL), 0);
    compute_until(begin + (11 * MILLISECOND) + (500 * MICROSECOND));
    check("SRQ_LIBC_TIMER_017: until a thread gets the next signal",
          timer_getoverrun(timer), 9);
    check("  the next one", await(SIGUSR1, 0, NULL), SIGUSR1);
    check("SRQ_LIBC_TIMER_017: without an overrun", timer_getoverrun(timer), 0);

    // Perhaps it has just expired again.
    check("  no other signal", set_timer(timer, 0, 0, 0), 0);
    (void) await(SIGUSR1, 0, NULL);

    // 41 ms to 50 ms: P1 has no window.
    (void) set_timer(timer, TIMER_ABSTIME, begin + (39 * MILLISECOND),
                     MILLISECOND);
    (void) await(SIGUSR1, SECOND, NULL);
    check_time("  a signal after 39 ms", now(), begin + (39 * MILLISECOND));
    (void) await(SIGUSR1, SECOND, NULL);
    check("SRQ_LIBC_TIMER_017: those while P1 doesn't run",
          timer_getoverrun(timer) >= 9, true);
    check("  not more", timer_getoverrun(timer) <= 11, true);
    check("  timer_delete()", timer_delete(timer), 0);
}

// Overruns of 25 days, which the test writes into the timer.
static void test_most_overruns(void)
{
    const timer_t timer = create_timer(SIGUSR1);
    __libc_timer_t *place = &posix_config_timers[timer % ID_STEP];
    int64_t begin;

    wait_for_window();
    begin = now();
    check("  1 ms", set_timer(timer, 0, MILLISECOND, MILLISECOND), 0);
    compute_until(begin + (2 * MILLISECOND) + (500 * MICROSECOND));
    check("  one overrun", place->overruns, 1);
    place->overruns = DELAYTIMER_MAX - 1;
    compute_until(begin + (4 * MILLISECOND) + (500 * MICROSECOND));
    check("  the signal", await(SIGUSR1, 0, NULL), SIGUSR1);
    check("SRQ_LIBC_TIMER_017: not more than DELAYTIMER_MAX",
          timer_getoverrun(timer), DELAYTIMER_MAX);
    check("  timer_delete()", timer_delete(timer), 0);
}

// All places for signals of sigqueue() are taken.
static void test_full_queue(void)
{
    const union sigval value = { .sival_int = 0 };
    const timer_t first = create_timer(SIGUSR1);
    const timer_t second = create_timer(SIGUSR2);
    siginfo_t info = { .si_code = UNCHANGED };
    int32_t sent = 0;
    int32_t received = 0;

    check("  the first timer", set_timer(first, 0, MILLISECOND, 0), 0);
    compute_until(now() + (2 * MILLISECOND));
    while (sigqueue(getpid(), SIGRTMAX, value) == 0) {
        sent++;
    }
    check("SRQ_LIBC_TIMER_012: a timer takes no place of sigqueue()", sent,
          SIGQUEUE_MAX);
    check("  errno", errno, EAGAIN);
    errno = 0;
    check("  the second timer", set_timer(second, 0, MILLISECOND, 0), 0);
    compute_until(now() + (2 * MILLISECOND));
    check("SRQ_LIBC_TIMER_012: the queue is full, the first signal",
          await(SIGUSR1, 0, NULL), SIGUSR1);
    check("  the second one", await(SIGUSR2, 0, NULL), SIGUSR2);
    check("SRQ_LIBC_TIMER_012: they leave no place for sigqueue()",
          sigqueue(getpid(), SIGRTMAX, value), -1);
    errno = 0;
    while (await(SIGRTMAX, 0, NULL) == SIGRTMAX) {
        received++;
    }
    check("  those of sigqueue()", received, SIGQUEUE_MAX);
    check("  one more", sigqueue(getpid(), SIGRTMAX, value), 0);
    check("  it comes", await(SIGRTMAX, 0, NULL), SIGRTMAX);

    // The signal of a deleted timer is behind another one.
    check("  a signal", sigqueue(getpid(), SIGUSR1, value), 0);
    check("  the first timer", set_timer(first, 0, MILLISECOND, 0), 0);
    check("  the second timer", set_timer(second, 0, MILLISECOND, 0), 0);
    compute_until(now() + (2 * MILLISECOND));
    check("  timer_delete()", timer_delete(first), 0);
    check("SRQ_LIBC_TIMER_008: the other signal stays",
          await(SIGUSR1, 0, &info), SIGUSR1);
    check("  it is that of sigqueue()", info.si_code, SI_QUEUE);
    check("  that of the timer is gone", await(SIGUSR1, 0, NULL), 0);
    check("  that of the other timer stays", await(SIGUSR2, 0, NULL), SIGUSR2);
    check("  timer_delete()", timer_delete(second), 0);
}

static timer_t shown_timer;
static volatile int32_t value_sum;
static volatile int32_t overruns;
static volatile int64_t called_at_time;

static void note_signal(int signo, siginfo_t *info, void *context)
{
    (void) signo;
    (void) context;
    called_at_time = now();
    overruns = timer_getoverrun(shown_timer);
    value_sum += info->si_value.sival_int;
}

// The thread computes with the highest priority. Only the thread of the library
// has a higher one.
static void *compute(void *arg)
{
    const sigset_t set = set_of(SIGUSR1);
    const int64_t begin = now();

    (void) pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    check("  2 ms", set_timer(shown_timer, 0, 2 * MILLISECOND, 0), 0);
    compute_until(begin + (5 * MILLISECOND));
    check("SRQ_LIBC_TIMER_011: the signal interrupts a thread that computes",
          value_sum, VALUE);
    check_time("  after 2 ms", called_at_time, begin + (2 * MILLISECOND));
    check("SRQ_LIBC_TIMER_017: no overrun, in the function", overruns, 0);
    return arg;
}

static void test_handler(void)
{
    const struct sigaction action = {
        .sa_sigaction = note_signal,
        .sa_flags = SA_SIGINFO
    };
    const struct sigaction by_default = { .sa_handler = SIG_DFL };
    const struct sched_param param = { .sched_priority = HIGHEST };
    pthread_attr_t attr;
    pthread_t thread;

    shown_timer = create_timer(SIGUSR1);
    overruns = UNCHANGED;
    check("  sigaction()", sigaction(SIGUSR1, &action, NULL), 0);
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    wait_for_window();
    // It runs at once, until it ends.
    check("  pthread_create()", pthread_create(&thread, &attr, compute, NULL),
          0);
    check("  sigaction()", sigaction(SIGUSR1, &by_default, NULL), 0);
    check("  timer_delete()", timer_delete(shown_timer), 0);
}

void test_signals(void)
{
    test_info();
    test_overruns();
    test_most_overruns();
    test_full_queue();
    test_handler();
}
