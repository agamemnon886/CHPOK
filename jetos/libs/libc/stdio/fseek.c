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

// fseek() and fseeko() of libc.

/**
 * @file
 * fseek() and fseeko().
 */

#include <errno.h>
#include <stdio.h>
#include <sys/types.h>
#include <msection.h>
#include "stream.h"

/**
 * @funcname fseeko
 *
 * @description
 * Sets the position of a stream (POSIX): where its next byte is read or
 * written. This can be behind the end of the file: then a byte that is written
 * there fills the part between both with zeros.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @row{offset, off_t, [in] The offset.}
 * @row{whence, int, [in] What it counts from: SEEK_SET, SEEK_CUR or SEEK_END.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FSEEK_FSEEKO_01}: If the bytes in the buffer of @p stream
 *   can be written, and @p offset and @p whence give a place in its file or
 *   behind it, @p fseeko() shall write these bytes, set the position of
 *   @p stream to this place, clear its end-of-file indicator and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_026, SRQ_LIBC_STDIO_039}
 *   @traces_to{LLRQ_LIBC_FSEEK_FSEEKO_01, LLRQ_LIBC_FSEEK_FSEEKO_02,
 *     LLRQ_LIBC_FSEEK_FSEEKO_03, LLRQ_LIBC_FSEEK_FSEEKO_06}
 * - @hlrid{HLRQ_LIBC_FSEEK_FSEEKO_02}: If @p whence is neither @p{SEEK_SET} nor
 *   @p{SEEK_CUR} nor @p{SEEK_END}, @p fseeko() shall set @p errno to @p{EINVAL}
 *   and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_039, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FSEEK_FSEEKO_05}
 * - @hlrid{HLRQ_LIBC_FSEEK_FSEEKO_03}: If there is no such place, @p fseeko()
 *   shall leave the position as it is, and return -1 with the error number in
 *   @p{errno}: @p{EINVAL} for one before the file, @p{EOVERFLOW} for one that
 *   is too far, @p{ESPIPE} for the console, and @p{EBADF} if the descriptor is
 *   not open.
 *   @traced_from{SRQ_LIBC_STDIO_039, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FSEEK_FSEEKO_01, LLRQ_LIBC_FSEEK_FSEEKO_02,
 *     LLRQ_LIBC_FSEEK_FSEEKO_04}
 * - @hlrid{HLRQ_LIBC_FSEEK_FSEEKO_04}: If the bytes cannot all be written,
 *   @p fseeko() shall set the error indicator of @p stream and return -1 with
 *   the error number in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_039, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FSEEK_FSEEKO_01, LLRQ_LIBC_FSEEK_FSEEKO_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FSEEK_FSEEKO_01}: If @p whence is @p{SEEK_SET},
 *   @p{SEEK_CUR} or @p{SEEK_END}, @p fseeko() shall call
 *   @p{__libc_stream_sync()} once with @p stream.
 *   @traced_from{HLRQ_LIBC_FSEEK_FSEEKO_01, HLRQ_LIBC_FSEEK_FSEEKO_03,
 *     HLRQ_LIBC_FSEEK_FSEEKO_04}
 * - @llrid{LLRQ_LIBC_FSEEK_FSEEKO_02}: If @p{__libc_stream_sync()} returns
 *   true, @p fseeko() shall call @p seek() of the @p operations of @p stream
 *   once with its @p{fildes}, @p offset and @p whence.
 *   @traced_from{HLRQ_LIBC_FSEEK_FSEEKO_01, HLRQ_LIBC_FSEEK_FSEEKO_03}
 * - @llrid{LLRQ_LIBC_FSEEK_FSEEKO_03}: If @p seek() returns no negative number,
 *   @p fseeko() shall set @p at_end of @p stream to false and return 0.
 *   @traced_from{HLRQ_LIBC_FSEEK_FSEEKO_01}
 * - @llrid{LLRQ_LIBC_FSEEK_FSEEKO_04}: If @p{__libc_stream_sync()} returns
 *   false, or @p seek() a negative number, @p fseeko() shall return -1.
 *   @traced_from{HLRQ_LIBC_FSEEK_FSEEKO_03, HLRQ_LIBC_FSEEK_FSEEKO_04}
 * - @llrid{LLRQ_LIBC_FSEEK_FSEEKO_05}: If @p whence is none of these three,
 *   @p fseeko() shall set @p errno to @p{EINVAL} and return -1 without calling
 *   @p{__libc_stream_sync()} or @p{seek()}.
 *   @traced_from{HLRQ_LIBC_FSEEK_FSEEKO_02}
 * - @llrid{LLRQ_LIBC_FSEEK_FSEEKO_06}: @p fseeko() shall do all this in the
 *   critical section @p lock of @p stream.
 *   @traced_from{HLRQ_LIBC_FSEEK_FSEEKO_01}
 *
 * @design
 * 1. Set @p result to @p{-1}. @llrref{LLRQ_LIBC_FSEEK_FSEEKO_04},
 *    @llrref{LLRQ_LIBC_FSEEK_FSEEKO_05}
 * 2. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FSEEK_FSEEKO_06}
 * 3. If @p whence is not equal to @p{SEEK_SET}, not equal to @p{SEEK_CUR} and
 *    not equal to @p{SEEK_END}: @llrref{LLRQ_LIBC_FSEEK_FSEEKO_05}
 *    1. Set @p errno to @p{EINVAL}.
 * 4. Otherwise, if @p{__libc_stream_sync(stream)} is true:
 *    @llrref{LLRQ_LIBC_FSEEK_FSEEKO_01}, @llrref{LLRQ_LIBC_FSEEK_FSEEKO_02},
 *    @llrref{LLRQ_LIBC_FSEEK_FSEEKO_03}, @llrref{LLRQ_LIBC_FSEEK_FSEEKO_04}
 *    1. Call @p{stream->operations->seek()} with the arguments
 *       @p{stream->fildes}, @p offset and @p{whence}; if the result is greater
 *       than or equal to @p{0}: @llrref{LLRQ_LIBC_FSEEK_FSEEKO_02},
 *       @llrref{LLRQ_LIBC_FSEEK_FSEEKO_03}
 *       1. Set @p{stream->at_end} to @p{false}.
 *       2. Set @p result to @p 0.
 * 5. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FSEEK_FSEEKO_06}
 * 6. Return @p result. @llrref{LLRQ_LIBC_FSEEK_FSEEKO_03},
 *    @llrref{LLRQ_LIBC_FSEEK_FSEEKO_04}, @llrref{LLRQ_LIBC_FSEEK_FSEEKO_05}
 *
 * @calls
 * - msection_enter()
 * - `__errno_location()`
 * - `__libc_stream_sync()`
 * - stream->operations->seek() (indirect)
 * - msection_leave()
 */
