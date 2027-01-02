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
 * Modified by Kirill Brazhnikov, 2027-01-02: feof() and clearerr() use the
 * end-of-file indicator, which the input functions set.
 */

/*
 * ferror(), feof() and clearerr() of libc: the indicators of a
 * stream.
 */

/**
 * @file
 * ferror(), feof() and clearerr() of libc.
 */

#include <stdio.h>
#include <stdbool.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements ferror(), feof() and
 * clearerr() of libc.
 */

/**
 * @funcname ferror
 *
 * @description
 * Tests the error indicator of a stream (C standard, POSIX.1-2024).
 *
 * @params
 * @table
 * @row{stream, FILE *, [in] The stream; its lock is taken.}
 * @endtable
 *
 * @return 1 if the error indicator is set, 0 if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FERROR_FERROR_01}: If the error indicator of @p stream is
 *   set, @p ferror() shall return 1.
 *   @traced_from{SRQ_LIBC_STDIO_020}
 *   @traces_to{LLRQ_LIBC_FERROR_FERROR_01, LLRQ_LIBC_FERROR_FERROR_02}
 * - @hlrid{HLRQ_LIBC_FERROR_FERROR_02}: If the error indicator of @p stream is
 *   clear, @p ferror() shall return 0.
 *   @traced_from{SRQ_LIBC_STDIO_020}
 *   @traces_to{LLRQ_LIBC_FERROR_FERROR_01, LLRQ_LIBC_FERROR_FERROR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FERROR_FERROR_01}: @p ferror() shall call
 *   @p msection_enter() and @p msection_leave() once each with the lock of
 *   @p stream, reading @p{stream->error} between them.
 *   @traced_from{HLRQ_LIBC_FERROR_FERROR_01, HLRQ_LIBC_FERROR_FERROR_02}
 * - @llrid{LLRQ_LIBC_FERROR_FERROR_02}: If @p{stream->error} is @p true,
 *   @p ferror() shall return 1.
 *   @traced_from{HLRQ_LIBC_FERROR_FERROR_01}
 * - @llrid{LLRQ_LIBC_FERROR_FERROR_03}: If @p{stream->error} is @p false,
 *   @p ferror() shall return 0.
 *   @traced_from{HLRQ_LIBC_FERROR_FERROR_02}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_FERROR_FERROR_03}
 * 2. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FERROR_FERROR_01}
 * 3. If @p{stream->error} is @p true: @llrref{LLRQ_LIBC_FERROR_FERROR_02}
 *    1. Set @p result to @p 1.
 * 4. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FERROR_FERROR_01}
 * 5. Return @p result. @llrref{LLRQ_LIBC_FERROR_FERROR_02},
 *    @llrref{LLRQ_LIBC_FERROR_FERROR_03}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
int ferror(FILE *stream)
{
    int result = 0;

    msection_enter(&stream->lock);
    if (stream->error) {
        result = 1;
    }
    msection_leave(&stream->lock);
    return result;
}

/**
 * @funcname feof
 *
 * @description
 * Tests the end-of-file indicator of a stream (C standard, POSIX.1-2024). An
 * input function sets it when it finds the end of the file, not already when it
 * has read the last byte.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in] The stream; its lock is taken.}
 * @endtable
 *
 * @return 1 if the indicator is set, 0 if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FERROR_FEOF_01}: If the end-of-file indicator of @p stream
 *   is clear, @p feof() shall return 0.
 *   @traced_from{SRQ_LIBC_STDIO_021}
 *   @traces_to{LLRQ_LIBC_FERROR_FEOF_01, LLRQ_LIBC_FERROR_FEOF_03}
 * - @hlrid{HLRQ_LIBC_FERROR_FEOF_02}: If the end-of-file indicator of @p stream
 *   is set, @p feof() shall return 1.
 *   @traced_from{SRQ_LIBC_STDIO_021}
 *   @traces_to{LLRQ_LIBC_FERROR_FEOF_01, LLRQ_LIBC_FERROR_FEOF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FERROR_FEOF_01}: @p feof() shall call @p msection_enter()
 *   and @p msection_leave() once each with the lock of @p stream, reading
 *   @p{stream->at_end} between them.
 *   @traced_from{HLRQ_LIBC_FERROR_FEOF_01, HLRQ_LIBC_FERROR_FEOF_02}
 * - @llrid{LLRQ_LIBC_FERROR_FEOF_02}: If @p{stream->at_end} is @p true,
 *   @p feof() shall return 1.
 *   @traced_from{HLRQ_LIBC_FERROR_FEOF_02}
 * - @llrid{LLRQ_LIBC_FERROR_FEOF_03}: If @p{stream->at_end} is @p false,
 *   @p feof() shall return 0.
 *   @traced_from{HLRQ_LIBC_FERROR_FEOF_01}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_FERROR_FEOF_03}
 * 2. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FERROR_FEOF_01}
 * 3. If @p{stream->at_end} is @p true: @llrref{LLRQ_LIBC_FERROR_FEOF_02}
 *    1. Set @p result to @p 1.
 * 4. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FERROR_FEOF_01}
 * 5. Return @p result. @llrref{LLRQ_LIBC_FERROR_FEOF_02},
 *    @llrref{LLRQ_LIBC_FERROR_FEOF_03}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
int feof(FILE *stream)
{
    int result = 0;

    msection_enter(&stream->lock);
    if (stream->at_end) {
        result = 1;
    }
    msection_leave(&stream->lock);
    return result;
}

/**
 * @funcname clearerr
 *
 * @description
 * Clears the error and end-of-file indicators of a stream (C standard,
 * POSIX.1-2024).
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FERROR_CLEARERR_01}: @p clearerr() shall clear the error
 *   indicator and the end-of-file indicator of @p{stream}, holding its lock.
 *   @traced_from{SRQ_LIBC_STDIO_022}
 *   @traces_to{LLRQ_LIBC_FERROR_CLEARERR_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FERROR_CLEARERR_01}: @p clearerr() shall call
 *   @p msection_enter() once with the lock of @p stream, set @p{stream->error}
 *   and @p{stream->at_end} to @p false, and call @p msection_leave() once with
 *   the lock.
 *   @traced_from{HLRQ_LIBC_FERROR_CLEARERR_01}
 *
 * @design
 * 1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FERROR_CLEARERR_01}
 * 2. Set @p{stream->error} to @p false. @llrref{LLRQ_LIBC_FERROR_CLEARERR_01}
 * 3. Set @p{stream->at_end} to @p false. @llrref{LLRQ_LIBC_FERROR_CLEARERR_01}
 * 4. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FERROR_CLEARERR_01}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
void clearerr(FILE *stream)
{
    msection_enter(&stream->lock);
    stream->error = false;
    stream->at_end = false;
    msection_leave(&stream->lock);
}
