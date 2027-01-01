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

/*
	The checks of mq_close() and mq_unlink(), with the message queue
	/temporary. queues[ONE] and queues[OTHER] are two descriptors of it.
*/

/*
	MISRA C:2025 Rule 19.2 deviation (this file): the value of an event is a
	union in the standard.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): a message
	queue sends a signal of <signal.h>, and the time limits are those of
	<time.h>.
*/

#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <arinc653/types.h>
#include <arinc653/time.h>
#include "queues.h"

#define NAME "/temporary"
// Shorter messages than in config.xml, for a queue that is created again.
#define SHORT_SIZE 4
// The signals of two registrations.
#define FIRST_SIGNAL SIGRTMIN
#define SECOND_SIGNAL (SIGRTMIN + 1)
// The highest priority of a message.
#define URGENT 31U

// Opens /temporary, which exists.
static mqd_t open_again(int flags)
{
    return mq_open(NAME, flags);
}

// Creates /temporary, which must not exist, as config.xml says.
static mqd_t create_new(void)
{
    return mq_open(NAME, O_RDWR | O_CREAT | O_EXCL, MODE, NO_ATTRIBUTES);
}

// Creates it with two descriptors.
static void create_both(void)
{
    queues[ONE] = create_new();
    queues[OTHER] = open_again(O_RDWR);
    check("  two descriptors of a new queue",
          (queues[ONE] >= 0) && (queues[OTHER] > queues[ONE]), true);
    check_count("  which is empty", OTHER, 0);
}

static void close_queue(const char *name, int32_t queue)
{
    check(name, mq_close(queues[queue]), 0);
}

// Closes it and removes it.
static void remove_both(void)
{
    close_queue("  mq_close(), the first descriptor", ONE);
    close_queue("  mq_close(), the second one", OTHER);
    check("  mq_unlink()", mq_unlink(NAME), 0);
}

// Lets /temporary send a signal to the partition.
static int want_signal(int32_t queue, int signo)
{
    const struct sigevent event = {
        .sigev_notify = SIGEV_SIGNAL,
        .sigev_signo = signo
    };

    return mq_notify(queues[queue], &event);
}

// Takes one of the two signals, and returns its number, or -1.
static int take_signal(void)
{
    const sigset_t both = set_of(FIRST_SIGNAL) | set_of(SECOND_SIGNAL);
    const struct timespec at_once = { .tv_sec = 0, .tv_nsec = 0 };
    const int found = sigtimedwait(&both, NULL, &at_once);

    errno = 0;
    return found;
}

static void test_descriptor(void)
{
    struct mq_attr attr;
    char message[TEXT_BYTES];

    create_both();
    check("  mq_send()", send_text(ONE, "one", 0U), 0);
    close_queue("SRQ_LIBC_MQ_026: mq_close()", ONE);
    check_error("SRQ_LIBC_MQ_026: it is no descriptor any more",
                mq_getattr(queues[ONE], &attr), EBADF);
    check_error("  mq_send()", send_text(ONE, "two", 0U), EBADF);
    check_error("  mq_receive()", mq_receive(queues[ONE], message,
                                             sizeof(message), NULL), EBADF);
    check_error("  mq_notify()", want_signal(ONE, FIRST_SIGNAL), EBADF);
    check_error("SRQ_LIBC_MQ_026: a second time", mq_close(queues[ONE]),
                EBADF);
    check_count("SRQ_LIBC_MQ_026: the other descriptor is as before", OTHER,
                1);

    // The next one gets the number, and nothing else of it.
    check("SRQ_LIBC_MQ_026: the number is free",
          open_again(O_RDONLY | O_NONBLOCK), queues[ONE]);
    check_error("  for another access", send_text(ONE, "two", 0U), EBADF);
    close_queue("  mq_close()", ONE);
    close_queue("  mq_close(), the last descriptor", OTHER);
    queues[OTHER] = open_again(O_RDWR);
    check("SRQ_LIBC_MQ_026: the queue still exists", queues[OTHER],
          queues[ONE]);
    check_message("SRQ_LIBC_MQ_026: with its message", OTHER, "one", 0U);
    close_queue("  mq_close()", OTHER);
    check("SRQ_LIBC_MQ_029: mq_unlink()", mq_unlink(NAME), 0);
}

