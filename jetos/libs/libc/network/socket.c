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
 * Modified by Kirill Brazhnikov, 2027-01-01: a socket that is closed wakes the
 * threads in select(). One system call for all waits.
 */

/*
	socket() of libc, and the table of the sockets of the partition.

	MISRA C:2025 Rule 11.3 deviation (this file): the standard wants an
	address of IPv4 as one of any family.
*/

/**
 * @file
 * socket(), and the table of the sockets of the partition.
 */

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <core/syscall.h>
#include <msection.h>
#include "../file/file_internal.h"
#include "../pthread/pthread_internal.h"
#include "network_internal.h"

// The sockets: one place for each descriptor.
static __libc_socket_t sockets[OPEN_MAX];

unsigned int __libc_selecting;

/**
 * @funcname __libc_socket_find
 *
 * @description
 * Gives the socket of a descriptor. Called in the critical section of the
 * threads.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor, which may be any number.}
 * @row{error, int *, [out] 0, EBADF or ENOTSOCK.}
 * @endtable
 *
 * @return The socket, or NULL with the error number at error.
 *
 * @globals
 * @table
 * @row{sockets, __libc_socket_t[], The sockets: one place for each descriptor}
 * @endtable
 *
 * @locals
 * @table
 * @row{descriptor, const __libc_descriptor_t, What the descriptor refers to}
 * @row{sock, __libc_socket_t *, The socket}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_01}: If @p fildes is the
 *   descriptor of a socket, @p{__libc_socket_find()} shall return the address
 *   of this socket and store 0 at @p error.
 *   @traced_from{SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_01}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_02}: If @p fildes is not an open
 *   descriptor, @p{__libc_socket_find()} shall store @p{EBADF} at @p error and
 *   return NULL.
 *   @traced_from{SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_02}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_03}: If @p fildes is an open
 *   descriptor of something else, @p{__libc_socket_find()} shall store
 *   @p{ENOTSOCK} at @p error and return NULL.
 *   @traced_from{SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_01}: If the @p type that
 *   @p{__libc_descriptor_look()} gives for @p fildes is @p{DESCRIPTOR_SOCKET},
 *   @p{__libc_socket_find()} shall store 0 at @p error and return the address
 *   of the element @p fildes of @p{sockets}.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_01}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_02}: If this @p type is
 *   @p{DESCRIPTOR_FREE}, @p{__libc_socket_find()} shall store @p{EBADF} at
 *   @p error and return NULL.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_02}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_03}: If this @p type is another
 *   one, @p{__libc_socket_find()} shall store @p{ENOTSOCK} at @p error and
 *   return NULL.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_03}
 *
 * @design
 * 1. Set @p descriptor to @p{__libc_descriptor_look(fildes)}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_02},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_03}
 * 2. Set @p sock to @p NULL. @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_02},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_03}
 * 3. If @p{descriptor.type} is equal to @p{DESCRIPTOR_SOCKET}:
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_01}
 *    1. Set @p sock to the address of @p{sockets[fildes]}.
 *    2. Set @p{*error} to @p 0.
 * 4. Otherwise, if @p{descriptor.type} is equal to @p{DESCRIPTOR_FREE}:
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_02}
 *    1. Set @p{*error} to @p{EBADF}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_03}
 *    1. Set @p{*error} to @p{ENOTSOCK}.
 * 6. Return @p sock. @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_02},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_FIND_03}
 *
 * @calls
 * - `__libc_descriptor_look()`
 */
__libc_socket_t *__libc_socket_find(int fildes, int *error)
{
    const __libc_descriptor_t descriptor = __libc_descriptor_look(fildes);
    __libc_socket_t *sock = NULL;

    if (descriptor.type == DESCRIPTOR_SOCKET) {
        sock = &sockets[fildes];
        *error = 0;
    } else if (descriptor.type == DESCRIPTOR_FREE) {
        *error = EBADF;
    } else {
        *error = ENOTSOCK;
    }

    return sock;
}

