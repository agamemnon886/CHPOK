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
 * Modified by Kirill Brazhnikov, 2026-12-10: strtoimax() and strtoumax() are
 * added.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * strtol(), strtoll(), strtoul() and strtoull() of libc: the
 * conversion of the integer of a base at the start of a string.
 */

/**
 * @file
 * strtol(), strtoll(), strtoul(), strtoull(), strtoimax() and strtoumax() of
 * libc.
 */

#include <stdlib.h>
#include <errno.h>
#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>

/**
 * @funcname digit_value
 *
 * @description
 * Gives the value of a digit or a letter in the bases up to 36: 0 to 9 for the
 * digits, 10 to 35 for the letters a to z and A to Z, and 36, which no base
 * accepts, for any other byte.
 *
 * @params
 * @table
 * @row{c, char, [in] The byte.}
 * @endtable
 *
 * @return The value of c, or 36.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint64_t, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_DIGIT_VALUE_01}: If @p c is one of the digits
 *   @p{'0'} to @p{'9'}, @p digit_value() shall return its value, 0 to 9.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_STDLIB_011,
 *     SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_DIGIT_VALUE_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_DIGIT_VALUE_02}: If @p c is one of the letters
 *   @p{'a'} to @p{'z'} or @p{'A'} to @p{'Z'}, @p digit_value() shall return 10
 *   to 35, 10 for @p{'a'} and @p{'A'}.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_STDLIB_011,
 *     SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_DIGIT_VALUE_02,
 *     LLRQ_LIBC_STRTOL_DIGIT_VALUE_03}
 * - @hlrid{HLRQ_LIBC_STRTOL_DIGIT_VALUE_03}: If @p c is neither a digit nor a
 *   letter, @p digit_value() shall return 36.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_STDLIB_011,
 *     SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_DIGIT_VALUE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_DIGIT_VALUE_01}: If @p c is greater than or equal
 *   to @p{'0'} and less than or equal to @p{'9'}, @p digit_value() shall return
 *   @p c minus @p{'0'}.
 *   @traced_from{HLRQ_LIBC_STRTOL_DIGIT_VALUE_01}
 * - @llrid{LLRQ_LIBC_STRTOL_DIGIT_VALUE_02}: If @p c is greater than or equal
 *   to @p{'a'} and less than or equal to @p{'z'}, @p digit_value() shall return
 *   @p c minus @p{'a'} plus 10.
 *   @traced_from{HLRQ_LIBC_STRTOL_DIGIT_VALUE_02}
 * - @llrid{LLRQ_LIBC_STRTOL_DIGIT_VALUE_03}: If @p c is greater than or equal
 *   to @p{'A'} and less than or equal to @p{'Z'}, @p digit_value() shall return
 *   @p c minus @p{'A'} plus 10.
 *   @traced_from{HLRQ_LIBC_STRTOL_DIGIT_VALUE_02}
 * - @llrid{LLRQ_LIBC_STRTOL_DIGIT_VALUE_04}: If @p c is in none of the ranges
 *   @p{'0'} to @p{'9'}, @p{'a'} to @p{'z'} and @p{'A'} to @p{'Z'},
 *   @p digit_value() shall return 36.
 *   @traced_from{HLRQ_LIBC_STRTOL_DIGIT_VALUE_03}
 *
 * @design
 * 1. Set @p value to @p{36U}. @llrref{LLRQ_LIBC_STRTOL_DIGIT_VALUE_04}
 * 2. If @p c is greater than or equal to @p{'0'} and @p c is less than or equal
 *    to @p{'9'}: @llrref{LLRQ_LIBC_STRTOL_DIGIT_VALUE_01}
 *    1. Set @p value to @p{(uint64_t)c - (uint64_t)'0'}.
 * 3. Otherwise, if @p c is greater than or equal to @p{'a'} and @p c is less
 *    than or equal to @p{'z'}: @llrref{LLRQ_LIBC_STRTOL_DIGIT_VALUE_02}
 *    1. Set @p value to @p{((uint64_t)c - (uint64_t)'a') + 10U}.
 * 4. Otherwise, if @p c is greater than or equal to @p{'A'} and @p c is less
 *    than or equal to @p{'Z'}: @llrref{LLRQ_LIBC_STRTOL_DIGIT_VALUE_03}
 *    1. Set @p value to @p{((uint64_t)c - (uint64_t)'A') + 10U}.
 * 5. Return @p value. @llrref{LLRQ_LIBC_STRTOL_DIGIT_VALUE_01},
 *    @llrref{LLRQ_LIBC_STRTOL_DIGIT_VALUE_02},
 *    @llrref{LLRQ_LIBC_STRTOL_DIGIT_VALUE_03},
 *    @llrref{LLRQ_LIBC_STRTOL_DIGIT_VALUE_04}
 *
 * @calls
 * None.
 */
static uint64_t digit_value(char c)
{
    uint64_t value = 36U;

    if ((c >= '0') && (c <= '9')) {
        value = (uint64_t) c - (uint64_t) '0';
    } else if ((c >= 'a') && (c <= 'z')) {
        value = ((uint64_t) c - (uint64_t) 'a') + 10U;
    } else if ((c >= 'A') && (c <= 'Z')) {
        value = ((uint64_t) c - (uint64_t) 'A') + 10U;
    } else {
        /* Not a digit: no base accepts it. */
    }
    return value;
}

/**
 * @funcname has_hex_prefix
 *
 * @description
 * Tells whether a string begins with the prefix 0x or 0X of a hexadecimal
 * integer followed by a hexadecimal digit.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return true if it does, false if it doesn't.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_01}: If the string at @p s begins
 *   with @p{'0'}, then @p{'x'} or @p{'X'}, then a hexadecimal digit,
 *   @p has_hex_prefix() shall return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_STDLIB_011,
 *     SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_02}: If the string at @p s doesn't
 *   begin with @p{'0'}, then @p{'x'} or @p{'X'}, then a hexadecimal digit,
 *   @p has_hex_prefix() shall return @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_STDLIB_011,
 *     SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_01}: If @p{s[0]} is @p{'0'},
 *   @p{s[1]} is @p{'x'} or @p{'X'}, and @p digit_value() returns less than 16
 *   for @p{s[2]}, @p has_hex_prefix() shall return @p true.
 *   @traced_from{HLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_01}
 * - @llrid{LLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_02}: If @p{s[0]} is not @p{'0'}, or
 *   @p{s[1]} is neither @p{'x'} nor @p{'X'}, or @p digit_value() returns 16 or
 *   more for @p{s[2]}, @p has_hex_prefix() shall return @p false, reading no
 *   byte after the first of them that fails.
 *   @traced_from{HLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_02}
 *
 * @design
 * 1. Return @p true if @p{s[0]} is equal to @p{'0'}, @p{s[1]} is equal to
 *    @p{'x'} or @p{s[1]} is equal to @p{'X'}, and the result of
 *    @p digit_value() with the argument @p{s[2]} is less than @p{16U},
 *    otherwise @p false. @llrref{LLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_01},
 *    @llrref{LLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_02}
 *
 * @calls
 * - digit_value()
 */
