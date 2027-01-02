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
 * Modified by Kirill Brazhnikov, 2027-01-02: files.
 */

// ftruncate() of libc.

/**
 * @file
 * ftruncate().
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#include <core/syscall.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname resize_file
 *
 * @description
 * Sets the size of an open file. The caller is in its critical section. It
 * waits for other changes of this partition, as write_file().
 *
 * @params
 * @table
 * @row{descriptor, const __libc_descriptor_t *, [in] What its descriptor refers
 *   to: a file or directory, or the root directory.}
 * @row{length, off_t, [in] The new size.}
 * @endtable
 *
 * @return 0; EINVAL for the root directory or a negative size; an error number
 *         of the kernel.
 *
 * @globals
 * @table
 * @row{__libc_change_section, msection_t, The critical section of what changes
 *   the volumes, and of the working directory}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_RESIZE_FILE_01}: If the file is open for
 *   writing, and its volume has room for @p length bytes of it,
 *   @p resize_file() shall set its size to @p{length}, with zeros behind what
 *   was its end before, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_RESIZE_FILE_01}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_RESIZE_FILE_02}: If it is the root directory, or
 *   @p length is negative, @p resize_file() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_FILE_002}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_RESIZE_FILE_02}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_RESIZE_FILE_03}: If the kernel does not set the
 *   size, @p resize_file() shall return its error number, and the file stays as
 *   it is.
 *   @traced_from{SRQ_LIBC_FILE_002}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_RESIZE_FILE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FTRUNCATE_RESIZE_FILE_01}: If the @p type of @p descriptor
 *   is @p{DESCRIPTOR_FILE}, and @p length is not negative, @p resize_file()
 *   shall call @p jet_file_resize() once with its @p object and @p length in
 *   the critical section @p{__libc_change_section}, and return its result.
 *   @traced_from{HLRQ_LIBC_FTRUNCATE_RESIZE_FILE_01,
 *     HLRQ_LIBC_FTRUNCATE_RESIZE_FILE_03}
 * - @llrid{LLRQ_LIBC_FTRUNCATE_RESIZE_FILE_02}: If the @p type is not
 *   @p{DESCRIPTOR_FILE}, or @p length is negative, @p resize_file() shall
 *   return @p{EINVAL} without a system call.
 *   @traced_from{HLRQ_LIBC_FTRUNCATE_RESIZE_FILE_02}
 *
 * @design
 * 1. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_FTRUNCATE_RESIZE_FILE_02}
 * 2. If @p{descriptor->type} is equal to @p{DESCRIPTOR_FILE} and @p length is
 *    greater than or equal to @p{0}:
 *    @llrref{LLRQ_LIBC_FTRUNCATE_RESIZE_FILE_01}
 *    1. Call @p msection_enter() with the address of @p{__libc_change_section}.
 *    2. Set @p error to
 *       @p{jet_file_resize(descriptor->object, (uint64_t) length)}.
 *    3. Call @p msection_leave() with the address of @p{__libc_change_section}.
 * 3. Return @p error. @llrref{LLRQ_LIBC_FTRUNCATE_RESIZE_FILE_01},
 *    @llrref{LLRQ_LIBC_FTRUNCATE_RESIZE_FILE_02}
 *
 * @calls
 * - msection_enter()
 * - jet_file_resize()
 * - msection_leave()
 */
static int resize_file(const __libc_descriptor_t *descriptor, off_t length)
{
    // Nobody can open the root directory for writing.
    int error = EINVAL;

    if ((descriptor->type == DESCRIPTOR_FILE) && (length >= 0)) {
        msection_enter(&__libc_change_section);
        error = jet_file_resize(descriptor->object, (uint64_t) length);
        msection_leave(&__libc_change_section);
    }

    return error;
}

