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
	Test of sockets, partition P1: the functions of <sys/socket.h> and
	posix_devctl(). P1 sends messages to itself, with threads that wait for
	them or for room in a port, until a message comes, a signal, or the end
	of the socket. Then it sends messages to P2 and to the multicast group.

	MISRA C:2025 Rule 11.3 and Rule 11.5 deviation (this file): the standard
	wants an address of IPv4 as one of any family, and gives a thread its
	argument as a pointer to void.

	MISRA C:2025 Rule 19.2, Rule 21.5 and Rule 21.10 deviation (this file):
	signals, whose value is a union, and nanosleep() of <time.h>.

	MISRA C:2025 Rule 21.14 and Rule 21.16 deviation (this file): memcmp()
	compares the bytes of messages and addresses.
*/

#include <devctl.h>
#include <limits.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "../../sockets.h"

// The first descriptor that no stream has, and one that there can't be.
#define FIRST_FREE 3
#define NO_DESCRIPTOR (-1)
// What the buffers have before a message comes.
#define FILL 0x55
// The sizes of the ports of P1, as in its config.xml.
#define NAV_BYTES (256 * 8)
#define GROUP_SIZE 64U
// An address that no host has.
#define ADDRESS_NOBODY 0x0a000002U
// The time in which each other thread runs until it waits.
#define SHORT_TIME (20LL * 1000000LL)

// What a thread does that waits in a function.
typedef struct {
    int fildes;
    bool sends;
    ssize_t result;
    int error;
    char data[SMALL_SIZE];
} call_t;

static volatile uint32_t returned;
static volatile sig_atomic_t handled;

static const struct sockaddr_in no_address = { .sin_family = AF_UNSPEC };

static struct sockaddr_in address_with(uint32_t address, uint32_t port)
{
    const struct sockaddr_in result = {
        .sin_family = (sa_family_t) AF_INET,
        .sin_port = htons((uint16_t) port),
        .sin_addr = { .s_addr = htonl(address) }
    };

    return result;
}

// Checks that a function has failed with an error number.
static void check_error(const char *name, ssize_t result, int error)
{
    const int got = errno;

    check(name, result, -1);
    check("  the error", got, error);
}

static int open_socket(void)
{
    return socket(AF_INET, SOCK_DGRAM, 0);
}

static int bind_to(int fildes, uint32_t address, uint32_t port)
{
    const struct sockaddr_in own = address_with(address, port);

    return bind(fildes, (const struct sockaddr *) &own, sizeof(own));
}

static int connect_to(int fildes, uint32_t address, uint32_t port)
{
    const struct sockaddr_in peer = address_with(address, port);

    return connect(fildes, (const struct sockaddr *) &peer, sizeof(peer));
}

static ssize_t send_to(int fildes, uint32_t address, uint32_t port,
                       const char *text)
{
    const struct sockaddr_in to = address_with(address, port);

    return sendto(fildes, text, strlen(text), 0, (const struct sockaddr *) &to,
                  sizeof(to));
}

static void close_socket(int fildes)
{
    check("  close it", posix_devctl(fildes, SOCKCLOSE, NULL, 0U, NULL), 0);
}

static void set_blocking(int fildes, int is_nonblocking)
{
    int value = is_nonblocking;

    check("SRQ_LIBC_NET_019: FIONBIO",
          posix_devctl(fildes, FIONBIO, &value, sizeof(value), NULL), 0);
}

static void pause_short(void)
{
    const struct timespec interval = { .tv_nsec = SHORT_TIME };

    (void) nanosleep(&interval, NULL);
}

static void test_socket(void)
{
    int fildes = 0;
    int last = 0;

    check_error("SRQ_LIBC_NET_012: another family",
                socket(AF_UNSPEC, SOCK_DGRAM, 0), EAFNOSUPPORT);
    check_error("SRQ_LIBC_NET_012: a stream", socket(AF_INET, SOCK_STREAM, 0),
                ESOCKTNOSUPPORT);
    check_error("SRQ_LIBC_NET_012: another protocol",
                socket(AF_INET, SOCK_DGRAM, IPPROTO_TCP), EPROTONOSUPPORT);
    check("SRQ_LIBC_NET_012: the protocol of messages",
          socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP), FIRST_FREE);
    check("  the next one, with flags without an effect",
          socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_CLOFORK, 0),
          FIRST_FREE + 1);
    close_socket(FIRST_FREE);
    check("  the lowest descriptor that is free", open_socket(), FIRST_FREE);
    while (fildes >= 0) {
        last = fildes;
        fildes = open_socket();
    }
    check_error("SRQ_LIBC_NET_012: no descriptor is left", fildes, EMFILE);
    check("  the last one", last, OPEN_MAX - 1);
    for (int i = FIRST_FREE; i < OPEN_MAX; i++) {
        (void) posix_devctl(i, SOCKCLOSE, NULL, 0U, NULL);
    }
}

