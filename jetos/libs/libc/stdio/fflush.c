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
 * Modified by Kirill Brazhnikov, 2027-01-02: the streams of fopen(), and
 * streams that have read ahead.
 */

/*
 * fflush() of libc: a stream and its file are brought to the same place.
 */

/**
 * @file
 * fflush() of libc.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements fflush() of libc.
 */

/**
 * @funcname flush_stream
 *
 * @description
 * Brings a stream and its file to the same place, as one call that other
 * threads cannot interrupt.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return Whether that has succeeded.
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
 * - @hlrid{HLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}: If the bytes in the buffer of
 *   @p stream can be written, or what it has read ahead be given back, or there
 *   is nothing, @p flush_stream() shall do this and return true.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}
 * - @hlrid{HLRQ_LIBC_FFLUSH_FLUSH_STREAM_03}: If this fails, @p flush_stream()
 *   shall return false: the error indicator of @p stream is set, and the error
 *   number is in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}: @p flush_stream() shall call
 *   @p{__libc_stream_sync()} once with @p stream in its critical section
 *   @p{lock}, and return its result.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FLUSH_STREAM_01,
 *     HLRQ_LIBC_FFLUSH_FLUSH_STREAM_03}
 *
 * @design
 * 1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}
 * 2. Call @p{__libc_stream_sync()} with the argument @p{stream}, and store the
 *    result in @p ok. @llrref{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}
 * 3. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}
 * 4. Return @p ok. @llrref{LLRQ_LIBC_FFLUSH_FLUSH_STREAM_01}
 *
 * @calls
 * - msection_enter()
 * - `__libc_stream_sync()`
 * - msection_leave()
 */
static bool flush_stream(FILE *stream)
{
    bool ok;

    msection_enter(&stream->lock);
    ok = __libc_stream_sync(stream);
    msection_leave(&stream->lock);

    return ok;
}

/**
 * @funcname flush_all
 *
 * @description
 * Does what fflush() does with every stream: the standard streams, and those of
 * fopen() if it has been called. A closed stream has nothing in its buffer.
 *
 * @return Whether that has succeeded for each of them.
 *
 * @globals
 * @table
 * @row{__libc_stdin, FILE, The stream stdin}
 * @row{__libc_stdout, FILE, The stream stdout}
 * @row{__libc_stderr, FILE, The stream stderr}
 * @row{__libc_streams_section, msection_t, The critical section of the streams
 *   of fopen()}
 * @row{__libc_streams, FILE *, The streams of fopen(), or NULL before its first
 *   call}
 * @endtable
 *
 * @locals
 * @table
 * @row{standard, FILE *const[3], The standard streams}
 * @row{opened, FILE *, The streams of fopen(), or NULL}
 * @row{ok, bool, The result}
 * @row{i, int, The number of a stream}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FFLUSH_FLUSH_ALL_01}: If @p flush_stream() succeeds for
 *   @p{stdin}, @p{stdout}, @p{stderr} and every stream that @p fopen() has
 *   opened, @p flush_all() shall have called it for all of them and return
 *   true.
 *   @traced_from{SRQ_LIBC_STDIO_016}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FLUSH_ALL_01, LLRQ_LIBC_FFLUSH_FLUSH_ALL_02,
 *     LLRQ_LIBC_FFLUSH_FLUSH_ALL_03}
 * - @hlrid{HLRQ_LIBC_FFLUSH_FLUSH_ALL_02}: If it fails for one of them,
 *   @p flush_all() shall call it for the others all the same, and return false.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FLUSH_ALL_01, LLRQ_LIBC_FFLUSH_FLUSH_ALL_02,
 *     LLRQ_LIBC_FFLUSH_FLUSH_ALL_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FFLUSH_FLUSH_ALL_01}: @p flush_all() shall call
 *   @p flush_stream() once each with @p{stdin}, @p{stdout} and @p{stderr}.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FLUSH_ALL_01, HLRQ_LIBC_FFLUSH_FLUSH_ALL_02}
 * - @llrid{LLRQ_LIBC_FFLUSH_FLUSH_ALL_02}: If and only if @p{__libc_streams},
 *   read in the critical section @p{__libc_streams_section}, is not NULL,
 *   @p flush_all() shall call @p flush_stream() once with each of its
 *   @p{STREAMS_OPENED} elements.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FLUSH_ALL_01, HLRQ_LIBC_FFLUSH_FLUSH_ALL_02}
 * - @llrid{LLRQ_LIBC_FFLUSH_FLUSH_ALL_03}: If all calls return true,
 *   @p flush_all() shall return true.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FLUSH_ALL_01}
 * - @llrid{LLRQ_LIBC_FFLUSH_FLUSH_ALL_04}: If a call returns false,
 *   @p flush_all() shall make the other ones, too, and return false.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FLUSH_ALL_02}
 *
 * @design
 * 1. Set the elements of @p standard to @p{stdin}, @p{stdout} and @p{stderr}.
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_01}
 * 2. Set @p ok to @p{true}. @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_03}
 * 3. Set @p i to @p 0; then while @p i is less than @p{STREAMS_STANDARD},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_01},
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_04}
 *    1. If @p{flush_stream(standard[i])} is false:
 *       1. Set @p ok to @p{false}.
 * 4. Call @p msection_enter() with the argument @p{&__libc_streams_section}.
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_02}
 * 5. Set @p opened to @p{__libc_streams}.
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_02}
 * 6. Call @p msection_leave() with the argument @p{&__libc_streams_section}.
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_02}
 * 7. If @p opened is not NULL: @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_02},
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_04}
 *    1. Set @p i to @p 0; then while @p i is less than @p{STREAMS_OPENED},
 *       repeat (after each pass: increment @p i):
 *       1. If @p{flush_stream(&opened[i])} is false:
 *          1. Set @p ok to @p{false}.
 * 8. Return @p ok. @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_03},
 *    @llrref{LLRQ_LIBC_FFLUSH_FLUSH_ALL_04}
 *
 * @calls
 * - flush_stream()
 * - msection_enter()
 * - msection_leave()
 */
