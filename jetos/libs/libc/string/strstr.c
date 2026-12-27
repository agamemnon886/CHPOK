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
 * unsigned constants; the substring is compared with strncmp(), which
 * stops at the end of the string (memcmp() could read past it); one exit;
 * deviations are documented where a guideline can't be followed.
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
 * links of strstr().
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strstr() of libc.
 */

#include <string.h>

/**
 * @funcname strstr
 *
 * @description
 * Finds the first occurrence of a string in another (C standard).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The string to search.}
 * @row{s2, const char *, [in] The string to find.}
 * @endtable
 *
 * @return A pointer to the first occurrence of s2 in s1, s1 if s2 is empty, or
 * NULL if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{s2_len, size_t, The length of s2}
 * @row{found, const char *, The first occurrence}
 * @row{p, const char *, The position in s1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRSTR_STRSTR_01}: If the string at @p s2 is empty,
 *   @p strstr() shall return @p s1.
 *   @traced_from{SRQ_LIBC_STRING_028}
 *   @traces_to{LLRQ_LIBC_STRSTR_STRSTR_01}
 * - @hlrid{HLRQ_LIBC_STRSTR_STRSTR_02}: If the string at @p s2 is not empty and
 *   occurs in the string at @p s1, @p strstr() shall return a pointer to the
 *   first byte of its first occurrence.
 *   @traced_from{SRQ_LIBC_STRING_028}
 *   @traces_to{LLRQ_LIBC_STRSTR_STRSTR_02, LLRQ_LIBC_STRSTR_STRSTR_03}
 * - @hlrid{HLRQ_LIBC_STRSTR_STRSTR_03}: If the string at @p s2 is not empty and
 *   doesn't occur in the string at @p s1, @p strstr() shall return @p NULL.
 *   @traced_from{SRQ_LIBC_STRING_028}
 *   @traces_to{LLRQ_LIBC_STRSTR_STRSTR_02, LLRQ_LIBC_STRSTR_STRSTR_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRSTR_STRSTR_01}: If the length that @p strlen() returns
 *   for @p s2 is 0, @p strstr() shall return @p s1.
 *   @traced_from{HLRQ_LIBC_STRSTR_STRSTR_01}
 * - @llrid{LLRQ_LIBC_STRSTR_STRSTR_02}: If that length is not 0, @p strstr()
 *   shall call @p strncmp() with the address of each byte of @p s1, from the
 *   first, @p s2 and that length, until a call returns 0 or the null byte of
 *   @p s1 is reached.
 *   @traced_from{HLRQ_LIBC_STRSTR_STRSTR_02, HLRQ_LIBC_STRSTR_STRSTR_03}
 * - @llrid{LLRQ_LIBC_STRSTR_STRSTR_03}: If that length is not 0 and a call of
 *   @p strncmp() returns 0, @p strstr() shall return the address of the byte of
 *   @p s1 of that call.
 *   @traced_from{HLRQ_LIBC_STRSTR_STRSTR_02}
 * - @llrid{LLRQ_LIBC_STRSTR_STRSTR_04}: If that length is not 0 and the null
 *   byte of @p s1 is reached, @p strstr() shall return @p NULL.
 *   @traced_from{HLRQ_LIBC_STRSTR_STRSTR_03}
 *
 * @design
 * 1. Call @p strlen() with the argument @p s2, and store the result in
 *    @p s2_len. @llrref{LLRQ_LIBC_STRSTR_STRSTR_01},
 *    @llrref{LLRQ_LIBC_STRSTR_STRSTR_02}
 * 2. Set @p found to @p NULL. @llrref{LLRQ_LIBC_STRSTR_STRSTR_04}
 * 3. If @p s2_len is equal to @p{0U}: @llrref{LLRQ_LIBC_STRSTR_STRSTR_01}
 *    1. Set @p found to @p s1.
 * 4. Otherwise: @llrref{LLRQ_LIBC_STRSTR_STRSTR_02}
 *    1. Set @p p to @p s1.
 *    2. While @p found is @p NULL and @p{*p} is not equal to @p{'\0'}:
 *       1. If the result of @p strncmp() with the arguments @p p, @p s2 and
 *          @p s2_len is 0: @llrref{LLRQ_LIBC_STRSTR_STRSTR_03}
 *          1. Set @p found to @p p.
 *       2. Otherwise:
 *          1. Increment @p p.
 * 5. Return @p found, as @p{char *}. @llrref{LLRQ_LIBC_STRSTR_STRSTR_01},
 *    @llrref{LLRQ_LIBC_STRSTR_STRSTR_03}, @llrref{LLRQ_LIBC_STRSTR_STRSTR_04}
 *
 * @calls
 * - strlen()
 * - strncmp()
 */
char *strstr(const char *s1, const char *s2)
{
    size_t s2_len = strlen(s2);
    const char *found = NULL;

    if (s2_len == 0U) {
        found = s1; /* Nothing to search. */
    } else {
        const char *p = s1;

        while ((found == NULL) && (*p != '\0')) {
            if (strncmp(p, s2, s2_len) == 0) {
                found = p;
            } else {
                p++;
            }
        }
    }
    /*
     * MISRA C:2025 Rule 11.8 deviation: the standard strstr() returns a
     * pointer to char into the string it gets as a pointer to const.
     */
    return (char *) found;
}
