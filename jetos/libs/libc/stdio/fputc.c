/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 */

/*
 * fputc() and putc() of libc: a byte written to a stream.
 */

/**
 * @file
 * fputc() and putc() of libc.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements fputc() and putc() of
 * libc.
 */

/**
 * @funcname fputc
 *
 * @description
 * Writes a byte, its argument converted to unsigned char, to a stream (C
 * standard, POSIX.1-2024), as one call that holds the lock of the stream.
 *
 * @params
 * @table
 * @row{c, int, [in] The byte.}
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return The byte written, as unsigned char converted to int, or @p{EOF} if
 * there is an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The result}
 * @row{written, bool, Whether the byte is written}
 * @row{flushed, bool, Whether the end of the call succeeded}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FPUTC_FPUTC_01}: If @p stream accepts the byte, @p fputc()
 *   shall write @p c converted to @p{unsigned char} to @p stream, holding the
 *   lock of @p stream for the whole call, and return it, converted to @p{int}.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_FPUTC_FPUTC_01, LLRQ_LIBC_FPUTC_FPUTC_02}
 * - @hlrid{HLRQ_LIBC_FPUTC_FPUTC_02}: If @p stream refuses the byte, @p fputc()
 *   shall set the error indicator of @p stream and @p errno to @p{EBADF} for a
 *   stream that is not an output stream (@p{stdin}), @p{EIO} if the console
 *   refuses the bytes, and return @p{EOF}.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FPUTC_FPUTC_01, LLRQ_LIBC_FPUTC_FPUTC_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FPUTC_FPUTC_01}: @p fputc() shall call @p msection_enter()
 *   once with the lock of @p stream, @p{__libc_stream_put()} once with
 *   @p stream and @p c converted to @p{uint8_t} and then to @p{char}, and
 *   @p{__libc_stream_end()} once with @p stream.
 *   @traced_from{HLRQ_LIBC_FPUTC_FPUTC_01, HLRQ_LIBC_FPUTC_FPUTC_02}
 * - @llrid{LLRQ_LIBC_FPUTC_FPUTC_02}: If @p{__libc_stream_put()} and
 *   @p{__libc_stream_end()} both return @p true, @p fputc() shall return @p c
 *   converted to @p{uint8_t} and then to @p{int}.
 *   @traced_from{HLRQ_LIBC_FPUTC_FPUTC_01}
 * - @llrid{LLRQ_LIBC_FPUTC_FPUTC_03}: If @p{__libc_stream_put()} or
 *   @p{__libc_stream_end()} returns @p false, @p fputc() shall return @p{EOF}.
 *   @traced_from{HLRQ_LIBC_FPUTC_FPUTC_02}
 *
 * @design
 * 1. Set @p result to @p{EOF}. @llrref{LLRQ_LIBC_FPUTC_FPUTC_03}
 * 2. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FPUTC_FPUTC_01}
 * 3. Call @p{__libc_stream_put()} with the arguments @p stream and
 *    @p{(char)(uint8_t)c}, and store the result in @p written.
 *    @llrref{LLRQ_LIBC_FPUTC_FPUTC_01}
 * 4. Call @p{__libc_stream_end()} with the argument @p stream, and store the
 *    result in @p flushed. @llrref{LLRQ_LIBC_FPUTC_FPUTC_01}
 * 5. If @p written is @p true and @p flushed is @p true:
 *    @llrref{LLRQ_LIBC_FPUTC_FPUTC_02}
 *    1. Set @p result to @p{(int)(uint8_t)c}.
 * 6. Return @p result. @llrref{LLRQ_LIBC_FPUTC_FPUTC_02},
 *    @llrref{LLRQ_LIBC_FPUTC_FPUTC_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_stream_put()`
 * - `__libc_stream_end()`
 */
int fputc(int c, FILE *stream)
{
    int result = EOF;
    bool written;
    bool flushed;

    msection_enter(&stream->lock);
    written = __libc_stream_put(stream, (char) (uint8_t) c);
    flushed = __libc_stream_end(stream);
    if (written && flushed) {
        result = (int) (uint8_t) c;
    }
    return result;
}

/**
 * @funcname putc
 *
 * @description
 * Writes a byte to a stream, as fputc() does (C standard, POSIX.1-2024); it is
 * a function, not a macro.
 *
 * @params
 * @table
 * @row{c, int, [in] The byte.}
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return The byte written, or @p{EOF} if there is an error.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FPUTC_PUTC_01}: @p putc() shall write @p c to @p stream
 *   and return what @p fputc() returns for them.
 *   @traced_from{SRQ_LIBC_STDIO_011, SRQ_LIBC_STDIO_026, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FPUTC_PUTC_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FPUTC_PUTC_01}: @p putc() shall call @p fputc() once with
 *   @p c and @p stream, and return its result.
 *   @traced_from{HLRQ_LIBC_FPUTC_PUTC_01}
 *
 * @design
 * 1. Call @p fputc() with the arguments @p c and @p stream, and return the
 *    result. @llrref{LLRQ_LIBC_FPUTC_PUTC_01}
 *
 * @calls
 * - fputc()
 */
int putc(int c, FILE *stream)
{
    return fputc(c, stream);
}
