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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: nested formats
 * (%c, %D, %T, ...) are processed with a stack of formats instead of
 * recursion, and numbers are printed without <stdarg.h>; every switch
 * clause ends with break. Fixed conversions: %m and %j were one less, %C
 * printed the year modulo 100, %e was zero-padded, %F used U+2212 instead of
 * '-', %G printed two digits, %I printed 01 for noon, %U, %V and %W were
 * computed wrongly and %U and %W were not zero-padded, %z treated the
 * timezone as minutes, and %% printed "%??". A literal text that didn't fit
 * was silently truncated instead of making strftime() return 0.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro and the type are moved
 * to time_internal.h; struct time_format_state is the typedef
 * time_format_state_t.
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
 * Modified by Kirill Brazhnikov, 2026-12-12: the conversions %C, %F, %G and %Y
 * take the flag 0 or + and a minimum field width of POSIX (time_print_year(),
 * time_digits()), %s gives the seconds since the Epoch, %Z the name tm_zone and
 * %z the offset tm_gmtoff (time_print_zone()), the years are 64-bit, ISO weeks
 * are counted for any year, a result that doesn't fit sets errno to ERANGE, and
 * the C locale is __libc_time_locale_c; each function has its requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strftime() of libc.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "time_internal.h"

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements one of the
 * <time.h> functions of libc.
 */

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): the output position moves
 * forward by the number of bytes written.
 */

/**
 * @funcname time_print_char
 *
 * @description
 * Appends a byte to the output of strftime(), if there is room for it and the
 * terminating null byte.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{c, char, [in] The byte.}
 * @endtable
 *
 * @return true if the byte is appended, false if there is no room.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_01}: If the output has room for
 *   @p c and a null byte, @p time_print_char() shall append @p c to it and
 *   return true.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_01}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_02}: If the output has no room
 *   for them, @p time_print_char() shall append nothing and return false.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_01}: If @p{tfs->n} is greater
 *   than 1, @p time_print_char() shall store @p c at @p{tfs->out}, increment
 *   @p{tfs->out} and @p{tfs->bytes_used_total}, decrement @p{tfs->n} and return
 *   true.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_02}: If @p{tfs->n} is 0 or 1,
 *   @p time_print_char() shall return false without writing.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_02}
 *
 * @design
 * 1. Set @p ok to false. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_02}
 * 2. If @p{tfs->n} is greater than @p{1U}:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_01}
 *    1. Set @p{*tfs->out} to @p c.
 *    2. Increment @p{tfs->out}.
 *    3. Decrement @p{tfs->n}.
 *    4. Increment @p{tfs->bytes_used_total}.
 *    5. Set @p ok to true.
 * 3. Return @p ok. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_01},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_02}
 *
 * @calls
 * None.
 */
static bool time_print_char(time_format_state_t *tfs, char c)
{
    bool ok = false;

    if (tfs->n > 1U) {
        *tfs->out = c;
        tfs->out++;
        tfs->n--;
        tfs->bytes_used_total++;
        ok = true;
    }
    return ok;
}

/**
 * @funcname time_print_string
 *
 * @description
 * Appends a string to the output of strftime(), if there is room for it and the
 * terminating null byte.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return true if the string is appended, false if there is no room.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bytes_needed, size_t, The length of @p s}
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_01}: If the output has room for
 *   @p s and a null byte, @p time_print_string() shall append the bytes of @p s
 *   to it and return true.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_01,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_02}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_02}: If the output has no room
 *   for them, @p time_print_string() shall append nothing and return false.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_01,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_01}: @p time_print_string()
 *   shall call @p strlen() once with @p s.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_02}: If that length is less
 *   than @p{tfs->n}, @p time_print_string() shall copy those bytes to
 *   @p{tfs->out} with @p memcpy(), once, move @p{tfs->out} past them, add the
 *   length to @p{tfs->bytes_used_total}, subtract it from @p{tfs->n} and return
 *   true.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_03}: If that length is
 *   @p{tfs->n} or more, @p time_print_string() shall return false without
 *   writing.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_02}
 *
 * @design
 * 1. Call @p strlen() with the argument @p s, and store the result in
 *    @p bytes_needed. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_01}
 * 2. Set @p ok to false. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_03}
 * 3. If @p bytes_needed is less than @p{tfs->n}:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_02}
 *    1. Call @p memcpy() with the arguments @p{tfs->out}, @p s and
 *       @p bytes_needed, and discard the result.
 *    2. Add @p bytes_needed to @p{tfs->bytes_used_total}.
 *    3. Add @p bytes_needed to @p{tfs->out}.
 *    4. Subtract @p bytes_needed from @p{tfs->n}.
 *    5. Set @p ok to true.
 * 4. Return @p ok. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_02},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_03}
 *
 * @calls
 * - strlen()
 * - memcpy()
 */
static bool time_print_string(time_format_state_t *tfs, const char *s)
{
    size_t bytes_needed = strlen(s);
    bool ok = false;

    if (bytes_needed < tfs->n) {
        (void) memcpy(tfs->out, s, bytes_needed);
        tfs->bytes_used_total += bytes_needed;
        tfs->out += bytes_needed;
        tfs->n -= bytes_needed;
        ok = true;
    }
    return ok;
}

/**
 * @funcname time_print_number
 *
 * @description
 * Appends a number to the output of strftime(): its decimal digits, a minus
 * sign before them if it is negative, padded on the left to a width with a
 * padding byte.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{value, int64_t, [in] The number.}
 * @row{width, uint32_t, [in] The least number of bytes, at most
 *   @p{TIME_NUMBER_SIZE}.}
 * @row{pad, char, [in] The padding byte.}
 * @endtable
 *
 * @return true if the number is appended, false if there is no room for all of
 * it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{digits, static const char[11], The digits}
 * @row{buf, char[TIME_NUMBER_SIZE], The bytes, from the last}
 * @row{len, uint32_t, The number of bytes in @p buf}
 * @row{magnitude, uint64_t, The absolute value of @p value}
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01}: If the output has room for
 *   them and a null byte, @p time_print_number() shall append @p pad as many
 *   times as needed to make @p width bytes, then a minus sign if @p value is
 *   negative, then the decimal digits of the absolute value of @p value, and
 *   return true.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_03,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_04,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_05}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02}: If the output has no room
 *   for all of them, @p time_print_number() shall append the first of them that
 *   fit and return false.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_03,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_04,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01}: @p time_print_number()
 *   shall store in @p buf, from its first byte, the decimal digits of the
 *   absolute value of @p value, the last digit first, at least one.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02}: If and only if @p value is
 *   negative, @p time_print_number() shall add @p{'-'} to @p buf after the
 *   digits.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_03}: @p time_print_number()
 *   shall add @p pad to @p buf while it holds fewer than @p width bytes and
 *   fewer than @p{TIME_NUMBER_SIZE}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_04}: @p time_print_number()
 *   shall call @p time_print_char() for each byte of @p buf, from its last,
 *   while each call returns true.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_05}: @p time_print_number()
 *   shall return true if every call returned true, and false if one returned
 *   false.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02}
 *
 * @design
 * 1. Set @p len to @p{0U}. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01}
 * 2. Set @p ok to true. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_05}
 * 3. If @p value is less than @p 0:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01}
 *    1. Set @p magnitude to @p{0U - (uint64_t) value}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01}
 *    1. Set @p magnitude to @p{(uint64_t) value}.
 * 5. Repeat the following while @p magnitude is not equal to @p{0U} (at least
 *    once): @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01}
 *    1. Set @p{buf[len]} to @p{digits[magnitude % TIME_DECIMAL_BASE]}.
 *    2. Increment @p len.
 *    3. Divide @p magnitude by @p{TIME_DECIMAL_BASE}.
 * 6. If @p value is less than @p 0:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02}
 *    1. Set @p{buf[len]} to @p{'-'}.
 *    2. Increment @p len.
 * 7. While @p len is less than @p width and @p len is less than
 *    @p{(uint32_t) sizeof(buf)}:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_03}
 *    1. Set @p{buf[len]} to @p pad.
 *    2. Increment @p len.
 * 8. While @p ok is true and @p len is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_04}
 *    1. Decrement @p len.
 *    2. Call @p time_print_char() with the arguments @p tfs and @p{buf[len]},
 *       and store the result in @p ok.
 * 9. Return @p ok. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_05}
 *
 * @calls
 * - time_print_char()
 */
static bool time_print_number(time_format_state_t *tfs, int64_t value,
                              uint32_t width, char pad)
{
    static const char digits[] = "0123456789";
    char buf[TIME_NUMBER_SIZE];
    uint32_t len = 0U;
    uint64_t magnitude;
    bool ok = true;

    if (value < 0) {
        magnitude = 0U - (uint64_t) value;
    } else {
        magnitude = (uint64_t) value;
    }
    do {
        buf[len] = digits[magnitude % TIME_DECIMAL_BASE];
        len++;
        magnitude /= TIME_DECIMAL_BASE;
    } while (magnitude != 0U);
    if (value < 0) {
        buf[len] = '-';
        len++;
    }
    while ((len < width) && (len < (uint32_t) sizeof(buf))) {
        buf[len] = pad;
        len++;
    }
    while (ok && (len > 0U)) {
        len--;
        ok = time_print_char(tfs, buf[len]);
    }
    return ok;
}

/**
 * @funcname time_digits
 *
 * @description
 * Gives the number of decimal digits of a number (1 for 0).
 *
 * @params
 * @table
 * @row{magnitude, uint64_t, [in] The number.}
 * @endtable
 *
 * @return The number of digits.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{m, uint64_t, The number, divided by 10 for each digit counted}
 * @row{count, uint32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_DIGITS_01}: @p time_digits() shall return
 *   the number of decimal digits of @p magnitude, 1 for 0.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_DIGITS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_DIGITS_01}: @p time_digits() shall return 1
 *   plus the number of times that @p magnitude can be divided by
 *   @p{TIME_DECIMAL_BASE} before it is less than @p{TIME_DECIMAL_BASE}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_DIGITS_01}
 *
 * @design
 * 1. Set @p m to @p magnitude. @llrref{LLRQ_LIBC_STRFTIME_TIME_DIGITS_01}
 * 2. Set @p count to @p{1U}. @llrref{LLRQ_LIBC_STRFTIME_TIME_DIGITS_01}
 * 3. While @p m is greater than or equal to @p{TIME_DECIMAL_BASE}:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_DIGITS_01}
 *    1. Divide @p m by @p{TIME_DECIMAL_BASE}.
 *    2. Increment @p count.
 * 4. Return @p count. @llrref{LLRQ_LIBC_STRFTIME_TIME_DIGITS_01}
 *
 * @calls
 * None.
 */
