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
 * Modified by Kirill Brazhnikov, 2026-12-31: more steps, which wait for
 * something else than a signal, and larger stacks.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: a condition variable, for which a
 * thread waits with the steps c and C.
 */

// The threads of the test of signals, its error handler, and its helpers.

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.

	MISRA C:2025 Rule 19.2 deviation (this file): the value of a signal is a
	union in the standard.

	MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.

	MISRA C:2025 Rule 21.8 deviation (this file): a thread can call abort().

	MISRA C:2025 Rule 21.10 deviation (this file): the time-outs are those
	of <time.h>.
*/

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <arinc653/error.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <msection.h>
#include "signals.h"

// The threads A to E, and the process P behind them.
#define THREADS 5
#define WORKERS (THREADS + 1)
#define STACK_BYTES 8192
/*
	The stacks of the threads: a function that handles a signal uses the
	stack of the thread that the signal interrupts.
*/
#define THREAD_STACK_BYTES 16384
#define STACK_ALIGNMENT 16
#define RESULT_BYTES 24

int32_t fails;
seen_t seen;
sem_t shared_semaphore;
pthread_mutex_t shared_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t shared_cond = PTHREAD_COND_INITIALIZER;

static worker_t workers[WORKERS] = {
    { .letter = 'A' }, { .letter = 'B' }, { .letter = 'C' },
    { .letter = 'D' }, { .letter = 'E' }, { .letter = 'P' }
};
static PROCESS_ID_TYPE process_p;
static uint8_t stacks[THREADS][THREAD_STACK_BYTES]
    __attribute__((aligned(STACK_ALIGNMENT)));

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

void check_set(const char *name, sigset_t got, sigset_t want)
{
    check(name, got == want, true);
    if (got != want) {
        (void) printf("     got 0x%llx, want 0x%llx\n", got, want);
    }
}

