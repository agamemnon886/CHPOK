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

// The checks of nanosleep() and clock_nanosleep().

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.

	MISRA C:2025 Rule 19.2 deviation (this file): the value of a signal is a
	union in the standard.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): it tests
	<time.h>, and signals end a sleep.
*/

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <arinc653/error.h>
#include <arinc653/process.h>
#include <arinc653/types.h>
#include "timers.h"

#define NO_CLOCK 99
#define STACK_BYTES 8192
// Lower than the priority of main().
#define LOW 100

static volatile int32_t handled;
// Until when the function computes, a time of CLOCK_MONOTONIC.
static volatile int64_t handled_until;

static void handle(int signo)
{
    (void) signo;
    handled++;
    compute_until(handled_until);
}

static void test_intervals(void)
{
    struct timespec interval = spec_of(5 * MILLISECOND);
    struct timespec left = { .tv_sec = UNCHANGED, .tv_nsec = UNCHANGED };
    int64_t begin;

    wait_for_window();
    begin = now();
    check("SRQ_LIBC_TIMER_001: nanosleep()", nanosleep(&interval, &left), 0);
    check_time("  5 ms", now(), begin + (5 * MILLISECOND));
    check("  rmtp isn't changed", left.tv_sec, UNCHANGED);
    begin = now();
    check("SRQ_LIBC_TIMER_002: clock_nanosleep(CLOCK_MONOTONIC)",
          clock_nanosleep(CLOCK_MONOTONIC, 0, &interval, NULL), 0);
    check_time("  5 ms", now(), begin + (5 * MILLISECOND));
    begin = now();
    check("SRQ_LIBC_TIMER_002: clock_nanosleep(CLOCK_REALTIME)",
          clock_nanosleep(CLOCK_REALTIME, 0, &interval, NULL), 0);
    check_time("  5 ms", now(), begin + (5 * MILLISECOND));

    // It ends outside the window of P1: 45 ms after its begin.
    wait_for_window();
    begin = now();
    interval = spec_of(P1_WINDOW + (5 * MILLISECOND));
    check("SRQ_LIBC_TIMER_001: longer than the window",
          nanosleep(&interval, NULL), 0);
    check_time("  until the next window", now(), begin + MAJOR_FRAME);

    begin = now();
    interval = spec_of(0);
    check("SRQ_LIBC_TIMER_001: no time at all", nanosleep(&interval, NULL), 0);
    interval.tv_sec = -1;
    check("  a negative one", nanosleep(&interval, NULL), 0);
    check_time("  they return at once", now(), begin);
    interval = spec_of(SECOND - 1);
    interval.tv_sec = 0;
    check("  999999999 ns", interval.tv_nsec, 999999999);
    check("SRQ_LIBC_TIMER_001: nearly a second", nanosleep(&interval, NULL), 0);
}

static void test_mistakes(void)
{
    struct timespec interval = { .tv_sec = 0, .tv_nsec = -1 };
    struct timespec left = { .tv_sec = UNCHANGED, .tv_nsec = UNCHANGED };
    clockid_t own_clock = UNCHANGED;

    errno = 0;
    check_error("SRQ_LIBC_TIMER_001: -1 ns", nanosleep(&interval, &left),
                EINVAL);
    interval.tv_nsec = (long) SECOND;
    check_error("SRQ_LIBC_TIMER_001: 1000000000 ns",
                nanosleep(&interval, &left), EINVAL);
    check("SRQ_LIBC_TIMER_002: clock_nanosleep(), too",
          clock_nanosleep(CLOCK_MONOTONIC, 0, &interval, &left), EINVAL);
    check("  with TIMER_ABSTIME",
          clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &interval, &left),
          EINVAL);
    check("  rmtp isn't changed", left.tv_nsec, UNCHANGED);
    interval = spec_of(MILLISECOND);
    check("SRQ_LIBC_TIMER_002: no such clock",
          clock_nanosleep(NO_CLOCK, 0, &interval, NULL), EINVAL);
    (void) pthread_getcpuclockid(pthread_self(), &own_clock);
    check("SRQ_LIBC_TIMER_002: the processor time of the thread itself",
          clock_nanosleep(own_clock, 0, &interval, NULL), EINVAL);
    check("SRQ_LIBC_TIMER_002: that of the partition",
          clock_nanosleep(CLOCK_PROCESS_CPUTIME_ID, 0, &interval, NULL),
          ENOTSUP);
    check("  that of another thread",
          clock_nanosleep(own_clock + 1, 0, &interval, NULL), ENOTSUP);
    interval.tv_sec = -1;
    check("SRQ_LIBC_TIMER_002: no clock has a negative time",
          clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &interval, NULL),
          EINVAL);
    check("  errno is as before", errno, 0);
}

