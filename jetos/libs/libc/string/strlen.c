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
 * all if/else/loop bodies.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * that doesn't modify the parameter.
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
 * Modified by Kirill Brazhnikov, 2026-12-07: strnlen() is added; the
 * requirements and the design links of the functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strlen() and strnlen() of libc.
 */

#include <string.h>

/**
 * @funcname strlen
 *
 * @description
 * Gives the length of a string (C standard).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return The number of bytes before the null byte.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{len, size_t, The length}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRLEN_STRLEN_01}: @p strlen() shall return the number of
 *   bytes of the string at @p s before its null byte.
 *   @traced_from{SRQ_LIBC_STRING_020}
 *   @traces_to{LLRQ_LIBC_STRLEN_STRLEN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRLEN_STRLEN_01}: @p strlen() shall count the bytes of
 *   @p s from the first until the null byte, and return their number.
 *   @traced_from{HLRQ_LIBC_STRLEN_STRLEN_01}
 *
 * @design
 * 1. Set @p len to @p{0U}. @llrref{LLRQ_LIBC_STRLEN_STRLEN_01}
 * 2. While @p{s[len]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_STRLEN_STRLEN_01}
 *    1. Increment @p len.
 * 3. Return @p len. @llrref{LLRQ_LIBC_STRLEN_STRLEN_01}
 *
 * @calls
 * None.
 */
size_t strlen(const char *s)
{
    size_t len = 0U;

    while (s[len] != '\0') {
        len++;
    }
    return len;
}

/**
 * @funcname strnlen
 *
 * @description
 * Gives the length of a string, at most maxlen, reading at most maxlen bytes
 * (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string, or an array of maxlen bytes or more.}
 * @row{maxlen, size_t, [in] The largest length, and the most bytes to read.}
 * @endtable
 *
 * @return The number of bytes before the null byte, or maxlen if there is no
 * null byte in the first maxlen bytes.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{len, size_t, The length}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRLEN_STRNLEN_01}: If one of the first @p maxlen bytes at
 *   @p s is a null byte, @p strnlen() shall return the number of bytes before
 *   the first one.
 *   @traced_from{SRQ_LIBC_STRING_021}
 *   @traces_to{LLRQ_LIBC_STRLEN_STRNLEN_01}
 * - @hlrid{HLRQ_LIBC_STRLEN_STRNLEN_02}: If none of the first @p maxlen bytes
 *   at @p s is a null byte, @p strnlen() shall return @p maxlen, reading no
 *   byte after the first @p maxlen.
 *   @traced_from{SRQ_LIBC_STRING_021}
 *   @traces_to{LLRQ_LIBC_STRLEN_STRNLEN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRLEN_STRNLEN_01}: @p strnlen() shall count the bytes of
 *   @p s from the first until a null byte or until @p maxlen bytes are counted,
 *   reading only the bytes counted and that null byte, and return their number.
 *   @traced_from{HLRQ_LIBC_STRLEN_STRNLEN_01, HLRQ_LIBC_STRLEN_STRNLEN_02}
 *
 * @design
 * 1. Set @p len to @p{0U}. @llrref{LLRQ_LIBC_STRLEN_STRNLEN_01}
 * 2. While @p len is less than @p maxlen and @p{s[len]} is not equal to
 *    @p{'\0'}: @llrref{LLRQ_LIBC_STRLEN_STRNLEN_01}
 *    1. Increment @p len.
 * 3. Return @p len. @llrref{LLRQ_LIBC_STRLEN_STRNLEN_01}
 *
 * @calls
 * None.
 */
size_t strnlen(const char *s, size_t maxlen)
{
    size_t len = 0U;

    while ((len < maxlen) && (s[len] != '\0')) {
        len++;
    }
    return len;
}
