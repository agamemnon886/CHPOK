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

// send() and sendto() of libc.

/**
 * @file
 * send() and sendto().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "network_internal.h"

/**
 * @funcname find_route
 *
 * @description
 * Works out where a message goes: to an address, or to the peer. Called in the
 * critical section of the threads.
 *
 * @params
 * @table
 * @row{sock, const __libc_socket_t *, [in] The socket.}
 * @row{address, const struct sockaddr *, [in] The address that the application
 *   gives, or NULL.}
 * @row{length, socklen_t, [in] Its length.}
 * @row{route, jet_socket_route_t *, [out] Where the message goes, as the kernel
 *   takes it.}
 * @endtable
 *
 * @return 0, EINVAL, EAFNOSUPPORT or EDESTADDRREQ.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEND_FIND_ROUTE_01}: If @p address is an address of IPv4,
 *   @p find_route() shall store it at @p{route}, with the own port of the
 *   socket, and return 0.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_FIND_ROUTE_01, LLRQ_LIBC_SEND_FIND_ROUTE_05}
 * - @hlrid{HLRQ_LIBC_SEND_FIND_ROUTE_02}: If @p address is NULL and the socket
 *   has a peer, @p find_route() shall store the address of the peer at
 *   @p{route}, with the own port of the socket, and return 0.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_FIND_ROUTE_02, LLRQ_LIBC_SEND_FIND_ROUTE_05}
 * - @hlrid{HLRQ_LIBC_SEND_FIND_ROUTE_03}: If @p address is NULL and the socket
 *   has no peer, @p find_route() shall return @p{EDESTADDRREQ}.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_FIND_ROUTE_03}
 * - @hlrid{HLRQ_LIBC_SEND_FIND_ROUTE_04}: If @p address is no address of IPv4,
 *   @p find_route() shall return the error number.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_FIND_ROUTE_04}
 * - @hlrid{HLRQ_LIBC_SEND_FIND_ROUTE_05}: If the message goes to a multicast
 *   group, @p find_route() shall exclude the partition itself if
 *   @p{IP_MULTICAST_LOOP} is 0, and all others if @p{IP_MULTICAST_TTL} is 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SEND_FIND_ROUTE_06, LLRQ_LIBC_SEND_FIND_ROUTE_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEND_FIND_ROUTE_01}: If @p address is not NULL and
 *   @p{__libc_read_address()} returns 0 for it, @p find_route() shall store its
 *   address and its port in @p address and @p port of @p route and return 0.
 *   @traced_from{HLRQ_LIBC_SEND_FIND_ROUTE_01}
 * - @llrid{LLRQ_LIBC_SEND_FIND_ROUTE_02}: If @p address is NULL and
 *   @p is_connected of the socket is true, @p find_route() shall store its
 *   @p peer_address and @p peer_port there and return 0.
 *   @traced_from{HLRQ_LIBC_SEND_FIND_ROUTE_02}
 * - @llrid{LLRQ_LIBC_SEND_FIND_ROUTE_03}: If @p address is NULL and
 *   @p is_connected of the socket is false, @p find_route() shall return
 *   @p{EDESTADDRREQ}.
 *   @traced_from{HLRQ_LIBC_SEND_FIND_ROUTE_03}
 * - @llrid{LLRQ_LIBC_SEND_FIND_ROUTE_04}: If @p address is not NULL and
 *   @p{__libc_read_address()} returns an error number for it, @p find_route()
 *   shall return it.
 *   @traced_from{HLRQ_LIBC_SEND_FIND_ROUTE_04}
 * - @llrid{LLRQ_LIBC_SEND_FIND_ROUTE_05}: @p find_route() shall set @p own_port
 *   of @p route to @p port of the socket, and its @p flags to 0 before it looks
 *   for a multicast group.
 *   @traced_from{HLRQ_LIBC_SEND_FIND_ROUTE_01, HLRQ_LIBC_SEND_FIND_ROUTE_02}
 * - @llrid{LLRQ_LIBC_SEND_FIND_ROUTE_06}: If @p{__libc_is_multicast()} returns
 *   true for the address at @p route and @p multicast_loop of the socket is 0,
 *   @p find_route() shall set the bit @p{JET_SOCKET_NOT_TO_SELF} of @p{flags}.
 *   @traced_from{HLRQ_LIBC_SEND_FIND_ROUTE_05}
 * - @llrid{LLRQ_LIBC_SEND_FIND_ROUTE_07}: If @p{__libc_is_multicast()} returns
 *   true for the address at @p route and @p multicast_ttl of the socket is 0,
 *   @p find_route() shall set the bit @p{JET_SOCKET_NOT_TO_OTHERS} of
 *   @p{flags}.
 *   @traced_from{HLRQ_LIBC_SEND_FIND_ROUTE_05}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_02}
 * 2. Set @p{route->address} to @p{sock->peer_address}.
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_02}
 * 3. Set @p{route->port} to @p{sock->peer_port}.
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_02}
 * 4. Set @p{route->own_port} to @p{sock->port}.
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_05}
 * 5. Set @p{route->flags} to @p{0U}. @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_05}
 * 6. If @p address is not NULL: @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_01},
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_04}
 *    1. Set @p error to @p{__libc_read_address(address, length,
 *       &route->address, &route->port)}.
 * 7. Otherwise, if @p{sock->is_connected} is false:
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_03}
 *    1. Set @p error to @p{EDESTADDRREQ}.
 * 8. If @p{__libc_is_multicast(route->address)} is true:
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_06},
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_07}
 *    1. If @p{sock->multicast_loop} is equal to @p 0:
 *       @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_06}
 *       1. Set @p{route->flags} to @p{route->flags | JET_SOCKET_NOT_TO_SELF}.
 *    2. If @p{sock->multicast_ttl} is equal to @p 0:
 *       @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_07}
 *       1. Set @p{route->flags} to @p{route->flags | JET_SOCKET_NOT_TO_OTHERS}.
 * 9. Return @p error. @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_01},
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_02},
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_03},
 *    @llrref{LLRQ_LIBC_SEND_FIND_ROUTE_04}
 *
 * @calls
 * - `__libc_read_address()`
 * - `__libc_is_multicast()`
 */