static bool has_hex_prefix(const char *s)
{
    return (s[0] == '0') && ((s[1] == 'x') || (s[1] == 'X')) &&
           (digit_value(s[2]) < 16U);
}

/**
 * @funcname parse_integer
 *
 * @description
 * Reads the integer of a base at the start of a string, after its white space:
 * the work of the strto*() functions. An integer of a base is an optional '+'
 * or '-', then, for base 16, an optional 0x or 0X before a hexadecimal digit,
 * then at least one digit or letter whose value is less than the base; for base
 * 0, the base is 16 after 0x or 0X before a hexadecimal digit, 8 after another
 * leading 0 and 10 if not.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the integer,
 *   or nptr if there is none, is stored, or NULL.}
 * @row{base, int, [in] The base: 0 or 2 to 36.}
 * @row{negative, bool *, [out] Set to whether the integer has the sign '-'.}
 * @row{overflow, bool *, [out] Set to whether its absolute value is greater
 *   than UINT64_MAX.}
 * @endtable
 *
 * @return The absolute value of the integer, UINT64_MAX if it is greater, or 0
 * if there is none or the base is not supported.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The offset in nptr}
 * @row{end, size_t, The offset after the last digit, 0 if there is none}
 * @row{radix, uint64_t, The base of the digits}
 * @row{value, uint64_t, The value read}
 * @row{digit, uint64_t, The value of the next byte}
 * @row{hex, bool, Whether a prefix 0x or 0X follows the sign}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_PARSE_INTEGER_01}: If @p base is less than 0, equal
 *   to 1 or greater than 36, @p parse_integer() shall return 0, set
 *   @p{*negative} and @p{*overflow} to @p false, set @p errno to @p{EINVAL},
 *   and store @p nptr at @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_STDLIB_011,
 *     SRQ_LIBC_INTTYPES_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_PARSE_INTEGER_01,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_02, LLRQ_LIBC_STRTOL_PARSE_INTEGER_13,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_14, LLRQ_LIBC_STRTOL_PARSE_INTEGER_16}
 * - @hlrid{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02}: If @p base is 0 or from 2 to 36
 *   and @p nptr holds, after its leading white-space bytes, an integer of that
 *   base (an optional @p{'+'} or @p{'-'}, then, for base 16, an optional @p{0x}
 *   or @p{0X} before a hexadecimal digit, then the digits and letters whose
 *   values are less than the base; for base 0, the base is 16 after @p{0x} or
 *   @p{0X} before a hexadecimal digit, 8 after another leading @p{'0'} and 10
 *   if not) whose absolute value is less than or equal to @p{UINT64_MAX},
 *   @p parse_integer() shall return that absolute value, set @p{*negative} to
 *   @p true if the integer has the sign @p{'-'} and to @p false if not, set
 *   @p{*overflow} to @p false, and store at @p{*endptr}, if @p endptr is not
 *   @p NULL, the address of the byte after the integer, without changing
 *   @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_STDLIB_011,
 *     SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_PARSE_INTEGER_01,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_03, LLRQ_LIBC_STRTOL_PARSE_INTEGER_04,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_05, LLRQ_LIBC_STRTOL_PARSE_INTEGER_06,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_07, LLRQ_LIBC_STRTOL_PARSE_INTEGER_08,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_09, LLRQ_LIBC_STRTOL_PARSE_INTEGER_10,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_11, LLRQ_LIBC_STRTOL_PARSE_INTEGER_14,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_16}
 * - @hlrid{HLRQ_LIBC_STRTOL_PARSE_INTEGER_03}: If @p base is 0 or from 2 to 36
 *   and @p nptr holds, after its leading white-space bytes, an integer of that
 *   base whose absolute value is greater than @p{UINT64_MAX},
 *   @p parse_integer() shall return @p{UINT64_MAX}, set @p{*negative} to
 *   @p true if the integer has the sign @p{'-'} and to @p false if not, set
 *   @p{*overflow} to @p true, and store at @p{*endptr}, if @p endptr is not
 *   @p NULL, the address of the byte after the integer, without changing
 *   @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_STDLIB_011,
 *     SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_PARSE_INTEGER_01,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_03, LLRQ_LIBC_STRTOL_PARSE_INTEGER_04,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_05, LLRQ_LIBC_STRTOL_PARSE_INTEGER_06,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_07, LLRQ_LIBC_STRTOL_PARSE_INTEGER_08,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_09, LLRQ_LIBC_STRTOL_PARSE_INTEGER_10,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_12, LLRQ_LIBC_STRTOL_PARSE_INTEGER_14,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_15}
 * - @hlrid{HLRQ_LIBC_STRTOL_PARSE_INTEGER_04}: If @p base is 0 or from 2 to 36
 *   and @p nptr holds no integer of that base after its leading white-space
 *   bytes, @p parse_integer() shall return 0, set @p{*negative} and
 *   @p{*overflow} to @p false, and store @p nptr at @p{*endptr} if @p endptr is
 *   not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_STDLIB_011,
 *     SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_PARSE_INTEGER_01,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_03, LLRQ_LIBC_STRTOL_PARSE_INTEGER_10,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_13, LLRQ_LIBC_STRTOL_PARSE_INTEGER_14,
 *     LLRQ_LIBC_STRTOL_PARSE_INTEGER_16}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_01}: @p parse_integer() shall set
 *   @p{*negative} and @p{*overflow} to @p false before it reads @p nptr.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_01,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_02, HLRQ_LIBC_STRTOL_PARSE_INTEGER_03,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_04}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_02}: If @p base is less than 0, equal
 *   to 1 or greater than 36, @p parse_integer() shall set @p errno to
 *   @p{EINVAL} and read no byte of @p nptr.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_01}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_03}: If @p base is 0 or from 2 to 36,
 *   @p parse_integer() shall skip the bytes of @p nptr, from the first, for
 *   which @p isspace() returns a value other than 0.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_03, HLRQ_LIBC_STRTOL_PARSE_INTEGER_04}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_04}: If @p base is 0 or from 2 to 36
 *   and the byte after the white space is @p{'-'} or @p{'+'},
 *   @p parse_integer() shall skip it and set @p{*negative} to @p true if it is
 *   @p{'-'} and to @p false if it is @p{'+'}.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_05}: If @p base is 0 and
 *   @p has_hex_prefix() returns @p true for the bytes after the sign,
 *   @p parse_integer() shall skip the two bytes of the prefix and read the
 *   digits in base 16.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_06}: If @p base is 0,
 *   @p has_hex_prefix() returns @p false for the bytes after the sign, and the
 *   first of them is @p{'0'}, @p parse_integer() shall read the digits in base
 *   8.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_07}: If @p base is 0,
 *   @p has_hex_prefix() returns @p false for the bytes after the sign, and the
 *   first of them is not @p{'0'}, @p parse_integer() shall read the digits in
 *   base 10.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_08}: If @p base is from 2 to 36,
 *   @p parse_integer() shall read the digits in base @p base.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_09}: If and only if @p base is 16 and
 *   @p has_hex_prefix() returns @p true for the bytes after the sign,
 *   @p parse_integer() shall skip the two bytes of the prefix.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_10}: If @p base is 0 or from 2 to 36,
 *   @p parse_integer() shall read the next bytes while @p digit_value() returns
 *   for each a value less than the base, the digits, and take the offset after
 *   the last digit as the end of the integer.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_03, HLRQ_LIBC_STRTOL_PARSE_INTEGER_04}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_11}: If the value read so far times
 *   the base plus the digit is less than or equal to @p{UINT64_MAX},
 *   @p parse_integer() shall take it as the value read.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_02}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_12}: If the value read so far times
 *   the base plus the digit is greater than @p{UINT64_MAX}, @p parse_integer()
 *   shall set @p{*overflow} to @p true and keep the value read as it is.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_13}: If and only if no digit is read,
 *   @p parse_integer() shall set @p{*negative} to @p false.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_01,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_04}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_14}: If and only if @p endptr is not
 *   @p NULL, @p parse_integer() shall store at @p{*endptr} the address of the
 *   byte of @p nptr at the end of the integer, @p nptr itself if no digit is
 *   read.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_01,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_02, HLRQ_LIBC_STRTOL_PARSE_INTEGER_03,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_04}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_15}: If @p{*overflow} is @p true,
 *   @p parse_integer() shall return @p{UINT64_MAX}.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 * - @llrid{LLRQ_LIBC_STRTOL_PARSE_INTEGER_16}: If @p{*overflow} is @p false,
 *   @p parse_integer() shall return the value read.
 *   @traced_from{HLRQ_LIBC_STRTOL_PARSE_INTEGER_01,
 *     HLRQ_LIBC_STRTOL_PARSE_INTEGER_02, HLRQ_LIBC_STRTOL_PARSE_INTEGER_04}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 * 2. Set @p end to @p{0U}. @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_14}
 * 3. Set @p radix to @p{10U}. @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_07}
 * 4. Set @p value to @p{0U}. @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_16}
 * 5. Set @p{*negative} to @p false. @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_01}
 * 6. Set @p{*overflow} to @p false. @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_01}
 * 7. If @p base is less than @p 0, @p base is equal to @p 1 or @p base is
 *    greater than @p 36: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_02}
 *    1. Set @p errno to @p{EINVAL}.
 * 8. Otherwise: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_03},
 *    @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_04},
 *    @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_05},
 *    @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_06},
 *    @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_07},
 *    @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_08},
 *    @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_09},
 *    @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_10},
 *    @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_11},
 *    @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_12}
 *    1. While the result of @p isspace() with the argument
 *       @p{(int)(unsigned char)nptr[i]} is not equal to @p 0:
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_03}
 *       1. Increment @p i.
 *    2. If @p{nptr[i]} is equal to @p{'-'} or @p{nptr[i]} is equal to @p{'+'}:
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_04}
 *       1. Set @p{*negative} to @p{nptr[i] == '-'}.
 *       2. Increment @p i.
 *    3. Call @p has_hex_prefix() with the argument @p{&nptr[i]}, and store the
 *       result in @p hex. @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_05},
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_06},
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_07},
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_09}
 *    4. If @p base is equal to @p 0:
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_05},
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_06},
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_07}
 *       1. If @p hex is true: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_05}
 *          1. Set @p radix to @p{16U}.
 *          2. Add @p{2U} to @p i.
 *       2. Otherwise, if @p{nptr[i]} is equal to @p{'0'}:
 *          @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_06}
 *          1. Set @p radix to @p{8U}.
 *       3. Otherwise: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_07}
 *          1. Set @p radix to @p{10U}.
 *    5. Otherwise: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_08},
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_09}
 *       1. Set @p radix to @p{(uint64_t)base}.
 *          @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_08}
 *       2. If @p base is equal to @p 16 and @p hex is true:
 *          @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_09}
 *          1. Add @p{2U} to @p i.
 *    6. Call @p digit_value() with the argument @p{nptr[i]}, and store the
 *       result in @p digit. @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_10}
 *    7. While @p digit is less than @p radix:
 *       @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_10}
 *       1. If @p value is greater than @p{(UINT64_MAX - digit) / radix}:
 *          @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_12}
 *          1. Set @p{*overflow} to @p true.
 *       2. Otherwise: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_11}
 *          1. Set @p value to @p{(value * radix) + digit}.
 *       3. Increment @p i.
 *       4. Set @p end to @p i.
 *       5. Call @p digit_value() with the argument @p{nptr[i]}, and store the
 *          result in @p digit.
 * 9. If @p end is equal to @p{0U}: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_13}
 *    1. Set @p{*negative} to @p false.
 * 10. If @p endptr is not @p NULL: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_14}
 *     1. Set @p{*endptr} to the address of @p{nptr[end]}, as @p{char *}.
 * 11. If @p{*overflow} is true: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_15}
 *     1. Return @p{UINT64_MAX}.
 * 12. Otherwise: @llrref{LLRQ_LIBC_STRTOL_PARSE_INTEGER_16}
 *     1. Return @p value.
 *
 * @calls
 * - `__errno_location()`
 * - isspace()
 * - has_hex_prefix()
 * - digit_value()
 */
