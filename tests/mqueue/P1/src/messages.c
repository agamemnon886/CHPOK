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

// The checks of messages that nobody waits for.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): the time limits are those
	of <time.h>.
*/

#include <errno.h>
#include <limits.h>
#include <mqueue.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "queues.h"

#define NANOSECONDS 1000000000L
// What the buffer of a message has before.
#define FILL 0x5a
// The messages of /long, and where each one differs.
#define LONG_BYTES 8192U
// The messages of /deep: each has its number, and one of some priorities, which
// the constants of a simple generator of random numbers give.
#define DEEP_COUNT 512U
#define PRIORITIES 5U
#define FACTOR 1103515245U
#define INCREMENT 12345U
#define SHIFT 16U
#define BYTE 256U

static void test_order(void)
{
    char message[COMMANDS_SIZE];
    unsigned int priority = 0U;

    check("SRQ_LIBC_MQ_010: mq_send()", send_text(COMMANDS, "first", 1U), 0);
    check("  with a higher priority", send_text(COMMANDS, "second", 3U), 0);
    check("  with the same one", send_text(COMMANDS, "third", 3U), 0);
    check_count("SRQ_LIBC_MQ_008: three messages", COMMANDS, 3);
    check_message("SRQ_LIBC_MQ_011: the highest priority first", COMMANDS,
                  "second", 3U);
    check("  mq_send()", send_text(COMMANDS, "fourth", 2U), 0);
    check_message("SRQ_LIBC_MQ_011: of several the oldest one", COMMANDS,
                  "third", 3U);
    check_message("  then the next priority", COMMANDS, "fourth", 2U);
    check_message("  and the lowest one", COMMANDS, "first", 1U);
    check_count("SRQ_LIBC_MQ_011: no message is left", COMMANDS, 0);

    // The places of messages that are gone are used again.
    for (int32_t i = 0; i < (2 * COMMANDS_COUNT); i++) {
        const char text[] = { (char) ('a' + i), '\0' };

        check("  mq_send()", send_text(COMMANDS, text, 0U), 0);
        check("  mq_send()", send_text(COMMANDS, "z", 0U), 0);
        check_message("SRQ_LIBC_MQ_011: in the order of sending", COMMANDS,
                      text, 0U);
        check_message("  the second one", COMMANDS, "z", 0U);
    }

    check("SRQ_LIBC_LIMITS_010: the highest priority",
          send_text(COMMANDS, "top", (unsigned int) MQ_PRIO_MAX - 1U), 0);
    check_error("SRQ_LIBC_MQ_010: a priority that is too high",
                send_text(COMMANDS, "over", (unsigned int) MQ_PRIO_MAX),
                EINVAL);
    check_error("  the greatest number", send_text(COMMANDS, "over", UINT_MAX),
                EINVAL);
    check_count("  only the first one is there", COMMANDS, 1);
    check("SRQ_LIBC_MQ_011: without the priority",
          mq_receive(queues[COMMANDS], message, sizeof(message), NULL), 3);

    (void) mq_send(queues[COMMANDS], "none", 0U, 1U);
    (void) memset(message, FILL, sizeof(message));
    check("SRQ_LIBC_MQ_010: a message of 0 bytes",
          mq_receive(queues[COMMANDS], message, sizeof(message), &priority), 0);
    check("  its priority", priority, 1);
    check("  nothing is stored", message[0], FILL);
}

static void test_lengths(void)
{
    const char text[] = "0123456789abcdef";
    char message[COMMANDS_SIZE + 1U];
    unsigned int priority = (unsigned int) UNCHANGED;

    check("SRQ_LIBC_MQ_010: the longest message",
          mq_send(queues[COMMANDS], text, COMMANDS_SIZE, 1U), 0);
    check_error("SRQ_LIBC_MQ_010: a longer one",
                mq_send(queues[COMMANDS], text, COMMANDS_SIZE + 1U, 1U),
                EMSGSIZE);
    (void) memset(message, FILL, sizeof(message));
    check_error("SRQ_LIBC_MQ_011: a buffer that is too short",
                mq_receive(queues[COMMANDS], message, COMMANDS_SIZE - 1U,
                           &priority), EMSGSIZE);
    check("  nothing is stored", message[0], FILL);
    check("  not the priority either",
          priority == (unsigned int) UNCHANGED, true);
    check_count("  the message is still there", COMMANDS, 1);
    check("SRQ_LIBC_MQ_011: a buffer that fits",
          mq_receive(queues[COMMANDS], message, COMMANDS_SIZE, &priority),
          COMMANDS_SIZE);
    check("  the message", is_same(message, text, COMMANDS_SIZE), true);
    check("  nothing behind it", message[COMMANDS_SIZE], FILL);
    check_error("SRQ_LIBC_MQ_011: a short buffer, no message",
                mq_receive(queues[COMMANDS], message, 0U, NULL), EMSGSIZE);
}

static void set_nonblocking(mqd_t queue, long flags)
{
    const struct mq_attr attr = { .mq_flags = flags };

    (void) mq_setattr(queue, &attr, NULL);
}

