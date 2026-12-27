/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: the steps of the design use
 * the phrases of README.md ("is greater than or equal to", "is less than
 * or equal to", "and return its result").
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * strcoll() and strxfrm() of libc: the collation of strings in the C locale,
 * the order of their bytes.
 */

/**
 * @file
 * strcoll() and strxfrm() of libc.
 */

#include <string.h>

/**
 * @funcname strcoll
 *
 * @description
 * Compares two strings in the collation order of the locale (C standard). In
 * the C locale, the only locale of the library, it is the order of their bytes
 * as unsigned char, as for strcmp().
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
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCOLL_STRCOLL_01}: If the strings at @p s1 and @p s2 are
 *   equal, @p strcoll() shall return @p 0.
 *   @traced_from{SRQ_LIBC_STRING_010}
 *   @traces_to{LLRQ_LIBC_STRCOLL_STRCOLL_01}
 * - @hlrid{HLRQ_LIBC_STRCOLL_STRCOLL_02}: If the strings at @p s1 and @p s2
 *   differ, @p strcoll() shall return the value of the first byte of @p s1 that
 *   differs minus the value of the byte at the same offset of @p s2, both as
 *   @p{unsigned char}.
 *   @traced_from{SRQ_LIBC_STRING_010}
 *   @traces_to{LLRQ_LIBC_STRCOLL_STRCOLL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCOLL_STRCOLL_01}: @p strcoll() shall return the result
 *   of one call of @p strcmp() with @p s1 and @p s2.
 *   @traced_from{HLRQ_LIBC_STRCOLL_STRCOLL_01, HLRQ_LIBC_STRCOLL_STRCOLL_02}
 *
 * @design
 * 1. Call @p strcmp() with the arguments @p s1 and @p s2, and return its
 *    result. @llrref{LLRQ_LIBC_STRCOLL_STRCOLL_01}
 *
 * @calls
 * - strcmp()
 */
int strcoll(const char *s1, const char *s2)
{
    return strcmp(s1, s2);
}

/**
 * @funcname strxfrm
 *
 * @description
 * Transforms a string so that strcmp() orders transformed strings as strcoll()
 * orders the original ones, and stores the result if it fits in n bytes (C
 * standard). In the C locale the transformed string is the string itself.
 *
 * @params
 * @table
 * @row{s1, char *, [out] The array of the result (NULL is allowed if n is 0).}
 * @row{s2, const char *, [in] The string.}
 * @row{n, size_t, [in] The size of the array at s1.}
 * @endtable
 *
 * @return The length of the transformed string, the length of s2; if it is n or
 * more, nothing is stored.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{len, size_t, The length of s2}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRCOLL_STRXFRM_01}: If the length of the string at @p s2
 *   is less than @p n, @p strxfrm() shall copy that string, its null byte
 *   included, into @p s1 and return its length.
 *   @traced_from{SRQ_LIBC_STRING_031}
 *   @traces_to{LLRQ_LIBC_STRCOLL_STRXFRM_01}
 * - @hlrid{HLRQ_LIBC_STRCOLL_STRXFRM_02}: If the length of the string at @p s2
 *   is not less than @p n, @p strxfrm() shall store nothing at @p s1 and return
 *   the length of that string.
 *   @traced_from{SRQ_LIBC_STRING_031}
 *   @traces_to{LLRQ_LIBC_STRCOLL_STRXFRM_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRCOLL_STRXFRM_01}: If the length that @p strlen()
 *   returns for @p s2 is less than @p n, @p strxfrm() shall call @p memcpy()
 *   once with @p s1, @p s2 and that length plus 1, and return that length.
 *   @traced_from{HLRQ_LIBC_STRCOLL_STRXFRM_01}
 * - @llrid{LLRQ_LIBC_STRCOLL_STRXFRM_02}: If the length that @p strlen()
 *   returns for @p s2 is not less than @p n, @p strxfrm() shall return that
 *   length without calling @p memcpy().
 *   @traced_from{HLRQ_LIBC_STRCOLL_STRXFRM_02}
 *
 * @design
 * 1. Call @p strlen() with the argument @p s2, and store the result in @p len.
 *    @llrref{LLRQ_LIBC_STRCOLL_STRXFRM_01},
 *    @llrref{LLRQ_LIBC_STRCOLL_STRXFRM_02}
 * 2. If @p len is less than @p n: @llrref{LLRQ_LIBC_STRCOLL_STRXFRM_01}
 *    1. Call @p memcpy() with the arguments @p s1, @p s2 and @p{len + 1U}.
 * 3. Return @p len. @llrref{LLRQ_LIBC_STRCOLL_STRXFRM_01},
 *    @llrref{LLRQ_LIBC_STRCOLL_STRXFRM_02}
 *
 * @calls
 * - strlen()
 * - memcpy()
 */
size_t strxfrm(char *s1, const char *s2, size_t n)
{
    size_t len = strlen(s2);

    if (len < n) {
        (void) memcpy(s1, s2, len + 1U);
    }
    return len;
}
