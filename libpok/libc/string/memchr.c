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
 */

/**
 * @file
 * memchr() of libpok.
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
 * Finds the first byte of a value in a block of memory (C standard).
 *
 * @params
 * @table
 * @row{s, const void *, [in] The memory.}
 * @row{c, int, [in] The value (converted to unsigned char).}
 * @row{n, size_t, [in] The size of the memory.}
 * @endtable
 *
 * @return The address of the byte, or NULL if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ch, const unsigned char, The value}
 * @row{i, size_t, The index of the byte}
 * @row{mem, const unsigned char *, The memory, as bytes}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p mem to @p{(const unsigned char *)s}.
 * 2. Set @p ch to @p{(unsigned char)c}.
 * 3. Set @p i to @p{0U}.
 * 4. While @p i is less than @p n and @p{mem[i]} is not equal to @p{ch}:
 *    1. Increment @p i.
 * 5. Return @p{(void*)&mem[i]} if @p i is less than @p n, otherwise @p NULL.
 *
 * @calls
 * None.
 */
void *memchr(const void *s, int c, size_t n)
{
    const unsigned char *mem = (const unsigned char *)s;
    const unsigned char ch = (unsigned char)c;
    size_t i = 0U;

    while((i < n) && (mem[i] != ch)) {
        i++;
    }

    /*
     * MISRA C:2025 Rule 11.8 deviation: the standard memchr() returns a
     * pointer to void into the memory it gets as a pointer to const.
     */
    return (i < n) ? (void*)&mem[i] : NULL;
}
