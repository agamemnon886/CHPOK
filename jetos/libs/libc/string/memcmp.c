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
 * all if/else/loop bodies; essentially Boolean conditions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * with a single exit; the bytes are compared as int; deviations are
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
 * links of memcmp().
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the comments speak of the
 * compiler, which is clang now, instead of GCC.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * memcmp() of libc (the compiler requires it even for a freestanding
 * environment).
 */

#include <string.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memcmp() takes
 * pointers to void; the bytes are accessed through pointers to unsigned
 * char.
 */

/**
 * @funcname memcmp
 *
 * @description
 * Compares two areas of memory, byte by byte as unsigned char (C standard).
 *
 * @params
 * @table
 * @row{s1, const void *, [in] The first area.}
 * @row{s2, const void *, [in] The second area.}
 * @row{n, size_t, [in] The number of bytes to compare.}
 * @endtable
 *
 * @return 0 if the n bytes are equal, otherwise the difference of the first two
 * bytes that differ, as unsigned char (the byte of s1 minus the byte of s2).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mem1, const unsigned char *, The first area, as bytes}
 * @row{mem2, const unsigned char *, The second area, as bytes}
 * @row{i, size_t, The offset of the bytes}
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MEMCMP_MEMCMP_01}: If the first @p n bytes at @p s1 and at
 *   @p s2 are equal, @p n being 0 included, @p memcmp() shall return @p 0.
 *   @traced_from{SRQ_LIBC_STRING_002}
 *   @traces_to{LLRQ_LIBC_MEMCMP_MEMCMP_01, LLRQ_LIBC_MEMCMP_MEMCMP_03}
 * - @hlrid{HLRQ_LIBC_MEMCMP_MEMCMP_02}: If the first @p n bytes at @p s1 and at
 *   @p s2 differ, @p memcmp() shall return the value of the first byte at @p s1
 *   that differs minus the value of the byte at the same offset at @p s2, both
 *   as @p{unsigned char}.
 *   @traced_from{SRQ_LIBC_STRING_002}
 *   @traces_to{LLRQ_LIBC_MEMCMP_MEMCMP_01, LLRQ_LIBC_MEMCMP_MEMCMP_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MEMCMP_MEMCMP_01}: @p memcmp() shall compare the bytes at
 *   @p s1 and at @p s2 at the same offset, from the first, as
 *   @p{unsigned char}, until two bytes differ or @p n pairs are compared.
 *   @traced_from{HLRQ_LIBC_MEMCMP_MEMCMP_01, HLRQ_LIBC_MEMCMP_MEMCMP_02}
 * - @llrid{LLRQ_LIBC_MEMCMP_MEMCMP_02}: If two bytes that @p memcmp() compares
 *   differ, @p memcmp() shall return the byte at @p s1 minus the byte at @p s2,
 *   each converted to @p int.
 *   @traced_from{HLRQ_LIBC_MEMCMP_MEMCMP_02}
 * - @llrid{LLRQ_LIBC_MEMCMP_MEMCMP_03}: If @p n pairs of bytes are compared and
 *   none differ, @p memcmp() shall return @p 0.
 *   @traced_from{HLRQ_LIBC_MEMCMP_MEMCMP_01}
 *
 * @design
 * 1. Set @p mem1 to @p s1. @llrref{LLRQ_LIBC_MEMCMP_MEMCMP_01}
 * 2. Set @p mem2 to @p s2. @llrref{LLRQ_LIBC_MEMCMP_MEMCMP_01}
 * 3. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_MEMCMP_MEMCMP_01}
 * 4. Set @p result to @p 0. @llrref{LLRQ_LIBC_MEMCMP_MEMCMP_03}
 * 5. While @p i is less than @p n and @p{mem1[i]} is equal to @p{mem2[i]}:
 *    @llrref{LLRQ_LIBC_MEMCMP_MEMCMP_01}
 *    1. Increment @p i.
 * 6. If @p i is less than @p n: @llrref{LLRQ_LIBC_MEMCMP_MEMCMP_02}
 *    1. Set @p result to @p{(int)mem1[i] - (int)mem2[i]}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_MEMCMP_MEMCMP_02},
 *    @llrref{LLRQ_LIBC_MEMCMP_MEMCMP_03}
 *
 * @calls
 * None.
 */
int memcmp(const void *s1, const void *s2, size_t n)
{
    const unsigned char *mem1 = s1;
    const unsigned char *mem2 = s2;
    size_t i = 0U;
    int result = 0;

    while ((i < n) && (mem1[i] == mem2[i])) {
        i++;
    }
    if (i < n) {
        result = (int) mem1[i] - (int) mem2[i];
    }
    return result;
}
