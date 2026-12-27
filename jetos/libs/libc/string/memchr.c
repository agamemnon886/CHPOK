/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; U suffixes for unsigned constants; an index
 * loop; deviations are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: the requirements and the design
 * links of memchr().
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * memchr() of libc.
 */

#include <string.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memchr() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */

/**
 * @funcname memchr
 *
 * @description
 * Finds a byte in an area of memory (C standard).
 *
 * @params
 * @table
 * @row{s, const void *, [in] The memory.}
 * @row{c, int, [in] The byte to find (converted to unsigned char).}
 * @row{n, size_t, [in] The number of bytes to search.}
 * @endtable
 *
 * @return A pointer to the first byte equal to c, or NULL if there is none
 * among the first n bytes.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mem, const unsigned char *, The memory, as bytes}
 * @row{ch, const unsigned char, The byte to find}
 * @row{i, size_t, The offset of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MEMCHR_MEMCHR_01}: If one of the first @p n bytes at @p s
 *   is equal to @p c converted to @p{unsigned char}, @p memchr() shall return a
 *   pointer to the first such byte.
 *   @traced_from{SRQ_LIBC_STRING_001}
 *   @traces_to{LLRQ_LIBC_MEMCHR_MEMCHR_01, LLRQ_LIBC_MEMCHR_MEMCHR_02}
 * - @hlrid{HLRQ_LIBC_MEMCHR_MEMCHR_02}: If none of the first @p n bytes at @p s
 *   is equal to @p c converted to @p{unsigned char}, @p n being 0 included,
 *   @p memchr() shall return @p NULL.
 *   @traced_from{SRQ_LIBC_STRING_001}
 *   @traces_to{LLRQ_LIBC_MEMCHR_MEMCHR_01, LLRQ_LIBC_MEMCHR_MEMCHR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MEMCHR_MEMCHR_01}: @p memchr() shall compare the bytes at
 *   @p s, from the first, with @p c converted to @p{unsigned char}, until a
 *   byte is equal to it or @p n bytes are compared.
 *   @traced_from{HLRQ_LIBC_MEMCHR_MEMCHR_01, HLRQ_LIBC_MEMCHR_MEMCHR_02}
 * - @llrid{LLRQ_LIBC_MEMCHR_MEMCHR_02}: If a byte that @p memchr() compares is
 *   equal to @p c converted to @p{unsigned char}, @p memchr() shall return its
 *   address.
 *   @traced_from{HLRQ_LIBC_MEMCHR_MEMCHR_01}
 * - @llrid{LLRQ_LIBC_MEMCHR_MEMCHR_03}: If @p n bytes are compared and none is
 *   equal to @p c converted to @p{unsigned char}, @p memchr() shall return
 *   @p NULL.
 *   @traced_from{HLRQ_LIBC_MEMCHR_MEMCHR_02}
 *
 * @design
 * 1. Set @p mem to @p{(const unsigned char *)s}.
 *    @llrref{LLRQ_LIBC_MEMCHR_MEMCHR_01}
 * 2. Set @p ch to @p{(unsigned char)c}. @llrref{LLRQ_LIBC_MEMCHR_MEMCHR_01}
 * 3. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_MEMCHR_MEMCHR_01}
 * 4. While @p i is less than @p n and @p{mem[i]} is not equal to @p ch:
 *    @llrref{LLRQ_LIBC_MEMCHR_MEMCHR_01}
 *    1. Increment @p i.
 * 5. If @p i is less than @p n: @llrref{LLRQ_LIBC_MEMCHR_MEMCHR_02}
 *    1. Return the address of @p{mem[i]}, as @p{void *}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_MEMCHR_MEMCHR_03}
 *    1. Return @p NULL.
 *
 * @calls
 * None.
 */
void *memchr(const void *s, int c, size_t n)
{
    const unsigned char *mem = (const unsigned char *) s;
    const unsigned char ch = (unsigned char) c;
    size_t i = 0U;

    while ((i < n) && (mem[i] != ch)) {
        i++;
    }
    if (i < n) {
        /*
         * MISRA C:2025 Rule 11.8 deviation: the standard memchr() returns a
         * pointer to void into the memory it gets as a pointer to const.
         */
        return (void *) &mem[i];
    } else {
        return NULL;
    }
}