static bool flush_all(void)
{
    FILE *const standard[STREAMS_STANDARD] = { stdin, stdout, stderr };
    FILE *opened;
    bool ok = true;

    for (int i = 0; i < STREAMS_STANDARD; i++) {
        if (!flush_stream(standard[i])) {
            ok = false;
        }
    }
    msection_enter(&__libc_streams_section);
    opened = __libc_streams;
    msection_leave(&__libc_streams_section);
    if (opened != NULL) {
        for (int i = 0; i < STREAMS_OPENED; i++) {
            if (!flush_stream(&opened[i])) {
                ok = false;
            }
        }
    }

    return ok;
}

/**
 * @funcname fflush
 *
 * @description
 * Brings a stream and its file to the same place, or does this with every
 * stream (C standard, POSIX): writes what the stream has in its buffer, or sets
 * the offset of the descriptor back behind the last byte that somebody has
 * read.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream, or NULL for every one.}
 * @endtable
 *
 * @return 0, or EOF with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @row{ok, bool, Whether nothing has failed}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FFLUSH_FFLUSH_01}: If @p stream is @p{NULL}, and this
 *   succeeds for all streams, @p fflush() shall write the bytes in the buffers
 *   of all streams, give back what they have read ahead, and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_016}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FFLUSH_01, LLRQ_LIBC_FFLUSH_FFLUSH_04}
 * - @hlrid{HLRQ_LIBC_FFLUSH_FFLUSH_02}: If @p stream is not @p{NULL}, and this
 *   succeeds, @p fflush() shall write the bytes in the buffer of @p{stream}, or
 *   give back what it has read ahead, and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_016}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FFLUSH_02, LLRQ_LIBC_FFLUSH_FFLUSH_04}
 * - @hlrid{HLRQ_LIBC_FFLUSH_FFLUSH_03}: If this fails for a stream, @p fflush()
 *   shall return @p{EOF}: the error indicator of this stream is set, and the
 *   error number is in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FFLUSH_FFLUSH_01, LLRQ_LIBC_FFLUSH_FFLUSH_02,
 *     LLRQ_LIBC_FFLUSH_FFLUSH_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FFLUSH_FFLUSH_01}: If @p stream is @p{NULL}, @p fflush()
 *   shall call @p flush_all() once.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FFLUSH_01, HLRQ_LIBC_FFLUSH_FFLUSH_03}
 * - @llrid{LLRQ_LIBC_FFLUSH_FFLUSH_02}: If @p stream is not @p{NULL},
 *   @p fflush() shall call @p flush_stream() once with @p stream.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FFLUSH_02, HLRQ_LIBC_FFLUSH_FFLUSH_03}
 * - @llrid{LLRQ_LIBC_FFLUSH_FFLUSH_03}: If this call returns false, @p fflush()
 *   shall return @p{EOF}.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FFLUSH_03}
 * - @llrid{LLRQ_LIBC_FFLUSH_FFLUSH_04}: If this call returns true, @p fflush()
 *   shall return 0.
 *   @traced_from{HLRQ_LIBC_FFLUSH_FFLUSH_01, HLRQ_LIBC_FFLUSH_FFLUSH_02}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_04}
 * 2. If @p stream is NULL: @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_01}
 *    1. Set @p ok to @p{flush_all()}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_02}
 *    1. Set @p ok to @p{flush_stream(stream)}.
 * 4. If @p ok is false: @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_03}
 *    1. Set @p result to @p{EOF}.
 * 5. Return @p result. @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_03},
 *    @llrref{LLRQ_LIBC_FFLUSH_FFLUSH_04}
 *
 * @calls
 * - flush_all()
 * - flush_stream()
 */
int fflush(FILE *stream)
{
    int result = 0;
    bool ok;

    if (stream == NULL) {
        ok = flush_all();
    } else {
        ok = flush_stream(stream);
    }
    if (!ok) {
        result = EOF;
    }
    return result;
}
