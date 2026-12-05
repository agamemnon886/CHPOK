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
 */

/**
 * @file
 * memcmp() of libpok (GCC requires it even for a freestanding
 * environment).
 */

#include <string.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memcmp() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */

/**
 * @funcname memcmp
 *
 * @description
 * Compares two blocks of memory (C standard).
 *
 * @params
 * @table
 * @row{s1, const void *, [in] The first block.}
 * @row{s2, const void *, [in] The second block.}
 * @row{n, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return 0 if they are equal, otherwise the difference of the first bytes that
 *         differ.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the byte}
 * @row{mem1, const unsigned char *, The first block, as bytes}
 * @row{mem2, const unsigned char *, The second block, as bytes}
 * @row{result, int, The result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p mem1 to @p s1.
 * 2. Set @p mem2 to @p s2.
 * 3. Set @p i to @p{0U}.
 * 4. Set @p result to @p 0.
 * 5. While @p i is less than @p n and @p{mem1[i]} is equal to @p{mem2[i]}:
 *    1. Increment @p i.
 * 6. If @p i is less than @p{n}:
 *    1. Set @p result to @p{(int) mem1[i] - (int) mem2[i]}.
 * 7. Return @p result.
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

    while((i < n) && (mem1[i] == mem2[i]))
    {
        i++;
    }

    if(i < n) {
        result = (int) mem1[i] - (int) mem2[i];
    }
    return result;
}
