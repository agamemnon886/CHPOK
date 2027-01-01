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

// The checks of select() that don't wait: for what it looks, and when a
// descriptor is ready.

#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stddef.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include "helpers.h"

// The descriptors of this test that aren't open.
#define FREE_DESCRIPTOR 20
// How many bytes the smallest port of a check can have.
#define FEW_BYTES 4

static int poll_sets(int nfds, fd_set *read, fd_set *write, fd_set *error)
{
    struct timeval at_once = { .tv_sec = 0, .tv_usec = 0 };

    return select(nfds, read, write, error, &at_once);
}

// Checks that select() fails with EINVAL, and leaves everything as it is.
static void check_wrong(const char *name, int nfds, time_t seconds,
                        suseconds_t microseconds)
{
    fd_set read = set_of(STDIN_FILENO, NONE);
    fd_set write = set_of(STDOUT_FILENO, NONE);
    fd_set error = set_of(STDERR_FILENO, NONE);
    struct timeval timeout = { .tv_sec = seconds, .tv_usec = microseconds };

    check_error(name, select(nfds, &read, &write, &error, &timeout), EINVAL);
    check_set("  the sets are as before", &read, STDIN_FILENO, NONE);
    check_set("  the second one", &write, STDOUT_FILENO, NONE);
    check_set("  the third one", &error, STDERR_FILENO, NONE);
}

static void test_arguments(void)
{
    check_wrong("SRQ_LIBC_SELECT_007: a negative number of descriptors", -1, 0,
                0);
    check_wrong("  too many", FD_SETSIZE + 1, 0, 0);
    check_wrong("SRQ_LIBC_SELECT_008: negative seconds", FD_SETSIZE, -1, 0);
    check_wrong("  negative microseconds", FD_SETSIZE, 0, -1);
    check_wrong("  a million microseconds", FD_SETSIZE, 0, 1000000);
}

// The standard streams are always ready.
static void test_streams(void)
{
    fd_set read = set_of(STDIN_FILENO, STDOUT_FILENO);
    fd_set write = set_of(STDOUT_FILENO, STDERR_FILENO);
    fd_set error = set_of(STDIN_FILENO, STDERR_FILENO);

    check("SRQ_LIBC_SELECT_012: the streams: the number in all sets",
          poll_sets(FD_SETSIZE, &read, &write, &error), 4);
    check_set("  for reading", &read, STDIN_FILENO, STDOUT_FILENO);
    check_set("  for writing", &write, STDOUT_FILENO, STDERR_FILENO);
    check_set("SRQ_LIBC_SELECT_011: no exceptional condition", &error, NONE,
              NONE);
    check("SRQ_LIBC_SELECT_007: only the first descriptor",
          poll_sets(1, &read, &write, NULL), 1);
    check_set("  for reading", &read, STDIN_FILENO, NONE);
    check_set("  the others aren't in the sets any more", &write, NONE, NONE);
    check("SRQ_LIBC_SELECT_007: no descriptor at all",
          poll_sets(0, &read, NULL, &error), 0);
    check_set("  the set is empty", &read, NONE, NONE);
    check("SRQ_LIBC_SELECT_007: no set at all",
          poll_sets(FD_SETSIZE, NULL, NULL, NULL), 0);
}

static void check_bad(const char *name, int fildes)
{
    for (int i = 0; i < 3; i++) {
        fd_set sets[3] = {
            set_of(STDIN_FILENO, NONE), set_of(STDIN_FILENO, NONE),
            set_of(STDIN_FILENO, NONE)
        };

        FD_SET(fildes, &sets[i]);
        check_error(name, poll_sets(FD_SETSIZE, &sets[0], &sets[1], &sets[2]),
                    EBADF);
        check_set("  the set is as before", &sets[i], STDIN_FILENO, fildes);
    }
}

static void test_others(void)
{
    const int memory = shm_open("/Shared", O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);
    const mqd_t queue = mq_open("/queue", O_RDWR | O_CREAT, S_IRUSR | S_IWUSR,
                                (struct mq_attr *) NULL);
    fd_set read = set_of(STDIN_FILENO, FREE_DESCRIPTOR);

    check("SRQ_LIBC_SELECT_012: a shared memory object", state_of(memory),
          READABLE + WRITABLE);
    check_bad("SRQ_LIBC_SELECT_013: a message queue", queue);
    check_bad("SRQ_LIBC_SELECT_013: no descriptor", FREE_DESCRIPTOR);
    check("  nobody looks at it",
          poll_sets(FREE_DESCRIPTOR, &read, NULL, NULL), 1);
    check_set("  the other one is ready", &read, STDIN_FILENO, NONE);
    check("  mq_close()", mq_close(queue), 0);
}

