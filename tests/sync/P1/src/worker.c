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
 * Modified by Kirill Brazhnikov, 2026-12-31: sem_clockwait() and
 * pthread_mutex_setprioceiling().
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: the functions of the condition
 * variables. in_monotonic(), which was in semaphore.c.
 */

// The threads of the test of mutexes, semaphores and condition variables, and
// its helpers.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): the time limits are those
	of <time.h>.
*/

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <arinc653/time.h>
#include <msection.h>
#include "sync.h"

// The number of the threads A to F.
#define WORKERS 6

pthread_mutex_t mutexes[MUTEXES];
sem_t semaphores[SEMAPHORES];
pthread_cond_t conditions[MUTEXES];
volatile bool run_stop;
int32_t fails;

static worker_t workers[WORKERS] = {
    { .letter = 'A' }, { .letter = 'B' }, { .letter = 'C' },
    { .letter = 'D' }, { .letter = 'E' }, { .letter = 'F' }
};
static const worker_t *volatile last_runner;

// Several threads write into the log.
static msection_t log_section = {
    .owner = JET_THREAD_ID_NONE,
    .msection_kernel_flags = 0U
};
static char log_text[LOG_BYTES];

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

/*
	MISRA C:2025 Rule 11.5 deviation: each object is an array of bytes, too.
*/
bool is_same(const void *a, const void *b, size_t size)
{
    const uint8_t *bytes_a = a;
    const uint8_t *bytes_b = b;
    bool result = true;

    for (size_t i = 0U; i < size; i++) {
        if (bytes_a[i] != bytes_b[i]) {
            result = false;
        }
    }

    return result;
}

void check_log(const char *name, const char *want)
{
    char got[LOG_BYTES];

    msection_enter(&log_section);
    (void) memcpy(got, log_text, sizeof(got));
    log_text[0] = '\0';
    msection_leave(&log_section);
    (void) printf("     the log: \"%s\", \"%s\" expected\n", got, want);
    check(name, strcmp(got, want), 0);
}

// Returns the name of an error for the log.
static const char *name_of(int error)
{
    const char *name = ":?";

    switch (error) {
    case 0:
        name = "";
        break;
    case EAGAIN:
        name = ":EAGAIN";
        break;
    case EBUSY:
        name = ":EBUSY";
        break;
    case EDEADLK:
        name = ":EDEADLK";
        break;
    case EINVAL:
        name = ":EINVAL";
        break;
    case EPERM:
        name = ":EPERM";
        break;
    case ETIMEDOUT:
        name = ":ETIMEDOUT";
        break;
    default:
        // No function of the test returns another one.
        break;
    }

    return name;
}

// Writes a step into the log.
static void note(const worker_t *me, char step, int error)
{
    const char *space = "";
    size_t length;

    msection_enter(&log_section);
    length = strlen(log_text);
    if (length > 0U) {
        space = " ";
    }
    (void) snprintf(&log_text[length], sizeof(log_text) - length, "%s%c%c%s",
                    space, me->letter, step, name_of(error));
    msection_leave(&log_section);
}

/*
	Runs until main() sets run_stop, and counts how often this thread has
	begun to run after another one.

	mutex    a mutex to lock and to unlock all the time, or NULL
*/
static void run(worker_t *me, pthread_mutex_t *mutex)
{
    while (!run_stop) {
        if (last_runner != me) {
            last_runner = me;
            if (me->turns == 0) {
                me->begun_at = now();
            }
            me->turns++;
        }
        if (mutex != NULL) {
            (void) pthread_mutex_lock(mutex);
            (void) pthread_mutex_unlock(mutex);
        }
    }
}

// Returns the error of a function of a semaphore: 0, or the number in errno.
static int error_of(int result)
{
    int error = 0;

    if (result != 0) {
        error = errno;
    }

    return error;
}

// Does a step with a semaphore, and writes it into the log.
static void use_semaphore(const worker_t *me, char step, sem_t *sem)
{
    int result;

    errno = 0;
    if (step == 'w') {
        result = sem_wait(sem);
    } else if (step == 'v') {
        result = sem_trywait(sem);
    } else if (step == 'x') {
        result = sem_timedwait(sem, &me->limit);
    } else if (step == 'y') {
        result = sem_clockwait(sem, CLOCK_MONOTONIC, &me->limit);
    } else {
        result = sem_post(sem);
    }
    note(me, step, error_of(result));
}

// Does a step with a condition variable, and writes it into the log.
static void use_condition(const worker_t *me, char step, int32_t number)
{
    pthread_cond_t *cond = &conditions[number];
    int error;

    if (step == 'a') {
        error = pthread_cond_wait(cond, &mutexes[number]);
    } else if (step == 'h') {
        error = pthread_cond_timedwait(cond, &mutexes[number], &me->limit);
    } else if (step == 'g') {
        error = pthread_cond_signal(cond);
    } else {
        error = pthread_cond_broadcast(cond);
    }
    note(me, step, error);
}

