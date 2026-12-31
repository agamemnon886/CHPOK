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
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: sem_clockwait(),
 * sem_destroy() and sem_unlink().
 */

// The checks of the semaphores: without a name, and those of config.xml.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): the time limits are those
	of <time.h>.
*/

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "sync.h"

// What an output of a function has before the call.
#define UNCHANGED (-7)
// The third argument of sem_open(), which has no effect.
#define MODE 0U
#define NANOSECONDS 1000000000L

// The names, as in config.xml, and one that isn't there.
#define READY "/ready"
#define DONE "/done"
#define UNKNOWN "/unknown"

// Checks that a function has failed with an error.
static void check_error(const char *name, int result, int error)
{
    check(name, result, -1);
    check("  errno", errno, error);
    errno = 0;
}

static void check_value(const char *name, sem_t *sem, int want)
{
    int found = UNCHANGED;

    check(name, sem_getvalue(sem, &found), 0);
    check("  the value", found, want);
}

// All functions refuse an object that isn't a semaphore.
static void check_no_semaphore(const char *name, sem_t *sem)
{
    const struct timespec limit = in(SECOND);
    const sem_t before = *sem;
    int found = UNCHANGED;

    (void) printf("     %s:\n", name);
    errno = 0;
    check_error("SRQ_LIBC_SEM_010: sem_wait()", sem_wait(sem), EINVAL);
    check_error("SRQ_LIBC_SEM_011: sem_trywait()", sem_trywait(sem), EINVAL);
    check_error("SRQ_LIBC_SEM_012: sem_timedwait()",
                sem_timedwait(sem, &limit), EINVAL);
    check_error("SRQ_LIBC_SEM_017: sem_clockwait()",
                sem_clockwait(sem, CLOCK_REALTIME, &limit), EINVAL);
    check_error("SRQ_LIBC_SEM_015: sem_destroy()", sem_destroy(sem), EINVAL);
    check_error("SRQ_LIBC_SEM_013: sem_post()", sem_post(sem), EINVAL);
    check_error("SRQ_LIBC_SEM_014: sem_getvalue()",
                sem_getvalue(sem, &found), EINVAL);
    check("  nothing is stored", found, UNCHANGED);
    check_error("SRQ_LIBC_SEM_008: sem_close()", sem_close(sem), EINVAL);
    check("  the object is unchanged",
          is_same(sem, &before, sizeof(before)), true);
}

static void test_values(void)
{
    const struct timespec over = { .tv_sec = 1, .tv_nsec = NANOSECONDS };
    sem_t sem;

    (void) memset(&sem, FILL, sizeof(sem));
    check_no_semaphore("an object that isn't initialized", &sem);
    check_error("SRQ_LIBC_SEM_003: a value that is too large",
                sem_init(&sem, 0, (unsigned int) SEM_VALUE_MAX + 1U), EINVAL);
    check_error("SRQ_LIBC_SEM_003: shared between processes",
                sem_init(&sem, 1, 1U), ENOTSUP);
    check_no_semaphore("an object after sem_init() has failed", &sem);

    check("SRQ_LIBC_SEM_003: sem_init()", sem_init(&sem, 0, 3U), 0);
    check_value("SRQ_LIBC_SEM_014: sem_getvalue()", &sem, 3);
    check("SRQ_LIBC_SEM_010: sem_wait()", sem_wait(&sem), 0);
    check("SRQ_LIBC_SEM_011: sem_trywait()", sem_trywait(&sem), 0);
    // The time doesn't matter if the thread needn't wait.
    check("SRQ_LIBC_SEM_012: sem_timedwait(), a wrong time",
          sem_timedwait(&sem, &over), 0);
    check_value("  sem_getvalue()", &sem, 0);
    check_error("SRQ_LIBC_SEM_011: sem_trywait(), the value is 0",
                sem_trywait(&sem), EAGAIN);
    check_error("SRQ_LIBC_SEM_012: sem_timedwait(), a wrong time",
                sem_timedwait(&sem, &over), EINVAL);
    check("SRQ_LIBC_SEM_013: sem_post()", sem_post(&sem), 0);
    check_value("  sem_getvalue()", &sem, 1);
    check_error("SRQ_LIBC_SEM_008: sem_close() without a name",
                sem_close(&sem), EINVAL);
    check_value("  the semaphore is as before", &sem, 1);

    check("SRQ_LIBC_LIMITS_006: the largest value",
          sem_init(&sem, 0, (unsigned int) SEM_VALUE_MAX - 1U), 0);
    check("  sem_post()", sem_post(&sem), 0);
    check_error("SRQ_LIBC_SEM_013: the value is the largest one",
                sem_post(&sem), EOVERFLOW);
    check_value("  sem_getvalue()", &sem, INT_MAX);
    check("SRQ_LIBC_ERRNO_003: no error, errno is as before", errno, 0);

    check("SRQ_LIBC_SEM_015: sem_destroy()", sem_destroy(&sem), 0);
    check_no_semaphore("an object after sem_destroy()", &sem);
    check("SRQ_LIBC_SEM_003: sem_init() again", sem_init(&sem, 0, 1U), 0);
    check_value("  sem_getvalue()", &sem, 1);
    check("SRQ_LIBC_SEM_003: without sem_destroy()", sem_init(&sem, 0, 2U), 0);
    check_value("  sem_getvalue()", &sem, 2);
}

