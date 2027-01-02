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

// fread() of libc.

/**
 * @file
 * fread().
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <msection.h>
#include "stream.h"

/**
 * @funcname fread
 *
 * @description
 * Reads objects from a stream (C standard, POSIX), as one call that other
 * threads cannot interrupt.
 *
 * @params
 * @table
 * @row{ptr, void *, [out] The array for the objects.}
 * @row{size, size_t, [in] The size of an object, in bytes.}
 * @row{nitems, size_t, [in] The number of objects.}
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return How many whole objects were read: fewer than nitems only at the end
 *         of the file or after an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, size_t, The number of objects}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FREAD_FREAD_01}: If @p size or @p nitems is 0, @p fread()
 *   shall return 0 and leave the array and @p stream as they are.
 *   @traced_from{SRQ_LIBC_STDIO_038}
 *   @traces_to{LLRQ_LIBC_FREAD_FREAD_01}
 * - @hlrid{HLRQ_LIBC_FREAD_FREAD_02}: If @p stream has so many bytes,
 *   @p fread() shall store @p nitems objects of @p size bytes at @p ptr and
 *   return @p nitems.
 *   @traced_from{SRQ_LIBC_STDIO_026, SRQ_LIBC_STDIO_038}
 *   @traces_to{LLRQ_LIBC_FREAD_FREAD_02, LLRQ_LIBC_FREAD_FREAD_04}
 * - @hlrid{HLRQ_LIBC_FREAD_FREAD_03}: If the file ends before, @p fread() shall
 *   store the bytes that are there, set the end-of-file indicator of @p stream
 *   and return the number of whole objects.
 *   @traced_from{SRQ_LIBC_STDIO_021, SRQ_LIBC_STDIO_038}
 *   @traces_to{LLRQ_LIBC_FREAD_FREAD_02, LLRQ_LIBC_FREAD_FREAD_04}
 * - @hlrid{HLRQ_LIBC_FREAD_FREAD_04}: If @p stream is not open for reading, or
 *   its file cannot be read, @p fread() shall set the error indicator of
 *   @p{stream}, set @p errno to the error number, @p{EBADF} in the first case,
 *   and return the number of whole objects that it has read.
 *   @traced_from{SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_038, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FREAD_FREAD_02, LLRQ_LIBC_FREAD_FREAD_04}
 * - @hlrid{HLRQ_LIBC_FREAD_FREAD_05}: If @p size and @p nitems give more bytes
 *   than a @p{size_t} can count, @p fread() shall set the error indicator of
 *   @p{stream}, set @p errno to @p{EINVAL} and return 0 without reading.
 *   @traced_from{SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_038, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FREAD_FREAD_03, LLRQ_LIBC_FREAD_FREAD_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FREAD_FREAD_01}: If @p size or @p nitems is 0, @p fread()
 *   shall return 0 without calling a function.
 *   @traced_from{HLRQ_LIBC_FREAD_FREAD_01}
 * - @llrid{LLRQ_LIBC_FREAD_FREAD_02}: If neither is 0, and @p nitems is not
 *   greater than @p{SIZE_MAX} divided by @p{size}, @p fread() shall call
 *   @p{__libc_stream_read()} once with @p{stream}, @p ptr and the product of
 *   both, and return its result divided by @p size.
 *   @traced_from{HLRQ_LIBC_FREAD_FREAD_02, HLRQ_LIBC_FREAD_FREAD_03,
 *     HLRQ_LIBC_FREAD_FREAD_04}
 * - @llrid{LLRQ_LIBC_FREAD_FREAD_03}: If neither is 0, and @p nitems is greater
 *   than @p{SIZE_MAX} divided by @p{size}, @p fread() shall set @p error of
 *   @p stream to true and @p errno to @p{EINVAL}, and return 0.
 *   @traced_from{HLRQ_LIBC_FREAD_FREAD_05}
 * - @llrid{LLRQ_LIBC_FREAD_FREAD_04}: If neither is 0, @p fread() shall use
 *   @p stream in its critical section @p{lock}.
 *   @traced_from{HLRQ_LIBC_FREAD_FREAD_02, HLRQ_LIBC_FREAD_FREAD_03,
 *     HLRQ_LIBC_FREAD_FREAD_04, HLRQ_LIBC_FREAD_FREAD_05}
 *
 * @design
 * 1. Set @p count to @p{0U}. @llrref{LLRQ_LIBC_FREAD_FREAD_01},
 *    @llrref{LLRQ_LIBC_FREAD_FREAD_03}
 * 2. If @p size is greater than @p{0U} and @p nitems is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_FREAD_FREAD_01}, @llrref{LLRQ_LIBC_FREAD_FREAD_02},
 *    @llrref{LLRQ_LIBC_FREAD_FREAD_03}, @llrref{LLRQ_LIBC_FREAD_FREAD_04}
 *    1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *       @llrref{LLRQ_LIBC_FREAD_FREAD_04}
 *    2. If @p nitems is greater than @p{(SIZE_MAX / size)}:
 *       @llrref{LLRQ_LIBC_FREAD_FREAD_03}
 *       1. Set @p{stream->error} to @p{true}.
 *       2. Set @p errno to @p{EINVAL}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_FREAD_FREAD_02}
 *       1. Set @p count to
 *          @p{__libc_stream_read(stream, ptr, size * nitems) / size}.
 *    4. Call @p msection_leave() with the argument @p{&stream->lock}.
 *       @llrref{LLRQ_LIBC_FREAD_FREAD_04}
 * 3. Return @p count. @llrref{LLRQ_LIBC_FREAD_FREAD_01},
 *    @llrref{LLRQ_LIBC_FREAD_FREAD_02}, @llrref{LLRQ_LIBC_FREAD_FREAD_03}
 *
 * @calls
 * - msection_enter()
 * - `__errno_location()`
 * - `__libc_stream_read()`
 * - msection_leave()
 */
/*
	MISRA C:2025 Rule 11.5 deviation: the array for the objects that fread()
	reads is given as a pointer to void, and gets them as chars.
*/
size_t fread(void *ptr, size_t size, size_t nitems, FILE *stream)
{
    size_t count = 0U;

    if ((size > 0U) && (nitems > 0U)) {
        msection_enter(&stream->lock);
        if (nitems > (SIZE_MAX / size)) {
            // No array is so large.
            stream->error = true;
            errno = EINVAL;
        } else {
            count = __libc_stream_read(stream, ptr, size * nitems) / size;
        }
        msection_leave(&stream->lock);
    }

    return count;
}
