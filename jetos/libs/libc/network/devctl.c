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

// posix_devctl() of libc.

/**
 * @file
 * posix_devctl(): the commands FIONBIO and SOCKCLOSE for sockets.
 */

#include <devctl.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/ioctl.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "network_internal.h"

/**
 * @funcname posix_devctl
 *
 * @description
 * Gives a command to a socket (POSIX). FACE restricts the function to sockets
 * and requires two commands: FIONBIO sets whether functions wait for the
 * socket, and SOCKCLOSE closes it, also while threads wait for it.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{dcmd, int, [in] The command.}
 * @row{dev_data_ptr, void *, [in] For FIONBIO, the address of an int: not 0 if
 *   no function is to wait.}
 * @row{nbyte, size_t, [in] The length of this data.}
 * @row{dev_info_ptr, int *, [in] Not used: no command has a second result.}
 * @endtable
 *
 * @return 0 or the error number; errno is not set.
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
 * @row{value, int, The data of FIONBIO}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01}: If @p dcmd is @p{FIONBIO},
 *   @p posix_devctl() shall let the functions wait for the socket if the
 *   @p{int} at @p dev_data_ptr is 0, and let them fail with @p{EAGAIN} instead
 *   if it is not, and return 0.
 *   @traced_from{SRQ_LIBC_NET_019}
 *   @traces_to{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01}
 * - @hlrid{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_02}: If @p dcmd is @p{SOCKCLOSE},
 *   @p posix_devctl() shall close the socket, let the functions that wait for
 *   it fail with @p{EBADF}, and return 0.
 *   @traced_from{SRQ_LIBC_NET_019}
 *   @traces_to{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_02}
 * - @hlrid{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_03}: If @p fildes is not an open
 *   descriptor, @p posix_devctl() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_NET_019}
 *   @traces_to{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_03}
 * - @hlrid{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04}: If @p fildes is an open
 *   descriptor of something else, @p posix_devctl() shall return @p{ENOTTY}.
 *   @traced_from{SRQ_LIBC_NET_019}
 *   @traces_to{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04}
 * - @hlrid{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_05}: If @p dcmd is another command, or
 *   the data of @p{FIONBIO} is missing or too short, @p posix_devctl() shall
 *   return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_NET_019}
 *   @traces_to{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_05,
 *     LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01}: If @p dcmd is @p{FIONBIO},
 *   @p dev_data_ptr is not NULL and @p nbyte is not less than the size of an
 *   @p{int}, @p posix_devctl() shall set @p is_nonblocking of the socket to
 *   whether the @p{int} at @p dev_data_ptr is not 0, and return 0.
 *   @traced_from{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01}
 * - @llrid{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_02}: If @p dcmd is @p{SOCKCLOSE},
 *   @p posix_devctl() shall call @p{__libc_socket_close()} once with @p fildes
 *   and the socket, and return 0.
 *   @traced_from{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_02}
 * - @llrid{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_03}: If @p{__libc_socket_find()}
 *   returns NULL with @p{EBADF}, @p posix_devctl() shall return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_03}
 * - @llrid{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04}: If @p{__libc_socket_find()}
 *   returns NULL with @p{ENOTSOCK}, @p posix_devctl() shall return @p{ENOTTY}.
 *   @traced_from{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04}
 * - @llrid{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_05}: If @p dcmd is neither @p{FIONBIO}
 *   nor @p{SOCKCLOSE}, @p posix_devctl() shall return @p{EINVAL} without
 *   changing the socket.
 *   @traced_from{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_05}
 * - @llrid{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_06}: If @p dcmd is @p{FIONBIO}, and
 *   @p dev_data_ptr is NULL or @p nbyte is less than the size of an @p{int},
 *   @p posix_devctl() shall return @p{EINVAL} without changing the socket.
 *   @traced_from{HLRQ_LIBC_DEVCTL_POSIX_DEVCTL_05}
 *
 * @design
 * 1. Set @p value to @p 0. @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01},
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_02}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01},
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_02},
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_03},
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04},
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_05},
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_06}
 * 4. Set @p sock to @p{__libc_socket_find(fildes, &error)}.
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_03},
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04}
 * 5. If @p sock is NULL: @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_03},
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04}
 *    1. If @p error is equal to @p{ENOTSOCK}:
 *       @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04}
 *       1. Set @p error to @p{ENOTTY}.
 * 6. Otherwise, if @p dcmd is equal to @p{SOCKCLOSE}:
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_02}
 *    1. Call @p{__libc_socket_close()} with the arguments @p fildes and
 *       @p sock.
 * 7. Otherwise, if @p dcmd is not equal to @p{FIONBIO}:
 *    @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_05}
 *    1. Set @p error to @p{EINVAL}.
 * 8. Otherwise, if @p dev_data_ptr is NULL or @p nbyte is less than the size of
 *    @p value: @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_06}
 *    1. Set @p error to @p{EINVAL}.
 * 9. Otherwise: @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01}
 *    1. Call @p memcpy() with the arguments the address of @p value,
 *       @p dev_data_ptr and the size of @p{value}, and discard the result.
 *    2. Set @p{sock->is_nonblocking} to whether @p value is not equal to @p 0.
 * 10. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_02},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_03},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_05},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_06}
 * 11. Return @p error. @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_01},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_02},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_03},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_04},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_05},
 *     @llrref{LLRQ_LIBC_DEVCTL_POSIX_DEVCTL_06}
 *
 * @calls
 * - msection_enter()
 * - `__libc_socket_find()`
 * - `__libc_socket_close()`
 * - memcpy()
 * - msection_leave()
 */
int posix_devctl(int fildes, int dcmd, void *dev_data_ptr, size_t nbyte,
                 int *dev_info_ptr)
{
    int value = 0;
    int error = 0;
    __libc_socket_t *sock;

    // No command has a second result.
    (void) dev_info_ptr;

    msection_enter(&__libc_thread_section);
    sock = __libc_socket_find(fildes, &error);
    if (sock == NULL) {
        if (error == ENOTSOCK) {
            error = ENOTTY;
        }
    } else if (dcmd == SOCKCLOSE) {
        __libc_socket_close(fildes, sock);
    } else if (dcmd != FIONBIO) {
        error = EINVAL;
    } else if ((dev_data_ptr == NULL) || (nbyte < sizeof(value))) {
        error = EINVAL;
    } else {
        (void) memcpy(&value, dev_data_ptr, sizeof(value));
        sock->is_nonblocking = value != 0;
    }
    msection_leave(&__libc_thread_section);

    return error;
}