static void check_missing(const char *name)
{
    check_error(name, open_again(O_RDWR), ENOENT);
}

static void check_no_room(const char *name, int flags)
{
    check_error(name, mq_open(NAME, O_RDWR | O_CREAT | flags, MODE,
                              NO_ATTRIBUTES), ENOSPC);
}

static void test_removal(void)
{
    struct mq_attr attr = {
        .mq_maxmsg = TEMPORARY_COUNT,
        .mq_msgsize = SHORT_SIZE
    };

    check_missing("SRQ_LIBC_MQ_029: mq_unlink() has removed it");
    check_error("SRQ_LIBC_MQ_029: it doesn't exist any more", mq_unlink(NAME),
                ENOENT);
    check_error("SRQ_LIBC_MQ_029: a name that isn't in config.xml",
                mq_unlink("/unknown"), ENOENT);

    create_both();
    check("  mq_send()", send_text(ONE, "old 1", URGENT), 0);
    check("  mq_send()", send_text(ONE, "old 2", URGENT), 0);
    check("SRQ_LIBC_MQ_030: mq_unlink(), it is open", mq_unlink(NAME), 0);
    check_missing("SRQ_LIBC_MQ_029: mq_open() doesn't find it");
    check_error("SRQ_LIBC_MQ_029: nor mq_unlink()", mq_unlink(NAME), ENOENT);
    check_no_room("SRQ_LIBC_MQ_030: its memory is still used", 0);
    check_no_room("  with O_EXCL", O_EXCL);
    check_message("SRQ_LIBC_MQ_030: its messages are there", OTHER, "old 1",
                  URGENT);
    check("SRQ_LIBC_MQ_030: mq_send()", send_text(OTHER, "old 3", URGENT), 0);
    check("  mq_notify()", want_signal(ONE, FIRST_SIGNAL), 0);
    close_queue("  mq_close(), not the last descriptor", OTHER);
    check_no_room("SRQ_LIBC_MQ_030: its memory is still used", 0);
    check_message("  mq_receive()", ONE, "old 2", URGENT);
    check_message("  mq_receive()", ONE, "old 3", URGENT);
    check("  mq_send()", send_text(ONE, "old 4", URGENT), 0);
    check("SRQ_LIBC_MQ_030: the partition is still told", take_signal(),
          FIRST_SIGNAL);
    check("  mq_send()", send_text(ONE, "old 5", URGENT), 0);
    close_queue("  mq_close(), the last descriptor", ONE);
    check_missing("SRQ_LIBC_MQ_029: it still doesn't exist");

    // The new queue has nothing of the old one, which was full.
    queues[ONE] = mq_open(NAME, O_RDWR | O_CREAT | O_EXCL | O_NONBLOCK, MODE,
                            &attr);
    check("SRQ_LIBC_MQ_030: then mq_open() creates a new one",
          mq_getattr(queues[ONE], &attr), 0);
    check("  mq_maxmsg", attr.mq_maxmsg, TEMPORARY_COUNT);
    check("  mq_msgsize", attr.mq_msgsize, SHORT_SIZE);
    check("SRQ_LIBC_MQ_002: without messages", attr.mq_curmsgs, 0);
    check("  mq_send()", send_text(ONE, "new1", 1U), 0);
    check("  mq_send()", send_text(ONE, "new2", 0U), 0);
    check_error("  it is full", send_text(ONE, "new3", 0U), EAGAIN);
    check_message("  mq_receive()", ONE, "new1", 1U);
    check_message("  mq_receive()", ONE, "new2", 0U);
    close_queue("  mq_close()", ONE);
    check("  mq_unlink()", mq_unlink(NAME), 0);
}

