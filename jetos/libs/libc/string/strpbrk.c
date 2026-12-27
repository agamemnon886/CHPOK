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
 * unsigned constants; a single loop with one exit; deviations are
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
 * links of strpbrk().
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strpbrk() of libc.
 */

#include <string.h>

/**
 * @funcname strpbrk
 *
 * @description
 * Finds the first byte of a string that is a byte of another (C standard).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The string to search.}
 * @row{s2, const char *, [in] The bytes to find.}
 * @endtable
 *
 * @return A pointer to the first byte of s1 that is a byte of s2, or NULL if
 * there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, const char *, The byte found}
 * @row{i, size_t, The offset in s1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRPBRK_STRPBRK_01}: If a byte of the string at @p s1, its
 *   null byte excluded, is a byte of the string at @p s2, @p strpbrk() shall
 *   return a pointer to the first such byte.
 *   @traced_from{SRQ_LIBC_STRING_025}
 *   @traces_to{LLRQ_LIBC_STRPBRK_STRPBRK_01, LLRQ_LIBC_STRPBRK_STRPBRK_02}
 * - @hlrid{HLRQ_LIBC_STRPBRK_STRPBRK_02}: If no byte of the string at @p s1,
 *   its null byte excluded, is a byte of the string at @p s2, @p strpbrk()
 *   shall return @p NULL.
 *   @traced_from{SRQ_LIBC_STRING_025}
 *   @traces_to{LLRQ_LIBC_STRPBRK_STRPBRK_01, LLRQ_LIBC_STRPBRK_STRPBRK_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRPBRK_STRPBRK_01}: @p strpbrk() shall call @p strchr()
 *   with @p s2 and each byte of @p s1, from the first, until a call returns a
 *   pointer that is not @p NULL or the null byte of @p s1 is reached.
 *   @traced_from{HLRQ_LIBC_STRPBRK_STRPBRK_01, HLRQ_LIBC_STRPBRK_STRPBRK_02}
 * - @llrid{LLRQ_LIBC_STRPBRK_STRPBRK_02}: If a call of @p strchr() returns a
 *   pointer that is not @p NULL, @p strpbrk() shall return the address of the
 *   byte of @p s1 of that call.
 *   @traced_from{HLRQ_LIBC_STRPBRK_STRPBRK_01}
 * - @llrid{LLRQ_LIBC_STRPBRK_STRPBRK_03}: If the null byte of @p s1 is reached,
 *   @p strpbrk() shall return @p NULL.
 *   @traced_from{HLRQ_LIBC_STRPBRK_STRPBRK_02}
 *
 * @design
 * 1. Set @p found to @p NULL. @llrref{LLRQ_LIBC_STRPBRK_STRPBRK_03}
 * 2. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRPBRK_STRPBRK_01}
 * 3. While @p found is @p NULL and @p{s1[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_STRPBRK_STRPBRK_01}
 *    1. If the result of @p strchr() with the arguments @p s2 and
 *       @p{(int)s1[i]} is not @p NULL: @llrref{LLRQ_LIBC_STRPBRK_STRPBRK_02}
 *       1. Set @p found to the address of @p{s1[i]}.
 *    2. Otherwise:
 *       1. Increment @p i.
 * 4. Return @p found, as @p{char *}. @llrref{LLRQ_LIBC_STRPBRK_STRPBRK_02},
 *    @llrref{LLRQ_LIBC_STRPBRK_STRPBRK_03}
 *
 * @calls
 * - strchr()
 */
char *strpbrk(const char *s1, const char *s2)
{
    const char *found = NULL;
    size_t i = 0U;

    while ((found == NULL) && (s1[i] != '\0')) {
        if (strchr(s2, (int) s1[i]) != NULL) {
            found = &s1[i];
        } else {
            i++;
        }
    }
    /*
     * MISRA C:2025 Rule 11.8 deviation: the standard strpbrk() returns a
     * pointer to char into the string it gets as a pointer to const.
     */
    return (char *) found;
}
