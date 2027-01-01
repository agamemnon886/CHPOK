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
 * Modified by Kirill Brazhnikov, 2027-01-01: mq_close().
 */

// The checks of mq_open(), of the attributes, and of the descriptors.

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <mqueue.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>
#include "queues.h"

// The names, as in config.xml, and one that isn't there.
#define COMMANDS_NAME "/commands"
#define READ_NAME "/read"
#define WRITE_NAME "/write"
#define UNKNOWN_NAME "/unknown"
// What no function may take over from the attributes.
#define WRONG_COUNT 9
// The attributes of /write: fewer and shorter messages than in config.xml.
#define WRITE_COUNT 1
#define WRITE_SIZE 3
// How many descriptors are no message queue here.
#define NO_QUEUES 6
// The descriptors that a partition has from the start: the streams.
#define STREAMS 3

// Opens a message queue, which it may create with some attributes.
static mqd_t create(const char *name, int flags, long maxmsg, long msgsize)
{
    struct mq_attr attr = {
        .mq_flags = O_NONBLOCK,
        .mq_maxmsg = maxmsg,
        .mq_msgsize = msgsize,
        .mq_curmsgs = WRONG_COUNT
    };

    return mq_open(name, flags | O_CREAT, MODE, &attr);
}

static void check_attributes(const char *name, mqd_t queue, long flags,
                             long maxmsg, long msgsize, long curmsgs)
{
    struct mq_attr attr = { UNCHANGED, UNCHANGED, UNCHANGED, UNCHANGED };

    check(name, mq_getattr(queue, &attr), 0);
    check("  mq_flags", attr.mq_flags, flags);
    check("  mq_maxmsg", attr.mq_maxmsg, maxmsg);
    check("  mq_msgsize", attr.mq_msgsize, msgsize);
    check("  mq_curmsgs", attr.mq_curmsgs, curmsgs);
}

static void check_open(const char *name, mqd_t queue)
{
    check(name, queue >= STREAMS, true);
}

static void test_creation(void)
{
    mqd_t again;

    errno = 0;
    check_error("SRQ_LIBC_MQ_002: it doesn't exist yet",
                mq_open(COMMANDS_NAME, O_RDWR), ENOENT);
    check_error("SRQ_LIBC_MQ_002: O_EXCL alone has no effect",
                mq_open(COMMANDS_NAME, O_RDWR | O_EXCL), ENOENT);
    check_error("SRQ_LIBC_MQ_003: a name that isn't in config.xml",
                mq_open(UNKNOWN_NAME, O_RDWR | O_CREAT, MODE, NO_ATTRIBUTES),
                EACCES);
    check_error("  without O_CREAT", mq_open(UNKNOWN_NAME, O_RDWR), ENOENT);
    check_error("SRQ_LIBC_MQ_003: a name without the slash",
                create(&COMMANDS_NAME[1], O_RDWR, 1, 1), EACCES);
    check_error("SRQ_LIBC_MQ_003: a name in capital letters",
                create("/COMMANDS", O_RDWR, 1, 1), EACCES);
    check_error("SRQ_LIBC_MQ_007: no access mode",
                create(COMMANDS_NAME, O_RDWR | O_WRONLY, 1, 1), EINVAL);

    check_error("SRQ_LIBC_MQ_005: no messages",
                create(COMMANDS_NAME, O_RDWR, 0, 1), EINVAL);
    check_error("SRQ_LIBC_MQ_005: a negative number of messages",
                create(COMMANDS_NAME, O_RDWR, -1, 1), EINVAL);
    check_error("SRQ_LIBC_MQ_005: messages of no bytes",
                create(COMMANDS_NAME, O_RDWR, 1, 0), EINVAL);
    check_error("SRQ_LIBC_MQ_005: a negative length",
                create(COMMANDS_NAME, O_RDWR, 1, -1), EINVAL);
    check_error("SRQ_LIBC_MQ_003: more messages than in config.xml",
                create(COMMANDS_NAME, O_RDWR, COMMANDS_COUNT + 1, 1), ENOSPC);
    check_error("SRQ_LIBC_MQ_003: longer messages than in config.xml",
                create(COMMANDS_NAME, O_RDWR, 1, (long) COMMANDS_SIZE + 1),
                ENOSPC);
    check_error("SRQ_LIBC_MQ_003: a very large number",
                create(COMMANDS_NAME, O_RDWR, LONG_MAX, 1), ENOSPC);
    check_error("  it still doesn't exist", mq_open(COMMANDS_NAME, O_RDWR),
                ENOENT);

    queues[COMMANDS] = mq_open(COMMANDS_NAME, O_RDWR | O_CREAT | O_EXCL, MODE,
                               NO_ATTRIBUTES);
    check("SRQ_LIBC_MQ_002: mq_open() creates it", queues[COMMANDS], STREAMS);
    check_attributes("SRQ_LIBC_MQ_005: without attributes, those of config.xml",
                     queues[COMMANDS], 0, COMMANDS_COUNT, COMMANDS_SIZE, 0);
    check_error("SRQ_LIBC_MQ_002: it exists",
                create(COMMANDS_NAME, O_RDWR | O_EXCL, 1, 1), EEXIST);
    again = create(COMMANDS_NAME, O_RDWR, 1, 1);
    check("SRQ_LIBC_MQ_007: another descriptor", again, STREAMS + 1);
    check_attributes("SRQ_LIBC_MQ_005: its attributes stay", again, 0,
                     COMMANDS_COUNT, COMMANDS_SIZE, 0);
    check_error("SRQ_LIBC_MQ_005: it exists, but the attributes are wrong",
                create(COMMANDS_NAME, O_RDWR, 0, 1), EINVAL);
    check_open("SRQ_LIBC_MQ_002: without O_CREAT",
               mq_open(COMMANDS_NAME, O_RDWR | O_EXCL));
    check("SRQ_LIBC_MQ_010: mq_send()", send_text(COMMANDS, "one", 1U), 0);
    check("SRQ_LIBC_MQ_002: the same queue",
          mq_receive(again, (char[COMMANDS_SIZE]) { 0 }, COMMANDS_SIZE, NULL),
          3);
}

