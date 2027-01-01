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

// getsockopt() and setsockopt() of libc.

/**
 * @file
 * getsockopt() and setsockopt(): the options of sockets.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <core/syscall.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "network_internal.h"

/**
 * @funcname receive_buffer_of
 *
 * @description
 * Gives the value of SO_RCVBUF: what was set, but not more than the port can
 * have. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{sock, const __libc_socket_t *, [in] The socket.}
 * @endtable
 *
 * @return The number of bytes; 0 if nothing was set and the socket has no port.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{size, int, The number of bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_01}: If the socket has a port,
 *   and nothing was set or more than all messages of the port can have,
 *   @p receive_buffer_of() shall return how many bytes these have together.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_01}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_02}: If the socket has no port,
 *   or a smaller number was set, @p receive_buffer_of() shall return the number
 *   that was set, or 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_01}: If @p has_port of the
 *   socket is true, and its @p receive_buffer is 0 or greater than its
 *   @p{port_bytes}, @p receive_buffer_of() shall return @p{port_bytes}.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_02}: If @p has_port of the
 *   socket is false, or its @p receive_buffer is neither 0 nor greater than its
 *   @p{port_bytes}, @p receive_buffer_of() shall return @p{receive_buffer}.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_02}
 *
 * @design
 * 1. Set @p size to @p{sock->receive_buffer}.
 *    @llrref{LLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_02}
 * 2. If @p{sock->has_port} is true, and @p size is equal to @p 0 or
 *    @p{(uint32_t) size} is greater than @p{sock->port_bytes}:
 *    @llrref{LLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_01}
 *    1. Set @p size to @p{(int) sock->port_bytes}.
 * 3. Return @p size. @llrref{LLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_RECEIVE_BUFFER_OF_02}
 *
 * @calls
 * None.
 */
static int receive_buffer_of(const __libc_socket_t *sock)
{
    int size = sock->receive_buffer;

    if (sock->has_port
        && ((size == 0) || ((uint32_t) size > sock->port_bytes))) {
        size = (int) sock->port_bytes;
    }

    return size;
}

/**
 * @funcname get_number
 *
 * @description
 * Gives an option of a socket that is a number. Called in the critical section
 * of the threads.
 *
 * @params
 * @table
 * @row{sock, const __libc_socket_t *, [in] The socket.}
 * @row{level, int, [in] The level of the option.}
 * @row{name, int, [in] Its name.}
 * @row{number, int *, [out] The value of the option.}
 * @endtable
 *
 * @return 0, EINVAL for another level, or ENOPROTOOPT for another option.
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
 * - @hlrid{HLRQ_LIBC_SOCKOPT_GET_NUMBER_01}: If @p level and @p name are an
 *   option of sockets that is a number, @p get_number() shall store its value
 *   at @p number and return 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_GET_NUMBER_02}: If @p level has no such option,
 *   @p get_number() shall return @p{ENOPROTOOPT}.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_GET_NUMBER_02}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_GET_NUMBER_03}: If @p level is neither
 *   @p{SOL_SOCKET} nor @p{IPPROTO_IP}, @p get_number() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_GET_NUMBER_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01}: @p get_number() shall store at
 *   @p number and return 0: with the level @p{SOL_SOCKET}, the result of
 *   @p receive_buffer_of() for @p{SO_RCVBUF}, @p send_buffer for @p{SO_SNDBUF}
 *   and @p reuse_address for @p{SO_REUSEADDR}; with the level @p{IPPROTO_IP},
 *   @p ttl for @p{IP_TTL}, @p multicast_ttl for @p{IP_MULTICAST_TTL} and
 *   @p multicast_loop for @p{IP_MULTICAST_LOOP}.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_GET_NUMBER_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_GET_NUMBER_02}: If @p level is one of both and
 *   @p name is none of its names, @p get_number() shall return @p{ENOPROTOOPT}
 *   without writing.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_GET_NUMBER_02}
 * - @llrid{LLRQ_LIBC_SOCKOPT_GET_NUMBER_03}: If @p level is neither
 *   @p{SOL_SOCKET} nor @p{IPPROTO_IP}, @p get_number() shall return @p{EINVAL}
 *   without writing.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_GET_NUMBER_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01}
 * 2. If @p level is equal to @p{SOL_SOCKET}:
 *    @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_02}
 *    1. Depending on @p name:
 *       1. Case @p{SO_RCVBUF}: @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01}
 *          1. Set @p{*number} to @p{receive_buffer_of(sock)}.
 *          2. Leave the switch.
 *       2. Case @p{SO_SNDBUF}: @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01}
 *          1. Set @p{*number} to @p{sock->send_buffer}.
 *          2. Leave the switch.
 *       3. Case @p{SO_REUSEADDR}: @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01}
 *          1. Set @p{*number} to @p{sock->reuse_address}.
 *          2. Leave the switch.
 *       4. Otherwise (default): @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_02}
 *          1. Set @p error to @p{ENOPROTOOPT}.
 *          2. Leave the switch.
 * 3. Otherwise, if @p level is equal to @p{IPPROTO_IP}:
 *    @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_02}
 *    1. Depending on @p name:
 *       1. Case @p{IP_TTL}: @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01}
 *          1. Set @p{*number} to @p{sock->ttl}.
 *          2. Leave the switch.
 *       2. Case @p{IP_MULTICAST_TTL}: @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01}
 *          1. Set @p{*number} to @p{sock->multicast_ttl}.
 *          2. Leave the switch.
 *       3. Case @p{IP_MULTICAST_LOOP}: @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01}
 *          1. Set @p{*number} to @p{sock->multicast_loop}.
 *          2. Leave the switch.
 *       4. Otherwise (default): @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_02}
 *          1. Set @p error to @p{ENOPROTOOPT}.
 *          2. Leave the switch.
 * 4. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_03}
 *    1. Set @p error to @p{EINVAL}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_GET_NUMBER_03}
 *
 * @calls
 * - receive_buffer_of()
 */