/**
 * @funcname __libc_socket_open_port
 *
 * @description
 * Opens a port in the kernel for a socket that has none. Called in the critical
 * section of the threads.
 *
 * @params
 * @table
 * @row{sock, __libc_socket_t *, [in,out] The socket.}
 * @row{address, uint32_t, [in] The own address of the socket, or INADDR_ANY.}
 * @row{port, uint16_t, [in] The port, or 0 for any that is free.}
 * @endtable
 *
 * @return 0, or the error number of jet_socket_open().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, const int, The result of the kernel}
 * @row{status, jet_socket_status_t, What the kernel says of the port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}: If the configuration
 *   gives the partition the port and it is free, @p{__libc_socket_open_port()}
 *   shall give it to the socket, with the value of @p{SO_RCVBUF} that was set
 *   before, and return 0.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_NET_014, SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01,
 *     LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_02,
 *     LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_03}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_02}: If the partition can
 *   not have the port, @p{__libc_socket_open_port()} shall return the error
 *   number (@p{EACCES} or @p{EADDRINUSE}) and leave the socket as it is.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}: If
 *   @p jet_socket_open() returns 0 for @p{port}, @p{__libc_socket_open_port()}
 *   shall set @p has_port of the socket to true, its @p{id}, @p port and
 *   @p port_bytes to the @p{id}, the @p number and the product of
 *   @p max_message_size and @p max_nb_message of the status, and its @p address
 *   to @p{address}, and return 0.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_02}: If
 *   @p jet_socket_open() returns 0 and @p receive_buffer of the socket is not
 *   0, @p{__libc_socket_open_port()} shall call @p jet_socket_set_buffer() once
 *   with the @p id and this number.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_03}: If
 *   @p jet_socket_open() returns 0 and @p receive_buffer of the socket is 0,
 *   @p{__libc_socket_open_port()} shall not call @p{jet_socket_set_buffer()}.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_04}: If
 *   @p jet_socket_open() returns another number, @p{__libc_socket_open_port()}
 *   shall return it without changing the socket.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_02}
 *
 * @design
 * 1. Call @p jet_socket_open() with the arguments @p port and the address of
 *    @p{status}, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_04}
 * 2. If @p error is equal to @p 0:
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_02},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_03}
 *    1. Set @p{sock->has_port} to @p{true}.
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}
 *    2. Set @p{sock->id} to @p{status.id}.
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}
 *    3. Set @p{sock->port_bytes} to
 *       @p{status.max_message_size * status.max_nb_message}.
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}
 *    4. Set @p{sock->address} to @p address.
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}
 *    5. Set @p{sock->port} to @p{(uint16_t) status.number}.
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01}
 *    6. If @p{sock->receive_buffer} is not equal to @p 0:
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_02},
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_03}
 *       1. Call @p jet_socket_set_buffer() with the arguments @p{sock->id} and
 *          @p{(uint32_t) sock->receive_buffer}, and discard the result.
 * 3. Return @p error. @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_OPEN_PORT_04}
 *
 * @calls
 * - lja_do_syscall()
 */
int __libc_socket_open_port(__libc_socket_t *sock, uint32_t address,
                            uint16_t port)
{
    jet_socket_status_t status;
    const int error = jet_socket_open(port, &status);

    if (error == 0) {
        sock->has_port = true;
        sock->id = status.id;
        sock->port_bytes = status.max_message_size * status.max_nb_message;
        sock->address = address;
        sock->port = (uint16_t) status.number;
        if (sock->receive_buffer != 0) {
            // A limit from the time before the socket had a port.
            (void) jet_socket_set_buffer(sock->id,
                                         (uint32_t) sock->receive_buffer);
        }
    }

    return error;
}

/**
 * @funcname wake_all
 *
 * @description
 * Wakes all threads that wait for an object. Called in the critical section of
 * the threads, so they go on when the calling thread has left it.
 *
 * @params
 * @table
 * @row{waiting, unsigned int *, [in,out] How many threads wait for it.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKET_WAKE_ALL_01}: @p wake_all() shall end the waits of
 *   all threads that wait for the object of @p{waiting}.
 *   @traced_from{SRQ_LIBC_NET_019, SRQ_LIBC_SELECT_014}
 *   @traces_to{LLRQ_LIBC_SOCKET_WAKE_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET_WAKE_ALL_01}: @p wake_all() shall call
 *   @p{__libc_wake_first()} with @p waiting until this returns
 *   @p{PTHREAD_ID_NONE}.
 *   @traced_from{HLRQ_LIBC_SOCKET_WAKE_ALL_01}
 *
 * @design
 * 1. While @p{__libc_wake_first(waiting)} is not equal to @p{PTHREAD_ID_NONE},
 *    repeat: do nothing more. @llrref{LLRQ_LIBC_SOCKET_WAKE_ALL_01}
 *
 * @calls
 * - `__libc_wake_first()`
 */
static void wake_all(unsigned int *waiting)
{
    while (__libc_wake_first(waiting) != PTHREAD_ID_NONE) {
        // One more is awake.
    }
}