static uint32_t time_digits(uint64_t magnitude)
{
    uint64_t m = magnitude;
    uint32_t count = 1U;

    while (m >= TIME_DECIMAL_BASE) {
        m /= TIME_DECIMAL_BASE;
        count++;
    }
    return count;
}

/**
 * @funcname time_print_year
 *
 * @description
 * Appends a year (or a century) to the output of strftime() with the flag and
 * the minimum field width of its conversion: a minus sign for a negative year,
 * a plus sign with the flag + if the field is longer than a number of bytes,
 * then zeros up to the width, then the digits.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{value, int64_t, [in] The year, or the century.}
 * @row{flag, char, [in] The flag: @p{'0'}, @p{'+'} or @p{'\0'} for none.}
 * @row{width, uint32_t, [in] The minimum field width, 0 for none.}
 * @row{threshold, uint32_t, [in] The length of the field above which the flag +
 *   writes a plus sign: 4 for a year, 2 for a century.}
 * @endtable
 *
 * @return true if the year is appended, false if there is no room for all of
 * it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{magnitude, uint64_t, The absolute value of @p value}
 * @row{digits, uint32_t, Its number of digits}
 * @row{used, uint32_t, The bytes of the field so far}
 * @row{field, uint32_t, The length of the field: @p width or the digits and the
 *   minus sign, the greater}
 * @row{sign, char, The sign, @p{'\0'} for none}
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01}: If the output has room for
 *   them and a null byte, @p time_print_year() shall append a minus sign if
 *   @p value is negative, or a plus sign if @p flag is @p{'+'}, @p value is 0
 *   or more and the field (the greater of @p width and the digits with their
 *   sign) is longer than @p threshold, then @p{'0'} up to @p width bytes, then
 *   the digits of the absolute value of @p value, and return true.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_03,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_04,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_05,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_06}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}: If the output has no room
 *   for all of them, @p time_print_year() shall append the first of them that
 *   fit and return false.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_03,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_04,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_05,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_06,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01}: @p time_print_year() shall
 *   take as @p digits the result of @p time_digits(), called once with the
 *   absolute value of @p value, and count them in @p used.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}: If @p value is negative,
 *   @p time_print_year() shall take @p{'-'} as the sign and count it in
 *   @p used.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_03}: If @p flag is @p{'+'},
 *   @p value is 0 or more and the greater of @p width and @p used is greater
 *   than @p threshold, @p time_print_year() shall take @p{'+'} as the sign and
 *   count it in @p used.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_04}: If and only if there is a
 *   sign, @p time_print_year() shall append it with @p time_print_char(), once.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_05}: @p time_print_year() shall
 *   append @p{'0'} with @p time_print_char() while the appends succeed and
 *   @p used, increased by one for each, is less than @p width.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_06}: If the appends succeeded,
 *   @p time_print_year() shall return the result of @p time_print_number(),
 *   called once with @p tfs, the absolute value of @p value, 1 and @p{'0'}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_07}: If an append failed,
 *   @p time_print_year() shall return false.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}
 *
 * @design
 * 1. Set @p sign to @p{'\0'}. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_04}
 * 2. Set @p ok to true. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_06},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_07}
 * 3. If @p value is less than @p 0:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01}
 *    1. Set @p magnitude to @p{0U - (uint64_t) value}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01}
 *    1. Set @p magnitude to @p{(uint64_t) value}.
 * 5. Call @p time_digits() with the argument @p magnitude, and store the result
 *    in @p digits. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01}
 * 6. Set @p used to @p digits. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01}
 * 7. If @p value is less than @p 0:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02}
 *    1. Set @p sign to @p{'-'}.
 *    2. Increment @p used.
 * 8. If @p width is greater than @p used:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_03}
 *    1. Set @p field to @p width.
 * 9. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_03}
 *    1. Set @p field to @p used.
 * 10. If @p flag is equal to @p{'+'} and @p value is greater than or equal to
 *     @p 0 and @p field is greater than @p threshold:
 *     @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_03}
 *     1. Set @p sign to @p{'+'}.
 *     2. Increment @p used.
 * 11. If @p sign is not equal to @p{'\0'}:
 *     @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_04}
 *     1. Call @p time_print_char() with the arguments @p tfs and @p sign, and
 *        store the result in @p ok.
 * 12. While @p ok is true and @p used is less than @p width:
 *     @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_05}
 *     1. Call @p time_print_char() with the arguments @p tfs and @p{'0'}, and
 *        store the result in @p ok.
 *     2. Increment @p used.
 * 13. If @p ok is true: @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_06},
 *     @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_07}
 *     1. Call @p time_print_number() with the arguments @p tfs,
 *        @p{(int64_t) magnitude}, @p{TIME_NO_WIDTH} and @p{'0'}, and store the
 *        result in @p ok.
 * 14. Return @p ok. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_06},
 *     @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_07}
 *
 * @calls
 * - time_digits()
 * - time_print_char()
 * - time_print_number()
 */
static bool time_print_year(time_format_state_t *tfs, int64_t value,
                            char flag, uint32_t width, uint32_t threshold)
{
    uint64_t magnitude;
    uint32_t digits;
    uint32_t used;
    uint32_t field;
    char sign = '\0';
    bool ok = true;

    if (value < 0) {
        magnitude = 0U - (uint64_t) value;
    } else {
        magnitude = (uint64_t) value;
    }
    digits = time_digits(magnitude);
    used = digits;
    if (value < 0) {
        sign = '-';
        used++;
    }
    if (width > used) {
        field = width;
    } else {
        field = used;
    }
    if ((flag == '+') && (value >= 0) && (field > threshold)) {
        sign = '+';
        used++;
    }
    if (sign != '\0') {
        ok = time_print_char(tfs, sign);
    }
    while (ok && (used < width)) {
        ok = time_print_char(tfs, '0');
        used++;
    }
    if (ok) {
        ok = time_print_number(tfs, (int64_t) magnitude, TIME_NO_WIDTH, '0');
    }
    return ok;
}

/**
 * @funcname time_print_name
 *
 * @description
 * Appends a name of a table to the output of strftime(), or @p{"?"} for an
 * index outside the table.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{names, const char *const[], [in] The table.}
 * @row{count, int32_t, [in] The number of names.}
 * @row{index, int32_t, [in] The index of the name.}
 * @endtable
 *
 * @return The result of time_print_string().
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_01}: If @p index is from 0 to
 *   @p count minus 1, @p time_print_name() shall append the name
 *   @p{names[index]} as @p time_print_string() does.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_01}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_02}: If @p index is outside 0 to
 *   @p count minus 1, @p time_print_name() shall append @p{"?"} as
 *   @p time_print_string() does.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_01}: If @p index is 0 or more and
 *   less than @p count, @p time_print_name() shall return the result of
 *   @p time_print_string(), called once with @p tfs and @p{names[index]}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_02}: If @p index is negative or
 *   not less than @p count, @p time_print_name() shall return the result of
 *   @p time_print_string(), called once with @p tfs and @p{"?"}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_02}
 *
 * @design
 * 1. If @p index is greater than or equal to @p 0 and @p index is less than
 *    @p count: @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_01}
 *    1. Call @p time_print_string() with the arguments @p tfs and
 *       @p{names[index]}, and return its result.
 * 2. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_02}
 *    1. Call @p time_print_string() with the arguments @p tfs and @p{"?"}, and
 *       return its result.
 *
 * @calls
 * - time_print_string()
 */
static bool time_print_name(time_format_state_t *tfs,
                            const char *const names[], int32_t count,
                            int32_t index)
{
    if ((index >= 0) && (index < count)) {
        return time_print_string(tfs, names[index]);
    } else {
        return time_print_string(tfs, "?");
    }
}

/**
 * @funcname iso_weeks_in_year
 *
 * @description
 * Gives the number of weeks of a week-based year of ISO 8601: 53 if its 31
 * December is a Thursday or the 31 December before is a Wednesday, 52 if not.
 *
 * @params
 * @table
 * @row{year, int64_t, [in] The year.}
 * @endtable
 *
 * @return 53 or 52.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{dec31_wday, int64_t, The day of the week of its 31 December, 0 (Sunday)
 *   to 6}
 * @row{prev_wday, int64_t, That of the year before}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01}: If the 31 December of
 *   @p year is a Thursday or the 31 December of the year before is a Wednesday,
 *   @p iso_weeks_in_year() shall return 53.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01,
 *     LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02,
 *     LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_03,
 *     LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_04}
 * - @hlrid{HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02}: If neither is,
 *   @p iso_weeks_in_year() shall return 52.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01,
 *     LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02,
 *     LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_03,
 *     LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01}: @p iso_weeks_in_year()
 *   shall take the days of the 31 December of @p year and of the year before
 *   from @p{__libc_time_days_from_civil()}, called once for each with
 *   @p{TIME_DECEMBER} and @p{TIME_MDAY_MAX}, plus @p{TIME_EPOCH_WDAY}, modulo
 *   @p{TIME_DAYS_PER_WEEK}, as their days of the week.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01,
 *     HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02}: If and only if the day of
 *   the week of the 31 December of @p year is negative, @p iso_weeks_in_year()
 *   shall add @p{TIME_DAYS_PER_WEEK} to it.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01,
 *     HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_03}: If and only if that of the
 *   year before is negative, @p iso_weeks_in_year() shall add
 *   @p{TIME_DAYS_PER_WEEK} to it.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01,
 *     HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_04}: If the first is
 *   @p{TIME_THURSDAY} or the second is @p{TIME_WEDNESDAY},
 *   @p iso_weeks_in_year() shall return @p{TIME_ISO_WEEKS_LONG}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_05}: If the first is not
 *   @p{TIME_THURSDAY} and the second is not @p{TIME_WEDNESDAY},
 *   @p iso_weeks_in_year() shall return @p{TIME_ISO_WEEKS_SHORT}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02}
 *
 * @design
 * 1. Call @p{__libc_time_days_from_civil()} with the arguments @p year,
 *    @p{TIME_DECEMBER} and @p{TIME_MDAY_MAX}, and set @p dec31_wday to the
 *    result plus @p{TIME_EPOCH_WDAY}, modulo @p{TIME_DAYS_PER_WEEK}.
 *    @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01}
 * 2. Call @p{__libc_time_days_from_civil()} with the arguments @p{year - 1},
 *    @p{TIME_DECEMBER} and @p{TIME_MDAY_MAX}, and set @p prev_wday to the
 *    result plus @p{TIME_EPOCH_WDAY}, modulo @p{TIME_DAYS_PER_WEEK}.
 *    @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01}
 * 3. If @p dec31_wday is less than @p 0:
 *    @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02}
 *    1. Add @p{TIME_DAYS_PER_WEEK} to @p dec31_wday.
 * 4. If @p prev_wday is less than @p 0:
 *    @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_03}
 *    1. Add @p{TIME_DAYS_PER_WEEK} to @p prev_wday.
 * 5. If @p dec31_wday is equal to @p{TIME_THURSDAY} or @p prev_wday is equal to
 *    @p{TIME_WEDNESDAY}: @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_04}
 *    1. Return @p{TIME_ISO_WEEKS_LONG}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_05}
 *    1. Return @p{TIME_ISO_WEEKS_SHORT}.
 *
 * @calls
 * - `__libc_time_days_from_civil()`
 */
