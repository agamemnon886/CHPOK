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
 * fwrite() of libc: objects written to a stream, byte by byte.
 */

/**
 * @file
 * fwrite() of libc.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements fwrite() of libc.
 */

/**
 * @funcname fwrite
 *
 * @description
 * Writes objects to a stream, byte by byte (C standard, POSIX.1-2024), as one
 * call that holds the lock of the stream.
 *
 * @params
 * @table
 * @row{ptr, const void *, [in] The objects.}
 * @row{size, size_t, [in] The size of an object, in bytes.}
 * @row{nitems, size_t, [in] The number of objects.}
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @return The number of objects written whole.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bytes, const uint8_t *, The bytes of the objects}
 * @row{count, size_t, The number of objects written whole}
 * @row{k, size_t, The index of the next byte}
 * @row{i, size_t, The index of a byte in its object}
 * @row{ok, bool, Whether the bytes are written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FWRITE_FWRITE_01}: If @p size or @p nitems is 0,
 *   @p fwrite() shall return 0, leaving @p stream as it is.
 *   @traced_from{SRQ_LIBC_STDIO_015}
 *   @traces_to{LLRQ_LIBC_FWRITE_FWRITE_01}
 * - @hlrid{HLRQ_LIBC_FWRITE_FWRITE_02}: If @p size and @p nitems are not 0 and
 *   @p stream accepts every byte, @p fwrite() shall write the @p size times
 *   @p nitems bytes at @p ptr to @p stream, in their order, holding the lock of
 *   @p stream for the whole call, and return @p nitems.
 *   @traced_from{SRQ_LIBC_STDIO_015, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_FWRITE_FWRITE_02, LLRQ_LIBC_FWRITE_FWRITE_03,
 *     LLRQ_LIBC_FWRITE_FWRITE_04, LLRQ_LIBC_FWRITE_FWRITE_05}
 * - @hlrid{HLRQ_LIBC_FWRITE_FWRITE_03}: If @p stream refuses a byte,
 *   @p fwrite() shall write no byte after it, set the error indicator of
 *   @p stream and @p errno to @p{EBADF} for a stream that is not an output
 *   stream (@p{stdin}), @p{EIO} if the console refuses the bytes, and return
 *   the number of objects written whole before it.
 *   @traced_from{SRQ_LIBC_STDIO_015, SRQ_LIBC_STDIO_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FWRITE_FWRITE_02, LLRQ_LIBC_FWRITE_FWRITE_03,
 *     LLRQ_LIBC_FWRITE_FWRITE_04, LLRQ_LIBC_FWRITE_FWRITE_05}
 * - @hlrid{HLRQ_LIBC_FWRITE_FWRITE_04}: If the flush of an unbuffered @p stream
 *   at the end of the call fails, @p fwrite() shall set the error indicator of
 *   @p stream and @p errno to @p{EIO}, and return the number of objects that it
 *   put in the buffer of @p stream.
 *   @traced_from{SRQ_LIBC_STDIO_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FWRITE_FWRITE_02, LLRQ_LIBC_FWRITE_FWRITE_04,
 *     LLRQ_LIBC_FWRITE_FWRITE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_01}: If @p size or @p nitems is 0,
 *   @p fwrite() shall return 0 without calling any function.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_01}
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_02}: If @p size and @p nitems are not 0,
 *   @p fwrite() shall call @p msection_enter() once with the lock of @p stream,
 *   and @p{__libc_stream_put()} once with @p stream and each byte at @p ptr, in
 *   their order, while the calls return @p true and fewer than @p nitems
 *   objects are written.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_02, HLRQ_LIBC_FWRITE_FWRITE_03,
 *     HLRQ_LIBC_FWRITE_FWRITE_04}
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_03}: @p fwrite() shall count an object as
 *   written when @p{__libc_stream_put()} returned @p true for its last byte.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_02, HLRQ_LIBC_FWRITE_FWRITE_03}
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_04}: If @p size and @p nitems are not 0,
 *   @p fwrite() shall then call @p{__libc_stream_end()} once with @p stream,
 *   ignoring its result.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_02, HLRQ_LIBC_FWRITE_FWRITE_03,
 *     HLRQ_LIBC_FWRITE_FWRITE_04}
 * - @llrid{LLRQ_LIBC_FWRITE_FWRITE_05}: If @p size and @p nitems are not 0,
 *   @p fwrite() shall return the number of objects counted.
 *   @traced_from{HLRQ_LIBC_FWRITE_FWRITE_02, HLRQ_LIBC_FWRITE_FWRITE_03,
 *     HLRQ_LIBC_FWRITE_FWRITE_04}
 *
 * @design
 * 1. Set @p bytes to @p ptr. @llrref{LLRQ_LIBC_FWRITE_FWRITE_02}
 * 2. Set @p count to @p{0U}. @llrref{LLRQ_LIBC_FWRITE_FWRITE_01},
 *    @llrref{LLRQ_LIBC_FWRITE_FWRITE_03}
 * 3. Set @p k to @p{0U}. @llrref{LLRQ_LIBC_FWRITE_FWRITE_02}
 * 4. Set @p ok to @p true. @llrref{LLRQ_LIBC_FWRITE_FWRITE_02}
 * 5. If @p size is greater than @p{0U} and @p nitems is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_FWRITE_FWRITE_02}, @llrref{LLRQ_LIBC_FWRITE_FWRITE_03},
 *    @llrref{LLRQ_LIBC_FWRITE_FWRITE_04}
 *    1. Call @p msection_enter() with the argument @p{&stream->lock}.
 *       @llrref{LLRQ_LIBC_FWRITE_FWRITE_02}
 *    2. While @p ok is @p true and @p count is less than @p nitems:
 *       @llrref{LLRQ_LIBC_FWRITE_FWRITE_02},
 *       @llrref{LLRQ_LIBC_FWRITE_FWRITE_03}
 *       1. Set @p i to @p{0U}.
 *       2. While @p ok is @p true and @p i is less than @p size:
 *          @llrref{LLRQ_LIBC_FWRITE_FWRITE_02}
 *          1. Call @p{__libc_stream_put()} with the arguments @p stream and
 *             @p{(char)bytes[k]}, and store the result in @p ok.
 *          2. Increment @p k.
 *          3. Increment @p i.
 *       3. If @p ok is @p true: @llrref{LLRQ_LIBC_FWRITE_FWRITE_03}
 *          1. Increment @p count.
 *    3. Call @p{__libc_stream_end()} with the argument @p stream, and discard
 *       the result. @llrref{LLRQ_LIBC_FWRITE_FWRITE_04}
 * 6. Return @p count. @llrref{LLRQ_LIBC_FWRITE_FWRITE_01},
 *    @llrref{LLRQ_LIBC_FWRITE_FWRITE_05}
 *
 * @calls
 * - msection_enter()
 * - `__libc_stream_put()`
 * - `__libc_stream_end()`
 */
/*
 * MISRA C:2025 Rule 11.5 deviation: fwrite() writes the bytes of the
 * objects that its argument ptr, a pointer to void, points to, as uint8_t.
 */
size_t fwrite(const void *ptr, size_t size, size_t nitems, FILE *stream)
{
    const uint8_t *bytes = ptr;
    size_t count = 0U;
    size_t k = 0U;
    size_t i;
    bool ok = true;

    if ((size > 0U) && (nitems > 0U)) {
        msection_enter(&stream->lock);
        while (ok && (count < nitems)) {
            i = 0U;
            while (ok && (i < size)) {
                ok = __libc_stream_put(stream, (char) bytes[k]);
                k++;
                i++;
            }
            if (ok) {
                count++;
            }
        }
        (void) __libc_stream_end(stream);
    }
    return count;
}
