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
 * Modified by Kirill Brazhnikov, 2027-01-01: test_probe() asks what would
 * become of a message, and test_all() waits for a message and for room at once.
 */

/*
	Test of sockets, partition P1: the messages that the kernel carries,
	with its system calls. First P1 alone: it opens its ports and sends
	messages to itself, until a port is full, and its threads wait for
	messages. Then with P2, which does what P1 asks for with a message (see
	its messages.c).

	While P1 waits for an answer of P2, none of its threads runs: only the
	message can wake it.

	MISRA C:2025 Rule 11.5 and Rule 11.6 deviation (this file): the test
	gives the kernel wrong addresses, and a thread gets its argument as a
	pointer to void.

	MISRA C:2025 Rule 21.10 deviation (this file): <time.h> has the clocks
	and nanosleep() of POSIX.

	MISRA C:2025 Rule 21.14 and Rule 21.16 deviation (this file): memcmp()
	compares the bytes of messages, which are no strings.
*/

#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <string.h>
#include <time.h>
#include <arinc653/time.h>
#include "../../sockets.h"

// The sizes of the ports of P1, as in its config.xml.
#define NAV_SIZE 256U
#define NAV_COUNT 8U
#define GROUP_SIZE 64U
#define GROUP_COUNT 4U
#define PORTS 3U
// More than a port can be.
#define PORT_TOO_LARGE 65536U
// An address that no host has.
#define ADDRESS_NOBODY 0x0a000002U
// No address of the partition.
#define WRONG_POINTER ((void *) 8U)
// What the buffers have before a message comes.
#define FILL 0x55
// How long a wait takes that nobody ends, and how long P1 waits for P2 at most
// until it asks again.
#define SECOND 1000000000LL
#define MILLISECOND 1000000LL
#define SHORT_TIME (20LL * MILLISECOND)
#define PATIENCE (100LL * MILLISECOND)
// How many messages the command f sends.
#define FILL_COUNT 3U
#define THREADS 3U
// How many messages the command w sends.
#define WAIT_COUNT 6U

// A thread that waits for a message.
typedef struct {
    pthread_t thread;
    uint32_t id;
    int32_t result;
    char data[SMALL_SIZE];
} waiter_t;

// The texts of numbered messages: the first bytes of it.
static const char letters[] = "0123456789abcdef";

static msection_t section;
static uint32_t nav;
static uint32_t small;
static uint32_t group;
static volatile uint32_t finished;

static pok_time_t now(void)
{
    struct timespec reading;

    (void) clock_gettime(CLOCK_MONOTONIC, &reading);
    return ((pok_time_t) reading.tv_sec * SECOND) + reading.tv_nsec;
}

static uint32_t open_port(const char *name, uint32_t number, uint32_t size,
                          uint32_t count)
{
    jet_socket_status_t status = { .id = UINT_MAX };

    check(name, jet_socket_open(number, &status), EOK);
    check("  its number", status.number, number);
    check("  the longest message", status.max_message_size, size);
    check("  the most messages", status.max_nb_message, count);
    return status.id;
}

// Receives without waiting.
static int32_t receive(uint32_t id, void *data, size_t size, uint32_t flags,
                       jet_socket_message_t *message)
{
    (void) memset(data, FILL, size);
    return jet_socket_receive(id, data, size, flags, message);
}

static void test_open(void)
{
    jet_socket_status_t status = { .id = UINT_MAX };

    check("SRQ_JET_IPC_024: a port that isn't in config.xml",
          jet_socket_open(PORT_NONE, &status), EACCES);
    check("  a port of P2", jet_socket_open(PORT_DISPLAY, &status), EACCES);
    check("  no port at all", jet_socket_open(PORT_TOO_LARGE + PORT_NAV,
                                              &status), EACCES);
    check("  a wrong pointer", jet_socket_open(PORT_NAV, WRONG_POINTER),
          EFAULT);
    check("SRQ_JET_IPC_024: no port is open yet", jet_socket_close(0U), EBADF);
    check("  nor is the status written", status.id, UINT_MAX);
    small = open_port("SRQ_JET_IPC_024: any port", PORT_SMALL, SMALL_SIZE,
                      SMALL_COUNT);
    check("  it is open", jet_socket_open(PORT_SMALL, &status), EADDRINUSE);
    check("SRQ_JET_IPC_024: 0 takes a free port", jet_socket_open(0U, &status),
          EOK);
    check("  the first one", status.number, PORT_NAV);
    nav = status.id;
    check("SRQ_JET_IPC_024: 0 again, the first port is open now",
          jet_socket_open(0U, &status), EOK);
    check("  the last one", status.number, PORT_GROUP);
    group = status.id;
    check("SRQ_JET_IPC_024: no port is free", jet_socket_open(0U, &status),
          EADDRINUSE);
    check("SRQ_JET_IPC_024: close it", jet_socket_close(group), EOK);
    check("  twice", jet_socket_close(group), EBADF);
    check("  a wrong number", jet_socket_close(PORTS), EBADF);
    check("  the largest number", jet_socket_close(UINT_MAX), EBADF);
    group = open_port("SRQ_JET_IPC_024: open it again", PORT_GROUP, GROUP_SIZE,
                      GROUP_COUNT);
}

static void check_sender(const jet_socket_message_t *message, uint32_t size,
                         uint32_t address, uint32_t port)
{
    check("  its size", message->size, size);
    check("  the address of its sender", message->address, address);
    check("  the port of its sender", message->port, port);
}

