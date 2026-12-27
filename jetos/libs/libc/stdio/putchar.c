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
 * Modified by Kirill Brazhnikov, 2026-10-31: thread-safe output (see
 * stream.c).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: discarded
 * results are cast to void; the character is converted to char
 * explicitly; deviations are documented where a guideline can't be
 * followed.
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
 * Modified by Kirill Brazhnikov, 2026-12-12: putchar() writes as fputc() does.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * putchar() of libc.
 */

#include <stdio.h>

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements putchar() of libc.
 */

/**
 * @funcname putchar
 *
 * @description
 * Writes a byte to @p{stdout}, as fputc() does (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The byte.}
 * @endtable
 *
 * @return The byte written, or @p{EOF} if there is an error.
 *
 * @globals
 * @table
 * @row{__libc_stdout, FILE, The stream @p{stdout}}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PUTCHAR_PUTCHAR_01}: @p putchar() shall write @p c to
 *   @p{stdout} and return what @p fputc() returns for them.
 *   @traced_from{SRQ_LIBC_STDIO_012, SRQ_LIBC_STDIO_026, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PUTCHAR_PUTCHAR_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PUTCHAR_PUTCHAR_01}: @p putchar() shall call @p fputc()
 *   once with @p c and @p{stdout}, and return its result.
 *   @traced_from{HLRQ_LIBC_PUTCHAR_PUTCHAR_01}
 *
 * @design
 * 1. Call @p fputc() with the arguments @p c and @p{stdout}, and return the
 *    result. @llrref{LLRQ_LIBC_PUTCHAR_PUTCHAR_01}
 *
 * @calls
 * - fputc()
 */
int putchar(int c)
{
    return fputc(c, stdout);
}
