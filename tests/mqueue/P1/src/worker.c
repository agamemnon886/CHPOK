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
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: compute_until(), which was in
 * waiting.c, and the error EBADF. The threads have larger stacks: a function
 * that handles a signal has overwritten that of another thread.
 */

// The threads of the test of message queues, and its helpers.

/*
	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): the test
	uses the signals of <signal.h> and the times of <time.h>.
*/

#include <errno.h>
#include <mqueue.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <arinc653/types.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <msection.h>
#include "queues.h"

// The number of the threads A to D.
#define WORKERS 4
/*
	The stack of each of them: a function that handles a signal runs on it,
	too, when the thread waits. With SANITIZE=1, both need more than the
	8 KiB that a thread gets by itself.
*/
#define STACK_BYTES 16384
// The longest text of a step in the log.
#define NOTE_BYTES 32

mqd_t queues[QUEUES];
int32_t fails;

static worker_t workers[WORKERS] = {
    { .letter = 'A' }, { .letter = 'B' }, { .letter = 'C' }, { .letter = 'D' }
};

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

void check_error(const char *name, int64_t result, int error)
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

void note(const char *text)
{
    const char *space = "";
    size_t length;

    msection_enter(&log_section);
    length = strlen(log_text);
    if (length > 0U) {
        space = " ";
    }
    (void) snprintf(&log_text[length], sizeof(log_text) - length, "%s%s", space,
                    text);
    msection_leave(&log_section);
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
    case EBADF:
        name = ":EBADF";
        break;
    case EINTR:
        name = ":EINTR";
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

// Sends the text of a thread.
static void send_own(worker_t *me, char step, mqd_t queue)
{
    const size_t length = strlen(me->text);
    char text[NOTE_BYTES];
    int error = 0;
    int result;

    if (step == 's') {
        result = mq_send(queue, me->text, length, me->priority);
    } else {
        result = mq_timedsend(queue, me->text, length, me->priority,
                              &me->limit);
    }
    me->returns++;
    if (result != 0) {
        error = errno;
    }
    (void) snprintf(text, sizeof(text), "%c%c%s", me->letter, step,
                    name_of(error));
    note(text);
}

// Receives a message for a thread.
static void receive(worker_t *me, char step, mqd_t queue)
{
    char message[TEXT_BYTES] = "";
    char text[NOTE_BYTES];
    unsigned int priority = 0U;
    ssize_t length;

    if (step == 'r') {
        length = mq_receive(queue, message, sizeof(message), &priority);
    } else {
        length = mq_timedreceive(queue, message, sizeof(message), &priority,
                                 &me->limit);
    }
    me->returns++;
    if (length < 0) {
        (void) snprintf(text, sizeof(text), "%c%c%s", me->letter, step,
                        name_of(errno));
    } else {
        (void) snprintf(text, sizeof(text), "%c%c=%.*s/%u", me->letter, step,
                        (int) length, message, priority);
    }
    note(text);
}

// Does the steps of a thread.
static void follow(worker_t *me)
{
    const sigset_t both = set_of(FAILS) | set_of(RESTARTS);
    mqd_t queue = queues[0];
    char text[NOTE_BYTES];

    for (int32_t i = 0; me->steps[i] != '\0'; i++) {
        const char step = me->steps[i];

        switch (step) {
        case 's':
        case 't':
            send_own(me, step, queue);
            break;
        case 'r':
        case 'q':
            receive(me, step, queue);
            break;
        case 'm':
            me->result = mq_notify(queue, &me->event);
            break;
        case 'u':
            (void) pthread_sigmask(SIG_UNBLOCK, &both, NULL);
            break;
        case 'n':
            (void) snprintf(text, sizeof(text), "%cn", me->letter);
            note(text);
            break;
        default:
            queue = queues[step - '0'];
            break;
        }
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
    (void) pthread_attr_setstacksize(&attr, STACK_BYTES);
    for (int32_t i = 0; i < WORKERS; i++) {
        if (pthread_create(&workers[i].id, &attr, work, &workers[i]) == 0) {
            created++;
        }
    }
    check("the threads A to D", created, WORKERS);
    settle();
}

worker_t *worker_of(char letter)
{
    return &workers[letter - 'A'];
}

void start(char letter, int priority, const char *steps)
{
    worker_t *worker = worker_of(letter);
    // The services of ARINC 653 count the threads from 1. Only a test may look
    // into a pthread_t.
    const PROCESS_ID_TYPE process = (PROCESS_ID_TYPE) worker->id.__id + 1;
    RETURN_CODE_TYPE ret;

    (void) strncpy(worker->steps, steps, sizeof(worker->steps) - 1U);
    worker->returns = 0;
    if (pthread_setschedprio(worker->id, priority) != 0) {
        check("pthread_setschedprio() of a thread", 1, 0);
    }
    RESUME(process, &ret);
    if (ret != NO_ERROR) {
        check("RESUME() of a thread", (int64_t) ret, (int64_t) NO_ERROR);
    }
}

void start_send(char letter, int priority, const char *steps, const char *text,
                unsigned int msg_prio)
{
    worker_t *worker = worker_of(letter);

    (void) strncpy(worker->text, text, sizeof(worker->text) - 1U);
    worker->priority = msg_prio;
    start(letter, priority, steps);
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

void compute_until(int64_t moment)
{
    while (now() < moment) {
        // The others can't run.
    }
}

sigset_t set_of(int signo)
{
    sigset_t set;

    (void) sigemptyset(&set);
    (void) sigaddset(&set, signo);
    return set;
}

// MISRA C:2025 Rule 19.2 deviation: the value of a signal is a union.
void send_signal(int signo)
{
    const union sigval value = { .sival_int = 0 };

    if (sigqueue(getpid(), signo, value) != 0) {
        check("sigqueue()", 1, 0);
    }
}

int send_text(int32_t queue, const char *text, unsigned int msg_prio)
{
    return mq_send(queues[queue], text, strlen(text), msg_prio);
}

void check_message(const char *name, int32_t queue, const char *text,
                   unsigned int msg_prio)
{
    char message[TEXT_BYTES] = "";
    unsigned int priority = (unsigned int) UNCHANGED;

    check(name, mq_receive(queues[queue], message, sizeof(message), &priority),
          (int64_t) strlen(text));
    check("  the message", strcmp(message, text), 0);
    check("  its priority", priority, msg_prio);
}

bool is_same(const char *a, const char *b, size_t length)
{
    bool result = true;

    for (size_t i = 0U; i < length; i++) {
        if (a[i] != b[i]) {
            result = false;
        }
    }

    return result;
}

void check_count(const char *name, int32_t queue, int64_t want)
{
    struct mq_attr attr = { .mq_curmsgs = UNCHANGED };

    (void) mq_getattr(queues[queue], &attr);
    check(name, attr.mq_curmsgs, want);
}