// Messages to P1 itself, one at a time.
static void test_self(void)
{
    char data[NAV_SIZE + 1U];
    char text[NAV_SIZE + 1U];
    jet_socket_message_t message;

    for (uint32_t i = 0U; i < sizeof(text); i++) {
        text[i] = (char) i;
    }
    check("SRQ_JET_IPC_025: to 127.0.0.1",
          send_message(ADDRESS_SELF, PORT_NAV, PORT_SMALL, "hello", 5U), EOK);
    check("  it is there", receive(nav, data, sizeof(data), 0U, &message), EOK);
    check("  its text", memcmp(data, "hello", 5U), 0);
    check("  nothing behind it", data[5], FILL);
    check_sender(&message, 5U, ADDRESS_SELF, PORT_SMALL);
    check("  only once", receive(nav, data, sizeof(data), 0U, &message),
          EAGAIN);
    check("SRQ_JET_IPC_025: to the own address, as long as possible",
          send_message(ADDRESS_P1, PORT_NAV, 0U, text, NAV_SIZE), EOK);
    check("  it is there", receive(nav, data, sizeof(data), 0U, &message), EOK);
    check("  its bytes", memcmp(data, text, NAV_SIZE), 0);
    check("  nothing behind it", data[NAV_SIZE], FILL);
    check_sender(&message, NAV_SIZE, ADDRESS_P1, 0U);
    check("SRQ_JET_IPC_025: nothing in it",
          send_message(ADDRESS_P1, PORT_NAV, PORT_NAV, NULL, 0U), EOK);
    check("  it is there", receive(nav, data, sizeof(data), 0U, &message), EOK);
    check("  nothing is written", data[0], FILL);
    check_sender(&message, 0U, ADDRESS_P1, PORT_NAV);
    (void) send_message(ADDRESS_P1, PORT_NAV, PORT_NAV, "a", 1U);
    check("SRQ_JET_IPC_025: no room for any byte",
          jet_socket_receive(nav, NULL, 0U, 0U, &message), EOK);
    check("  the size of the message", message.size, 1U);
    check("SRQ_JET_IPC_025: look at it",
          send_message(ADDRESS_P1, PORT_NAV, PORT_NAV, text, 9U), EOK);
    check("  it is there",
          receive(nav, data, sizeof(data), JET_SOCKET_PEEK, &message), EOK);
    check("  its bytes", memcmp(data, text, 9U), 0);
    (void) memset(data, FILL, sizeof(data));
    check("  a buffer that is too small", receive(nav, data, 4U, 0U, &message),
          EOK);
    check("  the bytes that have room", memcmp(data, text, 4U), 0);
    check("  nothing behind it", data[4], FILL);
    check("  the size of the whole message", message.size, 9U);
    check("  the rest is gone", receive(nav, data, 4U, 0U, &message), EAGAIN);
}

static void test_errors(void)
{
    const jet_socket_route_t route = { .address = ADDRESS_P1,
                                       .port = PORT_NAV };
    char data[NAV_SIZE + 1U] = "";
    jet_socket_message_t message;

    check("SRQ_JET_IPC_026: a message that is too long",
          send_message(ADDRESS_P1, PORT_NAV, 0U, data, NAV_SIZE + 1U),
          EMSGSIZE);
    check("  longer than any message",
          send_message(ADDRESS_P1, PORT_NAV, 0U, &section, SIZE_TOO_LARGE),
          EMSGSIZE);
    check("  nobody looks at its bytes",
          send_message(ADDRESS_P1, PORT_NAV, 0U, WRONG_POINTER,
                       SIZE_TOO_LARGE), EMSGSIZE);
    check("  a size of more than 32 bits",
          send_message(ADDRESS_P1, PORT_NAV, 0U, data,
                       (size_t) UINT32_MAX + 2U), EMSGSIZE);
    check("  too long for P2",
          send_message(ADDRESS_P2, PORT_DISPLAY, 0U, data, DISPLAY_SIZE + 1U),
          EMSGSIZE);
    check("SRQ_JET_IPC_027: a port of P1 that isn't in config.xml",
          send_message(ADDRESS_P1, PORT_NONE, 0U, data, 1U), EACCES);
    check("  the port 0", send_message(ADDRESS_P1, 0U, 0U, data, 1U), EACCES);
    check("  at 127.0.0.1", send_message(ADDRESS_SELF, 0U, 0U, data, 1U),
          EACCES);
    check("  a port of P2 that P1 may not use",
          send_message(ADDRESS_P2, PORT_GROUP, 0U, data, 1U), EACCES);
    check("  a port of the group",
          send_message(ADDRESS_GROUP, PORT_DISPLAY, 0U, data, 1U), EACCES);
    check("  nobody", send_message(ADDRESS_NOBODY, PORT_DISPLAY, 0U, data, 1U),
          EACCES);
    check("  the address 0", send_message(0U, PORT_NAV, 0U, data, 1U), EACCES);
    check("SRQ_JET_IPC_025: a wrong own port",
          send_message(ADDRESS_P1, PORT_NAV, PORT_DISPLAY, data, 1U), EINVAL);
    check("  no message has come", receive(nav, data, 1U, 0U, &message),
          EAGAIN);
    check("SRQ_JET_IPC_025: wrong pointers: the message",
          send_message(ADDRESS_P1, PORT_NAV, 0U, WRONG_POINTER, 1U), EFAULT);
    check("  where it goes", jet_socket_send(data, 1U, WRONG_POINTER), EFAULT);
    check("  the buffer", jet_socket_receive(nav, WRONG_POINTER, 1U, 0U,
                                             &message), EFAULT);
    check("  what belongs to it", jet_socket_receive(nav, data, 1U, 0U,
                                                     WRONG_POINTER), EFAULT);
    check("SRQ_JET_IPC_025: a wrong number of a port",
          jet_socket_receive(PORTS, data, 1U, 0U, &message), EBADF);
    check("  the largest one",
          jet_socket_receive(UINT_MAX, data, 1U, 0U, &message), EBADF);
    check("  the message is right again", jet_socket_send(data, 1U, &route),
          EOK);
    check("  it is there", receive(nav, data, 1U, 0U, &message), EOK);
}

