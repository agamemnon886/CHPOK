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
 * Modified by Kirill Brazhnikov, 2026-10-31: thread-safe output: each
 * call formats into its own buffer and writes it under the stream lock.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: no restrict
 * qualifiers; deviations are documented where a guideline can't be
 * followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the internal
 * vfprintf() is renamed stream_vprintf() (vfprintf is a reserved
 * identifier). Long lines are wrapped at 80 columns.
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
 * Modified by Kirill Brazhnikov, 2026-12-12: printf() and vprintf() write with
 * the new conversion engine, __libc_format(), and return -1 with errno set on
 * an error.
 */

/**
 * @file
 * printf() and vprintf() of libpok: formatted output to stdout.
 */

#include <stdio.h>
#include "format.h"
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements printf() and
 * vprintf() of libpok's C library. Rule 17.1: these functions take variable
 * arguments, as in the C standard.
 */

/**
 * @funcname stream_vprintf
 *
 * @description
 * Writes formatted output to a stream as one operation of the stream: the bytes
 * are collected and written under its lock.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{arg, va_list, [in] The arguments to convert.}
 * @endtable
 *
 * @return The number of bytes written, or -1 with @p errno set if there is an
 * error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{op, stdio_operation_t, The output operation}
 * @row{result, int, The result of the conversion}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PRINTF_STREAM_VPRINTF_01}: If @p{__libc_format()} succeeds
 *   for @p format and @p arg, @p stream_vprintf() shall write its output to
 *   @p stream, as one operation of @p stream, and return the number of bytes
 *   written.
 *   @traced_from{SRQ_LIBC_STDIO_003, SRQ_LIBC_STDIO_006}
 *   @traces_to{LLRQ_LIBC_PRINTF_STREAM_VPRINTF_01}
 * - @hlrid{HLRQ_LIBC_PRINTF_STREAM_VPRINTF_02}: If @p{__libc_format()} fails,
 *   @p stream_vprintf() shall write to @p stream the output before the error
 *   and return -1, @p errno being set to @p{EINVAL}, @p{EOVERFLOW}, @p{EILSEQ}
 *   or @p{ENOMEM}, as @p{__libc_format()} sets it.
 *   @traced_from{SRQ_LIBC_STDIO_003, SRQ_LIBC_STDIO_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PRINTF_STREAM_VPRINTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PRINTF_STREAM_VPRINTF_01}: @p stream_vprintf() shall call
 *   @p stdio_operation_begin() once with the address of @p op and @p stream,
 *   @p{__libc_format()} once with @p{stdio_operation_emit_character}, the
 *   address of @p op, @p format and @p arg, then @p stdio_operation_end() once
 *   with the address of @p op, and return the result of @p{__libc_format()}.
 *   @traced_from{HLRQ_LIBC_PRINTF_STREAM_VPRINTF_01,
 *     HLRQ_LIBC_PRINTF_STREAM_VPRINTF_02}
 *
 * @design
 * 1. Call @p stdio_operation_begin() with the arguments @p{&op} and @p stream.
 *    @llrref{LLRQ_LIBC_PRINTF_STREAM_VPRINTF_01}
 * 2. Call @p{__libc_format()} with the arguments
 *    @p{stdio_operation_emit_character}, @p{&op}, @p format and @p arg, and
 *    store the result in @p result. @llrref{LLRQ_LIBC_PRINTF_STREAM_VPRINTF_01}
 * 3. Call @p stdio_operation_end() with the argument @p{&op}, and discard the
 *    result. @llrref{LLRQ_LIBC_PRINTF_STREAM_VPRINTF_01}
 * 4. Return @p result. @llrref{LLRQ_LIBC_PRINTF_STREAM_VPRINTF_01}
 *
 * @calls
 * - stdio_operation_begin()
 * - `__libc_format()`
 * - stdio_operation_end()
 */
static int stream_vprintf(FILE * stream, const char * format, va_list arg)
{
    stdio_operation_t op;
    int result;

    stdio_operation_begin(&op, stream);
    result = __libc_format(stdio_operation_emit_character, &op, format, arg);
    (void) stdio_operation_end(&op);
    return result;
}