static void test_absolute(void)
{
    const clockid_t clocks[] = { CLOCK_MONOTONIC, CLOCK_REALTIME };

    for (uint32_t i = 0U; i < (sizeof(clocks) / sizeof(clocks[0])); i++) {
        int64_t end;
        struct timespec limit;

        wait_for_window();
        end = time_of(clocks[i]) + (5 * MILLISECOND);
        limit = spec_of(end);
        check("SRQ_LIBC_TIMER_002: until a time of the clock",
              clock_nanosleep(clocks[i], TIMER_ABSTIME, &limit, NULL), 0);
        check_time("  that time", time_of(clocks[i]), end);
        end = time_of(clocks[i]);
        check("  a time that is over",
              clock_nanosleep(clocks[i], TIMER_ABSTIME, &limit, NULL), 0);
        check_time("  it returns at once", time_of(clocks[i]), end);
    }
}

// A timer sends the signal 5 ms after now. Returns the time of now.
static int64_t send_soon(timer_t timer)
{
    const int64_t begin = now();

    (void) set_timer(timer, 0, 5 * MILLISECOND, 0);
    return begin;
}

static void test_interrupted(void)
{
    struct sigaction action = { .sa_handler = handle };
    const timer_t timer = create_timer(SIGUSR1);
    const sigset_t set = set_of(SIGUSR1);
    struct timespec interval = spec_of(20 * MILLISECOND);
    struct timespec left = { .tv_sec = UNCHANGED, .tv_nsec = UNCHANGED };
    struct timespec limit;
    int64_t begin;
    int64_t end;
    int error;

    check("  sigaction()", sigaction(SIGUSR1, &action, NULL), 0);
    (void) pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    wait_for_window();
    begin = send_soon(timer);
    error = nanosleep(&interval, &left);
    end = now();
    check_error("SRQ_LIBC_TIMER_003: a function has handled a signal", error,
                EINTR);
    check("  it was called", handled, 1);
    check_time("  the sleep ends then", end, begin + (5 * MILLISECOND));
    check_time("SRQ_LIBC_TIMER_003: the time that is left",
               end + nanoseconds_of(&left), begin + (20 * MILLISECOND));

    // SA_RESTART, one object for both, and none.
    action.sa_flags = SA_RESTART;
    check("  sigaction()", sigaction(SIGUSR1, &action, NULL), 0);
    begin = send_soon(timer);
    error = clock_nanosleep(CLOCK_MONOTONIC, 0, &interval, &interval);
    end = now();
    check("SRQ_LIBC_TIMER_003: also with SA_RESTART", error, EINTR);
    check_time("  one object for both", end + nanoseconds_of(&interval),
               begin + (20 * MILLISECOND));
    (void) send_soon(timer);
    check("  no object", clock_nanosleep(CLOCK_MONOTONIC, 0, &interval, NULL),
          EINTR);
    wait_for_window();
    begin = send_soon(timer);
    left.tv_sec = UNCHANGED;
    limit = spec_of(begin + (20 * MILLISECOND));
    check("SRQ_LIBC_TIMER_003: with TIMER_ABSTIME",
          clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &limit, &left),
          EINTR);
    check("  rmtp isn't changed", left.tv_sec, UNCHANGED);

    // The function runs longer than the thread wanted to sleep.
    wait_for_window();
    begin = send_soon(timer);
    handled_until = begin + (15 * MILLISECOND);
    interval = spec_of(10 * MILLISECOND);
    check("SRQ_LIBC_TIMER_003: the interval ends in the function",
          clock_nanosleep(CLOCK_MONOTONIC, 0, &interval, &left), EINTR);
    check("  nothing is left", nanoseconds_of(&left), 0);
    check("  the function was called for each", handled, 5);

    // The signal is blocked, or ignored: the sleep goes on.
    (void) pthread_sigmask(SIG_BLOCK, &set, NULL);
    wait_for_window();
    begin = now();
    interval = spec_of(10 * MILLISECOND);
    (void) send_soon(timer);
    check("SRQ_LIBC_TIMER_003: a blocked signal doesn't end the sleep",
          nanosleep(&interval, NULL), 0);
    check_time("  10 ms", now(), begin + (10 * MILLISECOND));
    check("  it is pending", await(SIGUSR1, 0, NULL), SIGUSR1);
    action.sa_handler = SIG_IGN;
    check("  sigaction()", sigaction(SIGUSR1, &action, NULL), 0);
    (void) pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    begin = now();
    (void) send_soon(timer);
    check("SRQ_LIBC_TIMER_003: nor one that is ignored",
          nanosleep(&interval, NULL), 0);
    check_time("  10 ms", now(), begin + (10 * MILLISECOND));
    (void) pthread_sigmask(SIG_BLOCK, &set, NULL);
    action.sa_handler = SIG_DFL;
    check("  sigaction()", sigaction(SIGUSR1, &action, NULL), 0);
    check("  timer_delete()", timer_delete(timer), 0);
    check("  the function wasn't called any more", handled, 5);
}

