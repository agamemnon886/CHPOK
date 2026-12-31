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

// The checks of the mutexes: their attributes, who gets them, and errors.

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
#include "sync.h"

// What an output of a function has before the call.
#define UNCHANGED (-7)
// A protocol that doesn't exist.
#define WRONG_PROTOCOL 77
#define NANOSECONDS 1000000000L
/*
	The time limits of a thread: 7 ms, 14 ms, ... Some of them come while P1
	runs, others in between.
*/
#define LIMITS 10
#define LIMIT_STEP (7 * MILLISECOND)

static void check_attributes(const char *name, const pthread_mutexattr_t *attr,
                             int protocol, int ceiling)
{
    int found = UNCHANGED;

    check(name, pthread_mutexattr_getprotocol(attr, &found), 0);
    check("  the protocol", found, protocol);
    check("  pthread_mutexattr_getprioceiling()",
          pthread_mutexattr_getprioceiling(attr, &found), 0);
    check("  the priority ceiling", found, ceiling);
}

// All functions refuse an object that hasn't the attributes of a mutex.
static void check_no_attributes(const char *name, pthread_mutexattr_t *attr)
{
    const pthread_mutexattr_t before = *attr;
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    int found = UNCHANGED;

    (void) printf("     %s:\n", name);
    check("SRQ_LIBC_PTHREAD_029: pthread_mutexattr_destroy()",
          pthread_mutexattr_destroy(attr), EINVAL);
    check("SRQ_LIBC_PTHREAD_030: pthread_mutexattr_getprotocol()",
          pthread_mutexattr_getprotocol(attr, &found), EINVAL);
    check("SRQ_LIBC_PTHREAD_031: pthread_mutexattr_getprioceiling()",
          pthread_mutexattr_getprioceiling(attr, &found), EINVAL);
    check("  nothing is stored", found, UNCHANGED);
    check("SRQ_LIBC_PTHREAD_030: pthread_mutexattr_setprotocol()",
          pthread_mutexattr_setprotocol(attr, PTHREAD_PRIO_NONE), EINVAL);
    check("SRQ_LIBC_PTHREAD_031: pthread_mutexattr_setprioceiling()",
          pthread_mutexattr_setprioceiling(attr, LOW_CEILING), EINVAL);
    check("  the object is unchanged",
          is_same(attr, &before, sizeof(before)), true);
    check("SRQ_LIBC_PTHREAD_032: pthread_mutex_init()",
          pthread_mutex_init(&mutex, attr), EINVAL);
    check("  the mutex is as before", pthread_mutex_lock(&mutex), 0);
}

static void test_attributes(void)
{
    pthread_mutexattr_t attr;

    (void) memset(&attr, FILL, sizeof(attr));
    check_no_attributes("attributes that aren't initialized", &attr);
    check("SRQ_LIBC_PTHREAD_028: pthread_mutexattr_init()",
          pthread_mutexattr_init(&attr), 0);
    check_attributes("  pthread_mutexattr_getprotocol()", &attr,
                     PTHREAD_PRIO_NONE, MOST_PRIORITY);
    check("SRQ_LIBC_PTHREAD_030: PTHREAD_PRIO_PROTECT",
          pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_PROTECT), 0);
    check("SRQ_LIBC_PTHREAD_031: the least priority ceiling",
          pthread_mutexattr_setprioceiling(&attr, LEAST_PRIORITY), 0);
    check_attributes("  pthread_mutexattr_getprotocol()", &attr,
                     PTHREAD_PRIO_PROTECT, LEAST_PRIORITY);
    check("SRQ_LIBC_PTHREAD_030: PTHREAD_PRIO_INHERIT",
          pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT),
          ENOTSUP);
    check("SRQ_LIBC_PTHREAD_030: a wrong protocol",
          pthread_mutexattr_setprotocol(&attr, WRONG_PROTOCOL), ENOTSUP);
    check("SRQ_LIBC_PTHREAD_031: a priority ceiling of 0",
          pthread_mutexattr_setprioceiling(&attr, LEAST_PRIORITY - 1),
          EINVAL);
    check("SRQ_LIBC_PTHREAD_031: a priority ceiling of 239",
          pthread_mutexattr_setprioceiling(&attr, MOST_PRIORITY + 1), EINVAL);
    check_attributes("  nothing has changed", &attr, PTHREAD_PRIO_PROTECT,
                     LEAST_PRIORITY);
    check("SRQ_LIBC_PTHREAD_031: the highest priority ceiling",
          pthread_mutexattr_setprioceiling(&attr, MOST_PRIORITY), 0);
    check("SRQ_LIBC_PTHREAD_030: PTHREAD_PRIO_NONE",
          pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_NONE), 0);
    check_attributes("  pthread_mutexattr_getprotocol()", &attr,
                     PTHREAD_PRIO_NONE, MOST_PRIORITY);
    check("SRQ_LIBC_PTHREAD_029: pthread_mutexattr_destroy()",
          pthread_mutexattr_destroy(&attr), 0);
    check_no_attributes("attributes that are destroyed", &attr);
    check("SRQ_LIBC_PTHREAD_028: pthread_mutexattr_init() again",
          pthread_mutexattr_init(&attr), 0);
}