// A port that is full, with its ring of messages at each place.
static void test_full(void)
{
    const pok_time_t past = 0;
    char data[SMALL_SIZE];
    jet_socket_message_t message;
    uint32_t next = 0U;
    int32_t wrong = 0;

    for (uint32_t i = 0U; i < (2U * SMALL_COUNT) + 1U; i++) {
        for (uint32_t j = 0U; j < SMALL_COUNT; j++) {
            if (send_message(ADDRESS_P1, PORT_SMALL, 0U, &letters[next + j],
                             j + 1U) != EOK) {
                wrong++;
            }
        }
        if (send_message(ADDRESS_P1, PORT_SMALL, 0U, "y", 1U) != ENOBUFS) {
            wrong++;
        }
        for (uint32_t j = 0U; j < SMALL_COUNT; j++) {
            if ((receive(small, data, sizeof(data), 0U, &message) != EOK)
                || (message.size != (j + 1U))
                || (data[0] != letters[next + j])) {
                wrong++;
            }
        }
        // One more, so that the next turn begins at another place.
        if ((send_message(ADDRESS_P1, PORT_SMALL, 0U, "x", 1U) != EOK)
            || (receive(small, data, sizeof(data), 0U, &message) != EOK)
            || (data[0] != 'x')) {
            wrong++;
        }
        next += SMALL_COUNT;
    }
    check("SRQ_JET_IPC_026: a full port gives ENOBUFS, and loses nothing",
          wrong, 0);
    check("SRQ_JET_IPC_028: two messages",
          send_message(ADDRESS_P1, PORT_SMALL, 0U, "1", 1U), EOK);
    check("  the second", send_message(ADDRESS_P1, PORT_SMALL, 0U, "2", 1U),
          EOK);
    check("  the port is closed", jet_socket_close(small), EOK);
    check("  a message is lost",
          send_message(ADDRESS_P1, PORT_SMALL, 0U, "3", 1U), EOK);
    check("  one that is too long is still an error",
          send_message(ADDRESS_P1, PORT_SMALL, 0U, "", SMALL_SIZE + 1U),
          EMSGSIZE);
    check("  a closed port is no own port",
          send_message(ADDRESS_P1, PORT_NAV, PORT_SMALL, "", 1U), EINVAL);
    check("  the port 0 isn't the closed one",
          send_message(ADDRESS_P1, 0U, 0U, "", 1U), EACCES);
    check("  nothing can be received", receive(small, data, 1U, 0U, &message),
          EBADF);
    msection_enter(&section);
    check("  nobody can wait for it",
          wait_for_ports(&section, 1U << small, &past), EBADF);
    msection_leave(&section);
    small = open_port("SRQ_JET_IPC_028: open again", PORT_SMALL, SMALL_SIZE,
                      SMALL_COUNT);
    check("  nothing is there", receive(small, data, 1U, 0U, &message), EAGAIN);
}

static int32_t send_to_group(uint32_t flags, const void *data, size_t size)
{
    const jet_socket_route_t route = { .address = ADDRESS_GROUP,
                                       .port = PORT_GROUP,
                                       .own_port = PORT_NAV, .flags = flags };

    return jet_socket_send(data, size, &route);
}

// The multicast group, as long as P2 isn't in it.
static void test_group(void)
{
    const jet_socket_route_t to_group = { .address = ADDRESS_GROUP,
                                          .port = PORT_GROUP };
    const pok_time_t never = POK_TIME_INFINITY;
    char data[GROUP_SIZE + 1U] = "";
    jet_socket_message_t message;

    check("SRQ_JET_IPC_029: nobody is in the group", send_to_group(0U, "1", 1U),
          EOK);
    check("  P1 gets nothing", receive(group, data, 1U, 0U, &message), EAGAIN);
    check("SRQ_JET_IPC_029: a group that isn't in config.xml",
          jet_socket_join(group, ADDRESS_GROUP + 1U, TRUE), EACCES);
    check("  a host that is a partition",
          jet_socket_join(group, ADDRESS_P2, TRUE), EACCES);
    check("  a wrong port", jet_socket_join(PORTS, ADDRESS_GROUP, TRUE), EBADF);
    check("  leave it before", jet_socket_join(group, ADDRESS_GROUP, FALSE),
          EADDRNOTAVAIL);
    check("SRQ_JET_IPC_029: join it",
          jet_socket_join(group, ADDRESS_GROUP, TRUE), EOK);
    check("  twice", jet_socket_join(group, ADDRESS_GROUP, TRUE), EADDRINUSE);
    check("  a message", send_to_group(0U, "22", 2U), EOK);
    check("  P1 gets it", receive(group, data, 2U, 0U, &message), EOK);
    check_sender(&message, 2U, ADDRESS_P1, PORT_NAV);
    check("SRQ_JET_IPC_029: not to P1 itself",
          send_to_group(JET_SOCKET_NOT_TO_SELF, "3", 1U), EOK);
    check("  P1 gets nothing", receive(group, data, 1U, 0U, &message), EAGAIN);
    check("SRQ_JET_IPC_029: only to P1 itself",
          send_to_group(JET_SOCKET_NOT_TO_OTHERS, "4", 1U), EOK);
    check("  P1 gets it", receive(group, data, 1U, 0U, &message), EOK);
    check("  a message that is too long",
          send_to_group(0U, data, GROUP_SIZE + 1U), EMSGSIZE);
    for (uint32_t i = 0U; i < GROUP_COUNT; i++) {
        (void) send_to_group(0U, "5", 1U);
    }
    msection_enter(&section);
    check("SRQ_JET_IPC_031: nobody waits for the members of a group",
          wait_for_route(&section, &to_group, 1U, &never), EOK);
    msection_leave(&section);
    check("SRQ_JET_IPC_029: no room: the message is lost for this member",
          send_to_group(0U, "6", 1U), EOK);
    for (uint32_t i = 0U; i < GROUP_COUNT; i++) {
        (void) receive(group, data, 1U, 0U, &message);
    }
    check("  the last one that had room", data[0], '5');
    check("  no other", receive(group, data, 1U, 0U, &message), EAGAIN);
    check("SRQ_JET_IPC_029: leave it",
          jet_socket_join(group, ADDRESS_GROUP, FALSE), EOK);
    check("  a message", send_to_group(0U, "7", 1U), EOK);
    check("  P1 gets nothing", receive(group, data, 1U, 0U, &message), EAGAIN);
    (void) jet_socket_join(group, ADDRESS_GROUP, TRUE);
    (void) jet_socket_close(group);
    group = open_port("SRQ_JET_IPC_029: a closed port leaves it", PORT_GROUP,
                      GROUP_SIZE, GROUP_COUNT);
    (void) send_to_group(0U, "8", 1U);
    check("  P1 gets nothing", receive(group, data, 1U, 0U, &message), EAGAIN);
}

