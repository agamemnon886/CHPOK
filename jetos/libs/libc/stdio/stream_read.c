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

// How the input functions of libc read from a stream.

/**
 * @file
 * How the input functions read from a stream.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "stream.h"

/**
 * @funcname begin_input
 *
 * @description
 * Prepares a stream for input. What is in the buffer is written: input behind
 * output begins behind the last byte that somebody has written. The standard
 * wants the application to call fflush() or fseek() between them, but here it
 * may leave that out.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @endtable
 *
 * @return Whether the stream can give bytes.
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
 * - @hlrid{HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_01}: If @p stream is open for
 *   reading, its end-of-file indicator is clear, and the bytes in its buffer
 *   that are not written yet can be written, @p begin_input() shall write them
 *   and return true.
 *   @traced_from{SRQ_LIBC_STDIO_036, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_01,
 *     LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_02}
 * - @hlrid{HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_02}: If the end-of-file indicator
 *   of @p stream is set, @p begin_input() shall return false.
 *   @traced_from{SRQ_LIBC_STDIO_021, SRQ_LIBC_STDIO_036}
 *   @traces_to{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_01,
 *     LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_03}
 * - @hlrid{HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_03}: If these bytes cannot be
 *   written, @p begin_input() shall return false: they are lost, the error
 *   indicator of @p stream is set, and the error number is in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_036, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_01,
 *     LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_03}
 * - @hlrid{HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_04}: If @p stream is not open for
 *   reading, @p begin_input() shall set its error indicator, set @p errno to
 *   @p{EBADF} and return false.
 *   @traced_from{SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_036, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_01}: If @p readable of @p stream
 *   is true, @p begin_input() shall call @p{__libc_stream_flush()} once with
 *   @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_01,
 *     HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_02,
 *     HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_03}
 * - @llrid{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_02}: If @p{__libc_stream_flush()}
 *   returns 0, and @p at_end of @p stream is false, @p begin_input() shall
 *   return true.
 *   @traced_from{HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_01}
 * - @llrid{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_03}: If @p{__libc_stream_flush()}
 *   returns more than 0, or @p at_end is true, @p begin_input() shall return
 *   false.
 *   @traced_from{HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_02,
 *     HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_03}
 * - @llrid{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_04}: If @p readable is false,
 *   @p begin_input() shall set @p error of @p stream to true and @p errno to
 *   @p{EBADF}, and return false without calling @p{__libc_stream_flush()}.
 *   @traced_from{HLRQ_LIBC_STREAM_READ_BEGIN_INPUT_04}
 *
 * @design
 * 1. Set @p ok to @p{stream->readable}.
 *    @llrref{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_01},
 *    @llrref{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_04}
 * 2. If @p ok is true: @llrref{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_01},
 *    @llrref{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_02},
 *    @llrref{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_03}
 *    1. Call @p{__libc_stream_flush()} with the argument @p{stream}, and set
 *       @p ok to whether the result is equal to @p{0U} and @p{stream->at_end}
 *       is false.
 * 3. Otherwise: @llrref{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_04}
 *    1. Set @p{stream->error} to @p{true}.
 *    2. Set @p errno to @p{EBADF}.
 * 4. Return @p ok. @llrref{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_02},
 *    @llrref{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_03},
 *    @llrref{LLRQ_LIBC_STREAM_READ_BEGIN_INPUT_04}
 *
 * @calls
 * - `__libc_stream_flush()`
 * - `__errno_location()`
 */
static bool begin_input(FILE *stream)
{
    bool ok = stream->readable;

    if (ok) {
        ok = (__libc_stream_flush(stream) == 0U) && !stream->at_end;
    } else {
        stream->error = true;
        errno = EBADF;
    }

    return ok;
}

