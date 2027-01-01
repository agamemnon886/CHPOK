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
 * Modified by Kirill Brazhnikov, 2027-01-01: the calls that wait are in the
 * notifier of a timer.
 */

// The checks of timers whose functions a thread calls.

/*
	MISRA C:2025 Rule 19.2 deviation (this file): the value of an event is a
	union in the standard.

	MISRA C:2025 Rule 21.5, Rule 21.10 and Rule 21.12 deviation (this file):
	it tests the timers of <time.h>, and with which floating-point
	environment and blocked signals their functions run.
*/

#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <posix_config.h>
#include "timers.h"

#define STACK_BYTES 8192
#define STACK_ALIGNMENT 16
#define PRIORITY 77
#define OTHER_PRIORITY 130
#define ID_STEP 1024

static uint8_t stack[STACK_BYTES] __attribute__((aligned(STACK_ALIGNMENT)));

// What the functions have seen.
static volatile int32_t calls;
static volatile int32_t sum;
static volatile int64_t called_at;
static pthread_t caller;
static sigset_t blocked;
static volatile int32_t rounding;
static volatile int32_t priority;
static int64_t duration;

static void note_call(union sigval value)
{
    struct sched_param param = { .sched_priority = UNCHANGED };
    int policy;

    called_at = now();
    calls++;
    sum += value.sival_int;
    caller = pthread_self();
    (void) pthread_sigmask(SIG_BLOCK, NULL, &blocked);
    (void) pthread_getschedparam(caller, &policy, &param);
    priority = param.sched_priority;
    rounding = fegetround();
    (void) fesetround(FE_UPWARD);
    if (duration > 0) {
        const struct timespec interval = spec_of(duration);

        (void) nanosleep(&interval, NULL);
    }
}

// Returns the ID of the new timer; attr can be NULL.
static timer_t create_caller(pthread_attr_t *attr)
{
    struct sigevent event = {
        .sigev_notify = SIGEV_THREAD,
        .sigev_value.sival_int = VALUE,
        .sigev_notify_function = note_call,
        .sigev_notify_attributes = attr
    };
    timer_t timer = UNCHANGED;

    check("  timer_create(), SIGEV_THREAD",
          timer_create(CLOCK_MONOTONIC, &event, &timer), 0);
    return timer;
}

static void sleep_for(int64_t nanoseconds)
{
    const struct timespec interval = spec_of(nanoseconds);

    (void) nanosleep(&interval, NULL);
}

static void test_calls(void)
{
    const sigset_t set = set_of(SIGUSR2);
    struct sched_param param;
    pthread_t first;
    timer_t timer;
    int64_t begin;
    int policy;

    (void) pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    timer = create_caller(NULL);
    (void) pthread_sigmask(SIG_BLOCK, &set, NULL);
    (void) pthread_getschedparam(pthread_self(), &policy, &param);
    wait_for_window();
    begin = now();
    check("  5 ms, once", set_timer(timer, 0, 5 * MILLISECOND, 0), 0);
    check("  no call yet", calls, 0);
    sleep_for(10 * MILLISECOND);
    check("SRQ_LIBC_TIMER_006: a thread calls the function", calls, 1);
    check("  with the value", sum, VALUE);
    check_time("SRQ_LIBC_TIMER_011: after 5 ms", called_at,
               begin + (5 * MILLISECOND));
    check("  another thread than main()",
          pthread_equal(caller, pthread_self()), 0);
    check("SRQ_LIBC_TIMER_006: with the signals of the one that creates it",
          (blocked & set) == 0U, true);
    check("  and its priority", priority, param.sched_priority);
    first = caller;

    // One call for each expiration, also if the function is slower.
    calls = 0;
    duration = 3 * MILLISECOND;
    wait_for_window();
    begin = now();
    check("  1 ms", set_timer(timer, 0, MILLISECOND, MILLISECOND), 0);
    compute_until(begin + (5 * MILLISECOND) + (500 * MICROSECOND));
    check("  0", set_timer(timer, 0, 0, 0), 0);
    sleep_for(20 * MILLISECOND);
    check("SRQ_LIBC_TIMER_006: one call for each expiration", calls, 5);
    check("SRQ_LIBC_TIMER_006: with the environment of a new thread", rounding,
          FE_TONEAREST);
    check("  no overrun", timer_getoverrun(timer), 0);
    duration = 0;

    // The calls that are left end with the timer.
    calls = 0;
    duration = 5 * MILLISECOND;
    wait_for_window();
    check("  1 ms", set_timer(timer, 0, MILLISECOND, MILLISECOND), 0);
    sleep_for(4 * MILLISECOND);
    check("SRQ_LIBC_TIMER_008: timer_delete()", timer_delete(timer), 0);
    sleep_for(20 * MILLISECOND);
    check("  the function that runs then is the last one", calls, 1);
    duration = 0;

    // The next timer gets the same thread, with the attributes of its own.
    calls = 0;
    (void) fesetround(FE_DOWNWARD);
    timer = create_caller(NULL);
    (void) fesetround(FE_TONEAREST);
    check("  1 ms", set_timer(timer, 0, MILLISECOND, 0), 0);
    sleep_for(5 * MILLISECOND);
    check("SRQ_LIBC_TIMER_006: another timer with a function", calls, 1);
    check("  its thread is the one of the last",
          pthread_equal(caller, first) != 0, true);
    check("  with the signals of now", (blocked & set) == set, true);
    check("  and the environment of now", rounding, FE_DOWNWARD);
    check("  timer_delete()", timer_delete(timer), 0);

    // It also inherits the priority of now.
    (void) pthread_setschedprio(pthread_self(), OTHER_PRIORITY);
    timer = create_caller(NULL);
    check("  1 ms", set_timer(timer, 0, MILLISECOND, 0), 0);
    sleep_for(5 * MILLISECOND);
    check("  and the priority of now", priority, OTHER_PRIORITY);
    (void) pthread_setschedprio(pthread_self(), param.sched_priority);
    check("  timer_delete()", timer_delete(timer), 0);
}

