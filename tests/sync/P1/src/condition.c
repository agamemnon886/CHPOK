/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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

// The checks of the condition variables. tests/signals has those with signals.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): the time limits are those
	of <time.h>.
*/

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <arinc653/types.h>
#include <arinc653/process.h>
#include "sync.h"

// What an output of a function has before the call.
#define UNCHANGED (-7)
// A clock that doesn't exist.
#define WRONG_CLOCK 77
#define NANOSECONDS 1000000000L
// The condition variable with CLOCK_MONOTONIC, and its mutex.
#define MONOTONIC PLAIN_2
// The time limits of a thread: 9 ms, 18 ms, ...
#define LIMITS 6
#define LIMIT_STEP (9 * MILLISECOND)

static void lock(int32_t number)
{
    check("  main() locks the mutex", pthread_mutex_lock(&mutexes[number]), 0);
}

static void unlock(int32_t number)
{
    check("  main() unlocks the mutex", pthread_mutex_unlock(&mutexes[number]),
          0);
}

static void signal_one(int32_t number)
{
    check("  pthread_cond_signal()", pthread_cond_signal(&conditions[number]),
          0);
}

static void check_clock(const char *name, const pthread_condattr_t *attr,
                        clockid_t want)
{
    clockid_t found = UNCHANGED;

    check(name, pthread_condattr_getclock(attr, &found), 0);
    check("  the clock", found, want);
}

// All functions refuse an object that hasn't the attributes of a condition
// variable.
static void check_no_attributes(const char *name, pthread_condattr_t *attr)
{
    const pthread_condattr_t before = *attr;
    pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
    clockid_t found = UNCHANGED;

    (void) printf("     %s:\n", name);
    check("SRQ_LIBC_PTHREAD_046: pthread_condattr_destroy()",
          pthread_condattr_destroy(attr), EINVAL);
    check("SRQ_LIBC_PTHREAD_047: pthread_condattr_getclock()",
          pthread_condattr_getclock(attr, &found), EINVAL);
    check("  nothing is stored", found, UNCHANGED);
    check("SRQ_LIBC_PTHREAD_047: pthread_condattr_setclock()",
          pthread_condattr_setclock(attr, CLOCK_MONOTONIC), EINVAL);
    check("  the object is unchanged",
          is_same(attr, &before, sizeof(before)), true);
    check("SRQ_LIBC_PTHREAD_048: pthread_cond_init()",
          pthread_cond_init(&cond, attr), EINVAL);
    check("  the condition variable is as before",
          pthread_cond_signal(&cond), 0);
}

static void test_attributes(void)
{
    const clockid_t cpu_clock = CLOCK_PROCESS_CPUTIME_ID;
    pthread_condattr_t attr;

    (void) memset(&attr, FILL, sizeof(attr));
    check_no_attributes("attributes that aren't initialized", &attr);
    check("SRQ_LIBC_PTHREAD_045: pthread_condattr_init()",
          pthread_condattr_init(&attr), 0);
    check_clock("  pthread_condattr_getclock()", &attr, CLOCK_REALTIME);
    check("SRQ_LIBC_PTHREAD_047: CLOCK_MONOTONIC",
          pthread_condattr_setclock(&attr, CLOCK_MONOTONIC), 0);
    check_clock("  pthread_condattr_getclock()", &attr, CLOCK_MONOTONIC);
    check("SRQ_LIBC_PTHREAD_047: a clock of the processor time",
          pthread_condattr_setclock(&attr, cpu_clock), EINVAL);
    check("SRQ_LIBC_PTHREAD_047: a clock that doesn't exist",
          pthread_condattr_setclock(&attr, WRONG_CLOCK), EINVAL);
    check_clock("  nothing has changed", &attr, CLOCK_MONOTONIC);
    check("SRQ_LIBC_PTHREAD_048: pthread_cond_init() with this clock",
          pthread_cond_init(&conditions[MONOTONIC], &attr), 0);
    check("SRQ_LIBC_PTHREAD_047: CLOCK_REALTIME",
          pthread_condattr_setclock(&attr, CLOCK_REALTIME), 0);
    check_clock("  pthread_condattr_getclock()", &attr, CLOCK_REALTIME);
    check("SRQ_LIBC_PTHREAD_048: another one with the other clock",
          pthread_cond_init(&conditions[CEILING_LOW], &attr), 0);
    check("SRQ_LIBC_PTHREAD_046: pthread_condattr_destroy()",
          pthread_condattr_destroy(&attr), 0);
    check_no_attributes("attributes that are destroyed", &attr);
    check("SRQ_LIBC_PTHREAD_045: pthread_condattr_init() again",
          pthread_condattr_init(&attr), 0);
}