/**
 * @funcname __libc_select_wake
 *
 * @description
 * Lets the threads that wait in select() look at their descriptors again, after
 * a socket has changed. Called in the critical section of the threads.
 *
 * @globals
 * @table
 * @row{__libc_selecting, unsigned int, How many threads wait in select()}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SELECT_WAKE_01}: @p{__libc_select_wake()}
 *   shall let all threads that wait in @p select() look at their descriptors
 *   again.
 *   @traced_from{SRQ_LIBC_SELECT_014}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SELECT_WAKE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SELECT_WAKE_01}: @p{__libc_select_wake()}
 *   shall call @p wake_all() once with the address of @p{__libc_selecting}.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SELECT_WAKE_01}
 *
 * @design
 * 1. Call @p wake_all() with the address of @p{__libc_selecting}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SELECT_WAKE_01}
 *
 * @calls
 * - wake_all()
 */
void __libc_select_wake(void)
{
    wake_all(&__libc_selecting);
}

/**
 * @funcname __libc_socket_close
 *
 * @description
 * Closes a socket: its port, and its descriptor, which is free then. Called in
 * the critical section of the threads. The threads that wait for the socket
 * find out that it is another one, also if the descriptor is used again before
 * they run.
 *
 * @params
 * @table
 * @row{fildes, int, [in] Its descriptor.}
 * @row{sock, __libc_socket_t *, [in,out] The socket.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{nothing, const __libc_descriptor_t, A descriptor that is free}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_01}: @p{__libc_socket_close()}
 *   shall close the port of the socket, if it has one, and free its descriptor.
 *   @traced_from{SRQ_LIBC_NET_019}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_01,
 *     LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_02,
 *     LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_03}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_02}: @p{__libc_socket_close()}
 *   shall end the waits of all threads that wait for the socket.
 *   @traced_from{SRQ_LIBC_NET_019}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_04}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_03}: @p{__libc_socket_close()}
 *   shall let all threads that wait in @p select() look at their descriptors
 *   again.
 *   @traced_from{SRQ_LIBC_SELECT_014}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_01}: If @p has_port of the
 *   socket is true, @p{__libc_socket_close()} shall call @p jet_socket_close()
 *   once with its @p{id}.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_01}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_02}: If @p has_port of the
 *   socket is false, @p{__libc_socket_close()} shall not call
 *   @p{jet_socket_close()}.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_01}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_03}: @p{__libc_socket_close()}
 *   shall call @p{__libc_descriptor_set()} once for @p fildes with a descriptor
 *   of the @p type @p{DESCRIPTOR_FREE}.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_01}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_04}: @p{__libc_socket_close()}
 *   shall then increment @p serial of the socket and call @p wake_all() once
 *   with the address of its @p{waiting}.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_02}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_05}: @p{__libc_socket_close()}
 *   shall then call @p{__libc_select_wake()} once.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_03}
 *
 * @design
 * 1. Set @p nothing to a descriptor with the @p type @p{DESCRIPTOR_FREE},
 *    @p may_write @p{false} and @p object @p{0U}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_03}
 * 2. If @p{sock->has_port} is true:
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_02}
 *    1. Call @p jet_socket_close() with the argument @p{sock->id}, and discard
 *       the result.
 * 3. Call @p{__libc_descriptor_set()} with the arguments @p fildes and
 *    @p nothing. @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_03}
 * 4. Increment @p{sock->serial}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_04}
 * 5. Call @p wake_all() with the address of @p{sock->waiting}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_04}
 * 6. Call @p{__libc_select_wake()}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_CLOSE_05}
 *
 * @calls
 * - lja_do_syscall()
 * - `__libc_descriptor_set()`
 * - wake_all()
 * - `__libc_select_wake()`
 */
void __libc_socket_close(int fildes, __libc_socket_t *sock)
{
    const __libc_descriptor_t nothing = {
        .type = DESCRIPTOR_FREE, .may_write = false, .object = 0U
    };

    if (sock->has_port) {
        (void) jet_socket_close(sock->id);
    }
    __libc_descriptor_set(fildes, nothing);
    // So that the threads that wait find out.
    sock->serial++;
    wake_all(&sock->waiting);
    __libc_select_wake();
}