static void test_init(void)
{
    static pthread_mutex_t ready = PTHREAD_MUTEX_INITIALIZER;
    const struct timespec limit = in(SECOND);
    pthread_mutexattr_t attr;
    pthread_mutex_t mutex;

    (void) memset(&mutex, FILL, sizeof(mutex));
    check("SRQ_LIBC_PTHREAD_034: pthread_mutex_lock(), not a mutex",
          pthread_mutex_lock(&mutex), EINVAL);
    check("SRQ_LIBC_PTHREAD_035: pthread_mutex_trylock(), not a mutex",
          pthread_mutex_trylock(&mutex), EINVAL);
    check("SRQ_LIBC_PTHREAD_036: pthread_mutex_timedlock(), not a mutex",
          pthread_mutex_timedlock(&mutex, &limit), EINVAL);
    check("SRQ_LIBC_PTHREAD_037: pthread_mutex_unlock(), not a mutex",
          pthread_mutex_unlock(&mutex), EINVAL);
    check("SRQ_LIBC_PTHREAD_032: pthread_mutex_init()",
          pthread_mutex_init(&mutex, NULL), 0);
    check("  pthread_mutex_lock()", pthread_mutex_lock(&mutex), 0);
    check("  the priority of main() is the same", priority_of(pthread_self()),
          MAIN_PRIORITY);
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutex), 0);

    check("SRQ_LIBC_PTHREAD_033: PTHREAD_MUTEX_INITIALIZER",
          pthread_mutex_trylock(&ready), 0);
    check("  the priority of main() is the same", priority_of(pthread_self()),
          MAIN_PRIORITY);
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&ready), 0);

    (void) pthread_mutexattr_init(&attr);
    check("SRQ_LIBC_PTHREAD_032: pthread_mutex_init() with attributes",
          pthread_mutex_init(&mutexes[PLAIN], &attr), 0);
    check("  another one", pthread_mutex_init(&mutexes[PLAIN_2], &attr), 0);
}