static void test_without_waiting(void)
{
    const struct timespec over = { .tv_sec = 1, .tv_nsec = NANOSECONDS };
    const struct timespec negative = { .tv_sec = 1, .tv_nsec = -1 };
    const struct timespec limit = in(SECOND);
    const mqd_t queue = queues[COMMANDS];
    char message[COMMANDS_SIZE] = "";

    // The time doesn't matter if the thread needn't wait.
    for (int32_t i = 0; i < COMMANDS_COUNT; i++) {
        check("SRQ_LIBC_MQ_017: mq_timedsend(), a wrong time",
              mq_timedsend(queue, "text", 4U, 0U, &over), 0);
    }
    check_error("SRQ_LIBC_MQ_017: the queue is full",
                mq_timedsend(queue, "text", 4U, 0U, &over), EINVAL);
    check_error("  a negative time", mq_timedsend(queue, "text", 4U, 0U,
                                                  &negative), EINVAL);
    set_nonblocking(queue, O_NONBLOCK);
    check_error("SRQ_LIBC_MQ_014: O_NONBLOCK, mq_timedsend()",
                mq_timedsend(queue, "text", 4U, 0U, &limit), EAGAIN);
    check_error("SRQ_LIBC_MQ_014: O_NONBLOCK, mq_send()",
                send_text(COMMANDS, "text", 0U), EAGAIN);
    check_error("  a message that is too long comes first",
                mq_send(queue, message, COMMANDS_SIZE + 1U, 0U), EMSGSIZE);
    check_count("  the messages are as before", COMMANDS, COMMANDS_COUNT);
    for (int32_t i = 0; i < COMMANDS_COUNT; i++) {
        check("SRQ_LIBC_MQ_018: mq_timedreceive(), a wrong time",
              mq_timedreceive(queue, message, sizeof(message), NULL, &over),
              4);
    }
    check_error("SRQ_LIBC_MQ_014: O_NONBLOCK, mq_timedreceive()",
                mq_timedreceive(queue, message, sizeof(message), NULL, &limit),
                EAGAIN);
    check_error("SRQ_LIBC_MQ_014: O_NONBLOCK, mq_receive()",
                mq_receive(queue, message, sizeof(message), NULL), EAGAIN);
    set_nonblocking(queue, 0);
    check_error("SRQ_LIBC_MQ_018: the queue is empty",
                mq_timedreceive(queue, message, sizeof(message), NULL, &over),
                EINVAL);
    check_error("  a negative time",
                mq_timedreceive(queue, message, sizeof(message), NULL,
                                &negative), EINVAL);
}

static void test_long(void)
{
    static char sent[LONG_BYTES];
    static char received[LONG_BYTES];

    for (size_t i = 0U; i < LONG_BYTES; i++) {
        const size_t number = i % (BYTE - 1U);

        sent[i] = (char) number;
    }
    check("SRQ_LIBC_MQ_003: a message of 8192 bytes",
          mq_send(queues[LONG], sent, LONG_BYTES, 0U), 0);
    sent[0]++;
    check("  another one", mq_send(queues[LONG], sent, LONG_BYTES, 1U), 0);
    check("  mq_receive()", mq_receive(queues[LONG], received, LONG_BYTES,
                                       NULL), LONG_BYTES);
    check("  the message", is_same(sent, received, LONG_BYTES), true);
    sent[0]--;
    check("  mq_receive()", mq_receive(queues[LONG], received, LONG_BYTES,
                                       NULL), LONG_BYTES);
    check("  the message", is_same(sent, received, LONG_BYTES), true);
}

/*
	As many messages as a queue can hold. They have to come by their
	priorities, and with the same one by their numbers.
*/
static void test_many(void)
{
    uint32_t random = 1U;
    uint32_t sent = 0U;
    uint32_t received = 0U;
    uint32_t wrong = 0U;
    unsigned int last_priority = PRIORITIES;
    uint32_t last_number = 0U;

    for (uint32_t i = 0U; i < DEEP_COUNT; i++) {
        const uint32_t high = i / BYTE;
        const uint32_t low = i % BYTE;
        const char message[] = { (char) high, (char) low };

        random = (random * FACTOR) + INCREMENT;
        if (mq_send(queues[DEEP], message, sizeof(message),
                    (random >> SHIFT) % PRIORITIES) == 0) {
            sent++;
        }
    }
    check("SRQ_LIBC_MQ_003: 512 messages", sent, DEEP_COUNT);
    check_count("  mq_curmsgs", DEEP, DEEP_COUNT);
    for (uint32_t i = 0U; i < DEEP_COUNT; i++) {
        char message[2] = { '\0', '\0' };
        unsigned int priority = PRIORITIES;
        uint32_t number;

        if (mq_receive(queues[DEEP], message, sizeof(message), &priority)
            == (ssize_t) sizeof(message)) {
            received++;
        }
        number = ((uint32_t) (unsigned char) message[0] * BYTE)
                 + (uint32_t) (unsigned char) message[1];
        if ((priority > last_priority)
            || ((priority == last_priority) && (number <= last_number))) {
            wrong++;
        }
        last_priority = priority;
        last_number = number;
    }
    check("  mq_receive()", received, DEEP_COUNT);
    check("SRQ_LIBC_MQ_011: all in the right order", wrong, 0);
    check_count("  no message is left", DEEP, 0);
}

void test_messages(void)
{
    test_order();
    test_lengths();
    test_without_waiting();
    test_long();
    test_many();
}