static void test_descriptor(const char *name, int fildes, int error)
{
    struct sockaddr_in address = address_with(ADDRESS_P1, PORT_NAV);
    struct sockaddr *const any = (struct sockaddr *) &address;
    socklen_t length = sizeof(address);
    int value = 1;
    socklen_t size = sizeof(value);

    (void) printf("TEST %s: PASS\n", name);
    check_error("  bind()", bind(fildes, any, length), error);
    check_error("  connect()", connect(fildes, any, length), error);
    check_error("  getsockname()", getsockname(fildes, any, &length), error);
    check_error("  getpeername()", getpeername(fildes, any, &length), error);
    check_error("  getsockopt()",
                getsockopt(fildes, SOL_SOCKET, SO_RCVBUF, &value, &size),
                error);
    check_error("  setsockopt()",
                setsockopt(fildes, SOL_SOCKET, SO_RCVBUF, &value, size),
                error);
    check_error("  send()", send(fildes, "", 1U, 0), error);
    check_error("  sendto()", sendto(fildes, "", 1U, 0, any, length), error);
    check_error("  recv()", recv(fildes, &value, 1U, 0), error);
    check_error("  recvfrom()", recvfrom(fildes, &value, 1U, 0, any, &length),
                error);
}

static void test_descriptors(void)
{
    int value = 0;

    test_descriptor("SRQ_LIBC_NET_012: no descriptor", NO_DESCRIPTOR, EBADF);
    test_descriptor("  one that is free", FIRST_FREE, EBADF);
    test_descriptor("  one that is too large", OPEN_MAX, EBADF);
    test_descriptor("  that of a stream", 1, ENOTSOCK);
    check("SRQ_LIBC_NET_019: posix_devctl(): a free descriptor",
          posix_devctl(FIRST_FREE, SOCKCLOSE, NULL, 0U, NULL), EBADF);
    check("  that of a stream",
          posix_devctl(1, FIONBIO, &value, sizeof(value), NULL), ENOTTY);
}

static void check_name(const char *name, int fildes, uint32_t address,
                       uint32_t port)
{
    struct sockaddr_in own;
    socklen_t length = sizeof(own);

    (void) memset(&own, FILL, sizeof(own));
    check(name, getsockname(fildes, (struct sockaddr *) &own, &length), 0);
    check("  its length", length, sizeof(own));
    check("  the family", own.sin_family, AF_INET);
    check("  the address", ntohl(own.sin_addr.s_addr), address);
    check("  the port", ntohs(own.sin_port), port);
}

static void test_bind(void)
{
    const struct sockaddr_in own = address_with(ADDRESS_P1, PORT_NAV);
    struct sockaddr_storage storage;
    const int first = open_socket();
    const int second = open_socket();
    unsigned char bytes[sizeof(own)];
    unsigned char stored[sizeof(own)];
    socklen_t length = 2U;

    check_name("SRQ_LIBC_NET_015: a socket without an address", first,
               INADDR_ANY, 0U);
    check_error("SRQ_LIBC_NET_013: another family",
                bind(first, (const struct sockaddr *) &no_address,
                     sizeof(no_address)), EAFNOSUPPORT);
    check_error("  an address that is too short",
                bind(first, (const struct sockaddr *) &own, sizeof(own) - 1U),
                EINVAL);
    check_error("  none", bind(first, NULL, sizeof(own)), EINVAL);
    check_error("  the address of P2", bind_to(first, ADDRESS_P2, PORT_NAV),
                EADDRNOTAVAIL);
    check_error("  a port that isn't in config.xml",
                bind_to(first, ADDRESS_P1, PORT_NONE), EACCES);
    check("SRQ_LIBC_NET_013: the own address",
          bind(first, (const struct sockaddr *) &own, sizeof(own)), 0);
    check_name("SRQ_LIBC_NET_015: its name", first, ADDRESS_P1, PORT_NAV);
    check_error("SRQ_LIBC_NET_013: once more",
                bind_to(first, ADDRESS_P1, PORT_SMALL), EINVAL);
    check_error("  the port of another socket",
                bind_to(second, INADDR_ANY, PORT_NAV), EADDRINUSE);
    check("  any address and any port", bind_to(second, INADDR_ANY, 0U), 0);
    check_name("  the first free one", second, INADDR_ANY, PORT_SMALL);

    (void) memset(bytes, FILL, sizeof(bytes));
    check("SRQ_LIBC_NET_015: room for two bytes",
          getsockname(first, (struct sockaddr *) &storage, &length), 0);
    check("  the length of the whole address", length, sizeof(own));
    (void) memset(&storage, FILL, sizeof(storage));
    length = sizeof(storage);
    check("  more room than needed",
          getsockname(first, (struct sockaddr *) &storage, &length), 0);
    check("  its length", length, sizeof(own));
    check("  its family", storage.ss_family, AF_INET);
    length = 2U;
    (void) memset(&storage, FILL, sizeof(storage));
    (void) getsockname(first, (struct sockaddr *) &storage, &length);
    (void) memcpy(stored, &storage, sizeof(stored));
    check("  nothing behind the two bytes",
          memcmp(&stored[2], &bytes[2], sizeof(bytes) - 2U), 0);
    close_socket(first);
    check("  the port is free again", bind_to(open_socket(), 0U, PORT_NAV), 0);
    close_socket(first);
    close_socket(second);
}