// All functions refuse an object that isn't a condition variable. main() owns
// the mutex.
static void check_no_condition(const char *name, pthread_cond_t *cond)
{
    const pthread_cond_t before = *cond;
    const struct timespec limit = in(SECOND);

    (void) printf("     %s:\n", name);
    check("SRQ_LIBC_PTHREAD_050: pthread_cond_wait()",
          pthread_cond_wait(cond, &mutexes[PLAIN]), EINVAL);
    check("SRQ_LIBC_PTHREAD_052: pthread_cond_timedwait()",
          pthread_cond_timedwait(cond, &mutexes[PLAIN], &limit), EINVAL);
    check("SRQ_LIBC_PTHREAD_053: pthread_cond_signal()",
          pthread_cond_signal(cond), EINVAL);
    check("SRQ_LIBC_PTHREAD_054: pthread_cond_broadcast()",
          pthread_cond_broadcast(cond), EINVAL);
    check("SRQ_LIBC_PTHREAD_056: pthread_cond_destroy()",
          pthread_cond_destroy(cond), EINVAL);
    check("  the object is unchanged",
          is_same(cond, &before, sizeof(before)), true);
}

static void test_init(void)
{
    static pthread_cond_t ready = PTHREAD_COND_INITIALIZER;
    const struct timespec over = { .tv_sec = 1, .tv_nsec = 0 };
    const struct timespec limit = in(MILLISECOND);
    pthread_cond_t cond;

    lock(PLAIN);
    (void) memset(&cond, FILL, sizeof(cond));
    check_no_condition("an object that isn't initialized", &cond);
    check("SRQ_LIBC_PTHREAD_048: pthread_cond_init()",
          pthread_cond_init(&cond, NULL), 0);
    check("SRQ_LIBC_PTHREAD_053: pthread_cond_signal(), no thread waits",
          pthread_cond_signal(&cond), 0);
    check("SRQ_LIBC_PTHREAD_054: pthread_cond_broadcast(), no thread waits",
          pthread_cond_broadcast(&cond), 0);
    check("SRQ_LIBC_PTHREAD_053: a wait doesn't get a signal from before",
          pthread_cond_timedwait(&cond, &mutexes[PLAIN], &limit), ETIMEDOUT);
    check("SRQ_LIBC_PTHREAD_048: pthread_cond_init() again",
          pthread_cond_init(&cond, NULL), 0);
    check("SRQ_LIBC_PTHREAD_056: pthread_cond_destroy()",
          pthread_cond_destroy(&cond), 0);
    check_no_condition("an object that is destroyed", &cond);

    check("SRQ_LIBC_PTHREAD_049: PTHREAD_COND_INITIALIZER",
          pthread_cond_signal(&ready), 0);
    // Only a test may look into a condition variable.
    check("  its clock is CLOCK_REALTIME", ready.__clock, CLOCK_REALTIME);
    check("SRQ_LIBC_PTHREAD_052: a time that is over",
          pthread_cond_timedwait(&ready, &mutexes[PLAIN], &over), ETIMEDOUT);
    check("SRQ_LIBC_PTHREAD_048: for the mutex 0",
          pthread_cond_init(&conditions[PLAIN], NULL), 0);
    check("  its clock is CLOCK_REALTIME", conditions[PLAIN].__clock,
          CLOCK_REALTIME);
    unlock(PLAIN);
}

