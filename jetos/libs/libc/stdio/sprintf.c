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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: U suffixes for
 * unsigned constants; no restrict qualifiers; counts are size_t;
 * characters are emitted as char; deviations are documented where a
 * guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the type is moved to
 * libpok/libc/stdio/printf_emitter.h; struct string_stream is the typedef
 * string_stream_t.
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
 * Modified by Kirill Brazhnikov, 2026-12-12: snprintf() and vsnprintf() write
 * with the new conversion engine, __libc_format(), and return -1 with errno set
 * on an error; sprintf() and vsprintf() are added.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * snprintf(), sprintf() and their v forms of libc: formatted output to an
 * array.
 */

#include <stdio.h>
#include <stdint.h>
#include "format.h"

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements snprintf(),
 * sprintf(), vsnprintf() and vsprintf() of libc. Rule 17.1:
 * these functions take variable arguments, as in the C standard. Rule
 * 11.5: string_emit() gets its output as a pointer to void, which points to
 * a format_string_t.
 */

/**
 * @funcname string_emit
 *
 * @description
 * Writes a byte of the output of snprintf() or sprintf() to their array, if it
 * has room for it; the output function of their conversion.
 *
 * @params
 * @table
 * @row{c, char, [in] The byte.}
 * @row{data, void *, [in,out] The output, a @p{format_string_t}.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{out, format_string_t *, The output}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SPRINTF_STRING_EMIT_01}: If fewer than @p{out->max} bytes
 *   are written, @p string_emit() shall store @p c at @p{out->str[out->pos]}
 *   and add 1 to @p{out->pos}.
 *   @traced_from{SRQ_LIBC_STDIO_004, SRQ_LIBC_STDIO_005}
 *   @traces_to{LLRQ_LIBC_SPRINTF_STRING_EMIT_01,
 *     LLRQ_LIBC_SPRINTF_STRING_EMIT_02}
 * - @hlrid{HLRQ_LIBC_SPRINTF_STRING_EMIT_02}: If @p{out->max} bytes or more are
 *   written, @p string_emit() shall store nothing and add 1 to @p{out->pos}.
 *   @traced_from{SRQ_LIBC_STDIO_004, SRQ_LIBC_STDIO_005}
 *   @traces_to{LLRQ_LIBC_SPRINTF_STRING_EMIT_01,
 *     LLRQ_LIBC_SPRINTF_STRING_EMIT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SPRINTF_STRING_EMIT_01}: If and only if @p{out->pos} is
 *   less than @p{out->max}, @p string_emit() shall set @p{out->str[out->pos]}
 *   to @p c.
 *   @traced_from{HLRQ_LIBC_SPRINTF_STRING_EMIT_01,
 *     HLRQ_LIBC_SPRINTF_STRING_EMIT_02}
 * - @llrid{LLRQ_LIBC_SPRINTF_STRING_EMIT_02}: @p string_emit() shall increment
 *   @p{out->pos}.
 *   @traced_from{HLRQ_LIBC_SPRINTF_STRING_EMIT_01,
 *     HLRQ_LIBC_SPRINTF_STRING_EMIT_02}
 *
 * @design
 * 1. Set @p out to @p data. @llrref{LLRQ_LIBC_SPRINTF_STRING_EMIT_01}
 * 2. If @p{out->pos} is less than @p{out->max}:
 *    @llrref{LLRQ_LIBC_SPRINTF_STRING_EMIT_01}
 *    1. Set @p{out->str[out->pos]} to @p c.
 * 3. Increment @p{out->pos}. @llrref{LLRQ_LIBC_SPRINTF_STRING_EMIT_02}
 *
 * @calls
 * None.
 */
static void string_emit(char c, void *data)
{
    format_string_t *out = data;

    if (out->pos < out->max) {
        out->str[out->pos] = c;
    }
    out->pos++;
}

