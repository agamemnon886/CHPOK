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
 */

/**
 * @file
 * printf() and vprintf() of libpok: formatted output to stdout.
 */

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements printf() and vprintf()
 * of libpok's C library. Rule 17.1: these functions take variable arguments, as
 * in the C standard.
 */
#include <stdio.h>
#include "printf_emitter.h"
#include "stream.h"

/**
 * @funcname stream_vprintf
 *
 * @description
 * Formatted output to a stream, as one operation (like C99's vfprintf(), which
 * isn't exposed to the user).
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @row{format, const char *, [in] The format.}
 * @row{arg, va_list, [in] The variable arguments.}
 * @endtable
 *
 * @return The number of characters written.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{op, stdio_operation_t, The output operation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p stdio_operation_begin() with the arguments the address of @p op
 *    and @p stream.
 * 2. Call @p printf_emitter() with the arguments
 *    @p{stdio_operation_emit_character}, the address of @p op, @p format and
 *    @p arg.
 * 3. Call @p stdio_operation_end() with the address of @p op, and return its
 *    result.
 *
 * @calls
 * - stdio_operation_begin()
 * - printf_emitter()
 * - stdio_operation_end()
 */
static int stream_vprintf(FILE * stream, const char * format, va_list arg)
{
    stdio_operation_t op;

    stdio_operation_begin(&op, stream);
    printf_emitter(stdio_operation_emit_character, &op, format, arg);

    return stdio_operation_end(&op);
}

/**
 * @funcname vprintf
 *
 * @description
 * Formatted output to stdout (C standard).
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{arg, va_list, [in] The variable arguments.}
 * @endtable
 *
 * @return The number of characters written.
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
 *
 * @llr
 *
 * @design
 * 1. Call @p stream_vprintf() with the arguments @p stdout, @p format and
 *    @p arg, and return its result.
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
 * Formatted output to stdout (C standard).
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{..., ..., [in] The arguments of the conversions.}
 * @endtable
 *
 * @return The number of characters written.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arg, va_list, The variable arguments}
 * @row{res, int, The number of characters written}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p va_start() with the arguments @p arg and @p format.
 * 2. Call @p vprintf() with the arguments @p format and @p arg, and store the
 *    result in @p res.
 * 3. Use the macro @p va_end() with the argument @p arg.
 * 4. Return @p res.
 *
 * @calls
 * - vprintf()
 */
int printf(const char * format, ...)
{
    va_list arg;

    va_start(arg, format);
    int res = vprintf (format, arg);
    va_end(arg);

    return res;
}
