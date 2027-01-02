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

// fgetc() of libc.

/**
 * @file
 * fgetc().
 */

#include <stddef.h>
#include <stdio.h>
#include <msection.h>
#include "stream.h"

/**
 * @funcname fgetc
 *
 * @description
 * Reads a byte from a stream (C standard, POSIX). Another thread that uses the
 * same stream waits meanwhile.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return The byte, as an unsigned char converted to int, or EOF: at the end of
 *         the file, or with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c, char, The byte}
 * @row{result, int, The number to return}
 * @row{count, size_t, How many bytes were read: 1 or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FGETC_FGETC_01}: If @p stream has another byte, @p fgetc()
 *   shall move the position of @p stream behind it and return it, converted to
 *   @p{unsigned char} and then to @p{int}.
 *   @traced_from{SRQ_LIBC_STDIO_026, SRQ_LIBC_STDIO_036}
 *   @traces_to{LLRQ_LIBC_FGETC_FGETC_01, LLRQ_LIBC_FGETC_FGETC_02}
 * - @hlrid{HLRQ_LIBC_FGETC_FGETC_02}: If the end-of-file indicator of @p stream
 *   is set, or its file is at the end, @p fgetc() shall set the indicator and
 *   return @p{EOF}.
 *   @traced_from{SRQ_LIBC_STDIO_021, SRQ_LIBC_STDIO_024, SRQ_LIBC_STDIO_036}
 *   @traces_to{LLRQ_LIBC_FGETC_FGETC_01, LLRQ_LIBC_FGETC_FGETC_03}
 * - @hlrid{HLRQ_LIBC_FGETC_FGETC_03}: If @p stream is not open for reading, or
 *   its file cannot be read, @p fgetc() shall set the error indicator of
 *   @p{stream}, set @p errno to the error number, @p{EBADF} in the first case,
 *   and return @p{EOF}.
 *   @traced_from{SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_036, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FGETC_FGETC_01, LLRQ_LIBC_FGETC_FGETC_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FGETC_FGETC_01}: @p fgetc() shall call
 *   @p{__libc_stream_read()} once with @p{stream}, the address of @p c and the
 *   size 1, in the critical section @p lock of @p stream.
 *   @traced_from{HLRQ_LIBC_FGETC_FGETC_01, HLRQ_LIBC_FGETC_FGETC_02,
 *     HLRQ_LIBC_FGETC_FGETC_03}
 * - @llrid{LLRQ_LIBC_FGETC_FGETC_02}: If @p{__libc_stream_read()} returns more
 *   than 0, @p fgetc() shall return @p c converted to @p{unsigned char} and
 *   then to @p{int}.
 *   @traced_from{HLRQ_LIBC_FGETC_FGETC_01}
 * - @llrid{LLRQ_LIBC_FGETC_FGETC_03}: If @p{__libc_stream_read()} returns 0,
 *   @p fgetc() shall return @p{EOF}.
 *   @traced_from{HLRQ_LIBC_FGETC_FGETC_02, HLRQ_LIBC_FGETC_FGETC_03}
 *
 * @design
 * 1. Set @p c to @p{'\0'}. @llrref{LLRQ_LIBC_FGETC_FGETC_01}
 * 2. Set @p result to @p{EOF}. @llrref{LLRQ_LIBC_FGETC_FGETC_03}
 * 3. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FGETC_FGETC_01}
 * 4. Call @p{__libc_stream_read()} with the argument @p{stream}, the address of
 *    @p c and the argument @p{sizeof(c)}, and store the result in @p count.
 *    @llrref{LLRQ_LIBC_FGETC_FGETC_01}
 * 5. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FGETC_FGETC_01}
 * 6. If @p count is greater than @p{0U}: @llrref{LLRQ_LIBC_FGETC_FGETC_02}
 *    1. Set @p result to @p{(int) (unsigned char) c}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_FGETC_FGETC_02},
 *    @llrref{LLRQ_LIBC_FGETC_FGETC_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_stream_read()`
 * - msection_leave()
 */
int fgetc(FILE *stream)
{
    char c = '\0';
    int result = EOF;
    size_t count;

    msection_enter(&stream->lock);
    count = __libc_stream_read(stream, &c, sizeof(c));
    msection_leave(&stream->lock);
    if (count > 0U) {
        result = (int) (unsigned char) c;
    }

    return result;
}
