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
	The <netinet/in.h> header of libc: the addresses of IPv4
	(jetos/libs/libc/docs, chapter "Network"). Those of IPv6 are an option
	of the standard that the profile doesn't have.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <netinet/in.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.
*/
#ifndef _LIBJET_NETINET_IN_H
#define _LIBJET_NETINET_IN_H

#include <stdint.h>
#include <sys/socket.h>

/**
 * @macroname INET_ADDRSTRLEN
 *
 * @description
 * The length of an address as a text, with the 0 at its end, in characters: 16.
 */
#define INET_ADDRSTRLEN 16

/**
 * @name Special addresses
 * In the byte order of the processor, as htonl() takes them.
 * @{
 */

/**
 * @macroname INADDR_ANY
 *
 * @description
 * Any address of the partition: 0.0.0.0.
 */
#define INADDR_ANY 0x0U

/**
 * @macroname INADDR_BROADCAST
 *
 * @description
 * All partitions: 255.255.255.255.
 */
#define INADDR_BROADCAST 0xffffffffU

/** @} */

/**
 * @name Protocols
 * Only UDP is supported, for sockets of the type @p{SOCK_DGRAM}.
 * @{
 */

/**
 * @macroname IPPROTO_IP
 *
 * @description
 * The protocol of IPv4 itself.
 */
#define IPPROTO_IP 0

/**
 * @macroname IPPROTO_ICMP
 *
 * @description
 * Control messages: not supported.
 */
#define IPPROTO_ICMP 1

/**
 * @macroname IPPROTO_TCP
 *
 * @description
 * A stream of bytes: not supported.
 */
#define IPPROTO_TCP 6

/**
 * @macroname IPPROTO_UDP
 *
 * @description
 * Messages.
 */
#define IPPROTO_UDP 17

/** @} */

/**
 * @typename in_port_t
 *
 * @description
 * A port: the number of a socket at an address.
 */
typedef uint16_t in_port_t;

/**
 * @typename in_addr_t
 *
 * @description
 * An address of IPv4.
 */
typedef uint32_t in_addr_t;

/**
 * @typename struct in_addr
 *
 * @description
 * An address of IPv4, as a structure.
 */
struct in_addr {
    in_addr_t s_addr; /**< The address, in network byte order. */
};

/**
 * @typename struct sockaddr_in
 *
 * @description
 * An address of a socket of the family @p{AF_INET}.
 */
struct sockaddr_in {
    sa_family_t sin_family; /**< Its family: @p{AF_INET}. */
    in_port_t sin_port; /**< The port, in network byte order. */
    struct in_addr sin_addr; /**< The address of IPv4. */
    /** Not used: so it is as long as a struct sockaddr. */
    uint8_t __sin_unused[__SA_DATA_BYTES - sizeof(in_port_t) -
                         sizeof(struct in_addr)];
};

/** @prototypes */
uint32_t htonl(uint32_t hostlong);
uint16_t htons(uint16_t hostshort);
uint32_t ntohl(uint32_t netlong);
uint16_t ntohs(uint16_t netshort);
/** @endprototypes */

/**
 * @name Options of IPv4
 * The names of the options of the level @p{IPPROTO_IP}, for getsockopt() and
 * setsockopt(). FACE requires them; the standard doesn't have them.
 * @{
 */

/**
 * @macroname IP_TTL
 *
 * @description
 * Kept, but without an effect: there are no routers.
 */
#define IP_TTL 2

/**
 * @macroname IP_MULTICAST_IF
 *
 * @description
 * The own address from which messages to a group go: a struct in_addr.
 */
#define IP_MULTICAST_IF 32

/**
 * @macroname IP_MULTICAST_TTL
 *
 * @description
 * With 0, a message to a group only goes to the partition itself.
 */
#define IP_MULTICAST_TTL 33

/**
 * @macroname IP_MULTICAST_LOOP
 *
 * @description
 * With 0, a message to a group doesn't go to the partition itself.
 */
#define IP_MULTICAST_LOOP 34

/**
 * @macroname IP_ADD_MEMBERSHIP
 *
 * @description
 * The port joins a group: a struct ip_mreq.
 */
#define IP_ADD_MEMBERSHIP 35

/**
 * @macroname IP_DROP_MEMBERSHIP
 *
 * @description
 * The port leaves a group: a struct ip_mreq.
 */
#define IP_DROP_MEMBERSHIP 36

/** @} */

/*
 * The standard has no structure for a multicast group of IPv4. An application
 * that asks for its edition of 2024 may use the name for something else.
 */
#if !(defined(_POSIX_C_SOURCE) && (_POSIX_C_SOURCE >= 202405L)) && \
    !(defined(_XOPEN_SOURCE) && (_XOPEN_SOURCE >= 800))
/**
 * @typename struct ip_mreq
 * @description
 * A multicast group, for setsockopt().
 */
struct ip_mreq {
    struct in_addr imr_multiaddr; /**< The address of the group. */
    struct in_addr imr_interface; /**< The own address, or INADDR_ANY. */
};
#endif

#endif /* _LIBJET_NETINET_IN_H */
