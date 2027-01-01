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

// ftruncate() of libc.

/**
 * @file
 * ftruncate().
 */

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname ftruncate
 *
 * @description
 * Sets the size of a shared memory object (POSIX), for all partitions. What is
 * in the memory stays there: an object that becomes smaller and larger again
 * has the same contents as before.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the object, open for writing.}
 * @row{length, off_t, [in] The new size, in bytes.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno: EBADF, EINVAL, EFBIG or
 *         EBUSY.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{descriptor, const __libc_descriptor_t, What the descriptor refers to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_01}: If @p fildes is the descriptor of
 *   a shared memory object that is open for writing, @p length is from 0 to the
 *   size of its memory block, and the object does not become smaller or no
 *   partition has it mapped, @p ftruncate() shall set its size to @p length and
 *   return 0.
 *   @traced_from{SRQ_LIBC_FILE_002}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}: If @p fildes is not an open
 *   descriptor, @p ftruncate() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}: If @p fildes refers to no shared
 *   memory object or is only open for reading, or @p length is negative,
 *   @p ftruncate() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_04}: If @p length is greater than the
 *   size of the memory block, @p ftruncate() shall set @p errno to @p{EFBIG}
 *   and return -1.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 * - @hlrid{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_05}: If the object would become
 *   smaller, but a partition has it mapped, @p ftruncate() shall set @p errno
 *   to @p{EBUSY} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01}: If the @p type of the result of
 *   @p{__libc_descriptor_get()} for @p fildes is @p{DESCRIPTOR_FREE},
 *   @p ftruncate() shall return the result of @p{__libc_result()} for
 *   @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}
 * - @llrid{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}: If this @p type is neither
 *   @p{DESCRIPTOR_FREE} nor @p{DESCRIPTOR_SHM}, or it is @p{DESCRIPTOR_SHM} and
 *   @p may_write is false or @p length is negative, @p ftruncate() shall return
 *   the result of @p{__libc_result()} for @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 * - @llrid{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}: If this @p type is
 *   @p{DESCRIPTOR_SHM}, @p may_write is true and @p length is not negative,
 *   @p ftruncate() shall call @p jet_shm_truncate() once with the @p object of
 *   the descriptor and @p{length}, and return the result of @p{__libc_result()}
 *   for its result.
 *   @traced_from{HLRQ_LIBC_FTRUNCATE_FTRUNCATE_01,
 *     HLRQ_LIBC_FTRUNCATE_FTRUNCATE_04, HLRQ_LIBC_FTRUNCATE_FTRUNCATE_05}
 *
 * @design
 * 1. Set @p descriptor to @p{__libc_descriptor_get(fildes)}.
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01},
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02},
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 * 2. If @p descriptor.type is equal to @p{DESCRIPTOR_FREE}:
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01}
 *    1. Set @p error to @p{EBADF}.
 * 3. Otherwise, if @p descriptor.type is not equal to @p{DESCRIPTOR_SHM},
 *    @p descriptor.may_write is false or @p length is less than @p{0}:
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02}
 *    1. Set @p error to @p{EINVAL}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 *    1. Set @p error to
 *       @p{jet_shm_truncate(descriptor.object, (size_t) length)}.
 * 5. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_01},
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_02},
 *    @llrref{LLRQ_LIBC_FTRUNCATE_FTRUNCATE_03}
 *
 * @calls
 * - `__libc_descriptor_get()`
 * - jet_shm_truncate()
 * - `__libc_result()`
 */
int ftruncate(int fildes, off_t length)
{
    const __libc_descriptor_t descriptor = __libc_descriptor_get(fildes);
    int error;

    if (descriptor.type == DESCRIPTOR_FREE) {
        error = EBADF;
    } else if ((descriptor.type != DESCRIPTOR_SHM) || !descriptor.may_write ||
               (length < 0)) {
        error = EINVAL;
    } else {
        error = jet_shm_truncate(descriptor.object, (size_t) length);
    }

    return __libc_result(error);
}