void follow(worker_t *me)
{
    int32_t number = 0;
    int old_ceiling;
    pthread_mutex_t *mutex = &mutexes[0];
    RETURN_CODE_TYPE ret;

    for (int32_t i = 0; me->steps[i] != '\0'; i++) {
        const char step = me->steps[i];

        switch (step) {
        case 'l':
            note(me, step, pthread_mutex_lock(mutex));
            break;
        case 't':
            note(me, step, pthread_mutex_trylock(mutex));
            break;
        case 'm':
            note(me, step, pthread_mutex_timedlock(mutex, &me->limit));
            break;
        case 'u':
            note(me, step, pthread_mutex_unlock(mutex));
            break;
        case 'c':
            note(me, step, pthread_mutex_setprioceiling(mutex, NEW_CEILING,
                                                        &old_ceiling));
            break;
        case 'w':
        case 'v':
        case 'x':
        case 'y':
        case 'p':
            use_semaphore(me, step, &semaphores[number]);
            break;
        case 'a':
        case 'h':
        case 'g':
        case 'b':
            use_condition(me, step, number);
            break;
        case 'n':
            note(me, step, 0);
            break;
        case 's':
            SUSPEND_SELF(INFINITE_TIME_VALUE, &ret);
            break;
        case 'r':
            run(me, NULL);
            break;
        case 'k':
            run(me, mutex);
            break;
        default:
            number = step - '0';
            mutex = &mutexes[number];
            break;
        }
        me->done_at = now();
    }
}

static void *work(void *arg)
{
    // MISRA C:2025 Rule 11.5 deviation: the argument of a thread is a void *.
    worker_t *me = arg;
    RETURN_CODE_TYPE ret;

    for (;;) {
        SUSPEND_SELF(INFINITE_TIME_VALUE, &ret);
        follow(me);
    }
    return NULL;
}

void create_workers(void)
{
    struct sched_param param = { .sched_priority = LOW };
    pthread_attr_t attr;
    int32_t created = 0;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    for (int32_t i = 0; i < WORKERS; i++) {
        if (pthread_create(&workers[i].id, &attr, work, &workers[i]) == 0) {
            created++;
        }
    }
    check("the threads A to F", created, WORKERS);
    settle();
}

worker_t *worker_of(char letter)
{
    return &workers[letter - 'A'];
}

PROCESS_ID_TYPE process_of(pthread_t thread)
{
    // They count from 1. Only a test may look into a pthread_t.
    return (PROCESS_ID_TYPE) thread.__id + 1;
}

void start(char letter, int policy, int priority, const char *steps)
{
    const struct sched_param param = { .sched_priority = priority };
    worker_t *worker = worker_of(letter);

    (void) strncpy(worker->steps, steps, sizeof(worker->steps) - 1U);
    worker->turns = 0;
    last_runner = NULL;
    if (pthread_setschedparam(worker->id, policy, &param) != 0) {
        check("pthread_setschedparam() of a thread", 1, 0);
    }
    go_on(letter);
}

void go_on(char letter)
{
    RETURN_CODE_TYPE ret;

    RESUME(process_of(worker_of(letter)->id), &ret);
    if (ret != NO_ERROR) {
        check("RESUME() of a thread", (int64_t) ret, (int64_t) NO_ERROR);
    }
}

void settle(void)
{
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(MAJOR_FRAME, &ret);
}

int64_t now(void)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(CLOCK_REALTIME, &value);
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

struct timespec in(int64_t delay)
{
    const int64_t value = now() + delay;
    const struct timespec limit = {
        .tv_sec = value / SECOND,
        .tv_nsec = (long) (value % SECOND)
    };

    return limit;
}

struct timespec in_monotonic(int64_t delay)
{
    struct timespec limit = { .tv_sec = 0, .tv_nsec = 0 };
    int64_t value;

    (void) clock_gettime(CLOCK_MONOTONIC, &limit);
    value = ((int64_t) limit.tv_sec * SECOND) + limit.tv_nsec + delay;
    limit.tv_sec = value / SECOND;
    limit.tv_nsec = (long) (value % SECOND);

    return limit;
}

void run_until(const struct timespec *limit)
{
    const int64_t value = ((int64_t) limit->tv_sec * SECOND) + limit->tv_nsec;

    while (now() <= value) {
        // Threads of lower priorities can't run.
    }
}

int32_t priority_of(pthread_t thread)
{
    PROCESS_STATUS_TYPE status = { .CURRENT_PRIORITY = 0 };
    RETURN_CODE_TYPE ret;

    GET_PROCESS_STATUS(process_of(thread), &status, &ret);
    return status.CURRENT_PRIORITY;
}
