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
 * Modified by Kirill Brazhnikov, 2027-01-01: connect() wakes the threads in
 * select().
 */

// bind() and connect() of libc.

/**
 * @file
 * bind() and connect(): the own address of a socket, and that of its peer.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "network_internal.h"

/**
 * @funcname bind
 *
 * @description
 * Gives a socket its own address (POSIX): an address of the partition and a
 * port that the configuration allows. From now on, messages to this port are
 * kept for the socket. A socket with 127.0.0.1 only gets messages that the
 * partition sends to this address, and one with the address of the partition
 * only those to that one.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{address, const struct sockaddr *, [in] The address: a struct
 *   sockaddr_in.}
 * @row{address_len, socklen_t, [in] Its length.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @row{posix_config_address, const uint32_t, The address of the partition, or
 *   0}
 * @endtable
 *
 * @locals
 * @table
 * @row{own, uint32_t, The address}
 * @row{port, uint16_t, The port}
 * @row{error, int, The error number, 0 if there is none}
 * @row{sock, __libc_socket_t *, The socket}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_BIND_BIND_01}: If @p fildes is not an open descriptor,
 *   @p bind() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_BIND_01}
 * - @hlrid{HLRQ_LIBC_BIND_BIND_02}: If @p fildes is an open descriptor of
 *   something else, @p bind() shall set @p errno to @p{ENOTSOCK} and return -1.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_BIND_01}
 * - @hlrid{HLRQ_LIBC_BIND_BIND_03}: If the socket has no port, the address is
 *   that of the partition, 127.0.0.1 or @p{INADDR_ANY}, and the port is free
 *   and in the configuration, or 0 and any port is free, @p bind() shall give
 *   the socket this address and port and return 0.
 *   @traced_from{SRQ_LIBC_NET_013}
 *   @traces_to{LLRQ_LIBC_BIND_BIND_02}
 * - @hlrid{HLRQ_LIBC_BIND_BIND_04}: If @p address is NULL or too short,
 *   @p bind() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_BIND_03}
 * - @hlrid{HLRQ_LIBC_BIND_BIND_05}: If @p address is one of another family,
 *   @p bind() shall set @p errno to @p{EAFNOSUPPORT} and return -1.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_BIND_03}
 * - @hlrid{HLRQ_LIBC_BIND_BIND_06}: If the socket has a port already, @p bind()
 *   shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_BIND_04}
 * - @hlrid{HLRQ_LIBC_BIND_BIND_07}: If the address is none of the partition,
 *   @p bind() shall set @p errno to @p{EADDRNOTAVAIL} and return -1.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_BIND_05}
 * - @hlrid{HLRQ_LIBC_BIND_BIND_08}: If the configuration does not give the
 *   partition the port, or the port is not free, @p bind() shall set @p errno
 *   to @p{EACCES} or @p{EADDRINUSE} and return -1.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_BIND_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_BIND_BIND_01}: If @p{__libc_socket_find()} returns NULL
 *   for @p{fildes}, @p bind() shall set @p errno to the error that it gives and
 *   return -1.
 *   @traced_from{HLRQ_LIBC_BIND_BIND_01, HLRQ_LIBC_BIND_BIND_02}
 * - @llrid{LLRQ_LIBC_BIND_BIND_02}: If @p{__libc_read_address()} returns 0 for
 *   @p{address}, @p has_port of the socket is false, and
 *   @p{__libc_is_own_address()} returns true for the address or it is
 *   @p{ADDRESS_LOOPBACK}, @p bind() shall call @p{__libc_socket_open_port()}
 *   once with the socket, the address and the port, and return 0 if this
 *   returns 0, and otherwise set @p errno to its result and return -1.
 *   @traced_from{HLRQ_LIBC_BIND_BIND_03, HLRQ_LIBC_BIND_BIND_08}
 * - @llrid{LLRQ_LIBC_BIND_BIND_03}: If @p{__libc_read_address()} returns an
 *   error number, @p bind() shall set @p errno to it and return -1.
 *   @traced_from{HLRQ_LIBC_BIND_BIND_04, HLRQ_LIBC_BIND_BIND_05}
 * - @llrid{LLRQ_LIBC_BIND_BIND_04}: If @p{__libc_read_address()} returns 0 and
 *   @p has_port of the socket is true, @p bind() shall set @p errno to
 *   @p{EINVAL} and return -1.
 *   @traced_from{HLRQ_LIBC_BIND_BIND_06}
 * - @llrid{LLRQ_LIBC_BIND_BIND_05}: If @p{__libc_read_address()} returns 0,
 *   @p has_port is false, @p{__libc_is_own_address()} returns false for the
 *   address and it is not @p{ADDRESS_LOOPBACK}, @p bind() shall set @p errno to
 *   @p{EADDRNOTAVAIL} and return -1.
 *   @traced_from{HLRQ_LIBC_BIND_BIND_07}
 *
 * @design
 * 1. Set @p own to @p{INADDR_ANY}. @llrref{LLRQ_LIBC_BIND_BIND_02}
 * 2. Set @p port to @p{0U}. @llrref{LLRQ_LIBC_BIND_BIND_02}
 * 3. Set @p error to @p 0. @llrref{LLRQ_LIBC_BIND_BIND_02}
 * 4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_BIND_BIND_01}, @llrref{LLRQ_LIBC_BIND_BIND_02},
 *    @llrref{LLRQ_LIBC_BIND_BIND_03}, @llrref{LLRQ_LIBC_BIND_BIND_04},
 *    @llrref{LLRQ_LIBC_BIND_BIND_05}
 * 5. Set @p sock to @p{__libc_socket_find(fildes, &error)}.
 *    @llrref{LLRQ_LIBC_BIND_BIND_01}
 * 6. If @p sock is not NULL: @llrref{LLRQ_LIBC_BIND_BIND_02},
 *    @llrref{LLRQ_LIBC_BIND_BIND_03}, @llrref{LLRQ_LIBC_BIND_BIND_04},
 *    @llrref{LLRQ_LIBC_BIND_BIND_05}
 *    1. Set @p error to
 *       @p{__libc_read_address(address, address_len, &own, &port)}.
 *       @llrref{LLRQ_LIBC_BIND_BIND_03}
 *    2. If @p error is equal to @p 0 and @p{sock->has_port} is true:
 *       @llrref{LLRQ_LIBC_BIND_BIND_04}
 *       1. Set @p error to @p{EINVAL}.
 *    3. Otherwise, if @p error is equal to @p 0,
 *       @p{__libc_is_own_address(own, posix_config_address)} is false and
 *       @p own is not equal to @p{ADDRESS_LOOPBACK}:
 *       @llrref{LLRQ_LIBC_BIND_BIND_05}
 *       1. Set @p error to @p{EADDRNOTAVAIL}.
 *    4. Otherwise, if @p error is equal to @p 0:
 *       @llrref{LLRQ_LIBC_BIND_BIND_02}
 *       1. Set @p error to @p{__libc_socket_open_port(sock, own, port)}.
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_BIND_BIND_01}, @llrref{LLRQ_LIBC_BIND_BIND_02},
 *    @llrref{LLRQ_LIBC_BIND_BIND_03}, @llrref{LLRQ_LIBC_BIND_BIND_04},
 *    @llrref{LLRQ_LIBC_BIND_BIND_05}
 * 8. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_BIND_BIND_01},
 *    @llrref{LLRQ_LIBC_BIND_BIND_02}, @llrref{LLRQ_LIBC_BIND_BIND_03},
 *    @llrref{LLRQ_LIBC_BIND_BIND_04}, @llrref{LLRQ_LIBC_BIND_BIND_05}
 *
 * @calls
 * - msection_enter()
 * - `__libc_socket_find()`
 * - `__libc_read_address()`
 * - `__libc_is_own_address()`
 * - `__libc_socket_open_port()`
 * - msection_leave()
 * - `__libc_result()`
 */
