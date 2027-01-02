/*
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: streams for files: the comments
 * name the error numbers of write().
 */

/*
 * fputs() of libc: a string written to a stream.
 */

/**
 * @file
 * fputs() of libc.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements fputs() of libc.
 */

/**
 * @funcname fputs
 *
 * @description
 * Writes a string, without its null byte, to a stream (C standard,
 * POSIX.1-2024), as one call that holds the lock of the stream.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return 0 if the bytes are written, or @p{EOF} if there is an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The result}
 * @row{written, bool, Whether the stream has taken the bytes}
 * @row{lost, size_t, How many bytes the end of the call has lost}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FPUTS_FPUTS_01}: If @p stream is open for writing, and no
 *   write fails, @p fputs() shall write the bytes of @p s before its null byte
 *   to @p stream, holding the lock of @p stream for the whole call, and return
 *   0.
 *   @traced_from{SRQ_LIBC_STDIO_014, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_FPUTS_FPUTS_01, LLRQ_LIBC_FPUTS_FPUTS_02}
 * - @hlrid{HLRQ_LIBC_FPUTS_FPUTS_02}: If @p stream is not open for writing, or
 *   its file or the console does not take all bytes that are to be written,
 *   @p fputs() shall write no more bytes and return @p{EOF}: the error
 *   indicator of @p stream is set, and @p errno has the error number, @p{EBADF}
 *   in the first case.
 *   @traced_from{SRQ_LIBC_STDIO_014, SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_024,
 *     SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FPUTS_FPUTS_01, LLRQ_LIBC_FPUTS_FPUTS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FPUTS_FPUTS_01}: @p fputs() shall call @p msection_enter()
 *   once with the lock of @p stream, @p{__libc_stream_text()} once with
 *   @p stream and @p s, and @p{__libc_stream_end()} once with @p stream.
 *   @traced_from{HLRQ_LIBC_FPUTS_FPUTS_01, HLRQ_LIBC_FPUTS_FPUTS_02}
 * - @llrid{LLRQ_LIBC_FPUTS_FPUTS_02}: If @p{__libc_stream_text()} returns
 *   @p true and @p{__libc_stream_end()} 0, @p fputs() shall return 0.
 *   @traced_from{HLRQ_LIBC_FPUTS_FPUTS_01}
 * - @llrid{LLRQ_LIBC_FPUTS_FPUTS_03}: If @p{__libc_stream_text()} returns
 *   @p false or @p{__libc_stream_end()} more than 0, @p fputs() shall return
 *   @p{EOF}.
 *   @traced_from{HLRQ_LIBC_FPUTS_FPUTS_02}
 *
 * @design
 * 1. Set @p result to @p{EOF}. @llrref{LLRQ_LIBC_FPUTS_FPUTS_03}
 * 2. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FPUTS_FPUTS_01}
 * 3. Call @p{__libc_stream_text()} with the arguments @p stream and @p s, and
 *    store the result in @p written. @llrref{LLRQ_LIBC_FPUTS_FPUTS_01}
 * 4. Call @p{__libc_stream_end()} with the argument @p stream, and store the
 *    result in @p lost. @llrref{LLRQ_LIBC_FPUTS_FPUTS_01}
 * 5. If @p written is @p true and @p lost is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_FPUTS_FPUTS_02}
 *    1. Set @p result to @p 0.
 * 6. Return @p result. @llrref{LLRQ_LIBC_FPUTS_FPUTS_02},
 *    @llrref{LLRQ_LIBC_FPUTS_FPUTS_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_stream_text()`
 * - `__libc_stream_end()`
 */
int fputs(const char *s, FILE *stream)
{
    int result = EOF;
    bool written;
    size_t lost;

    msection_enter(&stream->lock);
    written = __libc_stream_text(stream, s);
    lost = __libc_stream_end(stream);
    if (written && (lost == 0U)) {
        result = 0;
    }
    return result;
}