static int32_t iso_weeks_in_year(int64_t year)
{
    int64_t dec31_wday = (__libc_time_days_from_civil(year, TIME_DECEMBER,
                                                      TIME_MDAY_MAX)
                          + TIME_EPOCH_WDAY) % TIME_DAYS_PER_WEEK;
    int64_t prev_wday = (__libc_time_days_from_civil(year - 1, TIME_DECEMBER,
                                                     TIME_MDAY_MAX)
                         + TIME_EPOCH_WDAY) % TIME_DAYS_PER_WEEK;

    if (dec31_wday < 0) {
        dec31_wday += TIME_DAYS_PER_WEEK;
    }
    if (prev_wday < 0) {
        prev_wday += TIME_DAYS_PER_WEEK;
    }
    if ((dec31_wday == TIME_THURSDAY) || (prev_wday == TIME_WEDNESDAY)) {
        return TIME_ISO_WEEKS_LONG;
    } else {
        return TIME_ISO_WEEKS_SHORT;
    }
}

/**
 * @funcname iso_week
 *
 * @description
 * Gives the week-based year and the week number of ISO 8601 of a date: the
 * weeks start on Monday, and the first week of a year is the one with its first
 * Thursday.
 *
 * @params
 * @table
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @row{year, int64_t *, [out] Where the week-based year is stored.}
 * @row{week, int32_t *, [out] Where the week number is stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{y, int64_t, The week-based year}
 * @row{wday_monday, int32_t, The day of the week, 1 (Monday) to 7}
 * @row{w, int32_t, The week number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_ISO_WEEK_01}: @p iso_week() shall store at
 *   @p year and @p week the week-based year and the week number of ISO 8601 of
 *   the date that @p tm_year, @p tm_wday and @p tm_yday of @p timeptr give.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_ISO_WEEK_01, LLRQ_LIBC_STRFTIME_ISO_WEEK_02,
 *     LLRQ_LIBC_STRFTIME_ISO_WEEK_03, LLRQ_LIBC_STRFTIME_ISO_WEEK_04,
 *     LLRQ_LIBC_STRFTIME_ISO_WEEK_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEK_01}: @p iso_week() shall take the year
 *   @p tm_year plus @p{TIME_TM_YEAR_BASE} and the week number @p tm_yday plus
 *   1, minus the day of the week counted from Monday (1 to 7), plus
 *   @p{TIME_ISO_WEEK_OFFSET}, divided by @p{TIME_DAYS_PER_WEEK}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEK_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEK_02}: If that week number is less than 1,
 *   @p iso_week() shall take the year before and its number of weeks, from
 *   @p iso_weeks_in_year(), called once.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEK_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEK_03}: If that week number is 1 or more
 *   and greater than the result of @p iso_weeks_in_year() for the year,
 *   @p iso_week() shall take the year after and the week 1.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEK_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEK_04}: If that week number is from 1 to
 *   the result of @p iso_weeks_in_year() for the year, @p iso_week() shall
 *   leave the year and the week as they are.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEK_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_ISO_WEEK_05}: @p iso_week() shall store the year
 *   at @p year and the week at @p week.
 *   @traced_from{HLRQ_LIBC_STRFTIME_ISO_WEEK_01}
 *
 * @design
 * 1. Set @p y to @p{(int64_t) timeptr->tm_year + TIME_TM_YEAR_BASE}.
 *    @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_01}
 * 2. Set @p wday_monday to @p{((timeptr->tm_wday + (TIME_DAYS_PER_WEEK - 1)) %
 *    TIME_DAYS_PER_WEEK) + 1}. @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_01}
 * 3. Set @p w to @p{(((timeptr->tm_yday + 1) - wday_monday) +
 *    TIME_ISO_WEEK_OFFSET) / TIME_DAYS_PER_WEEK}.
 *    @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_01}
 * 4. If @p w is less than @p 1: @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_02}
 *    1. Decrement @p y.
 *    2. Call @p iso_weeks_in_year() with the argument @p y, and store the
 *       result in @p w.
 * 5. Otherwise, if @p w is greater than the result of @p iso_weeks_in_year()
 *    for @p y: @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_03},
 *    @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_04}
 *    1. Increment @p y. @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_03}
 *    2. Set @p w to @p 1. @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_03}
 * 6. Set @p{*year} to @p y. @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_05}
 * 7. Set @p{*week} to @p w. @llrref{LLRQ_LIBC_STRFTIME_ISO_WEEK_05}
 *
 * @calls
 * - iso_weeks_in_year()
 */
static void iso_week(const struct tm *timeptr, int64_t *year, int32_t *week)
{
    int64_t y = (int64_t) timeptr->tm_year + TIME_TM_YEAR_BASE;
    int32_t wday_monday = ((timeptr->tm_wday + (TIME_DAYS_PER_WEEK - 1))
                           % TIME_DAYS_PER_WEEK) + 1;
    int32_t w = (((timeptr->tm_yday + 1) - wday_monday) + TIME_ISO_WEEK_OFFSET)
        / TIME_DAYS_PER_WEEK;

    if (w < 1) {
        y--;
        w = iso_weeks_in_year(y);
    } else if (w > iso_weeks_in_year(y)) {
        y++;
        w = 1;
    } else {
        /* The week belongs to the year of the date. */
    }
    *year = y;
    *week = w;
}

/**
 * @funcname time_composite_format
 *
 * @description
 * Gives the format that a conversion of strftime() stands for, if it stands for
 * one (the conversions of the C locale that are made of others).
 *
 * @params
 * @table
 * @row{spec, char, [in] The conversion character.}
 * @endtable
 *
 * @return The format, or NULL.
 *
 * @globals
 * @table
 * @row{__libc_time_locale_c, const locale_time_t, The names and formats of the
 *   C locale}
 * @endtable
 *
 * @locals
 * @table
 * @row{format, const char *, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}: For a conversion
 *   character that stands for a format, @p time_composite_format() shall return
 *   that format: @p{'c'}: the format of the date and time of the C locale
 *   (@p{"%%a %%b %%e %%T %%Y"}); @p{'D'}: @p{"%%m/%%d/%%y"}; @p{'F'}:
 *   @p{"%%Y-%%m-%%d"}; @p{'h'}: @p{"%%b"}; @p{'r'}: the 12-hour time
 *   (@p{"%%I:%%M:%%S %%p"}); @p{'R'}: @p{"%%H:%%M"}; @p{'T'}:
 *   @p{"%%H:%%M:%%S"}; @p{'x'}: the date (@p{"%%m/%%d/%%y"}); @p{'X'}: the time
 *   (@p{"%%T"}).
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_02}: For any other
 *   conversion character, @p time_composite_format() shall return NULL.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}:
 *   @p time_composite_format() shall return, for @p spec: @p{'c'}: the format
 *   of the date and time of the C locale (@p{"%%a %%b %%e %%T %%Y"}); @p{'D'}:
 *   @p{"%%m/%%d/%%y"}; @p{'F'}: @p{"%%Y-%%m-%%d"}; @p{'h'}: @p{"%%b"}; @p{'r'}:
 *   the 12-hour time (@p{"%%I:%%M:%%S %%p"}); @p{'R'}: @p{"%%H:%%M"}; @p{'T'}:
 *   @p{"%%H:%%M:%%S"}; @p{'x'}: the date (@p{"%%m/%%d/%%y"}); @p{'X'}: the time
 *   (@p{"%%T"}).
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_02}: For any other @p spec,
 *   @p time_composite_format() shall return NULL.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_02}
 *
 * @design
 * 1. Depending on @p spec:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_02}
 *    1. Case @p{'c'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 *       1. Set @p format to @p{__libc_time_locale_c.date_time_format}.
 *       2. Leave the switch.
 *    2. Case @p{'D'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 *       1. Set @p format to @p{"%%m/%%d/%%y"}.
 *       2. Leave the switch.
 *    3. Case @p{'F'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 *       1. Set @p format to @p{"%%Y-%%m-%%d"}.
 *       2. Leave the switch.
 *    4. Case @p{'h'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 *       1. Set @p format to @p{"%%b"}.
 *       2. Leave the switch.
 *    5. Case @p{'r'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 *       1. Set @p format to @p{__libc_time_locale_c.time_12_format}.
 *       2. Leave the switch.
 *    6. Case @p{'R'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 *       1. Set @p format to @p{"%%H:%%M"}.
 *       2. Leave the switch.
 *    7. Case @p{'T'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 *       1. Set @p format to @p{"%%H:%%M:%%S"}.
 *       2. Leave the switch.
 *    8. Case @p{'x'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 *       1. Set @p format to @p{__libc_time_locale_c.date_format}.
 *       2. Leave the switch.
 *    9. Case @p{'X'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01}
 *       1. Set @p format to @p{__libc_time_locale_c.time_format}.
 *       2. Leave the switch.
 *    10. Otherwise (default):
 *        @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_02}
 *        1. Set @p format to @p NULL.
 *        2. Leave the switch.
 * 2. Return @p format. @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_02}
 *
 * @calls
 * None.
 */
