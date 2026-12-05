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
 */

/**
 * @file
 * strchr() and strrchr() of libpok.
 */

#include <string.h>
#include <stdbool.h>

/**
 * @funcname strchr
 *
 * @description
 * Finds the first occurrence of a character in a string (C standard).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @row{c, int, [in] The character (converted to char).}
 * @endtable
 *
 * @return The address of the character, or NULL if it isn't there.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ch, const char, The character}
 * @row{i, size_t, The index of the character}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p ch to @p{(char)c}.
 * 2. Set @p i to @p{0U}.
 * 3. While @p{s[i]} is not equal to @p{'\0'} and @p{s[i]} is not equal to
 *    @p{ch}:
 *    1. Increment @p i.
 * 4. Return @p{(char*)&s[i]} if @p{s[i]} is equal to @p ch, otherwise @p NULL.
 *
 * @calls
 * None.
 */
char *strchr(const char *s, int c)
{
    // As in the C standard, c is converted to char.
    const char ch = (char)c;
    size_t i = 0U;

    while((s[i] != '\0') && (s[i] != ch)) {
        i++;
    }

    /*
     * MISRA C:2025 Rule 11.8 deviation: the standard strchr() returns a
     * pointer to char into the string it gets as a pointer to const.
     */
    return (s[i] == ch) ? (char*)&s[i] : NULL;
}

/**
 * @funcname strrchr
 *
 * @description
 * Finds the last occurrence of a character in a string; the terminating NUL is
 * a part of the string (C standard).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @row{c, int, [in] The character (converted to char).}
 * @endtable
 *
 * @return The address of the character, or NULL if it isn't there.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ch, const char, The character}
 * @row{done, bool, Whether the end of the string was reached}
 * @row{i, size_t, The index of the character}
 * @row{res, const char *, The last occurrence so far}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p ch to @p{(char)c}.
 * 2. Set @p res to @p NULL.
 * 3. Set @p i to @p{0U}.
 * 4. Set @p done to @p false.
 * 5. While @p done is false:
 *    1. If @p{s[i]} is equal to @p{ch}:
 *       1. Set @p res to the address of @p{s[i]}.
 *    2. If @p{s[i]} is equal to @p{'\0'}:
 *       1. Set @p done to @p true.
 *    3. Otherwise:
 *       1. Increment @p i.
 * 6. Return @p{(char*)res}.
 *
 * @calls
 * None.
 */
char *strrchr(const char *s, int c)
{
    // As in the C standard, c is converted to char.
    const char ch = (char)c;
    const char *res = NULL;
    size_t i = 0U;
    bool done = false;

    // The terminating null character is a part of the string.
    while(!done) {
        if(s[i] == ch) {
            res = &s[i];
        }
        if(s[i] == '\0') {
            done = true;
        }
        else {
            i++;
        }
    }

    /*
     * MISRA C:2025 Rule 11.8 deviation: the standard strrchr() returns a
     * pointer to char into the string it gets as a pointer to const.
     */
    return (char*)res;
}