static uint64_t parse_integer(const char *nptr, char **endptr, int base,
                              bool *negative, bool *overflow)
{
    size_t i = 0U;
    size_t end = 0U;
    uint64_t radix = 10U;
    uint64_t value = 0U;
    uint64_t digit;
    bool hex;

    *negative = false;
    *overflow = false;
    if ((base < 0) || (base == 1) || (base > 36)) {
        errno = EINVAL;
    } else {
        while (isspace((int) (unsigned char) nptr[i]) != 0) {
            i++;
        }
        if ((nptr[i] == '-') || (nptr[i] == '+')) {
            *negative = (nptr[i] == '-');
            i++;
        }
        hex = has_hex_prefix(&nptr[i]);
        if (base == 0) {
            if (hex) {
                radix = 16U;
                i += 2U;
            } else if (nptr[i] == '0') {
                radix = 8U;
            } else {
                radix = 10U;
            }
        } else {
            radix = (uint64_t) base;
            if ((base == 16) && hex) {
                i += 2U;
            }
        }
        digit = digit_value(nptr[i]);
        while (digit < radix) {
            if (value > ((UINT64_MAX - digit) / radix)) {
                *overflow = true;
            } else {
                value = (value * radix) + digit;
            }
            i++;
            end = i;
            digit = digit_value(nptr[i]);
        }
    }
    if (end == 0U) {
        *negative = false;
    }
    if (endptr != NULL) {
        /*
         * MISRA C:2025 Rule 11.8 deviation: the standard strto*()
         * functions return the end of the integer as a pointer to char
         * into the string they get as a pointer to const.
         */
        *endptr = (char *) &nptr[end];
    }
    if (*overflow) {
        return UINT64_MAX;
    } else {
        return value;
    }
}