static int find_route(const __libc_socket_t *sock,
                      const struct sockaddr *address, socklen_t length,
                      jet_socket_route_t *route)
{
    int error = 0;

    route->address = sock->peer_address;
    route->port = sock->peer_port;
    route->own_port = sock->port;
    route->flags = 0U;
    if (address != NULL) {
        error = __libc_read_address(address, length, &route->address,
                                    &route->port);
    } else if (!sock->is_connected) {
        error = EDESTADDRREQ;
    } else {
        // To the peer.
    }
    if (__libc_is_multicast(route->address)) {
        if (sock->multicast_loop == 0) {
            route->flags |= JET_SOCKET_NOT_TO_SELF;
        }
        if (sock->multicast_ttl == 0) {
            route->flags |= JET_SOCKET_NOT_TO_OTHERS;
        }
    }

    return error;
}

/**
 * @funcname send_or_wait
 *
 * @description
 * Sends a message, and waits for room in the port if the socket lets its
 * functions wait. Called in the critical section of the threads, which the
 * thread leaves while it waits.
 *
 * @params
 * @table
 * @row{sock, __libc_socket_t *, [in,out] The socket.}
 * @row{message, const void *, [in] The bytes of the message.}
 * @row{length, size_t, [in] How many bytes it has.}
 * @row{route, const jet_socket_route_t *, [in] Where it goes.}
 * @row{place, uint64_t *, [in,out] The place of the thread among those that
 *   wait.}
 * @row{before, uint32_t, [in] How many signals had ended a wait of the thread
 *   when the function was called.}
 * @endtable
 *
 * @return 0; EAGAIN if there is no room and no function waits for the socket;
 *         EINTR if a signal has ended the wait; EBADF if the socket was closed
 *         meanwhile; or another error number of the kernel.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @row{serial, const uint32_t, Which socket it is}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEND_SEND_OR_WAIT_01}: If the kernel takes the message,
 *   @p send_or_wait() shall return 0.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_SEND_OR_WAIT_01}
 * - @hlrid{HLRQ_LIBC_SEND_SEND_OR_WAIT_02}: If the port has no room and
 *   functions may wait for the socket, @p send_or_wait() shall wait for room
 *   and send the message then.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_SEND_OR_WAIT_02}
 * - @hlrid{HLRQ_LIBC_SEND_SEND_OR_WAIT_03}: If the port has no room and no
 *   function waits for the socket, @p send_or_wait() shall return @p{EAGAIN}.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_SEND_OR_WAIT_03}
 * - @hlrid{HLRQ_LIBC_SEND_SEND_OR_WAIT_04}: If a signal has ended a wait of the
 *   thread, @p send_or_wait() shall return @p{EINTR} without sending.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_SEND_OR_WAIT_02, LLRQ_LIBC_SEND_SEND_OR_WAIT_04}
 * - @hlrid{HLRQ_LIBC_SEND_SEND_OR_WAIT_05}: If the socket is closed during the
 *   wait, @p send_or_wait() shall return @p{EBADF} without sending.
 *   @traced_from{SRQ_LIBC_NET_017, SRQ_LIBC_NET_019}
 *   @traces_to{LLRQ_LIBC_SEND_SEND_OR_WAIT_05}
 * - @hlrid{HLRQ_LIBC_SEND_SEND_OR_WAIT_06}: If the kernel refuses the message
 *   for another reason, @p send_or_wait() shall return its error number.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_SEND_OR_WAIT_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEND_SEND_OR_WAIT_01}: If @p jet_socket_send() returns 0
 *   for the message and @p{route}, @p send_or_wait() shall return 0.
 *   @traced_from{HLRQ_LIBC_SEND_SEND_OR_WAIT_01}
 * - @llrid{LLRQ_LIBC_SEND_SEND_OR_WAIT_02}: While @p jet_socket_send() returns
 *   @p{ENOBUFS}, @p is_nonblocking of the socket is false and @p interruptions
 *   of the thread is equal to @p{before}, @p send_or_wait() shall call
 *   @p{__libc_socket_wait()} once with the socket, @p{route}, @p length and
 *   @p{place}, return its result if this is not 0, and otherwise call
 *   @p jet_socket_send() again.
 *   @traced_from{HLRQ_LIBC_SEND_SEND_OR_WAIT_02,
 *     HLRQ_LIBC_SEND_SEND_OR_WAIT_04}
 * - @llrid{LLRQ_LIBC_SEND_SEND_OR_WAIT_03}: If @p jet_socket_send() returns
 *   @p{ENOBUFS} and @p is_nonblocking of the socket is true, @p send_or_wait()
 *   shall return @p{EAGAIN}.
 *   @traced_from{HLRQ_LIBC_SEND_SEND_OR_WAIT_03}
 * - @llrid{LLRQ_LIBC_SEND_SEND_OR_WAIT_04}: If @p jet_socket_send() returns
 *   @p{ENOBUFS}, @p is_nonblocking is false and @p interruptions of the thread
 *   is not equal to @p{before}, @p send_or_wait() shall return @p{EINTR}.
 *   @traced_from{HLRQ_LIBC_SEND_SEND_OR_WAIT_04}
 * - @llrid{LLRQ_LIBC_SEND_SEND_OR_WAIT_05}: If @p serial of the socket has
 *   changed when @p{__libc_socket_wait()} returns 0, @p send_or_wait() shall
 *   return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_SEND_SEND_OR_WAIT_05}
 * - @llrid{LLRQ_LIBC_SEND_SEND_OR_WAIT_06}: If @p jet_socket_send() returns
 *   another number than 0 and @p{ENOBUFS}, @p send_or_wait() shall return it.
 *   @traced_from{HLRQ_LIBC_SEND_SEND_OR_WAIT_06}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_02},
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_04}
 * 2. Set @p serial to @p{sock->serial}. @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_05}
 * 3. Call @p jet_socket_send() with the arguments @p message, @p length and
 *    @p route, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_01},
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_06}
 * 4. While @p error is equal to @p{ENOBUFS} and @p{sock->is_nonblocking} is
 *    false: @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_02},
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_04},
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_05}
 *    1. If @p{self->interruptions} is not equal to @p before:
 *       @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_04}
 *       1. Set @p error to @p{EINTR}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_02}
 *       1. Set @p error to @p{__libc_socket_wait(sock, route, length, place)}.
 *    3. If @p error is equal to @p 0 and @p{sock->serial} is not equal to
 *       @p serial: @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_05}
 *       1. Set @p error to @p{EBADF}.
 *    4. Otherwise, if @p error is equal to @p 0:
 *       @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_02}
 *       1. Call @p jet_socket_send() with the arguments @p message, @p length
 *          and @p route, and store the result in @p error.
 * 5. If @p error is equal to @p{ENOBUFS}:
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_03}
 *    1. Set @p error to @p{EAGAIN}.
 * 6. Return @p error. @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_01},
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_02},
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_03},
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_04},
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_05},
 *    @llrref{LLRQ_LIBC_SEND_SEND_OR_WAIT_06}
 *
 * @calls
 * - lja_do_syscall()
 * - `__libc_socket_wait()`
 */
