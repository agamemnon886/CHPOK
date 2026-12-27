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
 * all if/else/loop bodies; U suffixes for unsigned constants; overlapping
 * areas are copied in the right direction (the direction was reversed,
 * which corrupted the copy); the addresses are compared as integers;
 * deviations are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Long lines are wrapped at 80 columns.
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
 * Modified by Kirill Brazhnikov, 2026-12-07: the parameters have the names of
 * the standard (s1, s2, n); the requirements and the design links of memmove().
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: the steps of the design use
 * the phrases of README.md ("is greater than or equal to", "is less than
 * or equal to", "and return its result").
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the comments speak of the
 * compiler, which is clang now, instead of GCC.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * memmove() of libc (the compiler requires it even for a freestanding
 * environment).
 */

#include <string.h>
#include <stdint.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memmove() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */

/**
 * @funcname memmove
 *
 * @description
 * Copies an area of memory into another, which may overlap it, as if through a
 * temporary array (C standard).
 *
 * @params
 * @table
 * @row{s1, void *, [out] The destination.}
 * @row{s2, const void *, [in] The source, which may overlap s1.}
 * @row{n, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return s1.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, unsigned char *, The destination, as bytes}
 * @row{s, const unsigned char *, The source, as bytes}
 * @row{d_addr, uintptr_t, The address of s1}
 * @row{s_addr, uintptr_t, The address of s2}
 * @row{i, size_t, The offset of the byte (one in each branch)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MEMMOVE_MEMMOVE_01}: @p memmove() shall copy the first
 *   @p n bytes at @p s2 to the first @p n bytes at @p s1 as if through a
 *   temporary array, so that the two areas may overlap, and return @p s1.
 *   @traced_from{SRQ_LIBC_STRING_005}
 *   @traces_to{LLRQ_LIBC_MEMMOVE_MEMMOVE_01, LLRQ_LIBC_MEMMOVE_MEMMOVE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MEMMOVE_MEMMOVE_01}: If the address of @p s1 is not
 *   greater than the address of @p s2, or is not less than the address of @p s2
 *   plus @p n, @p memmove() shall store each of the first @p n bytes at @p s2
 *   in the byte at the same offset at @p s1, from the first byte to the last,
 *   and return @p s1.
 *   @traced_from{HLRQ_LIBC_MEMMOVE_MEMMOVE_01}
 * - @llrid{LLRQ_LIBC_MEMMOVE_MEMMOVE_02}: If the address of @p s1 is greater
 *   than the address of @p s2 and less than the address of @p s2 plus @p n,
 *   @p memmove() shall store each of the first @p n bytes at @p s2 in the byte
 *   at the same offset at @p s1, from the last byte to the first, and return
 *   @p s1.
 *   @traced_from{HLRQ_LIBC_MEMMOVE_MEMMOVE_01}
 *
 * @design
 * 1. Set @p d to @p{(unsigned char *)s1}.
 *    @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_01},
 *    @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_02}
 * 2. Set @p s to @p{(const unsigned char *)s2}.
 *    @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_01},
 *    @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_02}
 * 3. Set @p d_addr to @p{(uintptr_t)s1}. @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_01},
 *    @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_02}
 * 4. Set @p s_addr to @p{(uintptr_t)s2}. @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_01},
 *    @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_02}
 * 5. If @p d_addr is less than or equal to @p s_addr or @p d_addr is greater
 *    than or equal to @p{s_addr + n}: @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_01}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p n, repeat (after
 *       each pass: increment @p i):
 *       1. Set @p{d[i]} to @p{s[i]}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_02}
 *    1. Set @p i to @p n.
 *    2. While @p i is greater than @p{0U}:
 *       1. Decrement @p i.
 *       2. Set @p{d[i]} to @p{s[i]}.
 * 7. Return @p s1. @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_01},
 *    @llrref{LLRQ_LIBC_MEMMOVE_MEMMOVE_02}
 *
 * @calls
 * None.
 */
void *memmove(void *s1, const void *s2, size_t n)
{
    unsigned char *d = (unsigned char *) s1;
    const unsigned char *s = (const unsigned char *) s2;
    /*
     * MISRA C:2025 Rule 11.6 deviation: s1 and s2 may point into different
     * objects, which cannot be compared as pointers (Rule 18.3). Their
     * addresses are compared as integers to choose the copy direction.
     */
    uintptr_t d_addr = (uintptr_t) s1;
    uintptr_t s_addr = (uintptr_t) s2;

    if ((d_addr <= s_addr) || (d_addr >= (s_addr + n))) {
        /* s1 starts before s2 or the areas don't overlap: copy forwards. */
        for (size_t i = 0U; i < n; i++) {
            d[i] = s[i];
        }
    } else {
        /* s1 overlaps the end of s2: copy backwards. */
        size_t i = n;

        while (i > 0U) {
            i--;
            d[i] = s[i];
        }
    }
    return s1;
}
