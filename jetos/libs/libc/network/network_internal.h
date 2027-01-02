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
 * Modified by Kirill Brazhnikov, 2027-01-01: what select() needs.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: the members of __libc_ready_t are
 * not named as functions.
 */

/*
	What the files of libc for the network share.

	MISRA C:2025 Rule 20.15 deviation (this header): the names that begin
	with two underscores are reserved for the implementation, which this is.
*/

#ifndef LIBJET_NETWORK_INTERNAL_H
#define LIBJET_NETWORK_INTERNAL_H

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>
#include <sys/select.h>
#include <uapi/socket_types.h>

/**
 * @macroname IPV4_BYTES
 *
 * @description
 * The length of an address of IPv4 in bytes: its text has one number for each.
 */
#define IPV4_BYTES 4U

/**
 * @macroname IPV4_NUMBER_MAX
 *
 * @description
 * The largest number in the text of an address: that of a byte.
 */
#define IPV4_NUMBER_MAX 255U

/**
 * @macroname IPV4_DIGITS_MAX
 *
 * @description
 * The most digits of a number in the text of an address, with zeros before it.
 */
#define IPV4_DIGITS_MAX 3U

/**
 * @macroname BYTE_SHIFT
 *
 * @description
 * By how many bits a byte moves to the place of the next one.
 */
#define BYTE_SHIFT 8U

/**
 * @macroname TOP_BYTE_SHIFT
 *
 * @description
 * By how many bits the lowest byte of a 32-bit number moves to the place of the
 * highest one: three bytes.
 */
#define TOP_BYTE_SHIFT (3U * BYTE_SHIFT)

/**
 * @macroname SECOND_BYTE_MASK
 *
 * @description
 * The bits of the second lowest byte of a number.
 */
#define SECOND_BYTE_MASK 0xff00U

/**
 * @macroname DECIMAL_BASE
 *
 * @description
 * The base of the numbers in the text of an address.
 */
#define DECIMAL_BASE 10U

/**
 * @macroname NUMBER_DIVISOR
 *
 * @description
 * What gives the first digit of a number of five digits, the most that a port
 * has.
 */
#define NUMBER_DIVISOR 10000U

/**
 * @macroname PORT_MAX
 *
 * @description
 * The largest port.
 */
#define PORT_MAX 65535U

/**
 * @macroname PORT_TEXT_BYTES
 *
 * @description
 * The length of a port as a text, with the 0 at its end.
 */
#define PORT_TEXT_BYTES 6U

/**
 * @macroname ADDRESS_LOOPBACK
 *
 * @description
 * The address of the partition itself: 127.0.0.1, in the byte order of the
 * processor.
 */
#define ADDRESS_LOOPBACK 0x7f000001U

/**
 * @macroname AI_KNOWN_FLAGS
 *
 * @description
 * All flags of getaddrinfo().
 */
#define AI_KNOWN_FLAGS \
    ((unsigned int) AI_PASSIVE | (unsigned int) AI_CANONNAME | \
     (unsigned int) AI_NUMERICHOST | (unsigned int) AI_V4MAPPED | \
     (unsigned int) AI_ALL | (unsigned int) AI_ADDRCONFIG | \
     (unsigned int) AI_NUMERICSERV)

/**
 * @macroname NI_KNOWN_FLAGS
 *
 * @description
 * All flags of getnameinfo().
 */
#define NI_KNOWN_FLAGS \
    ((unsigned int) NI_NUMERICHOST | (unsigned int) NI_NUMERICSERV | \
     (unsigned int) NI_NOFQDN | (unsigned int) NI_NAMEREQD | \
     (unsigned int) NI_DGRAM | (unsigned int) NI_NUMERICSCOPE)

/**
 * @typename __libc_addrinfo_t
 *
 * @description
 * What getaddrinfo() allocates: the structure for the caller, which
 * freeaddrinfo() gets back, with all that it points to.
 */
typedef struct {
    struct addrinfo info; /**< The structure for the caller, always first. */
    struct sockaddr_in address; /**< The address. */
    char name[HOST_NAME_MAX + 1]; /**< The canonical name. */
} __libc_addrinfo_t;

/**
 * @macroname MULTICAST_MASK
 *
 * @description
 * The bits that tell whether an address is that of a multicast group.
 */
#define MULTICAST_MASK 0xf0000000U

/**
 * @macroname MULTICAST_BITS
 *
 * @description
 * What these bits are then: the addresses 224.0.0.0 to 239.255.255.255.
 */
#define MULTICAST_BITS 0xe0000000U

/**
 * @macroname MESSAGE_SIZE_MAX
 *
 * @description
 * The longest message that a port can have in the configuration, in bytes: the
 * most that SO_SNDBUF can be.
 */
#define MESSAGE_SIZE_MAX 8192

/**
 * @macroname SOCK_FLAGS
 *
 * @description
 * The flags that the type of socket() can have.
 */
#define SOCK_FLAGS \
    ((unsigned int) SOCK_NONBLOCK | (unsigned int) SOCK_CLOEXEC | \
     (unsigned int) SOCK_CLOFORK)

/**
 * @macroname TTL_DEFAULT
 *
 * @description
 * The value of IP_TTL that a socket has at first.
 */
#define TTL_DEFAULT 64

/**
 * @macroname TTL_MAX
 *
 * @description
 * The largest value of IP_TTL and IP_MULTICAST_TTL.
 */
#define TTL_MAX 255