/**
 * @funcname __libc_socket_wait
 *
 * @description
 * Lets the calling thread wait until a message is in the port of a socket, or
 * until the port to which it sends may have room. Called in the critical
 * section of the threads, which the thread leaves while it waits. After that,
 * the socket may have been closed.
 *
 * @params
 * @table
 * @row{sock, __libc_socket_t *, [in,out] The socket.}
 * @row{route, const jet_socket_route_t *, [in] Where the message of the thread
 *   goes, or NULL to wait for one.}
 * @row{size, size_t, [in] The length of the message of the thread.}
 * @row{place, uint64_t *, [in,out] The place of the thread among those that
 *   wait, as for __libc_wait().}
 * @endtable
 *
 * @return 0 if it was woken; EINTR if a signal has come before; EDEADLK if the
 *         thread may not wait.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int32_t, The result of the wait}
 * @row{never, const pok_time_t, No limit}
 * @row{room, const jet_socket_room_t, The message for which there is no room}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01}: If @p route is NULL,
 *   @p{__libc_socket_wait()} shall let the thread wait until a message is in
 *   the port of the socket or the socket is closed, and return 0.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02}: If @p route is not NULL,
 *   @p{__libc_socket_wait()} shall let the thread wait until there may be room
 *   for a message of @p size bytes to @p route or the socket is closed, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_03}: If a signal comes for the
 *   thread before that, or has come before the call, @p{__libc_socket_wait()}
 *   shall return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_NET_017, SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01,
 *     LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02,
 *     LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_03}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_04}: If the thread may not wait,
 *   @p{__libc_socket_wait()} shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_NET_017, SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01,
 *     LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01}: If @p{__libc_wait_begin()}
 *   returns true for @p waiting of the socket and @p{place}, and @p route is
 *   NULL, @p{__libc_socket_wait()} shall call @p jet_socket_wait() once with
 *   the section @p{__libc_thread_section}, the bit of the @p id of the socket,
 *   no rooms and no limit, and return what @p{__libc_wait_end()} gives for its
 *   result.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01,
 *     HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_03,
 *     HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_04}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02}: If @p{__libc_wait_begin()}
 *   returns true and @p route is not NULL, @p{__libc_socket_wait()} shall call
 *   @p jet_socket_wait() once with the section @p{__libc_thread_section}, no
 *   ports, one room with what is at @p route and @p{size}, and no limit, and
 *   return what @p{__libc_wait_end()} gives for its result.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02,
 *     HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_03,
 *     HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_04}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_03}: If @p{__libc_wait_begin()}
 *   returns false, @p{__libc_socket_wait()} shall return @p{EINTR} without
 *   waiting.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_03}
 *
 * @design
 * 1. Set @p never to @p{POK_TIME_INFINITY}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02}
 * 2. Set @p error to @p{EINTR}. @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_03}
 * 3. If @p{__libc_wait_begin(&sock->waiting, place)} is true:
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_03}
 *    1. If @p route is NULL: @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01}
 *       1. Call @p jet_socket_wait() with the arguments the address of
 *          @p{__libc_thread_section}, @p{(uint32_t) 1U << sock->id}, @p NULL,
 *          @p{0U} and the address of @p{never}, and store the result in
 *          @p error.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02}
 *       1. Set @p room to
 *          @p{{ .route = *route, .size = (uint32_t) size }}.
 *       2. Call @p jet_socket_wait() with the arguments the address of
 *          @p{__libc_thread_section}, @p{0U}, the address of @p{room}, @p{1U}
 *          and the address of @p{never}, and store the result in @p error.
 *    3. Set @p error to @p{__libc_wait_end(&sock->waiting, error)}.
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01},
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02}
 * 4. Return @p error. @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_02},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_SOCKET_WAIT_03}
 *
 * @calls
 * - `__libc_wait_begin()`
 * - lja_do_syscall()
 * - `__libc_wait_end()`
 */
int __libc_socket_wait(__libc_socket_t *sock, const jet_socket_route_t *route,
                       size_t size, uint64_t *place)
{
    const pok_time_t never = POK_TIME_INFINITY;
    int32_t error = EINTR;

    if (__libc_wait_begin(&sock->waiting, place)) {
        if (route == NULL) {
            error = jet_socket_wait(&__libc_thread_section,
                                    (uint32_t) 1U << sock->id, NULL, 0U,
                                    &never);
        } else {
            const jet_socket_room_t room = {
                .route = *route, .size = (uint32_t) size
            };

            error = jet_socket_wait(&__libc_thread_section, 0U, &room, 1U,
                                    &never);
        }
        error = __libc_wait_end(&sock->waiting, error);
    }

    return error;
}

