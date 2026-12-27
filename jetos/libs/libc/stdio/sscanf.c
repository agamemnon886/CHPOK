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
 * The functions of formatted input from a string of libc: sscanf() and
 * vsscanf(), which scan.c carries out.
 */

/**
 * @file
 * sscanf() and vsscanf().
 */

#include <stdarg.h>
#include <stdio.h>
#include "scan.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements sscanf() and vsscanf()
 * of libc. Rule 17.1: these functions take variable arguments, as in the C
 * standard.
 */

/**
 * @funcname vsscanf
 *
 * @description
 * Reads input from a string under the control of a format, and stores the
 * results in the objects that the pointers of a list of arguments point to (C
 * standard, with the numbered arguments @p{%%n$} and the allocation @p m of
 * POSIX).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The input, a string.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{arg, va_list, [in] The arguments, pointers to the objects.}
 * @endtable
 *
 * @return The number of input items assigned, or @p{EOF} if the input ended or
 * an error occurred before the first conversion completed, or the format is
 * invalid.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SSCANF_VSSCANF_01}: If @p format is valid and the input
 *   ends nowhere before a conversion that needs it, @p vsscanf() shall store
 *   the results of the conversions of @p format on @p s in the objects that the
 *   pointers of @p arg point to, and return the number of items assigned.
 *   @traced_from{SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SSCANF_VSSCANF_01}
 * - @hlrid{HLRQ_LIBC_SSCANF_VSSCANF_02}: If @p format is valid and a matching
 *   failure ends the conversion, @p vsscanf() shall return the number of items
 *   assigned before it.
 *   @traced_from{SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SSCANF_VSSCANF_01}
 * - @hlrid{HLRQ_LIBC_SSCANF_VSSCANF_03}: If @p format is valid and the input
 *   ends, or an error occurs, before the first conversion completes,
 *   @p vsscanf() shall return @p{EOF}.
 *   @traced_from{SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SSCANF_VSSCANF_01}
 * - @hlrid{HLRQ_LIBC_SSCANF_VSSCANF_04}: If a conversion with @p m or @p L has
 *   no memory, @p vsscanf() shall set @p errno to @p{ENOMEM}.
 *   @traced_from{SRQ_LIBC_STDIO_009, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SSCANF_VSSCANF_01}
 * - @hlrid{HLRQ_LIBC_SSCANF_VSSCANF_05}: If @p format is invalid, @p vsscanf()
 *   shall read no input, set @p errno to @p{EINVAL} and return @p{EOF}.
 *   @traced_from{SRQ_LIBC_STDIO_009, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SSCANF_VSSCANF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SSCANF_VSSCANF_01}: @p vsscanf() shall call
 *   @p{__libc_scan()} once with @p s, @p format and @p arg, and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_SSCANF_VSSCANF_01, HLRQ_LIBC_SSCANF_VSSCANF_02,
 *     HLRQ_LIBC_SSCANF_VSSCANF_03, HLRQ_LIBC_SSCANF_VSSCANF_04,
 *     HLRQ_LIBC_SSCANF_VSSCANF_05}
 *
 * @design
 * 1. Call @p{__libc_scan()} with the arguments @p s, @p format and @p arg, and
 *    return the result. @llrref{LLRQ_LIBC_SSCANF_VSSCANF_01}
 *
 * @calls
 * - `__libc_scan()`
 */
int vsscanf(const char *s, const char *format, va_list arg)
{
    return __libc_scan(s, format, arg);
}

/**
 * @funcname sscanf
 *
 * @description
 * Reads input from a string under the control of a format, and stores the
 * results in the objects that the arguments after the format point to (C
 * standard, with the numbered arguments @p{%%n$} and the allocation @p m of
 * POSIX).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The input, a string.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{..., ..., [in] The arguments, pointers to the objects.}
 * @endtable
 *
 * @return The number of input items assigned, or @p{EOF} if the input ended or
 * an error occurred before the first conversion completed, or the format is
 * invalid.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arg, va_list, The arguments}
 * @row{res, int, The result of @p vsscanf()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SSCANF_SSCANF_01}: If @p format is valid and the input
 *   ends nowhere before a conversion that needs it, @p sscanf() shall store the
 *   results of the conversions of @p format on @p s in the objects that the
 *   arguments after @p format point to, and return the number of items
 *   assigned.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SSCANF_SSCANF_01}
 * - @hlrid{HLRQ_LIBC_SSCANF_SSCANF_02}: If @p format is valid and a matching
 *   failure ends the conversion, @p sscanf() shall return the number of items
 *   assigned before it.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SSCANF_SSCANF_01}
 * - @hlrid{HLRQ_LIBC_SSCANF_SSCANF_03}: If @p format is valid and the input
 *   ends, or an error occurs, before the first conversion completes,
 *   @p sscanf() shall return @p{EOF}.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SSCANF_SSCANF_01}
 * - @hlrid{HLRQ_LIBC_SSCANF_SSCANF_04}: If a conversion with @p m or @p L has
 *   no memory, @p sscanf() shall set @p errno to @p{ENOMEM}.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SSCANF_SSCANF_01}
 * - @hlrid{HLRQ_LIBC_SSCANF_SSCANF_05}: If @p format is invalid, @p sscanf()
 *   shall read no input, set @p errno to @p{EINVAL} and return @p{EOF}.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SSCANF_SSCANF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SSCANF_SSCANF_01}: @p sscanf() shall call @p vsscanf()
 *   once with @p s, @p format and the list of the arguments after it, and
 *   return its result.
 *   @traced_from{HLRQ_LIBC_SSCANF_SSCANF_01, HLRQ_LIBC_SSCANF_SSCANF_02,
 *     HLRQ_LIBC_SSCANF_SSCANF_03, HLRQ_LIBC_SSCANF_SSCANF_04,
 *     HLRQ_LIBC_SSCANF_SSCANF_05}
 *
 * @design
 * 1. Use the macro @p va_start() with the arguments @p arg and @p format.
 *    @llrref{LLRQ_LIBC_SSCANF_SSCANF_01}
 * 2. Call @p vsscanf() with the arguments @p s, @p format and @p arg, and store
 *    the result in @p res. @llrref{LLRQ_LIBC_SSCANF_SSCANF_01}
 * 3. Use the macro @p va_end() with the argument @p arg.
 *    @llrref{LLRQ_LIBC_SSCANF_SSCANF_01}
 * 4. Return @p res. @llrref{LLRQ_LIBC_SSCANF_SSCANF_01}
 *
 * @calls
 * - vsscanf()
 */
int sscanf(const char *s, const char *format, ...)
{
    va_list arg;
    int res;

    va_start(arg, format);
    res = vsscanf(s, format, arg);
    va_end(arg);
    return res;
}