static void *wait_for_message(void *argument)
{
    waiter_t *waiter = argument;
    jet_socket_message_t message;

    waiter->result = receive_message(&section, waiter->id, waiter->data,
                                     sizeof(waiter->data), &message,
                                     POK_TIME_INFINITY);
    finished++;
    return NULL;
}

static void sleep_short(void)
{
    const struct timespec interval = { .tv_nsec = SHORT_TIME };

    (void) nanosleep(&interval, NULL);
}

// Waits until so many threads have finished.
static void wait_for_threads(uint32_t count)
{
    while (finished < count) {
        sleep_short();
    }
}

static void test_wait_errors(void)
{
    const pok_time_t past = 0;
    const pok_time_t start = now();
    const pok_time_t limit = start + SHORT_TIME;
    jet_socket_message_t message;
    char letter;

    msection_enter(&section);
    check("SRQ_JET_IPC_030: wait for nothing: until the limit",
          wait_for_ports(&section, 0U, &past), ETIMEDOUT);
    check("  at a port that there isn't",
          wait_for_ports(&section, 1U << PORTS, &limit), EBADF);
    check("  at the last one of 32",
          wait_for_ports(&section, 0x80000001U, &limit), EBADF);
    check("  a wrong pointer", wait_for_ports(&section, 1U << nav,
                                              WRONG_POINTER), EFAULT);
    check("  no message: until a time that is over",
          wait_for_ports(&section, 1U << nav, &past), ETIMEDOUT);
    check("SRQ_JET_IPC_030: until the limit",
          wait_for_ports(&section, (1U << nav) | (1U << small), &limit),
          ETIMEDOUT);
    check("  not before", now() >= limit, 1);
    (void) send_message(ADDRESS_P1, PORT_SMALL, 0U, "1", 1U);
    check("SRQ_JET_IPC_030: a message is there: no wait",
          wait_for_ports(&section, (1U << nav) | (1U << small), &past), EOK);
    check("  at another port",
          wait_for_ports(&section, 1U << nav, &past), ETIMEDOUT);
    msection_leave(&section);
    check("  take it", receive(small, &letter, 1U, 0U, &message), EOK);
}

/*
	Two threads wait at the small port and one at the port of the group. The
	first message wakes both, and one of them waits again.
*/
static void test_threads(void)
{
    waiter_t waiters[THREADS] = { { .id = small }, { .id = small },
                                  { .id = group } };

    finished = 0U;
    for (uint32_t i = 0U; i < THREADS; i++) {
        (void) pthread_create(&waiters[i].thread, NULL, &wait_for_message,
                              &waiters[i]);
    }
    sleep_short();
    check("SRQ_JET_IPC_030: three threads wait", finished, 0);
    check("  a message for two of them",
          send_message(ADDRESS_P1, PORT_SMALL, 0U, "1", 1U), EOK);
    sleep_short();
    check("  one of them has it", finished, 1);
    check("  another one", send_message(ADDRESS_SELF, PORT_SMALL, 0U, "2", 1U),
          EOK);
    sleep_short();
    check("  both have one", finished, 2);
    check("  different ones", waiters[0].data[0] != waiters[1].data[0], 1);
    check("  one for the third",
          send_message(ADDRESS_P1, PORT_GROUP, 0U, "3", 1U), EOK);
    wait_for_threads(THREADS);
    for (uint32_t i = 0U; i < THREADS; i++) {
        check("  the result of a thread", waiters[i].result, EOK);
    }
    check("  the third has its message", waiters[2].data[0], '3');
}

/*
	Waits at the small port until a time, and then twice for nothing: with a
	service of ARINC 653, and in the section.
*/
static void *wait_again(void *argument)
{
    int32_t *results = argument;
    pok_time_t limit = now() + SHORT_TIME;
    RETURN_CODE_TYPE ret;

    msection_enter(&section);
    results[0] = wait_for_ports(&section, 1U << small, &limit);
    msection_leave(&section);
    limit = now() + (2LL * SHORT_TIME);
    finished++;
    TIMED_WAIT(2LL * SHORT_TIME, &ret);
    if ((ret == NO_ERROR) && (now() >= limit)) {
        results[1] = ETIMEDOUT;
    }
    msection_enter(&section);
    limit = now() + (2LL * SHORT_TIME);
    finished++;
    results[2] = jet_msection_wait_until(&section, CLOCK_MONOTONIC, &limit);
    msection_leave(&section);
    finished++;
    return NULL;
}

// Waits at the port of the group until a time.
static void *wait_elsewhere(void *argument)
{
    int32_t *result = argument;
    const pok_time_t limit = now() + (3LL * SHORT_TIME);

    msection_enter(&section);
    *result = wait_for_ports(&section, 1U << group, &limit);
    msection_leave(&section);
    finished++;
    return NULL;
}

// A message at a port that wakes the partition, but not this thread.
static void test_other_port(void)
{
    const pok_time_t past = 0;
    int32_t result = EOK;
    jet_socket_message_t message;
    pthread_t thread;
    char letter;

    finished = 0U;
    (void) pthread_create(&thread, NULL, &wait_elsewhere, &result);
    msection_enter(&section);
    check("SRQ_JET_IPC_030: P1 has to be told of a message",
          wait_for_ports(&section, 1U << small, &past), ETIMEDOUT);
    msection_leave(&section);
    sleep_short();
    check("  it comes",
          send_message(ADDRESS_P1, PORT_SMALL, 0U, "1", 1U), EOK);
    wait_for_threads(1U);
    check("  a thread that waits at another port goes on waiting", result,
          ETIMEDOUT);
    check("  it is there", receive(small, &letter, 1U, 0U, &message), EOK);
}

