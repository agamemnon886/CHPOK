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
	The <netdb.h> header of libc: the names of hosts (jetos/libs/libc/docs,
	chapter "Network"). Only the functions of the profile are there, and
	what they need.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <netdb.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.
*/
#ifndef _LIBJET_NETDB_H
#define _LIBJET_NETDB_H

#include <netinet/in.h>
#include <sys/socket.h>

/**
 * @macroname IPPORT_RESERVED
 *
 * @description
 * The highest port that the Internet keeps for known services.
 */
#define IPPORT_RESERVED 1023

/**
 * @name Flags of getaddrinfo()
 * What the caller wants (ai_flags).
 * @{
 */

/**
 * @macroname AI_PASSIVE
 *
 * @description
 * An address for bind().
 */
#define AI_PASSIVE 0x1

/**
 * @macroname AI_CANONNAME
 *
 * @description
 * Also the canonical name.
 */
#define AI_CANONNAME 0x2

/**
 * @macroname AI_NUMERICHOST
 *
 * @description
 * The host is an address, not a name.
 */
#define AI_NUMERICHOST 0x4

/**
 * @macroname AI_V4MAPPED
 *
 * @description
 * Addresses of IPv4 for IPv6: no effect.
 */
#define AI_V4MAPPED 0x8

/**
 * @macroname AI_ALL
 *
 * @description
 * Addresses of IPv6 and of IPv4: no effect.
 */
#define AI_ALL 0x10

/**
 * @macroname AI_ADDRCONFIG
 *
 * @description
 * Only if the partition has an address itself.
 */
#define AI_ADDRCONFIG 0x20

/**
 * @macroname AI_NUMERICSERV
 *
 * @description
 * The service is a port.
 */
#define AI_NUMERICSERV 0x400

/** @} */

/**
 * @name Flags of getnameinfo()
 * What the caller wants.
 * @{
 */

/**
 * @macroname NI_NUMERICHOST
 *
 * @description
 * The address instead of the name.
 */
#define NI_NUMERICHOST 0x1

/**
 * @macroname NI_NUMERICSERV
 *
 * @description
 * The port instead of the service: always so.
 */
#define NI_NUMERICSERV 0x2

/**
 * @macroname NI_NOFQDN
 *
 * @description
 * Only the part of the name before its first point.
 */
#define NI_NOFQDN 0x4

/**
 * @macroname NI_NAMEREQD
 *
 * @description
 * A host without a name is an error.
 */
#define NI_NAMEREQD 0x8

/**
 * @macroname NI_DGRAM
 *
 * @description
 * The service is one of messages: no effect.
 */
#define NI_DGRAM 0x10

/**
 * @macroname NI_NUMERICSCOPE
 *
 * @description
 * The number of a scope of IPv6: no effect.
 */
#define NI_NUMERICSCOPE 0x20

/** @} */

/**
 * @name Errors
 * What getaddrinfo() and getnameinfo() return if they fail.
 * @{
 */

/**
 * @macroname EAI_BADFLAGS
 *
 * @description
 * The flags are wrong.
 */
#define EAI_BADFLAGS (-1)

/**
 * @macroname EAI_NONAME
 *
 * @description
 * There is no such name.
 */
#define EAI_NONAME (-2)

/**
 * @macroname EAI_AGAIN
 *
 * @description
 * The name is not known yet: never.
 */
#define EAI_AGAIN (-3)

/**
 * @macroname EAI_FAIL
 *
 * @description
 * Another error: never.
 */
#define EAI_FAIL (-4)

/**
 * @macroname EAI_FAMILY
 *
 * @description
 * The address family is not supported.
 */
#define EAI_FAMILY (-6)

/**
 * @macroname EAI_SOCKTYPE
 *
 * @description
 * The type of socket is not supported.
 */
#define EAI_SOCKTYPE (-7)

/**
 * @macroname EAI_SERVICE
 *
 * @description
 * There is no such service.
 */
#define EAI_SERVICE (-8)

/**
 * @macroname EAI_MEMORY
 *
 * @description
 * There is not enough memory.
 */
#define EAI_MEMORY (-10)

/**
 * @macroname EAI_SYSTEM
 *
 * @description
 * An error that is in errno: never.
 */
#define EAI_SYSTEM (-11)

/**
 * @macroname EAI_OVERFLOW
 *
 * @description
 * A buffer is too small.
 */
#define EAI_OVERFLOW (-12)

/** @} */

/**
 * @typename struct addrinfo
 *
 * @description
 * An address of a socket, as getaddrinfo() gives it, or what the caller wants.
 */
struct addrinfo {
    int ai_flags; /**< The flags. */
    int ai_family; /**< The address family. */
    int ai_socktype; /**< The type of socket. */
    int ai_protocol; /**< The protocol. */
    socklen_t ai_addrlen; /**< The length of the address, in bytes. */
    struct sockaddr *ai_addr; /**< The address. */
    char *ai_canonname; /**< The canonical name of the host, or NULL. */
    struct addrinfo *ai_next; /**< The next address, or NULL. */
};

/** @prototypes */
void freeaddrinfo(struct addrinfo *ai);
int getaddrinfo(const char *nodename, const char *servname,
                const struct addrinfo *hints, struct addrinfo **res);
int getnameinfo(const struct sockaddr *sa, socklen_t salen, char *node,
                socklen_t nodelen, char *service, socklen_t servicelen,
                int flags);
/** @endprototypes */

#endif /* _LIBJET_NETDB_H */