static void test_registration(void)
{
    create_both();
    check("  mq_notify()", want_signal(ONE, FIRST_SIGNAL), 0);
    close_queue("  mq_close(), the other descriptor", OTHER);
    queues[OTHER] = open_again(O_RDWR);
    check_error("SRQ_LIBC_MQ_027: the partition is still registered",
                want_signal(OTHER, SECOND_SIGNAL), EBUSY);
    close_queue("  mq_close(), that of mq_notify()", ONE);
    check_error("SRQ_LIBC_MQ_027: now it isn't any more",
                mq_notify(queues[OTHER], NULL), EINVAL);
    check("  mq_send()", send_text(OTHER, "one", 0U), 0);
    check("SRQ_LIBC_MQ_027: there is no signal", take_signal(), -1);
    check_message("  mq_receive()", OTHER, "one", 0U);

    // The last mq_notify() counts, not an earlier one.
    queues[ONE] = open_again(O_RDWR);
    check("  mq_notify()", want_signal(ONE, FIRST_SIGNAL), 0);
    check("  mq_notify() with NULL", mq_notify(queues[ONE], NULL), 0);
    check("  mq_notify(), the other descriptor",
          want_signal(OTHER, SECOND_SIGNAL), 0);
    close_queue("  mq_close(), that of the first mq_notify()", ONE);
    check("  mq_send()", send_text(OTHER, "two", 0U), 0);

    // The signal is on its way when the descriptor is closed.
    queues[ONE] = open_again(O_RDWR);
    close_queue("  mq_close(), that of the second one", OTHER);
    check_error("SRQ_LIBC_MQ_025: nobody has got the signal yet",
                want_signal(ONE, FIRST_SIGNAL), EBUSY);
    check("SRQ_LIBC_MQ_027: mq_close() doesn't take it back", take_signal(),
          SECOND_SIGNAL);
    check("  mq_notify()", want_signal(ONE, FIRST_SIGNAL), 0);
    check_message("  mq_receive()", ONE, "two", 0U);
    queues[OTHER] = open_again(O_RDWR);
    remove_both();
}

static void test_receivers(void)
{
    worker_t *a = worker_of('A');

    create_both();
    start('A', HIGH, "7r");
    start('B', HIGH, "8r");
    check_log("  A and B wait", "");
    close_queue("  mq_close(), the descriptor of A", ONE);
    check_log("SRQ_LIBC_MQ_028: the wait of A ends", "Ar:EBADF");
    check("  mq_send()", send_text(OTHER, "one", 0U), 0);
    check_log("SRQ_LIBC_MQ_028: that of B goes on", "Br=one/0");

    queues[ONE] = open_again(O_RDWR);
    a->limit = in(SECOND);
    start('A', HIGH, "7q");
    close_queue("  mq_close()", ONE);
    check_log("SRQ_LIBC_MQ_028: also with a time limit", "Aq:EBADF");

    // A has the message, but can't run before the descriptor is closed.
    queues[ONE] = open_again(O_RDWR);
    start('A', LOW, "7r");
    settle();
    check("  mq_send()", send_text(OTHER, "two", 0U), 0);
    close_queue("  mq_close(), A has got a message", ONE);
    settle();
    check_log("SRQ_LIBC_MQ_028: it keeps this", "Ar=two/0");

    // The same with the time limit of A.
    queues[ONE] = open_again(O_RDWR);
    a->limit = in(MILLISECOND);
    start('A', HIGH, "7q");
    (void) pthread_setschedprio(a->id, LOW);
    compute_until(now() + (2 * MILLISECOND));
    close_queue("  mq_close(), the time of A is over", ONE);
    check("  mq_send()", send_text(OTHER, "three", 0U), 0);
    settle();
    check_log("SRQ_LIBC_MQ_028: its wait has ended already", "Aq:ETIMEDOUT");
    check_message("  nobody else waits", OTHER, "three", 0U);
    queues[ONE] = open_again(O_RDWR);
    remove_both();
}

