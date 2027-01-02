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

// freopen() of libc.

/**
 * @file
 * freopen().
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <msection.h>
#include "stream.h"

/**
 * @funcname replace_file
 *
 * @description
 * Closes the file of a stream and opens another one for it.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @row{pathname, const char *, [in] The path of the file.}
 * @row{mode, const char *, [in] The mode.}
 * @endtable
 *
 * @return stream, or NULL with the error number in errno: then the stream is
 *         closed.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{flags, const int, The flags of open(), or -1 for a wrong mode}
 * @row{result, FILE *, The stream to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FREOPEN_REPLACE_FILE_01}: If @p mode is a mode, and the
 *   file at @p pathname can be opened in it, @p replace_file() shall close the
 *   file of @p stream as @p{__libc_stream_close()} does, whether this succeeds
 *   or not, open the other file for @p{stream}, and return @p{stream}.
 *   @traced_from{SRQ_LIBC_STDIO_033, SRQ_LIBC_STDIO_041}
 *   @traces_to{LLRQ_LIBC_FREOPEN_REPLACE_FILE_01,
 *     LLRQ_LIBC_FREOPEN_REPLACE_FILE_02}
 * - @hlrid{HLRQ_LIBC_FREOPEN_REPLACE_FILE_02}: If @p mode is none,
 *   @p replace_file() shall close the file of @p{stream}, set @p errno to
 *   @p{EINVAL} and return NULL.
 *   @traced_from{SRQ_LIBC_STDIO_033, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FREOPEN_REPLACE_FILE_01,
 *     LLRQ_LIBC_FREOPEN_REPLACE_FILE_03}
 * - @hlrid{HLRQ_LIBC_FREOPEN_REPLACE_FILE_03}: If the other file cannot be
 *   opened, @p replace_file() shall close the file of @p stream and return NULL
 *   with the error number of @p open() in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_033, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FREOPEN_REPLACE_FILE_01,
 *     LLRQ_LIBC_FREOPEN_REPLACE_FILE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FREOPEN_REPLACE_FILE_01}: @p replace_file() shall call
 *   @p{__libc_stream_flags()} once with @p{mode}, and @p{__libc_stream_close()}
 *   once with @p{stream}, ignoring its result.
 *   @traced_from{HLRQ_LIBC_FREOPEN_REPLACE_FILE_01,
 *     HLRQ_LIBC_FREOPEN_REPLACE_FILE_02, HLRQ_LIBC_FREOPEN_REPLACE_FILE_03}
 * - @llrid{LLRQ_LIBC_FREOPEN_REPLACE_FILE_02}: If the flags are not negative,
 *   and @p{__libc_stream_open()} returns true for @p{stream}, @p pathname and
 *   the flags, @p replace_file() shall return @p stream.
 *   @traced_from{HLRQ_LIBC_FREOPEN_REPLACE_FILE_01}
 * - @llrid{LLRQ_LIBC_FREOPEN_REPLACE_FILE_03}: If the flags are negative,
 *   @p replace_file() shall set @p errno to @p{EINVAL} and return NULL without
 *   calling @p{__libc_stream_open()}.
 *   @traced_from{HLRQ_LIBC_FREOPEN_REPLACE_FILE_02}
 * - @llrid{LLRQ_LIBC_FREOPEN_REPLACE_FILE_04}: If @p{__libc_stream_open()}
 *   returns false, @p replace_file() shall return NULL.
 *   @traced_from{HLRQ_LIBC_FREOPEN_REPLACE_FILE_03}
 *
 * @design
 * 1. Set @p flags to @p{__libc_stream_flags(mode)}.
 *    @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_01}
 * 2. Set @p result to @p NULL. @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_03},
 *    @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_04}
 * 3. Call @p{__libc_stream_close()} with the argument @p{stream}, and discard
 *    the result. @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_01}
 * 4. If @p flags is less than @p{0}: @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_03}
 *    1. Set @p errno to @p{EINVAL}.
 * 5. Otherwise, if @p{__libc_stream_open(stream, pathname, flags)} is true:
 *    @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_02},
 *    @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_04}
 *    1. Set @p result to @p stream.
 * 6. Return @p result. @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_02},
 *    @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_03},
 *    @llrref{LLRQ_LIBC_FREOPEN_REPLACE_FILE_04}
 *
 * @calls
 * - `__libc_stream_flags()`
 * - `__libc_stream_close()`
 * - `__errno_location()`
 * - `__libc_stream_open()`
 */
static FILE *replace_file(FILE *stream, const char *pathname, const char *mode)
{
    const int flags = __libc_stream_flags(mode);
    FILE *result = NULL;

    (void) __libc_stream_close(stream);
    if (flags < 0) {
        errno = EINVAL;
    } else if (__libc_stream_open(stream, pathname, flags)) {
        result = stream;
    } else {
        // The stream stays closed.
    }

    return result;
}