int fseeko(FILE *stream, off_t offset, int whence)
{
    int result = -1;

    msection_enter(&stream->lock);
    if ((whence != SEEK_SET) && (whence != SEEK_CUR) && (whence != SEEK_END)) {
        errno = EINVAL;
    } else if (__libc_stream_sync(stream)) {
        if (stream->operations->seek(stream->fildes, offset, whence) >= 0) {
            stream->at_end = false;
            result = 0;
        }
    } else {
        // What the stream had could not be written.
    }
    msection_leave(&stream->lock);

    return result;
}

/**
 * @funcname fseek
 *
 * @description
 * Sets the position of a stream (C standard, POSIX), as fseeko() does: a long
 * has as many bits as an off_t.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @row{offset, long, [in] The offset.}
 * @row{whence, int, [in] What it counts from: SEEK_SET, SEEK_CUR or SEEK_END.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FSEEK_FSEEK_01}: @p fseek() shall do and return the same
 *   as @p fseeko() with the same arguments.
 *   @traced_from{SRQ_LIBC_STDIO_039, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FSEEK_FSEEK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FSEEK_FSEEK_01}: @p fseek() shall call @p fseeko() once
 *   with @p{stream}, @p offset and @p{whence}, and return its result.
 *   @traced_from{HLRQ_LIBC_FSEEK_FSEEK_01}
 *
 * @design
 * 1. Return @p{fseeko(stream, offset, whence)}.
 *    @llrref{LLRQ_LIBC_FSEEK_FSEEK_01}
 *
 * @calls
 * - fseeko()
 */
int fseek(FILE *stream, long offset, int whence)
{
    return fseeko(stream, offset, whence);
}
