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

// fopen() of libc.

/**
 * @file
 * fopen().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <msection.h>
#include "stream.h"

/**
 * @funcname fopen
 *
 * @description
 * Opens a file, and gives a stream for it (C standard, POSIX).
 *
 * @params
 * @table
 * @row{pathname, const char *, [in] The path of the file.}
 * @row{mode, const char *, [in] How to open it: r, w or a, and behind it any of
 *   +, b, e and x.}
 * @endtable
 *
 * @return The stream, or NULL with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{flags, const int, The flags of open(), or -1 for a wrong mode}
 * @row{stream, FILE *, The stream}
 * @row{is_open, bool, Whether it is open}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FOPEN_FOPEN_01}: If @p mode is a mode, not all streams are
 *   open, and the file at @p pathname can be opened in this mode, @p fopen()
 *   shall open it and return a stream for it, which is fully buffered and has
 *   clear indicators.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_041, SRQ_LIBC_STDIO_043}
 *   @traces_to{LLRQ_LIBC_FOPEN_FOPEN_01, LLRQ_LIBC_FOPEN_FOPEN_02,
 *     LLRQ_LIBC_FOPEN_FOPEN_03}
 * - @hlrid{HLRQ_LIBC_FOPEN_FOPEN_02}: If @p mode is none, @p fopen() shall set
 *   @p errno to @p{EINVAL} and return NULL without opening or creating a file.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FOPEN_FOPEN_04}
 * - @hlrid{HLRQ_LIBC_FOPEN_FOPEN_03}: If 13 streams of @p fopen() are open,
 *   @p fopen() shall set @p errno to @p{EMFILE} and return NULL without opening
 *   or creating a file.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_043, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FOPEN_FOPEN_05}
 * - @hlrid{HLRQ_LIBC_FOPEN_FOPEN_04}: If the file cannot be opened, @p fopen()
 *   shall return NULL with the error number of @p open() in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FOPEN_FOPEN_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FOPEN_FOPEN_01}: @p fopen() shall call
 *   @p{__libc_stream_flags()} once with @p mode.
 *   @traced_from{HLRQ_LIBC_FOPEN_FOPEN_01}
 * - @llrid{LLRQ_LIBC_FOPEN_FOPEN_02}: If the result is not negative, and
 *   @p{__libc_stream_take()} returns a stream, @p fopen() shall call
 *   @p{__libc_stream_open()} once with it, @p pathname and the flags, in its
 *   critical section @p lock.
 *   @traced_from{HLRQ_LIBC_FOPEN_FOPEN_01}
 * - @llrid{LLRQ_LIBC_FOPEN_FOPEN_03}: If @p{__libc_stream_open()} returns true,
 *   @p fopen() shall return the stream.
 *   @traced_from{HLRQ_LIBC_FOPEN_FOPEN_01}
 * - @llrid{LLRQ_LIBC_FOPEN_FOPEN_04}: If @p{__libc_stream_flags()} returns a
 *   negative number, @p fopen() shall set @p errno to @p{EINVAL} and return
 *   NULL without calling another function.
 *   @traced_from{HLRQ_LIBC_FOPEN_FOPEN_02}
 * - @llrid{LLRQ_LIBC_FOPEN_FOPEN_05}: If @p{__libc_stream_take()} returns NULL,
 *   @p fopen() shall set @p errno to @p{EMFILE} and return NULL without calling
 *   @p{__libc_stream_open()}.
 *   @traced_from{HLRQ_LIBC_FOPEN_FOPEN_03}
 * - @llrid{LLRQ_LIBC_FOPEN_FOPEN_06}: If @p{__libc_stream_open()} returns
 *   false, @p fopen() shall call @p{__libc_stream_give_back()} once with the
 *   stream and return NULL.
 *   @traced_from{HLRQ_LIBC_FOPEN_FOPEN_04}
 *
 * @design
 * 1. Set @p flags to @p{__libc_stream_flags(mode)}.
 *    @llrref{LLRQ_LIBC_FOPEN_FOPEN_01}
 * 2. Set @p stream to @p NULL. @llrref{LLRQ_LIBC_FOPEN_FOPEN_04}
 * 3. If @p flags is less than @p{0}: @llrref{LLRQ_LIBC_FOPEN_FOPEN_04}
 *    1. Set @p errno to @p{EINVAL}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_FOPEN_FOPEN_02},
 *    @llrref{LLRQ_LIBC_FOPEN_FOPEN_05}
 *    1. Set @p stream to @p{__libc_stream_take()}.
 *    2. If @p stream is NULL: @llrref{LLRQ_LIBC_FOPEN_FOPEN_05}
 *       1. Set @p errno to @p{EMFILE}.
 * 5. If @p stream is not NULL: @llrref{LLRQ_LIBC_FOPEN_FOPEN_02},
 *    @llrref{LLRQ_LIBC_FOPEN_FOPEN_03}, @llrref{LLRQ_LIBC_FOPEN_FOPEN_06}
 *    1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *       @llrref{LLRQ_LIBC_FOPEN_FOPEN_02}
 *    2. Call @p{__libc_stream_open()} with the arguments @p{stream},
 *       @p pathname and @p{flags}, and store the result in @p is_open.
 *       @llrref{LLRQ_LIBC_FOPEN_FOPEN_02}
 *    3. Call @p msection_leave() with the argument @p{&stream->lock}.
 *       @llrref{LLRQ_LIBC_FOPEN_FOPEN_02}
 *    4. If @p is_open is false: @llrref{LLRQ_LIBC_FOPEN_FOPEN_06}
 *       1. Call @p{__libc_stream_give_back()} with the argument @p{stream}.
 *       2. Set @p stream to @p NULL.
 * 6. Return @p stream. @llrref{LLRQ_LIBC_FOPEN_FOPEN_03},
 *    @llrref{LLRQ_LIBC_FOPEN_FOPEN_04}, @llrref{LLRQ_LIBC_FOPEN_FOPEN_05},
 *    @llrref{LLRQ_LIBC_FOPEN_FOPEN_06}
 *
 * @calls
 * - `__libc_stream_flags()`
 * - `__errno_location()`
 * - `__libc_stream_take()`
 * - msection_enter()
 * - `__libc_stream_open()`
 * - msection_leave()
 * - `__libc_stream_give_back()`
 */
FILE *fopen(const char *pathname, const char *mode)
{
    const int flags = __libc_stream_flags(mode);
    FILE *stream = NULL;
    bool is_open;

    if (flags < 0) {
        errno = EINVAL;
    } else {
        stream = __libc_stream_take();
        if (stream == NULL) {
            errno = EMFILE;
        }
    }
    if (stream != NULL) {
        msection_enter(&stream->lock);
        is_open = __libc_stream_open(stream, pathname, flags);
        msection_leave(&stream->lock);
        if (!is_open) {
            __libc_stream_give_back(stream);
            stream = NULL;
        }
    }

    return stream;
}