static void test_attributes(void)
{
    const struct sched_param param = { .sched_priority = PRIORITY };
    pthread_attr_t attr;
    struct sigevent event = {
        .sigev_notify = SIGEV_THREAD,
        .sigev_notify_function = note_call,
        .sigev_notify_attributes = &attr
    };
    pthread_t first;
    timer_t timer;

    // The thread of the last timer is there, but not for wrong attributes.
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_destroy(&attr);
    check_error("SRQ_LIBC_TIMER_006: attributes that nobody has initialized",
                timer_create(CLOCK_MONOTONIC, &event, &timer), EINVAL);

    // It gets another priority.
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    calls = 0;
    timer = create_caller(&attr);
    check("  1 ms", set_timer(timer, 0, MILLISECOND, 0), 0);
    sleep_for(5 * MILLISECOND);
    check("SRQ_LIBC_TIMER_006: with a priority", priority, PRIORITY);
    first = caller;
    check("  timer_delete()", timer_delete(timer), 0);

    // With another stack, it is another thread.
    (void) pthread_attr_setstack(&attr, stack, sizeof(stack));
    timer = create_caller(&attr);
    check("  1 ms", set_timer(timer, 0, MILLISECOND, 0), 0);
    sleep_for(5 * MILLISECOND);
    check("SRQ_LIBC_TIMER_006: with a stack", calls, 2);
    check("  another thread", pthread_equal(caller, first), 0);
    check("  the priority", priority, PRIORITY);
    check("  timer_delete()", timer_delete(timer), 0);
}

// More calls than an unsigned int has, which the test writes into the timer.
static void test_most_calls(void)
{
    const timer_t timer = create_caller(NULL);
    __libc_timer_t *place = &posix_config_timers[timer % ID_STEP];

    duration = 5 * MILLISECOND;
    wait_for_window();
    check("  1 ms", set_timer(timer, 0, MILLISECOND, MILLISECOND), 0);
    compute_until(now() + (2 * MILLISECOND));
    place->notifier.calls = UINT_MAX - 1U;
    compute_until(now() + (2 * MILLISECOND));
    check("SRQ_LIBC_TIMER_006: the most calls that wait",
          place->notifier.calls == UINT_MAX, true);
    check("  timer_delete()", timer_delete(timer), 0);
    duration = 0;
    sleep_for(20 * MILLISECOND);
}

static void *do_nothing(void *arg)
{
    return arg;
}

// The threads that are left in config.xml, and then a timer without one.
static void test_no_thread(void)
{
    struct sigevent event = {
        .sigev_notify = SIGEV_THREAD,
        .sigev_notify_function = note_call
    };
    timer_t timers[TIMERS];
    timer_t timer = UNCHANGED;
    pthread_attr_t attr;
    pthread_t thread;
    int32_t created = 0;

    while (pthread_create(&thread, NULL, do_nothing, NULL) == 0) {
        created++;
    }
    // One in signals.c, one and a process in sleep.c, and two for timers were
    // there before.
    check("SRQ_LIBC_TIMER_016: config.xml counts no thread of libc",
          created + 5, THREADS);
    // Two timers have a thread. These take them.
    timers[0] = create_caller(NULL);
    check_error("SRQ_LIBC_TIMER_006: no thread is left",
                timer_create(CLOCK_MONOTONIC, &event, &timer), EAGAIN);
    // The timers without a thread are used first: two are left for this.
    timers[1] = create_timer(SIGUSR1);
    timers[2] = create_timer(SIGUSR1);
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setstack(&attr, stack, sizeof(stack));
    timers[3] = create_caller(&attr);
    check("SRQ_LIBC_TIMER_006: the thread for this stack is still there",
          timer_delete(timers[3]), 0);
    check_error("SRQ_LIBC_TIMER_006: the last timer has another stack",
                timer_create(CLOCK_MONOTONIC, &event, &timer), EAGAIN);
    // It is the one with the memory of test_attributes(), all of it.
    (void) pthread_attr_setstack(&attr, stack, sizeof(stack) / 2U);
    event.sigev_notify_attributes = &attr;
    check_error("  the size of the stack is another one",
                timer_create(CLOCK_MONOTONIC, &event, &timer), EAGAIN);
    timers[3] = create_timer(SIGUSR1);
    for (uint32_t i = 0U; i < (uint32_t) TIMERS; i++) {
        check("  timer_delete()", timer_delete(timers[i]), 0);
    }
    timer = create_caller(NULL);
    calls = 0;
    check("  1 ms", set_timer(timer, 0, MILLISECOND, 0), 0);
    sleep_for(5 * MILLISECOND);
    check("  the thread that is there works on", calls, 1);
    check("  timer_delete()", timer_delete(timer), 0);
}

void test_threads(void)
{
    test_calls();
    test_attributes();
    test_most_calls();
    test_no_thread();
}
