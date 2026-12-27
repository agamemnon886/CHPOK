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
 * The numbers of the functions of formatted input of libc (sscanf() and
 * vsscanf()): the input items of their integer and floating conversions, and
 * the conversion of a floating item to its type.
 */

/**
 * @file
 * The input items of the numbers of sscanf().
 */

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include "scan.h"

/*
 * MISRA C:2025 Rule 5.10, Rule 11.5, Rule 19.2, Rule 21.3, Rule 22.8 and
 * Rule 22.9 deviation (this file): __libc_scan_integer(),
 * __libc_scan_float() and __libc_scan_float_value(), which the engine of
 * sscanf() calls, have names reserved for the implementation (__libc_); a
 * long item is copied to an array from malloc(); the value is stored
 * through the member of the union scan_arg_t of its type.
 * __libc_scan_float_value() keeps errno, as its requirements say: it saves
 * errno before it calls strtold(), strtod() or strtof() and sets it back
 * after, instead of setting it to 0 and testing it; a failure of strtold()
 * (no memory) is told by its end pointer.
 */

/**
 * @funcname scan_digit
 *
 * @description
 * Gives the value of a digit of base 16 or less: @p{'0'} to @p{'9'}, then
 * @p{'a'} to @p{'f'} or @p{'A'} to @p{'F'}.
 *
 * @params
 * @table
 * @row{c, char, [in] The byte.}
 * @endtable
 *
 * @return The value of the digit, from 0 to 15, or 16 if @p c is not one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_01}: If @p c is a decimal digit or
 *   a letter from @p{'a'} to @p{'f'} or @p{'A'} to @p{'F'}, @p scan_digit()
 *   shall return its value as a digit, 0 to 9 for the decimal digits and 10 to
 *   15 for the letters.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_01,
 *     LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_02, LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_03}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_02}: If @p c is not such a byte,
 *   @p scan_digit() shall return 16.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_01}: If @p c is from @p{'0'} to
 *   @p{'9'}, @p scan_digit() shall return @p c minus @p{'0'}.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_01}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_02}: If @p c is from @p{'a'} to
 *   @p{'f'}, @p scan_digit() shall return @p c minus @p{'a'} plus 10.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_01}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_03}: If @p c is from @p{'A'} to
 *   @p{'F'}, @p scan_digit() shall return @p c minus @p{'A'} plus 10.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_01}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_04}: If @p c is in none of the
 *   three ranges, @p scan_digit() shall leave the value 16 as it is and return
 *   it.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_02}
 *
 * @design
 * 1. Set @p value to @p{16U}. @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_04}
 * 2. If @p c is greater than or equal to @p{'0'} and @p c is less than or equal
 *    to @p{'9'}: @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_01}
 *    1. Set @p value to @p{(uint32_t)c - (uint32_t)'0'}.
 * 3. Otherwise, if @p c is greater than or equal to @p{'a'} and @p c is less
 *    than or equal to @p{'f'}: @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_02}
 *    1. Set @p value to @p{((uint32_t)c - (uint32_t)'a') + 10U}.
 * 4. Otherwise, if @p c is greater than or equal to @p{'A'} and @p c is less
 *    than or equal to @p{'F'}: @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_03},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_04}
 *    1. Set @p value to @p{((uint32_t)c - (uint32_t)'A') + 10U}.
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_03}
 * 5. Return @p value. @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_01},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_02},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_03},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_SCAN_DIGIT_04}
 *
 * @calls
 * None.
 */
static uint32_t scan_digit(char c)
{
    uint32_t value = 16U;

    if ((c >= '0') && (c <= '9')) {
        value = (uint32_t) c - (uint32_t) '0';
    } else if ((c >= 'a') && (c <= 'f')) {
        value = ((uint32_t) c - (uint32_t) 'a') + 10U;
    } else if ((c >= 'A') && (c <= 'F')) {
        value = ((uint32_t) c - (uint32_t) 'A') + 10U;
    } else {
        /* Not a digit: 16, above every base. */
    }
    return value;
}