/**
 * @typename __libc_socket_t
 *
 * @description
 * A socket of the partition. The addresses and the ports are in the byte order
 * of the processor.
 */
typedef struct {
    uint32_t serial; /**< Another one for each socket with this descriptor. */
    unsigned int waiting; /**< How many threads wait for it. */
    bool is_nonblocking; /**< Whether no function waits (FIONBIO). */

    bool has_port; /**< Whether it has an open port in the kernel. */
    uint32_t id; /**< The id of this port. */
    uint32_t port_bytes; /**< How many bytes may wait in it at most. */
    uint32_t address; /**< Its own address, or INADDR_ANY. */
    uint16_t port; /**< Its own port, or 0. */

    bool is_connected; /**< Whether connect() has set a peer. */
    uint32_t peer_address; /**< The address of the peer. */
    uint16_t peer_port; /**< The port of the peer. */

    int receive_buffer; /**< SO_RCVBUF, or 0 for as much as possible. */
    int send_buffer; /**< SO_SNDBUF: the longest message that it sends. */
    int reuse_address; /**< SO_REUSEADDR: kept, but without an effect. */
    int ttl; /**< IP_TTL: kept, but without an effect. */
    int multicast_ttl; /**< IP_MULTICAST_TTL: 0 for this partition only. */
    int multicast_loop; /**< IP_MULTICAST_LOOP: also to this partition. */
    uint32_t interface; /**< IP_MULTICAST_IF, or INADDR_ANY. */
} __libc_socket_t;

/**
 * @macroname TIME_USECS_PER_SEC
 *
 * @description
 * How many microseconds a second has.
 */
#define TIME_USECS_PER_SEC 1000000

/**
 * @macroname SELECT_AT_ONCE
 *
 * @description
 * The time limit of a select() that doesn't wait. The system time is never 0
 * any more when a partition runs.
 */
#define SELECT_AT_ONCE 0

/**
 * @typename __libc_ready_t
 *
 * @description
 * For what select() is to look at descriptors, or what it has found.
 */
typedef struct {
    uint32_t reading; /**< A bit for each one that is ready for reading. */
    uint32_t writing; /**< A bit for each one that is ready for writing. */
    uint32_t error; /**< A bit for each one with an exceptional condition. */
} __libc_ready_t;

/**
 * @typename __libc_select_wait_t
 *
 * @description
 * What ends the wait of select(), as jet_socket_wait() of the kernel takes it.
 */
typedef struct {
    uint32_t ports; /**< A bit for each port with sockets that receive. */
    uint32_t nrooms; /**< How many sockets send to a full port. */
    jet_socket_room_t rooms[FD_SETSIZE]; /**< To which ports they send. */
} __libc_select_wait_t;

/*
	How many threads wait in select(). It is here and not in select.c, so
	that a program without select() doesn't get it.
*/
extern unsigned int __libc_selecting;

/** @prototypes */

/*
	Gives the socket of a descriptor, or NULL. Then error is EBADF, or
	ENOTSOCK if the descriptor refers to something else. In
	__libc_thread_section, as the next ones.
*/
__libc_socket_t *__libc_socket_find(int fildes, int *error);

// Opens a port in the kernel for a socket. Returns 0 or the error number.
int __libc_socket_open_port(__libc_socket_t *sock, uint32_t address,
                            uint16_t port);

// Closes a socket, and wakes the threads that wait for it.
void __libc_socket_close(int fildes, __libc_socket_t *sock);

/*
	Lets the threads that wait in select() look at their descriptors again,
	after a socket has changed.
*/
void __libc_select_wake(void);

/*
	Looks for the next message for a socket, which has a port, and discards
	all others before it. Returns 0, or EAGAIN if there is none.
*/
int __libc_socket_look(const __libc_socket_t *sock,
                       jet_socket_message_t *message);

/*
	Waits until a message is in the port of a socket, or, if route isn't
	NULL, until there is room for one. Returns 0, EINTR or EDEADLK. After
	that, the socket may be another one.
*/
int __libc_socket_wait(__libc_socket_t *sock, const jet_socket_route_t *route,
                       size_t size, uint64_t *place);

/*
	Reads an address of the application. Returns 0, EINVAL if it is too
	short or EAFNOSUPPORT if it isn't one of IPv4.
*/
int __libc_read_address(const struct sockaddr *from, socklen_t length,
                        uint32_t *address, uint16_t *port);

// Writes an address for the application, as much as has room.
void __libc_write_address(uint32_t address, uint16_t port, struct sockaddr *to,
                          socklen_t *length);

// Whether an address is that of a multicast group.
static inline bool __libc_is_multicast(uint32_t address)
{
    return (address & MULTICAST_MASK) == MULTICAST_BITS;
}

// Whether a partition with this address may name another as its own.
static inline bool __libc_is_own_address(uint32_t address, uint32_t own)
{
    return (address == INADDR_ANY) || ((own != 0U) && (address == own));
}

/*
	Writes a number of at most five digits, without zeros before it and
	without a 0 at its end. Returns how many digits it has.
*/
size_t __libc_write_number(unsigned int number, char *text);

/** @endprototypes */

// A set has a bit for each descriptor, and the kernel a place for each one.
_Static_assert((FD_SETSIZE == OPEN_MAX) &&
               ((unsigned int) FD_SETSIZE <= JET_SOCKET_ROOMS_MAX),
               "select() has to know all descriptors");

// byteorder.c always changes the order of the bytes.
_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__,
               "the processor keeps the lowest byte first");

#endif /* LIBJET_NETWORK_INTERNAL_H */