int bind(int fildes, const struct sockaddr *address, socklen_t address_len)
{
    uint32_t own = INADDR_ANY;
    uint16_t port = 0U;
    int error = 0;
    __libc_socket_t *sock;

    msection_enter(&__libc_thread_section);
    sock = __libc_socket_find(fildes, &error);
    if (sock != NULL) {
        error = __libc_read_address(address, address_len, &own, &port);
        if (error != 0) {
            // No address of IPv4.
        } else if (sock->has_port) {
            error = EINVAL;
        } else if (!__libc_is_own_address(own, posix_config_address)
                   && (own != ADDRESS_LOOPBACK)) {
            error = EADDRNOTAVAIL;
        } else {
            error = __libc_socket_open_port(sock, own, port);
        }
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}

/**
 * @funcname is_reset
 *
 * @description
 * Whether an address for connect() removes the peer.
 *
 * @params
 * @table
 * @row{address, const struct sockaddr *, [in] The address, or NULL.}
 * @row{length, socklen_t, [in] Its length.}
 * @endtable
 *
 * @return Whether its family is AF_UNSPEC.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{family, sa_family_t, The family}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_BIND_IS_RESET_01}: If @p address is long enough for a
 *   family and this is @p{AF_UNSPEC}, @p is_reset() shall return true.
 *   @traced_from{SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_BIND_IS_RESET_01}
 * - @hlrid{HLRQ_LIBC_BIND_IS_RESET_02}: If it is NULL, too short or of another
 *   family, @p is_reset() shall return false.
 *   @traced_from{SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_BIND_IS_RESET_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_BIND_IS_RESET_01}: If @p address is not NULL, @p length is
 *   not less than the size of a @p{sa_family_t}, and @p sa_family at @p address
 *   is @p{AF_UNSPEC}, @p is_reset() shall return true.
 *   @traced_from{HLRQ_LIBC_BIND_IS_RESET_01}
 * - @llrid{LLRQ_LIBC_BIND_IS_RESET_02}: If @p address is NULL, @p length is
 *   less than this size, or @p sa_family is not @p{AF_UNSPEC}, @p is_reset()
 *   shall return false.
 *   @traced_from{HLRQ_LIBC_BIND_IS_RESET_02}
 *
 * @design
 * 1. Set @p family to @p{(sa_family_t) AF_INET}.
 *    @llrref{LLRQ_LIBC_BIND_IS_RESET_02}
 * 2. If @p address is not NULL and @p length is greater than or equal to the
 *    size of @p{family}: @llrref{LLRQ_LIBC_BIND_IS_RESET_01},
 *    @llrref{LLRQ_LIBC_BIND_IS_RESET_02}
 *    1. Set @p family to @p{address->sa_family}.
 * 3. Return whether @p family is equal to @p{(sa_family_t) AF_UNSPEC}.
 *    @llrref{LLRQ_LIBC_BIND_IS_RESET_01}, @llrref{LLRQ_LIBC_BIND_IS_RESET_02}
 *
 * @calls
 * None.
 */
static bool is_reset(const struct sockaddr *address, socklen_t length)
{
    sa_family_t family = (sa_family_t) AF_INET;

    if ((address != NULL) && (length >= sizeof(family))) {
        family = address->sa_family;
    }

    return family == (sa_family_t) AF_UNSPEC;
}

/**
 * @funcname set_peer
 *
 * @description
 * Sets the peer of a socket. A socket without a port gets one that is free, so
 * that the peer can answer; if there is none, the socket can only send. Called
 * in the critical section of the threads.
 *
 * @params
 * @table
 * @row{sock, __libc_socket_t *, [in,out] The socket.}
 * @row{address, const struct sockaddr *, [in] The address of the peer.}
 * @row{length, socklen_t, [in] Its length.}
 * @endtable
 *
 * @return 0, EINVAL, EAFNOSUPPORT or EADDRNOTAVAIL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @row{peer, uint32_t, The address of the peer}
 * @row{port, uint16_t, Its port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_BIND_SET_PEER_01}: If @p address is an address of IPv4 and
 *   neither the address nor the port is 0, @p set_peer() shall make it the peer
 *   of the socket, give the socket a free port if it has none, and return 0.
 *   @traced_from{SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_BIND_SET_PEER_01, LLRQ_LIBC_BIND_SET_PEER_02,
 *     LLRQ_LIBC_BIND_SET_PEER_03}
 * - @hlrid{HLRQ_LIBC_BIND_SET_PEER_02}: If @p address is no address of IPv4,
 *   @p set_peer() shall return the error number.
 *   @traced_from{SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_BIND_SET_PEER_04}
 * - @hlrid{HLRQ_LIBC_BIND_SET_PEER_03}: If the address is @p{INADDR_ANY} or the
 *   port is 0, @p set_peer() shall return @p{EADDRNOTAVAIL}.
 *   @traced_from{SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_BIND_SET_PEER_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_BIND_SET_PEER_01}: If @p{__libc_read_address()} returns 0
 *   and neither the address nor the port is 0, @p set_peer() shall set
 *   @p is_connected of the socket to true and its @p peer_address and
 *   @p peer_port to them, and return 0.
 *   @traced_from{HLRQ_LIBC_BIND_SET_PEER_01}
 * - @llrid{LLRQ_LIBC_BIND_SET_PEER_02}: If in this case @p has_port of the
 *   socket is false, @p set_peer() shall call @p{__libc_socket_open_port()}
 *   once before that with the socket, @p{INADDR_ANY} and the port 0, and
 *   discard the result.
 *   @traced_from{HLRQ_LIBC_BIND_SET_PEER_01}
 * - @llrid{LLRQ_LIBC_BIND_SET_PEER_03}: If in this case @p has_port of the
 *   socket is true, @p set_peer() shall not call @p{__libc_socket_open_port()}.
 *   @traced_from{HLRQ_LIBC_BIND_SET_PEER_01}
 * - @llrid{LLRQ_LIBC_BIND_SET_PEER_04}: If @p{__libc_read_address()} returns an
 *   error number, @p set_peer() shall return it without changing the socket.
 *   @traced_from{HLRQ_LIBC_BIND_SET_PEER_02}
 * - @llrid{LLRQ_LIBC_BIND_SET_PEER_05}: If @p{__libc_read_address()} returns 0
 *   and the address is @p{INADDR_ANY} or the port is 0, @p set_peer() shall
 *   return @p{EADDRNOTAVAIL} without changing the socket.
 *   @traced_from{HLRQ_LIBC_BIND_SET_PEER_03}
 *
 * @design
 * 1. Set @p peer to @p{INADDR_ANY}. @llrref{LLRQ_LIBC_BIND_SET_PEER_01}
 * 2. Set @p port to @p{0U}. @llrref{LLRQ_LIBC_BIND_SET_PEER_01}
 * 3. Set @p error to @p{__libc_read_address(address, length, &peer, &port)}.
 *    @llrref{LLRQ_LIBC_BIND_SET_PEER_01}, @llrref{LLRQ_LIBC_BIND_SET_PEER_04}
 * 4. If @p error is equal to @p 0, and @p peer is equal to @p{INADDR_ANY} or
 *    @p port is equal to @p{0U}: @llrref{LLRQ_LIBC_BIND_SET_PEER_05}
 *    1. Set @p error to @p{EADDRNOTAVAIL}.
 * 5. Otherwise, if @p error is equal to @p 0:
 *    @llrref{LLRQ_LIBC_BIND_SET_PEER_01}, @llrref{LLRQ_LIBC_BIND_SET_PEER_02},
 *    @llrref{LLRQ_LIBC_BIND_SET_PEER_03}
 *    1. If @p{sock->has_port} is false: @llrref{LLRQ_LIBC_BIND_SET_PEER_02},
 *       @llrref{LLRQ_LIBC_BIND_SET_PEER_03}
 *       1. Call @p{__libc_socket_open_port()} with the arguments @p sock,
 *          @p{INADDR_ANY} and @p{0U}, and discard the result.
 *    2. Set @p{sock->is_connected} to @p{true}.
 *       @llrref{LLRQ_LIBC_BIND_SET_PEER_01}
 *    3. Set @p{sock->peer_address} to @p peer.
 *       @llrref{LLRQ_LIBC_BIND_SET_PEER_01}
 *    4. Set @p{sock->peer_port} to @p port. @llrref{LLRQ_LIBC_BIND_SET_PEER_01}
 * 6. Return @p error. @llrref{LLRQ_LIBC_BIND_SET_PEER_01},
 *    @llrref{LLRQ_LIBC_BIND_SET_PEER_04}, @llrref{LLRQ_LIBC_BIND_SET_PEER_05}
 *
 * @calls
 * - `__libc_read_address()`
 * - `__libc_socket_open_port()`
 */
static int set_peer(__libc_socket_t *sock, const struct sockaddr *address,
                    socklen_t length)
{
    uint32_t peer = INADDR_ANY;
    uint16_t port = 0U;
    int error = __libc_read_address(address, length, &peer, &port);

    if (error != 0) {
        // No address of IPv4.
    } else if ((peer == INADDR_ANY) || (port == 0U)) {
        error = EADDRNOTAVAIL;
    } else {
        if (!sock->has_port) {
            // A free port, for the answers. Without one, it can only send.
            (void) __libc_socket_open_port(sock, INADDR_ANY, 0U);
        }
        sock->is_connected = true;
        sock->peer_address = peer;
        sock->peer_port = port;
    }

    return error;
}

/**
 * @funcname connect
 *
 * @description
 * Sets the peer of a socket, or removes it (POSIX). send() sends to the peer,
 * and the socket only gets messages of the peer. Nothing is sent. A socket
 * without a port gets one that is free: the first @p{<Receive>} of the
 * configuration that no socket has. So a program that wants a certain port
 * calls bind() first.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{address, const struct sockaddr *, [in] The address of the peer, or one
 *   of the family AF_UNSPEC to remove it.}
 * @row{address_len, socklen_t, [in] Its length.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @row{sock, __libc_socket_t *, The socket}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_BIND_CONNECT_01}: If @p fildes is not an open descriptor,
 *   @p connect() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_NET_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_CONNECT_01}
 * - @hlrid{HLRQ_LIBC_BIND_CONNECT_02}: If @p fildes is an open descriptor of
 *   something else, @p connect() shall set @p errno to @p{ENOTSOCK} and return
 *   -1.
 *   @traced_from{SRQ_LIBC_NET_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_CONNECT_01}
 * - @hlrid{HLRQ_LIBC_BIND_CONNECT_03}: If the address is one of IPv4, and
 *   neither the address nor the port is 0, @p connect() shall make it the peer
 *   of the socket and return 0.
 *   @traced_from{SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_BIND_CONNECT_02}
 * - @hlrid{HLRQ_LIBC_BIND_CONNECT_04}: If the family of the address is
 *   @p{AF_UNSPEC}, @p connect() shall remove the peer of the socket and return
 *   0.
 *   @traced_from{SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_BIND_CONNECT_03}
 * - @hlrid{HLRQ_LIBC_BIND_CONNECT_05}: If @p address is NULL or too short,
 *   @p connect() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_NET_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_CONNECT_02}
 * - @hlrid{HLRQ_LIBC_BIND_CONNECT_06}: If the address is one of another family,
 *   @p connect() shall set @p errno to @p{EAFNOSUPPORT} and return -1.
 *   @traced_from{SRQ_LIBC_NET_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_CONNECT_02}
 * - @hlrid{HLRQ_LIBC_BIND_CONNECT_07}: If the address is @p{INADDR_ANY} or the
 *   port is 0, @p connect() shall set @p errno to @p{EADDRNOTAVAIL} and return
 *   -1.
 *   @traced_from{SRQ_LIBC_NET_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_BIND_CONNECT_02}
 * - @hlrid{HLRQ_LIBC_BIND_CONNECT_08}: If a thread waits in @p select() until
 *   the socket is ready, and it is ready with its new peer or without one,
 *   @p connect() shall let this thread go on.
 *   @traced_from{SRQ_LIBC_SELECT_014}
 *   @traces_to{LLRQ_LIBC_BIND_CONNECT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_BIND_CONNECT_01}: If @p{__libc_socket_find()} returns NULL
 *   for @p{fildes}, @p connect() shall set @p errno to the error that it gives
 *   and return -1.
 *   @traced_from{HLRQ_LIBC_BIND_CONNECT_01, HLRQ_LIBC_BIND_CONNECT_02}
 * - @llrid{LLRQ_LIBC_BIND_CONNECT_02}: If @p is_reset() returns false for the
 *   address, @p connect() shall call @p set_peer() once with the socket and the
 *   address, and return 0 if this returns 0, and otherwise set @p errno to its
 *   result and return -1.
 *   @traced_from{HLRQ_LIBC_BIND_CONNECT_03, HLRQ_LIBC_BIND_CONNECT_05,
 *     HLRQ_LIBC_BIND_CONNECT_06, HLRQ_LIBC_BIND_CONNECT_07}
 * - @llrid{LLRQ_LIBC_BIND_CONNECT_03}: If @p is_reset() returns true for the
 *   address, @p connect() shall set @p is_connected of the socket to false and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_BIND_CONNECT_04}
 * - @llrid{LLRQ_LIBC_BIND_CONNECT_04}: If and only if @p connect() returns 0,
 *   it shall have called @p{__libc_select_wake()} once after it has changed the
 *   socket.
 *   @traced_from{HLRQ_LIBC_BIND_CONNECT_08}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_BIND_CONNECT_03}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_BIND_CONNECT_01}, @llrref{LLRQ_LIBC_BIND_CONNECT_02},
 *    @llrref{LLRQ_LIBC_BIND_CONNECT_03}
 * 3. Set @p sock to @p{__libc_socket_find(fildes, &error)}.
 *    @llrref{LLRQ_LIBC_BIND_CONNECT_01}
 * 4. If @p sock is not NULL and @p{is_reset(address, address_len)} is true:
 *    @llrref{LLRQ_LIBC_BIND_CONNECT_03}
 *    1. Set @p{sock->is_connected} to @p{false}.
 * 5. Otherwise, if @p sock is not NULL: @llrref{LLRQ_LIBC_BIND_CONNECT_02}
 *    1. Set @p error to @p{set_peer(sock, address, address_len)}.
 * 6. If @p error is equal to @p{0}: @llrref{LLRQ_LIBC_BIND_CONNECT_04}
 *    1. Call @p{__libc_select_wake()}.
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_BIND_CONNECT_01}, @llrref{LLRQ_LIBC_BIND_CONNECT_02},
 *    @llrref{LLRQ_LIBC_BIND_CONNECT_03}
 * 8. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_BIND_CONNECT_01},
 *    @llrref{LLRQ_LIBC_BIND_CONNECT_02}, @llrref{LLRQ_LIBC_BIND_CONNECT_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_socket_find()`
 * - is_reset()
 * - set_peer()
 * - `__libc_select_wake()`
 * - msection_leave()
 * - `__libc_result()`
 */
int connect(int fildes, const struct sockaddr *address, socklen_t address_len)
{
    int error = 0;
    __libc_socket_t *sock;

    msection_enter(&__libc_thread_section);
    sock = __libc_socket_find(fildes, &error);
    if (sock == NULL) {
        // No socket.
    } else if (is_reset(address, address_len)) {
        sock->is_connected = false;
    } else {
        error = set_peer(sock, address, address_len);
    }
    if (error == 0) {
        // The socket may be ready for writing now.
        __libc_select_wake();
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}