/**
 * @funcname __libc_scan_integer
 *
 * @description
 * Reads the input item of an integer conversion of sscanf(): the longest run of
 * bytes, at most a field width, that is an integer of a base or begins one, as
 * strtol() reads it (an optional sign, the prefix @p{0x} or @p{0X} in base 16,
 * and for base 0 the base that the prefix gives: 16 for @p{0x}, 8 for @p{0},
 * else 10).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The input, at the item.}
 * @row{width, size_t, [in] The field width, or @p{SCAN_NO_WIDTH}.}
 * @row{base, uint32_t, [in] The base, 8, 10 or 16, or 0.}
 * @row{number, scan_number_t *, [out] The integer read.}
 * @row{valid, bool *, [out] Whether the item is an integer.}
 * @endtable
 *
 * @return The number of bytes of the item.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{digits, size_t, The number of digits read}
 * @row{b, uint32_t, The base of the digits}
 * @row{d, uint32_t, The value of a byte as a digit}
 * @row{more, bool, Whether the digits go on}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01}: If the bytes at @p s,
 *   at most @p width of them, begin with an integer of @p base (with the base
 *   and prefix of base 0), @p{__libc_scan_integer()} shall set @p{*valid} to
 *   @p true, store in @p{*number} its magnitude, whether it has a minus sign,
 *   and whether its magnitude is greater than @p{UINTMAX_MAX}, and return the
 *   number of bytes of the integer.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_03,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_04,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_05,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_06,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_07,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_08,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_09,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_10,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_11,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_12}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}: If they don't,
 *   @p{__libc_scan_integer()} shall set @p{*valid} to @p false and return the
 *   number of bytes of the longest run at @p s that begins an integer of
 *   @p base (a sign, a prefix @p{0x}).
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_03,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_04,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_05,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_06,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_07,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_08,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_09,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_10,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_12}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01}:
 *   @p{__libc_scan_integer()} shall set @p{number->magnitude} to 0 and
 *   @p{number->negative} and @p{number->overflow} to @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}: If and only if
 *   @p width is greater than 0 and @p{s[0]} is @p{'+'} or @p{'-'},
 *   @p{__libc_scan_integer()} shall set @p{number->negative} to @p true if it
 *   is @p{'-'} and to @p false if not, and move past it.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_03}: If @p base is 0 or
 *   16, the next byte is within @p width and is @p{'0'},
 *   @p{__libc_scan_integer()} shall move past it and count it as a digit.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_04}: If that @p{'0'} is
 *   followed, within @p width, by @p{'x'} or @p{'X'}, @p{__libc_scan_integer()}
 *   shall move past that byte, count no digit and take 16 as the base.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_05}: If that @p{'0'} is
 *   not followed, within @p width, by @p{'x'} or @p{'X'} and @p base is 0,
 *   @p{__libc_scan_integer()} shall take 8 as the base.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_06}: If that @p{'0'} is
 *   not followed, within @p width, by @p{'x'} or @p{'X'} and @p base is 16,
 *   @p{__libc_scan_integer()} shall leave the base 16 as it is.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_07}: If and only if the
 *   base is still 0, @p{__libc_scan_integer()} shall take 10 as the base.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_08}:
 *   @p{__libc_scan_integer()} shall read the bytes while they are within
 *   @p width and @p scan_digit() returns for them a value less than the base,
 *   and count each as a digit.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_09}: For each digit d
 *   read, if @p{number->magnitude} is at most @p{UINTMAX_MAX} minus d, divided
 *   by the base, @p{__libc_scan_integer()} shall set @p{number->magnitude} to
 *   it times the base plus d.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_10}: For each digit d
 *   read, if @p{number->magnitude} is greater than @p{UINTMAX_MAX} minus d,
 *   divided by the base, @p{__libc_scan_integer()} shall set
 *   @p{number->overflow} to @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_11}: If at least one digit
 *   is counted, @p{__libc_scan_integer()} shall set @p{*valid} to @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_12}: If no digit is
 *   counted, @p{__libc_scan_integer()} shall set @p{*valid} to @p false; in
 *   both cases it returns the index of the first byte not read.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_12}
 * 2. Set @p digits to @p{0U}.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_11},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_12}
 * 3. Set @p b to @p base. @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_03}
 * 4. Set @p more to @p true.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_08}
 * 5. Set @p{number->magnitude} to @p{0U}.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01}
 * 6. Set @p{number->negative} to @p false.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01}
 * 7. Set @p{number->overflow} to @p false.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01}
 * 8. If @p i is less than @p width and (@p{s[i]} is equal to @p{'+'} or
 *    @p{s[i]} is equal to @p{'-'}):
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02}
 *    1. Set @p{number->negative} to @p{s[i] == '-'}.
 *    2. Increment @p i.
 * 9. If (@p b is equal to @p{0U} or @p b is equal to @p{16U}) and @p i is less
 *    than @p width and @p{s[i]} is equal to @p{'0'}:
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_03},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_04},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_05},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_06}
 *    1. Increment @p i. @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_03}
 *    2. Set @p digits to @p{1U}.
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_03}
 *    3. If @p i is less than @p width and (@p{s[i]} is equal to @p{'x'} or
 *       @p{s[i]} is equal to @p{'X'}):
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_04}
 *       1. Increment @p i.
 *       2. Set @p digits to @p{0U}.
 *       3. Set @p b to @p{16U}.
 *    4. Otherwise, if @p b is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_05},
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_06}
 *       1. Set @p b to @p{8U}.
 *          @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_05}
 * 10. If @p b is equal to @p{0U}:
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_07}
 *     1. Set @p b to @p{10U}.
 * 11. While @p more is @p true and @p i is less than @p width:
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_08}
 *     1. Call @p scan_digit() with the argument @p{s[i]}, and store the result
 *        in @p d.
 *     2. If @p d is less than @p b:
 *        1. If @p{number->magnitude} is greater than @p{(UINTMAX_MAX - d) / b}:
 *           @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_10}
 *           1. Set @p{number->overflow} to @p true.
 *        2. Otherwise: @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_09}
 *           1. Set @p{number->magnitude} to @p{(number->magnitude * b) + d}.
 *        3. Increment @p digits.
 *        4. Increment @p i.
 *     3. Otherwise:
 *        1. Set @p more to @p false.
 * 12. Set @p{*valid} to @p{digits > 0U}.
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_11},
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_12}
 * 13. Return @p i. @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_12}
 *
 * @calls
 * - scan_digit()
 */
