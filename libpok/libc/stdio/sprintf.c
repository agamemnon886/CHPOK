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
 */

/**
 * @file
 * snprintf() and vsnprintf() of libpok: formatted output into a buffer.
 */

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements snprintf() and
 * vsnprintf() of libpok's C library. Rule 17.1: these functions take variable
 * arguments, as in the C standard.
 */
#include <stdio.h>
#include "printf_emitter.h"

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the callback gets its
 * private data as a pointer to void, which points to the object named by the
 * type it is converted to.
 */

/**
 * @funcname string_stream_emit_character
 *
 * @description
 * The output function of vsnprintf(): stores a character if there is room (one
 * byte stays for the NUL) and counts it in any case.
 *
 * @params
 * @table
 * @row{c, char, [in] The character.}
 * @row{_sstream, void *, [in,out] The buffer and its counts.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{sstream, string_stream_t *, The buffer and its counts}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p sstream to @p{_sstream}.
 * 2. If @p{sstream->bytes_written} is less than @p{sstream->bytes_max}:
 *    1. Set @p{sstream->str[sstream->bytes_written]} to @p c.
 * 3. Increment @p{sstream->bytes_written}.
 *
 * @calls
 * None.
 */
static void string_stream_emit_character(char c, void *_sstream)
{
    string_stream_t* sstream = _sstream;

    if(sstream->bytes_written < sstream->bytes_max) {
        sstream->str[sstream->bytes_written] = c;
    }

    sstream->bytes_written++;
}

/**
 * @funcname vsnprintf
 *
 * @description
 * Formatted output into a buffer of a size, NUL-terminated (C standard); the
 * output is cut to the size.
 *
 * @params
 * @table
 * @row{s, char *, [out] The buffer.}
 * @row{n, size_t, [in] Its size.}
 * @row{format, const char *, [in] The format.}
 * @row{arg, va_list, [in] The variable arguments.}
 * @endtable
 *
 * @return The number of characters of the whole output (without the NUL).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{end, size_t, The position of the NUL}
 * @row{sstream, string_stream_t, The buffer and its counts}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p sstream.str to @p s.
 * 2. Set @p sstream.bytes_written to @p{0U}.
 * 3. Set @p sstream.bytes_max to @p{(n - 1U)} if @p n is greater than @p{0U},
 *    otherwise @p{0U}.
 * 4. Call @p printf_emitter() with the arguments the address of
 *    @p{string_stream_emit_character}, the address of @p sstream, @p format and
 *    @p arg.
 * 5. If @p n is greater than @p{0U}:
 *    1. Set @p end to @p sstream.bytes_written if @p sstream.bytes_written is
 *       less than @p sstream.bytes_max, otherwise @p sstream.bytes_max.
 *    2. Set @p{s[end]} to @p{'\0'}.
 * 6. Return @p{(int) sstream.bytes_written}.
 *
 * @calls
 * - printf_emitter()
 */
int vsnprintf(char * s, size_t n, const char * format, va_list arg)
{
    string_stream_t sstream;

    sstream.str = s;
    sstream.bytes_written = 0U;
    sstream.bytes_max = (n > 0U) ? (n - 1U) : 0U;

    printf_emitter(&string_stream_emit_character, &sstream, format, arg);

    if(n > 0U) {
        size_t end = (sstream.bytes_written < sstream.bytes_max)
            ? sstream.bytes_written : sstream.bytes_max;
        s[end] = '\0';
    }

    // The count doesn't fit into int only for outputs of 2 GiB or more.
    return (int) sstream.bytes_written;
}

/**
 * @funcname snprintf
 *
 * @description
 * Formatted output into a buffer of a size, NUL-terminated (C standard).
 *
 * @params
 * @table
 * @row{s, char *, [out] The buffer.}
 * @row{n, size_t, [in] Its size.}
 * @row{format, const char *, [in] The format.}
 * @row{..., ..., [in] The arguments of the conversions.}
 * @endtable
 *
 * @return The number of characters of the whole output (without the NUL).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arg, va_list, The variable arguments}
 * @row{res, int, The number of characters}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p va_start() with the arguments @p arg and @p format.
 * 2. Call @p vsnprintf() with the arguments @p s, @p n, @p format and @p arg,
 *    and store the result in @p res.
 * 3. Use the macro @p va_end() with the argument @p arg.
 * 4. Return @p res.
 *
 * @calls
 * - vsnprintf()
 */
int snprintf(char * s, size_t n, const char * format, ...)
{
    va_list arg;

    va_start(arg, format);
    int res = vsnprintf (s, n, format, arg);
    va_end(arg);

    return res;
}