/**
 * @funcname vsnprintf
 *
 * @description
 * Stores formatted output in an array of a given size, taking the arguments
 * from a list of arguments (C standard): the bytes that don't fit are dropped,
 * and a null byte ends those stored.
 *
 * @params
 * @table
 * @row{s, char *, [out] The array, or NULL if @p n is 0.}
 * @row{n, size_t, [in] The size of the array.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{arg, va_list, [in] The arguments to convert.}
 * @endtable
 *
 * @return The number of bytes of the whole output, without the null byte, or -1
 * with @p errno set if there is an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{out, format_string_t, The output}
 * @row{result, int, The result of the conversion}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SPRINTF_VSNPRINTF_01}: If @p format is valid and its
 *   output has at most @p{INT_MAX} bytes, @p vsnprintf() shall store in @p s
 *   the first @p n minus 1 bytes of the output of @p format and of the
 *   arguments of @p arg (all of them if they are fewer) followed by a null
 *   byte, nothing if @p n is 0, and return the number of bytes of the whole
 *   output, without the null byte.
 *   @traced_from{SRQ_LIBC_STDIO_005, SRQ_LIBC_STDIO_006}
 *   @traces_to{LLRQ_LIBC_SPRINTF_VSNPRINTF_01, LLRQ_LIBC_SPRINTF_VSNPRINTF_02,
 *     LLRQ_LIBC_SPRINTF_VSNPRINTF_03, LLRQ_LIBC_SPRINTF_VSNPRINTF_04,
 *     LLRQ_LIBC_SPRINTF_VSNPRINTF_05, LLRQ_LIBC_SPRINTF_VSNPRINTF_06}
 * - @hlrid{HLRQ_LIBC_SPRINTF_VSNPRINTF_02}: If @p format is invalid or its
 *   output can't be made, @p vsnprintf() shall store in @p s, if @p n is
 *   greater than 0, the first bytes of the output before the error that fit,
 *   followed by a null byte, set @p errno to @p{EINVAL}, @p{EOVERFLOW},
 *   @p{EILSEQ} or @p{ENOMEM}, as @p{__libc_format()} sets it, and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_005, SRQ_LIBC_STDIO_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SPRINTF_VSNPRINTF_01, LLRQ_LIBC_SPRINTF_VSNPRINTF_02,
 *     LLRQ_LIBC_SPRINTF_VSNPRINTF_03, LLRQ_LIBC_SPRINTF_VSNPRINTF_04,
 *     LLRQ_LIBC_SPRINTF_VSNPRINTF_05, LLRQ_LIBC_SPRINTF_VSNPRINTF_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SPRINTF_VSNPRINTF_01}: @p vsnprintf() shall set
 *   @p{out.str} to @p s, @p{out.pos} to 0, and @p{out.max} to @p n minus 1 if
 *   @p n is greater than 0 and to 0 if not.
 *   @traced_from{HLRQ_LIBC_SPRINTF_VSNPRINTF_01,
 *     HLRQ_LIBC_SPRINTF_VSNPRINTF_02}
 * - @llrid{LLRQ_LIBC_SPRINTF_VSNPRINTF_02}: @p vsnprintf() shall call
 *   @p{__libc_format()} once with @p string_emit(), the address of @p out,
 *   @p format and @p arg.
 *   @traced_from{HLRQ_LIBC_SPRINTF_VSNPRINTF_01,
 *     HLRQ_LIBC_SPRINTF_VSNPRINTF_02}
 * - @llrid{LLRQ_LIBC_SPRINTF_VSNPRINTF_03}: If @p n is greater than 0 and
 *   @p{out.pos} is less than @p{out.max}, @p vsnprintf() shall set
 *   @p{s[out.pos]} to @p{'\0'}.
 *   @traced_from{HLRQ_LIBC_SPRINTF_VSNPRINTF_01,
 *     HLRQ_LIBC_SPRINTF_VSNPRINTF_02}
 * - @llrid{LLRQ_LIBC_SPRINTF_VSNPRINTF_04}: If @p n is greater than 0 and
 *   @p{out.pos} is not less than @p{out.max}, @p vsnprintf() shall set
 *   @p{s[out.max]} to @p{'\0'}.
 *   @traced_from{HLRQ_LIBC_SPRINTF_VSNPRINTF_01,
 *     HLRQ_LIBC_SPRINTF_VSNPRINTF_02}
 * - @llrid{LLRQ_LIBC_SPRINTF_VSNPRINTF_05}: If @p n is 0, @p vsnprintf() shall
 *   store no null byte.
 *   @traced_from{HLRQ_LIBC_SPRINTF_VSNPRINTF_01,
 *     HLRQ_LIBC_SPRINTF_VSNPRINTF_02}
 * - @llrid{LLRQ_LIBC_SPRINTF_VSNPRINTF_06}: @p vsnprintf() shall return the
 *   result of @p{__libc_format()}.
 *   @traced_from{HLRQ_LIBC_SPRINTF_VSNPRINTF_01,
 *     HLRQ_LIBC_SPRINTF_VSNPRINTF_02}
 *
 * @design
 * 1. Set @p{out.str} to @p s. @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_01}
 * 2. Set @p{out.pos} to @p{0U}. @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_01}
 * 3. Set @p{out.max} to @p{0U}. @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_01}
 * 4. If @p n is greater than @p{0U}: @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_01}
 *    1. Set @p{out.max} to @p{n - 1U}.
 * 5. Call @p{__libc_format()} with the arguments @p{string_emit}, @p{&out},
 *    @p format and @p arg, and store the result in @p result.
 *    @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_02}
 * 6. If @p n is greater than @p{0U}: @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_03},
 *    @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_04},
 *    @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_05}
 *    1. If @p{out.pos} is less than @p{out.max}:
 *       @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_03}
 *       1. Set @p{s[out.pos]} to @p{'\0'}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_04}
 *       1. Set @p{s[out.max]} to @p{'\0'}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_SPRINTF_VSNPRINTF_06}
 *
 * @calls
 * - `__libc_format()`
 */