/**
 * @funcname __libc_read_address
 *
 * @description
 * Reads an address that the application gives to a function.
 *
 * @params
 * @table
 * @row{from, const struct sockaddr *, [in] The address, or NULL.}
 * @row{length, socklen_t, [in] Its length.}
 * @row{address, uint32_t *, [out] The address, in the byte order of the
 *   processor.}
 * @row{port, uint16_t *, [out] The port, in this byte order.}
 * @endtable
 *
 * @return 0; EINVAL if there is no address or it is too short; EAFNOSUPPORT if
 *         it is not one of IPv4.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{copy, struct sockaddr_in, A copy of the address}
 * @row{error, int, The error number, 0 if there is none}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_01}: If @p from is an address
 *   of IPv4, @p{__libc_read_address()} shall store the address and the port in
 *   the byte order of the processor at @p address and @p port and return 0.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_NET_014, SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_02}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_02}: If @p from is NULL or
 *   @p length is less than that of a @p{struct sockaddr_in},
 *   @p{__libc_read_address()} shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_NET_014, SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_01}
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_03}: If @p from is an address
 *   of another family, @p{__libc_read_address()} shall return @p{EAFNOSUPPORT}.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_NET_014, SRQ_LIBC_NET_017}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_01}: If @p from is NULL or
 *   @p length is less than the size of a @p{struct sockaddr_in},
 *   @p{__libc_read_address()} shall return @p{EINVAL} without writing.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_02}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_02}: If @p from is not NULL and
 *   @p length is not less than this size, @p{__libc_read_address()} shall store
 *   the results of @p ntohl() for @p sin_addr at @p address and of @p ntohs()
 *   for @p sin_port at @p{port}, and return 0 if @p sin_family is @p{AF_INET}.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_01}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_03}: If in this case
 *   @p sin_family is not @p{AF_INET}, @p{__libc_read_address()} shall return
 *   @p{EAFNOSUPPORT}.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_02}
 * 2. If @p from is NULL or @p length is less than the size of @p{copy}:
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_01}
 *    1. Set @p error to @p{EINVAL}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_02},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_03}
 *    1. Call @p memcpy() with the address of @p{copy}, @p from and the size of
 *       @p{copy}, and discard the result.
 *    2. Set @p{*address} to @p{ntohl(copy.sin_addr.s_addr)}.
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_02}
 *    3. Set @p{*port} to @p{ntohs(copy.sin_port)}.
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_02}
 *    4. If @p{copy.sin_family} is not equal to @p{(sa_family_t) AF_INET}:
 *       @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_03}
 *       1. Set @p error to @p{EAFNOSUPPORT}.
 * 4. Return @p error. @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_01},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_02},
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_READ_ADDRESS_03}
 *
 * @calls
 * - memcpy()
 * - ntohl()
 * - ntohs()
 */
int __libc_read_address(const struct sockaddr *from, socklen_t length,
                        uint32_t *address, uint16_t *port)
{
    struct sockaddr_in copy;
    int error = 0;

    if ((from == NULL) || (length < sizeof(copy))) {
        error = EINVAL;
    } else {
        (void) memcpy(&copy, from, sizeof(copy));
        *address = ntohl(copy.sin_addr.s_addr);
        *port = ntohs(copy.sin_port);
        if (copy.sin_family != (sa_family_t) AF_INET) {
            error = EAFNOSUPPORT;
        }
    }

    return error;
}

/**
 * @funcname __libc_write_address
 *
 * @description
 * Writes an address of IPv4 for the application.
 *
 * @params
 * @table
 * @row{address, uint32_t, [in] The address, in the byte order of the
 *   processor.}
 * @row{port, uint16_t, [in] The port, in this byte order.}
 * @row{to, struct sockaddr *, [out] Where the address is stored.}
 * @row{length, socklen_t *, [in,out] How many bytes have room there, and then
 *   the length of the whole address.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{copy, struct sockaddr_in, The address}
 * @row{size, socklen_t, How many bytes are written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}:
 *   @p{__libc_write_address()} shall store the address as a
 *   @p{struct sockaddr_in} at @p{to}, but not more bytes than the number at
 *   @p{length}, and the size of this structure at @p{length}.
 *   @traced_from{SRQ_LIBC_NET_015, SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01,
 *     LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}:
 *   @p{__libc_write_address()} shall copy a @p{struct sockaddr_in} with the
 *   family @p{AF_INET}, the results of @p htons() for @p port and of @p htonl()
 *   for @p{address}, and 0 in all other bytes, to @p{to}: as many bytes as the
 *   number at @p{length}, or all if this is not less.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}
 * - @llrid{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_02}:
 *   @p{__libc_write_address()} shall store the size of a @p{struct sockaddr_in}
 *   at @p length after that.
 *   @traced_from{HLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}
 *
 * @design
 * 1. Set @p size to the size of @p{copy}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}
 * 2. Call @p memset() with the address of @p{copy}, @p 0 and the size of
 *    @p{copy}, and discard the result.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}
 * 3. Set @p{copy.sin_family} to @p{(sa_family_t) AF_INET}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}
 * 4. Set @p{copy.sin_port} to @p{htons(port)}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}
 * 5. Set @p{copy.sin_addr.s_addr} to @p{htonl(address)}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}
 * 6. If @p{*length} is less than @p size:
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}
 *    1. Set @p size to @p{*length}.
 * 7. Call @p memcpy() with the arguments @p to, the address of @p copy and
 *    @p size, and discard the result.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_01}
 * 8. Set @p{*length} to the size of @p{copy}.
 *    @llrref{LLRQ_LIBC_SOCKET___LIBC_WRITE_ADDRESS_02}
 *
 * @calls
 * - memset()
 * - htons()
 * - htonl()
 * - memcpy()
 */
