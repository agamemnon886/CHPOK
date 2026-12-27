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
 * fflush() of libc: the bytes buffered in a stream written to the
 * console.
 */

/**
 * @file
 * fflush() of libc.
 */

#include <stdio.h>
#include <stdbool.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements fflush() of libc.
 */

/**
 * @funcname flush_stream
 *
 * @description
 * Writes the bytes that the buffer of a stream holds, if it is an output
 * stream, holding its lock.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return @p true if the bytes are written or the stream is not an output
 * stream, @p false if the console refused them.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}: If @p stream is an output stream,
 *   @p flush_stream() shall flush its buffer as @p{__libc_stream_flush()} does,
 *   holding its lock, and return the result.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}
 * - @hlrid{HLRQ_LIBC_FFLUSH_FLUSH_STREAM_02}: If @p stream is not an output
 *   stream (@p{stdin}), @p flush_stream() shall return @p true, leaving it as
 *   it is.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_024}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}: If @p{stream->writable} is
 *   @p true, @p flush_stream() shall call @p msection_enter() once with the
 *   lock of @p stream, @p{__libc_stream_flush()} once with @p stream and
 *   @p{__libc_stream_end()} once with @p stream, ignoring its result, and
 *   return the result of @p{__libc_stream_flush()}.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}
 * - @llrid{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_02}: If @p{stream->writable} is
 *   @p false, @p flush_stream() shall return @p true without calling any
 *   function.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FLUSH_STREAM_02}
 *
 * @design
 * 1. Set @p ok to @p true. @llrref{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_02}
 * 2. If @p{stream->writable} is @p true:
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}
 *    1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    2. Call @p{__libc_stream_flush()} with the argument @p stream, and store
 *       the result in @p ok.
 *    3. Call @p{__libc_stream_end()} with the argument @p stream, and discard
 *       the result.
 * 3. Return @p ok. @llrref{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01},
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_02}
 *
 * @calls
 * - msection_enter()
 * - `__libc_stream_flush()`
 * - `__libc_stream_end()`
 */
static bool flush_stream(FILE *stream)
{
    bool ok = true;

    if (stream->writable) {
        msection_enter(&stream->lock);
        ok = __libc_stream_flush(stream);
        (void) __libc_stream_end(stream);
    }
    return ok;
}

/**
 * @funcname fflush
 *
 * @description
 * Writes the bytes that the buffer of an output stream holds, or those of every
 * output stream (C standard, POSIX.1-2024).
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream, or NULL for every output stream.}
 * @endtable
 *
 * @return 0, or @p{EOF} if the console refused bytes.
 *
 * @globals
 * @table
 * @row{__libc_stdout, FILE, The stream @p{stdout}}
 * @row{__libc_stderr, FILE, The stream @p{stderr}}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The result}
 * @row{ok, bool, Whether the flushes succeeded}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FFLUSH_FFLUSH_01}: If @p stream is @p NULL, @p fflush()
 *   shall flush @p{stdout} and @p{stderr} as @p flush_stream() does, and return
 *   0 if both flushes succeed.
 *   @traced_from{SRQ_LIBC_STDIO_016}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FFLUSH_01, LLRQ_LIBC_FFLUSH_FFLUSH_03,
 *     LLRQ_LIBC_FFLUSH_FFLUSH_04}
 * - @hlrid{HLRQ_LIBC_FFLUSH_FFLUSH_02}: If @p stream is not @p NULL,
 *   @p fflush() shall flush @p stream as @p flush_stream() does, and return 0
 *   if the flush succeeds.
 *   @traced_from{SRQ_LIBC_STDIO_016}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FFLUSH_02, LLRQ_LIBC_FFLUSH_FFLUSH_04}
 * - @hlrid{HLRQ_LIBC_FFLUSH_FFLUSH_03}: If a flush fails, @p fflush() shall
 *   return @p{EOF}, the error indicator of the stream and @p errno being set to
 *   @p{EIO}.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FFLUSH_01, LLRQ_LIBC_FFLUSH_FFLUSH_02,
 *     LLRQ_LIBC_FFLUSH_FFLUSH_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FFLUSH_FFLUSH_01}: If @p stream is @p NULL, @p fflush()
 *   shall call @p flush_stream() once with @p{stdout} and once with @p{stderr}.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FFLUSH_01, HLRQ_LIBC_FFLUSH_FFLUSH_03}
 * - @llrid{LLRQ_LIBC_FFLUSH_FFLUSH_02}: If @p stream is not @p NULL,
 *   @p fflush() shall call @p flush_stream() once with @p stream.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FFLUSH_02, HLRQ_LIBC_FFLUSH_FFLUSH_03}
 * - @llrid{LLRQ_LIBC_FFLUSH_FFLUSH_03}: If a call of @p flush_stream() returns
 *   @p false, @p fflush() shall return @p{EOF}.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FFLUSH_01, HLRQ_LIBC_FFLUSH_FFLUSH_03}
 * - @llrid{LLRQ_LIBC_FFLUSH_FFLUSH_04}: If every call of @p flush_stream()
 *   returns @p true, @p fflush() shall return 0.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FFLUSH_01, HLRQ_LIBC_FFLUSH_FFLUSH_02}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_04}
 * 2. If @p stream is equal to @p NULL: @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_01}
 *    1. Call @p flush_stream() with the argument @p{stdout}, and store the
 *       result in @p ok.
 *    2. Call @p flush_stream() with the argument @p{stderr}; if the result is
 *       @p false:
 *       1. Set @p ok to @p false.
 * 3. Otherwise: @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_02}
 *    1. Call @p flush_stream() with the argument @p stream, and store the
 *       result in @p ok.
 * 4. If @p ok is @p false: @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_03}
 *    1. Set @p result to @p{EOF}.
 * 5. Return @p result. @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_03},
 *    @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_04}
 *
 * @calls
 * - flush_stream()
 */
int fflush(FILE *stream)
{
    int result = 0;
    bool ok;

    if (stream == NULL) {
        ok = flush_stream(stdout);
        if (!flush_stream(stderr)) {
            ok = false;
        }
    } else {
        ok = flush_stream(stream);
    }
    if (!ok) {
        result = EOF;
    }
    return result;
}