static void test_errors(void)
{
    struct timespec limit = in(SECOND);
    worker_t *a = worker_of('A');
    pthread_mutex_t mutex;

    errno = 0;
    (void) memset(&mutex, FILL, sizeof(mutex));
    check("SRQ_LIBC_PTHREAD_050: pthread_cond_wait(), not a mutex",
          pthread_cond_wait(&conditions[PLAIN], &mutex), EINVAL);
    check("SRQ_LIBC_PTHREAD_050: pthread_cond_wait(), nobody owns the mutex",
          pthread_cond_wait(&conditions[PLAIN], &mutexes[PLAIN]), EPERM);
    check("SRQ_LIBC_PTHREAD_052: pthread_cond_timedwait(), nobody owns it",
          pthread_cond_timedwait(&conditions[PLAIN], &mutexes[PLAIN], &limit),
          EPERM);
    lock(PLAIN);
    a->limit = limit;
    start('A', SCHED_FIFO, HIGH, "0ah");
    check_log("SRQ_LIBC_PTHREAD_050: another thread owns the mutex",
              "Aa:EPERM Ah:EPERM");
    limit.tv_nsec = -1;
    check("SRQ_LIBC_PTHREAD_052: -1 nanoseconds",
          pthread_cond_timedwait(&conditions[PLAIN], &mutexes[PLAIN], &limit),
          EINVAL);
    limit.tv_nsec = NANOSECONDS;
    check("SRQ_LIBC_PTHREAD_052: 1000000000 nanoseconds",
          pthread_cond_timedwait(&conditions[PLAIN], &mutexes[PLAIN], &limit),
          EINVAL);
    limit.tv_sec = 1;
    limit.tv_nsec = NANOSECONDS - 1;
    check("SRQ_LIBC_PTHREAD_052: 999999999 nanoseconds",
          pthread_cond_timedwait(&conditions[PLAIN], &mutexes[PLAIN], &limit),
          ETIMEDOUT);
    check("SRQ_LIBC_PTHREAD_050: after all that, main() still owns the mutex",
          pthread_mutex_lock(&mutexes[PLAIN]), EDEADLK);
    unlock(PLAIN);
    check("SRQ_LIBC_PTHREAD_018: errno is as before", errno, 0);
}

// With the preemption locked, a thread can't wait.
static void test_no_wait(void)
{
    LOCK_LEVEL_TYPE level = 0;
    RETURN_CODE_TYPE ret;

    lock(PLAIN);
    LOCK_PREEMPTION(&level, &ret);
    check("HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_05: no wait is possible",
          pthread_cond_wait(&conditions[PLAIN], &mutexes[PLAIN]), EDEADLK);
    UNLOCK_PREEMPTION(&level, &ret);
    check("  main() still owns the mutex", pthread_mutex_lock(&mutexes[PLAIN]),
          EDEADLK);
    // Then another thread gets the mutex, as with each unlock.
    start('A', SCHED_FIFO, LOW, "0lu");
    settle();
    LOCK_PREEMPTION(&level, &ret);
    check("HLRQ_LIBC_PTHREAD_COND_WAIT_AT_07: A waits for the mutex",
          pthread_cond_wait(&conditions[PLAIN], &mutexes[PLAIN]), EDEADLK);
    UNLOCK_PREEMPTION(&level, &ret);
    check("  main() doesn't own it", pthread_mutex_unlock(&mutexes[PLAIN]),
          EPERM);
    settle();
    check_log("  A gets it", "Al Au");
    check("  nobody waits at the condition variable",
          (int64_t) conditions[PLAIN].__waiting, 0);
}

static void test_order(void)
{
    start('D', SCHED_FIFO, LOW, "0lau");
    settle();
    start('C', SCHED_FIFO, MIDDLE, "0lau");
    settle();
    start('B', SCHED_FIFO, MIDDLE, "0lau");
    settle();
    start('A', SCHED_FIFO, LOW, "0lau");
    settle();
    check_log("SRQ_LIBC_PTHREAD_050: each one unlocks the mutex and waits",
              "Dl Cl Bl Al");
    check("SRQ_LIBC_PTHREAD_048: pthread_cond_init(), threads wait",
          pthread_cond_init(&conditions[PLAIN], NULL), EBUSY);
    check("SRQ_LIBC_PTHREAD_056: pthread_cond_destroy(), threads wait",
          pthread_cond_destroy(&conditions[PLAIN]), EBUSY);
    lock(PLAIN);
    signal_one(PLAIN);
    settle();
    check_log("SRQ_LIBC_PTHREAD_050: the thread needs the mutex, too", "");
    unlock(PLAIN);
    settle();
    check_log("SRQ_LIBC_PTHREAD_053: by priority, then by the time",
              "Ca Cu");
    signal_one(PLAIN);
    settle();
    check_log("SRQ_LIBC_PTHREAD_053: also without the mutex", "Ba Bu");
    // The priority counts that a thread has now.
    check("  the priority of A, which waits, is raised",
          pthread_setschedprio(worker_of('A')->id, MIDDLE), 0);
    signal_one(PLAIN);
    settle();
    check_log("SRQ_LIBC_PTHREAD_053: A is before D now", "Aa Au");
    signal_one(PLAIN);
    settle();
    check_log("  the last one", "Da Du");
    signal_one(PLAIN);
    settle();
    check_log("SRQ_LIBC_PTHREAD_053: no thread waits", "");
}