size_t __libc_scan_integer(const char *s, size_t width, uint32_t base,
                           scan_number_t *number, bool *valid)
{
    size_t i = 0U;
    size_t digits = 0U;
    uint32_t b = base;
    uint32_t d;
    bool more = true;

    number->magnitude = 0U;
    number->negative = false;
    number->overflow = false;
    if ((i < width) && ((s[i] == '+') || (s[i] == '-'))) {
        number->negative = s[i] == '-';
        i++;
    }
    if (((b == 0U) || (b == 16U)) && (i < width) && (s[i] == '0')) {
        i++;
        digits = 1U;
        if ((i < width) && ((s[i] == 'x') || (s[i] == 'X'))) {
            i++;
            digits = 0U;
            b = 16U;
        } else if (b == 0U) {
            b = 8U;
        } else {
            /* Base 16: the 0 is a digit. */
        }
    }
    if (b == 0U) {
        b = 10U;
    }
    while (more && (i < width)) {
        d = scan_digit(s[i]);
        if (d < b) {
            if (number->magnitude > ((UINTMAX_MAX - d) / b)) {
                number->overflow = true;
            } else {
                number->magnitude = (number->magnitude * b) + d;
            }
            digits++;
            i++;
        } else {
            more = false;
        }
    }
    *valid = digits > 0U;
    return i;
}

/**
 * @funcname word_length
 *
 * @description
 * Gives the number of the first bytes of the input that are those of a word, in
 * either case, such as @p{inf} or @p{nan}.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The input.}
 * @row{limit, size_t, [in] The greatest number of bytes to read.}
 * @row{word, const char *, [in] The word, a string in lower case.}
 * @endtable
 *
 * @return The number of bytes that match, from 0 to the length of @p word.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER_WORD_LENGTH_01}: @p word_length() shall return
 *   the number of the first bytes of @p s, at most @p limit and at most the
 *   length of @p word, that are the bytes of @p word in the same places, in
 *   upper or lower case.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER_WORD_LENGTH_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_WORD_LENGTH_01}: @p word_length() shall count
 *   the bytes from the first while the count is less than @p limit, the byte of
 *   @p word there is not @p{'\0'} and the result of @p tolower() for the byte
 *   of @p s is that byte of @p word, and return the count.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_WORD_LENGTH_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_SCAN_NUMBER_WORD_LENGTH_01}
 * 2. While @p i is less than @p limit and @p{word[i]} is not equal to @p{'\0'}
 *    and the result of @p tolower() for @p{(int)(uint8_t)s[i]} is equal to
 *    @p{(int)word[i]}: @llrref{LLRQ_LIBC_SCAN_NUMBER_WORD_LENGTH_01}
 *    1. Increment @p i.
 * 3. Return @p i. @llrref{LLRQ_LIBC_SCAN_NUMBER_WORD_LENGTH_01}
 *
 * @calls
 * - tolower()
 */
static size_t word_length(const char *s, size_t limit, const char *word)
{
    size_t i = 0U;

    while ((i < limit) && (word[i] != '\0') &&
           (tolower((int) (uint8_t) s[i]) == (int) word[i])) {
        i++;
    }
    return i;
}