// Returns a time of CLOCK_MONOTONIC in some nanoseconds.
static struct timespec in_monotonic(int64_t delay)
{
    struct timespec limit = { .tv_sec = 0, .tv_nsec = 0 };
    int64_t value;

    (void) clock_gettime(CLOCK_MONOTONIC, &limit);
    value = ((int64_t) limit.tv_sec * SECOND) + limit.tv_nsec + delay;
    limit.tv_sec = value / SECOND;
    limit.tv_nsec = (long) (value % SECOND);

    return limit;
}

/*
	Checks that sem_clockwait() waits until the time in half a window, and
	not much longer.
*/
static void check_clock(const char *name, sem_t *sem, clockid_t clock_id,
                        const struct timespec *limit)
{
    const int64_t before = now();
    int64_t waited;

    check_error(name, sem_clockwait(sem, clock_id, limit), ETIMEDOUT);
    waited = now() - before;
    (void) printf("     it has waited %lld us\n",
                  (long long) (waited / (MILLISECOND / 1000)));
    check("  not too short", waited >= ((P1_WINDOW / 2) - MILLISECOND), true);
    check("  not too long", waited < (P1_WINDOW + GAP), true);
}

static void test_clocks(void)
{
    const struct timespec over = { .tv_sec = 1, .tv_nsec = NANOSECONDS };
    const struct timespec negative = { .tv_sec = 1, .tv_nsec = -1 };
    struct timespec limit;
    worker_t *a = worker_of('A');
    clockid_t cpu_clock = CLOCK_PROCESS_CPUTIME_ID;
    sem_t sem;

    // Neither the clock nor the time matters if the thread needn't wait.
    check("SRQ_LIBC_SEM_003: sem_init()", sem_init(&sem, 0, 3U), 0);
    limit = in_monotonic(SECOND);
    check("SRQ_LIBC_SEM_017: sem_clockwait()",
          sem_clockwait(&sem, CLOCK_MONOTONIC, &limit), 0);
    check("SRQ_LIBC_SEM_017: a clock without time limits",
          sem_clockwait(&sem, cpu_clock, &limit), 0);
    check("SRQ_LIBC_SEM_017: a wrong time",
          sem_clockwait(&sem, CLOCK_MONOTONIC, &over), 0);
    check_value("  sem_getvalue()", &sem, 0);
    check_error("SRQ_LIBC_SEM_017: a clock without time limits, it would wait",
                sem_clockwait(&sem, cpu_clock, &limit), EINVAL);
    (void) pthread_getcpuclockid(pthread_self(), &cpu_clock);
    check_error("SRQ_LIBC_SEM_017: the clock of a thread",
                sem_clockwait(&sem, cpu_clock, &limit), EINVAL);
    check_error("SRQ_LIBC_SEM_017: a wrong time, it would wait",
                sem_clockwait(&sem, CLOCK_MONOTONIC, &over), EINVAL);
    check_error("SRQ_LIBC_SEM_017: a negative one, it would wait",
                sem_clockwait(&sem, CLOCK_REALTIME, &negative), EINVAL);

    // The time limits. The two clocks begin at different times.
    limit = in_monotonic(-MILLISECOND);
    check_error("SRQ_LIBC_SEM_017: the time is over",
                sem_clockwait(&sem, CLOCK_MONOTONIC, &limit), ETIMEDOUT);
    settle();
    limit = in_monotonic(P1_WINDOW / 2);
    check_clock("SRQ_LIBC_SEM_017: a time of CLOCK_MONOTONIC", &sem,
                CLOCK_MONOTONIC, &limit);
    settle();
    limit = in(P1_WINDOW / 2);
    check_clock("SRQ_LIBC_SEM_017: a time of CLOCK_REALTIME", &sem,
                CLOCK_REALTIME, &limit);
    check_value("  the semaphore is as before", &sem, 0);

    // A thread gets the semaphore before the time, or not.
    a->limit = in_monotonic(SECOND);
    start('A', SCHED_FIFO, HIGH, "0y");
    check_error("SRQ_LIBC_SEM_015: sem_destroy(), A waits",
                sem_destroy(&semaphores[0]), EBUSY);
    check_log("  A still waits", "");
    check("  sem_post()", sem_post(&semaphores[0]), 0);
    check_log("SRQ_LIBC_SEM_017: A gets it before the time", "Ay");
    a->limit = in_monotonic(P1_WINDOW / 2);
    start('A', SCHED_FIFO, HIGH, "0y");
    settle();
    check_log("SRQ_LIBC_SEM_017: the time comes", "Ay:ETIMEDOUT");
    check("SRQ_LIBC_SEM_015: sem_destroy(), nobody waits any more",
          sem_destroy(&semaphores[0]), 0);
}

