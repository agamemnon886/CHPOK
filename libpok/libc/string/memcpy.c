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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: essentially
 * Boolean conditions; U suffixes for unsigned constants; no restrict
 * qualifiers.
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
 */

/**
 * @file
 * memcpy() of libpok (GCC requires it even for a freestanding
 * environment).
 */

#include <string.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memcpy() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */

/**
 * @funcname memcpy
 *
 * @description
 * Copies a block of memory; the blocks must not overlap (C standard).
 *
 * @params
 * @table
 * @row{dest, void *, [out] The destination.}
 * @row{src, const void *, [in] The source.}
 * @row{n, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return dest.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, unsigned char *, The destination, as bytes}
 * @row{i, size_t, The index of the byte}
 * @row{s, const unsigned char *, The source, as bytes}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p s to @p{(const unsigned char*) src}.
 * 2. Set @p d to @p{(unsigned char*) dest}.
 * 3. Set @p i to @p{0U}; then while @p i is less than @p n, repeat (after each
 *    pass: increment @p i):
 *    1. Set @p{d[i]} to @p{s[i]}.
 * 4. Return @p dest.
 *
 * @calls
 * None.
 */
void *memcpy(void * dest, const void * src, size_t n)
{
    const unsigned char *s = (const unsigned char*) src;
    unsigned char *d = (unsigned char*) dest;

    for (size_t i = 0U; i < n; i++)
    {
        d[i] = s[i];
    }

    return dest;
}
