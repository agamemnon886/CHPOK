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
 * all if/else/loop bodies; U suffixes for unsigned constants; no restrict
 * qualifiers; strncpy() writes exactly n bytes (it wrote one null
 * character more, past the end of the destination).
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * that doesn't modify the parameters.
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
 * strcpy() and strncpy() of libpok.
 */

#include <string.h>

/**
 * @funcname strcpy
 *
 * @description
 * Copies a string (C standard).
 *
 * @params
 * @table
 * @row{dest, char *, [out] The destination.}
 * @row{src, const char *, [in] The string.}
 * @endtable
 *
 * @return dest.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p i to @p{0U}.
 * 2. While @p{src[i]} is not equal to @p{'\0'}:
 *    1. Set @p{dest[i]} to @p{src[i]}.
 *    2. Increment @p i.
 * 3. Set @p{dest[i]} to @p{'\0'}.
 * 4. Return @p dest.
 *
 * @calls
 * None.
 */
char *strcpy(char * dest, const char * src)
{
    size_t i = 0U;

    while(src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }

    dest[i] = '\0';

    return dest;
}

/**
 * @funcname strncpy
 *
 * @description
 * Copies a string into a buffer of n bytes, filling the rest with NUL
 * characters (C standard).
 *
 * @params
 * @table
 * @row{dest, char *, [out] The buffer.}
 * @row{src, const char *, [in] The string.}
 * @row{n, size_t, [in] The size of the buffer.}
 * @endtable
 *
 * @return dest.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p i to @p{0U}.
 * 2. While @p i is less than @p n and @p{src[i]} is not equal to @p{'\0'}:
 *    1. Set @p{dest[i]} to @p{src[i]}.
 *    2. Increment @p i.
 * 3. While @p i is less than @p{n}:
 *    1. Set @p{dest[i]} to @p{'\0'}.
 *    2. Increment @p i.
 * 4. Return @p dest.
 *
 * @calls
 * None.
 */
char *strncpy(char * dest, const char * src, size_t n)
{
    size_t i = 0U;

    while ((i < n) && (src[i] != '\0')) {
        dest[i] = src[i];
        i++;
    }

    // The rest of the n bytes are filled with null characters.
    while (i < n) {
        dest[i] = '\0';
        i++;
    }

    return dest;
}