/**
 * @funcname nan_tail
 *
 * @description
 * Reads what may follow @p{nan} in the input item of a floating conversion of
 * sscanf(): nothing, or a sequence of letters, digits and @p{_} between
 * parentheses.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The input item.}
 * @row{start, size_t, [in] The index of the byte after @p{nan}.}
 * @row{width, size_t, [in] The field width, or @p{SCAN_NO_WIDTH}.}
 * @row{valid, bool *, [out] Whether the item is a number.}
 * @endtable
 *
 * @return The index of the byte after the item.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01}: If the byte at @p{s[start]} is
 *   beyond @p width or is not @p{'('}, @p nan_tail() shall set @p{*valid} to
 *   @p true and return @p start.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_02}: If that byte is @p{'('}
 *   followed, within @p width, by letters, digits and @p{_} and then @p{')'},
 *   @p nan_tail() shall set @p{*valid} to @p true and return the index after
 *   the @p{')'}.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01,
 *     LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_02, LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_03}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_03}: If that byte is @p{'('} not
 *   followed in that way by @p{')'}, @p nan_tail() shall set @p{*valid} to
 *   @p false and return the index of the first byte after the letters, digits
 *   and @p{_}.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01,
 *     LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_02, LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01}: @p nan_tail() shall set
 *   @p{*valid} to @p true, and if and only if @p start is less than @p width
 *   and @p{s[start]} is @p{'('}, move past that byte; it returns the index
 *   reached.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01,
 *     HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_02, HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_03}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_02}: After the @p{'('}, @p nan_tail()
 *   shall move past the bytes while they are within @p width and @p isalnum()
 *   returns a value other than 0 for them or they are @p{'_'}.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_02,
 *     HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_03}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_03}: After the @p{'('}, if the byte
 *   reached is within @p width and is @p{')'}, @p nan_tail() shall set
 *   @p{*valid} to @p true and move past it.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_04}: After the @p{'('}, if the byte
 *   reached is beyond @p width or is not @p{')'}, @p nan_tail() shall set
 *   @p{*valid} to @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_03}
 *
 * @design
 * 1. Set @p i to @p start. @llrref{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01}
 * 2. Set @p{*valid} to @p true. @llrref{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01}
 * 3. If @p i is less than @p width and @p{s[i]} is equal to @p{'('}:
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01}
 *    1. Increment @p i.
 *    2. While @p i is less than @p width and (the result of @p isalnum() for
 *       @p{(int)(uint8_t)s[i]} is not equal to @p 0 or @p{s[i]} is equal to
 *       @p{'_'}): @llrref{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_02}
 *       1. Increment @p i.
 *    3. Set @p{*valid} to @p{(i < width) && (s[i] == ')')}.
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_03},
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_04}
 *    4. If @p{*valid} is @p true: @llrref{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_03}
 *       1. Increment @p i.
 * 4. Return @p i. @llrref{LLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_01}
 *
 * @calls
 * - isalnum()
 */
static size_t nan_tail(const char *s, size_t start, size_t width,
                       bool *valid)
{
    size_t i = start;

    *valid = true;
    if ((i < width) && (s[i] == '(')) {
        i++;
        while ((i < width) &&
               ((isalnum((int) (uint8_t) s[i]) != 0) || (s[i] == '_'))) {
            i++;
        }
        *valid = (i < width) && (s[i] == ')');
        if (*valid) {
            i++;
        }
    }
    return i;
}