static const char *time_composite_format(char spec)
{
    const char *format;

    switch (spec) {
        case 'c':
            format = __libc_time_locale_c.date_time_format;
            break;
        case 'D':
            format = "%m/%d/%y";
            break;
        case 'F':
            format = "%Y-%m-%d";
            break;
        case 'h':
            format = "%b";
            break;
        case 'r':
            format = __libc_time_locale_c.time_12_format;
            break;
        case 'R':
            format = "%H:%M";
            break;
        case 'T':
            format = "%H:%M:%S";
            break;
        case 'x':
            format = __libc_time_locale_c.date_format;
            break;
        case 'X':
            format = __libc_time_locale_c.time_format;
            break;
        default:
            format = NULL;
            break;
    }
    return format;
}

/**
 * @funcname time_print_zone
 *
 * @description
 * Appends the offset from UTC of a broken-down time to the output of
 * strftime(), in the form +hhmm or -hhmm of ISO 8601 (%%z), or nothing if
 * @p tm_isdst is negative.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @endtable
 *
 * @return true if the offset is appended, false if there is no room for it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{east, int64_t, The offset, in seconds east of UTC}
 * @row{minutes, int64_t, Its absolute value, in minutes}
 * @row{sign, char, The sign of the offset}
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01}: If @p tm_isdst of @p timeptr
 *   is 0 or more and the output has room for 5 bytes and a null byte,
 *   @p time_print_zone() shall append @p{'+'} if @p tm_gmtoff is 0 or more and
 *   @p{'-'} if not, then the hours and the minutes of its absolute value in 2
 *   digits each, and return true.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_05}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02}: If @p tm_isdst is negative,
 *   @p time_print_zone() shall append nothing and return true.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_04,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_05}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03}: If @p tm_isdst is 0 or more
 *   and the output has no room, @p time_print_zone() shall return false.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_05,
 *     LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01}: If @p tm_gmtoff is negative,
 *   @p time_print_zone() shall take @p{'-'} as the sign and minus @p tm_gmtoff,
 *   divided by @p{TIME_SECS_PER_MIN}, as @p minutes.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02}: If @p tm_isdst is 0 or more,
 *   @p time_print_zone() shall append the sign with @p time_print_char(), once.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03}: If @p tm_isdst is 0 or more
 *   and the sign was appended, @p time_print_zone() shall append @p minutes
 *   divided by @p{TIME_MINS_PER_HOUR}, times @p{TIME_HHMM_HOURS}, plus
 *   @p minutes modulo @p{TIME_MINS_PER_HOUR}, with @p time_print_number(),
 *   once, in @p{TIME_ZONE_DIGITS} digits, and return its result.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_04}: If @p tm_isdst is negative,
 *   @p time_print_zone() shall return true without appending.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_05}: If @p tm_gmtoff is 0 or
 *   more, @p time_print_zone() shall take @p{'+'} as the sign and @p tm_gmtoff,
 *   divided by @p{TIME_SECS_PER_MIN}, as @p minutes.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02,
 *     HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_06}: If @p tm_isdst is 0 or more
 *   and the sign wasn't appended, @p time_print_zone() shall return false.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03}
 *
 * @design
 * 1. Set @p east to @p{timeptr->tm_gmtoff}.
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_05}
 * 2. Set @p ok to true. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_04}
 * 3. If @p east is less than @p 0:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01}
 *    1. Set @p sign to @p{'-'}.
 *    2. Set @p minutes to @p{(-east) / TIME_SECS_PER_MIN}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_05}
 *    1. Set @p sign to @p{'+'}.
 *    2. Set @p minutes to @p{east / TIME_SECS_PER_MIN}.
 * 5. If @p{timeptr->tm_isdst} is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_04},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_06}
 *    1. Call @p time_print_char() with the arguments @p tfs and @p sign, and
 *       store the result in @p ok.
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02}
 *    2. If @p ok is true: @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03},
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_06}
 *       1. Call @p time_print_number() with the arguments @p tfs, @p{((minutes
 *          / TIME_MINS_PER_HOUR) * TIME_HHMM_HOURS) + (minutes %
 *          TIME_MINS_PER_HOUR)}, @p{TIME_ZONE_DIGITS} and @p{'0'}, and store
 *          the result in @p ok.
 * 6. Return @p ok. @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_04},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_06}
 *
 * @calls
 * - time_print_char()
 * - time_print_number()
 */
static bool time_print_zone(time_format_state_t *tfs,
                            const struct tm *timeptr)
{
    int64_t east = timeptr->tm_gmtoff;
    int64_t minutes;
    char sign;
    bool ok = true;

    if (east < 0) {
        sign = '-';
        minutes = (-east) / TIME_SECS_PER_MIN;
    } else {
        sign = '+';
        minutes = east / TIME_SECS_PER_MIN;
    }
    if (timeptr->tm_isdst >= 0) {
        ok = time_print_char(tfs, sign);
        if (ok) {
            ok = time_print_number(tfs, ((minutes / TIME_MINS_PER_HOUR)
                                         * TIME_HHMM_HOURS)
                                   + (minutes % TIME_MINS_PER_HOUR),
                                   TIME_ZONE_DIGITS, '0');
        }
    }
    return ok;
}

