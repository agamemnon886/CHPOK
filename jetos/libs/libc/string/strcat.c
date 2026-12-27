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
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: the parameters have the names of
 * the standard (s1, s2); the requirements and the design links of the
 * functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strcat() and strncat() of libc.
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
 * @row{s1, char *, [in,out] The string to append to, in an array large enough
 *   for the result.}
 * @row{s2, const char *, [in] The string to append.}
 * @endtable
 *
 * @return s1.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, size_t, The length of the string at s1}
 * @row{i, size_t, The offset in s2}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCAT_STRCAT_01}: @p strcat() shall copy the bytes of the
 *   string at @p s2, its null byte included, to the end of the string at @p s1,
 *   the first replacing the null byte of that string, and return @p s1.
 *   @traced_from{SRQ_LIBC_STRING_007}
 *   @traces_to{LLRQ_LIBC_STRCAT_STRCAT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCAT_STRCAT_01}: @p strcat() shall call @p strlen() once
 *   with @p s1, store the bytes of @p s2 before its null byte at @p s1 from the
 *   offset that @p strlen() returns on, then a null byte after them, and return
 *   @p s1.
 *   @traced_from{HLRQ_LIBC_STRCAT_STRCAT_01}
 *
 * @design
 * 1. Call @p strlen() with the argument @p s1, and store the result in @p d.
 *    @llrref{LLRQ_LIBC_STRCAT_STRCAT_01}
 * 2. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCAT_STRCAT_01}
 * 3. While @p{s2[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_STRCAT_STRCAT_01}
 *    1. Set @p{s1[d + i]} to @p{s2[i]}.
 *    2. Increment @p i.
 * 4. Set @p{s1[d + i]} to @p{'\0'}. @llrref{LLRQ_LIBC_STRCAT_STRCAT_01}
 * 5. Return @p s1. @llrref{LLRQ_LIBC_STRCAT_STRCAT_01}
 *
 * @calls
 * - strlen()
 */
char *strcat(char *s1, const char *s2)
{
    size_t d = strlen(s1);
    size_t i = 0U;

    while (s2[i] != '\0') {
        s1[d + i] = s2[i];
        i++;
    }
    s1[d + i] = '\0';
    return s1;
}

/**
 * @funcname strncat
 *
 * @description
 * Appends at most n bytes of a string to another, and a null byte (C standard).
 *
 * @params
 * @table
 * @row{s1, char *, [in,out] The string to append to, in an array large enough
 *   for the result.}
 * @row{s2, const char *, [in] The string to append.}
 * @row{n, size_t, [in] The largest number of bytes to append.}
 * @endtable
 *
 * @return s1.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, size_t, The length of the string at s1}
 * @row{i, size_t, The offset in s2}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCAT_STRNCAT_01}: @p strncat() shall copy the bytes of
 *   the string at @p s2 before its null byte, at most @p n of them, and then a
 *   null byte, to the end of the string at @p s1, the first replacing the null
 *   byte of that string, and return @p s1.
 *   @traced_from{SRQ_LIBC_STRING_022}
 *   @traces_to{LLRQ_LIBC_STRCAT_STRNCAT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCAT_STRNCAT_01}: @p strncat() shall call @p strlen()
 *   once with @p s1, store the bytes of @p s2 before its null byte, at most
 *   @p n of them, at @p s1 from the offset that @p strlen() returns on, then a
 *   null byte after them, and return @p s1.
 *   @traced_from{HLRQ_LIBC_STRCAT_STRNCAT_01}
 *
 * @design
 * 1. Call @p strlen() with the argument @p s1, and store the result in @p d.
 *    @llrref{LLRQ_LIBC_STRCAT_STRNCAT_01}
 * 2. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCAT_STRNCAT_01}
 * 3. While @p i is less than @p n and @p{s2[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_STRCAT_STRNCAT_01}
 *    1. Set @p{s1[d + i]} to @p{s2[i]}.
 *    2. Increment @p i.
 * 4. Set @p{s1[d + i]} to @p{'\0'}. @llrref{LLRQ_LIBC_STRCAT_STRNCAT_01}
 * 5. Return @p s1. @llrref{LLRQ_LIBC_STRCAT_STRNCAT_01}
 *
 * @calls
 * - strlen()
 */
char *strncat(char *s1, const char *s2, size_t n)
{
    size_t d = strlen(s1);
    size_t i = 0U;

    while ((i < n) && (s2[i] != '\0')) {
        s1[d + i] = s2[i];
        i++;
    }
    s1[d + i] = '\0';
    return s1;
}
