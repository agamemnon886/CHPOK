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
 * strdup() and strndup() of libc: the copy of a string in memory that malloc()
 * allocates.
 */

/**
 * @file
 * strdup() and strndup() of libc.
 */

#include <string.h>
#include <stdlib.h>

/*
 * MISRA C:2025 Rule 21.3 and Rule 11.5 deviation (this file): strdup() and
 * strndup() allocate the copy with malloc(), as the standard requires, and
 * take the pointer to void that it returns as a pointer to char.
 */

/**
 * @funcname strdup
 *
 * @description
 * Copies a string into new memory that malloc() allocates (POSIX.1-2024);
 * free() releases it.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return A pointer to the copy, or NULL with errno set to ENOMEM.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{size, size_t, The size of the string with its null byte}
 * @row{copy, char *, The copy}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRDUP_STRDUP_01}: If @p malloc() allocates the size of
 *   the string at @p s with its null byte, @p strdup() shall return a pointer
 *   to that memory, holding a copy of the string.
 *   @traced_from{SRQ_LIBC_STRING_013}
 *   @traces_to{LLRQ_LIBC_STRDUP_STRDUP_01}
 * - @hlrid{HLRQ_LIBC_STRDUP_STRDUP_02}: If @p malloc() can't allocate it,
 *   @p strdup() shall return @p NULL, with @p errno set to @p{ENOMEM}.
 *   @traced_from{SRQ_LIBC_STRING_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRDUP_STRDUP_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRDUP_STRDUP_01}: @p strdup() shall call @p strlen() once
 *   with @p s and @p malloc() once with its result plus 1, call @p memcpy()
 *   once with the result of @p malloc(), @p s and that size if the result is
 *   not @p NULL, and return the result of @p malloc().
 *   @traced_from{HLRQ_LIBC_STRDUP_STRDUP_01, HLRQ_LIBC_STRDUP_STRDUP_02}
 *
 * @design
 * 1. Call @p strlen() with the argument @p s, and store the result plus @p{1U}
 *    in @p size. @llrref{LLRQ_LIBC_STRDUP_STRDUP_01}
 * 2. Call @p malloc() with the argument @p size, and store the result in
 *    @p copy. @llrref{LLRQ_LIBC_STRDUP_STRDUP_01}
 * 3. If @p copy is not @p NULL: @llrref{LLRQ_LIBC_STRDUP_STRDUP_01}
 *    1. Call @p memcpy() with the arguments @p copy, @p s and @p size.
 * 4. Return @p copy. @llrref{LLRQ_LIBC_STRDUP_STRDUP_01}
 *
 * @calls
 * - strlen()
 * - malloc()
 * - memcpy()
 */
char *strdup(const char *s)
{
    size_t size = strlen(s) + 1U;
    char *copy = malloc(size);

    if (copy != NULL) {
        (void) memcpy(copy, s, size);
    }
    return copy;
}

/**
 * @funcname strndup
 *
 * @description
 * Copies at most a number of bytes of a string, and a null byte, into new
 * memory that malloc() allocates (POSIX.1-2024); free() releases it.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string, or an array of size bytes or more.}
 * @row{size, size_t, [in] The largest number of bytes to copy.}
 * @endtable
 *
 * @return A pointer to the copy, or NULL with errno set to ENOMEM.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{len, size_t, The number of bytes copied}
 * @row{copy, char *, The copy}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRDUP_STRNDUP_01}: If @p malloc() allocates the number of
 *   bytes of the string at @p s, at most @p size, plus 1, @p strndup() shall
 *   return a pointer to that memory, holding those bytes and a null byte.
 *   @traced_from{SRQ_LIBC_STRING_014}
 *   @traces_to{LLRQ_LIBC_STRDUP_STRNDUP_01, LLRQ_LIBC_STRDUP_STRNDUP_02}
 * - @hlrid{HLRQ_LIBC_STRDUP_STRNDUP_02}: If @p malloc() can't allocate it,
 *   @p strndup() shall return @p NULL, with @p errno set to @p{ENOMEM}.
 *   @traced_from{SRQ_LIBC_STRING_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRDUP_STRNDUP_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRDUP_STRNDUP_01}: @p strndup() shall call @p strnlen()
 *   once with @p s and @p size, and @p malloc() once with its result plus 1,
 *   and return the result of @p malloc().
 *   @traced_from{HLRQ_LIBC_STRDUP_STRNDUP_01, HLRQ_LIBC_STRDUP_STRNDUP_02}
 * - @llrid{LLRQ_LIBC_STRDUP_STRNDUP_02}: If and only if the result of
 *   @p malloc() is not @p NULL, @p strndup() shall call @p memcpy() once with
 *   it, @p s and the result of @p strnlen(), and store a null byte after the
 *   bytes copied.
 *   @traced_from{HLRQ_LIBC_STRDUP_STRNDUP_01}
 *
 * @design
 * 1. Call @p strnlen() with the arguments @p s and @p size, and store the
 *    result in @p len. @llrref{LLRQ_LIBC_STRDUP_STRNDUP_01}
 * 2. Call @p malloc() with the argument @p{len + 1U}, and store the result in
 *    @p copy. @llrref{LLRQ_LIBC_STRDUP_STRNDUP_01}
 * 3. If @p copy is not @p NULL: @llrref{LLRQ_LIBC_STRDUP_STRNDUP_02}
 *    1. Call @p memcpy() with the arguments @p copy, @p s and @p len.
 *    2. Set @p{copy[len]} to @p{'\0'}.
 * 4. Return @p copy. @llrref{LLRQ_LIBC_STRDUP_STRNDUP_01}
 *
 * @calls
 * - strnlen()
 * - malloc()
 * - memcpy()
 */
char *strndup(const char *s, size_t size)
{
    size_t len = strnlen(s, size);
    char *copy = malloc(len + 1U);

    if (copy != NULL) {
        (void) memcpy(copy, s, len);
        copy[len] = '\0';
    }
    return copy;
}