static void test_broadcast(void)
{
    start('A', SCHED_FIFO, LOW, "0lau");
    settle();
    start('B', SCHED_FIFO, LOWER, "0lau");
    settle();
    start('C', SCHED_FIFO, MIDDLE, "0lau");
    settle();
    start('D', SCHED_FIFO, HIGH, "0lau");
    // This one waits at another condition variable.
    start('E', SCHED_FIFO, HIGH, "1lau");
    check_log("  all wait", "Al Bl Cl Dl El");
    lock(PLAIN);
    check("SRQ_LIBC_PTHREAD_054: pthread_cond_broadcast()",
          pthread_cond_broadcast(&conditions[PLAIN]), 0);
    // The woken threads don't need the condition variable any more.
    check("SRQ_LIBC_PTHREAD_056: pthread_cond_destroy() directly after that",
          pthread_cond_destroy(&conditions[PLAIN]), 0);
    (void) memset(&conditions[PLAIN], FILL, sizeof(conditions[PLAIN]));
    check_log("  all need the mutex", "");
    unlock(PLAIN);
    check_log("  the one with a higher priority than main()", "Da Du");
    settle();
    check_log("SRQ_LIBC_PTHREAD_054: and all others", "Ca Cu Aa Au Ba Bu");
    check("  pthread_cond_broadcast()",
          pthread_cond_broadcast(&conditions[PLAIN_2]), 0);
    check_log("  the last one", "Ea Eu");
    check("  pthread_cond_init()", pthread_cond_init(&conditions[PLAIN], NULL),
          0);
}

/*
	B waits for the mutex of A, and wakes A as soon as it has it. So A has
	to be one of the waiting threads before B gets the mutex.
*/
static void test_no_gap(void)
{
    start('A', SCHED_FIFO, HIGH, "0lsau");
    start('B', SCHED_FIFO, LOW, "0lgu");
    settle();
    check_log("  A owns the mutex", "Al");
    go_on('A');
    settle();
    check_log("SRQ_LIBC_PTHREAD_051: B finds A waiting",
              "Bl Bg Aa Au Bu");
    start('A', SCHED_FIFO, LOWER, "0lsau");
    settle();
    start('B', SCHED_FIFO, HIGH, "0lbu");
    go_on('A');
    settle();
    check_log("SRQ_LIBC_PTHREAD_051: also with a higher priority",
              "Al Bl Bb Bu Aa Au");
}

/*
	Checks that A waits until its time, and not much longer, and that it
	owns the mutex after that.

	number    that of the condition variable
	delay     the time, from now on
*/
static void check_limit(int32_t number, int64_t delay)
{
    worker_t *a = worker_of('A');
    const int64_t begin = now();
    int64_t waited;

    if (number == MONOTONIC) {
        a->limit = in_monotonic(delay);
        start('A', SCHED_FIFO, HIGH, "1lhu");
    } else {
        a->limit = in(delay);
        start('A', SCHED_FIFO, HIGH, "0lhu");
    }
    settle();
    settle();
    waited = a->done_at - begin;
    check_log("SRQ_LIBC_PTHREAD_052: the time comes", "Al Ah:ETIMEDOUT Au");
    (void) printf("     it has waited %lld us for %lld us\n",
                  (long long) waited / 1000, (long long) delay / 1000);
    check("  neither too short nor too long", (waited >= delay) &&
          (waited < (delay + GAP + (2 * MILLISECOND))), true);
}