static void test_connect(void)
{
    const int fildes = open_socket();
    const int other = open_socket();
    struct sockaddr_in peer;
    socklen_t length = sizeof(peer);
    char data[SMALL_SIZE];

    check_error("SRQ_LIBC_NET_015: no peer",
                getpeername(fildes, (struct sockaddr *) &peer, &length),
                ENOTCONN);
    check_error("SRQ_LIBC_NET_017: no peer", send(fildes, "a", 1U, 0),
                EDESTADDRREQ);
    check_error("SRQ_LIBC_NET_014: the port 0",
                connect_to(fildes, ADDRESS_P1, 0U), EADDRNOTAVAIL);
    check_error("  any address", connect_to(fildes, INADDR_ANY, PORT_NAV),
                EADDRNOTAVAIL);
    check_error("  an address that is too short",
                connect(fildes, (const struct sockaddr *) &peer, 1U), EINVAL);
    check_error("  none", connect(fildes, NULL, sizeof(peer)), EINVAL);
    check("SRQ_LIBC_NET_014: P1 itself",
          connect_to(fildes, ADDRESS_P1, PORT_SMALL), 0);
    check_name("  it has a free port now", fildes, INADDR_ANY, PORT_NAV);
    check("SRQ_LIBC_NET_015: its peer",
          getpeername(fildes, (struct sockaddr *) &peer, &length), 0);
    check("  the address", ntohl(peer.sin_addr.s_addr), ADDRESS_P1);
    check("  the port", ntohs(peer.sin_port), PORT_SMALL);
    (void) bind_to(other, INADDR_ANY, PORT_SMALL);

    // Only messages of the peer come.
    (void) send_to(fildes, ADDRESS_P1, PORT_NAV, "not from the peer");
    (void) send_to(other, ADDRESS_SELF, PORT_NAV, "with another address");
    check("SRQ_LIBC_NET_014: another peer, the same port",
          connect_to(fildes, ADDRESS_P1, PORT_SMALL), 0);
    check_name("  it has the port still", fildes, INADDR_ANY, PORT_NAV);
    (void) send_to(other, ADDRESS_P1, PORT_NAV, "peer");
    check("SRQ_LIBC_NET_014: a message of the peer",
          recv(fildes, data, sizeof(data), 0), 4);
    check("  its text", memcmp(data, "peer", 4U), 0);
    check("SRQ_LIBC_NET_017: to the peer", send(fildes, "abc", 3U, 0), 3);
    check("  it is there", recv(other, data, sizeof(data), 0), 3);
    check("SRQ_LIBC_NET_017: to another one all the same",
          send_to(fildes, ADDRESS_P1, PORT_NAV, "self"), 4);

    check("SRQ_LIBC_NET_014: no peer any more",
          connect(fildes, (const struct sockaddr *) &no_address,
                  sizeof(no_address)), 0);
    check("  the message of another one",
          recv(fildes, data, sizeof(data), 0), 4);
    check_error("  nobody to send to", send(fildes, "a", 1U, 0), EDESTADDRREQ);
    close_socket(fildes);
    close_socket(other);
}

static void test_local(void)
{
    const int fildes = open_socket();
    char data[SMALL_SIZE] = "";

    check("SRQ_LIBC_NET_013: only for 127.0.0.1",
          bind_to(fildes, ADDRESS_SELF, PORT_SMALL), 0);
    (void) send_to(fildes, ADDRESS_P1, PORT_SMALL, "far");
    (void) send_to(fildes, ADDRESS_SELF, PORT_SMALL, "near");
    check("  the message to this address", recv(fildes, data, 4U, 0), 4);
    check("  its text", memcmp(data, "near", 4U), 0);
    close_socket(fildes);
    (void) bind_to(open_socket(), ADDRESS_P1, PORT_SMALL);
    (void) send_to(fildes, ADDRESS_SELF, PORT_SMALL, "near");
    (void) send_to(fildes, ADDRESS_P1, PORT_SMALL, "far");
    check("SRQ_LIBC_NET_013: only for the address of P1",
          recv(fildes, data, 4U, 0), 3);
    check("  its text", memcmp(data, "far", 3U), 0);
    close_socket(fildes);
}

