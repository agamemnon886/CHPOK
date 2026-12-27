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
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * strlcpy() and strlcat() of libc: the copy and the concatenation of strings
 * that end the result within the size of the array.
 */

/**
 * @file
 * strlcpy() and strlcat() of libc.
 */

#include <string.h>

/**
 * @funcname strlcpy
 *
 * @description
 * Copies a string into an array of dstsize bytes, at most dstsize - 1 of its
 * bytes and a null byte (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{dst, char *, [out] The array.}
 * @row{src, const char *, [in] The string.}
 * @row{dstsize, size_t, [in] The size of the array.}
 * @endtable
 *
 * @return The length of the string at src.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{len, size_t, The length of src}
 * @row{i, size_t, The offset of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRLCPY_STRLCPY_01}: If @p dstsize is not 0, @p strlcpy()
 *   shall copy the bytes of the string at @p src before its null byte, at most
 *   @p dstsize minus 1 of them, into @p dst, end the copy with a null byte, and
 *   return the length of the string at @p src.
 *   @traced_from{SRQ_LIBC_STRING_018}
 *   @traces_to{LLRQ_LIBC_STRLCPY_STRLCPY_01, LLRQ_LIBC_STRLCPY_STRLCPY_02}
 * - @hlrid{HLRQ_LIBC_STRLCPY_STRLCPY_02}: If @p dstsize is 0, @p strlcpy()
 *   shall store nothing at @p dst and return the length of the string at
 *   @p src.
 *   @traced_from{SRQ_LIBC_STRING_018}
 *   @traces_to{LLRQ_LIBC_STRLCPY_STRLCPY_01, LLRQ_LIBC_STRLCPY_STRLCPY_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRLCPY_STRLCPY_01}: @p strlcpy() shall call @p strlen()
 *   once with @p src and return its result.
 *   @traced_from{HLRQ_LIBC_STRLCPY_STRLCPY_01, HLRQ_LIBC_STRLCPY_STRLCPY_02}
 * - @llrid{LLRQ_LIBC_STRLCPY_STRLCPY_02}: If and only if @p dstsize is not 0,
 *   @p strlcpy() shall store the bytes of @p src, at most as many as the result
 *   of @p strlen() and at most @p dstsize minus 1, at @p dst from offset 0 on,
 *   then a null byte after them.
 *   @traced_from{HLRQ_LIBC_STRLCPY_STRLCPY_01, HLRQ_LIBC_STRLCPY_STRLCPY_02}
 *
 * @design
 * 1. Call @p strlen() with the argument @p src, and store the result in @p len.
 *    @llrref{LLRQ_LIBC_STRLCPY_STRLCPY_01}
 * 2. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRLCPY_STRLCPY_02}
 * 3. If @p dstsize is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_STRLCPY_STRLCPY_02}
 *    1. While @p i is less than @p len and @p i is less than @p{dstsize - 1U}:
 *       1. Set @p{dst[i]} to @p{src[i]}.
 *       2. Increment @p i.
 *    2. Set @p{dst[i]} to @p{'\0'}.
 * 4. Return @p len. @llrref{LLRQ_LIBC_STRLCPY_STRLCPY_01}
 *
 * @calls
 * - strlen()
 */
size_t strlcpy(char *dst, const char *src, size_t dstsize)
{
    size_t len = strlen(src);
    size_t i = 0U;

    if (dstsize != 0U) {
        while ((i < len) && (i < (dstsize - 1U))) {
            dst[i] = src[i];
            i++;
        }
        dst[i] = '\0';
    }
    return len;
}

/**
 * @funcname strlcat
 *
 * @description
 * Appends a string to the string in an array of dstsize bytes, keeping the
 * result and its null byte within the array (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{dst, char *, [in,out] The array, which holds the string to append to.}
 * @row{src, const char *, [in] The string to append.}
 * @row{dstsize, size_t, [in] The size of the array.}
 * @endtable
 *
 * @return The length of the string at dst, at most dstsize, plus the length of
 * the string at src.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{dlen, size_t, The length of the string at dst, at most dstsize}
 * @row{slen, size_t, The length of src}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRLCPY_STRLCAT_01}: If the array at @p dst has a null
 *   byte in its first @p dstsize bytes, @p strlcat() shall append to the string
 *   at @p dst the bytes of the string at @p src before its null byte, at most
 *   @p dstsize minus the length of the string at @p dst minus 1 of them, and a
 *   null byte, and return the length of the string at @p dst plus the length of
 *   the string at @p src.
 *   @traced_from{SRQ_LIBC_STRING_019}
 *   @traces_to{LLRQ_LIBC_STRLCPY_STRLCAT_01, LLRQ_LIBC_STRLCPY_STRLCAT_02}
 * - @hlrid{HLRQ_LIBC_STRLCPY_STRLCAT_02}: If the array at @p dst has no null
 *   byte in its first @p dstsize bytes, @p strlcat() shall store nothing at
 *   @p dst and return @p dstsize plus the length of the string at @p src.
 *   @traced_from{SRQ_LIBC_STRING_019}
 *   @traces_to{LLRQ_LIBC_STRLCPY_STRLCAT_01, LLRQ_LIBC_STRLCPY_STRLCAT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRLCPY_STRLCAT_01}: @p strlcat() shall call @p strnlen()
 *   once with @p dst and @p dstsize and @p strlen() once with @p src, and
 *   return the sum of their results.
 *   @traced_from{HLRQ_LIBC_STRLCPY_STRLCAT_01, HLRQ_LIBC_STRLCPY_STRLCAT_02}
 * - @llrid{LLRQ_LIBC_STRLCPY_STRLCAT_02}: If and only if the result of
 *   @p strnlen() is less than @p dstsize, @p strlcat() shall call @p strlcpy()
 *   once with the address of the byte of @p dst at the offset of that result,
 *   @p src, and @p dstsize minus that result.
 *   @traced_from{HLRQ_LIBC_STRLCPY_STRLCAT_01, HLRQ_LIBC_STRLCPY_STRLCAT_02}
 *
 * @design
 * 1. Call @p strnlen() with the arguments @p dst and @p dstsize, and store the
 *    result in @p dlen. @llrref{LLRQ_LIBC_STRLCPY_STRLCAT_01}
 * 2. Call @p strlen() with the argument @p src, and store the result in
 *    @p slen. @llrref{LLRQ_LIBC_STRLCPY_STRLCAT_01}
 * 3. If @p dlen is less than @p dstsize: @llrref{LLRQ_LIBC_STRLCPY_STRLCAT_02}
 *    1. Call @p strlcpy() with the arguments @p{&dst[dlen]}, @p src and
 *       @p{dstsize - dlen}.
 * 4. Return @p{dlen + slen}. @llrref{LLRQ_LIBC_STRLCPY_STRLCAT_01}
 *
 * @calls
 * - strnlen()
 * - strlen()
 * - strlcpy()
 */
size_t strlcat(char *dst, const char *src, size_t dstsize)
{
    size_t dlen = strnlen(dst, dstsize);
    size_t slen = strlen(src);

    if (dlen < dstsize) {
        (void) strlcpy(&dst[dlen], src, dstsize - dlen);
    }
    return dlen + slen;
}