static void test_other_wait(void)
{
    int32_t results[3] = { EOK, EOK, EOK };
    jet_socket_message_t message;
    pthread_t thread;
    char letter;

    finished = 0U;
    (void) pthread_create(&thread, NULL, &wait_again, results);
    wait_for_threads(1U);
    check("SRQ_JET_IPC_030: a message after the wait for one",
          send_message(ADDRESS_P1, PORT_SMALL, 0U, "1", 1U), EOK);
    wait_for_threads(2U);
    check("  another one", send_message(ADDRESS_P1, PORT_SMALL, 0U, "2", 1U),
          EOK);
    wait_for_threads(THREADS);
    check("  the first wait has ended by its limit", results[0], ETIMEDOUT);
    check("  the message doesn't end another wait", results[1], ETIMEDOUT);
    check("  nor does the second one", results[2], ETIMEDOUT);
    check("  the first is there", receive(small, &letter, 1U, 0U, &message),
          EOK);
    check("  the second, too", receive(small, &letter, 1U, 0U, &message), EOK);
}

static const jet_socket_route_t to_small = { .address = ADDRESS_P1,
                                             .port = PORT_SMALL };

// The same message, if the kernel is only asked what would become of it.
static int32_t probe(uint32_t address, uint32_t port, uint32_t size)
{
    const jet_socket_route_t route = { .address = address,
                                       .port = (uint16_t) port,
                                       .flags = JET_SOCKET_PROBE };

    return jet_socket_send(letters, size, &route);
}

static void fill_small(void)
{
    (void) send_message(ADDRESS_P1, PORT_SMALL, 0U, "1", 1U);
    (void) send_message(ADDRESS_P1, PORT_SMALL, 0U, "2", 1U);
}

static char take_small(void)
{
    jet_socket_message_t message;
    char letter = '-';

    (void) receive(small, &letter, 1U, 0U, &message);
    return letter;
}

static void test_room(void)
{
    const pok_time_t past = 0;
    const pok_time_t never = POK_TIME_INFINITY;
    jet_socket_route_t route = to_small;
    pok_time_t limit;

    msection_enter(&section);
    check("SRQ_JET_IPC_031: there is room: no wait",
          wait_for_route(&section, &to_small, 1U, &never), EOK);
    fill_small();
    check("  the port is full: until a time that is over",
          wait_for_route(&section, &to_small, 1U, &past), ETIMEDOUT);
    limit = now() + SHORT_TIME;
    check("  until a limit",
          wait_for_route(&section, &to_small, 1U, &limit), ETIMEDOUT);
    check("  not before", now() >= limit, 1);
    route.address = ADDRESS_SELF;
    check("  the same port at 127.0.0.1",
          wait_for_route(&section, &route, 1U, &past), ETIMEDOUT);
    route.port = 0U;
    check("  the port 0", wait_for_route(&section, &route, 1U, &never),
          EOK);
    route.address = ADDRESS_NOBODY;
    check("  a port that P1 may not use",
          wait_for_route(&section, &route, 1U, &never), EOK);
    route.address = ADDRESS_GROUP;
    route.port = PORT_GROUP;
    check("  a multicast group",
          wait_for_route(&section, &route, 1U, &never), EOK);
    check("  a message that is too long for any port",
          wait_for_route(&section, &to_small, SIZE_TOO_LARGE, &never),
          EOK);
    check("  a message that is too long for this port",
          wait_for_route(&section, &to_small, SMALL_SIZE + 1U, &never), EOK);
    check("  a wrong pointer to the rooms",
          jet_socket_wait(&section, 0U, WRONG_POINTER, 1U, &never), EFAULT);
    check("  nobody reads it if there is no room to wait for",
          jet_socket_wait(&section, 0U, WRONG_POINTER, 0U, &past), ETIMEDOUT);
    check("  too many rooms",
          jet_socket_wait(&section, 0U, WRONG_POINTER,
                          JET_SOCKET_ROOMS_MAX + 1U, &past), EINVAL);
    check("  a wrong pointer to the limit",
          wait_for_route(&section, &to_small, 1U, WRONG_POINTER),
          EFAULT);
    (void) jet_socket_close(small);
    check("SRQ_JET_IPC_031: a closed port: no wait",
          wait_for_route(&section, &to_small, 1U, &never), EOK);
    msection_leave(&section);
    small = open_port("  open it again", PORT_SMALL, SMALL_SIZE, SMALL_COUNT);
}

static void test_probe(void)
{
    jet_socket_message_t message;
    char letter;

    check("SRQ_JET_IPC_034: a port with room",
          probe(ADDRESS_P1, PORT_SMALL, 1U), EOK);
    check("  at 127.0.0.1", probe(ADDRESS_SELF, PORT_SMALL, 1U), EOK);
    check("  no message has come", receive(small, &letter, 1U, 0U, &message),
          EAGAIN);
    check("SRQ_JET_IPC_034: a message that is too long",
          probe(ADDRESS_P1, PORT_SMALL, SMALL_SIZE + 1U), EMSGSIZE);
    check("  a port that P1 may not use", probe(ADDRESS_P2, PORT_GROUP, 1U),
          EACCES);
    fill_small();
    check("SRQ_JET_IPC_034: a full port", probe(ADDRESS_P1, PORT_SMALL, 1U),
          ENOBUFS);
    check("  at 127.0.0.1", probe(ADDRESS_SELF, PORT_SMALL, 1U), ENOBUFS);
    check("  its messages are there", take_small(), '1');
    check("  both of them", take_small(), '2');
    (void) jet_socket_join(group, ADDRESS_GROUP, TRUE);
    check("SRQ_JET_IPC_034: a multicast group",
          probe(ADDRESS_GROUP, PORT_GROUP, 1U), EOK);
    check("  a message that is too long for its members",
          probe(ADDRESS_GROUP, PORT_GROUP, GROUP_SIZE + 1U), EMSGSIZE);
    check("  no message has come", receive(group, &letter, 1U, 0U, &message),
          EAGAIN);
    (void) jet_socket_join(group, ADDRESS_GROUP, FALSE);
}

