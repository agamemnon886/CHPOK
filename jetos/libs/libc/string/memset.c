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
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * that doesn't modify the parameters; deviations are documented where a
 * guideline can't be followed.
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
 * links of memset().
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the comments speak of the
 * compiler, which is clang now, instead of GCC.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * memset() of libc (the compiler requires it even for a freestanding
 * environment).
 */

#include <string.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memset() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */

/**
 * @funcname memset
 *
 * @description
 * Sets the bytes of an area of memory to a value (C standard).
 *
 * @params
 * @table
 * @row{s, void *, [out] The memory.}
 * @row{c, int, [in] The value (converted to unsigned char).}
 * @row{n, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return s.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, unsigned char *, The memory, as bytes}
 * @row{i, size_t, The offset of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MEMSET_MEMSET_01}: @p memset() shall store @p c converted
 *   to @p{unsigned char} in each of the first @p n bytes at @p s, and return
 *   @p s.
 *   @traced_from{SRQ_LIBC_STRING_006}
 *   @traces_to{LLRQ_LIBC_MEMSET_MEMSET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MEMSET_MEMSET_01}: @p memset() shall store
 *   @p{(unsigned char)c} in each of the first @p n bytes at @p s, from the
 *   first byte on, and return @p s.
 *   @traced_from{HLRQ_LIBC_MEMSET_MEMSET_01}
 *
 * @design
 * 1. Set @p d to @p{(unsigned char *)s}. @llrref{LLRQ_LIBC_MEMSET_MEMSET_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p n, repeat (after each
 *    pass: increment @p i): @llrref{LLRQ_LIBC_MEMSET_MEMSET_01}
 *    1. Set @p{d[i]} to @p{(unsigned char)c}.
 * 3. Return @p s. @llrref{LLRQ_LIBC_MEMSET_MEMSET_01}
 *
 * @calls
 * None.
 */
void *memset(void *s, int c, size_t n)
{
    unsigned char *d = (unsigned char *) s;

    for (size_t i = 0U; i < n; i++) {
        d[i] = (unsigned char) c;
    }
    return s;
}
