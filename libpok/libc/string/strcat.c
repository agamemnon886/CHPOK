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
 * all if/else/loop bodies; no restrict qualifiers.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: strcat() and
 * strncat() use index loops that don't modify the parameters.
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
 * strcat() and strncat() of libpok.
 */

#include <string.h>

/**
 * @funcname strcat
 *
 * @description
 * Appends a string to another (C standard).
 *
 * @params
 * @table
 * @row{dest, char *, [in,out] The string appended to.}
 * @row{src, const char *, [in] The string appended.}
 * @endtable
 *
 * @return dest.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, size_t, The length of dest}
 * @row{i, size_t, The index of the character of src}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p strlen() with the argument @p dest, and store the result in @p d.
 * 2. Set @p i to @p{0U}.
 * 3. While @p{src[i]} is not equal to @p{'\0'}:
 *    1. Set @p{dest[d + i]} to @p{src[i]}.
 *    2. Increment @p i.
 * 4. Set @p{dest[d + i]} to @p{'\0'}.
 * 5. Return @p dest.
 *
 * @calls
 * - strlen()
 */
char *strcat(char * dest, const char * src)
{
    size_t d = strlen(dest);
    size_t i = 0U;

    while(src[i] != '\0') {
        dest[d + i] = src[i];
        i++;
    }

    dest[d + i] = '\0';

    return dest;
}

/**
 * @funcname strncat
 *
 * @description
 * Appends at most n characters of a string to another, and a NUL (C standard).
 *
 * @params
 * @table
 * @row{dest, char *, [in,out] The string appended to.}
 * @row{src, const char *, [in] The string appended.}
 * @row{n, size_t, [in] The maximum number of characters.}
 * @endtable
 *
 * @return dest.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, size_t, The length of dest}
 * @row{i, size_t, The index of the character of src}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p strlen() with the argument @p dest, and store the result in @p d.
 * 2. Set @p i to @p{0U}.
 * 3. While @p i is less than @p n and @p{src[i]} is not equal to @p{'\0'}:
 *    1. Set @p{dest[d + i]} to @p{src[i]}.
 *    2. Increment @p i.
 * 4. Set @p{dest[d + i]} to @p{'\0'}.
 * 5. Return @p dest.
 *
 * @calls
 * - strlen()
 */
char *strncat(char * dest, const char * src, size_t n)
{
    size_t d = strlen(dest);
    size_t i = 0U;

    while((i < n) && (src[i] != '\0')) {
        dest[d + i] = src[i];
        i++;
    }

    dest[d + i] = '\0';

    return dest;
}