/**
 * @funcname fill
 *
 * @description
 * Reads bytes from the file of a stream into its buffer, in which no byte is
 * left. An unbuffered stream reads nothing ahead.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @row{wanted, size_t, [in] How many bytes the caller still wants.}
 * @endtable
 *
 * @return Whether there is a byte in the buffer now.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{size, size_t, How many bytes to read at most}
 * @row{count, ssize_t, How many were read, or -1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_READ_FILL_01}: If the file of @p stream has bytes
 *   at its offset, @p fill() shall read them into the buffer, as many as this
 *   has room for, but not more than @p wanted if @p stream is unbuffered, and
 *   return true.
 *   @traced_from{SRQ_LIBC_STDIO_018, SRQ_LIBC_STDIO_036, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_STREAM_READ_FILL_01, LLRQ_LIBC_STREAM_READ_FILL_02,
 *     LLRQ_LIBC_STREAM_READ_FILL_03}
 * - @hlrid{HLRQ_LIBC_STREAM_READ_FILL_02}: If the file is at its end, @p fill()
 *   shall set the end-of-file indicator of @p stream and return false.
 *   @traced_from{SRQ_LIBC_STDIO_021, SRQ_LIBC_STDIO_024, SRQ_LIBC_STDIO_036}
 *   @traces_to{LLRQ_LIBC_STREAM_READ_FILL_04}
 * - @hlrid{HLRQ_LIBC_STREAM_READ_FILL_03}: If the file cannot be read,
 *   @p fill() shall set the error indicator of @p{stream}, leave the error
 *   number in @p errno and return false.
 *   @traced_from{SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_036, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_READ_FILL_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_READ_FILL_01}: If @p mode of @p stream is not
 *   @p{_IONBF}, or @p wanted is not less than its @p{size}, @p fill() shall
 *   call @p{read_bytes()} of its @p operations once with its @p{fildes}, its
 *   @p buffer and its @p{size}.
 *   @traced_from{HLRQ_LIBC_STREAM_READ_FILL_01}
 * - @llrid{LLRQ_LIBC_STREAM_READ_FILL_02}: If @p mode is @p{_IONBF} and
 *   @p wanted is less than @p{size}, @p fill() shall call @p{read_bytes()} once
 *   with @p fildes, @p buffer and @p wanted.
 *   @traced_from{HLRQ_LIBC_STREAM_READ_FILL_01}
 * - @llrid{LLRQ_LIBC_STREAM_READ_FILL_03}: If @p{read_bytes()} returns more
 *   than 0, @p fill() shall set @p next of @p stream to 0 and @p unread to the
 *   result, and return true.
 *   @traced_from{HLRQ_LIBC_STREAM_READ_FILL_01}
 * - @llrid{LLRQ_LIBC_STREAM_READ_FILL_04}: If @p{read_bytes()} returns 0,
 *   @p fill() shall set @p at_end of @p stream to true and return false.
 *   @traced_from{HLRQ_LIBC_STREAM_READ_FILL_02}
 * - @llrid{LLRQ_LIBC_STREAM_READ_FILL_05}: If @p{read_bytes()} returns a
 *   negative number, @p fill() shall set @p error of @p stream to true and
 *   return false.
 *   @traced_from{HLRQ_LIBC_STREAM_READ_FILL_03}
 *
 * @design
 * 1. Set @p size to @p{stream->size}. @llrref{LLRQ_LIBC_STREAM_READ_FILL_01}
 * 2. If @p{stream->mode} is equal to @p{_IONBF} and @p wanted is less than
 *    @p size: @llrref{LLRQ_LIBC_STREAM_READ_FILL_02}
 *    1. Set @p size to @p wanted.
 * 3. Call @p{stream->operations->read_bytes()} with the arguments
 *    @p{stream->fildes}, @p{stream->buffer} and @p{size}, and store the result
 *    in @p count. @llrref{LLRQ_LIBC_STREAM_READ_FILL_01},
 *    @llrref{LLRQ_LIBC_STREAM_READ_FILL_02}
 * 4. Set @p{stream->next} to @p{0U}. @llrref{LLRQ_LIBC_STREAM_READ_FILL_03}
 * 5. If @p count is greater than @p{0}: @llrref{LLRQ_LIBC_STREAM_READ_FILL_03}
 *    1. Set @p{stream->unread} to @p{(size_t) count}.
 * 6. Otherwise, if @p count is equal to @p{0}:
 *    @llrref{LLRQ_LIBC_STREAM_READ_FILL_04}
 *    1. Set @p{stream->at_end} to @p{true}.
 * 7. Otherwise: @llrref{LLRQ_LIBC_STREAM_READ_FILL_05}
 *    1. Set @p{stream->error} to @p{true}.
 * 8. Return whether @p count is greater than @p{0}.
 *    @llrref{LLRQ_LIBC_STREAM_READ_FILL_03},
 *    @llrref{LLRQ_LIBC_STREAM_READ_FILL_04},
 *    @llrref{LLRQ_LIBC_STREAM_READ_FILL_05}
 *
 * @calls
 * - stream->operations->read_bytes() (indirect)
 */
static bool fill(FILE *stream, size_t wanted)
{
    size_t size = stream->size;
    ssize_t count;

    if ((stream->mode == _IONBF) && (wanted < size)) {
        // Nothing is read ahead.
        size = wanted;
    }
    count = stream->operations->read_bytes(stream->fildes, stream->buffer,
                                           size);
    stream->next = 0U;
    if (count > 0) {
        stream->unread = (size_t) count;
    } else if (count == 0) {
        stream->at_end = true;
    } else {
        stream->error = true;
    }

    return count > 0;
}