static void test_senders(void)
{
    create_both();
    check("  mq_send()", send_text(ONE, "first", 0U), 0);
    check("  mq_send()", send_text(ONE, "second", 0U), 0);
    start_send('A', HIGH, "7s", "lost", 0U);
    start_send('B', HIGH, "8s", "third", 0U);
    check_log("  A and B wait", "");
    close_queue("  mq_close(), the descriptor of A", ONE);
    check_log("SRQ_LIBC_MQ_028: the wait of A ends", "As:EBADF");
    check_message("  mq_receive()", OTHER, "first", 0U);
    check_log("SRQ_LIBC_MQ_028: that of B goes on", "Bs");
    check_message("  mq_receive()", OTHER, "second", 0U);
    check_message("  mq_receive()", OTHER, "third", 0U);
    check_count("SRQ_LIBC_MQ_028: the message of A hasn't come", OTHER, 0);
    queues[ONE] = open_again(O_RDWR);
    remove_both();
}

// Threads wait at a queue that has been removed when it is closed.
static void test_last_waits(void)
{
    create_both();
    close_queue("  mq_close()", OTHER);
    start('A', LOW, "7r");
    settle();
    check("  mq_unlink()", mq_unlink(NAME), 0);
    close_queue("  mq_close(), the last descriptor", ONE);

    // A hasn't run since. The new queue has the same memory and descriptor.
    queues[OTHER] = create_new();
    check("SRQ_LIBC_MQ_030: a new queue", queues[OTHER], queues[ONE]);
    check("  mq_send()", send_text(OTHER, "new", 0U), 0);
    settle();
    check_log("SRQ_LIBC_MQ_028: the wait of A has ended", "Ar:EBADF");
    check_message("  the message is for others", OTHER, "new", 0U);
    queues[ONE] = open_again(O_RDWR);
    remove_both();
}

// The function for SIGEV_THREAD, which no message calls.
static void ignore(union sigval value)
{
    (void) value;
    note("called");
}

/*
	main() closes a descriptor while A registers the partition with it, at
	another moment of this each time. Then it must not be registered, and it
	can be registered again at once.
*/
static void test_both(void)
{
    const struct sigevent nothing = { .sigev_notify = SIGEV_NONE };
    worker_t *a = worker_of('A');
    int32_t registered = 0;
    int32_t refused = 0;
    int32_t wrong = 0;

    a->event = (struct sigevent) {
        .sigev_notify = SIGEV_THREAD,
        .sigev_notify_function = ignore
    };
    for (int64_t i = 0; i < MOMENTS; i++) {
        RETURN_CODE_TYPE ret;

        queues[ONE] = mq_open("/events", O_RDWR);
        a->result = UNCHANGED;
        start('A', LOW, "7m");
        TIMED_WAIT(i * MOMENT, &ret);
        if (mq_close(queues[ONE]) != 0) {
            wrong++;
        }
        settle();
        if (a->result == 0) {
            registered++;
        } else {
            refused++;
        }
        if (mq_notify(queues[EVENTS], &nothing) != 0) {
            wrong++;
        }
        (void) mq_notify(queues[EVENTS], NULL);
    }
    errno = 0;
    check("SRQ_LIBC_MQ_027: the partition is never registered", wrong, 0);
    check("  sometimes A is earlier", registered > 0, true);
    check("  sometimes main()", refused > 0, true);
    check_log("  no function is called", "");
}

void test_close(void)
{
    test_descriptor();
    test_removal();
    test_registration();
    test_receivers();
    test_senders();
    test_last_waits();
    test_both();
}
