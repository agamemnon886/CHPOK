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
 * all if/else/loop bodies; essentially Boolean conditions; no restrict
 * qualifiers.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: strtok_r()
 * doesn't modify its parameter; deviations are documented where a
 * guideline can't be followed.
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
 * Modified by Kirill Brazhnikov, 2026-12-07: strtok_r() is an external
 * function, declared in <string.h>, with the parameters of the standard (s,
 * sep, state); it walks the string with strspn() and strcspn() instead of
 * pointers (the deviation from Rule 18.4 is removed); the requirements and the
 * design links of the functions.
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
 * strtok_r() and strtok() of libc.
 */

#include <string.h>

/**
 * @funcname strtok_r
 *
 * @description
 * Gives the next token of a string, a run of bytes that are not bytes of a
 * string of separators, and ends it with a null byte; the position where the
 * next scan starts is kept at state (POSIX.1-2024). The string to scan is s, or
 * the one at state if s is NULL.
 *
 * @params
 * @table
 * @row{s, char *, [in,out] The string to scan, or NULL to go on with the one at
 *   state (the separator after a token is replaced with a null byte).}
 * @row{sep, const char *, [in] The separators.}
 * @row{state, char **, [in,out] The position where the next scan starts, kept
 *   between the calls.}
 * @endtable
 *
 * @return A pointer to the token, or NULL if there is none left.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, char *, The string to scan}
 * @row{token, char *, The token found}
 * @row{start, size_t, The number of separators before the token}
 * @row{end, size_t, The length of the token}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOK_STRTOK_R_01}: If the string to scan, @p s or, if
 *   @p s is @p NULL, the string at @p{*state}, holds a byte that is not a byte
 *   of @p sep, @p strtok_r() shall return a pointer to the first such byte, the
 *   start of the token.
 *   @traced_from{SRQ_LIBC_STRING_030}
 *   @traces_to{LLRQ_LIBC_STRTOK_STRTOK_R_01, LLRQ_LIBC_STRTOK_STRTOK_R_04}
 * - @hlrid{HLRQ_LIBC_STRTOK_STRTOK_R_02}: If the token is followed by a byte of
 *   @p sep, @p strtok_r() shall replace that byte with a null byte and set
 *   @p{*state} to the address of the next byte.
 *   @traced_from{SRQ_LIBC_STRING_030}
 *   @traces_to{LLRQ_LIBC_STRTOK_STRTOK_R_06}
 * - @hlrid{HLRQ_LIBC_STRTOK_STRTOK_R_03}: If the token ends at the null byte of
 *   the string to scan, @p strtok_r() shall set @p{*state} to @p NULL.
 *   @traced_from{SRQ_LIBC_STRING_030}
 *   @traces_to{LLRQ_LIBC_STRTOK_STRTOK_R_05}
 * - @hlrid{HLRQ_LIBC_STRTOK_STRTOK_R_04}: If the string to scan holds no byte
 *   that is not a byte of @p sep, @p strtok_r() shall return @p NULL and set
 *   @p{*state} to @p NULL.
 *   @traced_from{SRQ_LIBC_STRING_030}
 *   @traces_to{LLRQ_LIBC_STRTOK_STRTOK_R_01, LLRQ_LIBC_STRTOK_STRTOK_R_03}
 * - @hlrid{HLRQ_LIBC_STRTOK_STRTOK_R_05}: If @p s and @p{*state} are both
 *   @p NULL, @p strtok_r() shall return @p NULL and leave @p{*state} as it is.
 *   @traced_from{SRQ_LIBC_STRING_030}
 *   @traces_to{LLRQ_LIBC_STRTOK_STRTOK_R_01, LLRQ_LIBC_STRTOK_STRTOK_R_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOK_STRTOK_R_01}: If and only if @p s is @p NULL,
 *   @p strtok_r() shall scan the string at @p{*state} instead of the one at
 *   @p s.
 *   @traced_from{HLRQ_LIBC_STRTOK_STRTOK_R_01, HLRQ_LIBC_STRTOK_STRTOK_R_04,
 *     HLRQ_LIBC_STRTOK_STRTOK_R_05}
 * - @llrid{LLRQ_LIBC_STRTOK_STRTOK_R_02}: If the string to scan is @p NULL,
 *   @p strtok_r() shall return @p NULL without changing @p{*state}.
 *   @traced_from{HLRQ_LIBC_STRTOK_STRTOK_R_05}
 * - @llrid{LLRQ_LIBC_STRTOK_STRTOK_R_03}: If the string to scan is not @p NULL
 *   and its byte at the offset that @p strspn() returns for it and @p sep is
 *   the null byte, @p strtok_r() shall set @p{*state} to @p NULL and return
 *   @p NULL.
 *   @traced_from{HLRQ_LIBC_STRTOK_STRTOK_R_04}
 * - @llrid{LLRQ_LIBC_STRTOK_STRTOK_R_04}: If the string to scan is not @p NULL
 *   and its byte at the offset that @p strspn() returns for it and @p sep is
 *   not the null byte, @p strtok_r() shall call @p strcspn() once with the
 *   address of that byte, the token, and @p sep, and return the token.
 *   @traced_from{HLRQ_LIBC_STRTOK_STRTOK_R_01}
 * - @llrid{LLRQ_LIBC_STRTOK_STRTOK_R_05}: If the byte of the token at the
 *   offset that @p strcspn() returns is the null byte, @p strtok_r() shall set
 *   @p{*state} to @p NULL.
 *   @traced_from{HLRQ_LIBC_STRTOK_STRTOK_R_03}
 * - @llrid{LLRQ_LIBC_STRTOK_STRTOK_R_06}: If the byte of the token at the
 *   offset that @p strcspn() returns is not the null byte, @p strtok_r() shall
 *   store a null byte in it and set @p{*state} to the address of the next byte.
 *   @traced_from{HLRQ_LIBC_STRTOK_STRTOK_R_02}
 *
 * @design
 * 1. Set @p p to @p s. @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_01}
 * 2. Set @p token to @p NULL. @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_02},
 *    @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_03}
 * 3. If @p p is @p NULL: @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_01}
 *    1. Set @p p to @p{*state}.
 * 4. If @p p is not @p NULL: @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_03},
 *    @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_04}
 *    1. Call @p strspn() with the arguments @p p and @p sep, and store the
 *       result in @p start.
 *    2. If @p{p[start]} is equal to @p{'\0'}:
 *       @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_03}
 *       1. Set @p{*state} to @p NULL.
 *    3. Otherwise: @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_04}
 *       1. Set @p token to the address of @p{p[start]}.
 *       2. Call @p strcspn() with the arguments @p token and @p sep, and store
 *          the result in @p end.
 *       3. If @p{token[end]} is equal to @p{'\0'}:
 *          @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_05}
 *          1. Set @p{*state} to @p NULL.
 *       4. Otherwise: @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_06}
 *          1. Set @p{token[end]} to @p{'\0'}.
 *          2. Set @p{*state} to the address of @p{token[end + 1U]}.
 * 5. Return @p token. @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_02},
 *    @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_03},
 *    @llrref{LLRQ_LIBC_STRTOK_STRTOK_R_04}
 *
 * @calls
 * - strspn()
 * - strcspn()
 */