static int send_or_wait(__libc_socket_t *sock, const void *message,
                        size_t length, const jet_socket_route_t *route,
                        uint64_t *place, uint32_t before)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    const uint32_t serial = sock->serial;
    int error = jet_socket_send(message, length, route);

    while ((error == ENOBUFS) && !sock->is_nonblocking) {
        if (self->interruptions != before) {
            error = EINTR;
        } else {
            error = __libc_socket_wait(sock, route, length, place);
        }
        if (error != 0) {
            // A signal has come, or the thread may not wait.
        } else if (sock->serial != serial) {
            error = EBADF;
        } else {
            error = jet_socket_send(message, length, route);
        }
    }
    if (error == ENOBUFS) {
        error = EAGAIN;
    }

    return error;
}

/**
 * @funcname try_send
 *
 * @description
 * Sends a message once. When it returns, the function of the application that
 * handles a signal has run.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{message, const void *, [in] The bytes of the message.}
 * @row{length, size_t, [in] How many bytes it has.}
 * @row{flags, int, [in] The flags of sendto().}
 * @row{address, const struct sockaddr *, [in] The address that the application
 *   gives, or NULL.}
 * @row{address_length, socklen_t, [in] Its length.}
 * @row{place, uint64_t *, [in,out] The place of the thread among those that
 *   wait.}
 * @row{before, uint32_t, [in] How many signals had ended a wait of the thread
 *   when the function was called.}
 * @endtable
 *
 * @return 0 or the error number; EINTR also if the function that handles the
 *         signal lets the call go on.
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
 * @row{route, jet_socket_route_t, Where the message goes}
 * @row{sock, __libc_socket_t *, The socket}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEND_TRY_SEND_01}: If @p fildes is the descriptor of a
 *   socket, @p flags has only @p{MSG_NOSIGNAL}, the message goes somewhere and
 *   is not longer than @p{SO_SNDBUF}, @p try_send() shall send it and return
 *   the result.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_TRY_SEND_01}
 * - @hlrid{HLRQ_LIBC_SEND_TRY_SEND_02}: If @p fildes is not the descriptor of a
 *   socket, @p try_send() shall return @p{EBADF} or @p{ENOTSOCK}.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_TRY_SEND_02}
 * - @hlrid{HLRQ_LIBC_SEND_TRY_SEND_03}: If @p flags has another flag,
 *   @p try_send() shall return @p{EOPNOTSUPP}.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_TRY_SEND_03}
 * - @hlrid{HLRQ_LIBC_SEND_TRY_SEND_04}: If there is no address to which the
 *   message goes, @p try_send() shall return the error number.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_TRY_SEND_04}
 * - @hlrid{HLRQ_LIBC_SEND_TRY_SEND_05}: If the message is longer than
 *   @p{SO_SNDBUF}, @p try_send() shall return @p{EMSGSIZE}.
 *   @traced_from{SRQ_LIBC_NET_017, SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SEND_TRY_SEND_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEND_TRY_SEND_01}: If @p{__libc_socket_find()} returns a
 *   socket, @p flags has no bit but those of @p{MSG_NOSIGNAL}, @p find_route()
 *   returns 0 and @p length is not greater than @p send_buffer of the socket,
 *   @p try_send() shall return the result of one call of @p send_or_wait() for
 *   the message and the route.
 *   @traced_from{HLRQ_LIBC_SEND_TRY_SEND_01}
 * - @llrid{LLRQ_LIBC_SEND_TRY_SEND_02}: If @p{__libc_socket_find()} returns
 *   NULL, @p try_send() shall return the error that it gives.
 *   @traced_from{HLRQ_LIBC_SEND_TRY_SEND_02}
 * - @llrid{LLRQ_LIBC_SEND_TRY_SEND_03}: If @p{__libc_socket_find()} returns a
 *   socket and @p flags has another bit, @p try_send() shall return
 *   @p{EOPNOTSUPP}.
 *   @traced_from{HLRQ_LIBC_SEND_TRY_SEND_03}
 * - @llrid{LLRQ_LIBC_SEND_TRY_SEND_04}: If @p flags is right and
 *   @p find_route() returns an error number, @p try_send() shall return it.
 *   @traced_from{HLRQ_LIBC_SEND_TRY_SEND_04}
 * - @llrid{LLRQ_LIBC_SEND_TRY_SEND_05}: If @p find_route() returns 0 and
 *   @p length is greater than @p send_buffer of the socket, @p try_send() shall
 *   return @p{EMSGSIZE}.
 *   @traced_from{HLRQ_LIBC_SEND_TRY_SEND_05}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEND_TRY_SEND_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_01}, @llrref{LLRQ_LIBC_SEND_TRY_SEND_02},
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_03}, @llrref{LLRQ_LIBC_SEND_TRY_SEND_04},
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_05}
 * 3. Set @p sock to @p{__libc_socket_find(fildes, &error)}.
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_02}
 * 4. If @p sock is not NULL and @p{(flags & ~MSG_NOSIGNAL)} is not equal to
 *    @p 0: @llrref{LLRQ_LIBC_SEND_TRY_SEND_03}
 *    1. Set @p error to @p{EOPNOTSUPP}.
 * 5. Otherwise, if @p sock is not NULL: @llrref{LLRQ_LIBC_SEND_TRY_SEND_01},
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_04}, @llrref{LLRQ_LIBC_SEND_TRY_SEND_05}
 *    1. Set @p error to @p{find_route(sock, address, address_length, &route)}.
 *       @llrref{LLRQ_LIBC_SEND_TRY_SEND_04}
 *    2. If @p error is equal to @p 0 and @p length is greater than
 *       @p{(size_t) sock->send_buffer}: @llrref{LLRQ_LIBC_SEND_TRY_SEND_05}
 *       1. Set @p error to @p{EMSGSIZE}.
 *    3. Otherwise, if @p error is equal to @p 0:
 *       @llrref{LLRQ_LIBC_SEND_TRY_SEND_01}
 *       1. Set @p error to
 *          @p{send_or_wait(sock, message, length, &route, place, before)}.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_01}, @llrref{LLRQ_LIBC_SEND_TRY_SEND_02},
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_03}, @llrref{LLRQ_LIBC_SEND_TRY_SEND_04},
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_05}
 * 7. Return @p error. @llrref{LLRQ_LIBC_SEND_TRY_SEND_01},
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_02}, @llrref{LLRQ_LIBC_SEND_TRY_SEND_03},
 *    @llrref{LLRQ_LIBC_SEND_TRY_SEND_04}, @llrref{LLRQ_LIBC_SEND_TRY_SEND_05}
 *
 * @calls
 * - msection_enter()
 * - `__libc_socket_find()`
 * - find_route()
 * - send_or_wait()
 * - msection_leave()
 */
