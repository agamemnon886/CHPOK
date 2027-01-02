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
 * Modified by Kirill Brazhnikov, 2027-01-02: the comments say that stderr can
 * have a file.
 */

/*
 * perror() of libc: the message of the error number in errno,
 * written to stderr.
 */

/**
 * @file
 * perror() of libc.
 */

#include <stdio.h>
#include <errno.h>
#include <stdbool.h>
#include <string.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements perror() of libc.
 */

/**
 * @funcname perror
 *
 * @description
 * Writes the message of the error number in errno to stderr (C standard,
 * POSIX.1-2024), after a string and a colon, as one call that holds the lock of
 * stderr.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string, or NULL.}
 * @endtable
 *
 * @globals
 * @table
 * @row{__libc_stderr, FILE, The stream @p{stderr}}
 * @endtable
 *
 * @locals
 * @table
 * @row{message, char[64], The message of the error number}
 * @row{written, bool, Whether the bytes are written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PERROR_PERROR_01}: If @p{stderr} accepts the bytes,
 *   @p perror() shall write to @p{stderr}, holding its lock for the whole call:
 *   @p s and @p{": "} if @p s is neither @p NULL nor empty, then the message
 *   that @p strerror() gives for @p errno and a newline, leaving @p errno as it
 *   is.
 *   @traced_from{SRQ_LIBC_STDIO_017, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_PERROR_PERROR_01, LLRQ_LIBC_PERROR_PERROR_02,
 *     LLRQ_LIBC_PERROR_PERROR_03, LLRQ_LIBC_PERROR_PERROR_04,
 *     LLRQ_LIBC_PERROR_PERROR_05}
 * - @hlrid{HLRQ_LIBC_PERROR_PERROR_02}: If @p{stderr} is not open for writing,
 *   or its file or the console does not take all bytes, @p perror() shall write
 *   no more bytes: the error indicator of @p{stderr} is set, and @p errno has
 *   the error number, @p{EBADF} in the first case.
 *   @traced_from{SRQ_LIBC_STDIO_017, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PERROR_PERROR_01, LLRQ_LIBC_PERROR_PERROR_02,
 *     LLRQ_LIBC_PERROR_PERROR_04, LLRQ_LIBC_PERROR_PERROR_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PERROR_PERROR_01}: @p perror() shall call @p strerror_r()
 *   once with @p errno, @p message and 64, and @p msection_enter() once with
 *   the lock of @p{stderr}.
 *   @traced_from{HLRQ_LIBC_PERROR_PERROR_01, HLRQ_LIBC_PERROR_PERROR_02}
 * - @llrid{LLRQ_LIBC_PERROR_PERROR_02}: If @p s is neither @p NULL nor empty,
 *   @p perror() shall call @p{__libc_stream_text()} with @p{stderr} and @p s,
 *   and then, if it returned @p true, with @p{stderr} and @p{": "}.
 *   @traced_from{HLRQ_LIBC_PERROR_PERROR_01, HLRQ_LIBC_PERROR_PERROR_02}
 * - @llrid{LLRQ_LIBC_PERROR_PERROR_03}: If @p s is @p NULL or empty,
 *   @p perror() shall write no byte of it.
 *   @traced_from{HLRQ_LIBC_PERROR_PERROR_01}
 * - @llrid{LLRQ_LIBC_PERROR_PERROR_04}: If no write has failed, @p perror()
 *   shall call @p{__libc_stream_text()} once with @p{stderr} and @p message,
 *   and then, if it returned @p true, @p{__libc_stream_put()} once with
 *   @p{stderr} and @p{'\n'}.
 *   @traced_from{HLRQ_LIBC_PERROR_PERROR_01, HLRQ_LIBC_PERROR_PERROR_02}
 * - @llrid{LLRQ_LIBC_PERROR_PERROR_05}: @p perror() shall then call
 *   @p{__libc_stream_end()} once with @p{stderr}, ignoring its result.
 *   @traced_from{HLRQ_LIBC_PERROR_PERROR_01, HLRQ_LIBC_PERROR_PERROR_02}
 *
 * @design
 * 1. Set @p written to @p true. @llrref{LLRQ_LIBC_PERROR_PERROR_03},
 *    @llrref{LLRQ_LIBC_PERROR_PERROR_04}
 * 2. Call @p strerror_r() with the arguments @p errno, @p message and
 *    @p{sizeof(message)}, and discard the result.
 *    @llrref{LLRQ_LIBC_PERROR_PERROR_01}
 * 3. Call @p msection_enter() with the argument @p{&stderr->lock}.
 *    @llrref{LLRQ_LIBC_PERROR_PERROR_01}
 * 4. If @p s is not equal to @p NULL and @p{s[0]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_PERROR_PERROR_02}, @llrref{LLRQ_LIBC_PERROR_PERROR_03}
 *    1. Call @p{__libc_stream_text()} with the arguments @p{stderr} and @p s,
 *       and store the result in @p written.
 *    2. If @p written is @p true:
 *       1. Call @p{__libc_stream_text()} with the arguments @p{stderr} and
 *          @p{": "}, and store the result in @p written.
 * 5. If @p written is @p true: @llrref{LLRQ_LIBC_PERROR_PERROR_04}
 *    1. Call @p{__libc_stream_text()} with the arguments @p{stderr} and
 *       @p message, and store the result in @p written.
 * 6. If @p written is @p true: @llrref{LLRQ_LIBC_PERROR_PERROR_04}
 *    1. Call @p{__libc_stream_put()} with the arguments @p{stderr} and
 *       @p{'\n'}, and discard the result.
 * 7. Call @p{__libc_stream_end()} with the argument @p{stderr}, and discard the
 *    result. @llrref{LLRQ_LIBC_PERROR_PERROR_05}
 *
 * @calls
 * - `__errno_location()`
 * - strerror_r()
 * - msection_enter()
 * - `__libc_stream_text()`
 * - `__libc_stream_put()`
 * - `__libc_stream_end()`
 */
void perror(const char *s)
{
    char message[64];
    bool written = true;

    (void) strerror_r(errno, message, sizeof(message));
    msection_enter(&stderr->lock);
    if ((s != NULL) && (s[0] != '\0')) {
        written = __libc_stream_text(stderr, s);
        if (written) {
            written = __libc_stream_text(stderr, ": ");
        }
    }
    if (written) {
        written = __libc_stream_text(stderr, message);
    }
    if (written) {
        (void) __libc_stream_put(stderr, '\n');
    }
    (void) __libc_stream_end(stderr);
}