/**
 * @funcname to_signed
 *
 * @description
 * Gives the signed value of an integer that parse_integer() read, in the range
 * of a signed type from -max - 1 to max, or the limit of that range, with errno
 * set to ERANGE, if it is outside it.
 *
 * @params
 * @table
 * @row{magnitude, uint64_t, [in] The absolute value of the integer.}
 * @row{negative, bool, [in] Whether the integer has the sign '-'.}
 * @row{overflow, bool, [in] Whether the absolute value is greater than
 *   UINT64_MAX.}
 * @row{max, uint64_t, [in] The largest value of the type, less than or equal to
 *   INT64_MAX.}
 * @endtable
 *
 * @return The value of the integer, -max - 1 or max.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int64_t, The value to return}
 * @row{below, uint64_t, The absolute value minus 1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_TO_SIGNED_01}: If @p overflow is @p false and the
 *   integer, @p magnitude with the sign that @p negative gives, is from
 *   @p{-max - 1} to @p max, @p to_signed() shall return it, without changing
 *   @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_TO_SIGNED_02, LLRQ_LIBC_STRTOL_TO_SIGNED_03,
 *     LLRQ_LIBC_STRTOL_TO_SIGNED_05}
 * - @hlrid{HLRQ_LIBC_STRTOL_TO_SIGNED_02}: If @p negative is @p true, and
 *   @p overflow is @p true or @p magnitude is greater than @p{max + 1},
 *   @p to_signed() shall return @p{-max - 1} and set @p errno to @p{ERANGE}.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_INTTYPES_003,
 *     SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_TO_SIGNED_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_TO_SIGNED_03}: If @p negative is @p false, and
 *   @p overflow is @p true or @p magnitude is greater than @p max,
 *   @p to_signed() shall return @p max and set @p errno to @p{ERANGE}.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_INTTYPES_003,
 *     SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_TO_SIGNED_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_TO_SIGNED_01}: If @p negative is @p true, and
 *   @p overflow is @p true or @p magnitude is greater than @p{max + 1},
 *   @p to_signed() shall set @p errno to @p{ERANGE} and return @p{-max - 1}.
 *   @traced_from{HLRQ_LIBC_STRTOL_TO_SIGNED_02}
 * - @llrid{LLRQ_LIBC_STRTOL_TO_SIGNED_02}: If @p negative is @p true,
 *   @p overflow is @p false and @p magnitude is 0, @p to_signed() shall return
 *   0.
 *   @traced_from{HLRQ_LIBC_STRTOL_TO_SIGNED_01}
 * - @llrid{LLRQ_LIBC_STRTOL_TO_SIGNED_03}: If @p negative is @p true,
 *   @p overflow is @p false and @p magnitude is from 1 to @p{max + 1},
 *   @p to_signed() shall return the negation of @p magnitude, computed as
 *   @p{-(magnitude - 1) - 1}.
 *   @traced_from{HLRQ_LIBC_STRTOL_TO_SIGNED_01}
 * - @llrid{LLRQ_LIBC_STRTOL_TO_SIGNED_04}: If @p negative is @p false, and
 *   @p overflow is @p true or @p magnitude is greater than @p max,
 *   @p to_signed() shall set @p errno to @p{ERANGE} and return @p max.
 *   @traced_from{HLRQ_LIBC_STRTOL_TO_SIGNED_03}
 * - @llrid{LLRQ_LIBC_STRTOL_TO_SIGNED_05}: If @p negative is @p false,
 *   @p overflow is @p false and @p magnitude is less than or equal to @p max,
 *   @p to_signed() shall return @p magnitude.
 *   @traced_from{HLRQ_LIBC_STRTOL_TO_SIGNED_01}
 *
 * @design
 * 1. If @p negative is true: @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_01},
 *    @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_02},
 *    @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_03}
 *    1. If @p overflow is true or @p magnitude is greater than @p{max + 1U}:
 *       @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_01}
 *       1. Set @p errno to @p{ERANGE}.
 *       2. Set @p result to @p{-(int64_t)max - 1}.
 *    2. Otherwise, if @p magnitude is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_02}
 *       1. Set @p result to @p 0.
 *    3. Otherwise: @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_03}
 *       1. Set @p below to @p{magnitude - 1U}.
 *       2. Set @p result to @p{-(int64_t)below - 1}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_04},
 *    @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_05}
 *    1. If @p overflow is true or @p magnitude is greater than @p max:
 *       @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_04}
 *       1. Set @p errno to @p{ERANGE}.
 *       2. Set @p result to @p{(int64_t)max}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_05}
 *       1. Set @p result to @p{(int64_t)magnitude}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_01},
 *    @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_02},
 *    @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_03},
 *    @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_04},
 *    @llrref{LLRQ_LIBC_STRTOL_TO_SIGNED_05}
 *
 * @calls
 * - `__errno_location()`
 */
static int64_t to_signed(uint64_t magnitude, bool negative, bool overflow,
                         uint64_t max)
{
    int64_t result;
    uint64_t below;

    if (negative) {
        if (overflow || (magnitude > (max + 1U))) {
            errno = ERANGE;
            result = -(int64_t) max - 1;
        } else if (magnitude == 0U) {
            result = 0;
        } else {
            below = magnitude - 1U;
            result = -(int64_t) below - 1;
        }
    } else {
        if (overflow || (magnitude > max)) {
            errno = ERANGE;
            result = (int64_t) max;
        } else {
            result = (int64_t) magnitude;
        }
    }
    return result;
}

/**
 * @funcname to_unsigned
 *
 * @description
 * Gives the unsigned value of an integer that parse_integer() read, in the
 * range of an unsigned type from 0 to max: a negative integer is negated in
 * that type, and an absolute value greater than max gives max, with errno set
 * to ERANGE.
 *
 * @params
 * @table
 * @row{magnitude, uint64_t, [in] The absolute value of the integer.}
 * @row{negative, bool, [in] Whether the integer has the sign '-'.}
 * @row{overflow, bool, [in] Whether the absolute value is greater than
 *   UINT64_MAX.}
 * @row{max, uint64_t, [in] The largest value of the type, one less than a power
 *   of 2.}
 * @endtable
 *
 * @return The value of the integer in the type, or max.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, uint64_t, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_TO_UNSIGNED_01}: If @p overflow is @p false,
 *   @p magnitude is less than or equal to @p max and @p negative is @p false,
 *   @p to_unsigned() shall return @p magnitude, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_011, SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_TO_UNSIGNED_03}
 * - @hlrid{HLRQ_LIBC_STRTOL_TO_UNSIGNED_02}: If @p overflow is @p false,
 *   @p magnitude is less than or equal to @p max and @p negative is @p true,
 *   @p to_unsigned() shall return @p{max + 1} minus @p magnitude, modulo
 *   @p{max + 1}, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_011, SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_TO_UNSIGNED_02}
 * - @hlrid{HLRQ_LIBC_STRTOL_TO_UNSIGNED_03}: If @p overflow is @p true or
 *   @p magnitude is greater than @p max, @p to_unsigned() shall return @p max
 *   and set @p errno to @p{ERANGE}.
 *   @traced_from{SRQ_LIBC_STDLIB_011, SRQ_LIBC_INTTYPES_003,
 *     SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_TO_UNSIGNED_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_TO_UNSIGNED_01}: If @p overflow is @p true or
 *   @p magnitude is greater than @p max, @p to_unsigned() shall set @p errno to
 *   @p{ERANGE} and return @p max.
 *   @traced_from{HLRQ_LIBC_STRTOL_TO_UNSIGNED_03}
 * - @llrid{LLRQ_LIBC_STRTOL_TO_UNSIGNED_02}: If @p overflow is @p false,
 *   @p magnitude is less than or equal to @p max and @p negative is @p true,
 *   @p to_unsigned() shall return @p{(0 - magnitude) & max}.
 *   @traced_from{HLRQ_LIBC_STRTOL_TO_UNSIGNED_02}
 * - @llrid{LLRQ_LIBC_STRTOL_TO_UNSIGNED_03}: If @p overflow is @p false,
 *   @p magnitude is less than or equal to @p max and @p negative is @p false,
 *   @p to_unsigned() shall return @p magnitude.
 *   @traced_from{HLRQ_LIBC_STRTOL_TO_UNSIGNED_01}
 *
 * @design
 * 1. If @p overflow is true or @p magnitude is greater than @p max:
 *    @llrref{LLRQ_LIBC_STRTOL_TO_UNSIGNED_01}
 *    1. Set @p errno to @p{ERANGE}.
 *    2. Set @p result to @p max.
 * 2. Otherwise, if @p negative is true:
 *    @llrref{LLRQ_LIBC_STRTOL_TO_UNSIGNED_02}
 *    1. Set @p result to @p{(0U - magnitude) & max}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_STRTOL_TO_UNSIGNED_03}
 *    1. Set @p result to @p magnitude.
 * 4. Return @p result. @llrref{LLRQ_LIBC_STRTOL_TO_UNSIGNED_01},
 *    @llrref{LLRQ_LIBC_STRTOL_TO_UNSIGNED_02},
 *    @llrref{LLRQ_LIBC_STRTOL_TO_UNSIGNED_03}
 *
 * @calls
 * - `__errno_location()`
 */