/**
 * @funcname ftruncate
 *
 * @description
 * Sets the size of an open file or of a shared memory object (POSIX). The
 * offset of a file stays where it is. An object that a partition has mapped can
 * only grow, as its memory can't be taken away.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor.}
 * @row{length, off_t, [in] The new size, in bytes.}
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
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_01}: If @p fildes is that of a file
 *   that is open for writing, and its volume has room for it, @p ftruncate()
 *   shall set the size of the file to @p length and return 0.
 *   @traced_from{SRQ_LIBC_FILE_002}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}: If @p fildes is that of a shared
 *   memory object that is open for writing, and its memory block is large
 *   enough, @p ftruncate() shall set the size of the object to @p length and
 *   return 0.
 *   @traced_from{SRQ_LIBC_FILE_002}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}: If @p fildes is not open, is that
 *   of a message queue, or is that of a file that is open for reading only,
 *   @p ftruncate() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01,
 *     LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_04}: If @p length is negative, or
 *   @p fildes is that of something else, or of a shared memory object that is
 *   open for reading only, @p ftruncate() shall set @p errno to @p{EINVAL} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01,
 *     LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_05}: If @p length is too large,
 *   @p ftruncate() shall set @p errno to @p{EFBIG}, or to @p{ENOSPC} if only
 *   the volume has no room now, and return -1.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01,
 *     LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_06}: If a partition would lose memory
 *   of a shared memory object that it has mapped, @p ftruncate() shall set
 *   @p errno to @p{EBUSY} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01}: If @p{__libc_file_begin()} does
 *   not return NULL for @p{fildes}, @p ftruncate() shall call @p resize_file()
 *   once with the descriptor and @p{length}, then @p{__libc_file_end()} once,
 *   and return the result of @p{__libc_result()} for that of @p{resize_file()}.
 *   @traced_from{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_01,
 *     HLRQ_LIBC_FTRUNCATE_FTRUNCATE_03, HLRQ_LIBC_FTRUNCATE_FTRUNCATE_04,
 *     HLRQ_LIBC_FTRUNCATE_FTRUNCATE_05}
 * - @llrid{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}: If @p{__libc_file_begin()}
 *   returns NULL, the @p type of the descriptor is @p{DESCRIPTOR_SHM}, its
 *   @p may_write is true, and @p length is not negative, @p ftruncate() shall
 *   return the result of @p{__libc_result()} for that of @p jet_shm_truncate()
 *   for its @p object and @p{length}.
 *   @traced_from{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_02,
 *     HLRQ_LIBC_FTRUNCATE_FTRUNCATE_05, HLRQ_LIBC_FTRUNCATE_FTRUNCATE_06}
 * - @llrid{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}: If @p{__libc_file_begin()}
 *   returns NULL, and the @p type is not @p{DESCRIPTOR_SHM}, or @p may_write is
 *   false, or @p length is negative, @p ftruncate() shall return the result of
 *   @p{__libc_result()} for that of @p{__libc_file_refuse()} for the descriptor
 *   and @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_03,
 *     HLRQ_LIBC_FTRUNCATE_FTRUNCATE_04}
 *
 * @design
 * 1. Call @p{__libc_file_begin()} with the arguments @p fildes and the address
 *    of @p descriptor, and store the result in @p file.
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01},
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02},
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 * 2. If @p file is not NULL: @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01}
 *    1. Set @p error to @p{resize_file(&descriptor, length)}.
 *    2. Call @p{__libc_file_end()} with the argument @p{file}.
 * 3. Otherwise, if @p{descriptor.type} is equal to @p{DESCRIPTOR_SHM},
 *    @p{descriptor.may_write} is true and @p length is greater than or equal to
 *    @p{0}: @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}
 *    1. Set @p error to
 *       @p{jet_shm_truncate(descriptor.object, (size_t) length)}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 *    1. Set @p error to @p{__libc_file_refuse(&descriptor, EINVAL)}.
 * 5. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01},
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02},
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 *
 * @calls
 * - `__libc_file_begin()`
 * - resize_file()
 * - `__libc_file_end()`
 * - jet_shm_truncate()
 * - `__libc_file_refuse()`
 * - `__libc_result()`
 */
int ftruncate(int fildes, off_t length)
{
    __libc_descriptor_t descriptor;
    __libc_file_t *file = __libc_file_begin(fildes, &descriptor);
    int error;

    if (file != NULL) {
        error = resize_file(&descriptor, length);
        __libc_file_end(file);
    } else if ((descriptor.type == DESCRIPTOR_SHM) && descriptor.may_write &&
               (length >= 0)) {
        error = jet_shm_truncate(descriptor.object, (size_t) length);
    } else {
        error = __libc_file_refuse(&descriptor, EINVAL);
    }

    return __libc_result(error);
}