/**
 * @funcname __libc_stream_read
 *
 * @description
 * Reads bytes from a stream: from its buffer, which is filled from the file
 * each time that it is empty.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @row{bytes, char *, [out] The array for the bytes.}
 * @row{size, size_t, [in] How many bytes to read: at least one.}
 * @endtable
 *
 * @return How many bytes were read: fewer than size only at the end of the file
 *         or after an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{done, size_t, How many bytes are read}
 * @row{part, size_t, How many come from the buffer at once}
 * @row{ok, bool, Whether there can be more}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01}: If @p stream has
 *   @p size more bytes, @p{__libc_stream_read()} shall store them at @p bytes
 *   in their order, move the position of @p stream behind them and return
 *   @p size.
 *   @traced_from{SRQ_LIBC_STDIO_036, SRQ_LIBC_STDIO_037, SRQ_LIBC_STDIO_038}
 *   @traces_to{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01,
 *     LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_02,
 *     LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_03}
 * - @hlrid{HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_02}: If the file ends
 *   before, @p{__libc_stream_read()} shall store the bytes that are there, set
 *   the end-of-file indicator of @p stream and return their number.
 *   @traced_from{SRQ_LIBC_STDIO_021, SRQ_LIBC_STDIO_036, SRQ_LIBC_STDIO_037,
 *     SRQ_LIBC_STDIO_038}
 *   @traces_to{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01,
 *     LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_02,
 *     LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_03}
 * - @hlrid{HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_03}: If the end-of-file
 *   indicator is already set, @p{__libc_stream_read()} shall return 0 and store
 *   nothing.
 *   @traced_from{SRQ_LIBC_STDIO_021, SRQ_LIBC_STDIO_036, SRQ_LIBC_STDIO_037,
 *     SRQ_LIBC_STDIO_038}
 *   @traces_to{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01,
 *     LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}
 * - @hlrid{HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}: If @p stream is not
 *   open for reading, or an error occurs, @p{__libc_stream_read()} shall store
 *   the bytes that it has read before, and return their number: the error
 *   indicator of @p stream is set, and the error number is in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_036, SRQ_LIBC_STDIO_037,
 *     SRQ_LIBC_STDIO_038, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01,
 *     LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_02,
 *     LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_03,
 *     LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01}:
 *   @p{__libc_stream_read()} shall call @p begin_input() once with @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01,
 *     HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_02,
 *     HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_03,
 *     HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}
 * - @llrid{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_02}: If @p begin_input()
 *   returns true, @p{__libc_stream_read()} shall copy bytes from the element
 *   @p next of the @p buffer of @p stream on behind those that it has already
 *   stored at @p{bytes}, each time the smaller one of @p unread and the number
 *   of the bytes that are still wanted, add this number to @p next and subtract
 *   it from @p{unread}, and call @p fill() with @p stream and the number of the
 *   bytes still wanted each time that @p unread is 0, until @p size bytes are
 *   copied or @p fill() returns false.
 *   @traced_from{HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01,
 *     HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_02,
 *     HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}
 * - @llrid{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_03}:
 *   @p{__libc_stream_read()} shall return the number of the bytes copied.
 *   @traced_from{HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01,
 *     HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_02,
 *     HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}
 * - @llrid{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}: If @p begin_input()
 *   returns false, @p{__libc_stream_read()} shall return 0 without storing a
 *   byte.
 *   @traced_from{HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_03,
 *     HLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}
 *
 * @design
 * 1. Set @p done to @p{0U}.
 *    @llrref{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_03},
 *    @llrref{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}
 * 2. Call @p begin_input() with the argument @p{stream}, and store the result
 *    in @p ok. @llrref{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_01}
 * 3. While @p ok is true and @p done is less than @p size:
 *    @llrref{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_02},
 *    @llrref{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}
 *    1. If @p{stream->unread} is equal to @p{0U}:
 *       1. Call @p fill() with the arguments @p stream and @p{size - done}, and
 *          store the result in @p ok.
 *    2. Set @p part to @p{stream->unread}.
 *    3. If @p part is greater than @p{size - done}:
 *       1. Set @p part to @p{size - done}.
 *    4. Call @p memcpy() with the addresses of @p{bytes[done]} and
 *       @p{stream->buffer[stream->next]} and the argument @p{part}, and discard
 *       the result.
 *    5. Add @p part to @p{stream->next}.
 *    6. Subtract @p part from @p{stream->unread}.
 *    7. Add @p part to @p done.
 * 4. Return @p done. @llrref{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_03},
 *    @llrref{LLRQ_LIBC_STREAM_READ___LIBC_STREAM_READ_04}
 *
 * @calls
 * - begin_input()
 * - fill()
 * - memcpy()
 */
size_t __libc_stream_read(FILE *stream, char *bytes, size_t size)
{
    size_t done = 0U;
    size_t part;
    bool ok = begin_input(stream);

    while (ok && (done < size)) {
        if (stream->unread == 0U) {
            ok = fill(stream, size - done);
        }
        part = stream->unread;
        if (part > (size - done)) {
            part = size - done;
        }
        (void) memcpy(&bytes[done], &stream->buffer[stream->next], part);
        stream->next += part;
        stream->unread -= part;
        done += part;
    }

    return done;
}