/**
 * @funcname float_length
 *
 * @description
 * Reads a finite number in the input item of a floating conversion of sscanf(),
 * after its sign: decimal digits with an optional point and an exponent @p e,
 * or @p{0x} and hexadecimal digits with an optional point and an exponent @p p,
 * as strtod() reads them.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The input item.}
 * @row{start, size_t, [in] The index of the byte after the sign.}
 * @row{width, size_t, [in] The field width, or @p{SCAN_NO_WIDTH}.}
 * @row{valid, bool *, [out] Whether the item is a number.}
 * @endtable
 *
 * @return The index of the byte after the item.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{digits, size_t, The number of digits of the mantissa}
 * @row{exp_digits, size_t, The number of digits of the exponent}
 * @row{base, uint32_t, The base of the mantissa}
 * @row{mark_lower, char, The letter of the exponent, lower case}
 * @row{mark_upper, char, The letter of the exponent, upper case}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01}: If the bytes from
 *   @p{s[start]}, within @p width, begin with a decimal or hexadecimal floating
 *   constant whose mantissa has a digit, @p float_length() shall set @p{*valid}
 *   to @p true and return the index after the longest such constant.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_03,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_04,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_05,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_06,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_07,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_08}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}: If the mantissa has no
 *   digit, or its exponent letter is not followed by a digit, @p float_length()
 *   shall set @p{*valid} to @p false and return the index after the bytes read.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_03,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_04,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_05,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_06,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_07,
 *     LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_09}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01}: If @p{s[start]} and the next
 *   byte are within @p width and are @p{'0'} and @p{'x'} or @p{'X'},
 *   @p float_length() shall move past them and take base 16 with the exponent
 *   letters @p{'p'} and @p{'P'}.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01,
 *     HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}: If they are not,
 *   @p float_length() shall take base 10 with the exponent letters @p{'e'} and
 *   @p{'E'}.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01,
 *     HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_03}: @p float_length() shall move
 *   past the bytes while they are within @p width and @p scan_digit() returns
 *   for them a value less than the base, and count them as digits of the
 *   mantissa.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01,
 *     HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_04}: If and only if the byte
 *   reached is within @p width and is @p{'.'}, @p float_length() shall move
 *   past it and the digits of the base after it, within @p width, and count
 *   them as digits of the mantissa.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01,
 *     HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_05}: If no digit of the mantissa
 *   is counted, @p float_length() shall set @p{*valid} to @p false and return
 *   the index reached.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01,
 *     HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_06}: If a digit of the mantissa
 *   is counted and the byte reached is beyond @p width or is not an exponent
 *   letter, @p float_length() shall set @p{*valid} to @p true and return the
 *   index reached.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01,
 *     HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_07}: If a digit of the mantissa
 *   is counted and the byte reached is within @p width and is an exponent
 *   letter, @p float_length() shall move past it, past a @p{'+'} or @p{'-'}
 *   after it within @p width, and past the decimal digits after them within
 *   @p width.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01,
 *     HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_08}: If an exponent has a digit,
 *   @p float_length() shall set @p{*valid} to @p true and return the index
 *   after its digits.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_09}: If an exponent has no digit,
 *   @p float_length() shall set @p{*valid} to @p false and return the index
 *   after its letter and sign.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 *
 * @design
 * 1. Set @p i to @p start. @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * 2. Set @p digits to @p{0U}. @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_03}
 * 3. Set @p exp_digits to @p{0U}.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_07}
 * 4. Set @p base to @p{10U}. @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * 5. Set @p mark_lower to @p{'e'}.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * 6. Set @p mark_upper to @p{'E'}.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02}
 * 7. If @p i is less than @p width and @p{s[i]} is equal to @p{'0'} and
 *    @p{i + 1U} is less than @p width and (@p{s[i + 1U]} is equal to @p{'x'} or
 *    @p{s[i + 1U]} is equal to @p{'X'}):
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01}
 *    1. Add @p{2U} to @p i.
 *    2. Set @p base to @p{16U}.
 *    3. Set @p mark_lower to @p{'p'}.
 *    4. Set @p mark_upper to @p{'P'}.
 * 8. While @p i is less than @p width and the result of @p scan_digit() for
 *    @p{s[i]} is less than @p base:
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_03}
 *    1. Increment @p digits.
 *    2. Increment @p i.
 * 9. If @p i is less than @p width and @p{s[i]} is equal to @p{'.'}:
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_04}
 *    1. Increment @p i.
 *    2. While @p i is less than @p width and the result of @p scan_digit() for
 *       @p{s[i]} is less than @p base:
 *       1. Increment @p digits.
 *       2. Increment @p i.
 * 10. Set @p{*valid} to @p{digits > 0U}.
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_05},
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_06}
 * 11. If @p{*valid} is @p true and @p i is less than @p width and (@p{s[i]} is
 *     equal to @p mark_lower or @p{s[i]} is equal to @p mark_upper):
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_07},
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_08},
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_09}
 *     1. Increment @p i. @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_07}
 *     2. If @p i is less than @p width and (@p{s[i]} is equal to @p{'+'} or
 *        @p{s[i]} is equal to @p{'-'}):
 *        @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_07}
 *        1. Increment @p i.
 *     3. While @p i is less than @p width and @p{s[i]} is greater than or equal
 *        to @p{'0'} and @p{s[i]} is less than or equal to @p{'9'}:
 *        @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_07}
 *        1. Increment @p exp_digits.
 *        2. Increment @p i.
 *     4. Set @p{*valid} to @p{exp_digits > 0U}.
 *        @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_08},
 *        @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_09}
 * 12. Return @p i. @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_05},
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_06},
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_08},
 *     @llrref{LLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_09}
 *
 * @calls
 * - scan_digit()
 */