static void test_waiting(void)
{
    worker_t *a = worker_of('A');

    check("SRQ_LIBC_SEM_003: sem_init() with 0",
          sem_init(&semaphores[0], 0, 0U), 0);
    check("  another one", sem_init(&semaphores[1], 0, 0U), 0);
    start('D', SCHED_FIFO, LOW, "0w");
    start('C', SCHED_FIFO, MIDDLE, "0w");
    start('B', SCHED_FIFO, MIDDLE, "0w");
    start('A', SCHED_FIFO, LOW, "0w");
    settle();
    check_log("SRQ_LIBC_SEM_010: they wait", "");
    check_error("SRQ_LIBC_SEM_003: sem_init(), threads wait",
                sem_init(&semaphores[0], 0, 0U), EBUSY);
    check_value("SRQ_LIBC_SEM_014: the value is 0", &semaphores[0], 0);
    check("  sem_post()", sem_post(&semaphores[0]), 0);
    check_value("SRQ_LIBC_SEM_013: C has the semaphore already",
                &semaphores[0], 0);
    check_error("  main() can't lock it in between",
                sem_trywait(&semaphores[0]), EAGAIN);
    settle();
    check_log("SRQ_LIBC_SEM_013: the highest priority first", "Cw");
    for (int32_t i = 0; i < 3; i++) {
        check("  sem_post()", sem_post(&semaphores[0]), 0);
    }
    check("  sem_post() for the other one", sem_post(&semaphores[1]), 0);
    settle();
    check_log("  and of several the one that waits the longest", "Bw Dw Aw");
    check_value("  nobody waits for the other one", &semaphores[1], 1);
    check("  sem_post()", sem_post(&semaphores[0]), 0);
    check_value("SRQ_LIBC_SEM_013: nobody waits any more", &semaphores[0], 1);

    // The time limits; those of the mutexes are the same (mutex.c).
    check("  sem_wait()", sem_wait(&semaphores[0]), 0);
    a->limit = in(-MILLISECOND);
    start('A', SCHED_FIFO, HIGH, "0x");
    check_log("SRQ_LIBC_SEM_012: the time is over", "Ax:ETIMEDOUT");
    a->limit = in(P1_WINDOW / 2);
    start('A', SCHED_FIFO, HIGH, "0x");
    check_log("  A waits", "");
    settle();
    check_log("SRQ_LIBC_SEM_012: the time comes", "Ax:ETIMEDOUT");
    a->limit = in(SECOND);
    start('A', SCHED_FIFO, HIGH, "0xv");
    settle();
    check("  sem_post()", sem_post(&semaphores[0]), 0);
    check_log("SRQ_LIBC_SEM_012: A gets it before the time", "Ax Av:EAGAIN");

    // A thread that isn't the one that has locked it may unlock it.
    start('A', SCHED_FIFO, LOW, "0p");
    check("SRQ_LIBC_SEM_010: main() waits for A", sem_wait(&semaphores[0]),
          0);
    check_log("  main() runs before A goes on", "");
    settle();
    check_log("  A goes on", "Ap");
}

