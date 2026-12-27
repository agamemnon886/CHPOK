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
 * Modified by Kirill Brazhnikov, 2026-12-24: __assert_fail() is defined without
 * _Noreturn, a promise that nothing would check.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * __assert_fail() of libc: the function that the macro assert() of <assert.h>
 * calls when its expression is false.
 */

/**
 * @file
 * __assert_fail() of libc, called by assert().
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * MISRA C:2025 Rule 21.6 and Rule 21.8 deviation (this file): a failed
 * assertion is written to stderr and then aborts the partition, as the C
 * standard requires of assert(). MISRA C:2025 Rule 5.10 deviation:
 * __assert_fail() has a name that the standard reserves for the
 * implementation: it is the C library's own function, which assert() calls.
 */

/**
 * @funcname __assert_fail
 *
 * @description
 * Reports an assertion that is false (C standard, POSIX.1-2024): writes the
 * expression, the function, the file and the line to stderr, then calls
 * abort(). The macro assert() of <assert.h> calls it when NDEBUG is not
 * defined.
 *
 * @params
 * @table
 * @row{expression, const char *, [in] The text of the expression.}
 * @row{file, const char *, [in] The name of the source file.}
 * @row{line, int, [in] The number of the line.}
 * @row{function, const char *, [in] The name of the function.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ASSERT___ASSERT_FAIL_01}: If @p{stderr} accepts the bytes,
 *   @p{__assert_fail()} shall write to @p{stderr} the line
 *   @p{Assertion failed: (E), function F, file S, line N.} and a newline, with
 *   the text of the expression @p expression as E, the name of the function
 *   @p function as F, the name of the file @p file as S and the number @p line
 *   as N, in decimal.
 *   @traced_from{SRQ_LIBC_ASSERT_001, SRQ_LIBC_ASSERT_002}
 *   @traces_to{LLRQ_LIBC_ASSERT___ASSERT_FAIL_01}
 * - @hlrid{HLRQ_LIBC_ASSERT___ASSERT_FAIL_02}: Whether or not the line is
 *   written, @p{__assert_fail()} shall then end the partition as @p abort()
 *   does, and never return.
 *   @traced_from{SRQ_LIBC_ASSERT_001}
 *   @traces_to{LLRQ_LIBC_ASSERT___ASSERT_FAIL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ASSERT___ASSERT_FAIL_01}: @p{__assert_fail()} shall call
 *   @p fprintf() once with @p{stderr}, the format
 *   @p{"Assertion failed: (%%s), function %%s, file %%s, line %%d.\n"},
 *   @p expression, @p function, @p file and @p line, ignoring its result, and
 *   then @p abort() once.
 *   @traced_from{HLRQ_LIBC_ASSERT___ASSERT_FAIL_01,
 *     HLRQ_LIBC_ASSERT___ASSERT_FAIL_02}
 *
 * @design
 * 1. Call @p fprintf() with the arguments @p{stderr},
 *    @p{"Assertion failed: (%%s), function %%s, file %%s, line %%d.\n"},
 *    @p expression, @p function, @p file and @p line, and discard the result.
 *    @llrref{LLRQ_LIBC_ASSERT___ASSERT_FAIL_01}
 * 2. Call @p abort(). @llrref{LLRQ_LIBC_ASSERT___ASSERT_FAIL_01}
 *
 * @calls
 * - fprintf()
 * - abort()
 */
void __assert_fail(const char *expression, const char *file,
                   int line, const char *function)
{
    (void) fprintf(stderr,
                   "Assertion failed: (%s), function %s, file %s, line %d.\n",
                   expression, function, file, line);
    abort();
}