static size_t float_length(const char *s, size_t start, size_t width,
                           bool *valid)
{
    size_t i = start;
    size_t digits = 0U;
    size_t exp_digits = 0U;
    uint32_t base = 10U;
    char mark_lower = 'e';
    char mark_upper = 'E';

    if ((i < width) && (s[i] == '0') && ((i + 1U) < width) &&
        ((s[i + 1U] == 'x') || (s[i + 1U] == 'X'))) {
        i += 2U;
        base = 16U;
        mark_lower = 'p';
        mark_upper = 'P';
    }
    while ((i < width) && (scan_digit(s[i]) < base)) {
        digits++;
        i++;
    }
    if ((i < width) && (s[i] == '.')) {
        i++;
        while ((i < width) && (scan_digit(s[i]) < base)) {
            digits++;
            i++;
        }
    }
    *valid = digits > 0U;
    if (*valid && (i < width) &&
        ((s[i] == mark_lower) || (s[i] == mark_upper))) {
        i++;
        if ((i < width) && ((s[i] == '+') || (s[i] == '-'))) {
            i++;
        }
        while ((i < width) && (s[i] >= '0') && (s[i] <= '9')) {
            exp_digits++;
            i++;
        }
        *valid = exp_digits > 0U;
    }
    return i;
}

/**
 * @funcname __libc_scan_float
 *
 * @description
 * Reads the input item of a floating conversion of sscanf(): the longest run of
 * bytes, at most a field width, that is a number as strtod() reads it, or
 * begins one: an optional sign, then @p{inf} or @p{infinity}, @p{nan} with an
 * optional sequence between parentheses (in either case), or a decimal or
 * hexadecimal floating constant.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The input, at the item.}
 * @row{width, size_t, [in] The field width, or @p{SCAN_NO_WIDTH}.}
 * @row{valid, bool *, [out] Whether the item is a number.}
 * @endtable
 *
 * @return The number of bytes of the item.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{n, size_t, The number of bytes of a word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01}: If the bytes at @p s,
 *   within @p width, are an optional sign followed by @p{inf} or @p{infinity}
 *   in either case, @p{__libc_scan_float()} shall set @p{*valid} to @p true and
 *   return the number of bytes of the longer of the two that is there.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02}: If they are an optional
 *   sign followed by @p{nan} in either case, and by a sequence between
 *   parentheses as @p nan_tail() reads it, if any, @p{__libc_scan_float()}
 *   shall return the number of bytes read and set @p{*valid} as @p nan_tail()
 *   does.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_05,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_06}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03}: If they are an optional
 *   sign followed by a number as @p float_length() reads it,
 *   @p{__libc_scan_float()} shall return the number of bytes read and set
 *   @p{*valid} as @p float_length() does.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_05,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_07,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_08}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04}: If they are an optional
 *   sign followed by the first bytes of @p{infinity} other than @p{inf}, or of
 *   @p{nan}, @p{__libc_scan_float()} shall set @p{*valid} to @p false and
 *   return the number of bytes read.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_05,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01}: If and only if @p width
 *   is greater than 0 and @p{s[0]} is @p{'+'} or @p{'-'},
 *   @p{__libc_scan_float()} shall move past it.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02}: @p{__libc_scan_float()}
 *   shall call @p word_length() once with the input at the index reached,
 *   @p width minus that index and @p{"infinity"}.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03}: If @p word_length()
 *   returns 3 or 8, @p{__libc_scan_float()} shall set @p{*valid} to @p true and
 *   return the index after those bytes.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04}: If @p word_length()
 *   returns a value from 1 to 7 other than 3, @p{__libc_scan_float()} shall set
 *   @p{*valid} to @p false and return the index after those bytes.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_05}: If @p word_length()
 *   returns 0, @p{__libc_scan_float()} shall call it once more with @p{"nan"}.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_06}: If it then returns 3,
 *   @p{__libc_scan_float()} shall return the result of @p nan_tail(), called
 *   once with @p s, the index after those bytes, @p width and @p valid.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_07}: If it then returns 1 or
 *   2, @p{__libc_scan_float()} shall set @p{*valid} to @p false and return the
 *   index after those bytes.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_08}: If it then returns 0,
 *   @p{__libc_scan_float()} shall return the result of @p float_length(),
 *   called once with @p s, the index reached, @p width and @p valid.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01}
 * 2. If @p i is less than @p width and (@p{s[i]} is equal to @p{'+'} or
 *    @p{s[i]} is equal to @p{'-'}):
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01}
 *    1. Increment @p i.
 * 3. Call @p word_length() with the arguments @p{&s[i]}, @p{width - i} and
 *    @p{"infinity"}, and store the result in @p n.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_02}
 * 4. If @p n is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04}
 *    1. Add @p n to @p i.
 *    2. Set @p{*valid} to @p{(n == 3U) || (n == 8U)}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_05},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_06},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_07},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_08}
 *    1. Call @p word_length() with the arguments @p{&s[i]}, @p{width - i} and
 *       @p{"nan"}, and store the result in @p n.
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_05}
 *    2. If @p n is equal to @p{3U}:
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_06}
 *       1. Call @p nan_tail() with the arguments @p s, @p{i + n}, @p width and
 *          @p valid, and store the result in @p i.
 *    3. Otherwise, if @p n is greater than @p{0U}:
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_07}
 *       1. Add @p n to @p i.
 *       2. Set @p{*valid} to @p false.
 *    4. Otherwise: @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_08}
 *       1. Call @p float_length() with the arguments @p s, @p i, @p width and
 *          @p valid, and store the result in @p i.
 * 6. Return @p i. @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_03},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_06},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_07},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_08}
 *
 * @calls
 * - word_length()
 * - nan_tail()
 * - float_length()
 */
