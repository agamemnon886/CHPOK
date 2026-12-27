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
 * unsigned constants; strchr() and strrchr() convert c to char, as in the
 * C standard (on x86_64 they didn't find characters above 0x7f);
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
 * links of the functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strchr() and strrchr() of libc.
 */

#include <string.h>
#include <stdbool.h>

/**
 * @funcname strchr
 *
 * @description
 * Finds the first occurrence of a byte in a string, its null byte included (C
 * standard).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @row{c, int, [in] The byte to find (converted to char).}
 * @endtable
 *
 * @return A pointer to the first occurrence of c in s, or NULL if there is
 * none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ch, const char, The byte to find}
 * @row{i, size_t, The offset of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCHR_STRCHR_01}: If @p c converted to @p char occurs in
 *   the string at @p s, its null byte included, @p strchr() shall return a
 *   pointer to its first occurrence.
 *   @traced_from{SRQ_LIBC_STRING_008}
 *   @traces_to{LLRQ_LIBC_STRCHR_STRCHR_01, LLRQ_LIBC_STRCHR_STRCHR_02}
 * - @hlrid{HLRQ_LIBC_STRCHR_STRCHR_02}: If @p c converted to @p char doesn't
 *   occur in the string at @p s, its null byte included, @p strchr() shall
 *   return @p NULL.
 *   @traced_from{SRQ_LIBC_STRING_008}
 *   @traces_to{LLRQ_LIBC_STRCHR_STRCHR_01, LLRQ_LIBC_STRCHR_STRCHR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCHR_STRCHR_01}: @p strchr() shall compare the bytes of
 *   @p s, from the first, with @p c converted to @p char, until a byte is equal
 *   to it or is the null byte.
 *   @traced_from{HLRQ_LIBC_STRCHR_STRCHR_01, HLRQ_LIBC_STRCHR_STRCHR_02}
 * - @llrid{LLRQ_LIBC_STRCHR_STRCHR_02}: If the byte where the comparison stops
 *   is equal to @p c converted to @p char, @p strchr() shall return its
 *   address.
 *   @traced_from{HLRQ_LIBC_STRCHR_STRCHR_01}
 * - @llrid{LLRQ_LIBC_STRCHR_STRCHR_03}: If the byte where the comparison stops
 *   is not equal to @p c converted to @p char, @p strchr() shall return
 *   @p NULL.
 *   @traced_from{HLRQ_LIBC_STRCHR_STRCHR_02}
 *
 * @design
 * 1. Set @p ch to @p{(char)c}. @llrref{LLRQ_LIBC_STRCHR_STRCHR_01}
 * 2. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCHR_STRCHR_01}
 * 3. While @p{s[i]} is not equal to @p{'\0'} and @p{s[i]} is not equal to
 *    @p ch: @llrref{LLRQ_LIBC_STRCHR_STRCHR_01}
 *    1. Increment @p i.
 * 4. If @p{s[i]} is equal to @p ch: @llrref{LLRQ_LIBC_STRCHR_STRCHR_02}
 *    1. Return the address of @p{s[i]}, as @p{char *}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_STRCHR_STRCHR_03}
 *    1. Return @p NULL.
 *
 * @calls
 * None.
 */
char *strchr(const char *s, int c)
{
    /* As in the C standard, c is converted to char. */
    const char ch = (char) c;
    size_t i = 0U;

    while ((s[i] != '\0') && (s[i] != ch)) {
        i++;
    }
    if (s[i] == ch) {
        /*
         * MISRA C:2025 Rule 11.8 deviation: the standard strchr() returns a
         * pointer to char into the string it gets as a pointer to const.
         */
        return (char *) &s[i];
    } else {
        return NULL;
    }
}

/**
 * @funcname strrchr
 *
 * @description
 * Finds the last occurrence of a byte in a string, its null byte included (C
 * standard).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @row{c, int, [in] The byte to find (converted to char).}
 * @endtable
 *
 * @return A pointer to the last occurrence of c in s, or NULL if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ch, const char, The byte to find}
 * @row{res, const char *, The last occurrence found}
 * @row{i, size_t, The offset of the byte}
 * @row{done, bool, Whether the null byte is reached}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCHR_STRRCHR_01}: If @p c converted to @p char occurs in
 *   the string at @p s, its null byte included, @p strrchr() shall return a
 *   pointer to its last occurrence.
 *   @traced_from{SRQ_LIBC_STRING_026}
 *   @traces_to{LLRQ_LIBC_STRCHR_STRRCHR_01, LLRQ_LIBC_STRCHR_STRRCHR_02}
 * - @hlrid{HLRQ_LIBC_STRCHR_STRRCHR_02}: If @p c converted to @p char doesn't
 *   occur in the string at @p s, its null byte included, @p strrchr() shall
 *   return @p NULL.
 *   @traced_from{SRQ_LIBC_STRING_026}
 *   @traces_to{LLRQ_LIBC_STRCHR_STRRCHR_01, LLRQ_LIBC_STRCHR_STRRCHR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCHR_STRRCHR_01}: @p strrchr() shall compare each byte
 *   of @p s, from the first to the null byte, with @p c converted to @p char.
 *   @traced_from{HLRQ_LIBC_STRCHR_STRRCHR_01, HLRQ_LIBC_STRCHR_STRRCHR_02}
 * - @llrid{LLRQ_LIBC_STRCHR_STRRCHR_02}: If a byte that @p strrchr() compares
 *   is equal to @p c converted to @p char, @p strrchr() shall return the
 *   address of the last such byte.
 *   @traced_from{HLRQ_LIBC_STRCHR_STRRCHR_01}
 * - @llrid{LLRQ_LIBC_STRCHR_STRRCHR_03}: If no byte that @p strrchr() compares
 *   is equal to @p c converted to @p char, @p strrchr() shall return @p NULL.
 *   @traced_from{HLRQ_LIBC_STRCHR_STRRCHR_02}
 *
 * @design
 * 1. Set @p ch to @p{(char)c}. @llrref{LLRQ_LIBC_STRCHR_STRRCHR_01}
 * 2. Set @p res to @p NULL. @llrref{LLRQ_LIBC_STRCHR_STRRCHR_03}
 * 3. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCHR_STRRCHR_01}
 * 4. Set @p done to @p false. @llrref{LLRQ_LIBC_STRCHR_STRRCHR_01}
 * 5. While @p done is @p false: @llrref{LLRQ_LIBC_STRCHR_STRRCHR_01}
 *    1. If @p{s[i]} is equal to @p ch: @llrref{LLRQ_LIBC_STRCHR_STRRCHR_02}
 *       1. Set @p res to the address of @p{s[i]}.
 *    2. If @p{s[i]} is equal to @p{'\0'}:
 *       1. Set @p done to @p true.
 *    3. Otherwise:
 *       1. Increment @p i.
 * 6. Return @p res, as @p{char *}. @llrref{LLRQ_LIBC_STRCHR_STRRCHR_02},
 *    @llrref{LLRQ_LIBC_STRCHR_STRRCHR_03}
 *
 * @calls
 * None.
 */
char *strrchr(const char *s, int c)
{
    /* As in the C standard, c is converted to char. */
    const char ch = (char) c;
    const char *res = NULL;
    size_t i = 0U;
    bool done = false;

    /* The terminating null byte is a part of the string. */
    while (!done) {
        if (s[i] == ch) {
            res = &s[i];
        }
        if (s[i] == '\0') {
            done = true;
        } else {
            i++;
        }
    }
    /*
     * MISRA C:2025 Rule 11.8 deviation: the standard strrchr() returns a
     * pointer to char into the string it gets as a pointer to const.
     */
    return (char *) res;
}
