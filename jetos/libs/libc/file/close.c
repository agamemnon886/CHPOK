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
 * Modified by Kirill Brazhnikov, 2027-01-02: what close() does with a file is
 * in file_close.c, for the streams, too. A standard stream uses its descriptor
 * when the console is closed.
 */

// close() of libc.

/**
 * @file
 * close().
 */

#include <unistd.h>
#include <msection.h>
#include "../network/network_internal.h"
#include "../pthread/pthread_internal.h"
#include "../stdio/stream.h"
#include "file_internal.h"

/**
 * @funcname close
 *
 * @description
 * Closes a descriptor (POSIX). If another thread just reads from the file or
 * writes to it, close() waits for it. A thread that waits at a socket gets an
 * error. A shared memory object stays, and so does what mmap() has mapped.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor.}
 * @endtable
 *
 * @return 0, or -1 with EBADF in errno.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @endtable
 *
 * @locals
 * @table
 * @row{descriptor, __libc_descriptor_t, What the descriptor refers to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CLOSE_CLOSE_01}: If @p fildes refers to a file or a
 *   directory, @p close() shall close it after all calls that use it, free the
 *   descriptor and return 0.
 *   @traced_from{SRQ_LIBC_FILE_010, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_CLOSE_CLOSE_02, LLRQ_LIBC_CLOSE_CLOSE_04}
 * - @hlrid{HLRQ_LIBC_CLOSE_CLOSE_02}: If @p fildes refers to a socket,
 *   @p close() shall close it, free the descriptor and return 0.
 *   @traced_from{SRQ_LIBC_FILE_010}
 *   @traces_to{LLRQ_LIBC_CLOSE_CLOSE_01, LLRQ_LIBC_CLOSE_CLOSE_04}
 * - @hlrid{HLRQ_LIBC_CLOSE_CLOSE_03}: If @p fildes refers to a shared memory
 *   object, @p close() shall free the descriptor and return 0.
 *   @traced_from{SRQ_LIBC_FILE_010}
 *   @traces_to{LLRQ_LIBC_CLOSE_CLOSE_02, LLRQ_LIBC_CLOSE_CLOSE_04}
 * - @hlrid{HLRQ_LIBC_CLOSE_CLOSE_04}: If @p fildes is not open, or is that of a
 *   message queue, @p close() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CLOSE_CLOSE_02, LLRQ_LIBC_CLOSE_CLOSE_04}
 * - @hlrid{HLRQ_LIBC_CLOSE_CLOSE_05}: If @p fildes refers to the console,
 *   @p close() shall free the descriptor and return 0: from then on, the
 *   standard stream with this number uses the file that gets the descriptor
 *   next, and until then none.
 *   @traced_from{SRQ_LIBC_FILE_010, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_CLOSE_CLOSE_02, LLRQ_LIBC_CLOSE_CLOSE_03,
 *     LLRQ_LIBC_CLOSE_CLOSE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CLOSE_CLOSE_01}: If the @p type of the result of
 *   @p{__libc_descriptor_look()} for @p fildes is @p{DESCRIPTOR_SOCKET},
 *   @p close() shall call @p{__libc_socket_close()} once with @p fildes and its
 *   socket, both in the critical section @p{__libc_thread_section}, and not
 *   call @p{__libc_file_close()}.
 *   @traced_from{HLRQ_LIBC_CLOSE_CLOSE_02}
 * - @llrid{LLRQ_LIBC_CLOSE_CLOSE_02}: If the @p type is not
 *   @p{DESCRIPTOR_SOCKET}, @p close() shall call @p{__libc_file_close()} once
 *   with @p fildes.
 *   @traced_from{HLRQ_LIBC_CLOSE_CLOSE_01, HLRQ_LIBC_CLOSE_CLOSE_03,
 *     HLRQ_LIBC_CLOSE_CLOSE_04, HLRQ_LIBC_CLOSE_CLOSE_05}
 * - @llrid{LLRQ_LIBC_CLOSE_CLOSE_03}: If and only if the @p type is
 *   @p{DESCRIPTOR_STREAM}, @p close() shall call
 *   @p{__libc_stream_leave_console()} once with @p fildes before.
 *   @traced_from{HLRQ_LIBC_CLOSE_CLOSE_05}
 * - @llrid{LLRQ_LIBC_CLOSE_CLOSE_04}: @p close() shall return the result of
 *   @p{__libc_result()} for the result of @p{__libc_file_close()}, or for 0 if
 *   it has not called it.
 *   @traced_from{HLRQ_LIBC_CLOSE_CLOSE_01, HLRQ_LIBC_CLOSE_CLOSE_02,
 *     HLRQ_LIBC_CLOSE_CLOSE_03, HLRQ_LIBC_CLOSE_CLOSE_04,
 *     HLRQ_LIBC_CLOSE_CLOSE_05}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_CLOSE_CLOSE_04}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_01}
 * 3. Set @p descriptor to @p{__libc_descriptor_look(fildes)}.
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_01}, @llrref{LLRQ_LIBC_CLOSE_CLOSE_02},
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_03}
 * 4. If @p{descriptor.type} is equal to @p{DESCRIPTOR_SOCKET}:
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_01}
 *    1. Call @p{__libc_socket_close()} with the arguments @p fildes and
 *       @p{__libc_socket_find(fildes, &error)}.
 * 5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_01}
 * 6. If @p{descriptor.type} is equal to @p{DESCRIPTOR_STREAM}:
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_03}
 *    1. Call @p{__libc_stream_leave_console()} with the argument @p{fildes}.
 * 7. If @p{descriptor.type} is not equal to @p{DESCRIPTOR_SOCKET}:
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_01}, @llrref{LLRQ_LIBC_CLOSE_CLOSE_02}
 *    1. Set @p error to @p{__libc_file_close(fildes)}.
 * 8. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_CLOSE_CLOSE_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_descriptor_look()`
 * - `__libc_socket_close()`
 * - `__libc_socket_find()`
 * - msection_leave()
 * - `__libc_stream_leave_console()`
 * - `__libc_file_close()`
 * - `__libc_result()`
 */
int close(int fildes)
{
    __libc_descriptor_t descriptor;
    int error = 0;

    msection_enter(&__libc_thread_section);
    descriptor = __libc_descriptor_look(fildes);
    if (descriptor.type == DESCRIPTOR_SOCKET) {
        __libc_socket_close(fildes, __libc_socket_find(fildes, &error));
    }
    msection_leave(&__libc_thread_section);
    if (descriptor.type == DESCRIPTOR_STREAM) {
        __libc_stream_leave_console(fildes);
    }
    if (descriptor.type != DESCRIPTOR_SOCKET) {
        error = __libc_file_close(fildes);
    }

    return __libc_result(error);
}