size_t __libc_scan_float(const char *s, size_t width, bool *valid)
{
    size_t i = 0U;
    size_t n;

    if ((i < width) && ((s[i] == '+') || (s[i] == '-'))) {
        i++;
    }
    n = word_length(&s[i], width - i, "infinity");
    if (n > 0U) {
        i += n;
        *valid = (n == 3U) || (n == 8U);
    } else {
        n = word_length(&s[i], width - i, "nan");
        if (n == 3U) {
            i = nan_tail(s, i + n, width, valid);
        } else if (n > 0U) {
            i += n;
            *valid = false;
        } else {
            i = float_length(s, i, width, valid);
        }
    }
    return i;
}

/**
 * @funcname __libc_scan_float_value
 *
 * @description
 * Converts the input item of a floating conversion of sscanf(), which
 * @p{__libc_scan_float()} found to be a number, to the type of the conversion,
 * and stores it in the object of the argument; an item that its field width
 * ends is converted from a copy ended by a null byte. The value of @p errno is
 * kept.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The input, at the item.}
 * @row{len, size_t, [in] The number of bytes of the item.}
 * @row{width, size_t, [in] The field width, or @p{SCAN_NO_WIDTH}.}
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{arg, const scan_arg_t *, [in] The argument, a pointer to the object.}
 * @endtable
 *
 * @return @p true if the value is stored, @p false if there was no memory for
 * it, with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{small, char[SCAN_FLOAT_COPY], The copy of a short item}
 * @row{heap, char *, The copy of a long item, from @p malloc(), or @p NULL}
 * @row{copy, char *, The copy}
 * @row{text, const char *, The item converted}
 * @row{end, char *, The end of the conversion}
 * @row{f, float, The value as @p{float}}
 * @row{d, double, The value as @p{double}}
 * @row{ld, long double, The value as @p{long double}}
 * @row{i, size_t, The index of a byte}
 * @row{saved, int, The value of @p errno at the call}
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01}: If the value can
 *   be made, @p{__libc_scan_float_value()} shall store the value of the @p len
 *   bytes at @p s, converted as @p strtold() does into @p{*arg->ld} with the
 *   length modifier @p L, as @p strtod() does into @p{*arg->d} with @p l, and
 *   as @p strtof() does into @p{*arg->f} without, leave @p errno as it was and
 *   return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_04,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_05,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_06,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_07,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_08,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_09}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02}: If @p len is
 *   @p width and at least @p{SCAN_FLOAT_COPY} and @p malloc() returns @p NULL
 *   for the copy, @p{__libc_scan_float_value()} shall store nothing, set
 *   @p errno to @p{ENOMEM} and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_09}
 * - @hlrid{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03}: If the length
 *   modifier is @p L and @p strtold() has no memory for the digits of the item,
 *   @p{__libc_scan_float_value()} shall store nothing, leave @p errno as
 *   @p strtold() set it (@p{ENOMEM}) and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_04,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_05,
 *     LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_09}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01}: If @p len is
 *   @p width and less than @p{SCAN_FLOAT_COPY}, @p{__libc_scan_float_value()}
 *   shall copy the @p len bytes at @p s to @p small, followed by @p{'\0'}, and
 *   convert that copy.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02}: If @p len is
 *   @p width and at least @p{SCAN_FLOAT_COPY}, @p{__libc_scan_float_value()}
 *   shall call @p malloc() once with @p len plus 1 and, if it doesn't return
 *   @p NULL, copy the @p len bytes there, followed by @p{'\0'}, and convert
 *   that copy.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03}: If @p malloc()
 *   returns @p NULL, @p{__libc_scan_float_value()} shall set @p errno to
 *   @p{ENOMEM} and convert nothing.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_04}: If @p len is not
 *   @p width, @p{__libc_scan_float_value()} shall convert the bytes at @p s.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_05}: If
 *   @p{spec->length} is @p{FORMAT_LENGTH_BIG_L}, @p{__libc_scan_float_value()}
 *   shall call @p strtold() once with the text converted and the address of
 *   @p end, and store its result in @p{*arg->ld} if and only if @p end is then
 *   the address of the byte @p len of that text.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_06}: If
 *   @p{spec->length} is @p{FORMAT_LENGTH_L}, @p{__libc_scan_float_value()}
 *   shall call @p strtod() once with the text and the address of @p end, and
 *   store its result in @p{*arg->d}.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_07}: If
 *   @p{spec->length} is neither, @p{__libc_scan_float_value()} shall call
 *   @p strtof() once with the text and the address of @p end, and store its
 *   result in @p{*arg->f}.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_08}: If and only if
 *   the value is stored, @p{__libc_scan_float_value()} shall set @p errno to
 *   the value it had at the call.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01}
 * - @llrid{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_09}:
 *   @p{__libc_scan_float_value()} shall call @p free() once with the copy from
 *   @p malloc(), or @p NULL without one, and return @p true if the value is
 *   stored and @p false if not.
 *   @traced_from{HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02,
 *     HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03}
 *
 * @design
 * 1. Set @p heap to @p NULL.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_09}
 * 2. Set @p copy to @p NULL.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02}
 * 3. Set @p text to @p s.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_04}
 * 4. Set @p end to @p NULL.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_05},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_06},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_07}
 * 5. Set @p saved to @p errno.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_08}
 * 6. Set @p ok to @p true.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_09}
 * 7. If @p len is equal to @p width:
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03}
 *    1. Set @p copy to @p small.
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01}
 *    2. If @p len is greater than or equal to @p{SCAN_FLOAT_COPY}:
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02}
 *       1. Call @p malloc() with the argument @p{len + 1U}, and store the
 *          result in @p heap.
 *       2. Set @p copy to @p heap.
 *    3. If @p copy is equal to @p NULL:
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03}
 *       1. Set @p errno to @p{ENOMEM}.
 *       2. Set @p ok to @p false.
 *    4. Otherwise: @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01},
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02}
 *       1. Set @p i to @p{0U}; then while @p i is less than @p len, repeat
 *          (after each pass: increment @p i):
 *          1. Set @p{copy[i]} to @p{s[i]}.
 *       2. Set @p{copy[len]} to @p{'\0'}.
 *       3. Set @p text to @p copy.
 * 8. If @p ok is @p true:
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_05},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_06},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_07},
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_08}
 *    1. If @p{spec->length} is equal to @p{FORMAT_LENGTH_BIG_L}:
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_05}
 *       1. Call @p strtold() with the arguments @p text and @p{&end}, and store
 *          the result in @p ld.
 *       2. Set @p ok to @p{end == &text[len]}.
 *       3. If @p ok is @p true:
 *          1. Set @p{*arg->ld} to @p ld.
 *    2. Otherwise, if @p{spec->length} is equal to @p{FORMAT_LENGTH_L}:
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_06}
 *       1. Call @p strtod() with the arguments @p text and @p{&end}, and store
 *          the result in @p d.
 *       2. Set @p{*arg->d} to @p d.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_07}
 *       1. Call @p strtof() with the arguments @p text and @p{&end}, and store
 *          the result in @p f.
 *       2. Set @p{*arg->f} to @p f.
 *    4. If @p ok is @p true:
 *       @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_08}
 *       1. Set @p errno to @p saved.
 * 9. Call @p free() with the argument @p heap.
 *    @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_09}
 * 10. Return @p ok. @llrref{LLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_09}
 *
 * @calls
 * - `__errno_location()`
 * - malloc()
 * - strtold()
 * - strtod()
 * - strtof()
 * - free()
 */
