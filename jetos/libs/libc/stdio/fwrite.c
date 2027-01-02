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
 * Modified by Kirill Brazhnikov, 2027-01-02: the bytes go into the buffer in
 * blocks. After an error, fwrite() tells how many objects are in the file. More
 * bytes than a size_t can count are an error (EINVAL).
 */

/*
 * fwrite() of libc: objects written to a stream.
 */

/**
 * @file
 * fwrite() of libc.
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements fwrite() of libc.
 */

/**
 * @funcname fwrite
 *
 * @description
 * Writes objects to a stream (C standard, POSIX.1-2024), as one call that holds
 * the lock of the stream.
 *
 * @params
 * @table
 * @row{ptr, const void *, [in] The objects.}
 * @row{size, size_t, [in] The size of an object, in bytes.}
 * @row{nitems, size_t, [in] The number of objects.}
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return The number of objects that are whole in the file or in the buffer.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, size_t, The number of these objects}
 * @row{done, size_t, How many bytes the stream has taken}
 * @row{lost, size_t, How many of them the end of the call has lost}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FWRITE_FWRITE_01}: If @p size or @p nitems is 0,
 *   @p fwrite() shall return 0, leaving @p stream as it is.
 *   @traced_from{SRQ_LIBC_STDIO_015}
 *   @traces_to{LLRQ_LIBC_FWRITE_FWRITE_01}
 * - @hlrid{HLRQ_LIBC_FWRITE_FWRITE_02}: If @p stream is open for writing, and
 *   no write fails, @p fwrite() shall write the @p size times @p nitems bytes
 *   at @p ptr to @p stream, in their order, holding the lock of @p stream for
 *   the whole call, and return @p nitems.
 *   @traced_from{SRQ_LIBC_STDIO_015, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_FWRITE_FWRITE_02, LLRQ_LIBC_FWRITE_FWRITE_04,
 *     LLRQ_LIBC_FWRITE_FWRITE_05}
 * - @hlrid{HLRQ_LIBC_FWRITE_FWRITE_03}: If its file or the console does not
 *   take all bytes that are to be written, @p fwrite() shall write no more
 *   bytes and return how many of these objects are whole in the file: the error
 *   indicator of @p stream is set, and the error number is in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_015, SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_045,
 *     SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FWRITE_FWRITE_02, LLRQ_LIBC_FWRITE_FWRITE_04,
 *     LLRQ_LIBC_FWRITE_FWRITE_05}
 * - @hlrid{HLRQ_LIBC_FWRITE_FWRITE_04}: If @p stream is not open for writing,
 *   @p fwrite() shall set its error indicator, set @p errno to @p{EBADF} and
 *   return 0.
 *   @traced_from{SRQ_LIBC_STDIO_015, SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_024,
 *     SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FWRITE_FWRITE_02, LLRQ_LIBC_FWRITE_FWRITE_04,
 *     LLRQ_LIBC_FWRITE_FWRITE_05}
 * - @hlrid{HLRQ_LIBC_FWRITE_FWRITE_05}: If @p size and @p nitems give more
 *   bytes than a @p{size_t} can count, @p fwrite() shall set the error
 *   indicator of @p{stream}, set @p errno to @p{EINVAL} and return 0 without
 *   writing them.
 *   @traced_from{SRQ_LIBC_STDIO_015, SRQ_LIBC_STDIO_020, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FWRITE_FWRITE_03, LLRQ_LIBC_FWRITE_FWRITE_04,
 *     LLRQ_LIBC_FWRITE_FWRITE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_01}: If @p size or @p nitems is 0,
 *   @p fwrite() shall return 0 without calling any function.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_01}
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_02}: If @p size and @p nitems are not 0, and
 *   @p nitems is not greater than @p{SIZE_MAX} divided by @p{size}, @p fwrite()
 *   shall call @p{__libc_stream_write()} once with @p{stream}, @p ptr and the
 *   product of both.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_02, HLRQ_LIBC_FWRITE_FWRITE_03,
 *     HLRQ_LIBC_FWRITE_FWRITE_04}
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_03}: If they are not 0, and @p nitems is
 *   greater than @p{SIZE_MAX} divided by @p{size}, @p fwrite() shall set
 *   @p error of @p stream to @p true and @p errno to @p{EINVAL} without calling
 *   @p{__libc_stream_write()}.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_05}
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_04}: If they are not 0, @p fwrite() shall
 *   call @p msection_enter() once with the lock of @p stream at first, and
 *   @p{__libc_stream_end()} once with @p stream at last.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_02, HLRQ_LIBC_FWRITE_FWRITE_03,
 *     HLRQ_LIBC_FWRITE_FWRITE_04, HLRQ_LIBC_FWRITE_FWRITE_05}
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_05}: If they are not 0, @p fwrite() shall
 *   return the result of @p{__libc_stream_write()}, or 0 if it has not called
 *   it, less that of @p{__libc_stream_end()}, divided by @p size.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_02, HLRQ_LIBC_FWRITE_FWRITE_03,
 *     HLRQ_LIBC_FWRITE_FWRITE_04, HLRQ_LIBC_FWRITE_FWRITE_05}
 *
 * @design
 * 1. Set @p count to @p{0U}. @llrref{LLRQ_LIBC_FWRITE_FWRITE_01}
 * 2. Set @p done to @p{0U}. @llrref{LLRQ_LIBC_FWRITE_FWRITE_05}
 * 3. If @p size is greater than @p{0U} and @p nitems is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_FWRITE_FWRITE_01}, @llrref{LLRQ_LIBC_FWRITE_FWRITE_02},
 *    @llrref{LLRQ_LIBC_FWRITE_FWRITE_03}, @llrref{LLRQ_LIBC_FWRITE_FWRITE_04},
 *    @llrref{LLRQ_LIBC_FWRITE_FWRITE_05}
 *    1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *       @llrref{LLRQ_LIBC_FWRITE_FWRITE_04}
 *    2. If @p nitems is greater than @p{(SIZE_MAX / size)}:
 *       @llrref{LLRQ_LIBC_FWRITE_FWRITE_03}
 *       1. Set @p{stream->error} to @p{true}.
 *       2. Set @p errno to @p{EINVAL}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_FWRITE_FWRITE_02}
 *       1. Set @p done to @p{__libc_stream_write(stream, ptr, size * nitems)}.
 *    4. Call @p{__libc_stream_end()} with the argument @p{stream}, and store
 *       the result in @p lost. @llrref{LLRQ_LIBC_FWRITE_FWRITE_04}
 *    5. Set @p count to @p{(done - lost) / size}.
 *       @llrref{LLRQ_LIBC_FWRITE_FWRITE_05}
 * 4. Return @p count. @llrref{LLRQ_LIBC_FWRITE_FWRITE_01},
 *    @llrref{LLRQ_LIBC_FWRITE_FWRITE_05}
 *
 * @calls
 * - msection_enter()
 * - `__errno_location()`
 * - `__libc_stream_write()`
 * - `__libc_stream_end()`
 */
/*
 * MISRA C:2025 Rule 11.5 deviation: the objects that fwrite() writes are given
 * as a pointer to void, and go into the buffer as chars.
 */
size_t fwrite(const void *ptr, size_t size, size_t nitems, FILE *stream)
{
    size_t count = 0U;
    size_t done = 0U;
    size_t lost;

    if ((size > 0U) && (nitems > 0U)) {
        msection_enter(&stream->lock);
        if (nitems > (SIZE_MAX / size)) {
            /* No array is so large. */
            stream->error = true;
            errno = EINVAL;
        } else {
            done = __libc_stream_write(stream, ptr, size * nitems);
        }
        lost = __libc_stream_end(stream);
        count = (done - lost) / size;
    }

    return count;
}