static int try_send(int fildes, const void *message, size_t length, int flags,
                    const struct sockaddr *address, socklen_t address_length,
                    uint64_t *place, uint32_t before)
{
    jet_socket_route_t route;
    int error = 0;
    __libc_socket_t *sock;

    msection_enter(&__libc_thread_section);
    sock = __libc_socket_find(fildes, &error);
    if (sock == NULL) {
        // No socket.
    } else if ((flags & ~MSG_NOSIGNAL) != 0) {
        error = EOPNOTSUPP;
    } else {
        error = find_route(sock, address, address_length, &route);
        if (error != 0) {
            // Nowhere to go.
        } else if (length > (size_t) sock->send_buffer) {
            error = EMSGSIZE;
        } else {
            error = send_or_wait(sock, message, length, &route, place,
                                 before);
        }
    }
    msection_leave(&__libc_thread_section);

    return error;
}

/**
 * @funcname sendto
 *
 * @description
 * Sends a message (POSIX) to an address, or to the peer of the socket. Only one
 * that config.xml allows gets it. If the port has no room, the thread waits,
 * unless FIONBIO or SOCK_NONBLOCK is set.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{message, const void *, [in] The bytes of the message.}
 * @row{length, size_t, [in] How many bytes it has.}
 * @row{flags, int, [in] MSG_NOSIGNAL or 0, which mean the same.}
 * @row{dest_addr, const struct sockaddr *, [in] The address, or NULL for the
 *   peer.}
 * @row{dest_len, socklen_t, [in] Its length.}
 * @endtable
 *
 * @return The length of the message, or -1 with the error number in errno.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{errno, int, The error number of the thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{before, const uint32_t, How many signals had ended a wait of the thread
 *   at first}
 * @row{error, int, The error number, 0 if there is none}
 * @row{place, uint64_t, The place of the thread among those that wait}
 * @row{result, ssize_t, The number to return}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEND_SENDTO_01}: If the configuration lets the partition
 *   send to the address, @p sendto() shall send the message, when the port has
 *   room, and return its length, also if nobody has opened the port.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_SENDTO_01}
 * - @hlrid{HLRQ_LIBC_SEND_SENDTO_02}: If the message can not be sent,
 *   @p sendto() shall set @p errno to the reason and return -1: @p{EBADF},
 *   @p{ENOTSOCK}, @p{EOPNOTSUPP} for a flag, @p{EDESTADDRREQ} without an
 *   address and a peer, @p{EINVAL} or @p{EAFNOSUPPORT} for a wrong address,
 *   @p{EMSGSIZE} if it is too long, @p{EACCES} if the configuration does not
 *   allow it, or @p{EAGAIN} if there is no room and the function may not wait.
 *   @traced_from{SRQ_LIBC_NET_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEND_SENDTO_02}
 * - @hlrid{HLRQ_LIBC_SEND_SENDTO_03}: If a function without @p{SA_RESTART}
 *   handles a signal during the wait, @p sendto() shall set @p errno to
 *   @p{EINTR} and return -1 without sending.
 *   @traced_from{SRQ_LIBC_NET_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEND_SENDTO_02}
 * - @hlrid{HLRQ_LIBC_SEND_SENDTO_04}: If a function with @p{SA_RESTART} handles
 *   a signal during the wait, @p sendto() shall wait on.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_SENDTO_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEND_SENDTO_01}: If @p try_send() returns 0, @p sendto()
 *   shall return @p{length}.
 *   @traced_from{HLRQ_LIBC_SEND_SENDTO_01}
 * - @llrid{LLRQ_LIBC_SEND_SENDTO_02}: If @p try_send() returns an error number
 *   that is not @p{EINTR}, or @p{EINTR} while @p interruptions of the thread is
 *   not as at first, @p sendto() shall set @p errno to it and return -1.
 *   @traced_from{HLRQ_LIBC_SEND_SENDTO_02, HLRQ_LIBC_SEND_SENDTO_03}
 * - @llrid{LLRQ_LIBC_SEND_SENDTO_03}: While @p try_send() returns @p{EINTR} and
 *   @p interruptions of the thread is as at first, @p sendto() shall call it
 *   again with the same arguments.
 *   @traced_from{HLRQ_LIBC_SEND_SENDTO_04}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SEND_SENDTO_02}, @llrref{LLRQ_LIBC_SEND_SENDTO_03}
 * 2. Set @p before to @p{self->interruptions}.
 *    @llrref{LLRQ_LIBC_SEND_SENDTO_02}, @llrref{LLRQ_LIBC_SEND_SENDTO_03}
 * 3. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_SEND_SENDTO_01}
 * 4. Set @p result to @p{(ssize_t) length}. @llrref{LLRQ_LIBC_SEND_SENDTO_01}
 * 5. Repeat the next step, and then again while @p error is equal to @p{EINTR}
 *    and @p{self->interruptions} is equal to @p before:
 *    @llrref{LLRQ_LIBC_SEND_SENDTO_01}, @llrref{LLRQ_LIBC_SEND_SENDTO_02},
 *    @llrref{LLRQ_LIBC_SEND_SENDTO_03}
 *    1. Set @p error to @p{try_send(fildes, message, length, flags, dest_addr,
 *       dest_len, &place, before)}.
 * 6. If @p error is not equal to @p 0: @llrref{LLRQ_LIBC_SEND_SENDTO_02}
 *    1. Set @p errno to @p error.
 *    2. Set @p result to @p{-1}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_SEND_SENDTO_01},
 *    @llrref{LLRQ_LIBC_SEND_SENDTO_02}
 *
 * @calls
 * - try_send()
 * - `__libc_errno_location()`
 */