// A port that may have fewer bytes than its messages could have.
static void test_buffer(void)
{
    char data[SMALL_SIZE] = "";

    check("SRQ_JET_IPC_032: 16 bytes may wait",
          jet_socket_set_buffer(small, SMALL_SIZE), EOK);
    check("  a wrong port", jet_socket_set_buffer(PORTS, 1U), EBADF);
    check("  15 bytes", send_message(ADDRESS_P1, PORT_SMALL, 0U, data, 15U),
          EOK);
    check("  two more", send_message(ADDRESS_P1, PORT_SMALL, 0U, data, 2U),
          ENOBUFS);
    check("  only one", send_message(ADDRESS_P1, PORT_SMALL, 0U, data, 1U),
          EOK);
    (void) take_small();
    check("  15 bytes again",
          send_message(ADDRESS_P1, PORT_SMALL, 0U, data, 15U), EOK);
    (void) take_small();
    (void) take_small();
    check("SRQ_JET_IPC_032: no byte may wait", jet_socket_set_buffer(small, 0U),
          EOK);
    check("  but one message",
          send_message(ADDRESS_P1, PORT_SMALL, 0U, data, SMALL_SIZE), EOK);
    check("  not two", send_message(ADDRESS_P1, PORT_SMALL, 0U, data, 0U),
          ENOBUFS);
    (void) take_small();
    (void) jet_socket_close(small);
    small = open_port("SRQ_JET_IPC_032: an opened port has all its bytes",
                      PORT_SMALL, SMALL_SIZE, SMALL_COUNT);
    (void) send_message(ADDRESS_P1, PORT_SMALL, 0U, data, SMALL_SIZE);
    check("  two long messages",
          send_message(ADDRESS_P1, PORT_SMALL, 0U, data, SMALL_SIZE), EOK);
    (void) take_small();
    (void) take_small();
}

// Waits until the small port has room, without a limit.
static void *wait_for_room(void *argument)
{
    const pok_time_t never = POK_TIME_INFINITY;
    int32_t *result = argument;

    msection_enter(&section);
    *result = wait_for_route(&section, &to_small, 1U, &never);
    msection_leave(&section);
    finished++;
    return NULL;
}

static void test_room_threads(void)
{
    int32_t results[THREADS] = { EINVAL, EINVAL, EINVAL };
    pthread_t thread;

    for (uint32_t i = 0U; i < THREADS; i++) {
        fill_small();
        finished = 0U;
        (void) pthread_create(&thread, NULL, &wait_for_room, &results[i]);
        sleep_short();
        check("SRQ_JET_IPC_031: a thread waits for room", finished, 0);
        switch (i) {
        case 0U:
            check("  a message is taken", take_small(), '1');
            break;
        case 1U:
            check("  the port is closed", jet_socket_close(small), EOK);
            break;
        default:
            check("  the port may have more bytes",
                  jet_socket_set_buffer(small, SMALL_SIZE), EOK);
            check("  but it has two messages", finished, 0);
            check("  one is taken", take_small(), '1');
            break;
        }
        wait_for_threads(1U);
        check("  the thread goes on", results[i], EOK);
        if (i == 1U) {
            small = open_port("  open it again", PORT_SMALL, SMALL_SIZE,
                              SMALL_COUNT);
        } else {
            check("  the second message is there", take_small(), '2');
        }
    }
}

// A thread waits for bytes, not for the place of a message.
static void test_more_bytes(void)
{
    int32_t result = EINVAL;
    pthread_t thread;

    (void) jet_socket_set_buffer(small, 1U);
    (void) send_message(ADDRESS_P1, PORT_SMALL, 0U, "1", 1U);
    finished = 0U;
    (void) pthread_create(&thread, NULL, &wait_for_room, &result);
    sleep_short();
    check("SRQ_JET_IPC_031: a thread waits for a byte", finished, 0);
    check("  the port may have more", jet_socket_set_buffer(small, 2U), EOK);
    wait_for_threads(1U);
    check("  the thread goes on", result, EOK);
    (void) take_small();
    (void) jet_socket_set_buffer(small, SMALL_SIZE * SMALL_COUNT);
}

// Waits until the port 5000 has room, without a limit.
static void *wait_at_nav(void *argument)
{
    const jet_socket_route_t to_nav = { .address = ADDRESS_P1,
                                        .port = PORT_NAV };
    const pok_time_t never = POK_TIME_INFINITY;
    int32_t *result = argument;

    msection_enter(&section);
    *result = wait_for_route(&section, &to_nav, 1U, &never);
    msection_leave(&section);
    finished++;
    return NULL;
}

static void fill_nav(void)
{
    for (uint32_t i = 0U; i < NAV_COUNT; i++) {
        (void) send_message(ADDRESS_P1, PORT_NAV, 0U, "n", 1U);
    }
}

static void empty_nav(void)
{
    jet_socket_message_t message;
    char letter;

    while (receive(nav, &letter, 1U, 0U, &message) == EOK) {
        // The port becomes empty.
    }
}

/*
	Two threads wait for room in different ports, and one for a message.
	Both ports get room before one of the threads runs: one event wakes
	both.
*/
static void test_two_rooms(void)
{
    waiter_t waiter = { .id = group };
    int32_t results[2] = { EINVAL, EINVAL };
    jet_socket_message_t message;
    pthread_t thread;
    char letter;

    fill_small();
    fill_nav();
    finished = 0U;
    (void) pthread_create(&thread, NULL, &wait_for_room, &results[0]);
    (void) pthread_create(&thread, NULL, &wait_at_nav, &results[1]);
    (void) pthread_create(&waiter.thread, NULL, &wait_for_message, &waiter);
    sleep_short();
    check("SRQ_JET_IPC_031: three threads wait", finished, 0);
    check("  the first port has room", take_small(), '1');
    check("  the second, too", receive(nav, &letter, 1U, 0U, &message), EOK);
    wait_for_threads(2U);
    check("  a thread goes on", results[0], EOK);
    check("  the other one, too", results[1], EOK);
    check("  the third one doesn't", finished, 2);
    (void) send_message(ADDRESS_P1, PORT_GROUP, 0U, "g", 1U);
    wait_for_threads(THREADS);
    check("  it has its message", waiter.data[0], 'g');
    (void) take_small();
    empty_nav();
}