static uint64_t to_unsigned(uint64_t magnitude, bool negative,
                            bool overflow, uint64_t max)
{
    uint64_t result;

    if (overflow || (magnitude > max)) {
        errno = ERANGE;
        result = max;
    } else if (negative) {
        result = (0U - magnitude) & max;
    } else {
        result = magnitude;
    }
    return result;
}

/**
 * @funcname strtol
 *
 * @description
 * Converts the integer of a base at the start of a string, after its white
 * space, to a long, and gives the end of the integer (C standard); an integer
 * out of the range of the type gives LONG_MIN or LONG_MAX, with errno set to
 * ERANGE, and a base that is not supported gives 0, with errno set to EINVAL.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the integer,
 *   or nptr if there is none, is stored, or NULL.}
 * @row{base, int, [in] The base: 0 or 2 to 36.}
 * @endtable
 *
 * @return The value of the integer, LONG_MIN or LONG_MAX if it is out of range,
 * or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{negative, bool, Whether the integer has the sign '-'}
 * @row{overflow, bool, Whether its absolute value is greater than UINT64_MAX}
 * @row{magnitude, uint64_t, Its absolute value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOL_01}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   (an optional @p{'+'} or @p{'-'}, then, for base 16, an optional @p{0x} or
 *   @p{0X} before a hexadecimal digit, then the digits and letters whose values
 *   are less than the base; for base 0, the base is 16 after @p{0x} or @p{0X}
 *   before a hexadecimal digit, 8 after another leading @p{'0'} and 10 if not)
 *   from @p{LONG_MIN} to @p{LONG_MAX}, @p strtol() shall return its value and
 *   store at @p{*endptr}, if @p endptr is not @p NULL, the address of the byte
 *   after the integer, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_010}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOL_02}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   greater than @p{LONG_MAX}, @p strtol() shall return @p{LONG_MAX}, set
 *   @p errno to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not
 *   @p NULL, the address of the byte after the integer.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOL_03}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   less than @p{LONG_MIN}, @p strtol() shall return @p{LONG_MIN}, set @p errno
 *   to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not @p NULL, the
 *   address of the byte after the integer.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOL_04}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds no integer of that base after its leading white-space bytes,
 *   @p strtol() shall return 0 and store @p nptr at @p{*endptr} if @p endptr is
 *   not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_010}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOL_05}: If @p base is less than 0, equal to 1
 *   or greater than 36, @p strtol() shall return 0, set @p errno to @p{EINVAL},
 *   and store @p nptr at @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_STRTOL_01}: @p strtol() shall call
 *   @p parse_integer() once with @p nptr, @p endptr, @p base and the addresses
 *   of @p negative and @p overflow, then @p to_signed() once with the result of
 *   @p parse_integer(), @p negative, @p overflow and @p{LONG_MAX}, and return
 *   the result of @p to_signed() converted to @p{long}.
 *   @traced_from{HLRQ_LIBC_STRTOL_STRTOL_01, HLRQ_LIBC_STRTOL_STRTOL_02,
 *     HLRQ_LIBC_STRTOL_STRTOL_03, HLRQ_LIBC_STRTOL_STRTOL_04,
 *     HLRQ_LIBC_STRTOL_STRTOL_05}
 *
 * @design
 * 1. Set @p negative to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOL_01}
 * 2. Set @p overflow to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOL_01}
 * 3. Call @p parse_integer() with the arguments @p nptr, @p endptr, @p base,
 *    @p{&negative} and @p{&overflow}, and store the result in @p magnitude.
 *    @llrref{LLRQ_LIBC_STRTOL_STRTOL_01}
 * 4. Call @p to_signed() with the arguments @p magnitude, @p negative,
 *    @p overflow and @p{(uint64_t)LONG_MAX}, and return its result, as
 *    @p{long}. @llrref{LLRQ_LIBC_STRTOL_STRTOL_01}
 *
 * @calls
 * - parse_integer()
 * - to_signed()
 */
long strtol(const char *nptr, char **endptr, int base)
{
    bool negative = false;
    bool overflow = false;
    uint64_t magnitude = parse_integer(nptr, endptr, base, &negative,
                                       &overflow);

    return (long) to_signed(magnitude, negative, overflow,
                            (uint64_t) LONG_MAX);
}

