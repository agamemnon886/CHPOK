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
 * all if/else/loop bodies.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * that doesn't modify the parameter.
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
 * strlen() of libpok.
 */

#include <string.h>

/**
 * @funcname strlen
 *
 * @description
 * Returns the length of a string (C standard).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return The number of characters before the NUL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{len, size_t, The length}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p len to @p{0U}.
 * 2. While @p{s[len]} is not equal to @p{'\0'}:
 *    1. Increment @p len.
 * 3. Return @p len.
 *
 * @calls
 * None.
 */
size_t strlen(const char *s)
{
    size_t len = 0U;

    while(s[len] != '\0') {
        ++len;
    }

    return len;
}
