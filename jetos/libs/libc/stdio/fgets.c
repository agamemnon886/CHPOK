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

// fgets() of libc.

/**
 * @file
 * fgets().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <msection.h>
#include "stream.h"

/**
 * @funcname read_line
 *
 * @description
 * Reads a line for fgets(), or the part of it that the array has room for.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @row{s, char *, [out] The array.}
 * @row{room, size_t, [in] How many bytes it has room for, without the null
 *   byte.}
 * @endtable
 *
 * @return Whether there is a line.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{length, size_t, How many bytes are read}
 * @row{is_read, bool, Whether the last byte could be read}
 * @row{is_over, bool, Whether the line is over}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FGETS_READ_LINE_01}: If @p stream has bytes up to a
 *   newline, or as many as @p{room}, or some up to the end of its file,
 *   @p read_line() shall store them with a null byte behind them at @p s and
 *   return true.
 *   @traced_from{SRQ_LIBC_STDIO_037}
 *   @traces_to{LLRQ_LIBC_FGETS_READ_LINE_01, LLRQ_LIBC_FGETS_READ_LINE_02,
 *     LLRQ_LIBC_FGETS_READ_LINE_03, LLRQ_LIBC_FGETS_READ_LINE_04}
 * - @hlrid{HLRQ_LIBC_FGETS_READ_LINE_02}: If @p room is 0, @p read_line() shall
 *   store a null byte at @p s and return true without reading.
 *   @traced_from{SRQ_LIBC_STDIO_037}
 *   @traces_to{LLRQ_LIBC_FGETS_READ_LINE_02, LLRQ_LIBC_FGETS_READ_LINE_04}
 * - @hlrid{HLRQ_LIBC_FGETS_READ_LINE_03}: If @p stream is at the end of its
 *   file, @p read_line() shall return false and leave the array as it is.
 *   @traced_from{SRQ_LIBC_STDIO_021, SRQ_LIBC_STDIO_037}
 *   @traces_to{LLRQ_LIBC_FGETS_READ_LINE_01, LLRQ_LIBC_FGETS_READ_LINE_05}
 * - @hlrid{HLRQ_LIBC_FGETS_READ_LINE_04}: If an error occurs, @p read_line()
 *   shall return false: the error indicator of @p stream is set, and the error
 *   number is in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_037, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FGETS_READ_LINE_01, LLRQ_LIBC_FGETS_READ_LINE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FGETS_READ_LINE_01}: @p read_line() shall call
 *   @p{__libc_stream_read()} with @p{stream}, the address behind the bytes that
 *   it has stored at @p{s}, and 1, again until a call returns another number
 *   than 1 or the line is over.
 *   @traced_from{HLRQ_LIBC_FGETS_READ_LINE_01, HLRQ_LIBC_FGETS_READ_LINE_03,
 *     HLRQ_LIBC_FGETS_READ_LINE_04}
 * - @llrid{LLRQ_LIBC_FGETS_READ_LINE_02}: @p read_line() shall take the line
 *   for over as soon as @p room bytes are read, also before the first call if
 *   @p room is 0, or the last byte is a @p{'\n'}.
 *   @traced_from{HLRQ_LIBC_FGETS_READ_LINE_01, HLRQ_LIBC_FGETS_READ_LINE_02}
 * - @llrid{LLRQ_LIBC_FGETS_READ_LINE_03}: If a call returns another number than
 *   1, @p read_line() shall take the line for over if @p at_end of @p stream is
 *   true and at least one byte is read.
 *   @traced_from{HLRQ_LIBC_FGETS_READ_LINE_01}
 * - @llrid{LLRQ_LIBC_FGETS_READ_LINE_04}: If the line is over, @p read_line()
 *   shall store a @p{'\0'} behind the bytes that it has read and return true.
 *   @traced_from{HLRQ_LIBC_FGETS_READ_LINE_01, HLRQ_LIBC_FGETS_READ_LINE_02}
 * - @llrid{LLRQ_LIBC_FGETS_READ_LINE_05}: If the line is not over,
 *   @p read_line() shall return false without storing a null byte.
 *   @traced_from{HLRQ_LIBC_FGETS_READ_LINE_03, HLRQ_LIBC_FGETS_READ_LINE_04}
 *
 * @design
 * 1. Set @p length to @p{0U}. @llrref{LLRQ_LIBC_FGETS_READ_LINE_01}
 * 2. Set @p is_read to @p{true}. @llrref{LLRQ_LIBC_FGETS_READ_LINE_01}
 * 3. Set @p is_over to @p{room == 0U}. @llrref{LLRQ_LIBC_FGETS_READ_LINE_02}
 * 4. While @p is_read is true and @p is_over is false:
 *    @llrref{LLRQ_LIBC_FGETS_READ_LINE_01},
 *    @llrref{LLRQ_LIBC_FGETS_READ_LINE_02}
 *    1. Call @p{__libc_stream_read()} with the argument @p{stream}, the address
 *       of @p{s[length]} and the argument @p{1U}, and set @p is_read to whether
 *       the result is equal to @p{1U}. @llrref{LLRQ_LIBC_FGETS_READ_LINE_01}
 *    2. If @p is_read is true: @llrref{LLRQ_LIBC_FGETS_READ_LINE_02}
 *       1. Increment @p length.
 *       2. Set @p is_over to @p{(length == room) || (s[length - 1U] == '\n')}.
 * 5. If @p is_read is false: @llrref{LLRQ_LIBC_FGETS_READ_LINE_03}
 *    1. Set @p is_over to @p{stream->at_end && (length > 0U)}.
 * 6. If @p is_over is true: @llrref{LLRQ_LIBC_FGETS_READ_LINE_04}
 *    1. Set @p{s[length]} to @p{'\0'}.
 * 7. Return @p is_over. @llrref{LLRQ_LIBC_FGETS_READ_LINE_04},
 *    @llrref{LLRQ_LIBC_FGETS_READ_LINE_05}
 *
 * @calls
 * - `__libc_stream_read()`
 */