char *strtok_r(char *s, const char *sep, char **state)
{
    char *p = s;
    char *token = NULL;
    size_t start;
    size_t end;

    if (p == NULL) {
        p = *state;
    }
    if (p != NULL) {
        start = strspn(p, sep);
        if (p[start] == '\0') {
            /* Only separators: no token left. */
            *state = NULL;
        } else {
            token = &p[start];
            end = strcspn(token, sep);
            if (token[end] == '\0') {
                /* The last token of the string. */
                *state = NULL;
            } else {
                token[end] = '\0';
                *state = &token[end + 1U];
            }
        }
    }
    return token;
}

/**
 * @funcname strtok
 *
 * @description
 * Gives the next token of a string, as strtok_r() does, keeping the position
 * where the next scan starts in an object of the library between the calls (C
 * standard); so it is not safe to call from several processes at the same time
 * (strtok_r() is).
 *
 * @params
 * @table
 * @row{s, char *, [in,out] The string to scan, or NULL to go on with the one of
 *   the previous calls (the separator after a token is replaced with a null
 *   byte).}
 * @row{sep, const char *, [in] The separators.}
 * @endtable
 *
 * @return A pointer to the token, or NULL if there is none left.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{state, static char *, The position where the next scan starts}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOK_STRTOK_01}: @p strtok() shall return the token that
 *   @p strtok_r() returns for @p s and @p sep with a position of the next scan
 *   that the library keeps between the calls of @p strtok(), @p NULL before the
 *   first one, and replace the separator after the token as @p strtok_r() does.
 *   @traced_from{SRQ_LIBC_STRING_029}
 *   @traces_to{LLRQ_LIBC_STRTOK_STRTOK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOK_STRTOK_01}: @p strtok() shall return the result of
 *   one call of @p strtok_r() with @p s, @p sep and the address of its static
 *   object @p state.
 *   @traced_from{HLRQ_LIBC_STRTOK_STRTOK_01}
 *
 * @design
 * 1. Call @p strtok_r() with the arguments @p s, @p sep and the address of
 *    @p state, and return its result. @llrref{LLRQ_LIBC_STRTOK_STRTOK_01}
 *
 * @calls
 * - strtok_r()
 */
char *strtok(char *s, const char *sep)
{
    static char *state = NULL;

    return strtok_r(s, sep, &state);
}