static void test_transfer(void)
{
    const int fildes = open_socket();
    const int without = open_socket();
    char data[SMALL_SIZE];
    struct sockaddr_in from;
    socklen_t length = sizeof(from);

    check_error("SRQ_LIBC_NET_018: a socket without a port",
                recv(without, data, 1U, 0), EINVAL);
    (void) bind_to(fildes, INADDR_ANY, PORT_SMALL);
    check("SRQ_LIBC_NET_017: a message",
          send_to(fildes, ADDRESS_P1, PORT_SMALL, "hello"), 5);
    (void) memset(data, FILL, sizeof(data));
    check("SRQ_LIBC_NET_018: look at it",
          recvfrom(fildes, data, sizeof(data), MSG_PEEK,
                   (struct sockaddr *) &from, &length), 5);
    check("  its text", memcmp(data, "hello", 5U), 0);
    check("  nothing behind it", data[5], FILL);
    check("  its sender", ntohl(from.sin_addr.s_addr), ADDRESS_P1);
    check("  the port of its sender", ntohs(from.sin_port), PORT_SMALL);
    check("  the length of the address", length, sizeof(from));
    (void) memset(data, FILL, sizeof(data));
    check("SRQ_LIBC_NET_018: room for three bytes",
          recv(fildes, data, 3U, MSG_WAITALL), 3);
    check("  its text", memcmp(data, "hel", 3U), 0);
    check("  nothing behind it", data[3], FILL);
    check("SRQ_LIBC_NET_017: nothing in it, from a socket without a port",
          send_to(without, ADDRESS_SELF, PORT_SMALL, ""), 0);
    check("  it is there, the rest of the last one isn't",
          recvfrom(fildes, data, sizeof(data), 0, (struct sockaddr *) &from,
                   &length), 0);
    check("  its sender", ntohl(from.sin_addr.s_addr), ADDRESS_SELF);
    check("  it has no port", from.sin_port, 0U);

    check_error("SRQ_LIBC_NET_017: urgent data",
                send(fildes, data, 1U, MSG_OOB), EOPNOTSUPP);
    check_error("  the end of a record", send(fildes, data, 1U, MSG_EOR),
                EOPNOTSUPP);
    check_error("  a flag without an effect, but no peer",
                send(fildes, data, 1U, MSG_NOSIGNAL), EDESTADDRREQ);
    check_error("  a message that is too long for the port",
                send_to(fildes, ADDRESS_P1, PORT_SMALL, "12345678901234567"),
                EMSGSIZE);
    check_error("  a host that config.xml doesn't allow",
                send_to(fildes, ADDRESS_NOBODY, PORT_SMALL, "a"), EACCES);
    check_error("  another family",
                sendto(fildes, data, 1U, 0,
                       (const struct sockaddr *) &no_address,
                       sizeof(no_address)), EAFNOSUPPORT);
    check_error("SRQ_LIBC_NET_018: urgent data", recv(fildes, data, 1U,
                                                      MSG_OOB), EOPNOTSUPP);
    close_socket(fildes);
    close_socket(without);
}

static void test_nonblocking(void)
{
    const int fildes = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);
    char data[SMALL_SIZE];
    int value = 0;

    (void) bind_to(fildes, INADDR_ANY, PORT_SMALL);
    check_error("SRQ_LIBC_NET_018: SOCK_NONBLOCK: no message",
                recv(fildes, data, 1U, 0), EAGAIN);
    (void) send_to(fildes, ADDRESS_P1, PORT_SMALL, "1");
    (void) send_to(fildes, ADDRESS_P1, PORT_SMALL, "2");
    check_error("SRQ_LIBC_NET_017: the port is full",
                send_to(fildes, ADDRESS_P1, PORT_SMALL, "3"), EAGAIN);
    set_blocking(fildes, 0);
    check("  a message", recv(fildes, data, 1U, 0), 1);
    check("  another one", recv(fildes, data, 1U, 0), 1);
    set_blocking(fildes, 2);
    check_error("  none", recv(fildes, data, 1U, 0), EAGAIN);
    check("SRQ_LIBC_NET_019: FIONBIO without its number",
          posix_devctl(fildes, FIONBIO, NULL, sizeof(value), NULL), EINVAL);
    check("  a number that is too short",
          posix_devctl(fildes, FIONBIO, &value, 1U, NULL), EINVAL);
    check("  another command",
          posix_devctl(fildes, FIONBIO + 1, &value, sizeof(value), NULL),
          EINVAL);
    check_error("  still not", recv(fildes, data, 1U, 0), EAGAIN);
    close_socket(fildes);
}