// Waits for a message in the port of the group, and for room in two ports.
static int32_t wait_for_all(const pok_time_t *limit)
{
    static const jet_socket_room_t rooms[] = {
        { .route = { .address = ADDRESS_P1, .port = PORT_SMALL }, .size = 1U },
        { .route = { .address = ADDRESS_P1, .port = PORT_NAV }, .size = 1U }
    };
    int32_t ret;

    msection_enter(&section);
    ret = jet_socket_wait(&section, 1U << group, rooms, 2U, limit);
    msection_leave(&section);
    return ret;
}

static void *wait_in_thread(void *argument)
{
    const pok_time_t never = POK_TIME_INFINITY;
    int32_t *result = argument;

    *result = wait_for_all(&never);
    finished++;
    return NULL;
}

// What ends the wait of a thread for all of it.
static void test_all(void)
{
    const pok_time_t past = 0;
    jet_socket_message_t message;
    pthread_t thread;
    pok_time_t limit;
    char letter;

    check("SRQ_JET_IPC_033: both ports have room: no wait",
          wait_for_all(&past), EOK);
    fill_small();
    check("  only the second one", wait_for_all(&past), EOK);
    fill_nav();
    check("SRQ_JET_IPC_033: no room and no message", wait_for_all(&past),
          ETIMEDOUT);
    limit = now() + SHORT_TIME;
    check("  until a limit", wait_for_all(&limit), ETIMEDOUT);
    check("  not before", now() >= limit, 1);
    (void) send_message(ADDRESS_P1, PORT_GROUP, 0U, "g", 1U);
    check("SRQ_JET_IPC_033: a message, but no room: no wait",
          wait_for_all(&past), EOK);
    (void) receive(group, &letter, 1U, 0U, &message);
    (void) take_small();
    check("SRQ_JET_IPC_033: only the first port has room",
          wait_for_all(&past), EOK);
    (void) send_message(ADDRESS_P1, PORT_SMALL, 0U, "1", 1U);

    for (uint32_t i = 0U; i < THREADS; i++) {
        int32_t result = EINVAL;

        finished = 0U;
        (void) pthread_create(&thread, NULL, &wait_in_thread, &result);
        sleep_short();
        check("SRQ_JET_IPC_033: a thread waits for all of it", finished, 0);
        switch (i) {
        case 0U:
            check("  a message comes",
                  send_message(ADDRESS_P1, PORT_GROUP, 0U, "g", 1U), EOK);
            break;
        case 1U:
            check("  the first port has room", take_small(), '2');
            break;
        default:
            check("  the second port has room",
                  receive(nav, &letter, 1U, 0U, &message), EOK);
            break;
        }
        wait_for_threads(1U);
        check("  the thread goes on", result, EOK);
        (void) receive(group, &letter, 1U, 0U, &message);
        (void) send_message(ADDRESS_P1, PORT_SMALL, 0U, "1", 1U);
        (void) send_message(ADDRESS_P1, PORT_NAV, 0U, "n", 1U);
    }
    (void) take_small();
    (void) take_small();
    empty_nav();
}

static int32_t ask(const char *command, size_t size)
{
    return send_message(ADDRESS_P2, PORT_DISPLAY, PORT_NAV, command, size);
}

// Waits for the answer of P2, without a limit. Returns its size.
static uint32_t get_answer(void *data, size_t size)
{
    jet_socket_message_t message = { .size = 0U };

    (void) memset(data, FILL, size);
    check("  P2 answers", receive_message(&section, nav, data, size, &message,
                                          POK_TIME_INFINITY), EOK);
    check("  its address", message.address, ADDRESS_P2);
    check("  its port", message.port, PORT_DISPLAY);
    return message.size;
}

// Asks P2 for an answer until it has opened its port.
static void find_p2(const char *name)
{
    char data[DISPLAY_SIZE];
    jet_socket_message_t message;
    int32_t ret = ETIMEDOUT;

    while (ret == ETIMEDOUT) {
        (void) ask("ehello", 6U);
        ret = receive_message(&section, nav, data, sizeof(data), &message,
                              now() + PATIENCE);
    }
    check(name, ret, EOK);
    check("  the answer", memcmp(data, "ehello", 6U), 0);
}

static int32_t ask_for_result(const char *command)
{
    int32_t result = INT_MIN;

    check(command, ask(command, 1U), EOK);
    check("  its size", get_answer(&result, sizeof(result)), sizeof(result));
    return result;
}

/*
	P2 sends as many messages as the port can have, while P1 waits. There
	are more than the events that the kernel can keep for P1: only the first
	one gives an event.
*/
static void test_many(void)
{
    char data[NAV_SIZE];
    jet_socket_message_t message;
    int32_t wrong = 0;

    check("SRQ_JET_IPC_025: P2 sends many messages", ask("m", 1U), EOK);
    for (uint32_t i = 0U; i < NAV_COUNT; i++) {
        if ((receive_message(&section, nav, data, sizeof(data), &message,
                             POK_TIME_INFINITY) != EOK)
            || (message.size != 1U) || (data[0] != letters[i])) {
            wrong++;
        }
    }
    check("  they come in their order", wrong, 0);
}