/**
 * @funcname time_convert
 *
 * @description
 * Appends the result of a conversion specification of strftime() that stands
 * for no other format: its conversion character, its flag and its minimum field
 * width (for %%C, %%F, %%G and %%Y), in the C locale.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{spec, char, [in] The conversion character.}
 * @row{flag, char, [in] The flag: @p{'0'}, @p{'+'} or @p{'\0'} for none.}
 * @row{width, uint32_t, [in] The minimum field width, 0 for none.}
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @endtable
 *
 * @return true if the result is appended, false if there is no room for all of
 * it.
 *
 * @globals
 * @table
 * @row{__libc_time_locale_c, const locale_time_t, The names and formats of the
 *   C locale}
 * @endtable
 *
 * @locals
 * @table
 * @row{locale, const locale_time_t *, The C locale}
 * @row{year, int64_t, The year}
 * @row{iso_year, int64_t, The week-based year}
 * @row{iso_week_number, int32_t, The ISO 8601 week number}
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_CONVERT_01}: For each conversion character
 *   of a fixed form, @p time_convert() shall append, in the C locale, @p{'a'}:
 *   the abbreviated name of the day of @p tm_wday; @p{'A'}: the name of the day
 *   of @p tm_wday; @p{'b'}: the abbreviated name of the month of @p tm_mon;
 *   @p{'B'}: the name of the month of @p tm_mon; @p{'d'}: @p tm_mday in 2
 *   digits; @p{'e'}: @p tm_mday in 2 characters, a space before one digit;
 *   @p{'g'}: the last 2 digits of the week-based year (@p iso_week()); @p{'H'}:
 *   @p tm_hour in 2 digits; @p{'I'}: the hour of the 12-hour clock (1 to 12) in
 *   2 digits; @p{'j'}: @p tm_yday plus 1 in 3 digits; @p{'m'}: @p tm_mon plus 1
 *   in 2 digits; @p{'M'}: @p tm_min in 2 digits; @p{'n'}: a newline; @p{'p'}:
 *   @p{"AM"} before noon and @p{"PM"} after; @p{'s'}: the seconds since the
 *   Epoch (@p{__libc_time_seconds()}), a minus sign before them if negative;
 *   @p{'S'}: @p tm_sec in 2 digits; @p{'t'}: a tab; @p{'u'}: the day of the
 *   week from Monday (1 to 7); @p{'U'}: the week number of the year from its
 *   first Sunday (00 to 53); @p{'V'}: the ISO 8601 week number (@p iso_week())
 *   in 2 digits; @p{'w'}: the day of the week from Sunday (0 to 6); @p{'W'}:
 *   the week number of the year from its first Monday (00 to 53); @p{'y'}: the
 *   last 2 digits of the year; @p{'z'}: the offset from UTC
 *   (@p time_print_zone()); @p{'Z'}: @p tm_zone, or nothing if it is NULL;
 *   @p{'%%'}: @p{'%%'}, and return whether the output had room for it.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01,
 *     LLRQ_LIBC_STRFTIME_TIME_CONVERT_13, LLRQ_LIBC_STRFTIME_TIME_CONVERT_14}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_CONVERT_02}: For @p{'C'}, @p time_convert()
 *   shall append the year divided by 100 and truncated as @p time_print_year()
 *   does with @p flag, @p width (2 without a flag and a width) and the
 *   threshold 2.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_CONVERT_02,
 *     LLRQ_LIBC_STRFTIME_TIME_CONVERT_08}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_CONVERT_03}: For @p{'F'}, @p time_convert()
 *   shall append the year as @p time_print_year() does with @p flag, @p width
 *   minus 6 (0 for a width of 6 or less) and the threshold 4, then @p{'-'},
 *   @p tm_mon plus 1 in 2 digits, @p{'-'} and @p tm_mday in 2 digits.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_CONVERT_03,
 *     LLRQ_LIBC_STRFTIME_TIME_CONVERT_09, LLRQ_LIBC_STRFTIME_TIME_CONVERT_10}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_CONVERT_04}: For @p{'G'} and @p{'Y'},
 *   @p time_convert() shall append the week-based year and the year, as
 *   @p time_print_year() does with @p flag, @p width and the threshold 4.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_CONVERT_04}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_CONVERT_05}: For @p{'s'}, @p time_convert()
 *   shall append the seconds since the Epoch of @p timeptr as
 *   @p{__libc_time_seconds()} computes them.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_CONVERT_05}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_CONVERT_06}: For @p{'z'} and @p{'Z'},
 *   @p time_convert() shall append the offset from UTC as @p time_print_zone()
 *   does, and @p tm_zone, or nothing if it is NULL.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_CONVERT_06,
 *     LLRQ_LIBC_STRFTIME_TIME_CONVERT_11, LLRQ_LIBC_STRFTIME_TIME_CONVERT_12}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_CONVERT_07}: For any other conversion
 *   character, @p time_convert() shall append @p{"??"}.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_CONVERT_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}: @p time_convert() shall return
 *   the result of the function that appends, called once, for each @p spec:
 *   @p{'a'}: the abbreviated name of the day of @p tm_wday; @p{'A'}: the name
 *   of the day of @p tm_wday; @p{'b'}: the abbreviated name of the month of
 *   @p tm_mon; @p{'B'}: the name of the month of @p tm_mon; @p{'d'}: @p tm_mday
 *   in 2 digits; @p{'e'}: @p tm_mday in 2 characters, a space before one digit;
 *   @p{'g'}: the last 2 digits of the week-based year (@p iso_week()); @p{'H'}:
 *   @p tm_hour in 2 digits; @p{'I'}: the hour of the 12-hour clock (1 to 12) in
 *   2 digits; @p{'j'}: @p tm_yday plus 1 in 3 digits; @p{'m'}: @p tm_mon plus 1
 *   in 2 digits; @p{'M'}: @p tm_min in 2 digits; @p{'n'}: a newline; @p{'p'}:
 *   @p{"AM"} before noon and @p{"PM"} after; @p{'s'}: the seconds since the
 *   Epoch (@p{__libc_time_seconds()}), a minus sign before them if negative;
 *   @p{'S'}: @p tm_sec in 2 digits; @p{'t'}: a tab; @p{'u'}: the day of the
 *   week from Monday (1 to 7); @p{'U'}: the week number of the year from its
 *   first Sunday (00 to 53); @p{'V'}: the ISO 8601 week number (@p iso_week())
 *   in 2 digits; @p{'w'}: the day of the week from Sunday (0 to 6); @p{'W'}:
 *   the week number of the year from its first Monday (00 to 53); @p{'y'}: the
 *   last 2 digits of the year; @p{'z'}: the offset from UTC
 *   (@p time_print_zone()); @p{'Z'}: @p tm_zone, or nothing if it is NULL;
 *   @p{'%%'}: @p{'%%'}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_02}: If @p spec is @p{'C'}, @p flag
 *   is @p{'\0'} and @p width is 0, @p time_convert() shall return the result of
 *   @p time_print_year(), called once with @p tfs, the year divided by
 *   @p{TIME_YEARS_PER_CENTURY}, @p flag, @p{TIME_CENTURY_DIGITS} and
 *   @p{TIME_CENTURY_DIGITS}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_03}: If @p spec is @p{'F'} and
 *   @p width is greater than @p{TIME_MONTH_DAY_SIZE}, @p time_convert() shall
 *   first call @p time_print_year() once with @p tfs, the year, @p flag,
 *   @p width minus @p{TIME_MONTH_DAY_SIZE} and @p{TIME_YEAR_DIGITS}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_03}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_04}: If @p spec is @p{'G'} or
 *   @p{'Y'}, @p time_convert() shall return the result of @p time_print_year(),
 *   called once with @p tfs, the week-based year of @p iso_week() or the year,
 *   @p flag, @p width and @p{TIME_YEAR_DIGITS}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_04}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_05}: If @p spec is @p{'s'},
 *   @p time_convert() shall return the result of @p time_print_number(), called
 *   once with @p tfs, the result of @p{__libc_time_seconds()} for @p timeptr,
 *   @p{TIME_NO_WIDTH} and @p{'0'}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_05}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_06}: If @p spec is @p{'z'},
 *   @p time_convert() shall return the result of @p time_print_zone(), called
 *   once with @p tfs and @p timeptr.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_06}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_07}: For any other @p spec,
 *   @p time_convert() shall return the result of @p time_print_string(), called
 *   once with @p tfs and @p{"??"}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_07}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_08}: If @p spec is @p{'C'}, and
 *   @p flag is not @p{'\0'} or @p width is not 0, @p time_convert() shall
 *   return the result of @p time_print_year(), called once with @p tfs, the
 *   year divided by @p{TIME_YEARS_PER_CENTURY}, @p flag, @p width and
 *   @p{TIME_CENTURY_DIGITS}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_09}: If @p spec is @p{'F'} and
 *   @p width is not greater than @p{TIME_MONTH_DAY_SIZE}, @p time_convert()
 *   shall first call @p time_print_year() once with @p tfs, the year, @p flag,
 *   0 and @p{TIME_YEAR_DIGITS}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_03}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_10}: If @p spec is @p{'F'},
 *   @p time_convert() shall then, while each call returns true, call
 *   @p time_print_char() with @p{'-'}, @p time_print_number() with @p tm_mon
 *   plus 1, @p{TIME_FIELD_DIGITS} and @p{'0'}, @p time_print_char() with
 *   @p{'-'} and @p time_print_number() with @p tm_mday, @p{TIME_FIELD_DIGITS}
 *   and @p{'0'}, and return the result of the last call made.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_03}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_11}: If @p spec is @p{'Z'} and
 *   @p tm_zone is not NULL, @p time_convert() shall return the result of
 *   @p time_print_string(), called once with @p tfs and @p tm_zone.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_06}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_12}: If @p spec is @p{'Z'} and
 *   @p tm_zone is NULL, @p time_convert() shall return the result of
 *   @p time_print_string(), called once with @p tfs and @p{""}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_06}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_13}: If @p spec is @p{'I'} and
 *   @p tm_hour is a multiple of @p{TIME_HOURS_PER_HALF_DAY}, @p time_convert()
 *   shall take @p{TIME_HOURS_PER_HALF_DAY} as the hour of the 12-hour clock.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_CONVERT_14}: If @p spec is @p{'I'} and
 *   @p tm_hour is no multiple of @p{TIME_HOURS_PER_HALF_DAY}, @p time_convert()
 *   shall take @p tm_hour modulo @p{TIME_HOURS_PER_HALF_DAY} as the hour of the
 *   12-hour clock.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *
 * @design
 * 1. Set @p locale to @p{&__libc_time_locale_c}.
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 * 2. Set @p year to @p{(int64_t) timeptr->tm_year + TIME_TM_YEAR_BASE}.
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_02},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_03},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_04},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_08},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_09},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_10}
 * 3. Depending on @p spec: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_02},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_03},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_04},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_05},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_06},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_07},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_08},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_09},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_10},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_11},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_12}
 *    1. Case @p{'a'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *       1. Call @p time_print_name() with the arguments @p tfs,
 *          @p{locale->weekday_abbrev}, @p{TIME_DAYS_PER_WEEK} and
 *          @p{timeptr->tm_wday}, and store the result in @p ok.
 *       2. Leave the switch.
 *    2. Case @p{'A'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *       1. Call @p time_print_name() with the arguments @p tfs,
 *          @p{locale->weekday}, @p{TIME_DAYS_PER_WEEK} and
 *          @p{timeptr->tm_wday}, and store the result in @p ok.
 *       2. Leave the switch.
 *    3. Case @p{'b'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *       1. Call @p time_print_name() with the arguments @p tfs,
 *          @p{locale->month_abbrev}, @p{TIME_MONTHS_PER_YEAR} and
 *          @p{timeptr->tm_mon}, and store the result in @p ok.
 *       2. Leave the switch.
 *    4. Case @p{'B'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *       1. Call @p time_print_name() with the arguments @p tfs,
 *          @p{locale->month}, @p{TIME_MONTHS_PER_YEAR} and @p{timeptr->tm_mon},
 *          and store the result in @p ok.
 *       2. Leave the switch.
 *    5. Case @p{'C'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_02},
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_08}
 *       1. If @p flag is equal to @p{'\0'} and @p width is equal to @p{0U}:
 *          @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_02}
 *          1. Call @p time_print_year() with the arguments @p tfs, @p{year /
 *             TIME_YEARS_PER_CENTURY}, @p flag, @p{TIME_CENTURY_DIGITS} and
 *             @p{TIME_CENTURY_DIGITS}, and store the result in @p ok.
 *       2. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_08}
 *          1. Call @p time_print_year() with the arguments @p tfs, @p{year /
 *             TIME_YEARS_PER_CENTURY}, @p flag, @p width and
 *             @p{TIME_CENTURY_DIGITS}, and store the result in @p ok.
 *       3. Leave the switch.
 *    6. Case @p{'d'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *       1. Call @p time_print_number() with the arguments @p tfs,
 *          @p{timeptr->tm_mday}, @p{TIME_FIELD_DIGITS} and @p{'0'}, and store
 *          the result in @p ok.
 *       2. Leave the switch.
 *    7. Case @p{'e'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *       1. Call @p time_print_number() with the arguments @p tfs,
 *          @p{timeptr->tm_mday}, @p{TIME_FIELD_DIGITS} and @p{' '}, and store
 *          the result in @p ok.
 *       2. Leave the switch.
 *    8. Case @p{'F'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_03},
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_09},
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_10}
 *       1. If @p width is greater than @p{TIME_MONTH_DAY_SIZE}:
 *          @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_03}
 *          1. Call @p time_print_year() with the arguments @p tfs, @p year,
 *             @p flag, @p{width - TIME_MONTH_DAY_SIZE} and
 *             @p{TIME_YEAR_DIGITS}, and store the result in @p ok.
 *       2. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_09}
 *          1. Call @p time_print_year() with the arguments @p tfs, @p year,
 *             @p flag, @p{0U} and @p{TIME_YEAR_DIGITS}, and store the result in
 *             @p ok.
 *       3. If @p ok is true: call @p time_print_char() with the arguments
 *          @p tfs and @p{'-'}, and store the result in @p ok.
 *       4. If @p ok is true: call @p time_print_number() with the arguments
 *          @p tfs, @p{(int64_t) timeptr->tm_mon + 1}, @p{TIME_FIELD_DIGITS} and
 *          @p{'0'}, and store the result in @p ok.
 *       5. If @p ok is true: call @p time_print_char() with the arguments
 *          @p tfs and @p{'-'}, and store the result in @p ok.
 *       6. If @p ok is true: call @p time_print_number() with the arguments
 *          @p tfs, @p{timeptr->tm_mday}, @p{TIME_FIELD_DIGITS} and @p{'0'}, and
 *          store the result in @p ok.
 *       7. Leave the switch.
 *    9. Case @p{'g'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *       1. Call @p iso_week() with the arguments @p timeptr, @p{&iso_year} and
 *          @p{&iso_week_number}.
 *       2. Call @p time_print_number() with the arguments @p tfs, @p{((iso_year
 *          % TIME_YEARS_PER_CENTURY) + TIME_YEARS_PER_CENTURY) %
 *          TIME_YEARS_PER_CENTURY}, @p{TIME_FIELD_DIGITS} and @p{'0'}, and
 *          store the result in @p ok.
 *       3. Leave the switch.
 *    10. Case @p{'G'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_04}
 *        1. Call @p iso_week() with the arguments @p timeptr, @p{&iso_year} and
 *           @p{&iso_week_number}.
 *        2. Call @p time_print_year() with the arguments @p tfs, @p iso_year,
 *           @p flag, @p width and @p{TIME_YEAR_DIGITS}, and store the result in
 *           @p ok.
 *        3. Leave the switch.
 *    11. Case @p{'H'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_hour}, @p{TIME_FIELD_DIGITS} and @p{'0'}, and store
 *           the result in @p ok.
 *        2. Leave the switch.
 *    12. Case @p{'I'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01},
 *        @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_13},
 *        @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_14}
 *        1. If @p{timeptr->tm_hour % TIME_HOURS_PER_HALF_DAY} is equal to @p 0:
 *           @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01},
 *           @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_13}
 *           1. Call @p time_print_number() with the arguments @p tfs,
 *              @p{TIME_HOURS_PER_HALF_DAY}, @p{TIME_FIELD_DIGITS} and @p{'0'},
 *              and store the result in @p ok.
 *        2. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01},
 *           @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_14}
 *           1. Call @p time_print_number() with the arguments @p tfs,
 *              @p{timeptr->tm_hour % TIME_HOURS_PER_HALF_DAY},
 *              @p{TIME_FIELD_DIGITS} and @p{'0'}, and store the result in
 *              @p ok.
 *        3. Leave the switch.
 *    13. Case @p{'j'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{(int64_t) timeptr->tm_yday + 1}, @p{TIME_YDAY_DIGITS} and
 *           @p{'0'}, and store the result in @p ok.
 *        2. Leave the switch.
 *    14. Case @p{'m'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{(int64_t) timeptr->tm_mon + 1}, @p{TIME_FIELD_DIGITS} and
 *           @p{'0'}, and store the result in @p ok.
 *        2. Leave the switch.
 *    15. Case @p{'M'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_min}, @p{TIME_FIELD_DIGITS} and @p{'0'}, and store
 *           the result in @p ok.
 *        2. Leave the switch.
 *    16. Case @p{'n'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_char() with the arguments @p tfs and @p{'\n'},
 *           and store the result in @p ok.
 *        2. Leave the switch.
 *    17. Case @p{'p'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_name() with the arguments @p tfs,
 *           @p{locale->am_pm}, @p{TIME_HALF_DAYS} and
 *           @p{timeptr->tm_hour / TIME_HOURS_PER_HALF_DAY}, and store the
 *           result in @p ok.
 *        2. Leave the switch.
 *    18. Case @p{'s'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_05}
 *        1. Call @p time_print_number() with the arguments @p tfs, the result
 *           of @p{__libc_time_seconds()} for @p timeptr, @p{TIME_NO_WIDTH} and
 *           @p{'0'}, and store the result in @p ok.
 *        2. Leave the switch.
 *    19. Case @p{'S'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_sec}, @p{TIME_FIELD_DIGITS} and @p{'0'}, and store
 *           the result in @p ok.
 *        2. Leave the switch.
 *    20. Case @p{'t'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_char() with the arguments @p tfs and @p{'\t'},
 *           and store the result in @p ok.
 *        2. Leave the switch.
 *    21. Case @p{'u'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{((timeptr->tm_wday + (TIME_DAYS_PER_WEEK - 1)) %
 *           TIME_DAYS_PER_WEEK) + 1}, @p{TIME_NO_WIDTH} and @p{'0'}, and store
 *           the result in @p ok.
 *        2. Leave the switch.
 *    22. Case @p{'U'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{((timeptr->tm_yday + TIME_DAYS_PER_WEEK) - timeptr->tm_wday) /
 *           TIME_DAYS_PER_WEEK}, @p{TIME_FIELD_DIGITS} and @p{'0'}, and store
 *           the result in @p ok.
 *        2. Leave the switch.
 *    23. Case @p{'V'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p iso_week() with the arguments @p timeptr, @p{&iso_year} and
 *           @p{&iso_week_number}.
 *        2. Call @p time_print_number() with the arguments @p tfs,
 *           @p iso_week_number, @p{TIME_FIELD_DIGITS} and @p{'0'}, and store
 *           the result in @p ok.
 *        3. Leave the switch.
 *    24. Case @p{'w'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_wday}, @p{TIME_NO_WIDTH} and @p{'0'}, and store the
 *           result in @p ok.
 *        2. Leave the switch.
 *    25. Case @p{'W'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{((timeptr->tm_yday + TIME_DAYS_PER_WEEK) - ((timeptr->tm_wday +
 *           (TIME_DAYS_PER_WEEK - 1)) % TIME_DAYS_PER_WEEK)) /
 *           TIME_DAYS_PER_WEEK}, @p{TIME_FIELD_DIGITS} and @p{'0'}, and store
 *           the result in @p ok.
 *        2. Leave the switch.
 *    26. Case @p{'y'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_number() with the arguments @p tfs, @p{((year %
 *           TIME_YEARS_PER_CENTURY) + TIME_YEARS_PER_CENTURY) %
 *           TIME_YEARS_PER_CENTURY}, @p{TIME_FIELD_DIGITS} and @p{'0'}, and
 *           store the result in @p ok.
 *        2. Leave the switch.
 *    27. Case @p{'Y'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_04}
 *        1. Call @p time_print_year() with the arguments @p tfs, @p year,
 *           @p flag, @p width and @p{TIME_YEAR_DIGITS}, and store the result in
 *           @p ok.
 *        2. Leave the switch.
 *    28. Case @p{'z'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_06}
 *        1. Call @p time_print_zone() with the arguments @p tfs and @p timeptr,
 *           and store the result in @p ok.
 *        2. Leave the switch.
 *    29. Case @p{'Z'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_11},
 *        @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_12}
 *        1. If @p{timeptr->tm_zone} is not NULL:
 *           @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_11}
 *           1. Call @p time_print_string() with the arguments @p tfs and
 *              @p{timeptr->tm_zone}, and store the result in @p ok.
 *        2. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_12}
 *           1. Call @p time_print_string() with the arguments @p tfs and
 *              @p{""}, and store the result in @p ok.
 *        3. Leave the switch.
 *    30. Case @p{'%%'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01}
 *        1. Call @p time_print_char() with the arguments @p tfs and @p{'%%'},
 *           and store the result in @p ok.
 *        2. Leave the switch.
 *    31. Otherwise (default): @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_07}
 *        1. Call @p time_print_string() with the arguments @p tfs and @p{"??"},
 *           and store the result in @p ok.
 *        2. Leave the switch.
 * 4. Return @p ok. @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_01},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_02},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_03},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_04},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_05},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_06},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_07},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_08},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_09},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_10},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_11},
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_CONVERT_12}
 *
 * @calls
 * - time_print_name()
 * - time_print_year()
 * - time_print_number()
 * - time_print_char()
 * - iso_week()
 * - `__libc_time_seconds()`
 * - time_print_zone()
 * - time_print_string()
 */