// Receives from the small port or sends to it, and waits for it.
static void *call_function(void *argument)
{
    call_t *call = argument;
    sigset_t signals;

    // Only this thread handles the signal: test_signals() blocks it.
    (void) sigemptyset(&signals);
    (void) sigaddset(&signals, SIGUSR1);
    (void) pthread_sigmask(SIG_UNBLOCK, &signals, NULL);
    if (call->sends) {
        call->result = send_to(call->fildes, ADDRESS_P1, PORT_SMALL, "last");
    } else {
        call->result = recv(call->fildes, call->data, sizeof(call->data), 0);
    }
    call->error = errno;
    returned++;
    return NULL;
}

static void start_call(const char *name, call_t *call)
{
    pthread_t thread;

    returned = 0U;
    call->error = 0;
    (void) pthread_create(&thread, NULL, &call_function, call);
    pause_short();
    check(name, returned, 0);
}

static void end_call(const call_t *call, ssize_t result, int error)
{
    while (returned == 0U) {
        pause_short();
    }
    check("  the function returns", call->result, result);
    if (result < 0) {
        check("  the error", call->error, error);
    }
}

static void fill_port(int fildes)
{
    (void) send_to(fildes, ADDRESS_P1, PORT_SMALL, "1");
    (void) send_to(fildes, ADDRESS_P1, PORT_SMALL, "2");
}

static void test_waits(void)
{
    int fildes = open_socket();
    call_t call = { .fildes = fildes, .sends = false };
    char data[SMALL_SIZE];

    (void) bind_to(fildes, INADDR_ANY, PORT_SMALL);
    start_call("SRQ_LIBC_NET_018: recv() waits", &call);
    (void) send_to(fildes, ADDRESS_P1, PORT_SMALL, "four");
    end_call(&call, 4, 0);
    start_call("SRQ_LIBC_NET_019: recv() waits, and the socket ends",
               &call);
    close_socket(fildes);
    // The same descriptor, before the thread runs again.
    fildes = open_socket();
    check("  the same descriptor", fildes, call.fildes);
    (void) bind_to(fildes, INADDR_ANY, PORT_SMALL);
    end_call(&call, -1, EBADF);

    call.sends = true;
    fill_port(fildes);
    start_call("SRQ_LIBC_NET_017: sendto() waits", &call);
    check("  a message is taken", recv(fildes, data, 1U, 0), 1);
    end_call(&call, 4, 0);
    (void) recv(fildes, data, 1U, 0);
    check("  the message of the thread", recv(fildes, data, 4U, 0), 4);
    check("  its text", memcmp(data, "last", 4U), 0);
    fill_port(fildes);
    start_call("SRQ_LIBC_NET_019: sendto() waits, and the socket ends",
               &call);
    close_socket(fildes);
    end_call(&call, -1, EBADF);
}

static void handle(int signo)
{
    (void) signo;
    handled++;
}

static int send_signal(void)
{
    const union sigval value = { .sival_int = 0 };

    return sigqueue(getpid(), SIGUSR1, value);
}

static void test_signals(void)
{
    const int fildes = open_socket();
    call_t call = { .fildes = fildes, .sends = false };
    struct sigaction action = { .sa_handler = &handle, .sa_flags = 0 };
    char data[SMALL_SIZE];

    (void) bind_to(fildes, INADDR_ANY, PORT_SMALL);
    (void) sigemptyset(&action.sa_mask);
    (void) sigaddset(&action.sa_mask, SIGUSR1);
    (void) pthread_sigmask(SIG_BLOCK, &action.sa_mask, NULL);
    (void) sigaction(SIGUSR1, &action, NULL);
    start_call("SRQ_LIBC_NET_018: a signal ends recv()", &call);
    check("  the signal", send_signal(), 0);
    end_call(&call, -1, EINTR);
    check("  the function that handles it has run", handled, 1);
    call.sends = true;
    fill_port(fildes);
    start_call("SRQ_LIBC_NET_017: a signal ends sendto()", &call);
    check("  the signal", send_signal(), 0);
    end_call(&call, -1, EINTR);

    action.sa_flags = SA_RESTART;
    (void) sigaction(SIGUSR1, &action, NULL);
    start_call("SRQ_LIBC_NET_017: with SA_RESTART, sendto() goes on",
               &call);
    (void) send_signal();
    pause_short();
    check("  the function that handles it has run", handled, 3);
    check("  sendto() waits again", returned, 0);
    (void) recv(fildes, data, 1U, 0);
    end_call(&call, 4, 0);
    (void) recv(fildes, data, 1U, 0);
    (void) recv(fildes, data, 1U, 0);
    call.sends = false;
    start_call("SRQ_LIBC_NET_018: with SA_RESTART, recv() goes on",
               &call);
    (void) send_signal();
    pause_short();
    check("  recv() waits again", returned, 0);
    (void) send_to(fildes, ADDRESS_P1, PORT_SMALL, "a");
    end_call(&call, 1, 0);
    close_socket(fildes);
}