bool __libc_scan_float_value(const char *s, size_t len, size_t width,
                             const scan_spec_t *spec, const scan_arg_t *arg)
{
    char small[SCAN_FLOAT_COPY];
    char *heap = NULL;
    char *copy = NULL;
    const char *text = s;
    char *end = NULL;
    float f;
    double d;
    long double ld;
    size_t i;
    int saved = errno;
    bool ok = true;

    if (len == width) {
        copy = small;
        if (len >= SCAN_FLOAT_COPY) {
            heap = malloc(len + 1U);
            copy = heap;
        }
        if (copy == NULL) {
            errno = ENOMEM;
            ok = false;
        } else {
            for (i = 0U; i < len; i++) {
                copy[i] = s[i];
            }
            copy[len] = '\0';
            text = copy;
        }
    }
    if (ok) {
        if (spec->length == FORMAT_LENGTH_BIG_L) {
            ld = strtold(text, &end);
            ok = end == &text[len];
            if (ok) {
                *arg->ld = ld;
            }
        } else if (spec->length == FORMAT_LENGTH_L) {
            d = strtod(text, &end);
            *arg->d = d;
        } else {
            f = strtof(text, &end);
            *arg->f = f;
        }
        if (ok) {
            errno = saved;
        }
    }
    free(heap);
    return ok;
}