static void test_reading(void)
{
    const int four = open_socket(PORT_FOUR);
    const int pair = open_socket(PORT_PAIR);
    const int single = open_socket(PORT_SINGLE);
    const int sender = open_socket(0U);
    fd_set read = set_of(four, pair);

    check("SRQ_LIBC_SELECT_009: no message", state_of(pair), WRITABLE);
    check("  a message", send_to(sender, PORT_PAIR, "one"), 3);
    check("SRQ_LIBC_SELECT_009: a message is there", state_of(pair),
          READABLE + WRITABLE);
    check("  one of two sockets", poll_sets(FD_SETSIZE, &read, NULL, NULL), 1);
    check_set("  this one", &read, pair, NONE);
    (void) send_to(sender, PORT_FOUR, "two");
    read = set_of(four, pair);
    check("  both of them", poll_sets(pair + 1, &read, NULL, NULL), 2);
    check_set("  both are in the set", &read, four, pair);
    check_message("  recv() doesn't wait", pair, "one");
    check("SRQ_LIBC_SELECT_009: the message is taken", state_of(pair),
          WRITABLE);
    check_message("  the other one", four, "two");

    // Without a port, recv() fails at once. All ports of P1 but one are used.
    check("SRQ_LIBC_SELECT_009: a socket without a port", state_of(sender),
          READABLE + WRITABLE);

    connect_to(pair, ADDRESS_ONE, PORT_SINGLE);
    (void) send_to(four, PORT_PAIR, "no");
    check("SRQ_LIBC_SELECT_009: a message, but not of the peer", state_of(pair),
          WRITABLE);
    (void) send_to(single, PORT_PAIR, "peer");
    check("  one of the peer", state_of(pair), READABLE + WRITABLE);
    check_message("  its message", pair, "peer");
    close_socket(four);
    close_socket(pair);
    close_socket(single);
    close_socket(sender);
}

static void test_writing(void)
{
    const int four = open_socket(PORT_FOUR);
    const int pair = open_socket(PORT_PAIR);
    const int bytes = FEW_BYTES;
    const int more = FEW_BYTES + 1;

    connect_to(four, ADDRESS_ONE, PORT_PAIR);
    check("SRQ_LIBC_SELECT_010: the port of the peer is empty", state_of(four),
          WRITABLE);
    (void) send_peer(four, "1");
    check("  it has room for one more", state_of(four), WRITABLE);
    (void) send_peer(four, "2");
    check("SRQ_LIBC_SELECT_010: it is full", state_of(four), 0);
    check("  that doesn't change it", state_of(pair), READABLE + WRITABLE);
    check_message("  a message is taken", pair, "1");
    check("SRQ_LIBC_SELECT_010: it has room", state_of(four), WRITABLE);
    check_message("  the next one", pair, "2");

    check("  setsockopt()", setsockopt(pair, SOL_SOCKET, SO_RCVBUF, &bytes,
                                       sizeof(bytes)), 0);
    (void) send_peer(four, "1234");
    check("SRQ_LIBC_SELECT_010: no byte has room", state_of(four), 0);
    check("  setsockopt()", setsockopt(pair, SOL_SOCKET, SO_RCVBUF, &more,
                                       sizeof(more)), 0);
    check("  one byte has", state_of(four), WRITABLE);
    (void) send_peer(four, "5");
    check("  now it is full", state_of(four), 0);
    disconnect(four);
    check("SRQ_LIBC_SELECT_010: without a peer, send() doesn't wait",
          state_of(four), WRITABLE);
    connect_to(four, ADDRESS_ONE, PORT_PAIR);
    close_socket(pair);
    check("SRQ_LIBC_SELECT_010: nobody has this port open", state_of(four),
          WRITABLE);
    connect_to(four, ADDRESS_TWO, PORT_FOUR);
    check("SRQ_LIBC_SELECT_010: a port that config.xml doesn't allow",
          state_of(four), WRITABLE);
    close_socket(four);
}

// A member of a group that has no room doesn't get a message: nobody waits.
static void test_group(void)
{
    const int member = open_socket(PORT_GROUP);
    const int sender = open_socket(PORT_FOUR);
    const struct ip_mreq request = {
        .imr_multiaddr = { .s_addr = htonl(ADDRESS_ALL) },
        .imr_interface = { .s_addr = htonl(INADDR_ANY) }
    };

    check("  join the group", setsockopt(member, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                                         &request, sizeof(request)), 0);
    connect_to(sender, ADDRESS_ALL, PORT_GROUP);
    check("  a message to the group", send_peer(sender, "1"), 1);
    check("SRQ_LIBC_SELECT_010: the only member is full", state_of(sender),
          WRITABLE);
    check("SRQ_LIBC_SELECT_009: it has the message", state_of(member),
          READABLE + WRITABLE);
    check_message("  the message", member, "1");
    check("  select() has sent nothing", state_of(member), WRITABLE);
    close_socket(member);
    close_socket(sender);
}

void test_ready(void)
{
    test_arguments();
    test_streams();
    test_others();
    test_reading();
    test_writing();
    test_group();
}