void __libc_write_address(uint32_t address, uint16_t port, struct sockaddr *to,
                          socklen_t *length)
{
    struct sockaddr_in copy;
    socklen_t size = sizeof(copy);

    (void) memset(&copy, 0, sizeof(copy));
    copy.sin_family = (sa_family_t) AF_INET;
    copy.sin_port = htons(port);
    copy.sin_addr.s_addr = htonl(address);
    if (*length < size) {
        size = *length;
    }
    (void) memcpy(to, &copy, size);
    *length = sizeof(copy);
}

/**
 * @funcname check_type
 *
 * @description
 * Checks whether there are sockets of a kind: only for messages of IPv4.
 *
 * @params
 * @table
 * @row{domain, int, [in] The family of their addresses.}
 * @row{type, int, [in] Their type, without flags.}
 * @row{protocol, int, [in] Their protocol, or 0.}
 * @endtable
 *
 * @return 0, EAFNOSUPPORT, ESOCKTNOSUPPORT or EPROTONOSUPPORT.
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
 * - @hlrid{HLRQ_LIBC_SOCKET_CHECK_TYPE_01}: If @p domain is @p{AF_INET},
 *   @p type is @p{SOCK_DGRAM} and @p protocol is 0 or @p{IPPROTO_UDP},
 *   @p check_type() shall return 0.
 *   @traced_from{SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_SOCKET_CHECK_TYPE_01}
 * - @hlrid{HLRQ_LIBC_SOCKET_CHECK_TYPE_02}: If @p domain is another family,
 *   @p check_type() shall return @p{EAFNOSUPPORT}.
 *   @traced_from{SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_SOCKET_CHECK_TYPE_02}
 * - @hlrid{HLRQ_LIBC_SOCKET_CHECK_TYPE_03}: If @p domain is @p{AF_INET} and
 *   @p type is another type, @p check_type() shall return @p{ESOCKTNOSUPPORT}.
 *   @traced_from{SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_SOCKET_CHECK_TYPE_03}
 * - @hlrid{HLRQ_LIBC_SOCKET_CHECK_TYPE_04}: If only @p protocol is another one,
 *   @p check_type() shall return @p{EPROTONOSUPPORT}.
 *   @traced_from{SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_SOCKET_CHECK_TYPE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET_CHECK_TYPE_01}: If @p domain is @p{AF_INET},
 *   @p type is @p{SOCK_DGRAM} and @p protocol is 0 or @p{IPPROTO_UDP},
 *   @p check_type() shall return 0.
 *   @traced_from{HLRQ_LIBC_SOCKET_CHECK_TYPE_01}
 * - @llrid{LLRQ_LIBC_SOCKET_CHECK_TYPE_02}: If @p domain is not @p{AF_INET},
 *   @p check_type() shall return @p{EAFNOSUPPORT}.
 *   @traced_from{HLRQ_LIBC_SOCKET_CHECK_TYPE_02}
 * - @llrid{LLRQ_LIBC_SOCKET_CHECK_TYPE_03}: If @p domain is @p{AF_INET} and
 *   @p type is not @p{SOCK_DGRAM}, @p check_type() shall return
 *   @p{ESOCKTNOSUPPORT}.
 *   @traced_from{HLRQ_LIBC_SOCKET_CHECK_TYPE_03}
 * - @llrid{LLRQ_LIBC_SOCKET_CHECK_TYPE_04}: If @p domain is @p{AF_INET},
 *   @p type is @p{SOCK_DGRAM} and @p protocol is neither 0 nor @p{IPPROTO_UDP},
 *   @p check_type() shall return @p{EPROTONOSUPPORT}.
 *   @traced_from{HLRQ_LIBC_SOCKET_CHECK_TYPE_04}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKET_CHECK_TYPE_01}
 * 2. If @p domain is not equal to @p{AF_INET}:
 *    @llrref{LLRQ_LIBC_SOCKET_CHECK_TYPE_02}
 *    1. Set @p error to @p{EAFNOSUPPORT}.
 * 3. Otherwise, if @p type is not equal to @p{SOCK_DGRAM}:
 *    @llrref{LLRQ_LIBC_SOCKET_CHECK_TYPE_03}
 *    1. Set @p error to @p{ESOCKTNOSUPPORT}.
 * 4. Otherwise, if @p protocol is not equal to @p 0 and not equal to
 *    @p{IPPROTO_UDP}: @llrref{LLRQ_LIBC_SOCKET_CHECK_TYPE_04}
 *    1. Set @p error to @p{EPROTONOSUPPORT}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_SOCKET_CHECK_TYPE_01},
 *    @llrref{LLRQ_LIBC_SOCKET_CHECK_TYPE_02},
 *    @llrref{LLRQ_LIBC_SOCKET_CHECK_TYPE_03},
 *    @llrref{LLRQ_LIBC_SOCKET_CHECK_TYPE_04}
 *
 * @calls
 * None.
 */
