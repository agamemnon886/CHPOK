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
 * setvbuf() and setbuf() of libc: the buffering of a stream.
 */

/**
 * @file
 * setvbuf() and setbuf() of libc.
 */

#include <stdio.h>
#include <errno.h>
#include <stdbool.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements setvbuf() and
 * setbuf() of libc.
 */

/**
 * @funcname setvbuf
 *
 * @description
 * Sets the buffering of a stream (C standard, POSIX.1-2024): unbuffered, line
 * buffered or fully buffered, with an array of the application or, if it gives
 * none, with the buffer of BUFSIZ bytes of the stream; the bytes that the
 * stream holds are written first.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @row{buf, char *, [in] The array, or NULL for the buffer of the stream; the
 *   stream writes into it.}
 * @row{type, int, [in] The mode: @p{_IONBF}, @p{_IOLBF} or @p{_IOFBF}.}
 * @row{size, size_t, [in] The size of the array.}
 * @endtable
 *
 * @return 0, or -1 if @p type is invalid or the bytes held could not be
 * written.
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
 * - @hlrid{HLRQ_LIBC_SETVBUF_SETVBUF_01}: If @p type is not @p{_IOFBF},
 *   @p{_IOLBF} or @p{_IONBF}, @p setvbuf() shall set @p errno to @p{EINVAL} and
 *   return -1, leaving @p stream as it is.
 *   @traced_from{SRQ_LIBC_STDIO_018, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SETVBUF_SETVBUF_01}
 * - @hlrid{HLRQ_LIBC_SETVBUF_SETVBUF_02}: If @p type is valid and the bytes
 *   that @p stream holds are written, @p setvbuf() shall set the mode of
 *   @p stream to @p type, its buffer to the @p size bytes at @p buf if @p type
 *   is not @p{_IONBF}, @p buf is not @p NULL and @p size is not 0, and to its
 *   own buffer of @p{BUFSIZ} bytes if not, and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_018}
 *   @traces_to{LLRQ_LIBC_SETVBUF_SETVBUF_02, LLRQ_LIBC_SETVBUF_SETVBUF_04,
 *     LLRQ_LIBC_SETVBUF_SETVBUF_05, LLRQ_LIBC_SETVBUF_SETVBUF_06,
 *     LLRQ_LIBC_SETVBUF_SETVBUF_07}
 * - @hlrid{HLRQ_LIBC_SETVBUF_SETVBUF_03}: If @p type is valid and the console
 *   refuses the bytes that @p stream holds, @p setvbuf() shall return -1, the
 *   error indicator of @p stream and @p errno being set to @p{EIO}, leaving its
 *   buffering as it is.
 *   @traced_from{SRQ_LIBC_STDIO_018, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SETVBUF_SETVBUF_02, LLRQ_LIBC_SETVBUF_SETVBUF_03,
 *     LLRQ_LIBC_SETVBUF_SETVBUF_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SETVBUF_SETVBUF_01}: If @p type is not @p{_IOFBF},
 *   @p{_IOLBF} or @p{_IONBF}, @p setvbuf() shall set @p errno to @p{EINVAL} and
 *   return -1.
 *   @traced_from{HLRQ_LIBC_SETVBUF_SETVBUF_01}
 * - @llrid{LLRQ_LIBC_SETVBUF_SETVBUF_02}: If @p type is valid, @p setvbuf()
 *   shall call @p msection_enter() once with the lock of @p stream and
 *   @p{__libc_stream_flush()} once with @p stream.
 *   @traced_from{HLRQ_LIBC_SETVBUF_SETVBUF_02, HLRQ_LIBC_SETVBUF_SETVBUF_03}
 * - @llrid{LLRQ_LIBC_SETVBUF_SETVBUF_03}: If @p type is valid and
 *   @p{__libc_stream_flush()} returns @p false, @p setvbuf() shall return -1.
 *   @traced_from{HLRQ_LIBC_SETVBUF_SETVBUF_03}
 * - @llrid{LLRQ_LIBC_SETVBUF_SETVBUF_04}: If @p type is valid and
 *   @p{__libc_stream_flush()} returns @p true, @p setvbuf() shall set
 *   @p{stream->mode} to @p type.
 *   @traced_from{HLRQ_LIBC_SETVBUF_SETVBUF_02}
 * - @llrid{LLRQ_LIBC_SETVBUF_SETVBUF_05}: If @p type is valid,
 *   @p{__libc_stream_flush()} returns @p true, @p type is not @p{_IONBF},
 *   @p buf is not @p NULL and @p size is not 0, @p setvbuf() shall set
 *   @p{stream->buffer} to @p buf and @p{stream->size} to @p size.
 *   @traced_from{HLRQ_LIBC_SETVBUF_SETVBUF_02}
 * - @llrid{LLRQ_LIBC_SETVBUF_SETVBUF_06}: If @p type is valid,
 *   @p{__libc_stream_flush()} returns @p true, and @p type is @p{_IONBF},
 *   @p buf is @p NULL or @p size is 0, @p setvbuf() shall set
 *   @p{stream->buffer} to @p{stream->own} and @p{stream->size} to @p{BUFSIZ}.
 *   @traced_from{HLRQ_LIBC_SETVBUF_SETVBUF_02}
 * - @llrid{LLRQ_LIBC_SETVBUF_SETVBUF_07}: If @p type is valid, @p setvbuf()
 *   shall then call @p{__libc_stream_end()} once with @p stream, ignoring its
 *   result, and return -1 if @p{__libc_stream_flush()} returned @p false and 0
 *   if not.
 *   @traced_from{HLRQ_LIBC_SETVBUF_SETVBUF_02, HLRQ_LIBC_SETVBUF_SETVBUF_03}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_07}
 * 2. If @p type is not equal to @p{_IOFBF} and @p type is not equal to
 *    @p{_IOLBF} and @p type is not equal to @p{_IONBF}:
 *    @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_01}
 *    1. Set @p errno to @p{EINVAL}.
 *    2. Set @p result to @p{-1}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_02},
 *    @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_03},
 *    @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_04},
 *    @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_05},
 *    @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_06},
 *    @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_07}
 *    1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *       @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_02}
 *    2. Call @p{__libc_stream_flush()} with the argument @p stream; if the
 *       result is @p false: @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_02},
 *       @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_03}
 *       1. Set @p result to @p{-1}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_04},
 *       @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_05},
 *       @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_06}
 *       1. Set @p{stream->mode} to @p type.
 *          @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_04}
 *       2. If @p type is not equal to @p{_IONBF} and @p buf is not equal to
 *          @p NULL and @p size is greater than @p{0U}:
 *          @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_05}
 *          1. Set @p{stream->buffer} to @p buf.
 *          2. Set @p{stream->size} to @p size.
 *       3. Otherwise: @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_06}
 *          1. Set @p{stream->buffer} to @p{stream->own}.
 *          2. Set @p{stream->size} to @p{BUFSIZ}.
 *    4. Call @p{__libc_stream_end()} with the argument @p stream, and discard
 *       the result. @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_07}
 * 4. Return @p result. @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_01},
 *    @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_03},
 *    @llrref{LLRQ_LIBC_SETVBUF_SETVBUF_07}
 *
 * @calls
 * - `__errno_location()`
 * - msection_enter()
 * - `__libc_stream_flush()`
 * - `__libc_stream_end()`
 */
