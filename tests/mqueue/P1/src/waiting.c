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

// The checks of threads that wait at a message queue.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): the time limits are those
	of <time.h>.
*/

#include <errno.h>
#include <mqueue.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <arinc653/types.h>
#include <arinc653/process.h>
#include "queues.h"

// How long main() waits for a time limit, much shorter than its window.
#define SHORT_WAIT (5 * MILLISECOND)

// Runs until a time has passed, without waiting.
static void compute_until(int64_t moment)
{
    while (now() < moment) {
        // The others can't run.
    }
}

// Fills /commands with messages of the priority 1.
static void fill(void)
{
    check("  mq_send()", send_text(COMMANDS, "m1", 1U), 0);
    check("  mq_send()", send_text(COMMANDS, "m2", 1U), 0);
    check("  mq_send()", send_text(COMMANDS, "m3", 1U), 0);
}

static void drain(void)
{
    check_message("  m1", COMMANDS, "m1", 1U);
    check_message("  m2", COMMANDS, "m2", 1U);
    check_message("  m3", COMMANDS, "m3", 1U);
    check_count("  nothing else", COMMANDS, 0);
}

static void test_receivers(void)
{
    const struct timespec over = in(-MILLISECOND);
    char message[COMMANDS_SIZE];

    start('D', LOW, "0r");
    start('C', MIDDLE, "0r");
    start('B', MIDDLE, "0r");
    start('A', LOW, "0r");
    settle();
    check_log("SRQ_LIBC_MQ_013: they wait", "");
    check("  mq_send()", send_text(COMMANDS, "one", 1U), 0);
    check_count("SRQ_LIBC_MQ_015: C has the message already", COMMANDS, 0);
    check_error("  main() can't take it in between",
                mq_timedreceive(queues[COMMANDS], message, sizeof(message),
                                NULL, &over), ETIMEDOUT);
    settle();
    check_log("SRQ_LIBC_MQ_015: the highest priority first", "Cr=one/1");
    check("  mq_send()", send_text(COMMANDS, "two", 0U), 0);
    check("  mq_send()", send_text(COMMANDS, "three", 5U), 0);
    check("  mq_send()", send_text(COMMANDS, "", 2U), 0);
    settle();
    check_log("  and of several the one that waits the longest",
              "Br=two/0 Dr=three/5 Ar=/2");
    check("  mq_send()", send_text(COMMANDS, "four", 1U), 0);
    check_count("  nobody waits any more", COMMANDS, 1);
    check_message("  the message", COMMANDS, "four", 1U);

    start_send('A', LOW, "0s", "from A", 4U);
    check_message("SRQ_LIBC_MQ_013: main() waits for A", COMMANDS, "from A",
                  4U);
    settle();
    check_log("  A goes on", "As");
}

static void test_senders(void)
{
    const struct timespec over = in(-MILLISECOND);

    fill();
    start_send('D', LOW, "0s", "d", 9U);
    start_send('C', MIDDLE, "0s", "c", 1U);
    start_send('B', MIDDLE, "0s", "b", 5U);
    start_send('A', LOW, "0s", "a", 0U);
    settle();
    check_log("SRQ_LIBC_MQ_012: they wait", "");
    check_count("  the queue is full", COMMANDS, COMMANDS_COUNT);
    check_message("  m1", COMMANDS, "m1", 1U);
    check_count("SRQ_LIBC_MQ_016: the message of C is there already", COMMANDS,
                COMMANDS_COUNT);
    check_error("  main() can't send one in between",
                mq_timedsend(queues[COMMANDS], "x", 1U, 1U, &over), ETIMEDOUT);
    settle();
    check_log("SRQ_LIBC_MQ_016: the highest priority first", "Cs");
    check_message("  m2", COMMANDS, "m2", 1U);
    check_message("SRQ_LIBC_MQ_016: then B, which has waited longer", COMMANDS,
                  "b", 5U);
    check_message("  then D", COMMANDS, "d", 9U);
    settle();
    check_log("  all go on", "Bs Ds As");
    check_message("  m3", COMMANDS, "m3", 1U);
    check_message("  the message of C", COMMANDS, "c", 1U);
    check_message("  the message of A", COMMANDS, "a", 0U);
    check_count("  nothing else", COMMANDS, 0);

    // A message that a thread has waited to send goes to one that waits.
    fill();
    start_send('A', HIGH, "0s", "late", 7U);
    check_message("  m1", COMMANDS, "m1", 1U);
    check_log("SRQ_LIBC_MQ_016: A goes on at once", "As");
    check_message("  its message", COMMANDS, "late", 7U);
    check_message("  m2", COMMANDS, "m2", 1U);
    check_message("  m3", COMMANDS, "m3", 1U);
}