void check_error(const char *name, int result, int error)
{
    const int found = errno;

    check(name, result, -1);
    check("  errno", found, error);
    errno = 0;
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

void empty_log(void)
{
    msection_enter(&log_section);
    log_text[0] = '\0';
    msection_leave(&log_section);
}

sigset_t set_of(int signo)
{
    sigset_t set;

    (void) sigemptyset(&set);
    (void) sigaddset(&set, signo);
    return set;
}

sigset_t set_of_two(int signo, int other)
{
    sigset_t set = set_of(signo);

    (void) sigaddset(&set, other);
    return set;
}

sigset_t all_signals(void)
{
    sigset_t set;

    (void) sigfillset(&set);
    return set;
}

sigset_t blocked_signals(void)
{
    sigset_t set = 0U;

    (void) pthread_sigmask(SIG_BLOCK, NULL, &set);
    return set;
}

sigset_t pending_signals(void)
{
    sigset_t set = 0U;

    (void) sigpending(&set);
    return set;
}

int send(int signo, int value)
{
    const union sigval with = { .sival_int = value };
    int error = 0;

    if (sigqueue(getpid(), signo, with) != 0) {
        error = errno;
    }

    return error;
}

int64_t now(void)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(CLOCK_MONOTONIC, &value);
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

struct timespec interval_of(int64_t length)
{
    const struct timespec value = {
        .tv_sec = length / SECOND,
        .tv_nsec = (long) (length % SECOND)
    };

    return value;
}

// Writes a step into the log, with its result.
static void note(const worker_t *me, char step, const char *result)
{
    const char *space = "";
    size_t length;

    msection_enter(&log_section);
    length = strlen(log_text);
    if (length > 0U) {
        space = " ";
    }
    (void) snprintf(&log_text[length], sizeof(log_text) - length, "%s%c%c%s",
                    space, me->letter, step, result);
    msection_leave(&log_section);
}

// Writes a step into the log that gives an error number, or 0.
static void note_error(const worker_t *me, char step, int error)
{
    const char *name = ":?";

    switch (error) {
    case 0:
        name = "";
        break;
    case EAGAIN:
        name = ":EAGAIN";
        break;
    case EDEADLK:
        name = ":EDEADLK";
        break;
    case EINTR:
        name = ":EINTR";
        break;
    case EINVAL:
        name = ":EINVAL";
        break;
    case ETIMEDOUT:
        name = ":ETIMEDOUT";
        break;
    default:
        // No function of the test returns another one.
        break;
    }
    note(me, step, name);
}

void note_here(char step, const char *result)
{
    static const worker_t me = { .letter = 'M' };
    const worker_t *here = &me;

    for (int32_t i = 0; i < THREADS; i++) {
        if (pthread_equal(workers[i].id, pthread_self()) != 0) {
            here = &workers[i];
        }
    }
    note(here, step, result);
}

// Returns the error of a function: 0, or the number in errno.
static int error_of(int result)
{
    int error = 0;

    if (result != 0) {
        error = errno;
    }

    return error;
}

// Returns the time of CLOCK_REALTIME in some nanoseconds.
static struct timespec limit_after(const struct timespec *interval)
{
    struct timespec limit = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(CLOCK_REALTIME, &limit);
    return interval_of(((int64_t) (limit.tv_sec + interval->tv_sec) * SECOND) +
                       limit.tv_nsec + interval->tv_nsec);
}

// Waits for something else than a signal, and writes the result into the log.
static void wait_otherwise(const worker_t *me, char step)
{
    const struct timespec limit = limit_after(&me->timeout);
    int error;

    switch (step) {
    case 'z':
        error = error_of(pause());
        break;
    case 'y':
        error = error_of(sigsuspend(&me->set));
        break;
    case 'l':
        error = error_of(sem_wait(&shared_semaphore));
        break;
    case 'L':
        error = error_of(sem_timedwait(&shared_semaphore, &limit));
        break;
    case 'm':
        error = pthread_mutex_lock(&shared_mutex);
        break;
    case 'c':
        error = pthread_cond_wait(&shared_cond, &shared_mutex);
        break;
    case 'C':
        error = pthread_cond_timedwait(&shared_cond, &shared_mutex, &limit);
        break;
    default:
        error = pthread_mutex_timedlock(&shared_mutex, &limit);
        break;
    }
    note_error(me, step, error);
}

// Waits for a signal, and writes it into the log.
static void take(worker_t *me, char step)
{
    siginfo_t info = { .si_signo = 0 };
    char result[RESULT_BYTES];
    int signo = 0;
    int error = 0;

    if (step == 'w') {
        error = sigwait(&me->set, &signo);
    } else {
        if (step == 'i') {
            signo = sigwaitinfo(&me->set, &info);
        } else {
            signo = sigtimedwait(&me->set, &info, &me->timeout);
        }
        if (signo < 0) {
            error = errno;
        }
    }

    if (error != 0) {
        note_error(me, step, error);
    } else if (step == 'w') {
        (void) snprintf(result, sizeof(result), ":%d", signo);
        note(me, step, result);
    } else {
        (void) snprintf(result, sizeof(result), ":%d=%d", info.si_signo,
                        info.si_value.sival_int);
        note(me, step, result);
    }
}

// Writes the pending signals that the thread blocks into the log.
static void look(const worker_t *me, char step)
{
    char result[RESULT_BYTES];

    (void) snprintf(result, sizeof(result), ":0x%llx", pending_signals());
    note(me, step, result);
}

// Does the steps of a text, as a thread. Returns whether the thread goes on.
static bool follow(worker_t *me)
{
    bool goes_on = true;
    RETURN_CODE_TYPE ret;

    for (int32_t i = 0; me->steps[i] != '\0'; i++) {
        const char step = me->steps[i];
        const int64_t begin = now();

        switch (step) {
        case 'w':
        case 'i':
        case 't':
            take(me, step);
            break;
        case 'q':
            note_error(me, step, send(me->signo, me->value));
            break;
        case 'x':
            (void) send(me->signo, me->value);
            break;
        case 'b':
            note_error(me, step, pthread_sigmask(SIG_SETMASK, &me->set, NULL));
            break;
        case 'u':
            note_error(me, step, pthread_sigmask(SIG_UNBLOCK, &me->set, NULL));
            break;
        case 'p':
            look(me, step);
            break;
        case 'n':
            note(me, step, "");
            break;
        case 'z':
        case 'y':
        case 'l':
        case 'L':
        case 'm':
        case 'M':
        case 'c':
        case 'C':
            wait_otherwise(me, step);
            break;
        case 'o':
            note_error(me, step, pthread_mutex_unlock(&shared_mutex));
            break;
        case 'a':
            abort();
            break;
        case 'f':
            me->function();
            break;
        case 'd':
            TIMED_WAIT((me->timeout.tv_sec * SECOND) + me->timeout.tv_nsec,
                       &ret);
            break;
        case 's':
            SUSPEND_SELF(INFINITE_TIME_VALUE, &ret);
            break;
        default:
            goes_on = false;
            break;
        }
        me->duration = now() - begin;
    }

    return goes_on;
}

// What the threads do, and the process P.
static void work(worker_t *me)
{
    RETURN_CODE_TYPE ret;

    me->inherited = blocked_signals();
    do {
        SUSPEND_SELF(INFINITE_TIME_VALUE, &ret);
    } while (follow(me));
}

static void *run_thread(void *arg)
{
    // MISRA C:2025 Rule 11.5 deviation: the argument of a thread is a void *.
    work(arg);
    return NULL;
}

static void run_process(void)
{
    work(&workers[THREADS]);
    STOP_SELF();
}

/*
	Notes an application error, and stops the process that has it. So the
	test goes on after a signal that ends the partition.
*/
static void error_handler(void)
{
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    GET_ERROR_STATUS(&status, &ret);
    while (ret == NO_ERROR) {
        int signo = UNCHANGED;
        // This signal isn't pending then.
        const sigset_t set = set_of(SIGRTMAX);
        size_t length = (size_t) status.LENGTH;

        seen.length = (int32_t) status.LENGTH;
        seen.errors++;
        seen.code = (int32_t) status.ERROR_CODE;
        seen.failed = status.FAILED_PROCESS_ID;
        if (length > (sizeof(seen.message) - 1U)) {
            length = sizeof(seen.message) - 1U;
        }
        (void) memcpy(seen.message, status.MESSAGE, length);
        seen.message[length] = '\0';
        seen.waited = sigwait(&set, &signo);
        STOP(status.FAILED_PROCESS_ID, &ret);
        GET_ERROR_STATUS(&status, &ret);
    }
    STOP_SELF();
}

void create_workers(void)
{
    struct sched_param param = { .sched_priority = LOW };
    PROCESS_ATTRIBUTE_TYPE attributes = {
        .NAME = "P",
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) run_process,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = LOW,
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .DEADLINE = SOFT
    };
    pthread_attr_t attr;
    int32_t created = 0;
    RETURN_CODE_TYPE ret;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    for (int32_t i = 0; i < THREADS; i++) {
        (void) pthread_attr_setstack(&attr, stacks[i], sizeof(stacks[i]));
        if (pthread_create(&workers[i].id, &attr, run_thread,
                           &workers[i]) == 0) {
            created++;
        }
    }
    check("the threads A to E", created, THREADS);

    CREATE_PROCESS(&attributes, &process_p, &ret);
    check("the process P", (int64_t) ret, (int64_t) NO_ERROR);
    START(process_p, &ret);
    check("  START()", (int64_t) ret, (int64_t) NO_ERROR);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check("the error handler", (int64_t) ret, (int64_t) NO_ERROR);
    settle();
}