static int get_option(int fildes, int level, int name)
{
    int value = INT_MIN;
    socklen_t length = sizeof(value);

    check("  getsockopt()", getsockopt(fildes, level, name, &value, &length),
          0);
    check("  the length of the option", length, sizeof(value));
    return value;
}

static int set_option(int fildes, int level, int name, int value)
{
    return setsockopt(fildes, level, name, &value, sizeof(value));
}

static void test_option(const char *name, int level, int option, int at_first,
                        int value, int later)
{
    const int fildes = open_socket();

    check(name, get_option(fildes, level, option), at_first);
    check("  set it", set_option(fildes, level, option, value), 0);
    check("  it is set", get_option(fildes, level, option), later);
    close_socket(fildes);
}

static void test_options(void)
{
    test_option("SRQ_LIBC_NET_016: SO_SNDBUF", SOL_SOCKET, SO_SNDBUF, 8192, 1,
                1);
    test_option("  the most", SOL_SOCKET, SO_SNDBUF, 8192, INT_MAX, 8192);
    test_option("SRQ_LIBC_NET_016: SO_RCVBUF without a port", SOL_SOCKET,
                SO_RCVBUF, 0, 100, 100);
    test_option("SRQ_LIBC_NET_016: SO_REUSEADDR", SOL_SOCKET, SO_REUSEADDR, 0,
                5, 1);
    test_option("SRQ_LIBC_NET_016: IP_TTL", IPPROTO_IP, IP_TTL, 64, 255, 255);
    test_option("SRQ_LIBC_NET_016: IP_MULTICAST_TTL", IPPROTO_IP,
                IP_MULTICAST_TTL, 1, 0, 0);
    test_option("SRQ_LIBC_NET_016: IP_MULTICAST_LOOP", IPPROTO_IP,
                IP_MULTICAST_LOOP, 1, 0, 0);
}

static void test_option_errors(void)
{
    const int fildes = open_socket();
    unsigned char byte = 7U;
    int value = 1;
    socklen_t length = 1U;

    check_error("SRQ_LIBC_NET_016: no bytes for SO_SNDBUF",
                set_option(fildes, SOL_SOCKET, SO_SNDBUF, 0), EINVAL);
    check_error("  for SO_RCVBUF", set_option(fildes, SOL_SOCKET, SO_RCVBUF,
                                              0), EINVAL);
    check_error("  IP_TTL is 0", set_option(fildes, IPPROTO_IP, IP_TTL, 0),
                EINVAL);
    check_error("  too large", set_option(fildes, IPPROTO_IP, IP_TTL, 256),
                EINVAL);
    check_error("  IP_MULTICAST_TTL is negative",
                set_option(fildes, IPPROTO_IP, IP_MULTICAST_TTL, -1), EINVAL);
    check_error("  too large",
                set_option(fildes, IPPROTO_IP, IP_MULTICAST_TTL, 256), EINVAL);
    check_error("  another option of sockets",
                set_option(fildes, SOL_SOCKET, 99, 1), ENOPROTOOPT);
    check_error("  of IPv4", set_option(fildes, IPPROTO_IP, 99, 1),
                ENOPROTOOPT);
    check_error("  another level", set_option(fildes, IPPROTO_TCP, 1, 1),
                EINVAL);
    check_error("  no value",
                setsockopt(fildes, SOL_SOCKET, SO_SNDBUF, NULL, 4U), EINVAL);
    check_error("  a value that is too short",
                setsockopt(fildes, SOL_SOCKET, SO_SNDBUF, &byte, 1U), EINVAL);
    check("SRQ_LIBC_NET_016: one byte for a multicast option",
          setsockopt(fildes, IPPROTO_IP, IP_MULTICAST_TTL, &byte, 1U), 0);
    check("  it is set", get_option(fildes, IPPROTO_IP, IP_MULTICAST_TTL), 7);
    byte = 0U;
    check("  for the other one, too",
          setsockopt(fildes, IPPROTO_IP, IP_MULTICAST_LOOP, &byte, 1U), 0);
    check("  it is set", get_option(fildes, IPPROTO_IP, IP_MULTICAST_LOOP), 0);
    check_error("  two bytes",
                setsockopt(fildes, IPPROTO_IP, IP_MULTICAST_LOOP, &value, 2U),
                EINVAL);
    check_error("  not for IP_TTL",
                setsockopt(fildes, IPPROTO_IP, IP_TTL, &byte, 1U), EINVAL);
    length = sizeof(value);
    check_error("SRQ_LIBC_NET_016: get another option",
                getsockopt(fildes, SOL_SOCKET, 99, &value, &length),
                ENOPROTOOPT);
    check_error("  of IPv4",
                getsockopt(fildes, IPPROTO_IP, 99, &value, &length),
                ENOPROTOOPT);
    check_error("  another level",
                getsockopt(fildes, IPPROTO_TCP, 1, &value, &length), EINVAL);
    value = 0;
    length = 1U;
    check("  room for one byte",
          getsockopt(fildes, IPPROTO_IP, IP_TTL, &value, &length), 0);
    check("  its length", length, 1U);
    check("  the byte", value, 64);
    close_socket(fildes);
}

