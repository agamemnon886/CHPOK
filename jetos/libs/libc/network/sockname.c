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

// getsockname() and getpeername() of libc.

/**
 * @file
 * getsockname() and getpeername().
 */

#include <errno.h>
#include <stddef.h>
#include <sys/socket.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "network_internal.h"

/**
 * @funcname getsockname
 *
 * @description
 * Tells the own address of a socket (POSIX). Without one, it is INADDR_ANY with
 * the port 0.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{address, struct sockaddr *, [out] Where the address is stored.}
 * @row{address_len, socklen_t *, [in,out] How many bytes have room there, and
 *   then the length of the address.}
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
 * @row{sock, const __libc_socket_t *, The socket}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKNAME_GETSOCKNAME_01}: If @p fildes is not an open
 *   descriptor, @p getsockname() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_NET_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_01}
 * - @hlrid{HLRQ_LIBC_SOCKNAME_GETSOCKNAME_02}: If @p fildes is an open
 *   descriptor of something else, @p getsockname() shall set @p errno to
 *   @p{ENOTSOCK} and return -1.
 *   @traced_from{SRQ_LIBC_NET_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_01}
 * - @hlrid{HLRQ_LIBC_SOCKNAME_GETSOCKNAME_03}: If @p fildes is the descriptor
 *   of a socket, @p getsockname() shall store the own address of the socket at
 *   @p{address}, as much as has room, and its length at @p{address_len}, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_NET_015}
 *   @traces_to{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_01}: If @p{__libc_socket_find()}
 *   returns NULL for @p{fildes}, @p getsockname() shall set @p errno to the
 *   error that it gives and return -1.
 *   @traced_from{HLRQ_LIBC_SOCKNAME_GETSOCKNAME_01,
 *     HLRQ_LIBC_SOCKNAME_GETSOCKNAME_02}
 * - @llrid{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_02}: If @p{__libc_socket_find()}
 *   returns a socket, @p getsockname() shall call @p{__libc_write_address()}
 *   once with its @p{address}, its @p{port}, @p address and @p{address_len},
 *   and return 0.
 *   @traced_from{HLRQ_LIBC_SOCKNAME_GETSOCKNAME_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_02}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_01},
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_02}
 * 3. Set @p sock to @p{__libc_socket_find(fildes, &error)}.
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_01}
 * 4. If @p sock is not NULL: @llrref{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_02}
 *    1. Call @p{__libc_write_address()} with the arguments @p{sock->address},
 *       @p{sock->port}, @p address and @p address_len.
 * 5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_01},
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_02}
 * 6. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_01},
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETSOCKNAME_02}
 *
 * @calls
 * - msection_enter()
 * - `__libc_socket_find()`
 * - `__libc_write_address()`
 * - msection_leave()
 * - `__libc_result()`
 */
int getsockname(int fildes, struct sockaddr *address, socklen_t *address_len)
{
    int error = 0;
    const __libc_socket_t *sock;

    msection_enter(&__libc_thread_section);
    sock = __libc_socket_find(fildes, &error);
    if (sock != NULL) {
        __libc_write_address(sock->address, sock->port, address,
                             address_len);
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}

/**
 * @funcname getpeername
 *
 * @description
 * Tells the address of the peer that connect() has set (POSIX).
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{address, struct sockaddr *, [out] Where the address is stored.}
 * @row{address_len, socklen_t *, [in,out] How many bytes have room there, and
 *   then the length of the address.}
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
 * @row{sock, const __libc_socket_t *, The socket}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKNAME_GETPEERNAME_01}: If @p fildes is not an open
 *   descriptor, @p getpeername() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_NET_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKNAME_GETPEERNAME_01}
 * - @hlrid{HLRQ_LIBC_SOCKNAME_GETPEERNAME_02}: If @p fildes is an open
 *   descriptor of something else, @p getpeername() shall set @p errno to
 *   @p{ENOTSOCK} and return -1.
 *   @traced_from{SRQ_LIBC_NET_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKNAME_GETPEERNAME_01}
 * - @hlrid{HLRQ_LIBC_SOCKNAME_GETPEERNAME_03}: If the socket has a peer,
 *   @p getpeername() shall store its address at @p{address}, as much as has
 *   room, and its length at @p{address_len}, and return 0.
 *   @traced_from{SRQ_LIBC_NET_015}
 *   @traces_to{LLRQ_LIBC_SOCKNAME_GETPEERNAME_02}
 * - @hlrid{HLRQ_LIBC_SOCKNAME_GETPEERNAME_04}: If the socket has no peer,
 *   @p getpeername() shall set @p errno to @p{ENOTCONN} and return -1.
 *   @traced_from{SRQ_LIBC_NET_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKNAME_GETPEERNAME_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKNAME_GETPEERNAME_01}: If @p{__libc_socket_find()}
 *   returns NULL for @p{fildes}, @p getpeername() shall set @p errno to the
 *   error that it gives and return -1.
 *   @traced_from{HLRQ_LIBC_SOCKNAME_GETPEERNAME_01,
 *     HLRQ_LIBC_SOCKNAME_GETPEERNAME_02}
 * - @llrid{LLRQ_LIBC_SOCKNAME_GETPEERNAME_02}: If @p is_connected of the socket
 *   is true, @p getpeername() shall call @p{__libc_write_address()} once with
 *   its @p{peer_address}, its @p{peer_port}, @p address and @p{address_len},
 *   and return 0.
 *   @traced_from{HLRQ_LIBC_SOCKNAME_GETPEERNAME_03}
 * - @llrid{LLRQ_LIBC_SOCKNAME_GETPEERNAME_03}: If @p is_connected of the socket
 *   is false, @p getpeername() shall set @p errno to @p{ENOTCONN} and return
 *   -1.
 *   @traced_from{HLRQ_LIBC_SOCKNAME_GETPEERNAME_04}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_02}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_01},
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_02},
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_03}
 * 3. Set @p sock to @p{__libc_socket_find(fildes, &error)}.
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_01}
 * 4. If @p sock is not NULL and @p{sock->is_connected} is false:
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_03}
 *    1. Set @p error to @p{ENOTCONN}.
 * 5. Otherwise, if @p sock is not NULL:
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_02}
 *    1. Call @p{__libc_write_address()} with the arguments
 *       @p{sock->peer_address}, @p{sock->peer_port}, @p address and
 *       @p address_len.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_01},
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_02},
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_03}
 * 7. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_01},
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_02},
 *    @llrref{LLRQ_LIBC_SOCKNAME_GETPEERNAME_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_socket_find()`
 * - `__libc_write_address()`
 * - msection_leave()
 * - `__libc_result()`
 */
int getpeername(int fildes, struct sockaddr *address, socklen_t *address_len)
{
    int error = 0;
    const __libc_socket_t *sock;

    msection_enter(&__libc_thread_section);
    sock = __libc_socket_find(fildes, &error);
    if (sock == NULL) {
        // No socket.
    } else if (!sock->is_connected) {
        error = ENOTCONN;
    } else {
        __libc_write_address(sock->peer_address, sock->peer_port,
                             address, address_len);
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}
