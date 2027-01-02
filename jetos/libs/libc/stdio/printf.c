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
 * an error. fprintf() and vfprintf() are added; the functions write as one call
 * that holds the lock of the stream.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: streams for files: the comments
 * name the error numbers of write().
 */

/**
 * @file
 * printf(), vprintf(), fprintf() and vfprintf() of libc: formatted output to
 * a stream.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <msection.h>
#include "format.h"
#include "stream.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements printf(), vprintf(),
 * fprintf() and vfprintf() of libc. Rule 17.1: these functions take variable
 * arguments, as in the C standard.
 */

/**
 * @funcname vfprintf
 *
 * @description
 * Writes formatted output to a stream, taking the arguments from a list of
 * arguments (C standard, POSIX.1-2024): as one call, which holds the lock of
 * the stream from its start to its end.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{ap, va_list, [in] The arguments to convert.}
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
 * @row{out, stream_out_t, The output}
 * @row{result, int, The result}
 * @row{lost, size_t, How many bytes the end of the call has lost}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PRINTF_VFPRINTF_01}: If @p format is valid, its output can
 *   be made and @p stream accepts its bytes, @p vfprintf() shall write the
 *   output of @p format and of the arguments of @p ap to @p stream, holding the
 *   lock of @p stream for the whole call, and return the number of bytes
 *   written.
 *   @traced_from{SRQ_LIBC_STDIO_002, SRQ_LIBC_STDIO_006, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_PRINTF_VFPRINTF_01, LLRQ_LIBC_PRINTF_VFPRINTF_03}
 * - @hlrid{HLRQ_LIBC_PRINTF_VFPRINTF_02}: If @p format is invalid or its output
 *   can't be made, @p vfprintf() shall write the output before the error to
 *   @p stream, set @p errno to @p{EINVAL}, @p{EOVERFLOW}, @p{EILSEQ} or
 *   @p{ENOMEM}, as @p{__libc_format()} sets it, and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_002, SRQ_LIBC_STDIO_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PRINTF_VFPRINTF_01, LLRQ_LIBC_PRINTF_VFPRINTF_03}
 * - @hlrid{HLRQ_LIBC_PRINTF_VFPRINTF_03}: If @p stream is not open for writing,
 *   or its file or the console does not take all bytes that are to be written,
 *   @p vfprintf() shall write no more bytes and return -1: the error indicator
 *   of @p stream is set, and @p errno has the error number, @p{EBADF} in the
 *   first case.
 *   @traced_from{SRQ_LIBC_STDIO_002, SRQ_LIBC_STDIO_006, SRQ_LIBC_STDIO_024,
 *     SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PRINTF_VFPRINTF_01, LLRQ_LIBC_PRINTF_VFPRINTF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PRINTF_VFPRINTF_01}: @p vfprintf() shall call
 *   @p msection_enter() once with the lock of @p stream, @p{__libc_format()}
 *   once with @p{__libc_stream_emit()} and the address of an output of
 *   @p stream not yet failed, and @p{__libc_stream_end()} once with @p stream.
 *   @traced_from{HLRQ_LIBC_PRINTF_VFPRINTF_01, HLRQ_LIBC_PRINTF_VFPRINTF_02,
 *     HLRQ_LIBC_PRINTF_VFPRINTF_03}
 * - @llrid{LLRQ_LIBC_PRINTF_VFPRINTF_02}: If the output failed or
 *   @p{__libc_stream_end()} returned more than 0, @p vfprintf() shall return
 *   -1.
 *   @traced_from{HLRQ_LIBC_PRINTF_VFPRINTF_03}
 * - @llrid{LLRQ_LIBC_PRINTF_VFPRINTF_03}: If the output didn't fail and
 *   @p{__libc_stream_end()} returned 0, @p vfprintf() shall return the result
 *   of @p{__libc_format()}.
 *   @traced_from{HLRQ_LIBC_PRINTF_VFPRINTF_01, HLRQ_LIBC_PRINTF_VFPRINTF_02}
 *
 * @design
 * 1. Set @p{out.stream} to @p stream. @llrref{LLRQ_LIBC_PRINTF_VFPRINTF_01}
 * 2. Set @p{out.failed} to @p false. @llrref{LLRQ_LIBC_PRINTF_VFPRINTF_01}
 * 3. Call @p msection_enter() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_PRINTF_VFPRINTF_01}
 * 4. Call @p{__libc_format()} with the arguments @p{__libc_stream_emit},
 *    @p{&out}, @p format and @p ap, and store the result in @p result.
 *    @llrref{LLRQ_LIBC_PRINTF_VFPRINTF_01}
 * 5. Call @p{__libc_stream_end()} with the argument @p stream, and store the
 *    result in @p lost. @llrref{LLRQ_LIBC_PRINTF_VFPRINTF_01}
 * 6. If @p{out.failed} is @p true or @p lost is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_PRINTF_VFPRINTF_02}
 *    1. Set @p result to @p{-1}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_PRINTF_VFPRINTF_02},
 *    @llrref{LLRQ_LIBC_PRINTF_VFPRINTF_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_format()`
 * - `__libc_stream_end()`
 */
