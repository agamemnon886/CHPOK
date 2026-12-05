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
 */

/**
 * @file
 * strcmp() and strncmp() of libpok.
 */

#include <string.h>

/**
 * @funcname strcmp
 *
 * @description
 * Compares two strings (C standard).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The first string.}
 * @row{s2, const char *, [in] The second string.}
 * @endtable
 *
 * @return 0 if they are equal, otherwise the difference of the first characters
 *         that differ (as unsigned char).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @row{str1, const unsigned char *, The first string, as unsigned char}
 * @row{str2, const unsigned char *, The second string, as unsigned char}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p str1 to @p{(const unsigned char *)s1}.
 * 2. Set @p str2 to @p{(const unsigned char *)s2}.
 * 3. Set @p i to @p{0U}.
 * 4. While @p{str1[i]} is not equal to @p{0U} and @p{str1[i]} is equal to
 *    @p{str2[i]}:
 *    1. Increment @p i.
 * 5. Return @p{(int) str1[i] - (int) str2[i]}.
 *
 * @calls
 * None.
 */
int strcmp(const char *s1, const char *s2)
{
    const unsigned char *str1 = (const unsigned char *)s1;
    const unsigned char *str2 = (const unsigned char *)s2;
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
 * Compares two strings, up to n characters (C standard).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The first string.}
 * @row{s2, const char *, [in] The second string.}
 * @row{n, size_t, [in] The maximum number of characters.}
 * @endtable
 *
 * @return 0 if they are equal, otherwise the difference of the first characters
 *         that differ (as unsigned char).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @row{result, int, The result}
 * @row{str1, const unsigned char *, The first string, as unsigned char}
 * @row{str2, const unsigned char *, The second string, as unsigned char}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p str1 to @p{(const unsigned char *)s1}.
 * 2. Set @p str2 to @p{(const unsigned char *)s2}.
 * 3. Set @p i to @p{0U}.
 * 4. Set @p result to @p 0.
 * 5. While @p i is less than @p n and @p{str1[i]} is not equal to @p{0U} and
 *    @p{str1[i]} is equal to @p{str2[i]}:
 *    1. Increment @p i.
 * 6. If @p i is less than @p{n}:
 *    1. Set @p result to @p{(int) str1[i] - (int) str2[i]}.
 * 7. Return @p result.
 *
 * @calls
 * None.
 */
int strncmp(const char *s1, const char *s2, size_t n)
{
    const unsigned char *str1 = (const unsigned char *)s1;
    const unsigned char *str2 = (const unsigned char *)s2;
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
