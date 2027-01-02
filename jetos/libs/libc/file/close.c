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

// close() of libc.

/**
 * @file
 * close().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <unistd.h>
#include <core/syscall.h>
#include <msection.h>
#include "../network/network_internal.h"
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname close
 *
 * @description
 * Closes a descriptor (POSIX). If another thread just reads from the file or
 * writes to it, close() waits for it. A thread that waits at a socket gets an
 * error. A shared memory object stays, and so does what mmap() has mapped.
 * After the descriptor of a standard stream, the stream still writes to the
 * console.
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
 * @row{nothing, const __libc_descriptor_t, What a free descriptor is}
 * @row{descriptor, __libc_descriptor_t, What the descriptor refers to}
 * @row{file, __libc_file_t *, What the library knows of the file, or NULL if it
 *   is none}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CLOSE_CLOSE_01}: If @p fildes refers to a file or a
 *   directory, @p close() shall close it after all calls that use it, free the
 *   descriptor and return 0.
 *   @traced_from{SRQ_LIBC_FILE_010, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_CLOSE_CLOSE_01, LLRQ_LIBC_CLOSE_CLOSE_02,
 *     LLRQ_LIBC_CLOSE_CLOSE_05}
 * - @hlrid{HLRQ_LIBC_CLOSE_CLOSE_02}: If @p fildes refers to a socket,
 *   @p close() shall close it, free the descriptor and return 0.
 *   @traced_from{SRQ_LIBC_FILE_010}
 *   @traces_to{LLRQ_LIBC_CLOSE_CLOSE_03, LLRQ_LIBC_CLOSE_CLOSE_05}
 * - @hlrid{HLRQ_LIBC_CLOSE_CLOSE_03}: If @p fildes refers to the console or a
 *   shared memory object, @p close() shall free the descriptor and return 0.
 *   @traced_from{SRQ_LIBC_FILE_010}
 *   @traces_to{LLRQ_LIBC_CLOSE_CLOSE_02, LLRQ_LIBC_CLOSE_CLOSE_05}
 * - @hlrid{HLRQ_LIBC_CLOSE_CLOSE_04}: If @p fildes is not open, or is that of a
 *   message queue, @p close() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CLOSE_CLOSE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CLOSE_CLOSE_01}: @p close() shall first call
 *   @p{__libc_file_begin()} once with @p{fildes}, and if the result is not
 *   NULL, @p{__libc_file_end()} once with it at the end.
 *   @traced_from{HLRQ_LIBC_CLOSE_CLOSE_01}
 * - @llrid{LLRQ_LIBC_CLOSE_CLOSE_02}: If the result of @p{__libc_file_begin()}
 *   is not NULL, or the @p type of the descriptor is @p{DESCRIPTOR_STREAM} or
 *   @p{DESCRIPTOR_SHM}, @p close() shall call @p jet_file_close() once with its
 *   @p object if the @p type is @p{DESCRIPTOR_FILE}, then
 *   @p{__libc_descriptor_set()} once with @p fildes and a descriptor of the
 *   @p type @p{DESCRIPTOR_FREE}, and return the result of @p{__libc_result()}
 *   for 0.
 *   @traced_from{HLRQ_LIBC_CLOSE_CLOSE_01, HLRQ_LIBC_CLOSE_CLOSE_03}
 * - @llrid{LLRQ_LIBC_CLOSE_CLOSE_03}: If the @p type of the descriptor is
 *   @p{DESCRIPTOR_SOCKET}, @p close() shall call @p{__libc_socket_close()} once
 *   with @p fildes and its socket, and return the result of @p{__libc_result()}
 *   for 0.
 *   @traced_from{HLRQ_LIBC_CLOSE_CLOSE_02}
 * - @llrid{LLRQ_LIBC_CLOSE_CLOSE_04}: If the result of @p{__libc_file_begin()}
 *   is NULL, and the @p type of the descriptor is none of
 *   @p{DESCRIPTOR_STREAM}, @p{DESCRIPTOR_SHM} and @p{DESCRIPTOR_SOCKET},
 *   @p close() shall return the result of @p{__libc_result()} for @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_CLOSE_CLOSE_04}
 * - @llrid{LLRQ_LIBC_CLOSE_CLOSE_05}: @p close() shall look at the descriptor
 *   with @p{__libc_descriptor_look()}, and close it, in the critical section
 *   @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_CLOSE_CLOSE_01, HLRQ_LIBC_CLOSE_CLOSE_02,
 *     HLRQ_LIBC_CLOSE_CLOSE_03}
 *
 * @design
 * 1. Set @p nothing to a descriptor with the @p type @p{DESCRIPTOR_FREE},
 *    @p may_write @p{false} and @p object @p{0U}.
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_02}
 * 2. Call @p{__libc_file_begin()} with the arguments @p fildes and the address
 *    of @p descriptor, and store the result in @p file.
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_01}
 * 3. Set @p error to @p 0. @llrref{LLRQ_LIBC_CLOSE_CLOSE_02},
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_03}
 * 4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_05}
 * 5. Set @p descriptor to @p{__libc_descriptor_look(fildes)}.
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_05}
 * 6. If @p{descriptor.type} is equal to @p{DESCRIPTOR_SOCKET}:
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_03}
 *    1. Call @p{__libc_socket_close()} with the arguments @p fildes and
 *       @p{__libc_socket_find(fildes, &error)}.
 * 7. Otherwise, if @p file is not NULL or @p{descriptor.type} is equal to
 *    @p{DESCRIPTOR_STREAM} or equal to @p{DESCRIPTOR_SHM}:
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_02}
 *    1. If @p{descriptor.type} is equal to @p{DESCRIPTOR_FILE}:
 *       @llrref{LLRQ_LIBC_CLOSE_CLOSE_02}
 *       1. Call @p jet_file_close() with the argument @p{descriptor.object},
 *          and discard the result.
 *    2. Call @p{__libc_descriptor_set()} with the arguments @p fildes and
 *       @p{nothing}.
 * 8. Otherwise: @llrref{LLRQ_LIBC_CLOSE_CLOSE_04}
 *    1. Set @p error to @p{EBADF}.
 * 9. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_CLOSE_CLOSE_05}
 * 10. If @p file is not NULL: @llrref{LLRQ_LIBC_CLOSE_CLOSE_01}
 *     1. Call @p{__libc_file_end()} with the argument @p{file}.
 * 11. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_CLOSE_CLOSE_02},
 *     @llrref{LLRQ_LIBC_CLOSE_CLOSE_03}, @llrref{LLRQ_LIBC_CLOSE_CLOSE_04}
 *
 * @calls
 * - `__libc_file_begin()`
 * - msection_enter()
 * - `__libc_descriptor_look()`
 * - `__libc_socket_close()`
 * - `__libc_socket_find()`
 * - jet_file_close()
 * - `__libc_descriptor_set()`
 * - msection_leave()
 * - `__libc_file_end()`
 * - `__libc_result()`
 */
int close(int fildes)
{
    const __libc_descriptor_t nothing = {
        .type = DESCRIPTOR_FREE, .may_write = false, .object = 0U
    };
    __libc_descriptor_t descriptor;
    // Nobody uses the file any more then.
    __libc_file_t *file = __libc_file_begin(fildes, &descriptor);
    int error = 0;

    msection_enter(&__libc_thread_section);
    descriptor = __libc_descriptor_look(fildes);
    if (descriptor.type == DESCRIPTOR_SOCKET) {
        __libc_socket_close(fildes, __libc_socket_find(fildes, &error));
    } else if ((file != NULL) || (descriptor.type == DESCRIPTOR_STREAM) ||
               (descriptor.type == DESCRIPTOR_SHM)) {
        if (descriptor.type == DESCRIPTOR_FILE) {
            (void) jet_file_close(descriptor.object);
        }
        __libc_descriptor_set(fildes, nothing);
    } else {
        error = EBADF;
    }
    msection_leave(&__libc_thread_section);
    if (file != NULL) {
        __libc_file_end(file);
    }

    return __libc_result(error);
}