static bool time_convert(time_format_state_t *tfs, char spec, char flag,
                         uint32_t width, const struct tm *timeptr)
{
    const locale_time_t *locale = &__libc_time_locale_c;
    int64_t year = (int64_t) timeptr->tm_year + TIME_TM_YEAR_BASE;
    int64_t iso_year;
    int32_t iso_week_number;
    bool ok;

    switch (spec) {
        case 'a':
            ok = time_print_name(tfs, locale->weekday_abbrev,
                                 TIME_DAYS_PER_WEEK, timeptr->tm_wday);
            break;
        case 'A':
            ok = time_print_name(tfs, locale->weekday, TIME_DAYS_PER_WEEK,
                                 timeptr->tm_wday);
            break;
        case 'b':
            ok = time_print_name(tfs, locale->month_abbrev,
                                 TIME_MONTHS_PER_YEAR, timeptr->tm_mon);
            break;
        case 'B':
            ok = time_print_name(tfs, locale->month, TIME_MONTHS_PER_YEAR,
                                 timeptr->tm_mon);
            break;
        case 'C':
            if ((flag == '\0') && (width == 0U)) {
                ok = time_print_year(tfs, year / TIME_YEARS_PER_CENTURY, flag,
                                     TIME_CENTURY_DIGITS, TIME_CENTURY_DIGITS);
            } else {
                ok = time_print_year(tfs, year / TIME_YEARS_PER_CENTURY, flag,
                                     width, TIME_CENTURY_DIGITS);
            }
            break;
        case 'd':
            ok = time_print_number(tfs, timeptr->tm_mday, TIME_FIELD_DIGITS,
                                   '0');
            break;
        case 'e':
            ok = time_print_number(tfs, timeptr->tm_mday, TIME_FIELD_DIGITS,
                                   ' ');
            break;
        case 'F':
            if (width > TIME_MONTH_DAY_SIZE) {
                ok = time_print_year(tfs, year, flag,
                                     width - TIME_MONTH_DAY_SIZE,
                                     TIME_YEAR_DIGITS);
            } else {
                ok = time_print_year(tfs, year, flag, 0U, TIME_YEAR_DIGITS);
            }
            if (ok) {
                ok = time_print_char(tfs, '-');
            }
            if (ok) {
                ok = time_print_number(tfs, (int64_t) timeptr->tm_mon + 1,
                                       TIME_FIELD_DIGITS, '0');
            }
            if (ok) {
                ok = time_print_char(tfs, '-');
            }
            if (ok) {
                ok = time_print_number(tfs, timeptr->tm_mday,
                                       TIME_FIELD_DIGITS, '0');
            }
            break;
        case 'g':
            iso_week(timeptr, &iso_year, &iso_week_number);
            ok = time_print_number(tfs, ((iso_year % TIME_YEARS_PER_CENTURY)
                                         + TIME_YEARS_PER_CENTURY)
                                   % TIME_YEARS_PER_CENTURY, TIME_FIELD_DIGITS,
                                   '0');
            break;
        case 'G':
            iso_week(timeptr, &iso_year, &iso_week_number);
            ok = time_print_year(tfs, iso_year, flag, width,
                                 TIME_YEAR_DIGITS);
            break;
        case 'H':
            ok = time_print_number(tfs, timeptr->tm_hour, TIME_FIELD_DIGITS,
                                   '0');
            break;
        case 'I':
            if ((timeptr->tm_hour % TIME_HOURS_PER_HALF_DAY) == 0) {
                ok = time_print_number(tfs, TIME_HOURS_PER_HALF_DAY,
                                       TIME_FIELD_DIGITS, '0');
            } else {
                ok = time_print_number(tfs, timeptr->tm_hour
                                       % TIME_HOURS_PER_HALF_DAY,
                                       TIME_FIELD_DIGITS, '0');
            }
            break;
        case 'j':
            ok = time_print_number(tfs, (int64_t) timeptr->tm_yday + 1,
                                   TIME_YDAY_DIGITS, '0');
            break;
        case 'm':
            ok = time_print_number(tfs, (int64_t) timeptr->tm_mon + 1,
                                   TIME_FIELD_DIGITS, '0');
            break;
        case 'M':
            ok = time_print_number(tfs, timeptr->tm_min, TIME_FIELD_DIGITS,
                                   '0');
            break;
        case 'n':
            ok = time_print_char(tfs, '\n');
            break;
        case 'p':
            ok = time_print_name(tfs, locale->am_pm, TIME_HALF_DAYS,
                                 timeptr->tm_hour / TIME_HOURS_PER_HALF_DAY);
            break;
        case 's':
            ok = time_print_number(tfs, __libc_time_seconds(timeptr),
                                   TIME_NO_WIDTH, '0');
            break;
        case 'S':
            ok = time_print_number(tfs, timeptr->tm_sec, TIME_FIELD_DIGITS,
                                   '0');
            break;
        case 't':
            ok = time_print_char(tfs, '\t');
            break;
        case 'u':
            ok = time_print_number(tfs, ((timeptr->tm_wday
                                          + (TIME_DAYS_PER_WEEK - 1))
                                         % TIME_DAYS_PER_WEEK) + 1,
                                   TIME_NO_WIDTH, '0');
            break;
        case 'U':
            ok = time_print_number(tfs,
                ((timeptr->tm_yday + TIME_DAYS_PER_WEEK) - timeptr->tm_wday)
                / TIME_DAYS_PER_WEEK, TIME_FIELD_DIGITS, '0');
            break;
        case 'V':
            iso_week(timeptr, &iso_year, &iso_week_number);
            ok = time_print_number(tfs, iso_week_number, TIME_FIELD_DIGITS,
                                   '0');
            break;
        case 'w':
            ok = time_print_number(tfs, timeptr->tm_wday, TIME_NO_WIDTH,
                                   '0');
            break;
        case 'W':
            ok = time_print_number(tfs,
                ((timeptr->tm_yday + TIME_DAYS_PER_WEEK)
                 - ((timeptr->tm_wday + (TIME_DAYS_PER_WEEK - 1))
                    % TIME_DAYS_PER_WEEK)) / TIME_DAYS_PER_WEEK,
                TIME_FIELD_DIGITS, '0');
            break;
        case 'y':
            ok = time_print_number(tfs, ((year % TIME_YEARS_PER_CENTURY)
                                         + TIME_YEARS_PER_CENTURY)
                                   % TIME_YEARS_PER_CENTURY, TIME_FIELD_DIGITS,
                                   '0');
            break;
        case 'Y':
            ok = time_print_year(tfs, year, flag, width, TIME_YEAR_DIGITS);
            break;
        case 'z':
            ok = time_print_zone(tfs, timeptr);
            break;
        case 'Z':
            if (timeptr->tm_zone != NULL) {
                ok = time_print_string(tfs, timeptr->tm_zone);
            } else {
                ok = time_print_string(tfs, "");
            }
            break;
        case '%':
            ok = time_print_char(tfs, '%');
            break;
        default:
            /* The behaviour is undefined. */
            ok = time_print_string(tfs, "??");
            break;
    }
    return ok;
}

