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

// ftell() and ftello() of libc.

/**
 * @file
 * ftell() and ftello().
 */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <sys/types.h>
#include <msection.h>
#include "stream.h"

/**
 * @funcname ftello
 *
 * @description
 * Tells the position of a stream (POSIX): where its next byte is read or
 * written. Nothing is written for that.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in] The stream; its critical section is used.}
 * @endtable
 *
 * @return The position in bytes from the start of the file, or -1 with the
 *         error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{whence, int, What the place counts from}
 * @row{place, off_t, The place}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FTELL_FTELLO_01}: If @p stream has a file, and its
 *   position can be counted, @p ftello() shall return it: where the next byte
 *   comes from or goes to, with regard to what has been read ahead and what is
 *   not written yet.
 *   @traced_from{SRQ_LIBC_STDIO_026, SRQ_LIBC_STDIO_040}
 *   @traces_to{LLRQ_LIBC_FTELL_FTELLO_01, LLRQ_LIBC_FTELL_FTELLO_03,
 *     LLRQ_LIBC_FTELL_FTELLO_06}
 * - @hlrid{HLRQ_LIBC_FTELL_FTELLO_02}: If @p stream only writes at the end of
 *   its file, and has bytes that are not written yet, @p ftello() shall return
 *   where these bytes end then.
 *   @traced_from{SRQ_LIBC_STDIO_040, SRQ_LIBC_STDIO_044}
 *   @traces_to{LLRQ_LIBC_FTELL_FTELLO_02, LLRQ_LIBC_FTELL_FTELLO_03}
 * - @hlrid{HLRQ_LIBC_FTELL_FTELLO_03}: If @p stream is the console, or its
 *   descriptor is not open, @p ftello() shall set @p errno to @p{ESPIPE} or
 *   @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_040, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTELL_FTELLO_01, LLRQ_LIBC_FTELL_FTELLO_05}
 * - @hlrid{HLRQ_LIBC_FTELL_FTELLO_04}: If the position is too large for an
 *   @p{off_t}, @p ftello() shall set @p errno to @p{EOVERFLOW} and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_040, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTELL_FTELLO_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FTELL_FTELLO_01}: If @p appends of @p stream is false or
 *   @p unwritten is 0, @p ftello() shall call @p seek() of its @p operations
 *   once with its @p{fildes}, 0 and @p{SEEK_CUR}.
 *   @traced_from{HLRQ_LIBC_FTELL_FTELLO_01, HLRQ_LIBC_FTELL_FTELLO_03}
 * - @llrid{LLRQ_LIBC_FTELL_FTELLO_02}: If @p appends is true and @p unwritten
 *   is greater than 0, @p ftello() shall call @p seek() once with @p{fildes}, 0
 *   and @p{SEEK_END}.
 *   @traced_from{HLRQ_LIBC_FTELL_FTELLO_02}
 * - @llrid{LLRQ_LIBC_FTELL_FTELLO_03}: If the result is not negative, and
 *   @p unwritten is not greater than @p{LLONG_MAX} less the result, @p ftello()
 *   shall return the sum of both less @p{unread}.
 *   @traced_from{HLRQ_LIBC_FTELL_FTELLO_01, HLRQ_LIBC_FTELL_FTELLO_02}
 * - @llrid{LLRQ_LIBC_FTELL_FTELLO_04}: If the result is not negative, and
 *   @p unwritten is greater than @p{LLONG_MAX} less the result, @p ftello()
 *   shall set @p errno to @p{EOVERFLOW} and return -1.
 *   @traced_from{HLRQ_LIBC_FTELL_FTELLO_04}
 * - @llrid{LLRQ_LIBC_FTELL_FTELLO_05}: If the result is negative, @p ftello()
 *   shall return it.
 *   @traced_from{HLRQ_LIBC_FTELL_FTELLO_03}
 * - @llrid{LLRQ_LIBC_FTELL_FTELLO_06}: @p ftello() shall do all this in the
 *   critical section @p lock of @p stream.
 *   @traced_from{HLRQ_LIBC_FTELL_FTELLO_01}
 *
 * @design
 * 1. Set @p whence to @p{SEEK_CUR}. @llrref{LLRQ_LIBC_FTELL_FTELLO_01}
 * 2. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FTELL_FTELLO_06}
 * 3. If @p{stream->appends} is true and @p{stream->unwritten} is greater than
 *    @p{0U}: @llrref{LLRQ_LIBC_FTELL_FTELLO_02}
 *    1. Set @p whence to @p{SEEK_END}.
 * 4. Call @p{stream->operations->seek()} with the arguments @p{stream->fildes},
 *    @p 0 and @p{whence}, and store the result in @p place.
 *    @llrref{LLRQ_LIBC_FTELL_FTELLO_01}, @llrref{LLRQ_LIBC_FTELL_FTELLO_02}
 * 5. If @p place is greater than or equal to @p{0}:
 *    @llrref{LLRQ_LIBC_FTELL_FTELLO_03}, @llrref{LLRQ_LIBC_FTELL_FTELLO_04},
 *    @llrref{LLRQ_LIBC_FTELL_FTELLO_05}
 *    1. If @p{(off_t) stream->unwritten} is greater than
 *       @p{((off_t) LLONG_MAX - place)}: @llrref{LLRQ_LIBC_FTELL_FTELLO_04}
 *       1. Set @p errno to @p{EOVERFLOW}.
 *       2. Set @p place to @p{-1}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_FTELL_FTELLO_03}
 *       1. Add @p{(off_t) stream->unwritten} to @p place.
 *       2. Subtract @p{(off_t) stream->unread} from @p place.
 * 6. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_FTELL_FTELLO_06}
 * 7. Return @p place. @llrref{LLRQ_LIBC_FTELL_FTELLO_03},
 *    @llrref{LLRQ_LIBC_FTELL_FTELLO_04}, @llrref{LLRQ_LIBC_FTELL_FTELLO_05}
 *
 * @calls
 * - msection_enter()
 * - stream->operations->seek() (indirect)
 * - `__errno_location()`
 * - msection_leave()
 */