static volatile int64_t slept_until;

// A thread with a lower priority than main().
static void *sleep_as_thread(void *arg)
{
    const sigset_t set = set_of(SIGUSR1);
    const struct timespec interval = spec_of(10 * MILLISECOND);

    (void) pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    check("SRQ_LIBC_TIMER_003: another thread has taken the signal",
          nanosleep(&interval, NULL), 0);
    slept_until = now();
    return arg;
}

// The signal ends the wait of the thread, but main() takes it before the thread
// runs. So the thread goes on sleeping.
static void test_taken_signal(void)
{
    const struct sigaction action = { .sa_handler = handle };
    const struct sigaction by_default = { .sa_handler = SIG_DFL };
    const struct sched_param param = { .sched_priority = LOW };
    const union sigval value = { .sival_int = 0 };
    const struct timespec interval = spec_of(5 * MILLISECOND);
    pthread_attr_t attr;
    pthread_t thread;
    int64_t begin;

    check("  sigaction()", sigaction(SIGUSR1, &action, NULL), 0);
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    wait_for_window();
    begin = now();
    check("  pthread_create()",
          pthread_create(&thread, &attr, sleep_as_thread, NULL), 0);
    (void) nanosleep(&interval, NULL);
    (void) sigqueue(getpid(), SIGUSR1, value);
    check("  main() takes the signal", await(SIGUSR1, 0, NULL), SIGUSR1);
    (void) nanosleep(&interval, NULL);
    (void) nanosleep(&interval, NULL);
    check_time("  it has slept for 10 ms", slept_until,
               begin + (10 * MILLISECOND));
    check("  no function was called", handled, 5);
    check("  sigaction()", sigaction(SIGUSR1, &by_default, NULL), 0);
}

static volatile int32_t slept = UNCHANGED;
static volatile int32_t error_of_handler;
static volatile int64_t left_late;

static void sleep_as_process(void)
{
    const struct timespec interval = spec_of(5 * MILLISECOND);
    RETURN_CODE_TYPE ret;
    timer_t timer;

    slept = nanosleep(&interval, NULL);
    // The thread of the library has the same priority: it can't run meanwhile.
    timer = create_timer(SIGUSR1);
    (void) set_timer(timer, 0, MILLISECOND, 0);
    compute_until(now() + (2 * MILLISECOND));
    left_late = left_of(timer);
    (void) timer_delete(timer);
    RAISE_APPLICATION_ERROR(APPLICATION_ERROR, NULL, 0, &ret);
    // The error handler has stopped the process.
    slept = UNCHANGED;
    STOP_SELF();
}

// The error handler can't wait.
static void handle_error(void)
{
    const struct timespec interval = spec_of(MILLISECOND);
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    GET_ERROR_STATUS(&status, &ret);
    error_of_handler = clock_nanosleep(CLOCK_MONOTONIC, 0, &interval, NULL);
    STOP(status.FAILED_PROCESS_ID, &ret);
    STOP_SELF();
}

static void test_error_handler(void)
{
    RETURN_CODE_TYPE ret;

    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) handle_error, STACK_BYTES, &ret);
    check("  CREATE_ERROR_HANDLER()", (int64_t) ret, (int64_t) NO_ERROR);
}

// A process of ARINC 653 can sleep, too. Then it makes an error.
static void test_process(void)
{
    PROCESS_ATTRIBUTE_TYPE attributes = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) sleep_as_process,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = MAX_PRIORITY_VALUE,
        .DEADLINE = SOFT
    };
    const struct timespec interval = spec_of(10 * MILLISECOND);
    PROCESS_ID_TYPE process;
    RETURN_CODE_TYPE ret;

    (void) strncpy(attributes.NAME, "sleeper", sizeof(attributes.NAME));
    CREATE_PROCESS(&attributes, &process, &ret);
    check("  CREATE_PROCESS()", (int64_t) ret, (int64_t) NO_ERROR);
    START(process, &ret);
    check("  START()", (int64_t) ret, (int64_t) NO_ERROR);
    check("  it sleeps", slept, UNCHANGED);
    (void) nanosleep(&interval, NULL);
    check("SRQ_LIBC_TIMER_001: a process of ARINC 653", slept, 0);
    check("SRQ_LIBC_TIMER_013: a time that has come, but the timer is armed",
          left_late, 1);
    check("SRQ_LIBC_TIMER_001: the error handler can't sleep",
          error_of_handler, EDEADLK);
}

void test_sleep(void)
{
    test_intervals();
    test_mistakes();
    test_absolute();
    test_interrupted();
    test_taken_signal();
    test_error_handler();
    test_process();
}