int vsnprintf(char * s, size_t n, const char * format, va_list arg)
{
    format_string_t out;
    int result;

    out.str = s;
    out.pos = 0U;
    out.max = 0U;
    if (n > 0U) {
        out.max = n - 1U;
    }
    result = __libc_format(string_emit, &out, format, arg);
    if (n > 0U) {
        if (out.pos < out.max) {
            s[out.pos] = '\0';
        } else {
            s[out.max] = '\0';
        }
    }
    return result;
}

/**
 * @funcname snprintf
 *
 * @description
 * Stores formatted output in an array of a given size (C standard): the bytes
 * that don't fit are dropped, and a null byte ends those stored.
 *
 * @params
 * @table
 * @row{s, char *, [out] The array, or NULL if @p n is 0.}
 * @row{n, size_t, [in] The size of the array.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{..., ..., [in] The arguments to convert.}
 * @endtable
 *
 * @return The number of bytes of the whole output, without the null byte, or -1
 * with @p errno set if there is an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arg, va_list, The arguments}
 * @row{res, int, The result of @p vsnprintf()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SPRINTF_SNPRINTF_01}: If @p format is valid and its output
 *   has at most @p{INT_MAX} bytes, @p snprintf() shall store in @p s the first
 *   @p n minus 1 bytes of the output of @p format and of the arguments after it
 *   (all of them if they are fewer) followed by a null byte, nothing if @p n is
 *   0, and return the number of bytes of the whole output, without the null
 *   byte.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_005}
 *   @traces_to{LLRQ_LIBC_SPRINTF_SNPRINTF_01}
 * - @hlrid{HLRQ_LIBC_SPRINTF_SNPRINTF_02}: If @p format is invalid or its
 *   output can't be made, @p snprintf() shall store in @p s, if @p n is greater
 *   than 0, the first bytes of the output before the error that fit, followed
 *   by a null byte, set @p errno to @p{EINVAL}, @p{EOVERFLOW}, @p{EILSEQ} or
 *   @p{ENOMEM}, as @p{__libc_format()} sets it, and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_005, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SPRINTF_SNPRINTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SPRINTF_SNPRINTF_01}: @p snprintf() shall call
 *   @p vsnprintf() once with @p s, @p n, @p format and the list of the
 *   arguments after it, and return its result.
 *   @traced_from{HLRQ_LIBC_SPRINTF_SNPRINTF_01, HLRQ_LIBC_SPRINTF_SNPRINTF_02}
 *
 * @design
 * 1. Use the macro @p va_start() with the arguments @p arg and @p format.
 *    @llrref{LLRQ_LIBC_SPRINTF_SNPRINTF_01}
 * 2. Call @p vsnprintf() with the arguments @p s, @p n, @p format and @p arg,
 *    and store the result in @p res. @llrref{LLRQ_LIBC_SPRINTF_SNPRINTF_01}
 * 3. Use the macro @p va_end() with the argument @p arg.
 *    @llrref{LLRQ_LIBC_SPRINTF_SNPRINTF_01}
 * 4. Return @p res. @llrref{LLRQ_LIBC_SPRINTF_SNPRINTF_01}
 *
 * @calls
 * - vsnprintf()
 */