static int get_number(const __libc_socket_t *sock, int level, int name,
                      int *number)
{
    int error = 0;

    if (level == SOL_SOCKET) {
        switch (name) {
        case SO_RCVBUF:
            *number = receive_buffer_of(sock);
            break;
        case SO_SNDBUF:
            *number = sock->send_buffer;
            break;
        case SO_REUSEADDR:
            *number = sock->reuse_address;
            break;
        default:
            error = ENOPROTOOPT;
            break;
        }
    } else if (level == IPPROTO_IP) {
        switch (name) {
        case IP_TTL:
            *number = sock->ttl;
            break;
        case IP_MULTICAST_TTL:
            *number = sock->multicast_ttl;
            break;
        case IP_MULTICAST_LOOP:
            *number = sock->multicast_loop;
            break;
        default:
            error = ENOPROTOOPT;
            break;
        }
    } else {
        error = EINVAL;
    }

    return error;
}

/**
 * @funcname getsockopt
 *
 * @description
 * Tells an option of a socket (POSIX). The options are those that FACE requires
 * for the profiles Security and Safety Base.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{level, int, [in] The level of the option.}
 * @row{option_name, int, [in] The name of the option.}
 * @row{option_value, void *, [out] Where the value is stored: an int, or a
 *   struct in_addr for IP_MULTICAST_IF.}
 * @row{option_len, socklen_t *, [in,out] How many bytes have room there, and
 *   then how many are stored.}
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
 * @row{interface, struct in_addr, The value of IP_MULTICAST_IF}
 * @row{number, int, The value of another option}
 * @row{size, socklen_t, The length of the value}
 * @row{value, const void *, The address of the value}
 * @row{error, int, The error number, 0 if there is none}
 * @row{sock, const __libc_socket_t *, The socket}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKOPT_GETSOCKOPT_01}: If @p fildes is not an open
 *   descriptor, @p getsockopt() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_NET_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_01}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_GETSOCKOPT_02}: If @p fildes is an open descriptor
 *   of something else, @p getsockopt() shall set @p errno to @p{ENOTSOCK} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_NET_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_01}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}: If there is this option,
 *   @p getsockopt() shall store its value at @p{option_value}, as much as has
 *   room, and the number of bytes at @p{option_len}, and return 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_02,
 *     LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_GETSOCKOPT_04}: If the level has no such option,
 *   @p getsockopt() shall set @p errno to @p{ENOPROTOOPT} and return -1.
 *   @traced_from{SRQ_LIBC_NET_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_04}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_GETSOCKOPT_05}: If there is no such level,
 *   @p getsockopt() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_NET_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_01}: If @p{__libc_socket_find()}
 *   returns NULL for @p{fildes}, @p getsockopt() shall set @p errno to the
 *   error that it gives and return -1.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_GETSOCKOPT_01,
 *     HLRQ_LIBC_SOCKOPT_GETSOCKOPT_02}
 * - @llrid{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_02}: If @p level is @p{IPPROTO_IP} and
 *   @p option_name is @p{IP_MULTICAST_IF}, @p getsockopt() shall copy a
 *   @p{struct in_addr} with @p interface of the socket in network byte order to
 *   @p{option_value}: as many bytes as the number at @p{option_len}, or all if
 *   this is not less; store the number of these bytes at @p{option_len}, and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}
 * - @llrid{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}: If the option is another one and
 *   @p get_number() returns 0 for it, @p getsockopt() shall copy the number
 *   that it gives in the same way.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}
 * - @llrid{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_04}: If @p get_number() returns an
 *   error number, @p getsockopt() shall set @p errno to it and return -1
 *   without writing.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_GETSOCKOPT_04,
 *     HLRQ_LIBC_SOCKOPT_GETSOCKOPT_05}
 *
 * @design
 * 1. Set @p number to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}
 * 2. Set @p interface to an address that is 0.
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_02}
 * 3. Set @p value to the address of @p number.
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}
 * 4. Set @p size to the size of @p number.
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}
 * 5. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}
 * 6. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03},
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_04}
 * 7. Set @p sock to @p{__libc_socket_find(fildes, &error)}.
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_01}
 * 8. If @p sock is not NULL, @p level is equal to @p{IPPROTO_IP} and
 *    @p option_name is equal to @p{IP_MULTICAST_IF}:
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_02}
 *    1. Set @p{interface.s_addr} to @p{htonl(sock->interface)}.
 *    2. Set @p value to the address of @p interface.
 *    3. Set @p size to the size of @p interface.
 * 9. Otherwise, if @p sock is not NULL:
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03},
 *    @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_04}
 *    1. Set @p error to @p{get_number(sock, level, option_name, &number)}.
 * 10. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_02},
 *     @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03}
 *     1. If @p{*option_len} is less than @p size:
 *        1. Set @p size to @p{*option_len}.
 *     2. Call @p memcpy() with the arguments @p option_value, @p value and
 *        @p size, and discard the result.
 *     3. Set @p{*option_len} to @p size.
 * 11. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *     @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_01},
 *     @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_02},
 *     @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03},
 *     @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_04}
 * 12. Return @p{__libc_result(error)}.
 *     @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_01},
 *     @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_02},
 *     @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_03},
 *     @llrref{LLRQ_LIBC_SOCKOPT_GETSOCKOPT_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_socket_find()`
 * - htonl()
 * - get_number()
 * - memcpy()
 * - msection_leave()
 * - `__libc_result()`
 */
