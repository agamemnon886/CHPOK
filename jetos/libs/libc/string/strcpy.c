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
 * all if/else/loop bodies; U suffixes for unsigned constants; no restrict
 * qualifiers; strncpy() writes exactly n bytes (it wrote one null
 * character more, past the end of the destination).
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * that doesn't modify the parameters.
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
 * Modified by Kirill Brazhnikov, 2026-12-07: stpcpy() and stpncpy() are added,
 * and strcpy() and strncpy() call them; the parameters have the names of the
 * standard (s1, s2, n); the requirements and the design links of the functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * stpcpy(), strcpy(), stpncpy() and strncpy() of libc.
 */

#include <string.h>

/**
 * @funcname stpcpy
 *
 * @description
 * Copies a string, its null byte included, and gives the end of the copy
 * (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{s1, char *, [out] The array, large enough for the string.}
 * @row{s2, const char *, [in] The string.}
 * @endtable
 *
 * @return A pointer to the null byte copied into s1.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The offset of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCPY_STPCPY_01}: @p stpcpy() shall copy the string at
 *   @p s2, its null byte included, into @p s1 and return a pointer to the null
 *   byte copied into @p s1.
 *   @traced_from{SRQ_LIBC_STRING_011}
 *   @traces_to{LLRQ_LIBC_STRCPY_STPCPY_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCPY_STPCPY_01}: @p stpcpy() shall store the bytes of
 *   @p s2 before its null byte at @p s1 from offset 0 on, then a null byte
 *   after them, and return the address of that null byte.
 *   @traced_from{HLRQ_LIBC_STRCPY_STPCPY_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCPY_STPCPY_01}
 * 2. While @p{s2[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_STRCPY_STPCPY_01}
 *    1. Set @p{s1[i]} to @p{s2[i]}.
 *    2. Increment @p i.
 * 3. Set @p{s1[i]} to @p{'\0'}. @llrref{LLRQ_LIBC_STRCPY_STPCPY_01}
 * 4. Return the address of @p{s1[i]}. @llrref{LLRQ_LIBC_STRCPY_STPCPY_01}
 *
 * @calls
 * None.
 */
char *stpcpy(char *s1, const char *s2)
{
    size_t i = 0U;

    while (s2[i] != '\0') {
        s1[i] = s2[i];
        i++;
    }
    s1[i] = '\0';
    return &s1[i];
}

/**
 * @funcname strcpy
 *
 * @description
 * Copies a string, its null byte included (C standard).
 *
 * @params
 * @table
 * @row{s1, char *, [out] The array, large enough for the string.}
 * @row{s2, const char *, [in] The string.}
 * @endtable
 *
 * @return s1.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCPY_STRCPY_01}: @p strcpy() shall copy the string at
 *   @p s2, its null byte included, into @p s1 and return @p s1.
 *   @traced_from{SRQ_LIBC_STRING_011}
 *   @traces_to{LLRQ_LIBC_STRCPY_STRCPY_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCPY_STRCPY_01}: @p strcpy() shall call @p stpcpy() once
 *   with @p s1 and @p s2, and return @p s1.
 *   @traced_from{HLRQ_LIBC_STRCPY_STRCPY_01}
 *
 * @design
 * 1. Call @p stpcpy() with the arguments @p s1 and @p s2.
 *    @llrref{LLRQ_LIBC_STRCPY_STRCPY_01}
 * 2. Return @p s1. @llrref{LLRQ_LIBC_STRCPY_STRCPY_01}
 *
 * @calls
 * - stpcpy()
 */
char *strcpy(char *s1, const char *s2)
{
    (void) stpcpy(s1, s2);
    return s1;
}