int snprintf(char * s, size_t n, const char * format, ...)
{
    va_list arg;
    int res;

    va_start(arg, format);
    res = vsnprintf(s, n, format, arg);
    va_end(arg);
    return res;
}

/**
 * @funcname vsprintf
 *
 * @description
 * Stores formatted output, followed by a null byte, in an array, taking the
 * arguments from a list of arguments (C standard); the array must have room for
 * it.
 *
 * @params
 * @table
 * @row{s, char *, [out] The array.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{arg, va_list, [in] The arguments to convert.}
 * @endtable
 *
 * @return The number of bytes stored, without the null byte, or -1 with
 * @p errno set if there is an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{out, format_string_t, The output}
 * @row{result, int, The result of the conversion}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SPRINTF_VSPRINTF_01}: If @p format is valid and its output
 *   has at most @p{INT_MAX} bytes, @p vsprintf() shall store in @p s the output
 *   of @p format and of the arguments of @p arg followed by a null byte, and
 *   return the number of bytes of the output.
 *   @traced_from{SRQ_LIBC_STDIO_004, SRQ_LIBC_STDIO_006}
 *   @traces_to{LLRQ_LIBC_SPRINTF_VSPRINTF_01, LLRQ_LIBC_SPRINTF_VSPRINTF_02}
 * - @hlrid{HLRQ_LIBC_SPRINTF_VSPRINTF_02}: If @p format is invalid or its
 *   output can't be made, @p vsprintf() shall store in @p s the output before
 *   the error followed by a null byte, set @p errno to @p{EINVAL},
 *   @p{EOVERFLOW}, @p{EILSEQ} or @p{ENOMEM}, as @p{__libc_format()} sets it,
 *   and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_004, SRQ_LIBC_STDIO_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SPRINTF_VSPRINTF_01, LLRQ_LIBC_SPRINTF_VSPRINTF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SPRINTF_VSPRINTF_01}: @p vsprintf() shall set @p{out.str}
 *   to @p s, @p{out.pos} to 0 and @p{out.max} to @p{SIZE_MAX}, and call
 *   @p{__libc_format()} once with @p string_emit(), the address of @p out,
 *   @p format and @p arg.
 *   @traced_from{HLRQ_LIBC_SPRINTF_VSPRINTF_01, HLRQ_LIBC_SPRINTF_VSPRINTF_02}
 * - @llrid{LLRQ_LIBC_SPRINTF_VSPRINTF_02}: @p vsprintf() shall then set
 *   @p{s[out.pos]} to @p{'\0'} and return the result of @p{__libc_format()}.
 *   @traced_from{HLRQ_LIBC_SPRINTF_VSPRINTF_01, HLRQ_LIBC_SPRINTF_VSPRINTF_02}
 *
 * @design
 * 1. Set @p{out.str} to @p s. @llrref{LLRQ_LIBC_SPRINTF_VSPRINTF_01}
 * 2. Set @p{out.pos} to @p{0U}. @llrref{LLRQ_LIBC_SPRINTF_VSPRINTF_01}
 * 3. Set @p{out.max} to @p{SIZE_MAX}. @llrref{LLRQ_LIBC_SPRINTF_VSPRINTF_01}
 * 4. Call @p{__libc_format()} with the arguments @p{string_emit}, @p{&out},
 *    @p format and @p arg, and store the result in @p result.
 *    @llrref{LLRQ_LIBC_SPRINTF_VSPRINTF_01}
 * 5. Set @p{s[out.pos]} to @p{'\0'}. @llrref{LLRQ_LIBC_SPRINTF_VSPRINTF_02}
 * 6. Return @p result. @llrref{LLRQ_LIBC_SPRINTF_VSPRINTF_02}
 *
 * @calls
 * - `__libc_format()`
 */
