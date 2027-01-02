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

// How close() and the streams of libc close a file.

/**
 * @file
 * How close() and the streams close a file.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <core/syscall.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname __libc_file_close
 *
 * @description
 * Closes a descriptor that refers to no socket, for close() and the streams of
 * libc. If another thread just reads from the file or writes to it, this
 * function waits for it.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor.}
 * @endtable
 *
 * @return 0, or EBADF.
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
 * - @hlrid{HLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_01}: If @p fildes refers to a
 *   file or a directory, @p{__libc_file_close()} shall close it after all calls
 *   that use it, free the descriptor and return 0.
 *   @traced_from{SRQ_LIBC_FILE_010, SRQ_LIBC_FILE_031, SRQ_LIBC_STDIO_034}
 *   @traces_to{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_01,
 *     LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02,
 *     LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_04}
 * - @hlrid{HLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02}: If @p fildes refers to
 *   the console or a shared memory object, @p{__libc_file_close()} shall free
 *   the descriptor and return 0.
 *   @traced_from{SRQ_LIBC_FILE_010, SRQ_LIBC_STDIO_034}
 *   @traces_to{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02,
 *     LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_04}
 * - @hlrid{HLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_03}: If @p fildes is not
 *   open, or is that of a socket or a message queue, @p{__libc_file_close()}
 *   shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_FILE_010, SRQ_LIBC_STDIO_034}
 *   @traces_to{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_01}: @p{__libc_file_close()}
 *   shall first call @p{__libc_file_begin()} once with @p{fildes}, and if the
 *   result is not NULL, @p{__libc_file_end()} once with it at the end.
 *   @traced_from{HLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_01}
 * - @llrid{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02}: If the result of
 *   @p{__libc_file_begin()} is not NULL, or the @p type of the descriptor is
 *   @p{DESCRIPTOR_STREAM} or @p{DESCRIPTOR_SHM}, @p{__libc_file_close()} shall
 *   call @p jet_file_close() once with its @p object if the @p type is
 *   @p{DESCRIPTOR_FILE}, then @p{__libc_descriptor_set()} once with @p fildes
 *   and a descriptor of the @p type @p{DESCRIPTOR_FREE}, and return 0.
 *   @traced_from{HLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_01,
 *     HLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02}
 * - @llrid{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_03}: If the result of
 *   @p{__libc_file_begin()} is NULL, and the @p type of the descriptor is
 *   neither @p{DESCRIPTOR_STREAM} nor @p{DESCRIPTOR_SHM},
 *   @p{__libc_file_close()} shall return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_03}
 * - @llrid{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_04}: @p{__libc_file_close()}
 *   shall look at the descriptor with @p{__libc_descriptor_look()}, and close
 *   it, in the critical section @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_01,
 *     HLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02}
 *
 * @design
 * 1. Set @p nothing to a descriptor with the @p type @p{DESCRIPTOR_FREE},
 *    @p may_write @p{false} and @p object @p{0U}.
 *    @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02}
 * 2. Call @p{__libc_file_begin()} with the arguments @p fildes and the address
 *    of @p descriptor, and store the result in @p file.
 *    @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_01}
 * 3. Set @p error to @p 0. @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02}
 * 4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_04}
 * 5. Set @p descriptor to @p{__libc_descriptor_look(fildes)}.
 *    @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_04}
 * 6. If @p file is not NULL or @p{descriptor.type} is equal to
 *    @p{DESCRIPTOR_STREAM} or equal to @p{DESCRIPTOR_SHM}:
 *    @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02}
 *    1. If @p{descriptor.type} is equal to @p{DESCRIPTOR_FILE}:
 *       1. Call @p jet_file_close() with the argument @p{descriptor.object},
 *          and discard the result.
 *    2. Call @p{__libc_descriptor_set()} with the arguments @p fildes and
 *       @p{nothing}.
 * 7. Otherwise: @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_03}
 *    1. Set @p error to @p{EBADF}.
 * 8. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_04}
 * 9. If @p file is not NULL: @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_01}
 *    1. Call @p{__libc_file_end()} with the argument @p{file}.
 * 10. Return @p error. @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_02},
 *     @llrref{LLRQ_LIBC_FILE_CLOSE___LIBC_FILE_CLOSE_03}
 *
 * @calls
 * - `__libc_file_begin()`
 * - msection_enter()
 * - `__libc_descriptor_look()`
 * - jet_file_close()
 * - `__libc_descriptor_set()`
 * - msection_leave()
 * - `__libc_file_end()`
 */
int __libc_file_close(int fildes)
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
    if ((file != NULL) || (descriptor.type == DESCRIPTOR_STREAM) ||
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

    return error;
}