/**
 * @funcname strtoll
 *
 * @description
 * Converts the integer of a base at the start of a string, after its white
 * space, to a long long, and gives the end of the integer (C standard); an
 * integer out of the range of the type gives LLONG_MIN or LLONG_MAX, with errno
 * set to ERANGE, and a base that is not supported gives 0, with errno set to
 * EINVAL.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the integer,
 *   or nptr if there is none, is stored, or NULL.}
 * @row{base, int, [in] The base: 0 or 2 to 36.}
 * @endtable
 *
 * @return The value of the integer, LLONG_MIN or LLONG_MAX if it is out of
 * range, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{negative, bool, Whether the integer has the sign '-'}
 * @row{overflow, bool, Whether its absolute value is greater than UINT64_MAX}
 * @row{magnitude, uint64_t, Its absolute value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOLL_01}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   (an optional @p{'+'} or @p{'-'}, then, for base 16, an optional @p{0x} or
 *   @p{0X} before a hexadecimal digit, then the digits and letters whose values
 *   are less than the base; for base 0, the base is 16 after @p{0x} or @p{0X}
 *   before a hexadecimal digit, 8 after another leading @p{'0'} and 10 if not)
 *   from @p{LLONG_MIN} to @p{LLONG_MAX}, @p strtoll() shall return its value
 *   and store at @p{*endptr}, if @p endptr is not @p NULL, the address of the
 *   byte after the integer, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_010}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOLL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOLL_02}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   greater than @p{LLONG_MAX}, @p strtoll() shall return @p{LLONG_MAX}, set
 *   @p errno to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not
 *   @p NULL, the address of the byte after the integer.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOLL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOLL_03}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   less than @p{LLONG_MIN}, @p strtoll() shall return @p{LLONG_MIN}, set
 *   @p errno to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not
 *   @p NULL, the address of the byte after the integer.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOLL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOLL_04}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds no integer of that base after its leading white-space bytes,
 *   @p strtoll() shall return 0 and store @p nptr at @p{*endptr} if @p endptr
 *   is not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_010}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOLL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOLL_05}: If @p base is less than 0, equal to 1
 *   or greater than 36, @p strtoll() shall return 0, set @p errno to
 *   @p{EINVAL}, and store @p nptr at @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOLL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_STRTOLL_01}: @p strtoll() shall call
 *   @p parse_integer() once with @p nptr, @p endptr, @p base and the addresses
 *   of @p negative and @p overflow, then @p to_signed() once with the result of
 *   @p parse_integer(), @p negative, @p overflow and @p{LLONG_MAX}, and return
 *   the result of @p to_signed() converted to @p{long long}.
 *   @traced_from{HLRQ_LIBC_STRTOL_STRTOLL_01, HLRQ_LIBC_STRTOL_STRTOLL_02,
 *     HLRQ_LIBC_STRTOL_STRTOLL_03, HLRQ_LIBC_STRTOL_STRTOLL_04,
 *     HLRQ_LIBC_STRTOL_STRTOLL_05}
 *
 * @design
 * 1. Set @p negative to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOLL_01}
 * 2. Set @p overflow to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOLL_01}
 * 3. Call @p parse_integer() with the arguments @p nptr, @p endptr, @p base,
 *    @p{&negative} and @p{&overflow}, and store the result in @p magnitude.
 *    @llrref{LLRQ_LIBC_STRTOL_STRTOLL_01}
 * 4. Call @p to_signed() with the arguments @p magnitude, @p negative,
 *    @p overflow and @p{(uint64_t)LLONG_MAX}, and return its result, as
 *    @p{long long}. @llrref{LLRQ_LIBC_STRTOL_STRTOLL_01}
 *
 * @calls
 * - parse_integer()
 * - to_signed()
 */
long long strtoll(const char *nptr, char **endptr, int base)
{
    bool negative = false;
    bool overflow = false;
    uint64_t magnitude = parse_integer(nptr, endptr, base, &negative,
                                       &overflow);

    return (long long) to_signed(magnitude, negative, overflow,
                                 (uint64_t) LLONG_MAX);
}

/**
 * @funcname strtoul
 *
 * @description
 * Converts the integer of a base at the start of a string, after its white
 * space, to an unsigned long, and gives the end of the integer (C standard); a
 * negative integer is negated in the type, an absolute value out of its range
 * gives ULONG_MAX, with errno set to ERANGE, and a base that is not supported
 * gives 0, with errno set to EINVAL.
 *
 * @params
 * @table
 * @row{str, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the integer,
 *   or str if there is none, is stored, or NULL.}
 * @row{base, int, [in] The base: 0 or 2 to 36.}
 * @endtable
 *
 * @return The value of the integer in the type, ULONG_MAX if it is out of
 * range, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{negative, bool, Whether the integer has the sign '-'}
 * @row{overflow, bool, Whether its absolute value is greater than UINT64_MAX}
 * @row{magnitude, uint64_t, Its absolute value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUL_01}: If @p base is 0 or from 2 to 36 and
 *   @p str holds, after its leading white-space bytes, an integer of that base
 *   (an optional @p{'+'} or @p{'-'}, then, for base 16, an optional @p{0x} or
 *   @p{0X} before a hexadecimal digit, then the digits and letters whose values
 *   are less than the base; for base 0, the base is 16 after @p{0x} or @p{0X}
 *   before a hexadecimal digit, 8 after another leading @p{'0'} and 10 if not)
 *   without the sign @p{'-'}, whose value is less than or equal to
 *   @p{ULONG_MAX}, @p strtoul() shall return its value and store at
 *   @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after the
 *   integer, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_011}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUL_02}: If @p base is 0 or from 2 to 36 and
 *   @p str holds, after its leading white-space bytes, an integer of that base
 *   with the sign @p{'-'}, whose absolute value is less than or equal to
 *   @p{ULONG_MAX}, @p strtoul() shall return @p{ULONG_MAX} plus 1 minus that
 *   absolute value, modulo @p{ULONG_MAX} plus 1, and store at @p{*endptr}, if
 *   @p endptr is not @p NULL, the address of the byte after the integer,
 *   without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_011}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUL_03}: If @p base is 0 or from 2 to 36 and
 *   @p str holds, after its leading white-space bytes, an integer of that base
 *   whose absolute value is greater than @p{ULONG_MAX}, @p strtoul() shall
 *   return @p{ULONG_MAX}, set @p errno to @p{ERANGE}, and store at @p{*endptr},
 *   if @p endptr is not @p NULL, the address of the byte after the integer.
 *   @traced_from{SRQ_LIBC_STDLIB_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUL_04}: If @p base is 0 or from 2 to 36 and
 *   @p str holds no integer of that base after its leading white-space bytes,
 *   @p strtoul() shall return 0 and store @p str at @p{*endptr} if @p endptr is
 *   not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_011}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUL_05}: If @p base is less than 0, equal to 1
 *   or greater than 36, @p strtoul() shall return 0, set @p errno to
 *   @p{EINVAL}, and store @p str at @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_STRTOUL_01}: @p strtoul() shall call
 *   @p parse_integer() once with @p str, @p endptr, @p base and the addresses
 *   of @p negative and @p overflow, then @p to_unsigned() once with the result
 *   of @p parse_integer(), @p negative, @p overflow and @p{ULONG_MAX}, and
 *   return the result of @p to_unsigned() converted to @p{unsigned long}.
 *   @traced_from{HLRQ_LIBC_STRTOL_STRTOUL_01, HLRQ_LIBC_STRTOL_STRTOUL_02,
 *     HLRQ_LIBC_STRTOL_STRTOUL_03, HLRQ_LIBC_STRTOL_STRTOUL_04,
 *     HLRQ_LIBC_STRTOL_STRTOUL_05}
 *
 * @design
 * 1. Set @p negative to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOUL_01}
 * 2. Set @p overflow to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOUL_01}
 * 3. Call @p parse_integer() with the arguments @p str, @p endptr, @p base,
 *    @p{&negative} and @p{&overflow}, and store the result in @p magnitude.
 *    @llrref{LLRQ_LIBC_STRTOL_STRTOUL_01}
 * 4. Call @p to_unsigned() with the arguments @p magnitude, @p negative,
 *    @p overflow and @p{(uint64_t)ULONG_MAX}, and return its result, as
 *    @p{unsigned long}. @llrref{LLRQ_LIBC_STRTOL_STRTOUL_01}
 *
 * @calls
 * - parse_integer()
 * - to_unsigned()
 */