static void test_errors(void)
{
    struct timespec limit = in(SECOND);
    worker_t *a = worker_of('A');

    errno = 0;
    check("SRQ_LIBC_PTHREAD_034: pthread_mutex_lock()",
          pthread_mutex_lock(&mutexes[PLAIN]), 0);
    check("SRQ_LIBC_PTHREAD_038: pthread_mutex_lock() by the owner",
          pthread_mutex_lock(&mutexes[PLAIN]), EDEADLK);
    check("SRQ_LIBC_PTHREAD_038: pthread_mutex_timedlock() by the owner",
          pthread_mutex_timedlock(&mutexes[PLAIN], &limit), EDEADLK);
    check("SRQ_LIBC_PTHREAD_035: pthread_mutex_trylock() by the owner",
          pthread_mutex_trylock(&mutexes[PLAIN]), EBUSY);

    a->limit = limit;
    a->limit.tv_nsec = -1;
    start('A', SCHED_FIFO, HIGH, "0tum");
    check_log("SRQ_LIBC_PTHREAD_038: another thread, and -1 nanoseconds",
              "At:EBUSY Au:EPERM Am:EINVAL");
    a->limit.tv_nsec = NANOSECONDS;
    start('A', SCHED_FIFO, HIGH, "0m");
    check_log("SRQ_LIBC_PTHREAD_036: 1000000000 nanoseconds", "Am:EINVAL");
    check("SRQ_LIBC_PTHREAD_037: pthread_mutex_unlock()",
          pthread_mutex_unlock(&mutexes[PLAIN]), 0);
    check("SRQ_LIBC_PTHREAD_038: pthread_mutex_unlock(), nobody owns it",
          pthread_mutex_unlock(&mutexes[PLAIN]), EPERM);

    // The time doesn't matter if the thread needn't wait.
    check("SRQ_LIBC_PTHREAD_036: a wrong time, but nobody owns the mutex",
          pthread_mutex_timedlock(&mutexes[PLAIN], &a->limit), 0);
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    limit.tv_sec = 1;
    check("SRQ_LIBC_PTHREAD_036: a time that is over, nobody owns it",
          pthread_mutex_timedlock(&mutexes[PLAIN], &limit), 0);
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    check("SRQ_LIBC_PTHREAD_018: errno is as before", errno, 0);
}