/*
	Checks how long main() has waited, but for the time between two windows.
*/
static void check_waited(const char *name, int64_t begin)
{
    const int64_t waited = now() - begin;

    (void) printf("     it has waited %lld us\n",
                  (long long) (waited / (MILLISECOND / 1000)));
    check(name, waited >= SHORT_WAIT, true);
    check("  not much longer", waited < (SHORT_WAIT + MAJOR_FRAME - P1_WINDOW
                                         + MILLISECOND), true);
}

static void test_receive_limits(void)
{
    worker_t *a = worker_of('A');
    worker_t *b = worker_of('B');
    char message[COMMANDS_SIZE];
    struct timespec limit;
    int64_t begin;

    a->limit = in(-MILLISECOND);
    start('A', HIGH, "0q");
    check_log("SRQ_LIBC_MQ_018: the time is over", "Aq:ETIMEDOUT");
    a->limit = in(P1_WINDOW / 2);
    start('A', HIGH, "0q");
    check_log("  A waits", "");
    settle();
    check_log("SRQ_LIBC_MQ_018: the time comes", "Aq:ETIMEDOUT");
    a->limit = in(SECOND);
    start('A', HIGH, "0q");
    check("  mq_send()", send_text(COMMANDS, "early", 6U), 0);
    check_log("SRQ_LIBC_MQ_018: a message before the time", "Aq=early/6");
    begin = now();
    limit = in(SHORT_WAIT);
    check_error("  mq_timedreceive()",
                mq_timedreceive(queues[COMMANDS], message, sizeof(message),
                                NULL, &limit), ETIMEDOUT);
    check_waited("SRQ_LIBC_MQ_018: until the time", begin);

    // The time of A comes, but A can't run before the message.
    settle();
    limit = in(MILLISECOND);
    a->limit = limit;
    b->limit = in(SECOND);
    start('A', HIGH, "0q");
    start('B', HIGH, "0q");
    (void) pthread_setschedprio(a->id, LOW);
    (void) pthread_setschedprio(b->id, LOWER);
    compute_until(now() + (2 * MILLISECOND));
    check("  mq_send()", send_text(COMMANDS, "next", 1U), 0);
    check_count("  a thread has it", COMMANDS, 0);
    settle();
    check_log("SRQ_LIBC_MQ_018: A comes too late, and B gets it",
              "Aq:ETIMEDOUT Bq=next/1");
}

static void test_send_limits(void)
{
    worker_t *a = worker_of('A');
    struct timespec limit;
    int64_t begin;

    fill();
    a->limit = in(-MILLISECOND);
    start_send('A', HIGH, "0t", "a", 1U);
    check_log("SRQ_LIBC_MQ_017: the time is over", "At:ETIMEDOUT");
    a->limit = in(P1_WINDOW / 2);
    start('A', HIGH, "0t");
    check_log("  A waits", "");
    settle();
    check_log("SRQ_LIBC_MQ_017: the time comes", "At:ETIMEDOUT");
    begin = now();
    limit = in(SHORT_WAIT);
    check_error("  mq_timedsend()", mq_timedsend(queues[COMMANDS], "x", 1U, 1U,
                                                 &limit), ETIMEDOUT);
    check_waited("SRQ_LIBC_MQ_017: until the time", begin);

    // The time of A comes, but A can't run before there is room.
    settle();
    a->limit = in(MILLISECOND);
    start('A', HIGH, "0t");
    (void) pthread_setschedprio(a->id, LOW);
    compute_until(now() + (2 * MILLISECOND));
    check_message("  m1", COMMANDS, "m1", 1U);
    check_count("SRQ_LIBC_MQ_017: the message of A doesn't come any more",
                COMMANDS, COMMANDS_COUNT - 1);
    settle();
    check_log("  A comes too late", "At:ETIMEDOUT");
    check("  mq_send()", send_text(COMMANDS, "m1", 1U), 0);
    a->limit = in(SECOND);
    start('A', HIGH, "0t");
    check_message("  m2", COMMANDS, "m2", 1U);
    check_log("SRQ_LIBC_MQ_017: room before the time", "At");
    check_message("  m3", COMMANDS, "m3", 1U);
    check_message("  m1", COMMANDS, "m1", 1U);
    check_message("  the message of A", COMMANDS, "a", 1U);
}

// A thread that locks the preemption may not wait.
static void test_locked(void)
{
    char message[COMMANDS_SIZE];
    LOCK_LEVEL_TYPE level;
    RETURN_CODE_TYPE ret;

    LOCK_PREEMPTION(&level, &ret);
    check_error("SRQ_LIBC_MQ_013: mq_receive(), the preemption is locked",
                mq_receive(queues[COMMANDS], message, sizeof(message), NULL),
                EDEADLK);
    fill();
    check_error("SRQ_LIBC_MQ_012: mq_send(), the preemption is locked",
                send_text(COMMANDS, "m4", 1U), EDEADLK);
    UNLOCK_PREEMPTION(&level, &ret);
    drain();
}

void test_waiting(void)
{
    test_receivers();
    test_senders();
    test_receive_limits();
    test_send_limits();
    test_locked();
}