int vfprintf(FILE * stream, const char * format, va_list ap)
{
    stream_out_t out;
    int result;
    size_t lost;

    out.stream = stream;
    out.failed = false;
    msection_enter(&stream->lock);
    result = __libc_format(__libc_stream_emit, &out, format, ap);
    lost = __libc_stream_end(stream);
    if (out.failed || (lost > 0U)) {
        result = -1;
    }
    return result;
}

/**
 * @funcname fprintf
 *
 * @description
 * Writes formatted output to a stream (C standard, POSIX.1-2024), as one call
 * that holds the lock of the stream.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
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
 * @row{ap, va_list, The arguments}
 * @row{res, int, The result of @p vfprintf()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PRINTF_FPRINTF_01}: If @p format is valid, its output can
 *   be made and @p stream accepts its bytes, @p fprintf() shall write the
 *   output of @p format and of the arguments after it to @p stream, as one
 *   call, and return the number of bytes written.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_002, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_PRINTF_FPRINTF_01}
 * - @hlrid{HLRQ_LIBC_PRINTF_FPRINTF_02}: If @p format is invalid, its output
 *   can't be made or @p stream refuses a byte, @p fprintf() shall write the
 *   output before the error, set @p errno as @p vfprintf() does and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PRINTF_FPRINTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PRINTF_FPRINTF_01}: @p fprintf() shall call @p vfprintf()
 *   once with @p stream, @p format and the list of the arguments after it, and
 *   return its result.
 *   @traced_from{HLRQ_LIBC_PRINTF_FPRINTF_01, HLRQ_LIBC_PRINTF_FPRINTF_02}
 *
 * @design
 * 1. Use the macro @p va_start() with the arguments @p ap and @p format.
 *    @llrref{LLRQ_LIBC_PRINTF_FPRINTF_01}
 * 2. Call @p vfprintf() with the arguments @p stream, @p format and @p ap, and
 *    store the result in @p res. @llrref{LLRQ_LIBC_PRINTF_FPRINTF_01}
 * 3. Use the macro @p va_end() with the argument @p ap.
 *    @llrref{LLRQ_LIBC_PRINTF_FPRINTF_01}
 * 4. Return @p res. @llrref{LLRQ_LIBC_PRINTF_FPRINTF_01}
 *
 * @calls
 * - vfprintf()
 */
int fprintf(FILE * stream, const char * format, ...)
{
    va_list ap;
    int res;

    va_start(ap, format);
    res = vfprintf(stream, format, ap);
    va_end(ap);
    return res;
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
 * @row{__libc_stdout, FILE, The stream @p{stdout}}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PRINTF_VPRINTF_01}: @p vprintf() shall write the output of
 *   @p format and of the arguments of @p arg to @p{stdout} and return what
 *   @p vfprintf() returns.
 *   @traced_from{SRQ_LIBC_STDIO_003, SRQ_LIBC_STDIO_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PRINTF_VPRINTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PRINTF_VPRINTF_01}: @p vprintf() shall call @p vfprintf()
 *   once with @p{stdout}, @p format and @p arg, and return its result.
 *   @traced_from{HLRQ_LIBC_PRINTF_VPRINTF_01}
 *
 * @design
 * 1. Call @p vfprintf() with the arguments @p{stdout}, @p format and @p arg,
 *    and return the result. @llrref{LLRQ_LIBC_PRINTF_VPRINTF_01}
 *
 * @calls
 * - vfprintf()
 */
int vprintf(const char * format, va_list arg)
{
    return vfprintf(stdout, format, arg);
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
 * @table
 * @row{__libc_stdout, FILE, The stream @p{stdout}}
 * @endtable
 *
 * @locals
 * @table
 * @row{arg, va_list, The arguments}
 * @row{res, int, The result of @p vfprintf()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PRINTF_PRINTF_01}: If @p format is valid and its output
 *   can be made and written, @p printf() shall write the output of @p format
 *   and of the arguments after it to @p{stdout}, as one call, and return the
 *   number of bytes written.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_003, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_PRINTF_PRINTF_01}
 * - @hlrid{HLRQ_LIBC_PRINTF_PRINTF_02}: If @p format is invalid or its output
 *   can't be made or written, @p printf() shall write the output before the
 *   error, set @p errno as @p vfprintf() does and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PRINTF_PRINTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PRINTF_PRINTF_01}: @p printf() shall call @p vfprintf()
 *   once with @p{stdout}, @p format and the list of the arguments after it, and
 *   return its result.
 *   @traced_from{HLRQ_LIBC_PRINTF_PRINTF_01, HLRQ_LIBC_PRINTF_PRINTF_02}
 *
 * @design
 * 1. Use the macro @p va_start() with the arguments @p arg and @p format.
 *    @llrref{LLRQ_LIBC_PRINTF_PRINTF_01}
 * 2. Call @p vfprintf() with the arguments @p{stdout}, @p format and @p arg,
 *    and store the result in @p res. @llrref{LLRQ_LIBC_PRINTF_PRINTF_01}
 * 3. Use the macro @p va_end() with the argument @p arg.
 *    @llrref{LLRQ_LIBC_PRINTF_PRINTF_01}
 * 4. Return @p res. @llrref{LLRQ_LIBC_PRINTF_PRINTF_01}
 *
 * @calls
 * - vfprintf()
 */
int printf(const char * format, ...)
{
    va_list arg;
    int res;

    va_start(arg, format);
    res = vfprintf(stdout, format, arg);
    va_end(arg);
    return res;
}
