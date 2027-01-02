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

// fclose() of libc.

/**
 * @file
 * fclose().
 */

#include <stdbool.h>
#include <stdio.h>
#include <msection.h>
#include "stream.h"

/**
 * @funcname fclose
 *
 * @description
 * Closes a stream and its file (C standard, POSIX). The stream is closed in any
 * case, and the application must not use it any more.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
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
 * @row{ok, bool, Whether nothing is lost}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FCLOSE_FCLOSE_01}: If all bytes in the buffer of @p stream
 *   can be written, and its descriptor is open, @p fclose() shall write them,
 *   close the descriptor and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_026, SRQ_LIBC_STDIO_034}
 *   @traces_to{LLRQ_LIBC_FCLOSE_FCLOSE_01, LLRQ_LIBC_FCLOSE_FCLOSE_02}
 * - @hlrid{HLRQ_LIBC_FCLOSE_FCLOSE_02}: If a part of the bytes cannot be
 *   written, or the descriptor is not open, @p fclose() shall return @p{EOF}
 *   with the error number in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_034, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FCLOSE_FCLOSE_01, LLRQ_LIBC_FCLOSE_FCLOSE_03}
 * - @hlrid{HLRQ_LIBC_FCLOSE_FCLOSE_03}: In both cases, @p fclose() shall let
 *   @p fopen() use @p stream again.
 *   @traced_from{SRQ_LIBC_STDIO_034, SRQ_LIBC_STDIO_043}
 *   @traces_to{LLRQ_LIBC_FCLOSE_FCLOSE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FCLOSE_FCLOSE_01}: @p fclose() shall call
 *   @p{__libc_stream_close()} once with @p stream in its critical section
 *   @p{lock}, and then @p{__libc_stream_give_back()} once with @p stream.
 *   @traced_from{HLRQ_LIBC_FCLOSE_FCLOSE_01, HLRQ_LIBC_FCLOSE_FCLOSE_02,
 *     HLRQ_LIBC_FCLOSE_FCLOSE_03}
 * - @llrid{LLRQ_LIBC_FCLOSE_FCLOSE_02}: If @p{__libc_stream_close()} returns
 *   true, @p fclose() shall return 0.
 *   @traced_from{HLRQ_LIBC_FCLOSE_FCLOSE_01}
 * - @llrid{LLRQ_LIBC_FCLOSE_FCLOSE_03}: If @p{__libc_stream_close()} returns
 *   false, @p fclose() shall return @p{EOF}.
 *   @traced_from{HLRQ_LIBC_FCLOSE_FCLOSE_02}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_FCLOSE_FCLOSE_02}
 * 2. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FCLOSE_FCLOSE_01}
 * 3. Call @p{__libc_stream_close()} with the argument @p{stream}, and store the
 *    result in @p ok. @llrref{LLRQ_LIBC_FCLOSE_FCLOSE_01}
 * 4. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FCLOSE_FCLOSE_01}
 * 5. Call @p{__libc_stream_give_back()} with the argument @p{stream}.
 *    @llrref{LLRQ_LIBC_FCLOSE_FCLOSE_01}
 * 6. If @p ok is false: @llrref{LLRQ_LIBC_FCLOSE_FCLOSE_03}
 *    1. Set @p result to @p{EOF}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_FCLOSE_FCLOSE_02},
 *    @llrref{LLRQ_LIBC_FCLOSE_FCLOSE_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_stream_close()`
 * - msection_leave()
 * - `__libc_stream_give_back()`
 */
int fclose(FILE *stream)
{
    int result = 0;
    bool ok;

    msection_enter(&stream->lock);
    ok = __libc_stream_close(stream);
    msection_leave(&stream->lock);
    __libc_stream_give_back(stream);
    if (!ok) {
        result = EOF;
    }

    return result;
}