/**
 * @funcname stpncpy
 *
 * @description
 * Copies at most n bytes of a string and fills the rest of the n bytes with
 * null bytes (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{s1, char *, [out] The array of at least n bytes.}
 * @row{s2, const char *, [in] The string.}
 * @row{n, size_t, [in] The number of bytes to write.}
 * @endtable
 *
 * @return A pointer to the first null byte written into s1, or @p{&s1[n]} if
 * none is.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The offset of the byte}
 * @row{end, size_t, The number of bytes copied from s2}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCPY_STPNCPY_01}: If the string at @p s2 is shorter than
 *   @p n bytes, @p stpncpy() shall copy it into @p s1, fill the rest of the
 *   first @p n bytes at @p s1 with null bytes, and return a pointer to the
 *   first null byte written.
 *   @traced_from{SRQ_LIBC_STRING_024}
 *   @traces_to{LLRQ_LIBC_STRCPY_STPNCPY_01, LLRQ_LIBC_STRCPY_STPNCPY_02,
 *     LLRQ_LIBC_STRCPY_STPNCPY_03}
 * - @hlrid{HLRQ_LIBC_STRCPY_STPNCPY_02}: If the string at @p s2 has @p n bytes
 *   or more, @p stpncpy() shall copy its first @p n bytes into @p s1 and return
 *   @p{&s1[n]}.
 *   @traced_from{SRQ_LIBC_STRING_024}
 *   @traces_to{LLRQ_LIBC_STRCPY_STPNCPY_01, LLRQ_LIBC_STRCPY_STPNCPY_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCPY_STPNCPY_01}: @p stpncpy() shall store the bytes of
 *   @p s2 before its null byte, at most @p n of them, at @p s1 from offset 0
 *   on.
 *   @traced_from{HLRQ_LIBC_STRCPY_STPNCPY_01, HLRQ_LIBC_STRCPY_STPNCPY_02}
 * - @llrid{LLRQ_LIBC_STRCPY_STPNCPY_02}: @p stpncpy() shall store null bytes in
 *   the rest of the first @p n bytes at @p s1, after the bytes copied from
 *   @p s2.
 *   @traced_from{HLRQ_LIBC_STRCPY_STPNCPY_01}
 * - @llrid{LLRQ_LIBC_STRCPY_STPNCPY_03}: @p stpncpy() shall return the address
 *   of the byte of @p s1 at the offset of the number of bytes copied from
 *   @p s2.
 *   @traced_from{HLRQ_LIBC_STRCPY_STPNCPY_01, HLRQ_LIBC_STRCPY_STPNCPY_02}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRCPY_STPNCPY_01}
 * 2. While @p i is less than @p n and @p{s2[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_STRCPY_STPNCPY_01}
 *    1. Set @p{s1[i]} to @p{s2[i]}.
 *    2. Increment @p i.
 * 3. Set @p end to @p i. @llrref{LLRQ_LIBC_STRCPY_STPNCPY_03}
 * 4. While @p i is less than @p n: @llrref{LLRQ_LIBC_STRCPY_STPNCPY_02}
 *    1. Set @p{s1[i]} to @p{'\0'}.
 *    2. Increment @p i.
 * 5. Return the address of @p{s1[end]}. @llrref{LLRQ_LIBC_STRCPY_STPNCPY_03}
 *
 * @calls
 * None.
 */
char *stpncpy(char *s1, const char *s2, size_t n)
{
    size_t i = 0U;
    size_t end;

    while ((i < n) && (s2[i] != '\0')) {
        s1[i] = s2[i];
        i++;
    }
    end = i;
    /* The rest of the n bytes are filled with null bytes. */
    while (i < n) {
        s1[i] = '\0';
        i++;
    }
    return &s1[end];
}

/**
 * @funcname strncpy
 *
 * @description
 * Copies at most n bytes of a string and fills the rest of the n bytes with
 * null bytes (C standard).
 *
 * @params
 * @table
 * @row{s1, char *, [out] The array of at least n bytes.}
 * @row{s2, const char *, [in] The string.}
 * @row{n, size_t, [in] The number of bytes to write.}
 * @endtable
 *
 * @return s1.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCPY_STRNCPY_01}: If the string at @p s2 is shorter than
 *   @p n bytes, @p strncpy() shall copy it into @p s1, fill the rest of the
 *   first @p n bytes at @p s1 with null bytes, and return @p s1.
 *   @traced_from{SRQ_LIBC_STRING_024}
 *   @traces_to{LLRQ_LIBC_STRCPY_STRNCPY_01}
 * - @hlrid{HLRQ_LIBC_STRCPY_STRNCPY_02}: If the string at @p s2 has @p n bytes
 *   or more, @p strncpy() shall copy its first @p n bytes into @p s1 and return
 *   @p s1.
 *   @traced_from{SRQ_LIBC_STRING_024}
 *   @traces_to{LLRQ_LIBC_STRCPY_STRNCPY_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCPY_STRNCPY_01}: @p strncpy() shall call @p stpncpy()
 *   once with @p s1, @p s2 and @p n, and return @p s1.
 *   @traced_from{HLRQ_LIBC_STRCPY_STRNCPY_01, HLRQ_LIBC_STRCPY_STRNCPY_02}
 *
 * @design
 * 1. Call @p stpncpy() with the arguments @p s1, @p s2 and @p n.
 *    @llrref{LLRQ_LIBC_STRCPY_STRNCPY_01}
 * 2. Return @p s1. @llrref{LLRQ_LIBC_STRCPY_STRNCPY_01}
 *
 * @calls
 * - stpncpy()
 */
char *strncpy(char *s1, const char *s2, size_t n)
{
    (void) stpncpy(s1, s2, n);
    return s1;
}