static void test_permissions(void)
{
    char message[COMMANDS_SIZE];
    mqd_t sender;
    mqd_t receiver;

    // The bits of the others don't count.
    sender = mq_open(READ_NAME, O_WRONLY | O_CREAT,
                     S_IRUSR | S_IWGRP | S_IWOTH, NO_ATTRIBUTES);
    check_open("SRQ_LIBC_MQ_006: who creates it may do what it wants", sender);
    check("  mq_send()", mq_send(sender, "", 0U, 0U), 0);
    receiver = mq_open(READ_NAME, O_RDONLY);
    check_open("SRQ_LIBC_MQ_006: others may receive", receiver);
    check_error("SRQ_LIBC_MQ_006: but not send", mq_open(READ_NAME, O_WRONLY),
                EACCES);
    check_error("  nor both",
                mq_open(READ_NAME, O_RDWR | O_CREAT, MODE, NO_ATTRIBUTES),
                EACCES);
    check_error("SRQ_LIBC_MQ_007: mq_receive() with O_WRONLY",
                mq_receive(sender, message, sizeof(message), NULL), EBADF);
    check_error("SRQ_LIBC_MQ_007: mq_send() with O_RDONLY",
                mq_send(receiver, "", 0U, 0U), EBADF);
    check("SRQ_LIBC_MQ_007: mq_receive() with O_RDONLY",
          mq_receive(receiver, message, sizeof(message), NULL), 0);
    queues[READ] = receiver;

    queues[WRITE] = create(WRITE_NAME, O_RDWR, WRITE_COUNT, WRITE_SIZE);
    check_attributes("SRQ_LIBC_MQ_005: fewer and shorter messages",
                     queues[WRITE], 0, WRITE_COUNT, WRITE_SIZE, 0);
    check_error("  a longer one", send_text(WRITE, "four", 0U), EMSGSIZE);
}

// The same for a queue to which others may only send.
static void test_sending(void)
{
    const mqd_t both = mq_open("/single", O_RDWR | O_CREAT,
                               S_IWUSR | S_IRGRP | S_IROTH, NO_ATTRIBUTES);

    check_open("SRQ_LIBC_MQ_006: with the permission to send", both);
    check_error("SRQ_LIBC_MQ_006: others may not receive",
                mq_open("/single", O_RDONLY), EACCES);
    check_error("  nor both", mq_open("/single", O_RDWR), EACCES);
    check_open("SRQ_LIBC_MQ_006: but send", mq_open("/single", O_WRONLY));
    queues[SINGLE] = both;
}