/**
 * @funcname freopen
 *
 * @description
 * Closes the file of a stream and opens another one for the same stream (C
 * standard, POSIX): so the application can let stdout write to a file. The
 * standard leaves it to the system which modes a stream can change to without a
 * path: here it is none.
 *
 * @params
 * @table
 * @row{pathname, const char *, [in] The path of the other file, or NULL.}
 * @row{mode, const char *, [in] How to open it, as for fopen().}
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return stream, or NULL with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, FILE *, The stream to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FREOPEN_FREOPEN_01}: If @p pathname is not NULL, and the
 *   file there can be opened in the mode @p{mode}, @p freopen() shall close the
 *   file of @p{stream}, open this one for it, and return @p{stream}, which is
 *   fully buffered and has clear indicators.
 *   @traced_from{SRQ_LIBC_STDIO_026, SRQ_LIBC_STDIO_033, SRQ_LIBC_STDIO_041}
 *   @traces_to{LLRQ_LIBC_FREOPEN_FREOPEN_01}
 * - @hlrid{HLRQ_LIBC_FREOPEN_FREOPEN_02}: If @p pathname is not NULL, but the
 *   file there cannot be opened, or @p mode is no mode, @p freopen() shall
 *   return NULL with the error number in @p{errno}: @p stream is closed, and
 *   @p fopen() can use it again.
 *   @traced_from{SRQ_LIBC_STDIO_033, SRQ_LIBC_STDIO_043, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FREOPEN_FREOPEN_01, LLRQ_LIBC_FREOPEN_FREOPEN_02}
 * - @hlrid{HLRQ_LIBC_FREOPEN_FREOPEN_03}: If @p pathname is NULL, @p freopen()
 *   shall bring @p stream and its file to the same place as @p fflush() does,
 *   clear the indicators, set @p errno to @p{EBADF} and return NULL: @p stream
 *   stays open in its mode.
 *   @traced_from{SRQ_LIBC_STDIO_033, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FREOPEN_FREOPEN_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FREOPEN_FREOPEN_01}: If @p pathname is not NULL,
 *   @p freopen() shall call @p replace_file() once with @p{stream}, @p pathname
 *   and @p mode in the critical section @p lock of @p{stream}, and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_FREOPEN_FREOPEN_01, HLRQ_LIBC_FREOPEN_FREOPEN_02}
 * - @llrid{LLRQ_LIBC_FREOPEN_FREOPEN_02}: If @p replace_file() returns NULL,
 *   @p freopen() shall call @p{__libc_stream_give_back()} once with @p stream
 *   behind the critical section.
 *   @traced_from{HLRQ_LIBC_FREOPEN_FREOPEN_02}
 * - @llrid{LLRQ_LIBC_FREOPEN_FREOPEN_03}: If @p pathname is NULL, @p freopen()
 *   shall, in the critical section, call @p{__libc_stream_sync()} once with
 *   @p{stream}, ignoring its result, set @p error and @p at_end of @p stream to
 *   false and @p errno to @p{EBADF}, and return NULL without calling
 *   @p{__libc_stream_give_back()}.
 *   @traced_from{HLRQ_LIBC_FREOPEN_FREOPEN_03}
 *
 * @design
 * 1. Set @p result to @p NULL. @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_03}
 * 2. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_01},
 *    @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_03}
 * 3. If @p pathname is NULL: @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_03}
 *    1. Call @p{__libc_stream_sync()} with the argument @p{stream}, and discard
 *       the result.
 *    2. Set @p{stream->error} to @p{false}.
 *    3. Set @p{stream->at_end} to @p{false}.
 *    4. Set @p errno to @p{EBADF}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_01}
 *    1. Call @p replace_file() with the arguments @p{stream}, @p pathname and
 *       @p{mode}, and store the result in @p result.
 * 5. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_01},
 *    @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_03}
 * 6. If @p pathname is not NULL and @p result is NULL:
 *    @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_02},
 *    @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_03}
 *    1. Call @p{__libc_stream_give_back()} with the argument @p{stream}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_01},
 *    @llrref{LLRQ_LIBC_FREOPEN_FREOPEN_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_stream_sync()`
 * - `__errno_location()`
 * - replace_file()
 * - msection_leave()
 * - `__libc_stream_give_back()`
 */
FILE *freopen(const char *pathname, const char *mode, FILE *stream)
{
    FILE *result = NULL;

    msection_enter(&stream->lock);
    if (pathname == NULL) {
        // The stream stays as it is, but without its indicators.
        (void) __libc_stream_sync(stream);
        stream->error = false;
        stream->at_end = false;
        errno = EBADF;
    } else {
        result = replace_file(stream, pathname, mode);
    }
    msection_leave(&stream->lock);
    if ((pathname != NULL) && (result == NULL)) {
        __libc_stream_give_back(stream);
    }

    return result;
}
