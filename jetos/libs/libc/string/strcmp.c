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
 * unsigned constants; index loops with a single exit.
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
 * links of the functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strcmp() and strncmp() of libc.
 */

#include <string.h>

/**
 * @funcname strcmp
 *
 * @description
 * Compares two strings, byte by byte as unsigned char (C standard).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The first string.}
 * @row{s2, const char *, [in] The second string.}
 * @endtable
 *
 * @return 0 if the strings are equal, otherwise the difference of the first two
 * bytes that differ, as unsigned char (the byte of s1 minus the byte of s2).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{str1, const unsigned char *, The first string, as bytes}
 * @row{str2, const unsigned char *, The second string, as bytes}
 * @row{i, size_t, The offset of the bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCMP_STRCMP_01}: If the strings at @p s1 and @p s2 are
 *   equal, @p strcmp() shall return @p 0.
 *   @traced_from{SRQ_LIBC_STRING_009}
 *   @traces_to{LLRQ_LIBC_STRCMP_STRCMP_01, LLRQ_LIBC_STRCMP_STRCMP_02}
 * - @hlrid{HLRQ_LIBC_STRCMP_STRCMP_02}: If the strings at @p s1 and @p s2
 *   differ, @p strcmp() shall return the value of the first byte of @p s1 that
 *   differs minus the value of the byte at the same offset of @p s2, both as
 *   @p{unsigned char}.
 *   @traced_from{SRQ_LIBC_STRING_009}
 *   @traces_to{LLRQ_LIBC_STRCMP_STRCMP_01, LLRQ_LIBC_STRCMP_STRCMP_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCMP_STRCMP_01}: @p strcmp() shall compare the bytes of
 *   @p s1 and @p s2 at the same offset, from the first, as @p{unsigned char},
 *   until two bytes differ or the byte of @p s1 is the null byte.
 *   @traced_from{HLRQ_LIBC_STRCMP_STRCMP_01, HLRQ_LIBC_STRCMP_STRCMP_02}
 * - @llrid{LLRQ_LIBC_STRCMP_STRCMP_02}: @p strcmp() shall return the byte of
 *   @p s1 minus the byte of @p s2 at the offset where the comparison stops,
 *   each converted to @p int.
 *   @traced_from{HLRQ_LIBC_STRCMP_STRCMP_01, HLRQ_LIBC_STRCMP_STRCMP_02}
 *
 * @design
 * 1. Set @p str1 to @p{(const unsigned char *)s1}.
 *    @llrref{LLRQ_LIBC_STRCMP_STRCMP_01}
 * 2. Set @p str2 to @p{(const unsigned char *)s2}.
 *    @llrref{LLRQ_LIBC_STRCMP_STRCMP_01}
 * 3. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCMP_STRCMP_01}
 * 4. While @p{str1[i]} is not equal to @p{0U} and @p{str1[i]} is equal to
 *    @p{str2[i]}: @llrref{LLRQ_LIBC_STRCMP_STRCMP_01}
 *    1. Increment @p i.
 * 5. Return @p{(int)str1[i] - (int)str2[i]}.
 *    @llrref{LLRQ_LIBC_STRCMP_STRCMP_02}
 *
 * @calls
 * None.
 */
int strcmp(const char *s1, const char *s2)
{
    const unsigned char *str1 = (const unsigned char *) s1;
    const unsigned char *str2 = (const unsigned char *) s2;
    size_t i = 0U;

    while ((str1[i] != 0U) && (str1[i] == str2[i])) {
        i++;
    }
    return (int) str1[i] - (int) str2[i];
}