// The options that change what the socket does.
static void test_buffers(void)
{
    const int fildes = open_socket();
    int late;

    (void) bind_to(fildes, INADDR_ANY, PORT_NAV);
    check("SRQ_LIBC_NET_016: SO_RCVBUF of a port",
          get_option(fildes, SOL_SOCKET, SO_RCVBUF), NAV_BYTES);
    check("  more", set_option(fildes, SOL_SOCKET, SO_RCVBUF, NAV_BYTES + 1),
          0);
    check("  it has no more", get_option(fildes, SOL_SOCKET, SO_RCVBUF),
          NAV_BYTES);
    check("  4 bytes", set_option(fildes, SOL_SOCKET, SO_RCVBUF, 4), 0);
    check("  it is set", get_option(fildes, SOL_SOCKET, SO_RCVBUF), 4);
    set_blocking(fildes, 1);
    check("  3 bytes", send_to(fildes, ADDRESS_P1, PORT_NAV, "123"), 3);
    check_error("  two more", send_to(fildes, ADDRESS_P1, PORT_NAV, "45"),
                EAGAIN);
    check("  one more", send_to(fildes, ADDRESS_P1, PORT_NAV, "4"), 1);
    check("SRQ_LIBC_NET_016: SO_SNDBUF: the longest message",
          set_option(fildes, SOL_SOCKET, SO_SNDBUF, 2), 0);
    check_error("  three bytes", send_to(fildes, ADDRESS_P1, PORT_NAV, "123"),
                EMSGSIZE);
    close_socket(fildes);

    late = open_socket();
    (void) set_option(late, SOL_SOCKET, SO_RCVBUF, 1);
    (void) bind_to(late, INADDR_ANY, PORT_SMALL);
    set_blocking(late, 1);
    check("SRQ_LIBC_NET_016: SO_RCVBUF before bind()",
          get_option(late, SOL_SOCKET, SO_RCVBUF), 1);
    (void) send_to(late, ADDRESS_P1, PORT_SMALL, "1");
    check_error("  one message", send_to(late, ADDRESS_P1, PORT_SMALL, "2"),
                EAGAIN);
    close_socket(late);
}

static int set_member(int fildes, int option, uint32_t group,
                      uint32_t interface)
{
    const struct ip_mreq request = {
        .imr_multiaddr = { .s_addr = htonl(group) },
        .imr_interface = { .s_addr = htonl(interface) }
    };

    return setsockopt(fildes, IPPROTO_IP, option, &request, sizeof(request));
}

static void test_membership(void)
{
    const int fildes = open_socket();
    struct in_addr interface = { .s_addr = 0U };
    socklen_t length = sizeof(interface);

    check_error("SRQ_LIBC_NET_016: a group without a port",
                set_member(fildes, IP_ADD_MEMBERSHIP, ADDRESS_GROUP,
                           INADDR_ANY), EINVAL);
    (void) bind_to(fildes, INADDR_ANY, PORT_GROUP);
    check_error("  a group that isn't in config.xml",
                set_member(fildes, IP_ADD_MEMBERSHIP, ADDRESS_GROUP + 1U,
                           INADDR_ANY), EACCES);
    check_error("  the address of P2",
                set_member(fildes, IP_ADD_MEMBERSHIP, ADDRESS_GROUP,
                           ADDRESS_P2), EADDRNOTAVAIL);
    check_error("  no member yet",
                set_member(fildes, IP_DROP_MEMBERSHIP, ADDRESS_GROUP,
                           INADDR_ANY), EADDRNOTAVAIL);
    check_error("  a request that is too short",
                setsockopt(fildes, IPPROTO_IP, IP_ADD_MEMBERSHIP, &interface,
                           sizeof(interface)), EINVAL);
    check("SRQ_LIBC_NET_016: join it",
          set_member(fildes, IP_ADD_MEMBERSHIP, ADDRESS_GROUP, ADDRESS_P1), 0);
    check_error("  twice",
                set_member(fildes, IP_ADD_MEMBERSHIP, ADDRESS_GROUP,
                           INADDR_ANY), EADDRINUSE);
    check("  leave it",
          set_member(fildes, IP_DROP_MEMBERSHIP, ADDRESS_GROUP, INADDR_ANY),
          0);
    check_error("SRQ_LIBC_NET_016: IP_MULTICAST_IF: the address of P2",
                set_option(fildes, IPPROTO_IP, IP_MULTICAST_IF,
                           (int) htonl(ADDRESS_P2)), EADDRNOTAVAIL);
    check_error("  an address that is too short",
                setsockopt(fildes, IPPROTO_IP, IP_MULTICAST_IF, &interface,
                           1U), EINVAL);
    check("  that of P1", set_option(fildes, IPPROTO_IP, IP_MULTICAST_IF,
                                     (int) htonl(ADDRESS_P1)), 0);
    check("  it is set", getsockopt(fildes, IPPROTO_IP, IP_MULTICAST_IF,
                                    &interface, &length), 0);
    check("  the address", ntohl(interface.s_addr), ADDRESS_P1);
    close_socket(fildes);
}

