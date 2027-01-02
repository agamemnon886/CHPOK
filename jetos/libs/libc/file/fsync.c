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

// fsync() of libc.

/**
 * @file
 * fsync().
 */

#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname fsync
 *
 * @description
 * Returns when everything that was written to a file is where it stays (POSIX).
 * Each file system decides what that means: that in RAM has nothing to do,
 * because every write() goes to this place.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the file, which may also be open for
 *   reading only.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{descriptor, __libc_descriptor_t, What the descriptor refers to}
 * @row{file, __libc_file_t *, What the library knows of the file, or NULL if it
 *   is none}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FSYNC_FSYNC_01}: If @p fildes is that of a file or a
 *   directory, @p fsync() shall return 0 after everything that was written to
 *   it is where it stays.
 *   @traced_from{SRQ_LIBC_FILE_014}
 *   @traces_to{LLRQ_LIBC_FSYNC_FSYNC_01, LLRQ_LIBC_FSYNC_FSYNC_02}
 * - @hlrid{HLRQ_LIBC_FSYNC_FSYNC_02}: If @p fildes is not open, or is that of a
 *   message queue, @p fsync() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FSYNC_FSYNC_03}
 * - @hlrid{HLRQ_LIBC_FSYNC_FSYNC_03}: If @p fildes is that of the console, a
 *   socket or a shared memory object, @p fsync() shall set @p errno to
 *   @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FSYNC_FSYNC_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FSYNC_FSYNC_01}: If @p{__libc_file_begin()} does not
 *   return NULL for @p{fildes}, and the @p type of the descriptor is
 *   @p{DESCRIPTOR_FILE}, @p fsync() shall call @p jet_file_sync() once with its
 *   @p{object}, then @p{__libc_file_end()} once, and return the result of
 *   @p{__libc_result()} for that of @p{jet_file_sync()}.
 *   @traced_from{HLRQ_LIBC_FSYNC_FSYNC_01}
 * - @llrid{LLRQ_LIBC_FSYNC_FSYNC_02}: If @p{__libc_file_begin()} does not
 *   return NULL, and the @p type is not @p{DESCRIPTOR_FILE}, @p fsync() shall
 *   call @p{__libc_file_end()} once, and return the result of
 *   @p{__libc_result()} for 0.
 *   @traced_from{HLRQ_LIBC_FSYNC_FSYNC_01}
 * - @llrid{LLRQ_LIBC_FSYNC_FSYNC_03}: If @p{__libc_file_begin()} returns NULL,
 *   @p fsync() shall return the result of @p{__libc_result()} for that of
 *   @p{__libc_file_refuse()} for the descriptor and @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_FSYNC_FSYNC_02, HLRQ_LIBC_FSYNC_FSYNC_03}
 *
 * @design
 * 1. Call @p{__libc_file_begin()} with the arguments @p fildes and the address
 *    of @p descriptor, and store the result in @p file.
 *    @llrref{LLRQ_LIBC_FSYNC_FSYNC_01}, @llrref{LLRQ_LIBC_FSYNC_FSYNC_02},
 *    @llrref{LLRQ_LIBC_FSYNC_FSYNC_03}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_FSYNC_FSYNC_02}
 * 3. If @p file is NULL: @llrref{LLRQ_LIBC_FSYNC_FSYNC_03}
 *    1. Set @p error to @p{__libc_file_refuse(&descriptor, EINVAL)}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_FSYNC_FSYNC_01},
 *    @llrref{LLRQ_LIBC_FSYNC_FSYNC_02}
 *    1. If @p{descriptor.type} is equal to @p{DESCRIPTOR_FILE}:
 *       @llrref{LLRQ_LIBC_FSYNC_FSYNC_01}
 *       1. Set @p error to @p{jet_file_sync(descriptor.object)}.
 *    2. Call @p{__libc_file_end()} with the argument @p{file}.
 * 5. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_FSYNC_FSYNC_01},
 *    @llrref{LLRQ_LIBC_FSYNC_FSYNC_02}, @llrref{LLRQ_LIBC_FSYNC_FSYNC_03}
 *
 * @calls
 * - `__libc_file_begin()`
 * - `__libc_file_refuse()`
 * - jet_file_sync()
 * - `__libc_file_end()`
 * - `__libc_result()`
 */
int fsync(int fildes)
{
    __libc_descriptor_t descriptor;
    __libc_file_t *file = __libc_file_begin(fildes, &descriptor);
    int error = 0;

    if (file == NULL) {
        error = __libc_file_refuse(&descriptor, EINVAL);
    } else {
        if (descriptor.type == DESCRIPTOR_FILE) {
            error = jet_file_sync(descriptor.object);
        }
        __libc_file_end(file);
    }

    return __libc_result(error);
}