ssize_t sendto(int fildes, const void *message, size_t length, int flags,
               const struct sockaddr *dest_addr, socklen_t dest_len)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    const uint32_t before = self->interruptions;
    uint64_t place = 0U;
    ssize_t result = (ssize_t) length;
    int error;

    // The function that handles a signal has run when try_send() returns.
    do {
        error = try_send(fildes, message, length, flags, dest_addr, dest_len,
                         &place, before);
    } while ((error == EINTR) && (self->interruptions == before));
    if (error != 0) {
        errno = error;
        result = -1;
    }

    return result;
}

/**
 * @funcname send
 *
 * @description
 * Sends a message to the peer of a socket (POSIX).
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{buffer, const void *, [in] The bytes of the message.}
 * @row{length, size_t, [in] How many bytes it has.}
 * @row{flags, int, [in] As for sendto().}
 * @endtable
 *
 * @return As sendto().
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEND_SEND_01}: @p send() shall send the message to the
 *   peer as @p sendto() does without an address, and return its result.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SEND_SEND_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEND_SEND_01}: @p send() shall call @p sendto() once with
 *   @p{fildes}, @p{buffer}, @p{length}, @p{flags}, no address and its length 0,
 *   and return its result.
 *   @traced_from{HLRQ_LIBC_SEND_SEND_01}
 *
 * @design
 * 1. Call @p sendto() with the arguments @p fildes, @p buffer, @p length,
 *    @p flags, @p NULL and @p{0U}, and return its result.
 *    @llrref{LLRQ_LIBC_SEND_SEND_01}
 *
 * @calls
 * - sendto()
 */
ssize_t send(int fildes, const void *buffer, size_t length, int flags)
{
    return sendto(fildes, buffer, length, flags, NULL, 0U);
}