static void test_order(void)
{
    check("main() owns the mutex", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    start('D', SCHED_FIFO, LOW, "0lu");
    start('C', SCHED_FIFO, MIDDLE, "0lu");
    start('B', SCHED_FIFO, MIDDLE, "0lu");
    start('A', SCHED_FIFO, LOW, "0lu");
    settle();
    check_log("SRQ_LIBC_PTHREAD_034: the others wait", "");
    check("SRQ_LIBC_PTHREAD_032: pthread_mutex_init(), threads wait",
          pthread_mutex_init(&mutexes[PLAIN], NULL), EBUSY);
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    check_log("  main() has a higher priority: it goes on", "");
    settle();
    check_log("SRQ_LIBC_PTHREAD_037: by priority, then by the time",
              "Cl Cu Bl Bu Dl Du Al Au");

    // The priority counts that a thread has now.
    check("main() owns the mutex", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    start('A', SCHED_FIFO, LOW, "0lu");
    start('B', SCHED_FIFO, LOWER, "0lu");
    settle();
    check("the priority of B, which waits, is raised",
          pthread_setschedprio(worker_of('B')->id, MIDDLE), 0);
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    settle();
    check_log("SRQ_LIBC_PTHREAD_037: B is before A now", "Bl Bu Al Au");

    // Each mutex has its own waiting threads.
    check("main() owns a mutex", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    check("  and another one", pthread_mutex_lock(&mutexes[PLAIN_2]), 0);
    start('A', SCHED_FIFO, MIDDLE, "0lu");
    start('B', SCHED_FIFO, LOW, "1lu");
    settle();
    check("  it unlocks the second one",
          pthread_mutex_unlock(&mutexes[PLAIN_2]), 0);
    settle();
    check_log("SRQ_LIBC_PTHREAD_037: only B has waited for this one",
              "Bl Bu");
    check("  it unlocks the first one", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    settle();
    check_log("  now A gets it", "Al Au");
}

// The thread that waits owns the mutex as soon as main() has unlocked it.
static void test_hand_over(void)
{
    check("main() owns the mutex", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    start('A', SCHED_FIFO, LOW, "0lnu");
    settle();
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    check("SRQ_LIBC_PTHREAD_037: A owns it, although it hasn't run",
          pthread_mutex_trylock(&mutexes[PLAIN]), EBUSY);
    check("  main() has to wait", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    check_log("  A has unlocked it, and main() runs before it", "Al An");
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    settle();
    check_log("  A goes on", "Au");
}

static void test_limits(void)
{
    const struct timespec before_1970 = { .tv_sec = -1, .tv_nsec = 0 };
    const struct timespec far_away = {
        .tv_sec = INT64_MAX,
        .tv_nsec = NANOSECONDS - 1
    };
    worker_t *a = worker_of('A');
    int32_t wrong = 0;
    int64_t begin;

    check("main() owns the mutex", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    a->limit = in(-MILLISECOND);
    begin = now();
    start('A', SCHED_FIFO, HIGH, "0m");
    check_log("SRQ_LIBC_PTHREAD_036: the time is over", "Am:ETIMEDOUT");
    check("  the thread hasn't waited",
          (a->done_at - begin) < MILLISECOND, true);
    a->limit = before_1970;
    start('A', SCHED_FIFO, HIGH, "0m");
    check_log("SRQ_LIBC_PTHREAD_036: a time before 1970", "Am:ETIMEDOUT");

    for (int32_t i = 1; i <= LIMITS; i++) {
        int64_t late;

        a->limit = in(i * LIMIT_STEP);
        start('A', SCHED_FIFO, HIGH, "0m");
        settle();
        settle();
        late = a->done_at - (((int64_t) a->limit.tv_sec * SECOND) +
                             a->limit.tv_nsec);
        (void) printf("     %lld us too late\n", (long long) late / 1000);
        if ((late < 0) || (late > (GAP + MILLISECOND))) {
            wrong++;
        }
        check_log("SRQ_LIBC_PTHREAD_036: the time comes", "Am:ETIMEDOUT");
    }
    check("SRQ_LIBC_PTHREAD_036: each wait has ended at its time", wrong, 0);
    check("SRQ_LIBC_PTHREAD_032: pthread_mutex_init(), nobody waits now",
          pthread_mutex_init(&mutexes[PLAIN], NULL), 0);

    check("main() owns the mutex", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    a->limit = in(SECOND);
    start('A', SCHED_FIFO, HIGH, "0mu");
    settle();
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    check_log("SRQ_LIBC_PTHREAD_036: A gets it before the time", "Am Au");

    check("main() owns the mutex", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    a->limit = far_away;
    start('A', SCHED_FIFO, HIGH, "0mu");
    settle();
    check_log("SRQ_LIBC_PTHREAD_036: a time that never comes", "");
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    check_log("  A gets it", "Am Au");
}

/*
	The time limit of A comes while main() runs: its wait has ended then,
	but it doesn't know it yet, since it can't run.
*/
static void test_passed_over(void)
{
    worker_t *a = worker_of('A');

    check("main() owns the mutex", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    a->limit = in(MAJOR_FRAME + (P1_WINDOW / 2));
    start('A', SCHED_FIFO, MIDDLE, "0m");
    start('B', SCHED_FIFO, LOW, "0lu");
    settle();
    run_until(&a->limit);
    check_log("  A hasn't run yet", "");
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    check("SRQ_LIBC_PTHREAD_036: B owns the mutex",
          pthread_mutex_trylock(&mutexes[PLAIN]), EBUSY);
    settle();
    check_log("  A has gone away without it", "Am:ETIMEDOUT Bl Bu");

    check("main() owns the mutex", pthread_mutex_lock(&mutexes[PLAIN]), 0);
    a->limit = in(MAJOR_FRAME + (P1_WINDOW / 2));
    start('A', SCHED_FIFO, MIDDLE, "0m");
    settle();
    run_until(&a->limit);
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    check("SRQ_LIBC_PTHREAD_036: nobody owns the mutex",
          pthread_mutex_trylock(&mutexes[PLAIN]), 0);
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[PLAIN]),
          0);
    settle();
    check_log("  A has gone away without it", "Am:ETIMEDOUT");
}

void test_mutexes(void)
{
    test_attributes();
    test_init();
    test_errors();
    test_order();
    test_hand_over();
    test_limits();
    test_passed_over();
}