static void check_no_open(const char *name, const sem_t *found, int error)
{
    check(name, found == SEM_FAILED, true);
    check("  errno", errno, error);
    errno = 0;
}

static void test_names(void)
{
    sem_t *ready;
    const sem_t *again;
    sem_t *done;

    errno = 0;
    check_no_open("SRQ_LIBC_SEM_004: it doesn't exist yet",
                  sem_open(READY, 0), ENOENT);
    check_no_open("SRQ_LIBC_SEM_004: O_EXCL alone has no effect",
                  sem_open(READY, O_EXCL), ENOENT);
    check_no_open("SRQ_LIBC_SEM_004: a value that is too large",
                  sem_open(READY, O_CREAT, MODE,
                           (unsigned int) SEM_VALUE_MAX + 1U), EINVAL);
    check_no_open("SRQ_LIBC_SEM_005: a name that isn't in config.xml",
                  sem_open(UNKNOWN, O_CREAT, MODE, 1U), EACCES);
    check_no_open("  without O_CREAT", sem_open(UNKNOWN, 0), ENOENT);
    check_no_open("SRQ_LIBC_SEM_005: a name without the slash",
                  sem_open(&READY[1], O_CREAT, MODE, 1U), EACCES);
    check_no_open("SRQ_LIBC_SEM_005: a name in capital letters",
                  sem_open("/READY", O_CREAT, MODE, 1U), EACCES);

    ready = sem_open(READY, O_CREAT | O_EXCL, MODE, 2U);
    check("SRQ_LIBC_SEM_004: sem_open() creates it", ready != SEM_FAILED,
          true);
    check_value("  sem_getvalue()", ready, 2);
    check_no_open("SRQ_LIBC_SEM_004: it exists",
                  sem_open(READY, O_CREAT | O_EXCL, MODE, 1U), EEXIST);
    again = sem_open(READY, O_CREAT, MODE, 1U);
    check("SRQ_LIBC_SEM_007: the same address again", again == ready, true);
    check_value("SRQ_LIBC_SEM_004: it keeps its value", ready, 2);
    check("SRQ_LIBC_SEM_007: without O_CREAT", sem_open(READY, 0) == ready,
          true);
    check("SRQ_LIBC_SEM_007: O_EXCL alone has no effect",
          sem_open(READY, O_EXCL) == ready, true);
    check_no_open("SRQ_LIBC_SEM_004: it exists, but the value is too large",
                  sem_open(READY, O_CREAT, MODE,
                           (unsigned int) SEM_VALUE_MAX + 1U), EINVAL);
    done = sem_open(DONE, O_CREAT, MODE, 0U);
    check("SRQ_LIBC_SEM_004: another one", (done != SEM_FAILED) &&
          (done != ready), true);
    check_value("  sem_getvalue()", done, 0);

    // Four uses of the first one.
    check("SRQ_LIBC_SEM_010: sem_wait()", sem_wait(ready), 0);
    for (int32_t i = 0; i < 3; i++) {
        check("SRQ_LIBC_SEM_008: sem_close()", sem_close(ready), 0);
        check_value("  it is still open", ready, 1);
    }
    check("SRQ_LIBC_SEM_008: the last sem_close()", sem_close(ready), 0);
    check_no_semaphore("a semaphore that is closed", ready);
    check_value("  the other one is open", done, 0);
    check_no_open("SRQ_LIBC_SEM_009: it exists all the same",
                  sem_open(READY, O_CREAT | O_EXCL, MODE, 5U), EEXIST);
    check("SRQ_LIBC_SEM_004: sem_open() without O_CREAT",
          sem_open(READY, 0) == ready, true);
    check_value("SRQ_LIBC_SEM_009: it has kept its value", ready, 1);
    check("  sem_close()", sem_close(ready), 0);
    check("  of the other one", sem_close(done), 0);
}