/**
 * @funcname vprintf
 *
 * @description
 * Writes formatted output to @p{stdout}, taking the arguments from a list of
 * arguments (C standard).
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format, a string.}
 * @row{arg, va_list, [in] The arguments to convert.}
 * @endtable
 *
 * @return The number of bytes written, or -1 with @p errno set if there is an
 * error.
 *
 * @globals
 * @table
 * @row{stdout, FILE *, The standard output stream}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PRINTF_VPRINTF_01}: If @p format is valid and its output
 *   can be written, @p vprintf() shall write the output of @p format and of the
 *   arguments of @p arg to @p{stdout}, as one operation, and return the number
 *   of bytes written.
 *   @traced_from{SRQ_LIBC_STDIO_003, SRQ_LIBC_STDIO_006}
 *   @traces_to{LLRQ_LIBC_PRINTF_VPRINTF_01}
 * - @hlrid{HLRQ_LIBC_PRINTF_VPRINTF_02}: If @p format is invalid or its output
 *   can't be written, @p vprintf() shall write the output before the error to
 *   @p{stdout}, set @p errno to @p{EINVAL}, @p{EOVERFLOW}, @p{EILSEQ} or
 *   @p{ENOMEM}, as @p{__libc_format()} sets it, and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_003, SRQ_LIBC_STDIO_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PRINTF_VPRINTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PRINTF_VPRINTF_01}: @p vprintf() shall call
 *   @p stream_vprintf() once with @p{stdout}, @p format and @p arg, and return
 *   its result.
 *   @traced_from{HLRQ_LIBC_PRINTF_VPRINTF_01, HLRQ_LIBC_PRINTF_VPRINTF_02}
 *
 * @design
 * 1. Call @p stream_vprintf() with the arguments @p{stdout}, @p format and
 *    @p arg, and return the result. @llrref{LLRQ_LIBC_PRINTF_VPRINTF_01}
 *
 * @calls
 * - stream_vprintf()
 */
int vprintf(const char * format, va_list arg)
{
    return stream_vprintf(stdout, format, arg);
}

/**
 * @funcname printf
 *
 * @description
 * Writes formatted output to @p{stdout} (C standard).
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format, a string.}
 * @row{..., ..., [in] The arguments to convert.}
 * @endtable
 *
 * @return The number of bytes written, or -1 with @p errno set if there is an
 * error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arg, va_list, The arguments}
 * @row{res, int, The result of @p vprintf()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PRINTF_PRINTF_01}: If @p format is valid and its output
 *   can be written, @p printf() shall write the output of @p format and of the
 *   arguments after it to @p{stdout}, as one operation, and return the number
 *   of bytes written.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_003}
 *   @traces_to{LLRQ_LIBC_PRINTF_PRINTF_01}
 * - @hlrid{HLRQ_LIBC_PRINTF_PRINTF_02}: If @p format is invalid or its output
 *   can't be written, @p printf() shall write the output before the error to
 *   @p{stdout}, set @p errno to @p{EINVAL}, @p{EOVERFLOW}, @p{EILSEQ} or
 *   @p{ENOMEM}, as @p{__libc_format()} sets it, and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PRINTF_PRINTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PRINTF_PRINTF_01}: @p printf() shall call @p vprintf()
 *   once with @p format and the list of the arguments after it, and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_PRINTF_PRINTF_01, HLRQ_LIBC_PRINTF_PRINTF_02}
 *
 * @design
 * 1. Use the macro @p va_start() with the arguments @p arg and @p format.
 *    @llrref{LLRQ_LIBC_PRINTF_PRINTF_01}
 * 2. Call @p vprintf() with the arguments @p format and @p arg, and store the
 *    result in @p res. @llrref{LLRQ_LIBC_PRINTF_PRINTF_01}
 * 3. Use the macro @p va_end() with the argument @p arg.
 *    @llrref{LLRQ_LIBC_PRINTF_PRINTF_01}
 * 4. Return @p res. @llrref{LLRQ_LIBC_PRINTF_PRINTF_01}
 *
 * @calls
 * - vprintf()
 */
int printf(const char * format, ...)
{
    va_list arg;
    int res;

    va_start(arg, format);
    res = vprintf(format, arg);
    va_end(arg);
    return res;
}
