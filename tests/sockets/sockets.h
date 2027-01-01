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
 * Modified by Kirill Brazhnikov, 2027-01-01: wait_for_ports() and
 * wait_for_route(): one system call does both.
 */

/*
	What the partitions of the test of sockets share: the hosts of
	config.xml, and the helpers.

	MISRA C:2025 Rule 21.6 deviation (this header): the test prints its
	results.

	MISRA C:2025 Rule 8.9 deviation (this header): each partition has its
	own number of failures, which main() prints at the end.
*/

#ifndef SOCKETS_H
#define SOCKETS_H

#include <netdb.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>

// The hosts, as in config.xml, in the byte order of the processor.
#define ADDRESS_P1 0x0a000001U
#define ADDRESS_P2 0x0a0000c8U
#define ADDRESS_GROUP 0xef010203U
#define ADDRESS_SELF 0x7f000001U

// The ports of P1 and P2, as in their config.xml, and the sizes of two.
#define PORT_NAV 5000U
#define PORT_SMALL 5001U
#define PORT_DISPLAY 6000U
#define PORT_GROUP 7000U
#define PORT_NONE 4999U
#define SMALL_SIZE 16U
#define SMALL_COUNT 2U
#define DISPLAY_SIZE 32U

// The longest message that a system call takes, and one byte more.
#define SIZE_TOO_LARGE 65536U

static int32_t fails;

// P1/src/messages.c: the messages of the kernel. Returns its failures.
int32_t test_messages(void);

// P1/src/functions.c: the functions of sockets. Returns its failures.
int32_t test_functions(void);

// P2/src/messages.c: does what P1 asks for. Returns its failures.
int32_t serve_messages(void);

// Sleeps for 200 ms. P1 fills the port of P2 meanwhile.
void sleep_long(void);

static inline void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

// Returns the address that getaddrinfo() has given.
static inline uint32_t address_of(const struct addrinfo *info)
{
    return ntohl(((const struct sockaddr_in *) info->ai_addr)->sin_addr.s_addr);
}

// Returns its port.
static inline uint16_t port_of(const struct addrinfo *info)
{
    return ntohs(((const struct sockaddr_in *) info->ai_addr)->sin_port);
}

// Sends a message with the system call. Returns its result.
static inline int32_t send_message(uint32_t address, uint32_t port,
                                   uint32_t own_port, const void *data,
                                   size_t size)
{
    const jet_socket_route_t route = { .address = address,
                                       .port = (uint16_t) port,
                                       .own_port = (uint16_t) own_port,
                                       .flags = 0U };

    return jet_socket_send(data, size, &route);
}

// Waits until a message is in one of some ports.
static inline int32_t wait_for_ports(msection_t *lock, uint32_t ports,
                                     const pok_time_t *limit)
{
    return jet_socket_wait(lock, ports, NULL, 0U, limit);
}

// Waits until a message would not be refused because of room.
static inline int32_t wait_for_route(msection_t *lock,
                                     const jet_socket_route_t *route,
                                     uint32_t size, const pok_time_t *limit)
{
    const jet_socket_room_t room = { .route = *route, .size = size };

    return jet_socket_wait(lock, 0U, &room, 1U, limit);
}

/*
	Takes a message out of an open port, and waits for it until a limit.
	Returns EOK or the result of the wait.
*/
static inline int32_t receive_message(msection_t *lock, uint32_t id,
                                      void *data, size_t size,
                                      jet_socket_message_t *message,
                                      pok_time_t limit)
{
    int32_t ret;

    msection_enter(lock);
    ret = jet_socket_receive(id, data, size, 0U, message);
    while (ret == EAGAIN) {
        ret = wait_for_ports(lock, 1U << id, &limit);
        if (ret == EOK) {
            ret = jet_socket_receive(id, data, size, 0U, message);
        }
    }
    msection_leave(lock);
    return ret;
}

#endif // SOCKETS_H