static void test_p2(void)
{
    char data[NAV_SIZE];
    char text[DISPLAY_SIZE];
    int32_t results[FILL_COUNT];
    jet_socket_message_t message;

    (void) memset(text, 'e', sizeof(text));
    find_p2("SRQ_JET_IPC_025: a message to P2");
    check("SRQ_JET_IPC_025: as long as possible", ask(text, sizeof(text)), EOK);
    check("  all comes back", get_answer(data, sizeof(data)), sizeof(text));
    check("  the same", memcmp(data, text, sizeof(text)), 0);

    check("SRQ_JET_IPC_026: P2 sends three messages to a port for two",
          ask("f", 1U), EOK);
    check("  three results", get_answer(results, sizeof(results)),
          sizeof(results));
    check("  the first", results[0], EOK);
    check("  the second", results[1], EOK);
    check("  the third has no room", results[2], ENOBUFS);
    check("  the first is there", receive(small, data, 1U, 0U, &message), EOK);
    check("  its text", data[0], '0');
    check_sender(&message, 1U, ADDRESS_P2, 0U);
    check("  the second is there", receive(small, data, 1U, 0U, &message), EOK);
    check("  its text", data[0], '1');
    check("  no other", receive(small, data, 1U, 0U, &message), EAGAIN);
}

static void test_p2_group(void)
{
    char data[GROUP_SIZE];

    check("SRQ_JET_IPC_029: P2 isn't in the group", send_to_group(0U, "1", 1U),
          EOK);
    check("  ask it", ask("g", 1U), EOK);
    check("  it has nothing", get_answer(data, sizeof(data)), 4);
    check("  none", memcmp(data, "none", 4U), 0);
    check("  P2 joins", ask_for_result("j"), EOK);
    (void) jet_socket_join(group, ADDRESS_GROUP, TRUE);
    check("SRQ_JET_IPC_029: to both", send_to_group(0U, "two", 3U), EOK);
    check("  ask P2", ask("g", 1U), EOK);
    check("  it has the message", get_answer(data, sizeof(data)), 3);
    check("  its text", memcmp(data, "two", 3U), 0);
    check("SRQ_JET_IPC_029: not to P1",
          send_to_group(JET_SOCKET_NOT_TO_SELF, "out", 3U), EOK);
    check("  ask P2", ask("g", 1U), EOK);
    check("  it has the message", get_answer(data, sizeof(data)), 3);
    check("  its text", memcmp(data, "out", 3U), 0);
    check("SRQ_JET_IPC_029: not to P2",
          send_to_group(JET_SOCKET_NOT_TO_OTHERS, "in", 2U), EOK);
    check("  ask P2", ask("g", 1U), EOK);
    check("  it has nothing", get_answer(data, sizeof(data)), 4);
    check("  P2 leaves", ask_for_result("l"), EOK);
    check("  twice", ask_for_result("l"), EADDRNOTAVAIL);
    check("  a message", send_to_group(0U, "2", 1U), EOK);
    check("  ask P2", ask("g", 1U), EOK);
    check("  it has nothing", get_answer(data, sizeof(data)), 4);
}

/*
	P2 sends six messages to a port for two and waits for room each time.
	None of its threads runs while it waits.
*/
static void test_room_p2(void)
{
    jet_socket_message_t message;
    char letter;
    int32_t wrong = 0;

    check("SRQ_JET_IPC_031: P2 sends more than there is room for",
          ask("w", 1U), EOK);
    for (uint32_t i = 0U; i < WAIT_COUNT; i++) {
        sleep_short();
        if ((receive_message(&section, small, &letter, 1U, &message,
                             POK_TIME_INFINITY) != EOK)
            || (letter != letters[i])) {
            wrong++;
        }
    }
    check("  all come, in their order", wrong, 0);
}

// Fills the port of P2, which doesn't receive anything, and waits for room.
static void wait_for_p2(const char *name)
{
    const jet_socket_route_t to_p2 = { .address = ADDRESS_P2,
                                       .port = PORT_DISPLAY };
    const pok_time_t never = POK_TIME_INFINITY;
    int32_t ret = EOK;

    while (ret == EOK) {
        ret = ask("eold", 4U);
    }
    check(name, ret, ENOBUFS);
    msection_enter(&section);
    check("  P1 goes on when P2 stops",
          wait_for_route(&section, &to_p2, 4U, &never), EOK);
    msection_leave(&section);
}

static void test_stop(void)
{
    char data[DISPLAY_SIZE];
    jet_socket_message_t message;

    check("SRQ_JET_IPC_031: P2 sleeps and restarts", ask("z", 1U), EOK);
    sleep_short();
    sleep_short();
    wait_for_p2("  its port is full");
    find_p2("  P2 is there again");
    check("SRQ_JET_IPC_028: P2 ends, sleeps and becomes idle", ask("q", 1U),
          EOK);
    sleep_short();
    sleep_short();
    wait_for_p2("  its port is full");
    for (uint32_t i = 0U; i < (2U * NAV_COUNT); i++) {
        (void) ask("eold", 4U);
    }
    check("  then all messages are lost", ask("eold", 4U), EOK);
    check("  no answer",
          receive_message(&section, nav, data, sizeof(data), &message,
                          now() + PATIENCE), ETIMEDOUT);
}

static void test_restart(void)
{
    char data[DISPLAY_SIZE];
    jet_socket_message_t message;

    check("SRQ_JET_IPC_028: P2 restarts", ask("r", 1U), EOK);
    check("  a message before it does so", ask("eold", 4U), EOK);
    check("  no answer",
          receive_message(&section, nav, data, sizeof(data), &message,
                          now() + PATIENCE), ETIMEDOUT);
    find_p2("SRQ_JET_IPC_028: P2 is there again");
}

int32_t test_messages(void)
{
    msection_init(&section);
    test_open();
    test_self();
    test_errors();
    test_full();
    test_group();
    test_wait_errors();
    test_threads();
    test_other_port();
    test_other_wait();
    test_room();
    test_probe();
    test_buffer();
    test_room_threads();
    test_two_rooms();
    test_all();
    test_more_bytes();
    test_p2();
    test_many();
    test_room_p2();
    test_p2_group();
    test_restart();
    test_stop();
    return fails;
}