worker_t *worker_of(char letter)
{
    worker_t *worker = &workers[THREADS];

    if (letter != 'P') {
        worker = &workers[letter - 'A'];
    }

    return worker;
}

PROCESS_ID_TYPE process_of(const worker_t *worker)
{
    PROCESS_ID_TYPE id = process_p;

    if (worker->letter != 'P') {
        // They count from 1. Only a test may look into a pthread_t.
        id = (PROCESS_ID_TYPE) worker->id.__id + 1;
    }

    return id;
}

void start(char letter, int priority, const char *steps)
{
    worker_t *worker = worker_of(letter);
    RETURN_CODE_TYPE ret;

    (void) strncpy(worker->steps, steps, sizeof(worker->steps) - 1U);
    if (letter == 'P') {
        SET_PRIORITY(process_of(worker), priority, &ret);
        check("SET_PRIORITY() of P", (int64_t) ret, (int64_t) NO_ERROR);
    } else if (pthread_setschedprio(worker->id, priority) != 0) {
        check("pthread_setschedprio() of a thread", 1, 0);
    } else {
        // It has the priority.
    }
    go_on(letter);
}

void go_on(char letter)
{
    RETURN_CODE_TYPE ret;

    RESUME(process_of(worker_of(letter)), &ret);
    if (ret != NO_ERROR) {
        check("RESUME() of a thread", (int64_t) ret, (int64_t) NO_ERROR);
    }
}

void wait_for(char letter)
{
    PROCESS_STATUS_TYPE status = { .PROCESS_STATE = READY };
    RETURN_CODE_TYPE ret = NO_ERROR;

    while ((status.PROCESS_STATE != WAITING) && (ret == NO_ERROR)) {
        TIMED_WAIT(MILLISECOND, &ret);
        GET_PROCESS_STATUS(process_of(worker_of(letter)), &status, &ret);
    }
}

void start_again(char letter)
{
    RETURN_CODE_TYPE ret;

    START(process_of(worker_of(letter)), &ret);
    if (ret != NO_ERROR) {
        check("START() of a thread", (int64_t) ret, (int64_t) NO_ERROR);
    }
    settle();
}

void settle(void)
{
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(MAJOR_FRAME, &ret);
}