int vsprintf(char * s, const char * format, va_list arg)
{
    format_string_t out;
    int result;

    out.str = s;
    out.pos = 0U;
    out.max = SIZE_MAX;
    result = __libc_format(string_emit, &out, format, arg);
    s[out.pos] = '\0';
    return result;
}

/**
 * @funcname sprintf
 *
 * @description
 * Stores formatted output, followed by a null byte, in an array (C standard);
 * the array must have room for it.
 *
 * @params
 * @table
 * @row{s, char *, [out] The array.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{..., ..., [in] The arguments to convert.}
 * @endtable
 *
 * @return The number of bytes stored, without the null byte, or -1 with
 * @p errno set if there is an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arg, va_list, The arguments}
 * @row{res, int, The result of @p vsprintf()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SPRINTF_SPRINTF_01}: If @p format is valid and its output
 *   has at most @p{INT_MAX} bytes, @p sprintf() shall store in @p s the output
 *   of @p format and of the arguments after it followed by a null byte, and
 *   return the number of bytes of the output.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_004}
 *   @traces_to{LLRQ_LIBC_SPRINTF_SPRINTF_01}
 * - @hlrid{HLRQ_LIBC_SPRINTF_SPRINTF_02}: If @p format is invalid or its output
 *   can't be made, @p sprintf() shall store in @p s the output before the error
 *   followed by a null byte, set @p errno to @p{EINVAL}, @p{EOVERFLOW},
 *   @p{EILSEQ} or @p{ENOMEM}, as @p{__libc_format()} sets it, and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_004, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SPRINTF_SPRINTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SPRINTF_SPRINTF_01}: @p sprintf() shall call @p vsprintf()
 *   once with @p s, @p format and the list of the arguments after it, and
 *   return its result.
 *   @traced_from{HLRQ_LIBC_SPRINTF_SPRINTF_01, HLRQ_LIBC_SPRINTF_SPRINTF_02}
 *
 * @design
 * 1. Use the macro @p va_start() with the arguments @p arg and @p format.
 *    @llrref{LLRQ_LIBC_SPRINTF_SPRINTF_01}
 * 2. Call @p vsprintf() with the arguments @p s, @p format and @p arg, and
 *    store the result in @p res. @llrref{LLRQ_LIBC_SPRINTF_SPRINTF_01}
 * 3. Use the macro @p va_end() with the argument @p arg.
 *    @llrref{LLRQ_LIBC_SPRINTF_SPRINTF_01}
 * 4. Return @p res. @llrref{LLRQ_LIBC_SPRINTF_SPRINTF_01}
 *
 * @calls
 * - vsprintf()
 */
int sprintf(char * s, const char * format, ...)
{
    va_list arg;
    int res;

    va_start(arg, format);
    res = vsprintf(s, format, arg);
    va_end(arg);
    return res;
}
