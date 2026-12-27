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
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: the functions walk the string with
 * an index, not with pointers (the deviation from Rule 18.4 is removed); the
 * requirements and the design links of the functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strcspn() and strspn() of libc.
 */

#include <string.h>

/**
 * @funcname strcspn
 *
 * @description
 * Gives the length of the longest start of a string that holds no byte of
 * another (C standard).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The string to measure.}
 * @row{s2, const char *, [in] The bytes that end the start.}
 * @endtable
 *
 * @return The number of bytes at the start of s1 that are not bytes of s2.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The offset in s1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRSPN_STRCSPN_01}: @p strcspn() shall return the number
 *   of bytes at the start of the string at @p s1 that are not bytes of the
 *   string at @p s2.
 *   @traced_from{SRQ_LIBC_STRING_012}
 *   @traces_to{LLRQ_LIBC_STRSPN_STRCSPN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRSPN_STRCSPN_01}: @p strcspn() shall call @p strchr()
 *   with @p s2 and each byte of @p s1, from the first, until a call returns a
 *   pointer that is not @p NULL or the null byte of @p s1 is reached, and
 *   return the number of bytes of @p s1 before the byte where it stops.
 *   @traced_from{HLRQ_LIBC_STRSPN_STRCSPN_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRSPN_STRCSPN_01}
 * 2. While @p{s1[i]} is not equal to @p{'\0'} and the result of @p strchr()
 *    with the arguments @p s2 and @p{(int)s1[i]} is @p NULL:
 *    @llrref{LLRQ_LIBC_STRSPN_STRCSPN_01}
 *    1. Increment @p i.
 * 3. Return @p i. @llrref{LLRQ_LIBC_STRSPN_STRCSPN_01}
 *
 * @calls
 * - strchr()
 */
size_t strcspn(const char *s1, const char *s2)
{
    size_t i = 0U;

    while ((s1[i] != '\0') && (strchr(s2, (int) s1[i]) == NULL)) {
        i++;
    }
    return i;
}

/**
 * @funcname strspn
 *
 * @description
 * Gives the length of the longest start of a string that holds only bytes of
 * another (C standard).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The string to measure.}
 * @row{s2, const char *, [in] The bytes allowed in the start.}
 * @endtable
 *
 * @return The number of bytes at the start of s1 that are bytes of s2.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The offset in s1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRSPN_STRSPN_01}: @p strspn() shall return the number of
 *   bytes at the start of the string at @p s1 that are bytes of the string at
 *   @p s2.
 *   @traced_from{SRQ_LIBC_STRING_027}
 *   @traces_to{LLRQ_LIBC_STRSPN_STRSPN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRSPN_STRSPN_01}: @p strspn() shall call @p strchr() with
 *   @p s2 and each byte of @p s1, from the first, until a call returns @p NULL
 *   or the null byte of @p s1 is reached, and return the number of bytes of
 *   @p s1 before the byte where it stops.
 *   @traced_from{HLRQ_LIBC_STRSPN_STRSPN_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRSPN_STRSPN_01}
 * 2. While @p{s1[i]} is not equal to @p{'\0'} and the result of @p strchr()
 *    with the arguments @p s2 and @p{(int)s1[i]} is not @p NULL:
 *    @llrref{LLRQ_LIBC_STRSPN_STRSPN_01}
 *    1. Increment @p i.
 * 3. Return @p i. @llrref{LLRQ_LIBC_STRSPN_STRSPN_01}
 *
 * @calls
 * - strchr()
 */
size_t strspn(const char *s1, const char *s2)
{
    size_t i = 0U;

    while ((s1[i] != '\0') && (strchr(s2, (int) s1[i]) != NULL)) {
        i++;
    }
    return i;
}