/**
 * @funcname time_format
 *
 * @description
 * Appends the output of a format of strftime(): its ordinary bytes, and each
 * conversion specification (@p{%} with an optional flag @p{0} or @p{+}, an
 * optional minimum field width and an optional @p E or @p O, which are ignored)
 * replaced by its result; the formats that a conversion stands for are
 * processed in a stack of @p{TIME_FORMAT_DEPTH} formats.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @endtable
 *
 * @return true if the whole output is appended, false if there is no room for
 * it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{formats, const char *[TIME_FORMAT_DEPTH], The formats being processed,
 *   the innermost last}
 * @row{sub_format, const char *, The format of a conversion}
 * @row{depth, uint32_t, The index of the innermost format}
 * @row{width, uint32_t, The minimum field width}
 * @row{flag, char, The flag}
 * @row{spec, char, The conversion character}
 * @row{ok, bool, The result}
 * @row{done, bool, Whether the format has ended}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01}: @p time_format() shall append
 *   the ordinary bytes of @p format and the result of each of its conversion
 *   specifications, in their order, the conversions that stand for a format
 *   (@p{%%c}, @p{%%D}, @p{%%F} without a flag and a width, @p{%%h}, @p{%%r},
 *   @p{%%R}, @p{%%T}, @p{%%x}, @p{%%X}) by the result of that format, and
 *   return true.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     LLRQ_LIBC_STRFTIME_TIME_FORMAT_02, LLRQ_LIBC_STRFTIME_TIME_FORMAT_03,
 *     LLRQ_LIBC_STRFTIME_TIME_FORMAT_04, LLRQ_LIBC_STRFTIME_TIME_FORMAT_05,
 *     LLRQ_LIBC_STRFTIME_TIME_FORMAT_06, LLRQ_LIBC_STRFTIME_TIME_FORMAT_07,
 *     LLRQ_LIBC_STRFTIME_TIME_FORMAT_08, LLRQ_LIBC_STRFTIME_TIME_FORMAT_09}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_FORMAT_02}: If the output has no room for
 *   all of it, @p time_format() shall stop at the first byte that doesn't fit
 *   and return false.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     LLRQ_LIBC_STRFTIME_TIME_FORMAT_02, LLRQ_LIBC_STRFTIME_TIME_FORMAT_03,
 *     LLRQ_LIBC_STRFTIME_TIME_FORMAT_04, LLRQ_LIBC_STRFTIME_TIME_FORMAT_05,
 *     LLRQ_LIBC_STRFTIME_TIME_FORMAT_06, LLRQ_LIBC_STRFTIME_TIME_FORMAT_07,
 *     LLRQ_LIBC_STRFTIME_TIME_FORMAT_08, LLRQ_LIBC_STRFTIME_TIME_FORMAT_09}
 * - @hlrid{HLRQ_LIBC_STRFTIME_TIME_FORMAT_03}: If @p format ends after a @p{%}
 *   and its flag, width or modifiers, @p time_format() shall stop there and
 *   return true.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     LLRQ_LIBC_STRFTIME_TIME_FORMAT_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_FORMAT_01}: @p time_format() shall process
 *   the bytes of the innermost format of @p formats, the first being @p format,
 *   while the appends succeed and the processing isn't done.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     HLRQ_LIBC_STRFTIME_TIME_FORMAT_02, HLRQ_LIBC_STRFTIME_TIME_FORMAT_03}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_FORMAT_02}: If the innermost format is at
 *   its end, @p time_format() shall be done if it is @p format, and go on with
 *   the format around it if not.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     HLRQ_LIBC_STRFTIME_TIME_FORMAT_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_FORMAT_03}: If the byte reached is not
 *   @p{'%%'}, @p time_format() shall append it with @p time_print_char(), once,
 *   and move past it.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     HLRQ_LIBC_STRFTIME_TIME_FORMAT_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_FORMAT_04}: After a @p{'%%'},
 *   @p time_format() shall take a @p{'0'} or @p{'+'} that follows as the flag,
 *   the decimal digits that follow as the minimum field width
 *   (@p{TIME_MAX_WIDTH} if it is greater), and move past any @p{'E'} and
 *   @p{'O'} that follow.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     HLRQ_LIBC_STRFTIME_TIME_FORMAT_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_FORMAT_05}: If the byte reached then is
 *   @p{'\0'}, @p time_format() shall be done.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     HLRQ_LIBC_STRFTIME_TIME_FORMAT_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_FORMAT_06}: If the byte reached then is not
 *   @p{'\0'}, @p time_format() shall take it as the conversion character, move
 *   past it and call @p time_composite_format() once with it.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     HLRQ_LIBC_STRFTIME_TIME_FORMAT_02, HLRQ_LIBC_STRFTIME_TIME_FORMAT_03}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_FORMAT_07}: If @p time_composite_format()
 *   gives a format, the conversion is not @p{'F'} with a flag or a width, and
 *   fewer than @p{TIME_FORMAT_DEPTH} formats are being processed,
 *   @p time_format() shall process that format next, inside the current one.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     HLRQ_LIBC_STRFTIME_TIME_FORMAT_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_FORMAT_08}: If @p time_composite_format()
 *   gives NULL, or the conversion is @p{'F'} with a flag or a width, or
 *   @p{TIME_FORMAT_DEPTH} formats are being processed, @p time_format() shall
 *   call @p time_convert() once with @p tfs, the conversion character, the
 *   flag, the width and @p timeptr.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     HLRQ_LIBC_STRFTIME_TIME_FORMAT_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_TIME_FORMAT_09}: @p time_format() shall return
 *   true if the processing is done and every append succeeded, and false if an
 *   append failed.
 *   @traced_from{HLRQ_LIBC_STRFTIME_TIME_FORMAT_01,
 *     HLRQ_LIBC_STRFTIME_TIME_FORMAT_02}
 *
 * @design
 * 1. Set @p depth to @p{0U}. @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_01}
 * 2. Set @p ok to true. @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_09}
 * 3. Set @p done to false. @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_01}
 * 4. Set @p{formats[0]} to @p format.
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_01}
 * 5. While @p ok is true and @p done is false:
 *    @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_01}
 *    1. If @p{*formats[depth]} is equal to @p{'\0'}:
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_02}
 *       1. If @p depth is equal to @p{0U}:
 *          1. Set @p done to true.
 *       2. Otherwise:
 *          1. Decrement @p depth.
 *    2. Otherwise, if @p{*formats[depth]} is not equal to @p{'%%'}:
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_03}
 *       1. Call @p time_print_char() with the arguments @p tfs and
 *          @p{*formats[depth]}, and store the result in @p ok.
 *       2. Increment @p{formats[depth]}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_04},
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_05},
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_06},
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_07},
 *       @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_08}
 *       1. Increment @p{formats[depth]}.
 *          @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_04}
 *       2. Set @p flag to @p{'\0'}. @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_04}
 *       3. Set @p width to @p{0U}. @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_04}
 *       4. If @p{*formats[depth]} is equal to @p{'0'} or @p{*formats[depth]} is
 *          equal to @p{'+'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_04}
 *          1. Set @p flag to @p{*formats[depth]}.
 *          2. Increment @p{formats[depth]}.
 *       5. While @p{*formats[depth]} is greater than or equal to @p{'0'} and
 *          @p{*formats[depth]} is less than or equal to @p{'9'}:
 *          @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_04}
 *          1. Set @p width to @p{(width * TIME_DECIMAL_BASE) +
 *             ((uint32_t) *formats[depth] - (uint32_t) '0')}.
 *          2. If @p width is greater than @p{TIME_MAX_WIDTH}:
 *             1. Set @p width to @p{TIME_MAX_WIDTH}.
 *          3. Increment @p{formats[depth]}.
 *       6. While @p{*formats[depth]} is equal to @p{'E'} or @p{*formats[depth]}
 *          is equal to @p{'O'}: @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_04}
 *          1. Increment @p{formats[depth]}.
 *       7. Set @p spec to @p{*formats[depth]}.
 *          @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_05},
 *          @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_06}
 *       8. If @p spec is equal to @p{'\0'}:
 *          @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_05}
 *          1. Set @p done to true.
 *       9. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_06},
 *          @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_07},
 *          @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_08}
 *          1. Increment @p{formats[depth]}.
 *             @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_06}
 *          2. Call @p time_composite_format() with the argument @p spec, and
 *             store the result in @p sub_format.
 *             @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_06}
 *          3. If @p sub_format is not equal to @p NULL and (@p spec is not
 *             equal to @p{'F'} or (@p flag is equal to @p{'\0'} and @p width is
 *             equal to @p{0U})) and @p depth is less than
 *             @p{TIME_FORMAT_DEPTH - 1U}:
 *             @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_07}
 *             1. Increment @p depth.
 *             2. Set @p{formats[depth]} to @p sub_format.
 *          4. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_08}
 *             1. Call @p time_convert() with the arguments @p tfs, @p spec,
 *                @p flag, @p width and @p timeptr, and store the result in
 *                @p ok.
 * 6. Return @p ok. @llrref{LLRQ_LIBC_STRFTIME_TIME_FORMAT_09}
 *
 * @calls
 * - time_print_char()
 * - time_composite_format()
 * - time_convert()
 */
