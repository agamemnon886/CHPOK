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

// fileno() of libc.

/**
 * @file
 * fileno().
 */

#include <errno.h>
#include <stdio.h>
#include <msection.h>
#include "../file/file_internal.h"
#include "stream.h"

/**
 * @funcname fileno
 *
 * @description
 * Gives the descriptor of a stream (POSIX).
 *
 * @params
 * @table
 * @row{stream, FILE *, [in] The stream; its critical section is used.}
 * @endtable
 *
 * @return The descriptor, or -1 with EBADF in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fildes, int, The descriptor}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILENO_FILENO_01}: If the descriptor of @p stream is open,
 *   @p fileno() shall return it.
 *   @traced_from{SRQ_LIBC_STDIO_035}
 *   @traces_to{LLRQ_LIBC_FILENO_FILENO_01, LLRQ_LIBC_FILENO_FILENO_02}
 * - @hlrid{HLRQ_LIBC_FILENO_FILENO_02}: If @p stream has no descriptor, or the
 *   application has closed it, @p fileno() shall set @p errno to @p{EBADF} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_STDIO_035, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FILENO_FILENO_01, LLRQ_LIBC_FILENO_FILENO_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILENO_FILENO_01}: @p fileno() shall read @p fildes of
 *   @p stream in the critical section @p lock of @p{stream}, and call
 *   @p{__libc_descriptor_get()} once with it.
 *   @traced_from{HLRQ_LIBC_FILENO_FILENO_01, HLRQ_LIBC_FILENO_FILENO_02}
 * - @llrid{LLRQ_LIBC_FILENO_FILENO_02}: If the @p type of the result is not
 *   @p{DESCRIPTOR_FREE}, @p fileno() shall return @p fildes.
 *   @traced_from{HLRQ_LIBC_FILENO_FILENO_01}
 * - @llrid{LLRQ_LIBC_FILENO_FILENO_03}: If the @p type is @p{DESCRIPTOR_FREE},
 *   @p fileno() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{HLRQ_LIBC_FILENO_FILENO_02}
 *
 * @design
 * 1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FILENO_FILENO_01}
 * 2. Set @p fildes to @p{stream->fildes}. @llrref{LLRQ_LIBC_FILENO_FILENO_01}
 * 3. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FILENO_FILENO_01}
 * 4. If @p{__libc_descriptor_get(fildes).type} is equal to @p{DESCRIPTOR_FREE}:
 *    @llrref{LLRQ_LIBC_FILENO_FILENO_01}, @llrref{LLRQ_LIBC_FILENO_FILENO_03}
 *    1. Set @p errno to @p{EBADF}. @llrref{LLRQ_LIBC_FILENO_FILENO_03}
 *    2. Set @p fildes to @p{-1}. @llrref{LLRQ_LIBC_FILENO_FILENO_03}
 * 5. Return @p fildes. @llrref{LLRQ_LIBC_FILENO_FILENO_02},
 *    @llrref{LLRQ_LIBC_FILENO_FILENO_03}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 * - `__libc_descriptor_get()`
 * - `__errno_location()`
 */
int fileno(FILE *stream)
{
    int fildes;

    msection_enter(&stream->lock);
    fildes = stream->fildes;
    msection_leave(&stream->lock);
    if (__libc_descriptor_get(fildes).type == DESCRIPTOR_FREE) {
        errno = EBADF;
        fildes = -1;
    }

    return fildes;
}