static void test_flags(void)
{
    const mqd_t other = mq_open(COMMANDS_NAME, O_RDWR | O_NONBLOCK);
    struct mq_attr attr = {
        .mq_flags = O_NONBLOCK | O_CREAT,
        .mq_maxmsg = 1,
        .mq_msgsize = 1,
        .mq_curmsgs = WRONG_COUNT
    };
    struct mq_attr before = { UNCHANGED, UNCHANGED, UNCHANGED, UNCHANGED };

    check("  mq_send()", send_text(COMMANDS, "one", 1U), 0);
    check_attributes("SRQ_LIBC_MQ_008: mq_getattr(), O_NONBLOCK", other,
                     O_NONBLOCK, COMMANDS_COUNT, COMMANDS_SIZE, 1);
    check_attributes("SRQ_LIBC_MQ_007: only this descriptor has it",
                     queues[COMMANDS], 0, COMMANDS_COUNT, COMMANDS_SIZE, 1);
    check("SRQ_LIBC_MQ_009: mq_setattr()",
          mq_setattr(queues[COMMANDS], &attr, &before), 0);
    check("  mq_flags from before", before.mq_flags, 0);
    check("  mq_maxmsg", before.mq_maxmsg, COMMANDS_COUNT);
    check("  mq_msgsize", before.mq_msgsize, COMMANDS_SIZE);
    check("  mq_curmsgs", before.mq_curmsgs, 1);
    check_attributes("SRQ_LIBC_MQ_009: only O_NONBLOCK is set",
                     queues[COMMANDS], O_NONBLOCK, COMMANDS_COUNT,
                     COMMANDS_SIZE, 1);
    attr.mq_flags = O_CREAT;
    check("SRQ_LIBC_MQ_009: without the former ones",
          mq_setattr(queues[COMMANDS], &attr, NULL), 0);
    check_attributes("SRQ_LIBC_MQ_009: O_NONBLOCK is cleared", queues[COMMANDS],
                     0, COMMANDS_COUNT, COMMANDS_SIZE, 1);
    check_attributes("  the other descriptor is as before", other, O_NONBLOCK,
                     COMMANDS_COUNT, COMMANDS_SIZE, 1);
    attr.mq_flags = 0;
    check("SRQ_LIBC_MQ_009: one structure for both",
          mq_setattr(other, &attr, &attr), 0);
    check("  mq_flags from before", attr.mq_flags, O_NONBLOCK);
    check_attributes("  O_NONBLOCK is cleared", other, 0, COMMANDS_COUNT,
                     COMMANDS_SIZE, 1);
    check_message("  the message", COMMANDS, "one", 1U);
}

// Descriptors that aren't those of a message queue.
static void test_wrong_descriptors(void)
{
    static const mqd_t wrong[NO_QUEUES] = {
        -1, STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO, OPEN_MAX - 1, OPEN_MAX
    };
    const struct timespec limit = in(SECOND);
    char message[COMMANDS_SIZE] = "";
    struct mq_attr attr = { 0, 0, 0, 0 };

    for (int32_t i = 0; i < NO_QUEUES; i++) {
        (void) printf("     the descriptor %d:\n", wrong[i]);
        check_error("SRQ_LIBC_MQ_008: mq_getattr()",
                    mq_getattr(wrong[i], &attr), EBADF);
        check_error("SRQ_LIBC_MQ_009: mq_setattr()",
                    mq_setattr(wrong[i], &attr, &attr), EBADF);
        check_error("SRQ_LIBC_MQ_010: mq_send()",
                    mq_send(wrong[i], message, 1U, 0U), EBADF);
        check_error("SRQ_LIBC_MQ_017: mq_timedsend()",
                    mq_timedsend(wrong[i], message, 1U, 0U, &limit), EBADF);
        check_error("SRQ_LIBC_MQ_011: mq_receive()",
                    mq_receive(wrong[i], message, sizeof(message), NULL),
                    EBADF);
        check_error("SRQ_LIBC_MQ_018: mq_timedreceive()",
                    mq_timedreceive(wrong[i], message, sizeof(message), NULL,
                                    &limit), EBADF);
        check_error("SRQ_LIBC_MQ_019: mq_notify()",
                    mq_notify(wrong[i], &(struct sigevent) { 0 }), EBADF);
        check_error("SRQ_LIBC_MQ_024: mq_notify() with NULL",
                    mq_notify(wrong[i], NULL), EBADF);
        check_error("SRQ_LIBC_MQ_026: mq_close()", mq_close(wrong[i]), EBADF);
    }
    // Other functions don't take a message queue for something else.
    check_error("  recv() from a message queue",
                recv(queues[COMMANDS], message, sizeof(message), 0), ENOTSOCK);
    // MISRA C:2025 Rule 11.6 deviation: MAP_FAILED is a number as a pointer.
    check("  mmap() of a message queue",
          mmap(NULL, 1U, PROT_READ, MAP_SHARED, queues[COMMANDS], 0)
          == MAP_FAILED, true);
    check("  errno", errno, ENODEV);
    errno = 0;
}

void test_open(void)
{
    test_creation();
    test_permissions();
    test_sending();
    test_flags();
    queues[EVENTS] = mq_open("/events", O_RDWR | O_CREAT, MODE, NO_ATTRIBUTES);
    queues[LONG] = mq_open("/long", O_RDWR | O_CREAT, MODE, NO_ATTRIBUTES);
    queues[DEEP] = mq_open("/deep", O_RDWR | O_CREAT, MODE, NO_ATTRIBUTES);
    check_open("  mq_open(), the last one", queues[DEEP]);
    test_wrong_descriptors();
}

void test_descriptors(void)
{
    mqd_t last = queues[DEEP];
    mqd_t next = mq_open(COMMANDS_NAME, O_RDWR);

    while (next >= 0) {
        check("SRQ_LIBC_MQ_007: the next descriptor", next > last, true);
        last = next;
        next = mq_open(COMMANDS_NAME, O_RDWR);
    }
    check_error("SRQ_LIBC_MQ_002: no descriptor is left", next, EMFILE);
    check("  the last one", last, OPEN_MAX - 1);
    check("SRQ_LIBC_ERRNO_003: no error, errno is as before",
          send_text(COMMANDS, "end", 0U) + errno, 0);
}