static void test_limits(void)
{
    const struct timespec before_1970 = { .tv_sec = -1, .tv_nsec = 0 };
    const struct timespec far_away = {
        .tv_sec = INT64_MAX,
        .tv_nsec = NANOSECONDS - 1
    };
    worker_t *a = worker_of('A');

    for (int32_t i = 1; i <= LIMITS; i++) {
        check_limit(PLAIN, i * LIMIT_STEP);
        check_limit(MONOTONIC, i * LIMIT_STEP);
    }
    a->limit = before_1970;
    start('A', SCHED_FIFO, HIGH, "0lhu");
    check_log("SRQ_LIBC_PTHREAD_052: a time before 1970",
              "Al Ah:ETIMEDOUT Au");

    // The time isn't the end if the mutex is locked then.
    a->limit = in(MAJOR_FRAME);
    start('A', SCHED_FIFO, HIGH, "0lhu");
    lock(PLAIN);
    settle();
    settle();
    check_log("SRQ_LIBC_PTHREAD_052: A has to lock the mutex after it", "Al");
    unlock(PLAIN);
    check_log("  now it can", "Ah:ETIMEDOUT Au");

    a->limit = in(SECOND);
    start('A', SCHED_FIFO, HIGH, "0lhu");
    signal_one(PLAIN);
    check_log("SRQ_LIBC_PTHREAD_052: A is woken before the time",
              "Al Ah Au");
    a->limit = far_away;
    start('A', SCHED_FIFO, HIGH, "0lhu");
    settle();
    signal_one(PLAIN);
    check_log("SRQ_LIBC_PTHREAD_052: a time that never comes", "Al Ah Au");
}

/*
	The time limit of A comes while main() runs: its wait has ended then,
	but it doesn't know it yet, since it can't run. So main() wakes B.
*/
static void test_passed_over(void)
{
    worker_t *a = worker_of('A');

    a->limit = in((2 * MAJOR_FRAME) + (P1_WINDOW / 2));
    start('A', SCHED_FIFO, MIDDLE, "0lhu");
    settle();
    start('B', SCHED_FIFO, LOW, "0lau");
    settle();
    run_until(&a->limit);
    check_log("  A hasn't run yet", "Al Bl");
    signal_one(PLAIN);
    settle();
    check_log("SRQ_LIBC_PTHREAD_053: a thread gets the signal that waits",
              "Ah:ETIMEDOUT Au Ba Bu");
}

// While a thread waits, it doesn't have the priority ceiling of its mutex.
static void test_ceiling(void)
{
    const worker_t *a = worker_of('A');
    int old_ceiling = UNCHANGED;

    start('A', SCHED_FIFO, LOW, "2lsasu");
    settle();
    check("  A owns a mutex with a priority ceiling", priority_of(a->id),
          LOW_CEILING);
    go_on('A');
    settle();
    check("SRQ_LIBC_PTHREAD_050: it waits with its own priority",
          priority_of(a->id), LOW);
    signal_one(CEILING_LOW);
    settle();
    check("SRQ_LIBC_PTHREAD_050: it owns the mutex again", priority_of(a->id),
          LOW_CEILING);
    check_log("  A", "Al Aa");
    go_on('A');
    settle();
    check("  it has unlocked the mutex", priority_of(a->id), LOW);
    check_log("  A", "Au");

    // Its priority is higher than the ceiling when it is woken.
    start('A', SCHED_FIFO, LOW, "2lau");
    settle();
    (void) pthread_setschedprio(a->id, LOW_CEILING + 1);
    signal_one(CEILING_LOW);
    check_log("HLRQ_LIBC_PTHREAD_COND_WAIT_AT_08: A can't lock the mutex",
              "Al Aa:EINVAL Au:EPERM");
    check("  nobody owns it", pthread_mutex_setprioceiling(
              &mutexes[CEILING_LOW], LOW_CEILING, &old_ceiling), 0);
    check("  its ceiling is the same", old_ceiling, LOW_CEILING);
}

void test_conditions(void)
{
    pthread_mutexattr_t attr;

    // The test of the ceilings has left another one.
    (void) pthread_mutexattr_init(&attr);
    (void) pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_PROTECT);
    (void) pthread_mutexattr_setprioceiling(&attr, LOW_CEILING);
    check("a mutex with a priority ceiling",
          pthread_mutex_init(&mutexes[CEILING_LOW], &attr), 0);
    test_attributes();
    test_init();
    test_errors();
    test_no_wait();
    test_order();
    test_broadcast();
    test_no_gap();
    test_limits();
    test_passed_over();
    test_ceiling();
}