int getsockopt(int fildes, int level, int option_name, void *option_value,
               socklen_t *option_len)
{
    int number = 0;
    struct in_addr interface = { .s_addr = 0U };
    const void *value = &number;
    socklen_t size = sizeof(number);
    int error = 0;
    const __libc_socket_t *sock;

    msection_enter(&__libc_thread_section);
    sock = __libc_socket_find(fildes, &error);
    if (sock == NULL) {
        // No socket.
    } else if ((level == IPPROTO_IP) && (option_name == IP_MULTICAST_IF)) {
        interface.s_addr = htonl(sock->interface);
        value = &interface;
        size = sizeof(interface);
    } else {
        error = get_number(sock, level, option_name, &number);
    }
    if (error == 0) {
        if (*option_len < size) {
            size = *option_len;
        }
        (void) memcpy(option_value, value, size);
        *option_len = size;
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}

/**
 * @funcname set_receive_buffer
 *
 * @description
 * Sets SO_RCVBUF: how many bytes may wait in the port of a socket, also in one
 * that it gets later. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{sock, __libc_socket_t *, [in,out] The socket.}
 * @row{size, int, [in] The number of bytes.}
 * @endtable
 *
 * @return 0, or EINVAL if it is not positive.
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
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_01}: If @p size is positive,
 *   @p set_receive_buffer() shall let so many bytes wait in the port of the
 *   socket, now or as soon as it has one, and return 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_01,
 *     LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_02}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_02}: If @p size is not
 *   positive, @p set_receive_buffer() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_01}: If @p size is greater than
 *   0, @p set_receive_buffer() shall set @p receive_buffer of the socket to it,
 *   and return 0 if its @p has_port is false.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_02}: If @p size is greater than
 *   0 and @p has_port of the socket is true, @p set_receive_buffer() shall call
 *   @p jet_socket_set_buffer() once with its @p id and @p{size}, and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_03}: If @p size is not greater
 *   than 0, @p set_receive_buffer() shall return @p{EINVAL} without changing
 *   the socket.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_02}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_01}
 * 2. If @p size is less than or equal to @p 0:
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_03}
 *    1. Set @p error to @p{EINVAL}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_02}
 *    1. Set @p{sock->receive_buffer} to @p size.
 *       @llrref{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_01}
 *    2. If @p{sock->has_port} is true:
 *       @llrref{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_02}
 *       1. Call @p jet_socket_set_buffer() with the arguments @p{sock->id} and
 *          @p{(uint32_t) size}, and store the result in @p error.
 * 4. Return @p error. @llrref{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_RECEIVE_BUFFER_03}
 *
 * @calls
 * - lja_do_syscall()
 */
static int set_receive_buffer(__libc_socket_t *sock, int size)
{
    int error = 0;

    if (size <= 0) {
        error = EINVAL;
    } else {
        sock->receive_buffer = size;
        if (sock->has_port) {
            error = jet_socket_set_buffer(sock->id, (uint32_t) size);
        }
    }

    return error;
}

/**
 * @funcname set_number
 *
 * @description
 * Sets an option of a socket that is a number. Called in the critical section
 * of the threads.
 *
 * @params
 * @table
 * @row{sock, __libc_socket_t *, [in,out] The socket.}
 * @row{level, int, [in] The level of the option: SOL_SOCKET or IPPROTO_IP.}
 * @row{name, int, [in] Its name.}
 * @row{number, int, [in] The value.}
 * @endtable
 *
 * @return 0, EINVAL for a wrong value, or ENOPROTOOPT for another option.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @row{is_on, int, 1 if the value is not 0, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_NUMBER_01}: If the value is one that the
 *   option can have, @p set_number() shall set the option to it and return 0.
 *   @p{SO_SNDBUF} becomes at most 8192, and @p{SO_REUSEADDR} and
 *   @p{IP_MULTICAST_LOOP} become 1 for each number but 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_NUMBER_01,
 *     LLRQ_LIBC_SOCKOPT_SET_NUMBER_02, LLRQ_LIBC_SOCKOPT_SET_NUMBER_03}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_NUMBER_02}: If @p{SO_RCVBUF} or @p{SO_SNDBUF}
 *   is not positive, @p{IP_TTL} not from 1 to 255 or @p{IP_MULTICAST_TTL} not
 *   from 0 to 255, @p set_number() shall return @p{EINVAL} and leave the option
 *   as it is.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_NUMBER_03}: If the level has no such option,
 *   @p set_number() shall return @p{ENOPROTOOPT}.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_NUMBER_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_NUMBER_01}: For @p{SO_RCVBUF}, @p set_number()
 *   shall return the result of one call of @p set_receive_buffer() with the
 *   socket and @p{number}.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_NUMBER_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02}: @p set_number() shall set
 *   @p send_buffer for @p{SO_SNDBUF} to @p{number}, or to @p{MESSAGE_SIZE_MAX}
 *   if this is less; @p ttl for @p{IP_TTL} and @p multicast_ttl for
 *   @p{IP_MULTICAST_TTL} to @p{number}; and return 0, if the number is not one
 *   of those that the next requirements refuse.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_NUMBER_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_NUMBER_03}: @p set_number() shall set
 *   @p reuse_address for @p{SO_REUSEADDR} and @p multicast_loop for
 *   @p{IP_MULTICAST_LOOP} to 1 if @p number is not 0, and to 0 if it is, and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_NUMBER_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04}: If @p number is less than 1 for
 *   @p{SO_SNDBUF} or @p{IP_TTL}, less than 0 for @p{IP_MULTICAST_TTL}, or
 *   greater than @p{TTL_MAX} for one of these two, @p set_number() shall return
 *   @p{EINVAL} without changing the socket.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_NUMBER_02}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_NUMBER_05}: If @p name is none of the names of
 *   @p{level}, @p set_number() shall return @p{ENOPROTOOPT} without changing
 *   the socket.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_NUMBER_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_03}
 * 2. Set @p is_on to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_03}
 * 3. If @p number is not equal to @p 0:
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_03}
 *    1. Set @p is_on to @p 1.
 * 4. If @p level is equal to @p{SOL_SOCKET}:
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_03},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_05}
 *    1. Depending on @p name:
 *       1. Case @p{SO_RCVBUF}: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_01}
 *          1. Set @p error to @p{set_receive_buffer(sock, number)}.
 *          2. Leave the switch.
 *       2. Case @p{SO_SNDBUF}: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02},
 *          @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04}
 *          1. If @p number is less than or equal to @p 0:
 *             @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04}
 *             1. Set @p error to @p{EINVAL}.
 *          2. Otherwise, if @p number is greater than @p{MESSAGE_SIZE_MAX}:
 *             @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02}
 *             1. Set @p{sock->send_buffer} to @p{MESSAGE_SIZE_MAX}.
 *          3. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02}
 *             1. Set @p{sock->send_buffer} to @p number.
 *          4. Leave the switch.
 *       3. Case @p{SO_REUSEADDR}: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_03}
 *          1. Set @p{sock->reuse_address} to @p is_on.
 *          2. Leave the switch.
 *       4. Otherwise (default): @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_05}
 *          1. Set @p error to @p{ENOPROTOOPT}.
 *          2. Leave the switch.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_03},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_05}
 *    1. Depending on @p name:
 *       1. Case @p{IP_TTL}: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02},
 *          @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04}
 *          1. If @p number is less than @p 1 or greater than @p{TTL_MAX}:
 *             @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04}
 *             1. Set @p error to @p{EINVAL}.
 *          2. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02}
 *             1. Set @p{sock->ttl} to @p number.
 *          3. Leave the switch.
 *       2. Case @p{IP_MULTICAST_TTL}: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02},
 *          @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04}
 *          1. If @p number is less than @p 0 or greater than @p{TTL_MAX}:
 *             @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04}
 *             1. Set @p error to @p{EINVAL}.
 *          2. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02}
 *             1. Set @p{sock->multicast_ttl} to @p number.
 *          3. Leave the switch.
 *       3. Case @p{IP_MULTICAST_LOOP}: @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_03}
 *          1. Set @p{sock->multicast_loop} to @p is_on.
 *          2. Leave the switch.
 *       4. Otherwise (default): @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_05}
 *          1. Set @p error to @p{ENOPROTOOPT}.
 *          2. Leave the switch.
 * 6. Return @p error. @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_03},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_04},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_NUMBER_05}
 *
 * @calls
 * - set_receive_buffer()
 */
static int set_number(__libc_socket_t *sock, int level, int name, int number)
{
    int error = 0;
    int is_on = 0;

    if (number != 0) {
        is_on = 1;
    }
    if (level == SOL_SOCKET) {
        switch (name) {
        case SO_RCVBUF:
            error = set_receive_buffer(sock, number);
            break;
        case SO_SNDBUF:
            if (number <= 0) {
                error = EINVAL;
            } else if (number > MESSAGE_SIZE_MAX) {
                sock->send_buffer = MESSAGE_SIZE_MAX;
            } else {
                sock->send_buffer = number;
            }
            break;
        case SO_REUSEADDR:
            sock->reuse_address = is_on;
            break;
        default:
            error = ENOPROTOOPT;
            break;
        }
    } else {
        switch (name) {
        case IP_TTL:
            if ((number < 1) || (number > TTL_MAX)) {
                error = EINVAL;
            } else {
                sock->ttl = number;
            }
            break;
        case IP_MULTICAST_TTL:
            if ((number < 0) || (number > TTL_MAX)) {
                error = EINVAL;
            } else {
                sock->multicast_ttl = number;
            }
            break;
        case IP_MULTICAST_LOOP:
            sock->multicast_loop = is_on;
            break;
        default:
            error = ENOPROTOOPT;
            break;
        }
    }

    return error;
}

/**
 * @funcname set_interface
 *
 * @description
 * Sets IP_MULTICAST_IF: the own address from which messages to a group go.
 * There is only one. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{sock, __libc_socket_t *, [in,out] The socket.}
 * @row{value, const void *, [in] The value of the application.}
 * @row{length, socklen_t, [in] Its length.}
 * @endtable
 *
 * @return 0, EINVAL or EADDRNOTAVAIL.
 *
 * @globals
 * @table
 * @row{posix_config_address, const uint32_t, The address of the partition, or
 *   0}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @row{interface, struct in_addr, The address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_INTERFACE_01}: If the address is that of the
 *   partition or @p{INADDR_ANY}, @p set_interface() shall set the option to it
 *   and return 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_01}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_INTERFACE_02}: If the value is shorter than an
 *   address, @p set_interface() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_02}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_INTERFACE_03}: If it is another address,
 *   @p set_interface() shall return @p{EADDRNOTAVAIL}.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_01}: If @p length is not less than
 *   the size of a @p{struct in_addr} and @p{__libc_is_own_address()} returns
 *   true for the address, @p set_interface() shall set @p interface of the
 *   socket to it, in the byte order of the processor, and return 0.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_INTERFACE_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_02}: If @p length is less than this
 *   size, @p set_interface() shall return @p{EINVAL} without changing the
 *   socket.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_INTERFACE_02}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_03}: If @p length is not less and
 *   @p{__libc_is_own_address()} returns false, @p set_interface() shall return
 *   @p{EADDRNOTAVAIL} without changing the socket.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_INTERFACE_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_01}
 * 2. If @p length is less than the size of @p interface:
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_02}
 *    1. Set @p error to @p{EINVAL}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_03}
 *    1. Call @p memcpy() with the arguments the address of @p interface,
 *       @p value and the size of @p{interface}, and discard the result.
 *    2. If @p{__libc_is_own_address(ntohl(interface.s_addr),
 *       posix_config_address)} is true:
 *       @llrref{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_01}
 *       1. Set @p{sock->interface} to @p{ntohl(interface.s_addr)}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_03}
 *       1. Set @p error to @p{EADDRNOTAVAIL}.
 * 4. Return @p error. @llrref{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_INTERFACE_03}
 *
 * @calls
 * - memcpy()
 * - ntohl()
 * - `__libc_is_own_address()`
 */
static int set_interface(__libc_socket_t *sock, const void *value,
                         socklen_t length)
{
    struct in_addr interface;
    int error = 0;

    if (length < sizeof(interface)) {
        error = EINVAL;
    } else {
        (void) memcpy(&interface, value, sizeof(interface));
        if (__libc_is_own_address(ntohl(interface.s_addr),
                                  posix_config_address)) {
            sock->interface = ntohl(interface.s_addr);
        } else {
            error = EADDRNOTAVAIL;
        }
    }

    return error;
}

/**
 * @funcname set_membership
 *
 * @description
 * Lets the port of a socket join a multicast group or leave it. Called in the
 * critical section of the threads.
 *
 * @params
 * @table
 * @row{sock, const __libc_socket_t *, [in] The socket.}
 * @row{value, const void *, [in] The group: a struct ip_mreq.}
 * @row{length, socklen_t, [in] Its length.}
 * @row{is_member, bool, [in] Whether it joins the group.}
 * @endtable
 *
 * @return 0, EINVAL, EADDRNOTAVAIL, or the error number of jet_socket_join().
 *
 * @globals
 * @table
 * @row{posix_config_address, const uint32_t, The address of the partition, or
 *   0}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @row{request, struct ip_mreq, The group}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_01}: If the socket has a port and
 *   the own address in the value is that of the partition or @p{INADDR_ANY},
 *   @p set_membership() shall let the port join or leave the group and return
 *   0, or the error number: @p{EACCES} if the configuration does not allow it,
 *   @p{EADDRINUSE} if it is a member already, @p{EADDRNOTAVAIL} if it is none.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_01}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_02}: If the value is shorter than a
 *   @p{struct ip_mreq}, or the socket has no port, @p set_membership() shall
 *   return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_02}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_03}: If the own address in the
 *   value is another one, @p set_membership() shall return @p{EADDRNOTAVAIL}.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_01}: If @p length is not less than
 *   the size of a @p{struct ip_mreq}, @p has_port of the socket is true and
 *   @p{__libc_is_own_address()} returns true for @p{imr_interface},
 *   @p set_membership() shall call @p jet_socket_join() once with the @p id of
 *   the socket, @p imr_multiaddr in the byte order of the processor and
 *   @p{is_member}, and return its result.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_02}: If @p length is less than this
 *   size or @p has_port of the socket is false, @p set_membership() shall
 *   return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_02}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_03}: If neither is so and
 *   @p{__libc_is_own_address()} returns false, @p set_membership() shall return
 *   @p{EADDRNOTAVAIL}.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_01}
 * 2. If @p length is less than the size of @p request or @p{sock->has_port} is
 *    false: @llrref{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_02}
 *    1. Set @p error to @p{EINVAL}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_03}
 *    1. Call @p memcpy() with the arguments the address of @p request, @p value
 *       and the size of @p{request}, and discard the result.
 *    2. If @p{__libc_is_own_address(ntohl(request.imr_interface.s_addr),
 *       posix_config_address)} is true:
 *       @llrref{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_01}
 *       1. Call @p jet_socket_join() with the arguments @p{sock->id},
 *          @p{ntohl(request.imr_multiaddr.s_addr)} and
 *          @p{(pok_bool_t) is_member}, and store the result in @p error.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_03}
 *       1. Set @p error to @p{EADDRNOTAVAIL}.
 * 4. Return @p error. @llrref{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SET_MEMBERSHIP_03}
 *
 * @calls
 * - memcpy()
 * - ntohl()
 * - `__libc_is_own_address()`
 * - lja_do_syscall()
 */
static int set_membership(const __libc_socket_t *sock, const void *value,
                          socklen_t length, bool is_member)
{
    struct ip_mreq request;
    int error = 0;

    if ((length < sizeof(request)) || !sock->has_port) {
        error = EINVAL;
    } else {
        (void) memcpy(&request, value, sizeof(request));
        if (__libc_is_own_address(ntohl(request.imr_interface.s_addr),
                                  posix_config_address)) {
            error = jet_socket_join(sock->id,
                                    ntohl(request.imr_multiaddr.s_addr),
                                    (pok_bool_t) is_member);
        } else {
            error = EADDRNOTAVAIL;
        }
    }

    return error;
}

/**
 * @funcname read_value
 *
 * @description
 * Reads the value of an option that is a number: an int, or one byte for two of
 * the options, as other systems have them.
 *
 * @params
 * @table
 * @row{name, int, [in] Its name.}
 * @row{value, const void *, [in] The value of the application.}
 * @row{length, socklen_t, [in] Its length.}
 * @row{number, int *, [out] The number.}
 * @endtable
 *
 * @return 0, or EINVAL if the value is too short.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{byte, unsigned char, A value of one byte}
 * @row{error, int, The error number, 0 if there is none}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKOPT_READ_VALUE_01}: If the value is an @p{int},
 *   @p read_value() shall store it at @p number and return 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_READ_VALUE_01}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_READ_VALUE_02}: If the value has one byte and the
 *   option is @p{IP_MULTICAST_TTL} or @p{IP_MULTICAST_LOOP}, @p read_value()
 *   shall store this byte as a number from 0 to 255 at @p number and return 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_READ_VALUE_02}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_READ_VALUE_03}: If it has another length,
 *   @p read_value() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_READ_VALUE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKOPT_READ_VALUE_01}: If @p length is not less than the
 *   size of an @p{int}, @p read_value() shall copy an @p{int} from @p value to
 *   @p number and return 0.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_READ_VALUE_01}
 * - @llrid{LLRQ_LIBC_SOCKOPT_READ_VALUE_02}: If @p length is 1 and @p name is
 *   @p{IP_MULTICAST_TTL} or @p{IP_MULTICAST_LOOP}, @p read_value() shall store
 *   the byte at @p value at @p number and return 0.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_READ_VALUE_02}
 * - @llrid{LLRQ_LIBC_SOCKOPT_READ_VALUE_03}: If @p length is less than the
 *   size of an @p{int}, and it is not 1 or @p name is neither of both,
 *   @p read_value() shall return @p{EINVAL} without writing.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_READ_VALUE_03}
 *
 * @design
 * 1. Set @p byte to @p{0U}. @llrref{LLRQ_LIBC_SOCKOPT_READ_VALUE_02}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_READ_VALUE_01}
 * 3. If @p length is greater than or equal to the size of @p{*number}:
 *    @llrref{LLRQ_LIBC_SOCKOPT_READ_VALUE_01}
 *    1. Call @p memcpy() with the arguments @p number, @p value and the size of
 *       @p{*number}, and discard the result.
 * 4. Otherwise, if @p length is equal to the size of @p{byte}, and @p name is
 *    equal to @p{IP_MULTICAST_TTL} or to @p{IP_MULTICAST_LOOP}:
 *    @llrref{LLRQ_LIBC_SOCKOPT_READ_VALUE_02}
 *    1. Call @p memcpy() with the arguments the address of @p byte, @p value
 *       and the size of @p{byte}, and discard the result.
 *    2. Set @p{*number} to @p{(int) byte}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SOCKOPT_READ_VALUE_03}
 *    1. Set @p error to @p{EINVAL}.
 * 6. Return @p error. @llrref{LLRQ_LIBC_SOCKOPT_READ_VALUE_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_READ_VALUE_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_READ_VALUE_03}
 *
 * @calls
 * - memcpy()
 */
static int read_value(int name, const void *value, socklen_t length,
                      int *number)
{
    unsigned char byte = 0U;
    int error = 0;

    if (length >= sizeof(*number)) {
        (void) memcpy(number, value, sizeof(*number));
    } else if ((length == sizeof(byte))
               && ((name == IP_MULTICAST_TTL) || (name == IP_MULTICAST_LOOP))) {
        // Other systems have these two options as one byte.
        (void) memcpy(&byte, value, sizeof(byte));
        *number = (int) byte;
    } else {
        error = EINVAL;
    }

    return error;
}

/**
 * @funcname setsockopt
 *
 * @description
 * Sets an option of a socket (POSIX). SO_RCVBUF limits the bytes that wait in
 * the port, and SO_SNDBUF the length of a message. SO_REUSEADDR and IP_TTL are
 * only kept: a port is in one socket, and there are no routers. A multicast
 * group needs a port, so bind() comes first.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{level, int, [in] The level of the option.}
 * @row{option_name, int, [in] The name of the option.}
 * @row{option_value, const void *, [in] The value: an int, a struct in_addr or
 *   a struct ip_mreq.}
 * @row{option_len, socklen_t, [in] Its length.}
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
 * @row{number, int, The value of an option that is a number}
 * @row{error, int, The error number, 0 if there is none}
 * @row{sock, __libc_socket_t *, The socket}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_01}: If @p fildes is not an open
 *   descriptor, @p setsockopt() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_NET_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_01}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_02}: If @p fildes is an open descriptor
 *   of something else, @p setsockopt() shall set @p errno to @p{ENOTSOCK} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_NET_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_01}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_03}: If there is this option and the
 *   value is right, @p setsockopt() shall set the option and return 0.
 *   @traced_from{SRQ_LIBC_NET_016}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_02,
 *     LLRQ_LIBC_SOCKOPT_SETSOCKOPT_03, LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_04}: If @p option_value is NULL, or
 *   there is no such level, @p setsockopt() shall set @p errno to @p{EINVAL}
 *   and return -1.
 *   @traced_from{SRQ_LIBC_NET_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_05}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_05}: If the option can not have this
 *   value, @p setsockopt() shall set @p errno to the reason (@p{EINVAL},
 *   @p{EADDRNOTAVAIL}, @p{EACCES} or @p{EADDRINUSE}) and return -1.
 *   @traced_from{SRQ_LIBC_NET_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_02,
 *     LLRQ_LIBC_SOCKOPT_SETSOCKOPT_03, LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04,
 *     LLRQ_LIBC_SOCKOPT_SETSOCKOPT_06}
 * - @hlrid{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_06}: If the level has no such option,
 *   @p setsockopt() shall set @p errno to @p{ENOPROTOOPT} and return -1.
 *   @traced_from{SRQ_LIBC_NET_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_01}: If @p{__libc_socket_find()}
 *   returns NULL for @p{fildes}, @p setsockopt() shall set @p errno to the
 *   error that it gives and return -1.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_01,
 *     HLRQ_LIBC_SOCKOPT_SETSOCKOPT_02}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_02}: If @p level is @p{IPPROTO_IP} and
 *   @p option_name is @p{IP_MULTICAST_IF}, @p setsockopt() shall call
 *   @p set_interface() once with the socket and the value, and return 0 if this
 *   returns 0, and otherwise set @p errno to its result and return -1.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_03,
 *     HLRQ_LIBC_SOCKOPT_SETSOCKOPT_05}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_03}: If @p level is @p{IPPROTO_IP} and
 *   @p option_name is @p{IP_ADD_MEMBERSHIP} or @p{IP_DROP_MEMBERSHIP},
 *   @p setsockopt() shall call @p set_membership() once with the socket, the
 *   value and whether it is the first one, and use its result in the same way.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_03,
 *     HLRQ_LIBC_SOCKOPT_SETSOCKOPT_05}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04}: If the option is another one of
 *   @p{SOL_SOCKET} or @p{IPPROTO_IP} and @p read_value() returns 0 for the
 *   value, @p setsockopt() shall call @p set_number() once with the socket,
 *   @p{level}, @p option_name and the number, and use its result in the same
 *   way.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_03,
 *     HLRQ_LIBC_SOCKOPT_SETSOCKOPT_05, HLRQ_LIBC_SOCKOPT_SETSOCKOPT_06}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_05}: If @p option_value is NULL, or
 *   @p level is neither @p{SOL_SOCKET} nor @p{IPPROTO_IP}, @p setsockopt()
 *   shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_04}
 * - @llrid{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_06}: If @p read_value() returns an
 *   error number, @p setsockopt() shall set @p errno to it and return -1.
 *   @traced_from{HLRQ_LIBC_SOCKOPT_SETSOCKOPT_05}
 *
 * @design
 * 1. Set @p number to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_03},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_03},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_05},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_06}
 * 4. Set @p sock to @p{__libc_socket_find(fildes, &error)}.
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_01}
 * 5. If @p sock is not NULL, and @p option_value is NULL or @p level is not
 *    equal to @p{SOL_SOCKET} and not equal to @p{IPPROTO_IP}:
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_05}
 *    1. Set @p error to @p{EINVAL}.
 * 6. Otherwise, if @p sock is not NULL, @p level is equal to @p{IPPROTO_IP} and
 *    @p option_name is equal to @p{IP_MULTICAST_IF}:
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_02}
 *    1. Set @p error to @p{set_interface(sock, option_value, option_len)}.
 * 7. Otherwise, if @p sock is not NULL, @p level is equal to @p{IPPROTO_IP},
 *    and @p option_name is equal to @p{IP_ADD_MEMBERSHIP} or to
 *    @p{IP_DROP_MEMBERSHIP}: @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_03}
 *    1. Call @p set_membership() with the arguments @p sock, @p option_value,
 *       @p option_len and whether @p option_name is equal to
 *       @p{IP_ADD_MEMBERSHIP}, and store the result in @p error.
 * 8. Otherwise, if @p sock is not NULL:
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_06}
 *    1. Set @p error to
 *       @p{read_value(option_name, option_value, option_len, &number)}.
 *       @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_06}
 *    2. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04}
 *       1. Set @p error to @p{set_number(sock, level, option_name, number)}.
 * 9. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_01},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_02},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_03},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_05},
 *    @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_06}
 * 10. Return @p{__libc_result(error)}.
 *     @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_01},
 *     @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_02},
 *     @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_03},
 *     @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_04},
 *     @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_05},
 *     @llrref{LLRQ_LIBC_SOCKOPT_SETSOCKOPT_06}
 *
 * @calls
 * - msection_enter()
 * - `__libc_socket_find()`
 * - set_interface()
 * - set_membership()
 * - read_value()
 * - set_number()
 * - msection_leave()
 * - `__libc_result()`
 */
int setsockopt(int fildes, int level, int option_name, const void *option_value,
               socklen_t option_len)
{
    int number = 0;
    int error = 0;
    __libc_socket_t *sock;

    msection_enter(&__libc_thread_section);
    sock = __libc_socket_find(fildes, &error);
    if (sock == NULL) {
        // No socket.
    } else if ((option_value == NULL)
               || ((level != SOL_SOCKET) && (level != IPPROTO_IP))) {
        error = EINVAL;
    } else if ((level == IPPROTO_IP) && (option_name == IP_MULTICAST_IF)) {
        error = set_interface(sock, option_value, option_len);
    } else if ((level == IPPROTO_IP)
               && ((option_name == IP_ADD_MEMBERSHIP)
                   || (option_name == IP_DROP_MEMBERSHIP))) {
        error = set_membership(sock, option_value, option_len,
                               option_name == IP_ADD_MEMBERSHIP);
    } else {
        error = read_value(option_name, option_value, option_len, &number);
        if (error == 0) {
            error = set_number(sock, level, option_name, number);
        }
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}