int setvbuf(FILE *stream, char *buf, int type, size_t size)
{
    int result = 0;

    if ((type != _IOFBF) && (type != _IOLBF) && (type != _IONBF)) {
        errno = EINVAL;
        result = -1;
    } else {
        msection_enter(&stream->lock);
        if (!__libc_stream_flush(stream)) {
            result = -1;
        } else {
            stream->mode = type;
            if ((type != _IONBF) && (buf != NULL) && (size > 0U)) {
                stream->buffer = buf;
                stream->size = size;
            } else {
                stream->buffer = stream->own;
                stream->size = BUFSIZ;
            }
        }
        (void) __libc_stream_end(stream);
    }
    return result;
}

/**
 * @funcname setbuf
 *
 * @description
 * Makes a stream fully buffered with an array of BUFSIZ bytes, or unbuffered (C
 * standard, POSIX.1-2024), as setvbuf() does.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @row{buf, char *, [in] The array of BUFSIZ bytes, or NULL.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SETVBUF_SETBUF_01}: If @p buf is @p NULL, @p setbuf()
 *   shall make @p stream unbuffered, as @p setvbuf() does for @p{_IONBF}.
 *   @traced_from{SRQ_LIBC_STDIO_019}
 *   @traces_to{LLRQ_LIBC_SETVBUF_SETBUF_01}
 * - @hlrid{HLRQ_LIBC_SETVBUF_SETBUF_02}: If @p buf is not @p NULL, @p setbuf()
 *   shall make @p stream fully buffered with the @p{BUFSIZ} bytes at @p buf, as
 *   @p setvbuf() does for @p{_IOFBF}.
 *   @traced_from{SRQ_LIBC_STDIO_019}
 *   @traces_to{LLRQ_LIBC_SETVBUF_SETBUF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SETVBUF_SETBUF_01}: If @p buf is @p NULL, @p setbuf()
 *   shall call @p setvbuf() once with @p stream, @p NULL, @p{_IONBF} and 0,
 *   ignoring its result.
 *   @traced_from{HLRQ_LIBC_SETVBUF_SETBUF_01}
 * - @llrid{LLRQ_LIBC_SETVBUF_SETBUF_02}: If @p buf is not @p NULL, @p setbuf()
 *   shall call @p setvbuf() once with @p stream, @p buf, @p{_IOFBF} and
 *   @p{BUFSIZ}, ignoring its result.
 *   @traced_from{HLRQ_LIBC_SETVBUF_SETBUF_02}
 *
 * @design
 * 1. If @p buf is equal to @p NULL: @llrref{LLRQ_LIBC_SETVBUF_SETBUF_01}
 *    1. Call @p setvbuf() with the arguments @p stream, @p NULL, @p{_IONBF} and
 *       @p{0U}, and discard the result.
 * 2. Otherwise: @llrref{LLRQ_LIBC_SETVBUF_SETBUF_02}
 *    1. Call @p setvbuf() with the arguments @p stream, @p buf, @p{_IOFBF} and
 *       @p{BUFSIZ}, and discard the result.
 *
 * @calls
 * - setvbuf()
 */
void setbuf(FILE *stream, char *buf)
{
    if (buf == NULL) {
        (void) setvbuf(stream, NULL, _IONBF, 0U);
    } else {
        (void) setvbuf(stream, buf, _IOFBF, BUFSIZ);
    }
}