unsigned long strtoul(const char *str, char **endptr, int base)
{
    bool negative = false;
    bool overflow = false;
    uint64_t magnitude = parse_integer(str, endptr, base, &negative,
                                       &overflow);

    return (unsigned long) to_unsigned(magnitude, negative, overflow,
                                       (uint64_t) ULONG_MAX);
}

/**
 * @funcname strtoull
 *
 * @description
 * Converts the integer of a base at the start of a string, after its white
 * space, to an unsigned long long, and gives the end of the integer (C
 * standard); a negative integer is negated in the type, an absolute value out
 * of its range gives ULLONG_MAX, with errno set to ERANGE, and a base that is
 * not supported gives 0, with errno set to EINVAL.
 *
 * @params
 * @table
 * @row{str, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the integer,
 *   or str if there is none, is stored, or NULL.}
 * @row{base, int, [in] The base: 0 or 2 to 36.}
 * @endtable
 *
 * @return The value of the integer in the type, ULLONG_MAX if it is out of
 * range, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{negative, bool, Whether the integer has the sign '-'}
 * @row{overflow, bool, Whether its absolute value is greater than UINT64_MAX}
 * @row{magnitude, uint64_t, Its absolute value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOULL_01}: If @p base is 0 or from 2 to 36 and
 *   @p str holds, after its leading white-space bytes, an integer of that base
 *   (an optional @p{'+'} or @p{'-'}, then, for base 16, an optional @p{0x} or
 *   @p{0X} before a hexadecimal digit, then the digits and letters whose values
 *   are less than the base; for base 0, the base is 16 after @p{0x} or @p{0X}
 *   before a hexadecimal digit, 8 after another leading @p{'0'} and 10 if not)
 *   without the sign @p{'-'}, whose value is less than or equal to
 *   @p{ULLONG_MAX}, @p strtoull() shall return its value and store at
 *   @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after the
 *   integer, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_011}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOULL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOULL_02}: If @p base is 0 or from 2 to 36 and
 *   @p str holds, after its leading white-space bytes, an integer of that base
 *   with the sign @p{'-'}, whose absolute value is less than or equal to
 *   @p{ULLONG_MAX}, @p strtoull() shall return @p{ULLONG_MAX} plus 1 minus that
 *   absolute value, modulo @p{ULLONG_MAX} plus 1, and store at @p{*endptr}, if
 *   @p endptr is not @p NULL, the address of the byte after the integer,
 *   without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_011}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOULL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOULL_03}: If @p base is 0 or from 2 to 36 and
 *   @p str holds, after its leading white-space bytes, an integer of that base
 *   whose absolute value is greater than @p{ULLONG_MAX}, @p strtoull() shall
 *   return @p{ULLONG_MAX}, set @p errno to @p{ERANGE}, and store at
 *   @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after the
 *   integer.
 *   @traced_from{SRQ_LIBC_STDLIB_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOULL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOULL_04}: If @p base is 0 or from 2 to 36 and
 *   @p str holds no integer of that base after its leading white-space bytes,
 *   @p strtoull() shall return 0 and store @p str at @p{*endptr} if @p endptr
 *   is not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_011}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOULL_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOULL_05}: If @p base is less than 0, equal to 1
 *   or greater than 36, @p strtoull() shall return 0, set @p errno to
 *   @p{EINVAL}, and store @p str at @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOULL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_STRTOULL_01}: @p strtoull() shall call
 *   @p parse_integer() once with @p str, @p endptr, @p base and the addresses
 *   of @p negative and @p overflow, then @p to_unsigned() once with the result
 *   of @p parse_integer(), @p negative, @p overflow and @p{ULLONG_MAX}, and
 *   return the result of @p to_unsigned() converted to @p{unsigned long long}.
 *   @traced_from{HLRQ_LIBC_STRTOL_STRTOULL_01, HLRQ_LIBC_STRTOL_STRTOULL_02,
 *     HLRQ_LIBC_STRTOL_STRTOULL_03, HLRQ_LIBC_STRTOL_STRTOULL_04,
 *     HLRQ_LIBC_STRTOL_STRTOULL_05}
 *
 * @design
 * 1. Set @p negative to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOULL_01}
 * 2. Set @p overflow to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOULL_01}
 * 3. Call @p parse_integer() with the arguments @p str, @p endptr, @p base,
 *    @p{&negative} and @p{&overflow}, and store the result in @p magnitude.
 *    @llrref{LLRQ_LIBC_STRTOL_STRTOULL_01}
 * 4. Call @p to_unsigned() with the arguments @p magnitude, @p negative,
 *    @p overflow and @p{(uint64_t)ULLONG_MAX}, and return its result, as
 *    @p{unsigned long long}. @llrref{LLRQ_LIBC_STRTOL_STRTOULL_01}
 *
 * @calls
 * - parse_integer()
 * - to_unsigned()
 */
unsigned long long strtoull(const char *str, char **endptr, int base)
{
    bool negative = false;
    bool overflow = false;
    uint64_t magnitude = parse_integer(str, endptr, base, &negative,
                                       &overflow);

    return (unsigned long long) to_unsigned(magnitude, negative, overflow,
                                            (uint64_t) ULLONG_MAX);
}

/**
 * @funcname strtoimax
 *
 * @description
 * Converts the integer of a base at the start of a string, after its white
 * space, to a intmax_t, and gives the end of the integer (C standard); an
 * integer out of the range of the type gives INTMAX_MIN or INTMAX_MAX, with
 * errno set to ERANGE, and a base that is not supported gives 0, with errno set
 * to EINVAL.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the integer,
 *   or nptr if there is none, is stored, or NULL.}
 * @row{base, int, [in] The base: 0 or 2 to 36.}
 * @endtable
 *
 * @return The value of the integer, INTMAX_MIN or INTMAX_MAX if it is out of
 * range, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{negative, bool, Whether the integer has the sign '-'}
 * @row{overflow, bool, Whether its absolute value is greater than UINT64_MAX}
 * @row{magnitude, uint64_t, Its absolute value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOIMAX_01}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   (an optional @p{'+'} or @p{'-'}, then, for base 16, an optional @p{0x} or
 *   @p{0X} before a hexadecimal digit, then the digits and letters whose values
 *   are less than the base; for base 0, the base is 16 after @p{0x} or @p{0X}
 *   before a hexadecimal digit, 8 after another leading @p{'0'} and 10 if not)
 *   from @p{INTMAX_MIN} to @p{INTMAX_MAX}, @p strtoimax() shall return its
 *   value and store at @p{*endptr}, if @p endptr is not @p NULL, the address of
 *   the byte after the integer, without changing @p errno.
 *   @traced_from{SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOIMAX_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOIMAX_02}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   greater than @p{INTMAX_MAX}, @p strtoimax() shall return @p{INTMAX_MAX},
 *   set @p errno to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not
 *   @p NULL, the address of the byte after the integer.
 *   @traced_from{SRQ_LIBC_INTTYPES_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOIMAX_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOIMAX_03}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   less than @p{INTMAX_MIN}, @p strtoimax() shall return @p{INTMAX_MIN}, set
 *   @p errno to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not
 *   @p NULL, the address of the byte after the integer.
 *   @traced_from{SRQ_LIBC_INTTYPES_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOIMAX_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOIMAX_04}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds no integer of that base after its leading white-space bytes,
 *   @p strtoimax() shall return 0 and store @p nptr at @p{*endptr} if @p endptr
 *   is not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOIMAX_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOIMAX_05}: If @p base is less than 0, equal to
 *   1 or greater than 36, @p strtoimax() shall return 0, set @p errno to
 *   @p{EINVAL}, and store @p nptr at @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_INTTYPES_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOIMAX_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_STRTOIMAX_01}: @p strtoimax() shall call
 *   @p parse_integer() once with @p nptr, @p endptr, @p base and the addresses
 *   of @p negative and @p overflow, then @p to_signed() once with the result of
 *   @p parse_integer(), @p negative, @p overflow and @p{INTMAX_MAX}, and return
 *   the result of @p to_signed() converted to @p{intmax_t}.
 *   @traced_from{HLRQ_LIBC_STRTOL_STRTOIMAX_01, HLRQ_LIBC_STRTOL_STRTOIMAX_02,
 *     HLRQ_LIBC_STRTOL_STRTOIMAX_03, HLRQ_LIBC_STRTOL_STRTOIMAX_04,
 *     HLRQ_LIBC_STRTOL_STRTOIMAX_05}
 *
 * @design
 * 1. Set @p negative to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOIMAX_01}
 * 2. Set @p overflow to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOIMAX_01}
 * 3. Call @p parse_integer() with the arguments @p nptr, @p endptr, @p base,
 *    @p{&negative} and @p{&overflow}, and store the result in @p magnitude.
 *    @llrref{LLRQ_LIBC_STRTOL_STRTOIMAX_01}
 * 4. Call @p to_signed() with the arguments @p magnitude, @p negative,
 *    @p overflow and @p{(uint64_t)INTMAX_MAX}, and return its result, as
 *    @p{intmax_t}. @llrref{LLRQ_LIBC_STRTOL_STRTOIMAX_01}
 *
 * @calls
 * - parse_integer()
 * - to_signed()
 */