// Sends a command to P2 and receives its answer. Returns its length.
static ssize_t query(int fildes, const char *command, void *data, size_t size)
{
    struct sockaddr_in from = address_with(INADDR_ANY, 0U);
    socklen_t length = sizeof(from);
    ssize_t result;

    check("SRQ_LIBC_NET_017: to P2",
          send_to(fildes, ADDRESS_P2, PORT_DISPLAY, command),
          (int64_t) strlen(command));
    result = recvfrom(fildes, data, size, 0, (struct sockaddr *) &from,
                      &length);
    check("SRQ_LIBC_NET_018: from P2", ntohl(from.sin_addr.s_addr),
          ADDRESS_P2);
    check("  its port", ntohs(from.sin_port), PORT_DISPLAY);
    return result;
}

static void find_partner(int fildes)
{
    char data[SMALL_SIZE];
    ssize_t length = -1;

    // Until P2 has opened its port.
    set_blocking(fildes, 1);
    while (length < 0) {
        (void) send_to(fildes, ADDRESS_P2, PORT_DISPLAY, "ehello");
        for (uint32_t i = 0U; (i < 5U) && (length < 0); i++) {
            pause_short();
            length = recv(fildes, data, sizeof(data), 0);
        }
    }
    check("SRQ_LIBC_NET_018: the first answer of P2", length, 6);
    set_blocking(fildes, 0);
}

static void test_partners(void)
{
    const int fildes = open_socket();
    const int member = open_socket();
    char data[GROUP_SIZE];

    (void) bind_to(fildes, INADDR_ANY, PORT_NAV);
    (void) bind_to(member, INADDR_ANY, PORT_GROUP);
    set_blocking(member, 1);
    find_partner(fildes);
    check("SRQ_LIBC_NET_018: a message comes back",
          query(fildes, "eabc", data, sizeof(data)), 4);
    check("  its text", memcmp(data, "eabc", 4U), 0);
    check("  P2 joins the group", query(fildes, "j", data, sizeof(data)), 4);
    check("  P1 joins it, too",
          set_member(member, IP_ADD_MEMBERSHIP, ADDRESS_GROUP, INADDR_ANY), 0);
    check("SRQ_LIBC_NET_016: to both",
          send_to(fildes, ADDRESS_GROUP, PORT_GROUP, "both"), 4);
    check("  P1 has it", recv(member, data, sizeof(data), 0), 4);
    check("  P2 has it", query(fildes, "g", data, sizeof(data)), 4);
    check("  its text", memcmp(data, "both", 4U), 0);
    (void) set_option(fildes, IPPROTO_IP, IP_MULTICAST_LOOP, 0);
    check("SRQ_LIBC_NET_016: IP_MULTICAST_LOOP is 0",
          send_to(fildes, ADDRESS_GROUP, PORT_GROUP, "not P1"), 6);
    check_error("  P1 has nothing", recv(member, data, sizeof(data), 0),
                EAGAIN);
    check("  P2 has it", query(fildes, "g", data, sizeof(data)), 6);
    (void) set_option(fildes, IPPROTO_IP, IP_MULTICAST_LOOP, 1);
    (void) set_option(fildes, IPPROTO_IP, IP_MULTICAST_TTL, 0);
    check("SRQ_LIBC_NET_016: IP_MULTICAST_TTL is 0",
          send_to(fildes, ADDRESS_GROUP, PORT_GROUP, "not P2"), 6);
    check("  P1 has it", recv(member, data, sizeof(data), 0), 6);
    check("  P2 has nothing", query(fildes, "g", data, sizeof(data)), 4);
    check("  none", memcmp(data, "none", 4U), 0);
    check("  to P2 itself", query(fildes, "e", data, sizeof(data)), 1);
    check("  P2 leaves the group", query(fildes, "l", data, sizeof(data)), 4);
    close_socket(fildes);
    close_socket(member);
}

int32_t test_functions(void)
{
    test_socket();
    test_descriptors();
    test_bind();
    test_connect();
    test_local();
    test_transfer();
    test_nonblocking();
    test_waits();
    test_signals();
    test_options();
    test_option_errors();
    test_buffers();
    test_membership();
    test_partners();
    return fails;
}