static bool read_line(FILE *stream, char *s, size_t room)
{
    size_t length = 0U;
    bool is_read = true;
    bool is_over = room == 0U;

    while (is_read && !is_over) {
        is_read = __libc_stream_read(stream, &s[length], 1U) == 1U;
        if (is_read) {
            length++;
            is_over = (length == room) || (s[length - 1U] == '\n');
        }
    }
    if (!is_read) {
        // The end of the file ends a line, too, but an error doesn't.
        is_over = stream->at_end && (length > 0U);
    }
    if (is_over) {
        s[length] = '\0';
    }

    return is_over;
}

/**
 * @funcname fgets
 *
 * @description
 * Reads a line from a stream into an array (C standard, POSIX). A line that is
 * too long for it comes in parts.
 *
 * @params
 * @table
 * @row{s, char *, [out] The array.}
 * @row{n, int, [in] How many bytes it has, with the null byte.}
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return s, or NULL: at the end of the file, or with the error number in
 *         errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, char *, The address to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FGETS_FGETS_01}: If @p n is greater than 0, and @p stream
 *   has another byte, @p fgets() shall store the bytes up to the first newline,
 *   with it, but not more than @p n less 1, and a null byte behind them at
 *   @p{s}, and return @p s.
 *   @traced_from{SRQ_LIBC_STDIO_026, SRQ_LIBC_STDIO_037}
 *   @traces_to{LLRQ_LIBC_FGETS_FGETS_01, LLRQ_LIBC_FGETS_FGETS_02}
 * - @hlrid{HLRQ_LIBC_FGETS_FGETS_02}: If @p stream is at the end of its file,
 *   @p fgets() shall return NULL and leave the array as it is.
 *   @traced_from{SRQ_LIBC_STDIO_021, SRQ_LIBC_STDIO_037}
 *   @traces_to{LLRQ_LIBC_FGETS_FGETS_01, LLRQ_LIBC_FGETS_FGETS_03}
 * - @hlrid{HLRQ_LIBC_FGETS_FGETS_03}: If @p stream is not open for reading, or
 *   its file cannot be read, @p fgets() shall set the error indicator of
 *   @p{stream}, set @p errno to the error number, @p{EBADF} in the first case,
 *   and return NULL.
 *   @traced_from{SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_037, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FGETS_FGETS_01, LLRQ_LIBC_FGETS_FGETS_03}
 * - @hlrid{HLRQ_LIBC_FGETS_FGETS_04}: If @p n is less than 1, @p fgets() shall
 *   set @p errno to @p{EINVAL} and return NULL without reading.
 *   @traced_from{SRQ_LIBC_STDIO_037, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FGETS_FGETS_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FGETS_FGETS_01}: If @p n is not less than 1, @p fgets()
 *   shall call @p read_line() once with @p{stream}, @p s and @p n less 1 in the
 *   critical section @p lock of @p stream.
 *   @traced_from{HLRQ_LIBC_FGETS_FGETS_01, HLRQ_LIBC_FGETS_FGETS_02,
 *     HLRQ_LIBC_FGETS_FGETS_03}
 * - @llrid{LLRQ_LIBC_FGETS_FGETS_02}: If @p read_line() returns true,
 *   @p fgets() shall return @p s.
 *   @traced_from{HLRQ_LIBC_FGETS_FGETS_01}
 * - @llrid{LLRQ_LIBC_FGETS_FGETS_03}: If @p read_line() returns false,
 *   @p fgets() shall return NULL.
 *   @traced_from{HLRQ_LIBC_FGETS_FGETS_02, HLRQ_LIBC_FGETS_FGETS_03}
 * - @llrid{LLRQ_LIBC_FGETS_FGETS_04}: If @p n is less than 1, @p fgets() shall
 *   set @p errno to @p{EINVAL} and return NULL without calling @p{read_line()}.
 *   @traced_from{HLRQ_LIBC_FGETS_FGETS_04}
 *
 * @design
 * 1. Set @p result to @p NULL. @llrref{LLRQ_LIBC_FGETS_FGETS_03},
 *    @llrref{LLRQ_LIBC_FGETS_FGETS_04}
 * 2. If @p n is less than @p{1}: @llrref{LLRQ_LIBC_FGETS_FGETS_04}
 *    1. Set @p errno to @p{EINVAL}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_FGETS_FGETS_01},
 *    @llrref{LLRQ_LIBC_FGETS_FGETS_02}, @llrref{LLRQ_LIBC_FGETS_FGETS_03}
 *    1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *       @llrref{LLRQ_LIBC_FGETS_FGETS_01}
 *    2. If @p{read_line(stream, s, (size_t) n - 1U)} is true:
 *       @llrref{LLRQ_LIBC_FGETS_FGETS_01}, @llrref{LLRQ_LIBC_FGETS_FGETS_02}
 *       1. Set @p result to @p s.
 *    3. Call @p msection_leave() with the argument @p{&stream->lock}.
 *       @llrref{LLRQ_LIBC_FGETS_FGETS_01}
 * 4. Return @p result. @llrref{LLRQ_LIBC_FGETS_FGETS_02},
 *    @llrref{LLRQ_LIBC_FGETS_FGETS_03}, @llrref{LLRQ_LIBC_FGETS_FGETS_04}
 *
 * @calls
 * - `__errno_location()`
 * - msection_enter()
 * - read_line()
 * - msection_leave()
 */
char *fgets(char *s, int n, FILE *stream)
{
    char *result = NULL;

    if (n < 1) {
        errno = EINVAL;
    } else {
        msection_enter(&stream->lock);
        if (read_line(stream, s, (size_t) n - 1U)) {
            result = s;
        }
        msection_leave(&stream->lock);
    }

    return result;
}
