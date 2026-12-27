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
 * Modified by Kirill Brazhnikov, 2026-12-10: the steps of the design use
 * the phrases of README.md ("is greater than or equal to", "is less than
 * or equal to", "and return its result").
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * memmem() of libc: finds a sequence of bytes in an area of memory.
 */

/**
 * @file
 * memmem() of libc.
 */

#include <string.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memmem() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */

/**
 * @funcname memmem
 *
 * @description
 * Finds the first occurrence of a sequence of bytes in an area of memory
 * (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{haystack, const void *, [in] The memory to search.}
 * @row{haystacklen, size_t, [in] The number of bytes at haystack.}
 * @row{needle, const void *, [in] The bytes to find.}
 * @row{needlelen, size_t, [in] The number of bytes at needle.}
 * @endtable
 *
 * @return A pointer to the first byte of the first occurrence of needle in
 * haystack, haystack if needlelen is 0, or NULL if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{h, const unsigned char *, The memory to search, as bytes}
 * @row{nd, const unsigned char *, The bytes to find}
 * @row{found, const unsigned char *, The first occurrence}
 * @row{i, size_t, The offset in haystack}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MEMMEM_MEMMEM_01}: If @p needlelen is 0, @p memmem() shall
 *   return @p haystack.
 *   @traced_from{SRQ_LIBC_STRING_004}
 *   @traces_to{LLRQ_LIBC_MEMMEM_MEMMEM_01}
 * - @hlrid{HLRQ_LIBC_MEMMEM_MEMMEM_02}: If @p needlelen is not 0 and the
 *   @p needlelen bytes at @p needle occur among the first @p haystacklen bytes
 *   at @p haystack, @p memmem() shall return a pointer to the first byte of
 *   their first occurrence.
 *   @traced_from{SRQ_LIBC_STRING_004}
 *   @traces_to{LLRQ_LIBC_MEMMEM_MEMMEM_02}
 * - @hlrid{HLRQ_LIBC_MEMMEM_MEMMEM_03}: If @p needlelen is not 0 and the
 *   @p needlelen bytes at @p needle don't occur among the first @p haystacklen
 *   bytes at @p haystack, @p needlelen being greater than @p haystacklen
 *   included, @p memmem() shall return @p NULL.
 *   @traced_from{SRQ_LIBC_STRING_004}
 *   @traces_to{LLRQ_LIBC_MEMMEM_MEMMEM_03, LLRQ_LIBC_MEMMEM_MEMMEM_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MEMMEM_MEMMEM_01}: If @p needlelen is 0, @p memmem() shall
 *   return @p haystack without calling @p memcmp().
 *   @traced_from{HLRQ_LIBC_MEMMEM_MEMMEM_01}
 * - @llrid{LLRQ_LIBC_MEMMEM_MEMMEM_02}: If @p needlelen is not 0 and is not
 *   greater than @p haystacklen, @p memmem() shall call @p memcmp() with the
 *   address of each byte at @p haystack, from offset 0 to @p haystacklen minus
 *   @p needlelen, @p needle and @p needlelen, until a call returns 0, and
 *   return the address of the byte of that call.
 *   @traced_from{HLRQ_LIBC_MEMMEM_MEMMEM_02}
 * - @llrid{LLRQ_LIBC_MEMMEM_MEMMEM_03}: If @p needlelen is not 0 and is not
 *   greater than @p haystacklen, and no call of @p memcmp() returns 0,
 *   @p memmem() shall return @p NULL.
 *   @traced_from{HLRQ_LIBC_MEMMEM_MEMMEM_03}
 * - @llrid{LLRQ_LIBC_MEMMEM_MEMMEM_04}: If @p needlelen is not 0 and is greater
 *   than @p haystacklen, @p memmem() shall return @p NULL without calling
 *   @p memcmp().
 *   @traced_from{HLRQ_LIBC_MEMMEM_MEMMEM_03}
 *
 * @design
 * 1. Set @p h to @p{(const unsigned char *)haystack}.
 *    @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_01}, @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_02}
 * 2. Set @p nd to @p{(const unsigned char *)needle}.
 *    @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_02}
 * 3. Set @p found to @p NULL. @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_03},
 *    @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_04}
 * 4. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_02}
 * 5. If @p needlelen is equal to @p{0U}: @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_01}
 *    1. Set @p found to @p h.
 * 6. Otherwise: @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_02},
 *    @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_03}, @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_04}
 *    1. If @p needlelen is less than or equal to @p haystacklen:
 *       @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_02},
 *       @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_03}
 *       1. While @p found is @p NULL and @p i is less than or equal to
 *          @p{haystacklen - needlelen}:
 *          1. If the result of @p memcmp() with the arguments @p{&h[i]}, @p nd
 *             and @p needlelen is 0: @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_02}
 *             1. Set @p found to @p{&h[i]}.
 *          2. Otherwise: @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_03}
 *             1. Increment @p i.
 * 7. Return @p found, as @p{void *}. @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_01},
 *    @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_02}, @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_03},
 *    @llrref{LLRQ_LIBC_MEMMEM_MEMMEM_04}
 *
 * @calls
 * - memcmp()
 */
void *memmem(const void *haystack, size_t haystacklen,
             const void *needle, size_t needlelen)
{
    const unsigned char *h = (const unsigned char *) haystack;
    const unsigned char *nd = (const unsigned char *) needle;
    const unsigned char *found = NULL;
    size_t i = 0U;

    if (needlelen == 0U) {
        found = h;
    } else {
        if (needlelen <= haystacklen) {
            while ((found == NULL) && (i <= (haystacklen - needlelen))) {
                if (memcmp(&h[i], nd, needlelen) == 0) {
                    found = &h[i];
                } else {
                    i++;
                }
            }
        }
    }
    /*
     * MISRA C:2025 Rule 11.8 deviation: the standard memmem() returns a
     * pointer to void into the memory it gets as a pointer to const.
     */
    return (void *) found;
}
