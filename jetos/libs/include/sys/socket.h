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
	The <sys/socket.h> header of libc: the addresses of sockets
	(jetos/libs/libc/docs, chapter "Network"). The profile has no function
	for sockets yet.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <sys/socket.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.
*/
#ifndef _LIBJET_SYS_SOCKET_H
#define _LIBJET_SYS_SOCKET_H

/**
 * @name Address families
 * The kinds of addresses. Only those of IPv4 are supported.
 * @{
 */

/**
 * @macroname AF_UNSPEC
 *
 * @description
 * No family, or any.
 */
#define AF_UNSPEC 0

/**
 * @macroname AF_INET
 *
 * @description
 * IPv4: struct sockaddr_in.
 */
#define AF_INET 2

/** @} */

/**
 * @name Types of sockets
 * How a socket transports data. Only messages are supported.
 * @{
 */

/**
 * @macroname SOCK_STREAM
 *
 * @description
 * A stream of bytes: not supported.
 */
#define SOCK_STREAM 1

/**
 * @macroname SOCK_DGRAM
 *
 * @description
 * Messages, each one by itself.
 */
#define SOCK_DGRAM 2

/** @} */

/**
 * @macroname __SA_DATA_BYTES
 *
 * @description
 * How many bytes an address has behind its family, in struct sockaddr.
 */
#define __SA_DATA_BYTES 14U

/**
 * @typename socklen_t
 *
 * @description
 * The length of an address of a socket, or of an option, in bytes.
 */
typedef unsigned int socklen_t;

/**
 * @typename sa_family_t
 *
 * @description
 * An address family.
 */
typedef unsigned short sa_family_t;

/**
 * @typename struct sockaddr
 *
 * @description
 * An address of a socket, of any family.
 */
struct sockaddr {
    sa_family_t sa_family; /**< Its family. */
    char sa_data[__SA_DATA_BYTES]; /**< The address itself. */
};

#endif /* _LIBJET_SYS_SOCKET_H */