intmax_t strtoimax(const char *nptr, char **endptr, int base)
{
    bool negative = false;
    bool overflow = false;
    uint64_t magnitude = parse_integer(nptr, endptr, base, &negative,
                                       &overflow);

    return (intmax_t) to_signed(magnitude, negative, overflow,
                                (uint64_t) INTMAX_MAX);
}

/**
 * @funcname strtoumax
 *
 * @description
 * Converts the integer of a base at the start of a string, after its white
 * space, to an uintmax_t, and gives the end of the integer (C standard); a
 * negative integer is negated in the type, an absolute value out of its range
 * gives UINTMAX_MAX, with errno set to ERANGE, and a base that is not supported
 * gives 0, with errno set to EINVAL.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the integer,
 *   or nptr if there is none, is stored, or NULL.}
 * @row{base, int, [in] The base: 0 or 2 to 36.}
 * @endtable
 *
 * @return The value of the integer in the type, UINTMAX_MAX if it is out of
 * range, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{negative, bool, Whether the integer has the sign '-'}
 * @row{overflow, bool, Whether its absolute value is greater than UINT64_MAX}
 * @row{magnitude, uint64_t, Its absolute value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUMAX_01}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   (an optional @p{'+'} or @p{'-'}, then, for base 16, an optional @p{0x} or
 *   @p{0X} before a hexadecimal digit, then the digits and letters whose values
 *   are less than the base; for base 0, the base is 16 after @p{0x} or @p{0X}
 *   before a hexadecimal digit, 8 after another leading @p{'0'} and 10 if not)
 *   without the sign @p{'-'}, whose value is less than or equal to
 *   @p{UINTMAX_MAX}, @p strtoumax() shall return its value and store at
 *   @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after the
 *   integer, without changing @p errno.
 *   @traced_from{SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUMAX_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUMAX_02}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   with the sign @p{'-'}, whose absolute value is less than or equal to
 *   @p{UINTMAX_MAX}, @p strtoumax() shall return @p{UINTMAX_MAX} plus 1 minus
 *   that absolute value, modulo @p{UINTMAX_MAX} plus 1, and store at
 *   @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after the
 *   integer, without changing @p errno.
 *   @traced_from{SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUMAX_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUMAX_03}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds, after its leading white-space bytes, an integer of that base
 *   whose absolute value is greater than @p{UINTMAX_MAX}, @p strtoumax() shall
 *   return @p{UINTMAX_MAX}, set @p errno to @p{ERANGE}, and store at
 *   @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after the
 *   integer.
 *   @traced_from{SRQ_LIBC_INTTYPES_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUMAX_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUMAX_04}: If @p base is 0 or from 2 to 36 and
 *   @p nptr holds no integer of that base after its leading white-space bytes,
 *   @p strtoumax() shall return 0 and store @p nptr at @p{*endptr} if @p endptr
 *   is not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_INTTYPES_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUMAX_01}
 * - @hlrid{HLRQ_LIBC_STRTOL_STRTOUMAX_05}: If @p base is less than 0, equal to
 *   1 or greater than 36, @p strtoumax() shall return 0, set @p errno to
 *   @p{EINVAL}, and store @p nptr at @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_INTTYPES_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOL_STRTOUMAX_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOL_STRTOUMAX_01}: @p strtoumax() shall call
 *   @p parse_integer() once with @p nptr, @p endptr, @p base and the addresses
 *   of @p negative and @p overflow, then @p to_unsigned() once with the result
 *   of @p parse_integer(), @p negative, @p overflow and @p{UINTMAX_MAX}, and
 *   return the result of @p to_unsigned() converted to @p{uintmax_t}.
 *   @traced_from{HLRQ_LIBC_STRTOL_STRTOUMAX_01, HLRQ_LIBC_STRTOL_STRTOUMAX_02,
 *     HLRQ_LIBC_STRTOL_STRTOUMAX_03, HLRQ_LIBC_STRTOL_STRTOUMAX_04,
 *     HLRQ_LIBC_STRTOL_STRTOUMAX_05}
 *
 * @design
 * 1. Set @p negative to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOUMAX_01}
 * 2. Set @p overflow to @p false. @llrref{LLRQ_LIBC_STRTOL_STRTOUMAX_01}
 * 3. Call @p parse_integer() with the arguments @p nptr, @p endptr, @p base,
 *    @p{&negative} and @p{&overflow}, and store the result in @p magnitude.
 *    @llrref{LLRQ_LIBC_STRTOL_STRTOUMAX_01}
 * 4. Call @p to_unsigned() with the arguments @p magnitude, @p negative,
 *    @p overflow and @p{(uint64_t)UINTMAX_MAX}, and return its result, as
 *    @p{uintmax_t}. @llrref{LLRQ_LIBC_STRTOL_STRTOUMAX_01}
 *
 * @calls
 * - parse_integer()
 * - to_unsigned()
 */
uintmax_t strtoumax(const char *nptr, char **endptr, int base)
{
    bool negative = false;
    bool overflow = false;
    uint64_t magnitude = parse_integer(nptr, endptr, base, &negative,
                                       &overflow);

    return (uintmax_t) to_unsigned(magnitude, negative, overflow,
                                   (uint64_t) UINTMAX_MAX);
}
