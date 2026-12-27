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
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: strncasecmp() is no longer under
 * POK_CONFIG_NEEDS_FUNC_STRNCASECMP: the C library always has it. It
 * includes <strings.h>, which declares it, instead of <string.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: renamed from strncasecmp.c;
 * strcasecmp() is added; the bytes are converted to unsigned char before
 * tolower() (a plain char, negative for the bytes above 127 on x86_64, was
 * passed to it, so those bytes were ordered before the others); strncasecmp()
 * is no longer weak and no longer includes core/dependencies.h; the
 * requirements and the design links of the functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: the steps of the design use
 * the phrases of README.md ("is greater than or equal to", "is less than
 * or equal to", "and return its result").
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strcasecmp() and strncasecmp() of libc.
 */

#include <strings.h>
#include <ctype.h>

/**
 * @funcname fold_case
 *
 * @description
 * Gives the lowercase of a byte of a string, as unsigned char: the value that
 * the comparisons without regard to case compare.
 *
 * @params
 * @table
 * @row{c, char, [in] The byte.}
 * @endtable
 *
 * @return The lowercase of c if c is an uppercase letter, otherwise c, as
 * unsigned char.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCASECMP_FOLD_CASE_01}: If @p c is one of the uppercase
 *   letters @p{'A'} to @p{'Z'}, @p fold_case() shall return the corresponding
 *   lowercase letter.
 *   @traced_from{SRQ_LIBC_STRING_032, SRQ_LIBC_STRING_033}
 *   @traces_to{LLRQ_LIBC_STRCASECMP_FOLD_CASE_01}
 * - @hlrid{HLRQ_LIBC_STRCASECMP_FOLD_CASE_02}: If @p c is not one of the
 *   uppercase letters @p{'A'} to @p{'Z'}, @p fold_case() shall return its value
 *   as @p{unsigned char}, from 0 to 255.
 *   @traced_from{SRQ_LIBC_STRING_032, SRQ_LIBC_STRING_033}
 *   @traces_to{LLRQ_LIBC_STRCASECMP_FOLD_CASE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCASECMP_FOLD_CASE_01}: @p fold_case() shall return the
 *   result of one call of @p tolower() with @p c converted to @p{unsigned char}
 *   and then to @p int.
 *   @traced_from{HLRQ_LIBC_STRCASECMP_FOLD_CASE_01,
 *     HLRQ_LIBC_STRCASECMP_FOLD_CASE_02}
 *
 * @design
 * 1. Call @p tolower() with the argument @p{(int)(unsigned char)c}, and return
 *    its result. @llrref{LLRQ_LIBC_STRCASECMP_FOLD_CASE_01}
 *
 * @calls
 * - tolower()
 */
static int fold_case(char c)
{
    return tolower((int) (unsigned char) c);
}

/**
 * @funcname strcasecmp
 *
 * @description
 * Compares two strings without regard to case, as if their uppercase letters
 * were converted to lowercase (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The first string.}
 * @row{s2, const char *, [in] The second string.}
 * @endtable
 *
 * @return 0 if the strings are equal once converted, otherwise the difference
 * of the first two converted bytes that differ, as unsigned char (the byte of
 * s1 minus the byte of s2).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The offset of the bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCASECMP_STRCASECMP_01}: If the strings at @p s1 and
 *   @p s2 are equal once their uppercase letters are converted to lowercase,
 *   @p strcasecmp() shall return @p 0.
 *   @traced_from{SRQ_LIBC_STRING_032}
 *   @traces_to{LLRQ_LIBC_STRCASECMP_STRCASECMP_01,
 *     LLRQ_LIBC_STRCASECMP_STRCASECMP_02}
 * - @hlrid{HLRQ_LIBC_STRCASECMP_STRCASECMP_02}: If the strings at @p s1 and
 *   @p s2 differ once their uppercase letters are converted to lowercase,
 *   @p strcasecmp() shall return the value of the first converted byte of @p s1
 *   that differs minus the value of the converted byte at the same offset of
 *   @p s2, both as @p{unsigned char}.
 *   @traced_from{SRQ_LIBC_STRING_032}
 *   @traces_to{LLRQ_LIBC_STRCASECMP_STRCASECMP_01,
 *     LLRQ_LIBC_STRCASECMP_STRCASECMP_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCASECMP_STRCASECMP_01}: @p strcasecmp() shall compare
 *   the results of @p fold_case() for the bytes of @p s1 and @p s2 at the same
 *   offset, from the first, until they differ or the byte of @p s1 is the null
 *   byte.
 *   @traced_from{HLRQ_LIBC_STRCASECMP_STRCASECMP_01,
 *     HLRQ_LIBC_STRCASECMP_STRCASECMP_02}
 * - @llrid{LLRQ_LIBC_STRCASECMP_STRCASECMP_02}: @p strcasecmp() shall return
 *   the result of @p fold_case() for the byte of @p s1 minus its result for the
 *   byte of @p s2 at the offset where the comparison stops.
 *   @traced_from{HLRQ_LIBC_STRCASECMP_STRCASECMP_01,
 *     HLRQ_LIBC_STRCASECMP_STRCASECMP_02}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCASECMP_STRCASECMP_01}
 * 2. While @p{s1[i]} is not equal to @p{'\0'} and the result of @p fold_case()
 *    for @p{s1[i]} is equal to its result for @p{s2[i]}:
 *    @llrref{LLRQ_LIBC_STRCASECMP_STRCASECMP_01}
 *    1. Increment @p i.
 * 3. Return the result of @p fold_case() for @p{s1[i]} minus its result for
 *    @p{s2[i]}. @llrref{LLRQ_LIBC_STRCASECMP_STRCASECMP_02}
 *
 * @calls
 * - fold_case()
 */
int strcasecmp(const char *s1, const char *s2)
{
    size_t i = 0U;

    while ((s1[i] != '\0') && (fold_case(s1[i]) == fold_case(s2[i]))) {
        i++;
    }
    return fold_case(s1[i]) - fold_case(s2[i]);
}

/**
 * @funcname strncasecmp
 *
 * @description
 * Compares at most n bytes of two strings without regard to case, as if their
 * uppercase letters were converted to lowercase (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The first string.}
 * @row{s2, const char *, [in] The second string.}
 * @row{n, size_t, [in] The largest number of bytes to compare.}
 * @endtable
 *
 * @return 0 if the strings are equal once converted in their first n bytes,
 * otherwise the difference of the first two converted bytes that differ, as
 * unsigned char (the byte of s1 minus the byte of s2).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The offset of the bytes}
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCASECMP_STRNCASECMP_01}: If the strings at @p s1 and
 *   @p s2 are equal once their uppercase letters are converted to lowercase, in
 *   their first @p n bytes or up to their null byte if it comes first, @p n
 *   being 0 included, @p strncasecmp() shall return @p 0.
 *   @traced_from{SRQ_LIBC_STRING_033}
 *   @traces_to{LLRQ_LIBC_STRCASECMP_STRNCASECMP_01,
 *     LLRQ_LIBC_STRCASECMP_STRNCASECMP_02, LLRQ_LIBC_STRCASECMP_STRNCASECMP_03}
 * - @hlrid{HLRQ_LIBC_STRCASECMP_STRNCASECMP_02}: If the strings at @p s1 and
 *   @p s2 differ in their first @p n bytes once their uppercase letters are
 *   converted to lowercase, @p strncasecmp() shall return the value of the
 *   first converted byte of @p s1 that differs minus the value of the converted
 *   byte at the same offset of @p s2, both as @p{unsigned char}.
 *   @traced_from{SRQ_LIBC_STRING_033}
 *   @traces_to{LLRQ_LIBC_STRCASECMP_STRNCASECMP_01,
 *     LLRQ_LIBC_STRCASECMP_STRNCASECMP_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCASECMP_STRNCASECMP_01}: @p strncasecmp() shall compare
 *   the results of @p fold_case() for the bytes of @p s1 and @p s2 at the same
 *   offset, from the first, until they differ, the byte of @p s1 is the null
 *   byte, or @p n pairs are compared.
 *   @traced_from{HLRQ_LIBC_STRCASECMP_STRNCASECMP_01,
 *     HLRQ_LIBC_STRCASECMP_STRNCASECMP_02}
 * - @llrid{LLRQ_LIBC_STRCASECMP_STRNCASECMP_02}: If the comparison stops before
 *   @p n pairs are compared, @p strncasecmp() shall return the result of
 *   @p fold_case() for the byte of @p s1 minus its result for the byte of @p s2
 *   at that offset.
 *   @traced_from{HLRQ_LIBC_STRCASECMP_STRNCASECMP_01,
 *     HLRQ_LIBC_STRCASECMP_STRNCASECMP_02}
 * - @llrid{LLRQ_LIBC_STRCASECMP_STRNCASECMP_03}: If @p n pairs of bytes are
 *   compared, @p strncasecmp() shall return @p 0.
 *   @traced_from{HLRQ_LIBC_STRCASECMP_STRNCASECMP_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCASECMP_STRNCASECMP_01}
 * 2. Set @p result to @p 0. @llrref{LLRQ_LIBC_STRCASECMP_STRNCASECMP_03}
 * 3. While @p i is less than @p n, @p{s1[i]} is not equal to @p{'\0'} and the
 *    result of @p fold_case() for @p{s1[i]} is equal to its result for
 *    @p{s2[i]}: @llrref{LLRQ_LIBC_STRCASECMP_STRNCASECMP_01}
 *    1. Increment @p i.
 * 4. If @p i is less than @p n: @llrref{LLRQ_LIBC_STRCASECMP_STRNCASECMP_02}
 *    1. Set @p result to the result of @p fold_case() for @p{s1[i]} minus its
 *       result for @p{s2[i]}.
 * 5. Return @p result. @llrref{LLRQ_LIBC_STRCASECMP_STRNCASECMP_02},
 *    @llrref{LLRQ_LIBC_STRCASECMP_STRNCASECMP_03}
 *
 * @calls
 * - fold_case()
 */
int strncasecmp(const char *s1, const char *s2, size_t n)
{
    size_t i = 0U;
    int result = 0;

    while ((i < n) && (s1[i] != '\0') &&
           (fold_case(s1[i]) == fold_case(s2[i]))) {
        i++;
    }
    if (i < n) {
        result = fold_case(s1[i]) - fold_case(s2[i]);
    }
    return result;
}