/**
 * @funcname strncmp
 *
 * @description
 * Compares at most n bytes of two strings, byte by byte as unsigned char (C
 * standard).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The first string.}
 * @row{s2, const char *, [in] The second string.}
 * @row{n, size_t, [in] The largest number of bytes to compare.}
 * @endtable
 *
 * @return 0 if the strings are equal in their first n bytes, otherwise the
 * difference of the first two bytes that differ, as unsigned char (the byte of
 * s1 minus the byte of s2).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{str1, const unsigned char *, The first string, as bytes}
 * @row{str2, const unsigned char *, The second string, as bytes}
 * @row{i, size_t, The offset of the bytes}
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCMP_STRNCMP_01}: If the strings at @p s1 and @p s2 are
 *   equal in their first @p n bytes, or up to their null byte if it comes
 *   first, @p n being 0 included, @p strncmp() shall return @p 0.
 *   @traced_from{SRQ_LIBC_STRING_023}
 *   @traces_to{LLRQ_LIBC_STRCMP_STRNCMP_01, LLRQ_LIBC_STRCMP_STRNCMP_02,
 *     LLRQ_LIBC_STRCMP_STRNCMP_03}
 * - @hlrid{HLRQ_LIBC_STRCMP_STRNCMP_02}: If the strings at @p s1 and @p s2
 *   differ in their first @p n bytes, @p strncmp() shall return the value of
 *   the first byte of @p s1 that differs minus the value of the byte at the
 *   same offset of @p s2, both as @p{unsigned char}.
 *   @traced_from{SRQ_LIBC_STRING_023}
 *   @traces_to{LLRQ_LIBC_STRCMP_STRNCMP_01, LLRQ_LIBC_STRCMP_STRNCMP_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCMP_STRNCMP_01}: @p strncmp() shall compare the bytes
 *   of @p s1 and @p s2 at the same offset, from the first, as
 *   @p{unsigned char}, until two bytes differ, the byte of @p s1 is the null
 *   byte, or @p n pairs are compared.
 *   @traced_from{HLRQ_LIBC_STRCMP_STRNCMP_01, HLRQ_LIBC_STRCMP_STRNCMP_02}
 * - @llrid{LLRQ_LIBC_STRCMP_STRNCMP_02}: If the comparison stops before @p n
 *   pairs are compared, @p strncmp() shall return the byte of @p s1 minus the
 *   byte of @p s2 at that offset, each converted to @p int.
 *   @traced_from{HLRQ_LIBC_STRCMP_STRNCMP_01, HLRQ_LIBC_STRCMP_STRNCMP_02}
 * - @llrid{LLRQ_LIBC_STRCMP_STRNCMP_03}: If @p n pairs of bytes are compared,
 *   @p strncmp() shall return @p 0.
 *   @traced_from{HLRQ_LIBC_STRCMP_STRNCMP_01}
 *
 * @design
 * 1. Set @p str1 to @p{(const unsigned char *)s1}.
 *    @llrref{LLRQ_LIBC_STRCMP_STRNCMP_01}
 * 2. Set @p str2 to @p{(const unsigned char *)s2}.
 *    @llrref{LLRQ_LIBC_STRCMP_STRNCMP_01}
 * 3. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCMP_STRNCMP_01}
 * 4. Set @p result to @p 0. @llrref{LLRQ_LIBC_STRCMP_STRNCMP_03}
 * 5. While @p i is less than @p n, @p{str1[i]} is not equal to @p{0U} and
 *    @p{str1[i]} is equal to @p{str2[i]}: @llrref{LLRQ_LIBC_STRCMP_STRNCMP_01}
 *    1. Increment @p i.
 * 6. If @p i is less than @p n: @llrref{LLRQ_LIBC_STRCMP_STRNCMP_02}
 *    1. Set @p result to @p{(int)str1[i] - (int)str2[i]}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_STRCMP_STRNCMP_02},
 *    @llrref{LLRQ_LIBC_STRCMP_STRNCMP_03}
 *
 * @calls
 * None.
 */
int strncmp(const char *s1, const char *s2, size_t n)
{
    const unsigned char *str1 = (const unsigned char *) s1;
    const unsigned char *str2 = (const unsigned char *) s2;
    size_t i = 0U;
    int result = 0;

    while ((i < n) && (str1[i] != 0U) && (str1[i] == str2[i])) {
        i++;
    }
    if (i < n) {
        result = (int) str1[i] - (int) str2[i];
    }
    return result;
}
