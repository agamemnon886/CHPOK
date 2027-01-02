/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; discarded results are cast to void; deviations
 * are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * that doesn't modify the parameter.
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
 * Modified by Kirill Brazhnikov, 2026-12-12: puts() writes as one call that
 * holds the lock of stdout, and returns EOF if a write fails.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the requirement of puts() that had
 * two "shall" is split.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: the comments say that stdout can
 * have a file.
 */

/**
 * @file
 * puts() of libc.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements puts() of libc.
 */

/**
 * @funcname puts
 *
 * @description
 * Writes a string, without its null byte, and a newline to @p{stdout} (C
 * standard), as one call that holds the lock of the stream.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return 0 if the bytes are written, or @p{EOF} if there is an error.
 *
 * @globals
 * @table
 * @row{__libc_stdout, FILE, The stream @p{stdout}}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The result}
 * @row{written, bool, Whether the stream has taken the bytes}
 * @row{lost, size_t, How many bytes the end of the call has lost}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PUTS_PUTS_01}: If @p{stdout} is open for writing, and no
 *   write fails, @p puts() shall write the bytes of @p s before its null byte
 *   and a newline to @p{stdout}, holding its lock for the whole call, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_STDIO_013, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_PUTS_PUTS_01, LLRQ_LIBC_PUTS_PUTS_02,
 *     LLRQ_LIBC_PUTS_PUTS_03, LLRQ_LIBC_PUTS_PUTS_05}
 * - @hlrid{HLRQ_LIBC_PUTS_PUTS_02}: If @p{stdout} is not open for writing, or
 *   its file or the console does not take all bytes that are to be written,
 *   @p puts() shall write no more bytes and return @p{EOF}: the error indicator
 *   of @p{stdout} is set, and @p errno has the error number, @p{EBADF} in the
 *   first case.
 *   @traced_from{SRQ_LIBC_STDIO_013, SRQ_LIBC_STDIO_020, SRQ_LIBC_STDIO_045,
 *     SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PUTS_PUTS_01, LLRQ_LIBC_PUTS_PUTS_02,
 *     LLRQ_LIBC_PUTS_PUTS_04, LLRQ_LIBC_PUTS_PUTS_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PUTS_PUTS_01}: @p puts() shall call @p msection_enter()
 *   once with the lock of @p{stdout} and @p{__libc_stream_text()} once with
 *   @p{stdout} and @p s.
 *   @traced_from{HLRQ_LIBC_PUTS_PUTS_01, HLRQ_LIBC_PUTS_PUTS_02}
 * - @llrid{LLRQ_LIBC_PUTS_PUTS_02}: If and only if @p{__libc_stream_text()}
 *   returns @p true, @p puts() shall call @p{__libc_stream_put()} once with
 *   @p{stdout} and @p{'\n'}.
 *   @traced_from{HLRQ_LIBC_PUTS_PUTS_01, HLRQ_LIBC_PUTS_PUTS_02}
 * - @llrid{LLRQ_LIBC_PUTS_PUTS_03}: If both return @p true and
 *   @p{__libc_stream_end()} 0, @p puts() shall return 0.
 *   @traced_from{HLRQ_LIBC_PUTS_PUTS_01}
 * - @llrid{LLRQ_LIBC_PUTS_PUTS_04}: If one of them returns @p false or
 *   @p{__libc_stream_end()} more than 0, @p puts() shall return @p{EOF}.
 *   @traced_from{HLRQ_LIBC_PUTS_PUTS_02}
 * - @llrid{LLRQ_LIBC_PUTS_PUTS_05}: @p puts() shall then call
 *   @p{__libc_stream_end()} once with @p{stdout}.
 *   @traced_from{HLRQ_LIBC_PUTS_PUTS_01, HLRQ_LIBC_PUTS_PUTS_02}
 *
 * @design
 * 1. Set @p result to @p{EOF}. @llrref{LLRQ_LIBC_PUTS_PUTS_04}
 * 2. Call @p msection_enter() with the argument @p{&stdout->lock}.
 *    @llrref{LLRQ_LIBC_PUTS_PUTS_01}
 * 3. Call @p{__libc_stream_text()} with the arguments @p{stdout} and @p s, and
 *    store the result in @p written. @llrref{LLRQ_LIBC_PUTS_PUTS_01}
 * 4. If @p written is @p true: @llrref{LLRQ_LIBC_PUTS_PUTS_02}
 *    1. Call @p{__libc_stream_put()} with the arguments @p{stdout} and
 *       @p{'\n'}, and store the result in @p written.
 * 5. Call @p{__libc_stream_end()} with the argument @p{stdout}, and store the
 *    result in @p lost. @llrref{LLRQ_LIBC_PUTS_PUTS_05}
 * 6. If @p written is @p true and @p lost is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_PUTS_PUTS_03}
 *    1. Set @p result to @p 0.
 * 7. Return @p result. @llrref{LLRQ_LIBC_PUTS_PUTS_03},
 *    @llrref{LLRQ_LIBC_PUTS_PUTS_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_stream_text()`
 * - `__libc_stream_put()`
 * - `__libc_stream_end()`
 */
int puts(const char *s)
{
    int result = EOF;
    bool written;
    size_t lost;

    msection_enter(&stdout->lock);
    written = __libc_stream_text(stdout, s);
    if (written) {
        written = __libc_stream_put(stdout, '\n');
    }
    lost = __libc_stream_end(stdout);
    if (written && (lost == 0U)) {
        result = 0;
    }
    return result;
}