off_t ftello(FILE *stream)
{
    int whence = SEEK_CUR;
    off_t place;

    msection_enter(&stream->lock);
    if (stream->appends && (stream->unwritten > 0U)) {
        // The bytes in the buffer are going to the end of the file.
        whence = SEEK_END;
    }
    place = stream->operations->seek(stream->fildes, 0, whence);
    if (place >= 0) {
        if ((off_t) stream->unwritten > ((off_t) LLONG_MAX - place)) {
            errno = EOVERFLOW;
            place = -1;
        } else {
            place += (off_t) stream->unwritten;
            place -= (off_t) stream->unread;
        }
    }
    msection_leave(&stream->lock);

    return place;
}

/**
 * @funcname ftell
 *
 * @description
 * Tells the position of a stream (C standard, POSIX), as ftello() does: a long
 * has as many bits as an off_t.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in] The stream; its critical section is used.}
 * @endtable
 *
 * @return The position in bytes from the start of the file, or -1 with the
 *         error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FTELL_FTELL_01}: @p ftell() shall return the same as
 *   @p ftello() for @p stream.
 *   @traced_from{SRQ_LIBC_STDIO_040, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FTELL_FTELL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FTELL_FTELL_01}: @p ftell() shall call @p ftello() once
 *   with @p stream and return its result, converted to @p{long}.
 *   @traced_from{HLRQ_LIBC_FTELL_FTELL_01}
 *
 * @design
 * 1. Return @p{(long) ftello(stream)}. @llrref{LLRQ_LIBC_FTELL_FTELL_01}
 *
 * @calls
 * - ftello()
 */
long ftell(FILE *stream)
{
    return (long) ftello(stream);
}