// sem_unlink(). Both semaphores exist from test_names(), and are closed.
static void test_removed(void)
{
    sem_t *ready;
    const sem_t *again;

    check_error("SRQ_LIBC_SEM_016: a name that isn't in config.xml",
                sem_unlink(UNKNOWN), ENOENT);
    check("SRQ_LIBC_SEM_016: sem_unlink()", sem_unlink(READY), 0);
    check_error("SRQ_LIBC_SEM_016: it doesn't exist any more",
                sem_unlink(READY), ENOENT);
    check_no_open("  sem_open() doesn't find it", sem_open(READY, 0), ENOENT);
    check("  the other one still exists", sem_open(DONE, 0) != SEM_FAILED,
          true);
    ready = sem_open(READY, O_CREAT | O_EXCL, MODE, 3U);
    check("SRQ_LIBC_SEM_016: a new one with the name", ready != SEM_FAILED,
          true);
    check_value("  it has its own value", ready, 3);
    check_error("SRQ_LIBC_SEM_015: sem_destroy() of one with a name",
                sem_destroy(ready), EINVAL);
    check_value("  it is as before", ready, 3);

    // It is removed while it is open, twice.
    check("  another use", sem_open(READY, 0) == ready, true);
    check("SRQ_LIBC_SEM_018: sem_unlink(), it is open", sem_unlink(READY), 0);
    check_value("SRQ_LIBC_SEM_018: it keeps its value", ready, 3);
    check("  sem_wait()", sem_wait(ready), 0);
    check("  sem_post()", sem_post(ready), 0);
    check_no_open("SRQ_LIBC_SEM_016: sem_open() doesn't find it",
                  sem_open(READY, 0), ENOENT);
    check_no_open("SRQ_LIBC_SEM_018: no new one while it is open",
                  sem_open(READY, O_CREAT, MODE, 1U), ENOMEM);
    check("  sem_close()", sem_close(ready), 0);
    check_no_open("SRQ_LIBC_SEM_018: one use is still left",
                  sem_open(READY, O_CREAT | O_EXCL, MODE, 1U), ENOMEM);
    check_value("  it keeps its value", ready, 3);
    check("  the last sem_close()", sem_close(ready), 0);
    check_no_semaphore("a semaphore that is removed and closed", ready);
    check_no_open("SRQ_LIBC_SEM_016: it isn't there any more",
                  sem_open(READY, 0), ENOENT);
    again = sem_open(READY, O_CREAT, MODE, 1U);
    check("SRQ_LIBC_SEM_018: a new one now", again != SEM_FAILED, true);
    check_value("  it has its own value", ready, 1);
    check("  sem_close()", sem_close(ready), 0);
    check("SRQ_LIBC_SEM_009: it exists while nobody has it open",
          sem_unlink(READY), 0);
}

void test_semaphores(void)
{
    test_values();
    test_waiting();
    test_clocks();
    test_names();
    test_removed();
}