static int check_type(int domain, int type, int protocol)
{
    int error = 0;

    if (domain != AF_INET) {
        error = EAFNOSUPPORT;
    } else if (type != SOCK_DGRAM) {
        error = ESOCKTNOSUPPORT;
    } else if ((protocol != 0) && (protocol != IPPROTO_UDP)) {
        error = EPROTONOSUPPORT;
    } else {
        // Messages of IPv4.
    }

    return error;
}

/**
 * @funcname socket
 *
 * @description
 * Makes a socket for messages of IPv4 (POSIX). It has no address at first.
 *
 * @params
 * @table
 * @row{domain, int, [in] The family of its addresses: AF_INET.}
 * @row{type, int, [in] Its type: SOCK_DGRAM, with SOCK_NONBLOCK if no function
 *   is to wait for it. SOCK_CLOEXEC and SOCK_CLOFORK have no effect.}
 * @row{protocol, int, [in] IPPROTO_UDP, or 0 for the same.}
 * @endtable
 *
 * @return Its descriptor, the lowest one that is free, or -1 with the error
 *         number in errno.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @row{sockets, __libc_socket_t[], The sockets: one place for each descriptor}
 * @row{errno, int, The error number of the thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{descriptor, const __libc_descriptor_t, What its descriptor refers to}
 * @row{error, int, The error number, 0 if there is none}
 * @row{fildes, int, Its descriptor}
 * @row{flags, const unsigned int, The flags in type}
 * @row{kind, const unsigned int, The type without them}
 * @row{new_socket, const __libc_socket_t, The socket as it is at first}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKET_SOCKET_01}: If there are sockets of this kind and a
 *   descriptor is free, @p socket() shall return the lowest free descriptor,
 *   for a new socket without an address, without a peer, and with the default
 *   value of each option.
 *   @traced_from{SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_SOCKET_SOCKET_02}
 * - @hlrid{HLRQ_LIBC_SOCKET_SOCKET_02}: If @p type has @p{SOCK_NONBLOCK}, the
 *   new socket of @p socket() shall be one for which no function waits.
 *   @traced_from{SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_SOCKET_SOCKET_02}
 * - @hlrid{HLRQ_LIBC_SOCKET_SOCKET_03}: If there are no sockets of this kind,
 *   @p socket() shall set @p errno to @p{EAFNOSUPPORT}, @p{ESOCKTNOSUPPORT} or
 *   @p{EPROTONOSUPPORT} and return -1.
 *   @traced_from{SRQ_LIBC_NET_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKET_SOCKET_01}
 * - @hlrid{HLRQ_LIBC_SOCKET_SOCKET_04}: If no descriptor is free, @p socket()
 *   shall set @p errno to @p{EMFILE} and return -1.
 *   @traced_from{SRQ_LIBC_NET_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKET_SOCKET_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKET_SOCKET_01}: If @p check_type() returns an error
 *   number for @p{domain}, @p type without the flags of @p{SOCK_FLAGS} and
 *   @p{protocol}, @p socket() shall set @p errno to it and return -1.
 *   @traced_from{HLRQ_LIBC_SOCKET_SOCKET_03}
 * - @llrid{LLRQ_LIBC_SOCKET_SOCKET_02}: If @p check_type() returns 0 and
 *   @p{__libc_descriptor_find()} returns a descriptor, @p socket() shall set
 *   its element of @p sockets to the same @p{serial}, @p is_nonblocking to
 *   whether @p type has the bit of @p{SOCK_NONBLOCK}, @p send_buffer to
 *   @p{MESSAGE_SIZE_MAX}, @p ttl to @p{TTL_DEFAULT}, @p multicast_ttl and
 *   @p multicast_loop to 1 and all other members to 0, call
 *   @p{__libc_descriptor_set()} once for it with the @p type
 *   @p{DESCRIPTOR_SOCKET}, and return the descriptor.
 *   @traced_from{HLRQ_LIBC_SOCKET_SOCKET_01, HLRQ_LIBC_SOCKET_SOCKET_02}
 * - @llrid{LLRQ_LIBC_SOCKET_SOCKET_03}: If @p check_type() returns 0 and
 *   @p{__libc_descriptor_find()} returns a negative number, @p socket() shall
 *   set @p errno to @p{EMFILE} and return -1.
 *   @traced_from{HLRQ_LIBC_SOCKET_SOCKET_04}
 *
 * @design
 * 1. Set @p flags to @p{(unsigned int) type & SOCK_FLAGS}.
 *    @llrref{LLRQ_LIBC_SOCKET_SOCKET_02}
 * 2. Set @p kind to @p{(unsigned int) type & ~SOCK_FLAGS}.
 *    @llrref{LLRQ_LIBC_SOCKET_SOCKET_01}
 * 3. Set @p descriptor to a descriptor with the @p type @p{DESCRIPTOR_SOCKET},
 *    @p may_write @p{true} and @p object @p{0U}.
 *    @llrref{LLRQ_LIBC_SOCKET_SOCKET_02}
 * 4. Set @p error to @p{check_type(domain, (int) kind, protocol)}.
 *    @llrref{LLRQ_LIBC_SOCKET_SOCKET_01}
 * 5. Set @p fildes to @p{-1}. @llrref{LLRQ_LIBC_SOCKET_SOCKET_01}
 * 6. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_SOCKET_SOCKET_02},
 *    @llrref{LLRQ_LIBC_SOCKET_SOCKET_03}
 *    1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    2. Set @p fildes to @p{__libc_descriptor_find()}.
 *    3. If @p fildes is less than @p 0: @llrref{LLRQ_LIBC_SOCKET_SOCKET_03}
 *       1. Set @p error to @p{EMFILE}.
 *    4. Otherwise: @llrref{LLRQ_LIBC_SOCKET_SOCKET_02}
 *       1. Set @p new_socket to a socket with the @p serial of
 *          @p{sockets[fildes]}, @p is_nonblocking whether
 *          @p{(flags & (unsigned int) SOCK_NONBLOCK)} is not equal to @p{0U},
 *          @p send_buffer @p{MESSAGE_SIZE_MAX}, @p ttl @p{TTL_DEFAULT},
 *          @p multicast_ttl @p 1 and @p multicast_loop @p 1, and 0 in the other
 *          members.
 *       2. Set @p{sockets[fildes]} to @p new_socket.
 *       3. Call @p{__libc_descriptor_set()} with the arguments @p fildes and
 *          @p descriptor.
 *    5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 * 7. If @p error is not equal to @p 0: @llrref{LLRQ_LIBC_SOCKET_SOCKET_01},
 *    @llrref{LLRQ_LIBC_SOCKET_SOCKET_03}
 *    1. Set @p errno to @p error.
 * 8. Return @p fildes. @llrref{LLRQ_LIBC_SOCKET_SOCKET_01},
 *    @llrref{LLRQ_LIBC_SOCKET_SOCKET_02}, @llrref{LLRQ_LIBC_SOCKET_SOCKET_03}
 *
 * @calls
 * - check_type()
 * - msection_enter()
 * - `__libc_descriptor_find()`
 * - `__libc_descriptor_set()`
 * - msection_leave()
 * - `__libc_errno_location()`
 */
int socket(int domain, int type, int protocol)
{
    const unsigned int flags = (unsigned int) type & SOCK_FLAGS;
    const unsigned int kind = (unsigned int) type & ~SOCK_FLAGS;
    const __libc_descriptor_t descriptor = {
        .type = DESCRIPTOR_SOCKET, .may_write = true, .object = 0U
    };
    int error = check_type(domain, (int) kind, protocol);
    int fildes = -1;

    if (error == 0) {
        msection_enter(&__libc_thread_section);
        fildes = __libc_descriptor_find();
        if (fildes < 0) {
            error = EMFILE;
        } else {
            const __libc_socket_t new_socket = {
                .serial = sockets[fildes].serial,
                .is_nonblocking =
                    (flags & (unsigned int) SOCK_NONBLOCK) != 0U,
                .send_buffer = MESSAGE_SIZE_MAX,
                .ttl = TTL_DEFAULT,
                .multicast_ttl = 1,
                .multicast_loop = 1
            };

            sockets[fildes] = new_socket;
            __libc_descriptor_set(fildes, descriptor);
        }
        msection_leave(&__libc_thread_section);
    }
    if (error != 0) {
        errno = error;
    }

    return fildes;
}
