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

#include <sys/types.h>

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

/**
 * @macroname SOCK_NONBLOCK
 *
 * @description
 * With the type, for socket(): no function waits for this socket.
 */
#define SOCK_NONBLOCK 0x800

/**
 * @macroname SOCK_CLOEXEC
 *
 * @description
 * With the type, for socket(): no effect, as no partition starts another
 * program.
 */
#define SOCK_CLOEXEC 0x80000

/**
 * @macroname SOCK_CLOFORK
 *
 * @description
 * With the type, for socket(): no effect, as no partition has a second process.
 */
#define SOCK_CLOFORK 0x100000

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

/**
 * @name Options of a socket
 * The level of the options that every socket has, and their names, for
 * getsockopt() and setsockopt().
 * @{
 */

/**
 * @macroname SOL_SOCKET
 *
 * @description
 * The level of these options.
 */
#define SOL_SOCKET 1

/**
 * @macroname SO_REUSEADDR
 *
 * @description
 * Kept, but without an effect: a port is in one socket only.
 */
#define SO_REUSEADDR 2

/**
 * @macroname SO_SNDBUF
 *
 * @description
 * The longest message that the socket sends, in bytes.
 */
#define SO_SNDBUF 7

/**
 * @macroname SO_RCVBUF
 *
 * @description
 * How many bytes may wait in the port together, but at least one message.
 */
#define SO_RCVBUF 8

/** @} */

/**
 * @name Flags of messages
 * How send() and recv() treat a message.
 * @{
 */

/**
 * @macroname MSG_OOB
 *
 * @description
 * Urgent data: not supported.
 */
#define MSG_OOB 0x1

/**
 * @macroname MSG_PEEK
 *
 * @description
 * The message that is received stays in the port.
 */
#define MSG_PEEK 0x2

/**
 * @macroname MSG_EOR
 *
 * @description
 * The end of a record: not supported.
 */
#define MSG_EOR 0x80

/**
 * @macroname MSG_WAITALL
 *
 * @description
 * No effect, as a message always comes as a whole.
 */
#define MSG_WAITALL 0x100

/**
 * @macroname MSG_NOSIGNAL
 *
 * @description
 * No effect, as no message raises a signal.
 */
#define MSG_NOSIGNAL 0x4000

/** @} */

/**
 * @typename struct sockaddr_storage
 * @description
 * An object that is large enough for each kind of address.
 */
struct sockaddr_storage {
    sa_family_t ss_family; /**< The family of the address. */
    /** Not used: it has the alignment that each address needs. */
    unsigned long long __ss_unused[2];
};

/** @prototypes */

// Makes a socket for messages of IPv4. Returns its descriptor.
int socket(int domain, int type, int protocol);

// Gives a socket its own address: a port that the configuration allows.
int bind(int fildes, const struct sockaddr *address, socklen_t address_len);

// Sets the peer of a socket, or removes it (AF_UNSPEC).
int connect(int fildes, const struct sockaddr *address, socklen_t address_len);

// Tells the own address of a socket.
int getsockname(int fildes, struct sockaddr *address, socklen_t *address_len);

// Tells the address of its peer.
int getpeername(int fildes, struct sockaddr *address, socklen_t *address_len);

// Tells an option of a socket.
int getsockopt(int fildes, int level, int option_name, void *option_value,
               socklen_t *option_len);

// Sets an option of a socket.
int setsockopt(int fildes, int level, int option_name, const void *option_value,
               socklen_t option_len);

// Receives a message. Returns its length, or that of the buffer if it is less.
ssize_t recv(int fildes, void *buffer, size_t length, int flags);

// The same, and tells who has sent it.
ssize_t recvfrom(int fildes, void *buffer, size_t length, int flags,
                 struct sockaddr *address, socklen_t *address_len);

// Sends a message to the peer. Returns its length.
ssize_t send(int fildes, const void *buffer, size_t length, int flags);

// Sends a message to an address, or to the peer if this is NULL.
ssize_t sendto(int fildes, const void *message, size_t length, int flags,
               const struct sockaddr *dest_addr, socklen_t dest_len);

/** @endprototypes */

#endif /* _LIBJET_SYS_SOCKET_H */