static bool time_format(time_format_state_t *tfs, const char *format,
                        const struct tm *timeptr)
{
    const char *formats[TIME_FORMAT_DEPTH];
    const char *sub_format;
    uint32_t depth = 0U;
    uint32_t width;
    char flag;
    char spec;
    bool ok = true;
    bool done = false;

    formats[0] = format;
    while (ok && !done) {
        if (*formats[depth] == '\0') {
            if (depth == 0U) {
                done = true;
            } else {
                depth--;
            }
        } else if (*formats[depth] != '%') {
            ok = time_print_char(tfs, *formats[depth]);
            formats[depth]++;
        } else {
            formats[depth]++;
            flag = '\0';
            width = 0U;
            if ((*formats[depth] == '0') || (*formats[depth] == '+')) {
                flag = *formats[depth];
                formats[depth]++;
            }
            while ((*formats[depth] >= '0') && (*formats[depth] <= '9')) {
                width = (width * TIME_DECIMAL_BASE)
                    + ((uint32_t) *formats[depth] - (uint32_t) '0');
                if (width > TIME_MAX_WIDTH) {
                    width = TIME_MAX_WIDTH;
                }
                formats[depth]++;
            }
            while ((*formats[depth] == 'E') || (*formats[depth] == 'O')) {
                formats[depth]++;
            }
            spec = *formats[depth];
            if (spec == '\0') {
                done = true;
            } else {
                formats[depth]++;
                sub_format = time_composite_format(spec);
                if ((sub_format != NULL)
                    && ((spec != 'F') || ((flag == '\0') && (width == 0U)))
                    && (depth < (TIME_FORMAT_DEPTH - 1U))) {
                    depth++;
                    formats[depth] = sub_format;
                } else {
                    ok = time_convert(tfs, spec, flag, width, timeptr);
                }
            }
        }
    }
    return ok;
}

/**
 * @funcname strftime
 *
 * @description
 * Stores a date and time, written under the control of a format, in an array of
 * a given size (C standard, with the flags and widths of POSIX for %%C, %%F,
 * %%G and %%Y, and %%s); the time zone is UTC (it calls tzset() first).
 *
 * @params
 * @table
 * @row{s, char *, [out] The array.}
 * @row{maxsize, size_t, [in] The size of the array.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @endtable
 *
 * @return The number of bytes stored without the null byte, or 0 with @p errno
 * set if they don't fit.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{tfs, time_format_state_t, The output}
 * @row{result, size_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRFTIME_STRFTIME_01}: If the output of @p format for
 *   @p timeptr, with a null byte, fits in @p maxsize bytes, @p strftime() shall
 *   set @p tzname as @p tzset() does, store that output and a null byte at
 *   @p s, leave @p errno as it is, and return the number of bytes of the
 *   output.
 *   @traced_from{SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_STRFTIME_STRFTIME_01, LLRQ_LIBC_STRFTIME_STRFTIME_02,
 *     LLRQ_LIBC_STRFTIME_STRFTIME_03}
 * - @hlrid{HLRQ_LIBC_STRFTIME_STRFTIME_02}: If the output with a null byte is
 *   longer than @p maxsize bytes, @p strftime() shall set @p errno to
 *   @p{ERANGE} and return 0.
 *   @traced_from{SRQ_LIBC_TIME_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRFTIME_STRFTIME_01, LLRQ_LIBC_STRFTIME_STRFTIME_02,
 *     LLRQ_LIBC_STRFTIME_STRFTIME_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRFTIME_STRFTIME_01}: @p strftime() shall call @p tzset()
 *   once, then set @p{tfs.out} to @p s, @p{tfs.n} to @p maxsize and
 *   @p{tfs.bytes_used_total} to 0.
 *   @traced_from{HLRQ_LIBC_STRFTIME_STRFTIME_01,
 *     HLRQ_LIBC_STRFTIME_STRFTIME_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_STRFTIME_02}: If and only if @p maxsize is not 0,
 *   @p strftime() shall call @p time_format() once with the address of @p tfs,
 *   @p format and @p timeptr.
 *   @traced_from{HLRQ_LIBC_STRFTIME_STRFTIME_01,
 *     HLRQ_LIBC_STRFTIME_STRFTIME_02}
 * - @llrid{LLRQ_LIBC_STRFTIME_STRFTIME_03}: If @p maxsize is not 0 and
 *   @p time_format() returns true, @p strftime() shall store @p{'\0'} at
 *   @p{tfs.out} and return @p{tfs.bytes_used_total}.
 *   @traced_from{HLRQ_LIBC_STRFTIME_STRFTIME_01}
 * - @llrid{LLRQ_LIBC_STRFTIME_STRFTIME_04}: If @p maxsize is 0 or
 *   @p time_format() returns false, @p strftime() shall set @p errno to
 *   @p{ERANGE} and return 0.
 *   @traced_from{HLRQ_LIBC_STRFTIME_STRFTIME_02}
 *
 * @design
 * 1. Set @p result to @p{0U}. @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_04}
 * 2. Call @p tzset(). @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_01}
 * 3. Set @p{tfs.out} to @p s. @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_01}
 * 4. Set @p{tfs.n} to @p maxsize. @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_01}
 * 5. Set @p{tfs.bytes_used_total} to @p{0U}.
 *    @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_01}
 * 6. If @p maxsize is not equal to @p{0U} and the result of @p time_format()
 *    for @p{&tfs}, @p format and @p timeptr is true:
 *    @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_02},
 *    @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_03}
 *    1. Set @p{*tfs.out} to @p{'\0'}.
 *    2. Set @p result to @p{tfs.bytes_used_total}.
 * 7. Otherwise: @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_04}
 *    1. Set @p errno to @p{ERANGE}.
 * 8. Return @p result. @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_03},
 *    @llrref{LLRQ_LIBC_STRFTIME_STRFTIME_04}
 *
 * @calls
 * - tzset()
 * - time_format()
 * - `__errno_location()`
 */
size_t strftime(char *s, size_t maxsize, const char *format,
                const struct tm *timeptr)
{
    time_format_state_t tfs;
    size_t result = 0U;

    tzset();
    tfs.out = s;
    tfs.n = maxsize;
    tfs.bytes_used_total = 0U;
    if ((maxsize != 0U) && time_format(&tfs, format, timeptr)) {
        *tfs.out = '\0';
        result = tfs.bytes_used_total;
    } else {
        errno = ERANGE;
    }
    return result;
}
