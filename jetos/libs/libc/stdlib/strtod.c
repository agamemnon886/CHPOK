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
 * Modified by Kirill Brazhnikov, 2026-12-16: the conversions round in the
 * current rounding direction; a value that overflows when the direction is
 * toward zero gives the largest finite value of its sign, and one below the
 * range of the decimal points gives the least subnormal value when the
 * direction is away from zero.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * strtod(), strtof() and strtold() of libc: the conversion of the
 * number at the start of a string to a floating type, decimal or hexadecimal,
 * an infinity or a NaN, correctly rounded in the current rounding direction,
 * with the exact decimal numbers of decimal.c.
 */

/**
 * @file
 * strtod(), strtof() and strtold() of libc.
 */

#include <stdlib.h>
#include <errno.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include "decimal.h"

/*
 * MISRA C:2025 Rule 21.3, Rule 11.5 and Rule 19.2 deviation (this file):
 * strtold() takes the digits of a decimal number, too many for the
 * stack, from malloc(), as a pointer to uint8_t; the functions make the
 * value of a floating type from its bytes through the union
 * float_bytes_t.
 */

/*
 * MISRA C:2025 Rule 8.9 deviation: the formats of the three floating types
 * are defined together, the one of long double for each architecture.
 */

/* IEEE 754 binary32. */
static const float_format_t float_format = {
    23U, 23U, 8U, 255U, -127, 39, -46
};

/* IEEE 754 binary64. */
static const float_format_t double_format = {
    52U, 52U, 11U, 2047U, -1023, 310, -330
};

#if __LDBL_MANT_DIG__ == 64
/* The x87 extended format of x86_64, its first bit explicit. */
static const float_format_t long_double_format = {
    63U, 64U, 15U, 32767U, -16383, 4933, -4960
};
#else
/* IEEE 754 binary128, of arm64. */
static const float_format_t long_double_format = {
    112U, 112U, 15U, 32767U, -16383, 4933, -4970
};
#endif

/**
 * @funcname is_digit
 *
 * @description
 * Tells whether a byte is a digit of a decimal number, or of a hexadecimal
 * number if hex is true, as isdigit() and isxdigit() do.
 *
 * @params
 * @table
 * @row{c, char, [in] The byte.}
 * @row{hex, bool, [in] Whether the number is hexadecimal.}
 * @endtable
 *
 * @return true if c is a digit, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The result of isdigit() or isxdigit()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_IS_DIGIT_01}: If @p hex is @p false and @p c is a
 *   decimal digit, @p{'0'} to @p{'9'}, or @p hex is @p true and @p c is a
 *   hexadecimal digit, @p{'0'} to @p{'9'}, @p{'a'} to @p{'f'} or @p{'A'} to
 *   @p{'F'}, @p is_digit() shall return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_IS_DIGIT_01, LLRQ_LIBC_STRTOD_IS_DIGIT_02,
 *     LLRQ_LIBC_STRTOD_IS_DIGIT_03}
 * - @hlrid{HLRQ_LIBC_STRTOD_IS_DIGIT_02}: If @p hex is @p false and @p c is not
 *   a decimal digit, or @p hex is @p true and @p c is not a hexadecimal digit,
 *   @p is_digit() shall return @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_IS_DIGIT_01, LLRQ_LIBC_STRTOD_IS_DIGIT_02,
 *     LLRQ_LIBC_STRTOD_IS_DIGIT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_IS_DIGIT_01}: If @p hex is @p true, @p is_digit()
 *   shall call @p isxdigit() once with @p c converted to @p{unsigned char}.
 *   @traced_from{HLRQ_LIBC_STRTOD_IS_DIGIT_01, HLRQ_LIBC_STRTOD_IS_DIGIT_02}
 * - @llrid{LLRQ_LIBC_STRTOD_IS_DIGIT_02}: If @p hex is @p false, @p is_digit()
 *   shall call @p isdigit() once with @p c converted to @p{unsigned char}.
 *   @traced_from{HLRQ_LIBC_STRTOD_IS_DIGIT_01, HLRQ_LIBC_STRTOD_IS_DIGIT_02}
 * - @llrid{LLRQ_LIBC_STRTOD_IS_DIGIT_03}: If the result of that call is not 0,
 *   @p is_digit() shall return @p true.
 *   @traced_from{HLRQ_LIBC_STRTOD_IS_DIGIT_01}
 * - @llrid{LLRQ_LIBC_STRTOD_IS_DIGIT_04}: If the result of that call is 0,
 *   @p is_digit() shall return @p false.
 *   @traced_from{HLRQ_LIBC_STRTOD_IS_DIGIT_02}
 *
 * @design
 * 1. If @p hex is true: @llrref{LLRQ_LIBC_STRTOD_IS_DIGIT_01}
 *    1. Call @p isxdigit() with the argument @p{(int)(unsigned char)c}, and
 *       store the result in @p result.
 * 2. Otherwise: @llrref{LLRQ_LIBC_STRTOD_IS_DIGIT_02}
 *    1. Call @p isdigit() with the argument @p{(int)(unsigned char)c}, and
 *       store the result in @p result.
 * 3. Return @p{result != 0}. @llrref{LLRQ_LIBC_STRTOD_IS_DIGIT_03},
 *    @llrref{LLRQ_LIBC_STRTOD_IS_DIGIT_04}
 *
 * @calls
 * - isxdigit()
 * - isdigit()
 */
static bool is_digit(char c, bool hex)
{
    int result;

    if (hex) {
        result = isxdigit((int) (unsigned char) c);
    } else {
        result = isdigit((int) (unsigned char) c);
    }
    return result != 0;
}

/**
 * @funcname hex_digit
 *
 * @description
 * Gives the value of a decimal or hexadecimal digit.
 *
 * @params
 * @table
 * @row{c, char, [in] The digit: @p{'0'} to @p{'9'}, @p{'a'} to @p{'f'} or
 *   @p{'A'} to @p{'F'}.}
 * @endtable
 *
 * @return The value of the digit, 0 to 15.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint64_t, The value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_HEX_DIGIT_01}: If @p c is @p{'0'} to @p{'9'},
 *   @p hex_digit() shall return its value, 0 to 9.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_HEX_DIGIT_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_HEX_DIGIT_02}: If @p c is @p{'a'} to @p{'f'},
 *   @p hex_digit() shall return its value, 10 to 15.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_HEX_DIGIT_02}
 * - @hlrid{HLRQ_LIBC_STRTOD_HEX_DIGIT_03}: If @p c is @p{'A'} to @p{'F'},
 *   @p hex_digit() shall return its value, 10 to 15.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_HEX_DIGIT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_HEX_DIGIT_01}: If @p c is greater than or equal to
 *   @p{'0'} and less than or equal to @p{'9'}, @p hex_digit() shall return @p c
 *   minus @p{'0'}.
 *   @traced_from{HLRQ_LIBC_STRTOD_HEX_DIGIT_01}
 * - @llrid{LLRQ_LIBC_STRTOD_HEX_DIGIT_02}: If @p c is not from @p{'0'} to
 *   @p{'9'}, and is greater than or equal to @p{'a'} and less than or equal to
 *   @p{'f'}, @p hex_digit() shall return @p c minus @p{'a'}, plus 10.
 *   @traced_from{HLRQ_LIBC_STRTOD_HEX_DIGIT_02}
 * - @llrid{LLRQ_LIBC_STRTOD_HEX_DIGIT_03}: If @p c is neither from @p{'0'} to
 *   @p{'9'} nor from @p{'a'} to @p{'f'}, @p hex_digit() shall return @p c minus
 *   @p{'A'}, plus 10.
 *   @traced_from{HLRQ_LIBC_STRTOD_HEX_DIGIT_03}
 *
 * @design
 * 1. If @p c is greater than or equal to @p{'0'} and @p c is less than or equal
 *    to @p{'9'}: @llrref{LLRQ_LIBC_STRTOD_HEX_DIGIT_01}
 *    1. Set @p value to @p{(uint64_t)c - (uint64_t)'0'}.
 * 2. Otherwise, if @p c is greater than or equal to @p{'a'} and @p c is less
 *    than or equal to @p{'f'}: @llrref{LLRQ_LIBC_STRTOD_HEX_DIGIT_02}
 *    1. Set @p value to @p{((uint64_t)c - (uint64_t)'a') + 10U}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_STRTOD_HEX_DIGIT_03}
 *    1. Set @p value to @p{((uint64_t)c - (uint64_t)'A') + 10U}.
 * 4. Return @p value. @llrref{LLRQ_LIBC_STRTOD_HEX_DIGIT_01},
 *    @llrref{LLRQ_LIBC_STRTOD_HEX_DIGIT_02},
 *    @llrref{LLRQ_LIBC_STRTOD_HEX_DIGIT_03}
 *
 * @calls
 * None.
 */
static uint64_t hex_digit(char c)
{
    uint64_t value;

    if ((c >= '0') && (c <= '9')) {
        value = (uint64_t) c - (uint64_t) '0';
    } else if ((c >= 'a') && (c <= 'f')) {
        value = ((uint64_t) c - (uint64_t) 'a') + 10U;
    } else {
        value = ((uint64_t) c - (uint64_t) 'A') + 10U;
    }
    return value;
}

/**
 * @funcname match_word
 *
 * @description
 * Tells whether a string starts with a word, whatever the case of its letters:
 * the words INF, INFINITY and NAN of strtod().
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @row{word, const char *, [in] The word, in lower case.}
 * @endtable
 *
 * @return The length of the word if s starts with it, 0 if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next letter}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_MATCH_WORD_01}: If the bytes of @p s, converted to
 *   lower case by @p tolower(), start with the letters of @p word,
 *   @p match_word() shall return the length of @p word.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_MATCH_WORD_01, LLRQ_LIBC_STRTOD_MATCH_WORD_02}
 * - @hlrid{HLRQ_LIBC_STRTOD_MATCH_WORD_02}: If the bytes of @p s, converted to
 *   lower case by @p tolower(), do not start with the letters of @p word,
 *   @p match_word() shall return 0.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_MATCH_WORD_01, LLRQ_LIBC_STRTOD_MATCH_WORD_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_MATCH_WORD_01}: @p match_word() shall compare the
 *   bytes of @p word, from the first to the one before its end, with the
 *   results of @p tolower() for the bytes of @p s at the same index, converted
 *   to @p{unsigned char}, and stop at the first one that differs.
 *   @traced_from{HLRQ_LIBC_STRTOD_MATCH_WORD_01,
 *     HLRQ_LIBC_STRTOD_MATCH_WORD_02}
 * - @llrid{LLRQ_LIBC_STRTOD_MATCH_WORD_02}: If the comparison reaches the end
 *   of @p word, @p match_word() shall return the length of @p word.
 *   @traced_from{HLRQ_LIBC_STRTOD_MATCH_WORD_01}
 * - @llrid{LLRQ_LIBC_STRTOD_MATCH_WORD_03}: If the comparison stops at a byte
 *   of @p word that differs, @p match_word() shall return 0.
 *   @traced_from{HLRQ_LIBC_STRTOD_MATCH_WORD_02}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_MATCH_WORD_01}
 * 2. While @p{word[i]} is not the null character and the result of @p tolower()
 *    with the argument @p{(int)(unsigned char)s[i]} is equal to
 *    @p{(int)word[i]}: @llrref{LLRQ_LIBC_STRTOD_MATCH_WORD_01}
 *    1. Increment @p i.
 * 3. If @p{word[i]} is the null character:
 *    @llrref{LLRQ_LIBC_STRTOD_MATCH_WORD_02}
 *    1. Return @p i.
 * 4. Otherwise: @llrref{LLRQ_LIBC_STRTOD_MATCH_WORD_03}
 *    1. Return @p{0U}.
 *
 * @calls
 * - tolower()
 */
static size_t match_word(const char *s, const char *word)
{
    size_t i = 0U;

    while ((word[i] != '\0') &&
           (tolower((int) (unsigned char) s[i]) == (int) word[i])) {
        i++;
    }
    if (word[i] == '\0') {
        return i;
    } else {
        return 0U;
    }
}

/**
 * @funcname nan_length
 *
 * @description
 * Gives the length of the sequence in parentheses that may follow NAN: '(',
 * then letters, digits and '_', then ')'.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes after NAN.}
 * @endtable
 *
 * @return The length of the sequence with its parentheses, or 0 if s does not
 * start with one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{length, size_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_NAN_LENGTH_01}: If @p s starts with @p{'('}, then
 *   letters, digits and @p{'_'}, then @p{')'}, @p nan_length() shall return the
 *   length of that sequence with its parentheses.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_NAN_LENGTH_01, LLRQ_LIBC_STRTOD_NAN_LENGTH_02}
 * - @hlrid{HLRQ_LIBC_STRTOD_NAN_LENGTH_02}: If @p s does not start with such a
 *   sequence, @p nan_length() shall return 0.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_NAN_LENGTH_01, LLRQ_LIBC_STRTOD_NAN_LENGTH_03,
 *     LLRQ_LIBC_STRTOD_NAN_LENGTH_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_NAN_LENGTH_01}: If @p{s[0]} is @p{'('},
 *   @p nan_length() shall skip the next bytes for which @p isalnum() returns a
 *   value other than 0 or which are @p{'_'}.
 *   @traced_from{HLRQ_LIBC_STRTOD_NAN_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_NAN_LENGTH_02}
 * - @llrid{LLRQ_LIBC_STRTOD_NAN_LENGTH_02}: If @p{s[0]} is @p{'('} and the
 *   first byte not skipped is @p{')'}, @p nan_length() shall return its index
 *   plus 1.
 *   @traced_from{HLRQ_LIBC_STRTOD_NAN_LENGTH_01}
 * - @llrid{LLRQ_LIBC_STRTOD_NAN_LENGTH_03}: If @p{s[0]} is @p{'('} and the
 *   first byte not skipped is not @p{')'}, @p nan_length() shall return 0.
 *   @traced_from{HLRQ_LIBC_STRTOD_NAN_LENGTH_02}
 * - @llrid{LLRQ_LIBC_STRTOD_NAN_LENGTH_04}: If @p{s[0]} is not @p{'('},
 *   @p nan_length() shall return 0.
 *   @traced_from{HLRQ_LIBC_STRTOD_NAN_LENGTH_02}
 *
 * @design
 * 1. Set @p i to @p{1U}. @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_01}
 * 2. Set @p length to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_03},
 *    @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_04}
 * 3. If @p{s[0]} is equal to @p{'('}: @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_01},
 *    @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_02},
 *    @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_03}
 *    1. While the result of @p isalnum() with the argument
 *       @p{(int)(unsigned char)s[i]} is not equal to @p 0 or @p{s[i]} is equal
 *       to @p{'_'}: @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_01}
 *       1. Increment @p i.
 *    2. If @p{s[i]} is equal to @p{')'}:
 *       @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_02}
 *       1. Set @p length to @p{i + 1U}.
 * 4. Return @p length. @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_02},
 *    @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_03},
 *    @llrref{LLRQ_LIBC_STRTOD_NAN_LENGTH_04}
 *
 * @calls
 * - isalnum()
 */
static size_t nan_length(const char *s)
{
    size_t i = 1U;
    size_t length = 0U;

    if (s[0] == '(') {
        while ((isalnum((int) (unsigned char) s[i]) != 0) || (s[i] == '_')) {
            i++;
        }
        if (s[i] == ')') {
            length = i + 1U;
        }
    }
    return length;
}

/**
 * @funcname exponent_length
 *
 * @description
 * Reads the exponent that may follow the digits of a number: the marker (e or
 * E, p or P), an optional sign and decimal digits. An exponent whose absolute
 * value reaches @p{STRTOD_EXPONENT_LIMIT} stops growing there, beyond the range
 * of every floating type.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes after the digits.}
 * @row{marker, char, [in] The marker in lower case: @p{'e'} or @p{'p'}.}
 * @row{value, int64_t *, [out] Set to the exponent, 0 if there is none.}
 * @endtable
 *
 * @return The length of the exponent, or 0 if s does not start with one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{length, size_t, The result}
 * @row{negative, bool, Whether the sign is '-'}
 * @row{e, int64_t, The absolute value read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01}: If @p s starts with @p marker
 *   in either case, then an optional @p{'+'} or @p{'-'}, then decimal digits
 *   whose value is less than or equal to @p{STRTOD_EXPONENT_LIMIT},
 *   @p exponent_length() shall store that value, negated after @p{'-'}, at
 *   @p value, and return the length of the exponent.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_04, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_05,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_06, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_07,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_08, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_09}
 * - @hlrid{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02}: If @p s starts with @p marker
 *   in either case, then an optional @p{'+'} or @p{'-'}, then decimal digits
 *   whose value is greater than @p{STRTOD_EXPONENT_LIMIT}, @p exponent_length()
 *   shall store at @p value a value greater than @p{STRTOD_EXPONENT_LIMIT},
 *   negated after @p{'-'}, and return the length of the exponent.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_04, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_05,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_06, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_07,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_08, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_09}
 * - @hlrid{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}: If @p s does not start with
 *   @p marker in either case, then an optional @p{'+'} or @p{'-'}, then a
 *   decimal digit, @p exponent_length() shall store 0 at @p value and return 0.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_04, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_05,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_07, LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_08,
 *     LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_09}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01}: If and only if the result of
 *   @p tolower() for @p{s[0]}, converted to @p{unsigned char}, is @p marker,
 *   @p exponent_length() shall read a sign and digits after it.
 *   @traced_from{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02}: If @p{s[1]} is @p{'-'},
 *   @p exponent_length() shall take the exponent as negative and read the
 *   digits from @p{s[2]}.
 *   @traced_from{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}: If @p{s[1]} is @p{'+'},
 *   @p exponent_length() shall take the exponent as positive and read the
 *   digits from @p{s[2]}.
 *   @traced_from{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_04}: If @p{s[1]} is neither @p{'-'}
 *   nor @p{'+'}, @p exponent_length() shall take the exponent as positive and
 *   read the digits from @p{s[1]}.
 *   @traced_from{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_05}: @p exponent_length() shall
 *   read the bytes for which @p is_digit() returns @p true with @p false, and
 *   take the index after the last one read as the length.
 *   @traced_from{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_06}: If and only if @p e is less
 *   than @p{STRTOD_EXPONENT_LIMIT}, @p exponent_length() shall set @p e to
 *   @p{e * 10} plus the result of @p hex_digit() for the digit read, which @p e
 *   starts at 0.
 *   @traced_from{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02}
 * - @llrid{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_07}: If the exponent is negative,
 *   @p exponent_length() shall store @p{-e} at @p value.
 *   @traced_from{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_08}: If the exponent is not
 *   negative, @p exponent_length() shall store @p e at @p value.
 *   @traced_from{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_09}: @p exponent_length() shall
 *   return the length, 0 if no digit is read.
 *   @traced_from{HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02, HLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03}
 *
 * @design
 * 1. Set @p i to @p{1U}. @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_04}
 * 2. Set @p length to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_09}
 * 3. Set @p negative to @p false. @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_08}
 * 4. Set @p e to @p 0. @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_06}
 * 5. If the result of @p tolower() with the argument
 *    @p{(int)(unsigned char)s[0]} is equal to @p{(int)marker}:
 *    @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_01}
 *    1. If @p{s[1]} is equal to @p{'-'}:
 *       @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_02}
 *       1. Set @p negative to @p true.
 *       2. Set @p i to @p{2U}.
 *    2. Otherwise, if @p{s[1]} is equal to @p{'+'}:
 *       @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_03},
 *       @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_04}
 *       1. Set @p i to @p{2U}.
 *    3. While the result of @p is_digit() with the arguments @p{s[i]} and
 *       @p false is true: @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_05}
 *       1. If @p e is less than @p{STRTOD_EXPONENT_LIMIT}:
 *          @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_06}
 *          1. Call @p hex_digit() with the argument @p{s[i]}, and set @p e to
 *             @p{e * 10} plus the result.
 *       2. Increment @p i.
 *       3. Set @p length to @p i.
 * 6. If @p negative is true: @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_07}
 *    1. Set @p{*value} to @p{-e}.
 * 7. Otherwise: @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_08}
 *    1. Set @p{*value} to @p e.
 * 8. Return @p length. @llrref{LLRQ_LIBC_STRTOD_EXPONENT_LENGTH_09}
 *
 * @calls
 * - tolower()
 * - is_digit()
 * - hex_digit()
 */
static size_t exponent_length(const char *s, char marker, int64_t *value)
{
    size_t i = 1U;
    size_t length = 0U;
    bool negative = false;
    int64_t e = 0;

    if (tolower((int) (unsigned char) s[0]) == (int) marker) {
        if (s[1] == '-') {
            negative = true;
            i = 2U;
        } else if (s[1] == '+') {
            i = 2U;
        } else {
            /* No sign: the digits start at s[1]. */
        }
        while (is_digit(s[i], false)) {
            if (e < STRTOD_EXPONENT_LIMIT) {
                e = (e * 10) + (int64_t) hex_digit(s[i]);
            }
            i++;
            length = i;
        }
    }
    if (negative) {
        *value = -e;
    } else {
        *value = e;
    }
    return length;
}

/**
 * @funcname number_length
 *
 * @description
 * Gives the length of the digits of a number and of its exponent: at least one
 * digit, decimal or hexadecimal, with at most one point among or around them,
 * then an optional exponent (e or E for a decimal number, p or P for a
 * hexadecimal one).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes after the sign, and after 0x or 0X for a
 *   hexadecimal number.}
 * @row{hex, bool, [in] Whether the number is hexadecimal.}
 * @endtable
 *
 * @return The length of the number, or 0 if s does not start with one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{digits, size_t, The number of digits read}
 * @row{length, size_t, The result}
 * @row{point, bool, Whether a point was read}
 * @row{exponent, int64_t, The exponent, which is not used}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_NUMBER_LENGTH_01}: If @p s starts with at least one
 *   digit, decimal if @p hex is @p false and hexadecimal if it is @p true, with
 *   at most one point among or around the digits, @p number_length() shall
 *   return the length of the digits and the point, plus that of the exponent
 *   that follows them, if one does.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_01,
 *     LLRQ_LIBC_STRTOD_NUMBER_LENGTH_02, LLRQ_LIBC_STRTOD_NUMBER_LENGTH_03,
 *     LLRQ_LIBC_STRTOD_NUMBER_LENGTH_04, LLRQ_LIBC_STRTOD_NUMBER_LENGTH_06}
 * - @hlrid{HLRQ_LIBC_STRTOD_NUMBER_LENGTH_02}: If @p s does not start with a
 *   digit of that kind, or a point and a digit of that kind, @p number_length()
 *   shall return 0.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_01,
 *     LLRQ_LIBC_STRTOD_NUMBER_LENGTH_02, LLRQ_LIBC_STRTOD_NUMBER_LENGTH_03,
 *     LLRQ_LIBC_STRTOD_NUMBER_LENGTH_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_01}: @p number_length() shall read
 *   the bytes of @p s from the first while @p is_digit() returns @p true for
 *   them with @p hex, or they are a point and no point was read before.
 *   @traced_from{HLRQ_LIBC_STRTOD_NUMBER_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_NUMBER_LENGTH_02}
 * - @llrid{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_02}: If a byte read is a point,
 *   @p number_length() shall note that a point is read.
 *   @traced_from{HLRQ_LIBC_STRTOD_NUMBER_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_NUMBER_LENGTH_02}
 * - @llrid{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_03}: If a byte read is not a point,
 *   @p number_length() shall count it as a digit.
 *   @traced_from{HLRQ_LIBC_STRTOD_NUMBER_LENGTH_01,
 *     HLRQ_LIBC_STRTOD_NUMBER_LENGTH_02}
 * - @llrid{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_04}: If at least one digit is read
 *   and @p hex is true, @p number_length() shall call @p exponent_length() once
 *   with the bytes after those read and @p{'p'}, and return the number of bytes
 *   read plus its result.
 *   @traced_from{HLRQ_LIBC_STRTOD_NUMBER_LENGTH_01}
 * - @llrid{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_05}: If no digit is read,
 *   @p number_length() shall return 0.
 *   @traced_from{HLRQ_LIBC_STRTOD_NUMBER_LENGTH_02}
 * - @llrid{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_06}: If at least one digit is read
 *   and @p hex is false, @p number_length() shall call @p exponent_length()
 *   once with the bytes after those read and @p{'e'}, and return the number of
 *   bytes read plus its result.
 *   @traced_from{HLRQ_LIBC_STRTOD_NUMBER_LENGTH_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_01}
 * 2. Set @p digits to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_03}
 * 3. Set @p length to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_05}
 * 4. Set @p point to @p false. @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_02}
 * 5. While the result of @p is_digit() with the arguments @p{s[i]} and @p hex
 *    is true, or @p{s[i]} is equal to @p{'.'} and @p point is false:
 *    @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_01}
 *    1. If @p{s[i]} is equal to @p{'.'}:
 *       @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_02}
 *       1. Set @p point to @p true.
 *    2. Otherwise: @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_03}
 *       1. Increment @p digits.
 *    3. Increment @p i.
 * 6. If @p digits is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_04},
 *    @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_06}
 *    1. If @p hex is true: @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_04}
 *       1. Call @p exponent_length() with the arguments @p{&s[i]}, @p{'p'} and
 *          @p{&exponent}, and set @p length to @p i plus the result.
 *    2. Otherwise: @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_06}
 *       1. Call @p exponent_length() with the arguments @p{&s[i]}, @p{'e'} and
 *          @p{&exponent}, and set @p length to @p i plus the result.
 * 7. Return @p length. @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_04},
 *    @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_05},
 *    @llrref{LLRQ_LIBC_STRTOD_NUMBER_LENGTH_06}
 *
 * @calls
 * - is_digit()
 * - exponent_length()
 */
static size_t number_length(const char *s, bool hex)
{
    size_t i = 0U;
    size_t digits = 0U;
    size_t length = 0U;
    bool point = false;
    int64_t exponent;

    while (is_digit(s[i], hex) || ((s[i] == '.') && !point)) {
        if (s[i] == '.') {
            point = true;
        } else {
            digits++;
        }
        i++;
    }
    if (digits > 0U) {
        if (hex) {
            length = i + exponent_length(&s[i], 'p', &exponent);
        } else {
            length = i + exponent_length(&s[i], 'e', &exponent);
        }
    }
    return length;
}

/**
 * @funcname scan
 *
 * @description
 * Finds the number at the start of a string, after its white space: its form,
 * its sign, where its digits start and the byte after it. The number is an
 * optional '+' or '-', then INF or INFINITY in any case, NAN in any case with
 * an optional sequence in parentheses, 0x or 0X and a hexadecimal number, or a
 * decimal number.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @row{subject, number_subject_t *, [out] Set to the number found.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{hex, size_t, The length of a hexadecimal number after 0x or 0X, 0 if
 *   there is none}
 * @row{length, size_t, The length of the number after the sign}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_SCAN_01}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, the letters INF in
 *   any case, @p scan() shall set @p{subject->form} to @p{NUMBER_INFINITY},
 *   @p{subject->negative} to @p true if the sign is @p{'-'} and to @p false if
 *   not, @p{subject->digits} to the address of the letter I, and
 *   @p{subject->end} to the address of the byte after the letters INFINITY in
 *   any case if they follow, and after INF if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_SCAN_01, LLRQ_LIBC_STRTOD_SCAN_02,
 *     LLRQ_LIBC_STRTOD_SCAN_03, LLRQ_LIBC_STRTOD_SCAN_04,
 *     LLRQ_LIBC_STRTOD_SCAN_05, LLRQ_LIBC_STRTOD_SCAN_06,
 *     LLRQ_LIBC_STRTOD_SCAN_11}
 * - @hlrid{HLRQ_LIBC_STRTOD_SCAN_02}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, the letters NAN in
 *   any case, @p scan() shall set @p{subject->form} to @p{NUMBER_NAN},
 *   @p{subject->negative} to @p true if the sign is @p{'-'} and to @p false if
 *   not, @p{subject->digits} to the address of the first letter N, and
 *   @p{subject->end} to the address of the byte after a sequence of @p{'('},
 *   letters, digits and @p{'_'}, and @p{')'} that follows NAN, or after NAN if
 *   none does.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_SCAN_01, LLRQ_LIBC_STRTOD_SCAN_02,
 *     LLRQ_LIBC_STRTOD_SCAN_03, LLRQ_LIBC_STRTOD_SCAN_04,
 *     LLRQ_LIBC_STRTOD_SCAN_05, LLRQ_LIBC_STRTOD_SCAN_07,
 *     LLRQ_LIBC_STRTOD_SCAN_11}
 * - @hlrid{HLRQ_LIBC_STRTOD_SCAN_03}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, @p{0x} or @p{0X} and
 *   a hexadecimal number (hexadecimal digits with at most one point, at least
 *   one digit, and an optional exponent: @p{'p'} or @p{'P'}, an optional sign
 *   and decimal digits), @p scan() shall set @p{subject->form} to
 *   @p{NUMBER_HEX}, @p{subject->negative} to @p true if the sign is @p{'-'} and
 *   to @p false if not, @p{subject->digits} to the address of the byte after
 *   @p{0x} or @p{0X}, and @p{subject->end} to the address of the byte after the
 *   number.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_SCAN_01, LLRQ_LIBC_STRTOD_SCAN_02,
 *     LLRQ_LIBC_STRTOD_SCAN_03, LLRQ_LIBC_STRTOD_SCAN_04,
 *     LLRQ_LIBC_STRTOD_SCAN_05, LLRQ_LIBC_STRTOD_SCAN_08,
 *     LLRQ_LIBC_STRTOD_SCAN_11}
 * - @hlrid{HLRQ_LIBC_STRTOD_SCAN_04}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, a decimal number
 *   (decimal digits with at most one point, at least one digit, and an optional
 *   exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits), not
 *   followed by @p{'x'} or @p{'X'} and a hexadecimal number after a first digit
 *   @p{'0'}, @p scan() shall set @p{subject->form} to @p{NUMBER_DECIMAL},
 *   @p{subject->negative} to @p true if the sign is @p{'-'} and to @p false if
 *   not, @p{subject->digits} to the address of its first byte, and
 *   @p{subject->end} to the address of the byte after the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_SCAN_01, LLRQ_LIBC_STRTOD_SCAN_02,
 *     LLRQ_LIBC_STRTOD_SCAN_03, LLRQ_LIBC_STRTOD_SCAN_04,
 *     LLRQ_LIBC_STRTOD_SCAN_05, LLRQ_LIBC_STRTOD_SCAN_09,
 *     LLRQ_LIBC_STRTOD_SCAN_11}
 * - @hlrid{HLRQ_LIBC_STRTOD_SCAN_05}: If @p nptr holds none of these after its
 *   leading white-space bytes and an optional @p{'+'} or @p{'-'}, @p scan()
 *   shall set @p{subject->form} to @p{NUMBER_NONE}, @p{subject->negative} to
 *   @p false, and @p{subject->digits} and @p{subject->end} to @p nptr.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_SCAN_01, LLRQ_LIBC_STRTOD_SCAN_02,
 *     LLRQ_LIBC_STRTOD_SCAN_03, LLRQ_LIBC_STRTOD_SCAN_04,
 *     LLRQ_LIBC_STRTOD_SCAN_05, LLRQ_LIBC_STRTOD_SCAN_10,
 *     LLRQ_LIBC_STRTOD_SCAN_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_01}: @p scan() shall skip the bytes of
 *   @p nptr, from the first, for which @p isspace() returns a value other than
 *   0.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_01, HLRQ_LIBC_STRTOD_SCAN_02,
 *     HLRQ_LIBC_STRTOD_SCAN_03, HLRQ_LIBC_STRTOD_SCAN_04,
 *     HLRQ_LIBC_STRTOD_SCAN_05}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_02}: @p scan() shall set @p{subject->negative}
 *   to @p true if the next byte is @p{'-'} and to @p false if not.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_01, HLRQ_LIBC_STRTOD_SCAN_02,
 *     HLRQ_LIBC_STRTOD_SCAN_03, HLRQ_LIBC_STRTOD_SCAN_04,
 *     HLRQ_LIBC_STRTOD_SCAN_05}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_03}: If and only if the next byte is @p{'-'}
 *   or @p{'+'}, @p scan() shall skip it.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_01, HLRQ_LIBC_STRTOD_SCAN_02,
 *     HLRQ_LIBC_STRTOD_SCAN_03, HLRQ_LIBC_STRTOD_SCAN_04,
 *     HLRQ_LIBC_STRTOD_SCAN_05}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_04}: If and only if the next bytes are @p{'0'}
 *   and @p{'x'} or @p{'X'}, @p scan() shall call @p number_length() once with
 *   the bytes after them and @p true, and take its result as the length of the
 *   hexadecimal number, which is 0 if not.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_01, HLRQ_LIBC_STRTOD_SCAN_02,
 *     HLRQ_LIBC_STRTOD_SCAN_03, HLRQ_LIBC_STRTOD_SCAN_04,
 *     HLRQ_LIBC_STRTOD_SCAN_05}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_05}: @p scan() shall call @p number_length()
 *   once with the bytes after the sign and @p false, and set
 *   @p{subject->digits} to their address.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_01, HLRQ_LIBC_STRTOD_SCAN_02,
 *     HLRQ_LIBC_STRTOD_SCAN_03, HLRQ_LIBC_STRTOD_SCAN_04,
 *     HLRQ_LIBC_STRTOD_SCAN_05}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_06}: If @p match_word() returns a value other
 *   than 0 for the bytes after the sign and "inf", @p scan() shall set
 *   @p{subject->form} to @p{NUMBER_INFINITY}, and take 3 plus the result of
 *   @p match_word() for the bytes after those 3 and "inity" as the length.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_01}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_07}: If @p match_word() returns 0 for "inf"
 *   and a value other than 0 for "nan", @p scan() shall set @p{subject->form}
 *   to @p{NUMBER_NAN}, and take 3 plus the result of @p nan_length() for the
 *   bytes after those 3 as the length.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_02}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_08}: If @p match_word() returns 0 for "inf"
 *   and for "nan", and the length of the hexadecimal number is not 0, @p scan()
 *   shall set @p{subject->form} to @p{NUMBER_HEX}, @p{subject->digits} to the
 *   address of the byte after @p{0x} or @p{0X}, and take that length plus 2 as
 *   the length.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_03}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_09}: If @p match_word() returns 0 for "inf"
 *   and for "nan", the length of the hexadecimal number is 0, and the result of
 *   @p number_length() for the bytes after the sign is not 0, @p scan() shall
 *   set @p{subject->form} to @p{NUMBER_DECIMAL} and take that result as the
 *   length.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_04}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_10}: If @p match_word() returns 0 for "inf"
 *   and for "nan", and both lengths are 0, @p scan() shall set
 *   @p{subject->form} to @p{NUMBER_NONE}, @p{subject->negative} to @p false and
 *   @p{subject->digits} to @p nptr, and take 0 as the length and the index of
 *   the byte after the sign.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_05}
 * - @llrid{LLRQ_LIBC_STRTOD_SCAN_11}: @p scan() shall set @p{subject->end} to
 *   the address of the byte of @p nptr at the index of the byte after the sign
 *   plus the length.
 *   @traced_from{HLRQ_LIBC_STRTOD_SCAN_01, HLRQ_LIBC_STRTOD_SCAN_02,
 *     HLRQ_LIBC_STRTOD_SCAN_03, HLRQ_LIBC_STRTOD_SCAN_04,
 *     HLRQ_LIBC_STRTOD_SCAN_05}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_SCAN_01}
 * 2. Set @p hex to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_SCAN_04}
 * 3. While the result of @p isspace() with the argument
 *    @p{(int)(unsigned char)nptr[i]} is not equal to @p 0:
 *    @llrref{LLRQ_LIBC_STRTOD_SCAN_01}
 *    1. Increment @p i.
 * 4. Set @p{subject->negative} to @p{nptr[i] == '-'}.
 *    @llrref{LLRQ_LIBC_STRTOD_SCAN_02}
 * 5. If @p{nptr[i]} is equal to @p{'-'} or @p{nptr[i]} is equal to @p{'+'}:
 *    @llrref{LLRQ_LIBC_STRTOD_SCAN_03}
 *    1. Increment @p i.
 * 6. If @p{nptr[i]} is equal to @p{'0'}, and @p{nptr[i + 1U]} is equal to
 *    @p{'x'} or @p{nptr[i + 1U]} is equal to @p{'X'}:
 *    @llrref{LLRQ_LIBC_STRTOD_SCAN_04}
 *    1. Call @p number_length() with the arguments @p{&nptr[i + 2U]} and
 *       @p true, and store the result in @p hex.
 * 7. Call @p number_length() with the arguments @p{&nptr[i]} and @p false, and
 *    store the result in @p length. @llrref{LLRQ_LIBC_STRTOD_SCAN_05}
 * 8. Set @p{subject->digits} to @p{&nptr[i]}. @llrref{LLRQ_LIBC_STRTOD_SCAN_05}
 * 9. If the result of @p match_word() with the arguments @p{&nptr[i]} and
 *    @p{"inf"} is not equal to @p{0U}: @llrref{LLRQ_LIBC_STRTOD_SCAN_06}
 *    1. Set @p{subject->form} to @p{NUMBER_INFINITY}.
 *    2. Call @p match_word() with the arguments @p{&nptr[i + 3U]} and
 *       @p{"inity"}, and set @p length to @p{3U} plus the result.
 * 10. Otherwise, if the result of @p match_word() with the arguments
 *     @p{&nptr[i]} and @p{"nan"} is not equal to @p{0U}:
 *     @llrref{LLRQ_LIBC_STRTOD_SCAN_07}
 *     1. Set @p{subject->form} to @p{NUMBER_NAN}.
 *     2. Call @p nan_length() with the argument @p{&nptr[i + 3U]}, and set
 *        @p length to @p{3U} plus the result.
 * 11. Otherwise, if @p hex is not equal to @p{0U}:
 *     @llrref{LLRQ_LIBC_STRTOD_SCAN_08}
 *     1. Set @p{subject->form} to @p{NUMBER_HEX}.
 *     2. Set @p{subject->digits} to @p{&nptr[i + 2U]}.
 *     3. Set @p length to @p{hex + 2U}.
 * 12. Otherwise, if @p length is not equal to @p{0U}:
 *     @llrref{LLRQ_LIBC_STRTOD_SCAN_09}
 *     1. Set @p{subject->form} to @p{NUMBER_DECIMAL}.
 * 13. Otherwise: @llrref{LLRQ_LIBC_STRTOD_SCAN_10}
 *     1. Set @p{subject->form} to @p{NUMBER_NONE}.
 *     2. Set @p{subject->negative} to @p false.
 *     3. Set @p{subject->digits} to @p nptr.
 *     4. Set @p i to @p{0U}.
 * 14. Set @p{subject->end} to @p{&nptr[i + length]}.
 *     @llrref{LLRQ_LIBC_STRTOD_SCAN_11}
 *
 * @calls
 * - isspace()
 * - number_length()
 * - match_word()
 * - nan_length()
 */
static void scan(const char *nptr, number_subject_t *subject)
{
    size_t i = 0U;
    size_t hex = 0U;
    size_t length;

    while (isspace((int) (unsigned char) nptr[i]) != 0) {
        i++;
    }
    subject->negative = (nptr[i] == '-');
    if ((nptr[i] == '-') || (nptr[i] == '+')) {
        i++;
    }
    if ((nptr[i] == '0') && ((nptr[i + 1U] == 'x') || (nptr[i + 1U] == 'X'))) {
        hex = number_length(&nptr[i + 2U], true);
    }
    length = number_length(&nptr[i], false);
    subject->digits = &nptr[i];
    if (match_word(&nptr[i], "inf") != 0U) {
        subject->form = NUMBER_INFINITY;
        length = 3U + match_word(&nptr[i + 3U], "inity");
    } else if (match_word(&nptr[i], "nan") != 0U) {
        subject->form = NUMBER_NAN;
        length = 3U + nan_length(&nptr[i + 3U]);
    } else if (hex != 0U) {
        subject->form = NUMBER_HEX;
        subject->digits = &nptr[i + 2U];
        length = hex + 2U;
    } else if (length != 0U) {
        subject->form = NUMBER_DECIMAL;
    } else {
        subject->form = NUMBER_NONE;
        subject->negative = false;
        subject->digits = nptr;
        i = 0U;
    }
    subject->end = &nptr[i + length];
}

/**
 * @funcname parse_decimal
 *
 * @description
 * Reads a decimal number, as scan() found it, into a decimal number: its
 * significant digits, of which the first @p{a->size} are kept, @p{a->trunc}
 * being set if one of the others is not 0, and the position of its point after
 * its first significant digit, its exponent added, bounded by
 * @p{DECIMAL_POINT_LIMIT}.
 *
 * @params
 * @table
 * @row{digits, const char *, [in] The first digit or point of the number.}
 * @row{a, decimal_t *, [in,out] The decimal number: its digits and @p size are
 *   read, the rest is set.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{point, bool, Whether the point was read}
 * @row{position, int64_t, The position of the point after the first significant
 *   digit read}
 * @row{exponent, int64_t, The exponent}
 * @row{dp, int64_t, The position of the point of the number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01}: If @p digits starts with a
 *   decimal number that is not 0, has at most @p{a->size} significant digits,
 *   and the position of whose point after its first significant digit, its
 *   exponent added, is from @p{-DECIMAL_POINT_LIMIT} to
 *   @p{DECIMAL_POINT_LIMIT}, @p parse_decimal() shall set @p a to that number,
 *   with @p{a->trunc} @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_02, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_03,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_04, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_07,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_08, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_09,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_12, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_13}
 * - @hlrid{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02}: If @p digits starts with a
 *   decimal number that has more than @p{a->size} significant digits, and the
 *   position of whose point after its first significant digit, its exponent
 *   added, is from @p{-DECIMAL_POINT_LIMIT} to @p{DECIMAL_POINT_LIMIT},
 *   @p parse_decimal() shall set @p a to its first @p{a->size} significant
 *   digits, with @p{a->trunc} @p true if one of the others is not 0 and
 *   @p false if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_02, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_03,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_04, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_05,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_06, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_07,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_08, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_09,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_12, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_13}
 * - @hlrid{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_03}: If @p digits starts with a
 *   decimal number that is not 0 and the position of whose point after its
 *   first significant digit, its exponent added, is greater than
 *   @p{DECIMAL_POINT_LIMIT}, @p parse_decimal() shall set @p{a->dp} to
 *   @p{DECIMAL_POINT_LIMIT}.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_09, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_10,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_13}
 * - @hlrid{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_04}: If @p digits starts with a
 *   decimal number that is not 0 and the position of whose point after its
 *   first significant digit, its exponent added, is less than
 *   @p{-DECIMAL_POINT_LIMIT}, @p parse_decimal() shall set @p{a->dp} to
 *   @p{-DECIMAL_POINT_LIMIT}.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_09, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_11,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_13}
 * - @hlrid{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_05}: If @p digits starts with a
 *   decimal number whose digits are all 0, @p parse_decimal() shall set
 *   @p{a->nd} and @p{a->dp} to 0 and @p{a->trunc} to @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_02, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_07,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_08, LLRQ_LIBC_STRTOD_PARSE_DECIMAL_09,
 *     LLRQ_LIBC_STRTOD_PARSE_DECIMAL_13}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01}: @p parse_decimal() shall set
 *   @p{a->nd} to 0 and @p{a->trunc} to @p false, then read the bytes of
 *   @p digits from the first while @p is_digit() returns @p true for them with
 *   @p false, or they are a point and no point was read before.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02, HLRQ_LIBC_STRTOD_PARSE_DECIMAL_03,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_04, HLRQ_LIBC_STRTOD_PARSE_DECIMAL_05}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_02}: If the byte read is a point,
 *   @p parse_decimal() shall note that the point is read.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02, HLRQ_LIBC_STRTOD_PARSE_DECIMAL_05}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_03}: If and only if the byte read is
 *   a digit other than @p{'0'} or @p{a->nd} is greater than 0, and no point is
 *   read before it, @p parse_decimal() shall increment @p position, which
 *   starts at 0.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_04}: If the byte read is a digit
 *   other than @p{'0'} or @p{a->nd} is greater than 0, and @p{a->nd} is less
 *   than @p{a->size}, @p parse_decimal() shall store the result of
 *   @p hex_digit() for it at @p{a->d[a->nd]} and increment @p{a->nd}.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_05}: If the byte read is a digit
 *   other than @p{'0'}, and @p{a->nd} is @p{a->size}, @p parse_decimal() shall
 *   set @p{a->trunc} to @p true.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_06}: If the byte read is @p{'0'} and
 *   @p{a->nd} is @p{a->size}, @p parse_decimal() shall leave @p a as it is.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_07}: If the byte read is @p{'0'},
 *   @p{a->nd} is 0 and a point is read before it, @p parse_decimal() shall
 *   decrement @p position.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02, HLRQ_LIBC_STRTOD_PARSE_DECIMAL_05}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_08}: If the byte read is @p{'0'},
 *   @p{a->nd} is 0 and no point is read before it, @p parse_decimal() shall
 *   leave @p position as it is.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02, HLRQ_LIBC_STRTOD_PARSE_DECIMAL_05}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_09}: @p parse_decimal() shall then
 *   call @p exponent_length() once with the bytes after those read, @p{'e'} and
 *   the address of @p exponent, and take @p position plus @p exponent as the
 *   position of the point.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02, HLRQ_LIBC_STRTOD_PARSE_DECIMAL_03,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_04, HLRQ_LIBC_STRTOD_PARSE_DECIMAL_05}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_10}: If that position is greater than
 *   @p{DECIMAL_POINT_LIMIT}, @p parse_decimal() shall set @p{a->dp} to
 *   @p{DECIMAL_POINT_LIMIT}.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_03}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_11}: If that position is less than
 *   @p{-DECIMAL_POINT_LIMIT}, @p parse_decimal() shall set @p{a->dp} to
 *   @p{-DECIMAL_POINT_LIMIT}.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_04}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_12}: If that position is from
 *   @p{-DECIMAL_POINT_LIMIT} to @p{DECIMAL_POINT_LIMIT}, @p parse_decimal()
 *   shall set @p{a->dp} to it.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_13}: @p parse_decimal() shall then
 *   call @p{__libc_decimal_trim()} once with @p a.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_DECIMAL_01,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_02, HLRQ_LIBC_STRTOD_PARSE_DECIMAL_03,
 *     HLRQ_LIBC_STRTOD_PARSE_DECIMAL_04, HLRQ_LIBC_STRTOD_PARSE_DECIMAL_05}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01}
 * 2. Set @p point to @p false. @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_02}
 * 3. Set @p position to @p 0. @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_03},
 *    @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_07}
 * 4. Set @p exponent to @p 0. @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_09}
 * 5. Set @p{a->nd} to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01}
 * 6. Set @p{a->trunc} to @p false. @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01}
 * 7. While the result of @p is_digit() with the arguments @p{digits[i]} and
 *    @p false is true, or @p{digits[i]} is equal to @p{'.'} and @p point is
 *    false: @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_01}
 *    1. If @p{digits[i]} is equal to @p{'.'}:
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_02}
 *       1. Set @p point to @p true.
 *    2. Otherwise, if @p{digits[i]} is not equal to @p{'0'} or @p{a->nd} is
 *       greater than @p{0U}: @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_03},
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_04},
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_05},
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_06}
 *       1. If @p point is false: @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_03}
 *          1. Increment @p position.
 *       2. If @p{a->nd} is less than @p{a->size}:
 *          @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_04}
 *          1. Call @p hex_digit() with the argument @p{digits[i]}, and set
 *             @p{a->d[a->nd]} to the result, as @p{uint8_t}.
 *          2. Increment @p{a->nd}.
 *       3. Otherwise, if @p{digits[i]} is not equal to @p{'0'}:
 *          @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_05},
 *          @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_06}
 *          1. Set @p{a->trunc} to @p true.
 *    3. Otherwise, if @p point is true:
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_07},
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_08}
 *       1. Decrement @p position.
 *    4. Increment @p i.
 * 8. Call @p exponent_length() with the arguments @p{&digits[i]}, @p{'e'} and
 *    @p{&exponent}. @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_09}
 * 9. Set @p dp to @p{position + exponent}.
 *    @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_09}
 * 10. If @p dp is greater than @p{DECIMAL_POINT_LIMIT}:
 *     @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_10}
 *     1. Set @p dp to @p{DECIMAL_POINT_LIMIT}.
 * 11. Otherwise, if @p dp is less than @p{-DECIMAL_POINT_LIMIT}:
 *     @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_11},
 *     @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_12}
 *     1. Set @p dp to @p{-DECIMAL_POINT_LIMIT}.
 * 12. Set @p{a->dp} to @p{(int32_t)dp}.
 *     @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_10},
 *     @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_11},
 *     @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_12}
 * 13. Call @p{__libc_decimal_trim()} with the argument @p a.
 *     @llrref{LLRQ_LIBC_STRTOD_PARSE_DECIMAL_13}
 *
 * @calls
 * - is_digit()
 * - hex_digit()
 * - exponent_length()
 * - `__libc_decimal_trim()`
 */
static void parse_decimal(const char *digits, decimal_t *a)
{
    size_t i = 0U;
    bool point = false;
    int64_t position = 0;
    int64_t exponent = 0;
    int64_t dp;

    a->nd = 0U;
    a->trunc = false;
    while (is_digit(digits[i], false) || ((digits[i] == '.') && !point)) {
        if (digits[i] == '.') {
            point = true;
        } else if ((digits[i] != '0') || (a->nd > 0U)) {
            if (!point) {
                position++;
            }
            if (a->nd < a->size) {
                a->d[a->nd] = (uint8_t) hex_digit(digits[i]);
                a->nd++;
            } else if (digits[i] != '0') {
                a->trunc = true;
            } else {
                /* A zero dropped: the value is the same. */
            }
        } else if (point) {
            position--;
        } else {
            /* A leading zero before the point: the value is the same. */
        }
        i++;
    }
    (void) exponent_length(&digits[i], 'e', &exponent);
    dp = position + exponent;
    if (dp > DECIMAL_POINT_LIMIT) {
        dp = DECIMAL_POINT_LIMIT;
    } else if (dp < -DECIMAL_POINT_LIMIT) {
        dp = -DECIMAL_POINT_LIMIT;
    } else {
        /* The position is within the bounds. */
    }
    a->dp = (int32_t) dp;
    __libc_decimal_trim(a);
}

/**
 * @funcname parse_hex
 *
 * @description
 * Reads a hexadecimal number, as scan() found it after its 0x or 0X, into an
 * integer of its first significant bits, 125 to 128 of them, and a power of 2:
 * the integer times 2 to the power @p{number->exp} is the number, or a little
 * less than it if @p{number->sticky} is set because nonzero digits were
 * dropped.
 *
 * @params
 * @table
 * @row{digits, const char *, [in] The first digit or point after 0x or 0X.}
 * @row{number, hex_number_t *, [out] Set to the number read.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{point, bool, Whether the point was read}
 * @row{exponent, int64_t, The exponent after p or P}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_PARSE_HEX_01}: If @p digits starts with a
 *   hexadecimal number whose digits make an integer less than 2 to the power
 *   128, @p parse_hex() shall set @p{number->hi} (bits 64 to 127) and
 *   @p{number->lo} (bits 0 to 63) to that integer, @p{number->exp} to its
 *   exponent minus 4 times the number of its digits after the point, and
 *   @p{number->sticky} to @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_PARSE_HEX_01, LLRQ_LIBC_STRTOD_PARSE_HEX_02,
 *     LLRQ_LIBC_STRTOD_PARSE_HEX_03, LLRQ_LIBC_STRTOD_PARSE_HEX_04,
 *     LLRQ_LIBC_STRTOD_PARSE_HEX_07}
 * - @hlrid{HLRQ_LIBC_STRTOD_PARSE_HEX_02}: If @p digits starts with a
 *   hexadecimal number whose digits make an integer of 2 to the power 128 or
 *   more, @p parse_hex() shall set @p{number->hi} and @p{number->lo} to the
 *   integer of its first digits that is less than 2 to the power 128 and has
 *   the most digits, @p{number->exp} to its exponent plus 4 times the number of
 *   digits dropped before the point, minus 4 times the number of digits kept
 *   after it, and @p{number->sticky} to @p true if one of the digits dropped is
 *   not 0 and to @p false if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_PARSE_HEX_01, LLRQ_LIBC_STRTOD_PARSE_HEX_02,
 *     LLRQ_LIBC_STRTOD_PARSE_HEX_03, LLRQ_LIBC_STRTOD_PARSE_HEX_04,
 *     LLRQ_LIBC_STRTOD_PARSE_HEX_05, LLRQ_LIBC_STRTOD_PARSE_HEX_06,
 *     LLRQ_LIBC_STRTOD_PARSE_HEX_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_HEX_01}: @p parse_hex() shall set
 *   @p{number->hi}, @p{number->lo} and @p{number->exp} to 0 and
 *   @p{number->sticky} to @p false, then read the bytes of @p digits from the
 *   first while @p is_digit() returns @p true for them with @p true, or they
 *   are a point and no point was read before.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_HEX_01, HLRQ_LIBC_STRTOD_PARSE_HEX_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_HEX_02}: If the byte read is a point,
 *   @p parse_hex() shall note that the point is read.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_HEX_01, HLRQ_LIBC_STRTOD_PARSE_HEX_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_HEX_03}: If the byte read is a digit and
 *   @p{number->hi >> 60} is 0, @p parse_hex() shall shift the integer of
 *   @p{number->hi} and @p{number->lo} left by 4 bits and set its low 4 bits to
 *   the result of @p hex_digit() for the digit.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_HEX_01, HLRQ_LIBC_STRTOD_PARSE_HEX_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_HEX_04}: If and only if the byte read is a
 *   digit, @p{number->hi >> 60} is 0 and a point is read before it,
 *   @p parse_hex() shall subtract 4 from @p{number->exp}.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_HEX_01, HLRQ_LIBC_STRTOD_PARSE_HEX_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_HEX_05}: If and only if the byte read is a
 *   digit, @p{number->hi >> 60} is not 0 and @p hex_digit() returns a value
 *   other than 0 for it, @p parse_hex() shall set @p{number->sticky} to
 *   @p true.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_HEX_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_HEX_06}: If and only if the byte read is a
 *   digit, @p{number->hi >> 60} is not 0 and no point is read before it,
 *   @p parse_hex() shall add 4 to @p{number->exp}.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_HEX_02}
 * - @llrid{LLRQ_LIBC_STRTOD_PARSE_HEX_07}: @p parse_hex() shall then call
 *   @p exponent_length() once with the bytes after those read, @p{'p'} and the
 *   address of @p exponent, and add @p exponent to @p{number->exp}.
 *   @traced_from{HLRQ_LIBC_STRTOD_PARSE_HEX_01, HLRQ_LIBC_STRTOD_PARSE_HEX_02}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_01}
 * 2. Set @p point to @p false. @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_02}
 * 3. Set @p exponent to @p 0. @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_07}
 * 4. Set @p{number->hi} to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_01}
 * 5. Set @p{number->lo} to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_01}
 * 6. Set @p{number->sticky} to @p false. @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_01}
 * 7. Set @p{number->exp} to @p 0. @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_01}
 * 8. While the result of @p is_digit() with the arguments @p{digits[i]} and
 *    @p true is true, or @p{digits[i]} is equal to @p{'.'} and @p point is
 *    false: @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_01}
 *    1. If @p{digits[i]} is equal to @p{'.'}:
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_02}
 *       1. Set @p point to @p true.
 *    2. Otherwise, if @p{number->hi >> 60} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_03},
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_04}
 *       1. Set @p{number->hi} to @p{(number->hi << 4) | (number->lo >> 60)}.
 *       2. Call @p hex_digit() with the argument @p{digits[i]}, and set
 *          @p{number->lo} to @p{number->lo << 4} with the bits of the result
 *          set.
 *       3. If @p point is true: @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_04}
 *          1. Subtract @p 4 from @p{number->exp}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_05},
 *       @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_06}
 *       1. If the result of @p hex_digit() with the argument @p{digits[i]} is
 *          not equal to @p{0U}: @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_05}
 *          1. Set @p{number->sticky} to @p true.
 *       2. If @p point is false: @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_06}
 *          1. Add @p 4 to @p{number->exp}.
 *    4. Increment @p i.
 * 9. Call @p exponent_length() with the arguments @p{&digits[i]}, @p{'p'} and
 *    @p{&exponent}. @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_07}
 * 10. Add @p exponent to @p{number->exp}.
 *     @llrref{LLRQ_LIBC_STRTOD_PARSE_HEX_07}
 *
 * @calls
 * - is_digit()
 * - hex_digit()
 * - exponent_length()
 */
static void parse_hex(const char *digits, hex_number_t *number)
{
    size_t i = 0U;
    bool point = false;
    int64_t exponent = 0;

    number->hi = 0U;
    number->lo = 0U;
    number->sticky = false;
    number->exp = 0;
    while (is_digit(digits[i], true) || ((digits[i] == '.') && !point)) {
        if (digits[i] == '.') {
            point = true;
        } else if ((number->hi >> 60) == 0U) {
            number->hi = (number->hi << 4) | (number->lo >> 60);
            number->lo = (number->lo << 4) | hex_digit(digits[i]);
            if (point) {
                number->exp -= 4;
            }
        } else {
            if (hex_digit(digits[i]) != 0U) {
                number->sticky = true;
            }
            if (!point) {
                number->exp += 4;
            }
        }
        i++;
    }
    (void) exponent_length(&digits[i], 'p', &exponent);
    number->exp += exponent;
}

/**
 * @funcname top_bit
 *
 * @description
 * Gives the index of the highest bit set of a 128-bit integer in two halves of
 * 64 bits.
 *
 * @params
 * @table
 * @row{hi, uint64_t, [in] Bits 64 to 127 of the integer.}
 * @row{lo, uint64_t, [in] Bits 0 to 63 of the integer.}
 * @endtable
 *
 * @return The index of the highest bit set, 0 to 127, or -1 if the integer is
 * 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{top, int32_t, The result}
 * @row{h, uint64_t, The high half, shifted}
 * @row{l, uint64_t, The low half, shifted}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_TOP_BIT_01}: If the integer @p hi times 2 to the
 *   power 64 plus @p lo is not 0, @p top_bit() shall return the index of its
 *   highest bit set, 0 to 127.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_TOP_BIT_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_TOP_BIT_02}: If @p hi and @p lo are 0, @p top_bit()
 *   shall return -1.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_TOP_BIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_TOP_BIT_01}: @p top_bit() shall shift the integer
 *   @p hi times 2 to the power 64 plus @p lo right by 1 bit until it is 0, and
 *   return the number of shifts minus 1.
 *   @traced_from{HLRQ_LIBC_STRTOD_TOP_BIT_01, HLRQ_LIBC_STRTOD_TOP_BIT_02}
 *
 * @design
 * 1. Set @p top to @p{-1}. @llrref{LLRQ_LIBC_STRTOD_TOP_BIT_01}
 * 2. Set @p h to @p hi. @llrref{LLRQ_LIBC_STRTOD_TOP_BIT_01}
 * 3. Set @p l to @p lo. @llrref{LLRQ_LIBC_STRTOD_TOP_BIT_01}
 * 4. While @p h is not equal to @p{0U} or @p l is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_STRTOD_TOP_BIT_01}
 *    1. Increment @p top.
 *    2. Set @p l to @p{(l >> 1) | (h << 63)}.
 *    3. Shift @p h right by @p 1 bit.
 * 5. Return @p top. @llrref{LLRQ_LIBC_STRTOD_TOP_BIT_01}
 *
 * @calls
 * None.
 */
static int32_t top_bit(uint64_t hi, uint64_t lo)
{
    int32_t top = -1;
    uint64_t h = hi;
    uint64_t l = lo;

    while ((h != 0U) || (l != 0U)) {
        top++;
        l = (l >> 1) | (h << 63);
        h >>= 1;
    }
    return top;
}

/**
 * @funcname set_bit
 *
 * @description
 * Sets a bit of the significand of a floating value being made.
 *
 * @params
 * @table
 * @row{parts, float_parts_t *, [in,out] The value.}
 * @row{bit, uint32_t, [in] The index of the bit, 0 to 127.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{high, uint32_t, The index of the bit in @p{parts->hi}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_SET_BIT_01}: If @p bit is from 0 to 127,
 *   @p set_bit() shall set the bit @p bit of the significand of @p parts, whose
 *   bits 64 to 127 are those of @p{parts->hi} and bits 0 to 63 those of
 *   @p{parts->lo}, leaving its other bits as they are.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_SET_BIT_01, LLRQ_LIBC_STRTOD_SET_BIT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_SET_BIT_01}: If @p bit is greater than or equal to
 *   64, @p set_bit() shall set the bit @p{bit - 64U} of @p{parts->hi}.
 *   @traced_from{HLRQ_LIBC_STRTOD_SET_BIT_01}
 * - @llrid{LLRQ_LIBC_STRTOD_SET_BIT_02}: If @p bit is less than 64,
 *   @p set_bit() shall set the bit @p bit of @p{parts->lo}.
 *   @traced_from{HLRQ_LIBC_STRTOD_SET_BIT_01}
 *
 * @design
 * 1. If @p bit is greater than or equal to @p{64U}:
 *    @llrref{LLRQ_LIBC_STRTOD_SET_BIT_01}
 *    1. Set @p high to @p{bit - 64U}.
 *    2. Set the bits @p{(uint64_t)1U << high} in @p{parts->hi}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_STRTOD_SET_BIT_02}
 *    1. Set the bits @p{(uint64_t)1U << bit} in @p{parts->lo}.
 *
 * @calls
 * None.
 */
static void set_bit(float_parts_t *parts, uint32_t bit)
{
    uint32_t high;

    if (bit >= 64U) {
        high = bit - 64U;
        parts->hi |= (uint64_t) 1U << high;
    } else {
        parts->lo |= (uint64_t) 1U << bit;
    }
}

/**
 * @funcname set_infinity
 *
 * @description
 * Makes a floating value an infinity of its format: the significand 1, whose
 * first bit only the long double of x86_64 keeps, and the exponent field of all
 * ones; its sign stays.
 *
 * @params
 * @table
 * @row{format, const float_format_t *, [in] The format.}
 * @row{parts, float_parts_t *, [in,out] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_SET_INFINITY_01}: @p set_infinity() shall set the
 *   significand of @p parts to 2 to the power @p{format->frac_bits} and
 *   @p{parts->biased} to @p{format->exp_ones}, leaving @p{parts->negative} and
 *   @p{parts->range} as they are.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_SET_INFINITY_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_SET_INFINITY_01}: @p set_infinity() shall set
 *   @p{parts->hi} and @p{parts->lo} to 0, call @p set_bit() once with @p parts
 *   and @p{format->frac_bits}, and set @p{parts->biased} to
 *   @p{format->exp_ones}.
 *   @traced_from{HLRQ_LIBC_STRTOD_SET_INFINITY_01}
 *
 * @design
 * 1. Set @p{parts->hi} to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_SET_INFINITY_01}
 * 2. Set @p{parts->lo} to @p{0U}. @llrref{LLRQ_LIBC_STRTOD_SET_INFINITY_01}
 * 3. Call @p set_bit() with the arguments @p parts and @p{format->frac_bits}.
 *    @llrref{LLRQ_LIBC_STRTOD_SET_INFINITY_01}
 * 4. Set @p{parts->biased} to @p{format->exp_ones}.
 *    @llrref{LLRQ_LIBC_STRTOD_SET_INFINITY_01}
 *
 * @calls
 * - set_bit()
 */
static void set_infinity(const float_format_t *format, float_parts_t *parts)
{
    parts->hi = 0U;
    parts->lo = 0U;
    set_bit(parts, format->frac_bits);
    parts->biased = format->exp_ones;
}

/**
 * @funcname set_overflow
 *
 * @description
 * Makes a floating value that overflows the value that its rule of rounding
 * gives, and marks it out of range: the largest finite value of its format,
 * all the bits of the significand set and the exponent field of all ones but
 * the last, when the rule is toward zero, and an infinity when it is to
 * nearest or away from zero; its sign stays.
 *
 * @params
 * @table
 * @row{format, const float_format_t *, [in] The format.}
 * @row{parts, float_parts_t *, [in,out] The value: its rule is read, its
 *   significand, exponent field and @p range are set.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a bit of the significand}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_SET_OVERFLOW_01}: If @p{parts->rounding} is
 *   @p{ROUNDING_TOWARD_ZERO}, @p set_overflow() shall set the significand of
 *   @p parts to 2 to the power @p{format->frac_bits + 1} minus 1,
 *   @p{parts->biased} to @p{format->exp_ones} minus 1 and @p{parts->range} to
 *   @p true, leaving @p{parts->negative} as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_SET_OVERFLOW_01,
 *     LLRQ_LIBC_STRTOD_SET_OVERFLOW_03}
 * - @hlrid{HLRQ_LIBC_STRTOD_SET_OVERFLOW_02}: If @p{parts->rounding} is
 *   @p{ROUNDING_NEAREST} or @p{ROUNDING_AWAY}, @p set_overflow() shall make
 *   @p parts the infinity of @p format and set @p{parts->range} to @p true,
 *   leaving @p{parts->negative} as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_SET_OVERFLOW_02,
 *     LLRQ_LIBC_STRTOD_SET_OVERFLOW_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_SET_OVERFLOW_01}: If @p{parts->rounding} is
 *   @p{ROUNDING_TOWARD_ZERO}, @p set_overflow() shall set @p{parts->hi} and
 *   @p{parts->lo} to 0, call @p set_bit() once with @p parts and each @p i from
 *   0 to @p{format->frac_bits}, in order, and set @p{parts->biased} to
 *   @p{format->exp_ones - 1U}.
 *   @traced_from{HLRQ_LIBC_STRTOD_SET_OVERFLOW_01}
 * - @llrid{LLRQ_LIBC_STRTOD_SET_OVERFLOW_02}: If @p{parts->rounding} is not
 *   @p{ROUNDING_TOWARD_ZERO}, @p set_overflow() shall call @p set_infinity()
 *   once with @p format and @p parts.
 *   @traced_from{HLRQ_LIBC_STRTOD_SET_OVERFLOW_02}
 * - @llrid{LLRQ_LIBC_STRTOD_SET_OVERFLOW_03}: @p set_overflow() shall then set
 *   @p{parts->range} to @p true.
 *   @traced_from{HLRQ_LIBC_STRTOD_SET_OVERFLOW_01,
 *     HLRQ_LIBC_STRTOD_SET_OVERFLOW_02}
 *
 * @design
 * 1. If @p{parts->rounding} is equal to @p{ROUNDING_TOWARD_ZERO}:
 *    @llrref{LLRQ_LIBC_STRTOD_SET_OVERFLOW_01}
 *    1. Set @p{parts->hi} to @p{0U}.
 *    2. Set @p{parts->lo} to @p{0U}.
 *    3. Set @p i to @p{0U}; then while @p i is less than or equal to
 *       @p{format->frac_bits}, repeat (after each pass: increment @p i):
 *       1. Call @p set_bit() with the arguments @p parts and @p i.
 *    4. Set @p{parts->biased} to @p{format->exp_ones - 1U}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_STRTOD_SET_OVERFLOW_02}
 *    1. Call @p set_infinity() with the arguments @p format and @p parts.
 * 3. Set @p{parts->range} to @p true. @llrref{LLRQ_LIBC_STRTOD_SET_OVERFLOW_03}
 *
 * @calls
 * - set_bit()
 * - set_infinity()
 */
static void set_overflow(const float_format_t *format, float_parts_t *parts)
{
    uint32_t i;

    if (parts->rounding == ROUNDING_TOWARD_ZERO) {
        parts->hi = 0U;
        parts->lo = 0U;
        for (i = 0U; i <= format->frac_bits; i++) {
            set_bit(parts, i);
        }
        parts->biased = format->exp_ones - 1U;
    } else {
        set_infinity(format, parts);
    }
    parts->range = true;
}

/**
 * @funcname finish
 *
 * @description
 * Ends the making of a floating value from its significand, rounded to
 * @p{format->frac_bits + 1} bits, and its exponent: a significand that the
 * rounding carried to 2 to the power @p{format->frac_bits + 1} is halved and
 * its exponent incremented; a value beyond the exponents of the format
 * overflows, to the value that set_overflow() gives; a significand below 2 to
 * the power
 * @p{format->frac_bits} makes a subnormal value or 0, which underflowed if the
 * rounding changed it.
 *
 * @params
 * @table
 * @row{format, const float_format_t *, [in] The format.}
 * @row{parts, float_parts_t *, [in,out] The value: its rounded significand
 *   and its rule are read, its exponent field and @p range set.}
 * @row{exp, int32_t, [in] The exponent of the value, @p{format->bias + 1} or
 *   more.}
 * @row{inexact, bool, [in] Whether the rounding changed the value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{e, int32_t, The exponent}
 * @row{field, int32_t, The exponent field}
 * @row{top, int32_t, The index of the highest bit set of the significand}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_FINISH_01}: If the significand of @p parts is from
 *   2 to the power @p{format->frac_bits} to 2 to the power
 *   @p{format->frac_bits + 1}, and @p exp minus @p{format->bias}, plus 1 for
 *   the latter, is less than @p{format->exp_ones}, @p finish() shall set
 *   @p{parts->biased} to that sum, halve the significand if it is 2 to the
 *   power @p{format->frac_bits + 1}, and leave @p{parts->range} as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_FINISH_01, LLRQ_LIBC_STRTOD_FINISH_02,
 *     LLRQ_LIBC_STRTOD_FINISH_05}
 * - @hlrid{HLRQ_LIBC_STRTOD_FINISH_02}: If the significand of @p parts is from
 *   2 to the power @p{format->frac_bits} to 2 to the power
 *   @p{format->frac_bits + 1}, and @p exp minus @p{format->bias}, plus 1 for
 *   the latter, is greater than or equal to @p{format->exp_ones}, @p finish()
 *   shall make @p parts an infinity if @p{parts->rounding} is
 *   @p{ROUNDING_NEAREST} or @p{ROUNDING_AWAY}, and the largest finite value
 *   of @p format if it is @p{ROUNDING_TOWARD_ZERO}, and set @p{parts->range}
 *   to @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_FINISH_01, LLRQ_LIBC_STRTOD_FINISH_02,
 *     LLRQ_LIBC_STRTOD_FINISH_03}
 * - @hlrid{HLRQ_LIBC_STRTOD_FINISH_03}: If the significand of @p parts is less
 *   than 2 to the power @p{format->frac_bits}, @p finish() shall set
 *   @p{parts->biased} to 0 and @p{parts->range} to @p inexact.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_FINISH_01, LLRQ_LIBC_STRTOD_FINISH_02,
 *     LLRQ_LIBC_STRTOD_FINISH_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_FINISH_01}: If and only if @p top_bit() returns
 *   more than @p{format->frac_bits} for the significand of @p parts,
 *   @p finish() shall set the significand to 2 to the power
 *   @p{format->frac_bits}, with @p set_bit(), and take @p{exp + 1} as the
 *   exponent instead of @p exp.
 *   @traced_from{HLRQ_LIBC_STRTOD_FINISH_01, HLRQ_LIBC_STRTOD_FINISH_02,
 *     HLRQ_LIBC_STRTOD_FINISH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_FINISH_02}: @p finish() shall take the exponent
 *   minus @p{format->bias} as the exponent field.
 *   @traced_from{HLRQ_LIBC_STRTOD_FINISH_01, HLRQ_LIBC_STRTOD_FINISH_02,
 *     HLRQ_LIBC_STRTOD_FINISH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_FINISH_03}: If the exponent field is greater than
 *   or equal to @p{format->exp_ones}, @p finish() shall call @p set_overflow()
 *   once with @p format and @p parts.
 *   @traced_from{HLRQ_LIBC_STRTOD_FINISH_02}
 * - @llrid{LLRQ_LIBC_STRTOD_FINISH_04}: If the exponent field is less than
 *   @p{format->exp_ones} and the index of the highest bit set of the
 *   significand is less than @p{format->frac_bits}, @p finish() shall set
 *   @p{parts->biased} to 0 and @p{parts->range} to @p inexact.
 *   @traced_from{HLRQ_LIBC_STRTOD_FINISH_03}
 * - @llrid{LLRQ_LIBC_STRTOD_FINISH_05}: If the exponent field is less than
 *   @p{format->exp_ones} and the index of the highest bit set of the
 *   significand is @p{format->frac_bits}, @p finish() shall set
 *   @p{parts->biased} to the exponent field.
 *   @traced_from{HLRQ_LIBC_STRTOD_FINISH_01}
 *
 * @design
 * 1. Set @p e to @p exp. @llrref{LLRQ_LIBC_STRTOD_FINISH_01},
 *    @llrref{LLRQ_LIBC_STRTOD_FINISH_02}
 * 2. Call @p top_bit() with the arguments @p{parts->hi} and @p{parts->lo}, and
 *    store the result in @p top. @llrref{LLRQ_LIBC_STRTOD_FINISH_01}
 * 3. If @p top is greater than @p{(int32_t)format->frac_bits}:
 *    @llrref{LLRQ_LIBC_STRTOD_FINISH_01}
 *    1. Set @p{parts->hi} to @p{0U}.
 *    2. Set @p{parts->lo} to @p{0U}.
 *    3. Call @p set_bit() with the arguments @p parts and
 *       @p{format->frac_bits}.
 *    4. Set @p top to @p{(int32_t)format->frac_bits}.
 *    5. Increment @p e.
 * 4. Set @p field to @p{e - format->bias}. @llrref{LLRQ_LIBC_STRTOD_FINISH_02}
 * 5. If @p field is greater than or equal to @p{(int32_t)format->exp_ones}:
 *    @llrref{LLRQ_LIBC_STRTOD_FINISH_03}
 *    1. Call @p set_overflow() with the arguments @p format and @p parts.
 * 6. Otherwise, if @p top is less than @p{(int32_t)format->frac_bits}:
 *    @llrref{LLRQ_LIBC_STRTOD_FINISH_04}
 *    1. Set @p{parts->biased} to @p{0U}.
 *    2. Set @p{parts->range} to @p inexact.
 * 7. Otherwise: @llrref{LLRQ_LIBC_STRTOD_FINISH_05}
 *    1. Set @p{parts->biased} to @p{(uint32_t)field}.
 *
 * @calls
 * - top_bit()
 * - set_bit()
 * - set_overflow()
 */
static void finish(const float_format_t *format, float_parts_t *parts,
                   int32_t exp, bool inexact)
{
    int32_t e = exp;
    int32_t field;
    int32_t top = top_bit(parts->hi, parts->lo);

    if (top > (int32_t) format->frac_bits) {
        parts->hi = 0U;
        parts->lo = 0U;
        set_bit(parts, format->frac_bits);
        top = (int32_t) format->frac_bits;
        e++;
    }
    field = e - format->bias;
    if (field >= (int32_t) format->exp_ones) {
        set_overflow(format, parts);
    } else if (top < (int32_t) format->frac_bits) {
        parts->biased = 0U;
        parts->range = inexact;
    } else {
        parts->biased = (uint32_t) field;
    }
}

/**
 * @funcname power_shift
 *
 * @description
 * Gives the number of bits by which a decimal number with n digits between its
 * point and its first significant digit is shifted in a step of normalize():
 * the number of bits of 10 to the power n minus 1, so that the step does not
 * pass 1/2 to 1, @p{DECIMAL_SHIFT_MAX} from n = 19 on, and 1 for n = 0.
 *
 * @params
 * @table
 * @row{n, int32_t, [in] The number of digits, 0 or more.}
 * @endtable
 *
 * @return The number of bits, 1 to @p{DECIMAL_SHIFT_MAX}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{power_bits, static const uint8_t[19], The number of bits of 10 to the
 *   power i, minus 1, for i from 1 to 18, and 1 for i = 0}
 * @row{shift, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_POWER_SHIFT_01}: If @p n is 0, @p power_shift()
 *   shall return 1.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_POWER_SHIFT_02}
 * - @hlrid{HLRQ_LIBC_STRTOD_POWER_SHIFT_02}: If @p n is from 1 to 18,
 *   @p power_shift() shall return the number of bits of 10 to the power @p n,
 *   minus 1.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_POWER_SHIFT_02}
 * - @hlrid{HLRQ_LIBC_STRTOD_POWER_SHIFT_03}: If @p n is 19 or more,
 *   @p power_shift() shall return @p{DECIMAL_SHIFT_MAX}.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_POWER_SHIFT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_POWER_SHIFT_01}: If @p n is greater than or equal
 *   to 19, @p power_shift() shall return @p{DECIMAL_SHIFT_MAX}.
 *   @traced_from{HLRQ_LIBC_STRTOD_POWER_SHIFT_03}
 * - @llrid{LLRQ_LIBC_STRTOD_POWER_SHIFT_02}: If @p n is less than 19,
 *   @p power_shift() shall return @p{power_bits[n]}.
 *   @traced_from{HLRQ_LIBC_STRTOD_POWER_SHIFT_01,
 *     HLRQ_LIBC_STRTOD_POWER_SHIFT_02}
 *
 * @design
 * 1. Set @p shift to @p{(int32_t)DECIMAL_SHIFT_MAX}.
 *    @llrref{LLRQ_LIBC_STRTOD_POWER_SHIFT_01}
 * 2. If @p n is less than @p 19: @llrref{LLRQ_LIBC_STRTOD_POWER_SHIFT_02}
 *    1. Set @p shift to @p{(int32_t)power_bits[n]}.
 * 3. Return @p shift. @llrref{LLRQ_LIBC_STRTOD_POWER_SHIFT_01},
 *    @llrref{LLRQ_LIBC_STRTOD_POWER_SHIFT_02}
 *
 * @calls
 * None.
 */
static int32_t power_shift(int32_t n)
{
    /* The number of bits of 10 to the power i, minus 1 (1 for i = 0). */
    static const uint8_t power_bits[19] = {
        1U, 3U, 6U, 9U, 13U, 16U, 19U, 23U, 26U, 29U,
        33U, 36U, 39U, 43U, 46U, 49U, 53U, 56U, 59U
    };
    int32_t shift = (int32_t) DECIMAL_SHIFT_MAX;

    if (n < 19) {
        shift = (int32_t) power_bits[n];
    }
    return shift;
}

/**
 * @funcname normalize
 *
 * @description
 * Scales a decimal number that is not 0 by powers of 2 into 1/2 included to 1
 * excluded, as decimal_to_parts() needs it, and gives the exponent e of the
 * number, which is from 2 to the power e included to 2 to the power e + 1
 * excluded.
 *
 * @params
 * @table
 * @row{a, decimal_t *, [in,out] The decimal number, not 0, its point from
 *   @p{-DECIMAL_POINT_LIMIT} to @p{DECIMAL_POINT_LIMIT}.}
 * @endtable
 *
 * @return The exponent of the number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{exp, int32_t, The power of 2 by which the number was divided}
 * @row{shift, int32_t, The number of bits of a step}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_NORMALIZE_01}: If @p a is not 0, @p normalize()
 *   shall set @p a to its value times 2 to the power -e - 1, from 1/2 included
 *   to 1 excluded, with the significant digits and @p{a->trunc} that
 *   @p{__libc_decimal_shift()} gives, and return e, the exponent such that @p a
 *   is from 2 to the power e included to 2 to the power e + 1 excluded.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_NORMALIZE_01, LLRQ_LIBC_STRTOD_NORMALIZE_02,
 *     LLRQ_LIBC_STRTOD_NORMALIZE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_NORMALIZE_01}: While @p{a->dp} is greater than 0,
 *   @p normalize() shall call @p power_shift() with @p{a->dp}, call
 *   @p{__libc_decimal_shift()} with @p a and the negated result, and add the
 *   result to @p exp, which starts at 0.
 *   @traced_from{HLRQ_LIBC_STRTOD_NORMALIZE_01}
 * - @llrid{LLRQ_LIBC_STRTOD_NORMALIZE_02}: Then, while @p{a->dp} is less than 0
 *   or @p{a->d[0]} is less than 5, @p normalize() shall call @p power_shift()
 *   with @p{-a->dp}, call @p{__libc_decimal_shift()} with @p a and the result,
 *   and subtract the result from @p exp.
 *   @traced_from{HLRQ_LIBC_STRTOD_NORMALIZE_01}
 * - @llrid{LLRQ_LIBC_STRTOD_NORMALIZE_03}: @p normalize() shall then return
 *   @p{exp - 1}.
 *   @traced_from{HLRQ_LIBC_STRTOD_NORMALIZE_01}
 *
 * @design
 * 1. Set @p exp to @p 0. @llrref{LLRQ_LIBC_STRTOD_NORMALIZE_01}
 * 2. While @p{a->dp} is greater than @p 0:
 *    @llrref{LLRQ_LIBC_STRTOD_NORMALIZE_01}
 *    1. Call @p power_shift() with the argument @p{a->dp}, and store the result
 *       in @p shift.
 *    2. Call @p{__libc_decimal_shift()} with the arguments @p a and @p{-shift}.
 *    3. Add @p shift to @p exp.
 * 3. While @p{a->dp} is less than @p 0 or @p{a->d[0]} is less than @p{5U}:
 *    @llrref{LLRQ_LIBC_STRTOD_NORMALIZE_02}
 *    1. Call @p power_shift() with the argument @p{-a->dp}, and store the
 *       result in @p shift.
 *    2. Call @p{__libc_decimal_shift()} with the arguments @p a and @p shift.
 *    3. Subtract @p shift from @p exp.
 * 4. Return @p{exp - 1}. @llrref{LLRQ_LIBC_STRTOD_NORMALIZE_03}
 *
 * @calls
 * - power_shift()
 * - `__libc_decimal_shift()`
 */
static int32_t normalize(decimal_t *a)
{
    int32_t exp = 0;
    int32_t shift;

    while (a->dp > 0) {
        shift = power_shift(a->dp);
        __libc_decimal_shift(a, -shift);
        exp += shift;
    }
    while ((a->dp < 0) || (a->d[0] < 5U)) {
        shift = power_shift(-a->dp);
        __libc_decimal_shift(a, shift);
        exp -= shift;
    }
    return exp - 1;
}

/**
 * @funcname decimal_to_parts
 *
 * @description
 * Makes a floating value of a format from a decimal number, rounded by the rule
 * @p{parts->rounding}: the number is normalized, shifted right to the smallest
 * exponent of the format if it is below it (a subnormal value), shifted left by
 * @p{format->frac_bits + 1} bits and rounded to an integer, the significand,
 * and finish() ends the value. A point beyond @p{format->max_dp} overflows, to
 * the value that set_overflow() gives; one below @p{format->min_dp} underflows,
 * to 0, or to the least subnormal value if the rule is away from zero.
 *
 * @params
 * @table
 * @row{a, decimal_t *, [in,out] The decimal number, which is changed.}
 * @row{format, const float_format_t *, [in] The format.}
 * @row{parts, float_parts_t *, [in,out] The value: its rule is read, its
 *   significand, exponent field and @p range are set; it is 0 on entry.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{exp, int32_t, The exponent of the number}
 * @row{emin, int32_t, The smallest exponent of a normal value of the format}
 * @row{inexact, bool, Whether the rounding changed the value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01}: If @p a is 0,
 *   @p decimal_to_parts() shall leave @p parts as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_02}: If @p a is not 0 and
 *   @p{a->dp} is greater than @p{format->max_dp}, @p decimal_to_parts() shall
 *   make @p parts an infinity if @p{parts->rounding} is @p{ROUNDING_NEAREST} or
 *   @p{ROUNDING_AWAY}, and the largest finite value of @p format if it is
 *   @p{ROUNDING_TOWARD_ZERO}, and set @p{parts->range} to @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_02}
 * - @hlrid{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_03}: If @p a is not 0,
 *   @p{a->dp} is less than @p{format->min_dp}, and @p{parts->rounding} is
 *   @p{ROUNDING_NEAREST} or @p{ROUNDING_TOWARD_ZERO}, @p decimal_to_parts()
 *   shall set @p{parts->range} to @p true, leaving its significand and exponent
 *   field 0.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_03,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_08}
 * - @hlrid{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04}: If @p a is not 0, @p{a->dp}
 *   is from @p{format->min_dp} to @p{format->max_dp}, and the value of
 *   @p format to which @p a rounds by the rule @p{parts->rounding} is a finite
 *   normal value, @p decimal_to_parts() shall set the significand and the
 *   exponent field of @p parts to those of that value.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}
 * - @hlrid{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05}: If @p a is not 0, @p{a->dp}
 *   is from @p{format->min_dp} to @p{format->max_dp}, and @p a, rounded by the
 *   rule @p{parts->rounding} to the precision of @p format, is beyond its
 *   largest finite value, @p decimal_to_parts() shall make @p parts an infinity
 *   if the rule is @p{ROUNDING_NEAREST} or @p{ROUNDING_AWAY}, and the largest
 *   finite value of @p format if it is @p{ROUNDING_TOWARD_ZERO}, and set
 *   @p{parts->range} to @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}
 * - @hlrid{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}: If @p a is not 0, @p{a->dp}
 *   is from @p{format->min_dp} to @p{format->max_dp}, and the value of
 *   @p format to which @p a rounds by the rule @p{parts->rounding} is subnormal
 *   or 0, @p decimal_to_parts() shall set the significand and the exponent
 *   field of @p parts to those of that value, and set @p{parts->range} to
 *   @p true if the value differs from @p a, leaving it as it is if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}
 * - @hlrid{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}: If @p a is not 0,
 *   @p{a->dp} is less than @p{format->min_dp}, and @p{parts->rounding} is
 *   @p{ROUNDING_AWAY}, @p decimal_to_parts() shall set the significand of
 *   @p parts to 1, the least subnormal value with its exponent field 0, and
 *   @p{parts->range} to @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_03,
 *     LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01}: If and only if @p{a->nd} is
 *   greater than 0, @p decimal_to_parts() shall change @p parts.
 *   @traced_from{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_02,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_03,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}
 * - @llrid{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_02}: If @p{a->nd} is greater than
 *   0 and @p{a->dp} is greater than @p{format->max_dp}, @p decimal_to_parts()
 *   shall call @p set_overflow() once with @p format and @p parts.
 *   @traced_from{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_02}
 * - @llrid{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_03}: If @p{a->nd} is greater than
 *   0 and @p{a->dp} is less than @p{format->min_dp}, @p decimal_to_parts()
 *   shall set @p{parts->range} to @p true.
 *   @traced_from{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_03,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}
 * - @llrid{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04}: If @p{a->nd} is greater than
 *   0 and @p{a->dp} is from @p{format->min_dp} to @p{format->max_dp},
 *   @p decimal_to_parts() shall call @p normalize() once with @p a and take its
 *   result as the exponent.
 *   @traced_from{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}
 * - @llrid{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05}: If and only if that exponent
 *   is less than @p{format->bias + 1}, @p decimal_to_parts() shall call
 *   @p{__libc_decimal_shift()} with @p a and the exponent minus
 *   @p{format->bias + 1}, and take @p{format->bias + 1} as the exponent.
 *   @traced_from{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}
 * - @llrid{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}: @p decimal_to_parts() shall
 *   then call @p{__libc_decimal_shift()} with @p a and
 *   @p{format->frac_bits + 1}, take as @p inexact whether @p{a->trunc} is
 *   @p true or @p{a->nd} is greater than @p{a->dp}, set @p{a->rounding} to
 *   @p{parts->rounding}, and call @p{__libc_decimal_rounded_integer()} with
 *   @p a and the addresses of @p{parts->hi} and @p{parts->lo}.
 *   @traced_from{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}
 * - @llrid{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}: @p decimal_to_parts() shall
 *   then call @p finish() once with @p format, @p parts, the exponent and
 *   @p inexact.
 *   @traced_from{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}
 * - @llrid{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_08}: If and only if @p{a->nd} is
 *   greater than 0, @p{a->dp} is less than @p{format->min_dp} and
 *   @p{parts->rounding} is @p{ROUNDING_AWAY}, @p decimal_to_parts() shall
 *   first set @p{parts->lo} to 1.
 *   @traced_from{HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_03,
 *     HLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}
 *
 * @design
 * 1. Set @p emin to @p{format->bias + 1}.
 *    @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05}
 * 2. If @p{a->nd} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_01}
 *    1. If @p{a->dp} is greater than @p{format->max_dp}:
 *       @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_02}
 *       1. Call @p set_overflow() with the arguments @p format and @p parts.
 *    2. Otherwise, if @p{a->dp} is less than @p{format->min_dp}:
 *       @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_03},
 *       @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_08}
 *       1. If @p{parts->rounding} is equal to @p{ROUNDING_AWAY}:
 *          @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_08}
 *          1. Set @p{parts->lo} to @p{1U}.
 *       2. Set @p{parts->range} to @p true.
 *          @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_03}
 *    3. Otherwise: @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04},
 *       @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05},
 *       @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06},
 *       @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}
 *       1. Call @p normalize() with the argument @p a, and store the result in
 *          @p exp. @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_04}
 *       2. If @p exp is less than @p emin:
 *          @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_05}
 *          1. Call @p{__libc_decimal_shift()} with the arguments @p a and
 *             @p{exp - emin}.
 *          2. Set @p exp to @p emin.
 *       3. Call @p{__libc_decimal_shift()} with the arguments @p a and
 *          @p{(int32_t)format->frac_bits + 1}.
 *          @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}
 *       4. Set @p inexact to @p{a->trunc || ((int32_t)a->nd > a->dp)}.
 *          @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}
 *       5. Set @p{a->rounding} to @p{parts->rounding}.
 *          @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}
 *       6. Call @p{__libc_decimal_rounded_integer()} with the arguments @p a,
 *          @p{&parts->hi} and @p{&parts->lo}.
 *          @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_06}
 *       7. Call @p finish() with the arguments @p format, @p parts, @p exp and
 *          @p inexact. @llrref{LLRQ_LIBC_STRTOD_DECIMAL_TO_PARTS_07}
 *
 * @calls
 * - set_overflow()
 * - normalize()
 * - `__libc_decimal_shift()`
 * - `__libc_decimal_rounded_integer()`
 * - finish()
 */
static void decimal_to_parts(decimal_t *a, const float_format_t *format,
                             float_parts_t *parts)
{
    int32_t exp;
    int32_t emin = format->bias + 1;
    bool inexact;

    if (a->nd > 0U) {
        if (a->dp > format->max_dp) {
            set_overflow(format, parts);
        } else if (a->dp < format->min_dp) {
            if (parts->rounding == ROUNDING_AWAY) {
                parts->lo = 1U;
            }
            parts->range = true;
        } else {
            exp = normalize(a);
            if (exp < emin) {
                __libc_decimal_shift(a, exp - emin);
                exp = emin;
            }
            __libc_decimal_shift(a, (int32_t) format->frac_bits + 1);
            inexact = a->trunc || ((int32_t) a->nd > a->dp);
            a->rounding = parts->rounding;
            __libc_decimal_rounded_integer(a, &parts->hi, &parts->lo);
            finish(format, parts, exp, inexact);
        }
    }
}

/**
 * @funcname drop_bits
 *
 * @description
 * Shifts the significand of a floating value right by count bits, at most 129
 * of them (all its bits and one), and rounds it by the rule
 * @p{parts->rounding}: the last bit dropped is the guard bit, and the bits
 * dropped before it, with sticky, make the rest; to nearest, ties to even, it
 * is increased when the guard bit is 1 and the rest or its bit 0 is 1, away
 * from zero when the guard bit or the rest is 1, and never toward zero.
 *
 * @params
 * @table
 * @row{parts, float_parts_t *, [in,out] The value: its rule is read, its
 *   significand is shifted and rounded.}
 * @row{count, int64_t, [in] The number of bits dropped, none if 0 or less.}
 * @row{sticky, bool, [in] Whether nonzero bits were dropped below the
 *   significand before.}
 * @endtable
 *
 * @return true if a bit dropped is 1 or sticky is true (the result differs from
 * the value), false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, int64_t, The number of bits dropped so far}
 * @row{guard, bool, The last bit dropped}
 * @row{rest, bool, Whether a bit dropped before it, or sticky, is 1}
 * @row{up, bool, Whether the significand is increased}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_DROP_BITS_01}: If @p sticky is @p false and the
 *   bits of the significand of @p parts below bit @p count are 0, none if
 *   @p count is 0 or less, @p drop_bits() shall shift the significand right by
 *   @p count bits, if @p count is greater than 0, and return @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_DROP_BITS_01, LLRQ_LIBC_STRTOD_DROP_BITS_02,
 *     LLRQ_LIBC_STRTOD_DROP_BITS_05, LLRQ_LIBC_STRTOD_DROP_BITS_06}
 * - @hlrid{HLRQ_LIBC_STRTOD_DROP_BITS_02}: If @p{parts->rounding} is
 *   @p{ROUNDING_NEAREST}, and @p sticky is @p true or a bit of the significand
 *   of @p parts below bit @p count is 1, @p drop_bits() shall set the
 *   significand to it divided by 2 to the power @p count, rounded to the
 *   nearest integer, ties to even, an exact half being rounded up if @p sticky
 *   is @p true, and return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_DROP_BITS_01, LLRQ_LIBC_STRTOD_DROP_BITS_02,
 *     LLRQ_LIBC_STRTOD_DROP_BITS_03, LLRQ_LIBC_STRTOD_DROP_BITS_04}
 * - @hlrid{HLRQ_LIBC_STRTOD_DROP_BITS_03}: If @p{parts->rounding} is
 *   @p{ROUNDING_TOWARD_ZERO}, and @p sticky is @p true or a bit of the
 *   significand of @p parts below bit @p count is 1, @p drop_bits() shall set
 *   the significand to it divided by 2 to the power @p count, without its
 *   fraction, and return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_DROP_BITS_01, LLRQ_LIBC_STRTOD_DROP_BITS_04,
 *     LLRQ_LIBC_STRTOD_DROP_BITS_06}
 * - @hlrid{HLRQ_LIBC_STRTOD_DROP_BITS_04}: If @p{parts->rounding} is
 *   @p{ROUNDING_AWAY}, and @p sticky is @p true or a bit of the significand of
 *   @p parts below bit @p count is 1, @p drop_bits() shall set the significand
 *   to it divided by 2 to the power @p count, without its fraction, plus 1,
 *   and return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_DROP_BITS_01, LLRQ_LIBC_STRTOD_DROP_BITS_03,
 *     LLRQ_LIBC_STRTOD_DROP_BITS_04, LLRQ_LIBC_STRTOD_DROP_BITS_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_DROP_BITS_01}: @p drop_bits() shall repeat,
 *   @p count times but at most 129 times: set @p rest to @p{rest || guard}, set
 *   @p guard to bit 0 of the significand, and shift the significand right by 1
 *   bit, @p guard starting at @p false and @p rest at @p sticky.
 *   @traced_from{HLRQ_LIBC_STRTOD_DROP_BITS_01, HLRQ_LIBC_STRTOD_DROP_BITS_02,
 *     HLRQ_LIBC_STRTOD_DROP_BITS_03, HLRQ_LIBC_STRTOD_DROP_BITS_04}
 * - @llrid{LLRQ_LIBC_STRTOD_DROP_BITS_02}: If @p{parts->rounding} is
 *   @p{ROUNDING_NEAREST}, @p drop_bits() shall then increment @p{parts->lo} if
 *   and only if @p guard is @p true, and @p rest is @p true or bit 0 of the
 *   significand is 1.
 *   @traced_from{HLRQ_LIBC_STRTOD_DROP_BITS_01, HLRQ_LIBC_STRTOD_DROP_BITS_02}
 * - @llrid{LLRQ_LIBC_STRTOD_DROP_BITS_03}: If and only if @p{parts->lo} is 0
 *   after that increment, @p drop_bits() shall increment @p{parts->hi}.
 *   @traced_from{HLRQ_LIBC_STRTOD_DROP_BITS_02, HLRQ_LIBC_STRTOD_DROP_BITS_04}
 * - @llrid{LLRQ_LIBC_STRTOD_DROP_BITS_04}: If @p guard or @p rest is @p true,
 *   @p drop_bits() shall return @p true.
 *   @traced_from{HLRQ_LIBC_STRTOD_DROP_BITS_02, HLRQ_LIBC_STRTOD_DROP_BITS_03,
 *     HLRQ_LIBC_STRTOD_DROP_BITS_04}
 * - @llrid{LLRQ_LIBC_STRTOD_DROP_BITS_05}: If @p guard and @p rest are
 *   @p false, @p drop_bits() shall return @p false.
 *   @traced_from{HLRQ_LIBC_STRTOD_DROP_BITS_01}
 * - @llrid{LLRQ_LIBC_STRTOD_DROP_BITS_06}: If @p{parts->rounding} is not
 *   @p{ROUNDING_NEAREST}, @p drop_bits() shall then increment @p{parts->lo} if
 *   and only if @p{parts->rounding} is @p{ROUNDING_AWAY}, and @p guard or
 *   @p rest is @p true.
 *   @traced_from{HLRQ_LIBC_STRTOD_DROP_BITS_01, HLRQ_LIBC_STRTOD_DROP_BITS_03,
 *     HLRQ_LIBC_STRTOD_DROP_BITS_04}
 *
 * @design
 * 1. Set @p guard to @p false. @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_01}
 * 2. Set @p rest to @p sticky. @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_01}
 * 3. Set @p i to @p 0; then while @p i is less than @p count and @p i is less
 *    than @p 129, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_01}
 *    1. Set @p rest to @p{rest || guard}.
 *    2. Set @p guard to @p{(parts->lo & 1U) != 0U}.
 *    3. Set @p{parts->lo} to @p{(parts->lo >> 1) | (parts->hi << 63)}.
 *    4. Shift @p{parts->hi} right by @p 1 bit.
 * 4. If @p{parts->rounding} is equal to @p{ROUNDING_NEAREST}:
 *    @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_02}
 *    1. Set @p up to @p{guard && (rest || ((parts->lo & 1U) != 0U))}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_06}
 *    1. Set @p up to
 *       @p{(parts->rounding == ROUNDING_AWAY) && (guard || rest)}.
 * 6. If @p up is true: @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_02},
 *    @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_06}
 *    1. Increment @p{parts->lo}.
 *    2. If @p{parts->lo} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_03}
 *       1. Increment @p{parts->hi}.
 * 7. Return @p{guard || rest}. @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_04},
 *    @llrref{LLRQ_LIBC_STRTOD_DROP_BITS_05}
 *
 * @calls
 * None.
 */
static bool drop_bits(float_parts_t *parts, int64_t count, bool sticky)
{
    int64_t i;
    bool guard = false;
    bool rest = sticky;
    bool up;

    for (i = 0; (i < count) && (i < 129); i++) {
        rest = rest || guard;
        guard = (parts->lo & 1U) != 0U;
        parts->lo = (parts->lo >> 1) | (parts->hi << 63);
        parts->hi >>= 1;
    }
    if (parts->rounding == ROUNDING_NEAREST) {
        up = guard && (rest || ((parts->lo & 1U) != 0U));
    } else {
        up = (parts->rounding == ROUNDING_AWAY) && (guard || rest);
    }
    if (up) {
        parts->lo++;
        if (parts->lo == 0U) {
            parts->hi++;
        }
    }
    return guard || rest;
}

/**
 * @funcname round_binary
 *
 * @description
 * Makes a floating value of a format from a hexadecimal number, rounded by the
 * rule @p{parts->rounding}: the significand is the integer of the number
 * shifted so that its highest bit is bit @p{format->frac_bits}, or lower for a
 * subnormal value, and rounded by drop_bits(), and finish() ends the value. A
 * number beyond the exponents of the format overflows, to the value that
 * set_overflow() gives.
 *
 * @params
 * @table
 * @row{number, const hex_number_t *, [in] The number, not 0.}
 * @row{format, const float_format_t *, [in] The format.}
 * @row{parts, float_parts_t *, [in,out] The value: its rule is read, its
 *   significand, exponent field and @p range are set; it is 0 on entry.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{exp, int64_t, The exponent of the value}
 * @row{emin, int64_t, The smallest exponent of a normal value of the format}
 * @row{drop, int64_t, The number of bits of the integer dropped, less than 0
 *   for bits added}
 * @row{i, int64_t, A counter of the bits added}
 * @row{inexact, bool, Whether the rounding changed the value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_ROUND_BINARY_01}: If @p number is not 0 and the
 *   value of @p format to which it rounds by the rule @p{parts->rounding} is a
 *   finite normal value, @p round_binary() shall set the significand and the
 *   exponent field of @p parts to those of that value.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_ROUND_BINARY_01,
 *     LLRQ_LIBC_STRTOD_ROUND_BINARY_03, LLRQ_LIBC_STRTOD_ROUND_BINARY_04,
 *     LLRQ_LIBC_STRTOD_ROUND_BINARY_05}
 * - @hlrid{HLRQ_LIBC_STRTOD_ROUND_BINARY_02}: If @p number is not 0 and,
 *   rounded by the rule @p{parts->rounding} to the precision of @p format, is
 *   beyond its largest finite value, @p round_binary() shall make @p parts an
 *   infinity if the rule is @p{ROUNDING_NEAREST} or @p{ROUNDING_AWAY}, and the
 *   largest finite value of @p format if it is @p{ROUNDING_TOWARD_ZERO}, and
 *   set @p{parts->range} to @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_ROUND_BINARY_01,
 *     LLRQ_LIBC_STRTOD_ROUND_BINARY_02, LLRQ_LIBC_STRTOD_ROUND_BINARY_03,
 *     LLRQ_LIBC_STRTOD_ROUND_BINARY_04, LLRQ_LIBC_STRTOD_ROUND_BINARY_05}
 * - @hlrid{HLRQ_LIBC_STRTOD_ROUND_BINARY_03}: If @p number is not 0 and the
 *   value of @p format to which it rounds by the rule @p{parts->rounding} is
 *   subnormal or 0, @p round_binary() shall set the significand and the
 *   exponent field of @p parts to those of that value, and set
 *   @p{parts->range} to @p true if the value differs from @p number, leaving
 *   it as it is if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_ROUND_BINARY_01,
 *     LLRQ_LIBC_STRTOD_ROUND_BINARY_03, LLRQ_LIBC_STRTOD_ROUND_BINARY_04,
 *     LLRQ_LIBC_STRTOD_ROUND_BINARY_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_ROUND_BINARY_01}: @p round_binary() shall take the
 *   result of @p top_bit() for the integer of @p number plus @p{number->exp} as
 *   the exponent, or @p{format->bias + 1} if that is greater.
 *   @traced_from{HLRQ_LIBC_STRTOD_ROUND_BINARY_01,
 *     HLRQ_LIBC_STRTOD_ROUND_BINARY_02, HLRQ_LIBC_STRTOD_ROUND_BINARY_03}
 * - @llrid{LLRQ_LIBC_STRTOD_ROUND_BINARY_02}: If the exponent minus
 *   @p{format->bias} is greater than or equal to @p{format->exp_ones},
 *   @p round_binary() shall call @p set_overflow() once with @p format and
 *   @p parts.
 *   @traced_from{HLRQ_LIBC_STRTOD_ROUND_BINARY_02}
 * - @llrid{LLRQ_LIBC_STRTOD_ROUND_BINARY_03}: If the exponent minus
 *   @p{format->bias} is less than @p{format->exp_ones}, @p round_binary() shall
 *   copy the integer of @p number to the significand of @p parts and shift it
 *   left by @p{-drop} bits if @p drop, the exponent minus @p{format->frac_bits}
 *   minus @p{number->exp}, is less than 0.
 *   @traced_from{HLRQ_LIBC_STRTOD_ROUND_BINARY_01,
 *     HLRQ_LIBC_STRTOD_ROUND_BINARY_02, HLRQ_LIBC_STRTOD_ROUND_BINARY_03}
 * - @llrid{LLRQ_LIBC_STRTOD_ROUND_BINARY_04}: If the exponent minus
 *   @p{format->bias} is less than @p{format->exp_ones}, @p round_binary() shall
 *   then call @p drop_bits() once with @p parts, @p drop and
 *   @p{number->sticky}.
 *   @traced_from{HLRQ_LIBC_STRTOD_ROUND_BINARY_01,
 *     HLRQ_LIBC_STRTOD_ROUND_BINARY_02, HLRQ_LIBC_STRTOD_ROUND_BINARY_03}
 * - @llrid{LLRQ_LIBC_STRTOD_ROUND_BINARY_05}: If the exponent minus
 *   @p{format->bias} is less than @p{format->exp_ones}, @p round_binary() shall
 *   then call @p finish() once with @p format, @p parts, the exponent and the
 *   result of @p drop_bits().
 *   @traced_from{HLRQ_LIBC_STRTOD_ROUND_BINARY_01,
 *     HLRQ_LIBC_STRTOD_ROUND_BINARY_02, HLRQ_LIBC_STRTOD_ROUND_BINARY_03}
 *
 * @design
 * 1. Call @p top_bit() with the arguments @p{number->hi} and @p{number->lo},
 *    and set @p exp to the result plus @p{number->exp}.
 *    @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_01}
 * 2. Set @p emin to @p{(int64_t)format->bias + 1}.
 *    @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_01}
 * 3. If @p exp is less than @p emin: @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_01}
 *    1. Set @p exp to @p emin.
 * 4. If @p{exp - format->bias} is greater than or equal to
 *    @p{(int64_t)format->exp_ones}: @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_02}
 *    1. Call @p set_overflow() with the arguments @p format and @p parts.
 * 5. Otherwise: @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_03},
 *    @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_04},
 *    @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_05}
 *    1. Set @p{parts->hi} to @p{number->hi}.
 *       @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_03}
 *    2. Set @p{parts->lo} to @p{number->lo}.
 *       @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_03}
 *    3. Set @p drop to @p{exp - (int64_t)format->frac_bits - number->exp}.
 *       @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_03},
 *       @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_04}
 *    4. Set @p i to @p drop; then while @p i is less than @p 0, repeat (after
 *       each pass: increment @p i): @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_03}
 *       1. Set @p{parts->hi} to @p{(parts->hi << 1) | (parts->lo >> 63)}.
 *       2. Shift @p{parts->lo} left by @p 1 bit.
 *    5. Call @p drop_bits() with the arguments @p parts, @p drop and
 *       @p{number->sticky}, and store the result in @p inexact.
 *       @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_04}
 *    6. Call @p finish() with the arguments @p format, @p parts,
 *       @p{(int32_t)exp} and @p inexact.
 *       @llrref{LLRQ_LIBC_STRTOD_ROUND_BINARY_05}
 *
 * @calls
 * - top_bit()
 * - set_overflow()
 * - drop_bits()
 * - finish()
 */
static void round_binary(const hex_number_t *number,
                         const float_format_t *format, float_parts_t *parts)
{
    int64_t exp = (int64_t) top_bit(number->hi, number->lo) + number->exp;
    int64_t emin = (int64_t) format->bias + 1;
    int64_t drop;
    int64_t i;
    bool inexact;

    if (exp < emin) {
        exp = emin;
    }
    if ((exp - format->bias) >= (int64_t) format->exp_ones) {
        set_overflow(format, parts);
    } else {
        parts->hi = number->hi;
        parts->lo = number->lo;
        drop = exp - (int64_t) format->frac_bits - number->exp;
        for (i = drop; i < 0; i++) {
            parts->hi = (parts->hi << 1) | (parts->lo >> 63);
            parts->lo <<= 1;
        }
        inexact = drop_bits(parts, drop, number->sticky);
        finish(format, parts, (int32_t) exp, inexact);
    }
}

/**
 * @funcname put_bits
 *
 * @description
 * Sets bits of the bytes of a floating value from the low bits of a value: bit
 * i of the value, for i below count, goes to bit pos + i of the bytes, counted
 * from bit 0 of the first byte; the bits are ORed into the bytes.
 *
 * @params
 * @table
 * @row{bytes, uint8_t *, [in,out] The bytes.}
 * @row{pos, uint32_t, [in] The index of the first bit set.}
 * @row{value, uint64_t, [in] The value.}
 * @row{count, uint32_t, [in] The number of bits, at most 64.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of the bit of the value}
 * @row{bit, uint32_t, The index of the bit of the bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_PUT_BITS_01}: If @p count is at most 64 and
 *   @p bytes holds bit @p{pos + count - 1U}, @p put_bits() shall set, for each
 *   @p i below @p count with bit @p i of @p value set, bit @p{(pos + i) % 8U}
 *   of @p{bytes[(pos + i) / 8U]}, leaving the other bits of @p bytes as they
 *   are.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_PUT_BITS_01, LLRQ_LIBC_STRTOD_PUT_BITS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_PUT_BITS_01}: @p put_bits() shall test the bits 0
 *   to @p{count - 1U} of @p value.
 *   @traced_from{HLRQ_LIBC_STRTOD_PUT_BITS_01}
 * - @llrid{LLRQ_LIBC_STRTOD_PUT_BITS_02}: If and only if bit @p i of @p value
 *   is set, @p put_bits() shall set bit @p{(pos + i) % 8U} of
 *   @p{bytes[(pos + i) / 8U]}.
 *   @traced_from{HLRQ_LIBC_STRTOD_PUT_BITS_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p count, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_LIBC_STRTOD_PUT_BITS_01}
 *    1. If @p{(value >> i) & 1U} is not equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_STRTOD_PUT_BITS_02}
 *       1. Set @p bit to @p{pos + i}.
 *       2. Set the bits @p{(uint8_t)(1U << (bit % 8U))} in @p{bytes[bit / 8U]}.
 *
 * @calls
 * None.
 */
static void put_bits(uint8_t *bytes, uint32_t pos, uint64_t value,
                     uint32_t count)
{
    uint32_t i;
    uint32_t bit;

    for (i = 0U; i < count; i++) {
        if (((value >> i) & 1U) != 0U) {
            bit = pos + i;
            bytes[bit / 8U] |= (uint8_t) (1U << (bit % 8U));
        }
    }
}

/**
 * @funcname assemble
 *
 * @description
 * Writes the bytes of a floating value of a format: the fraction field from the
 * significand (its bits below @p{format->frac_bits}, or all of them for the
 * long double of x86_64), then the exponent field, then the sign; the bits
 * after them are 0.
 *
 * @params
 * @table
 * @row{format, const float_format_t *, [in] The format.}
 * @row{parts, const float_parts_t *, [in] The value.}
 * @row{bytes, uint8_t *, [out] Set to the @p{FLOAT_BYTES} bytes of the value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_ASSEMBLE_01}: @p assemble() shall set the
 *   @p{FLOAT_BYTES} bytes at @p bytes to: the low @p{format->field_bits} bits
 *   of the significand of @p parts from bit 0, then @p{parts->biased} in the
 *   next @p{format->exp_bits} bits, then a bit 1 if @p{parts->negative} is
 *   @p true and 0 if not, and 0 in the other bits.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_ASSEMBLE_01, LLRQ_LIBC_STRTOD_ASSEMBLE_02,
 *     LLRQ_LIBC_STRTOD_ASSEMBLE_03, LLRQ_LIBC_STRTOD_ASSEMBLE_04,
 *     LLRQ_LIBC_STRTOD_ASSEMBLE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_ASSEMBLE_01}: @p assemble() shall set the
 *   @p{FLOAT_BYTES} bytes at @p bytes to 0.
 *   @traced_from{HLRQ_LIBC_STRTOD_ASSEMBLE_01}
 * - @llrid{LLRQ_LIBC_STRTOD_ASSEMBLE_02}: If @p{format->field_bits} is greater
 *   than 64, @p assemble() shall call @p put_bits() with @p bytes, 0,
 *   @p{parts->lo} and 64, then with @p bytes, 64, @p{parts->hi} and
 *   @p{format->field_bits - 64U}.
 *   @traced_from{HLRQ_LIBC_STRTOD_ASSEMBLE_01}
 * - @llrid{LLRQ_LIBC_STRTOD_ASSEMBLE_03}: If @p{format->field_bits} is less
 *   than or equal to 64, @p assemble() shall call @p put_bits() once with
 *   @p bytes, 0, @p{parts->lo} and @p{format->field_bits}.
 *   @traced_from{HLRQ_LIBC_STRTOD_ASSEMBLE_01}
 * - @llrid{LLRQ_LIBC_STRTOD_ASSEMBLE_04}: @p assemble() shall then call
 *   @p put_bits() with @p bytes, @p{format->field_bits}, @p{parts->biased} and
 *   @p{format->exp_bits}.
 *   @traced_from{HLRQ_LIBC_STRTOD_ASSEMBLE_01}
 * - @llrid{LLRQ_LIBC_STRTOD_ASSEMBLE_05}: If and only if @p{parts->negative} is
 *   @p true, @p assemble() shall then call @p put_bits() with @p bytes,
 *   @p{format->field_bits + format->exp_bits}, 1 and 1.
 *   @traced_from{HLRQ_LIBC_STRTOD_ASSEMBLE_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p{FLOAT_BYTES}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_LIBC_STRTOD_ASSEMBLE_01}
 *    1. Set @p{bytes[i]} to @p{0U}.
 * 2. If @p{format->field_bits} is greater than @p{64U}:
 *    @llrref{LLRQ_LIBC_STRTOD_ASSEMBLE_02}
 *    1. Call @p put_bits() with the arguments @p bytes, @p{0U}, @p{parts->lo}
 *       and @p{64U}.
 *    2. Call @p put_bits() with the arguments @p bytes, @p{64U}, @p{parts->hi}
 *       and @p{format->field_bits - 64U}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_STRTOD_ASSEMBLE_03}
 *    1. Call @p put_bits() with the arguments @p bytes, @p{0U}, @p{parts->lo}
 *       and @p{format->field_bits}.
 * 4. Call @p put_bits() with the arguments @p bytes, @p{format->field_bits},
 *    @p{parts->biased} and @p{format->exp_bits}.
 *    @llrref{LLRQ_LIBC_STRTOD_ASSEMBLE_04}
 * 5. If @p{parts->negative} is true: @llrref{LLRQ_LIBC_STRTOD_ASSEMBLE_05}
 *    1. Call @p put_bits() with the arguments @p bytes,
 *       @p{format->field_bits + format->exp_bits}, @p{1U} and @p{1U}.
 *
 * @calls
 * - put_bits()
 */
static void assemble(const float_format_t *format, const float_parts_t *parts,
                     uint8_t *bytes)
{
    uint32_t i;

    for (i = 0U; i < FLOAT_BYTES; i++) {
        bytes[i] = 0U;
    }
    if (format->field_bits > 64U) {
        put_bits(bytes, 0U, parts->lo, 64U);
        put_bits(bytes, 64U, parts->hi, format->field_bits - 64U);
    } else {
        put_bits(bytes, 0U, parts->lo, format->field_bits);
    }
    put_bits(bytes, format->field_bits, parts->biased, format->exp_bits);
    if (parts->negative) {
        put_bits(bytes, format->field_bits + format->exp_bits, 1U, 1U);
    }
}

/**
 * @funcname convert
 *
 * @description
 * Converts the number that scan() found to a floating value of a format,
 * rounded in the current rounding direction, writes its bytes, sets errno to
 * ERANGE if it overflowed or underflowed, and stores the end of the number at
 * *endptr: the work of strtod(), strtof() and strtold().
 *
 * @params
 * @table
 * @row{subject, const number_subject_t *, [in] The number.}
 * @row{endptr, char **, [out] Where the address of the byte after the number,
 *   or the string if there is none, is stored, or NULL.}
 * @row{format, const float_format_t *, [in] The format.}
 * @row{a, decimal_t *, [in,out] The decimal number into which a decimal number
 *   is read: its digits and @p size are read, the rest is set.}
 * @row{bytes, uint8_t *, [out] Set to the @p{FLOAT_BYTES} bytes of the value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{number, hex_number_t, The hexadecimal number read}
 * @row{parts, float_parts_t, The value being made}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_CONVERT_01}: If @p{subject->form} is
 *   @p{NUMBER_DECIMAL} or @p{NUMBER_HEX} and the value of @p format to which
 *   the number at @p{subject->digits}, with the sign of @p{subject->negative},
 *   rounds in the current rounding direction is finite, and normal or equal to
 *   the number, @p convert() shall write the bytes of that value at @p bytes,
 *   and store @p{subject->end} at @p{*endptr} if @p endptr is not @p NULL,
 *   without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_CONVERT_01, LLRQ_LIBC_STRTOD_CONVERT_02,
 *     LLRQ_LIBC_STRTOD_CONVERT_03, LLRQ_LIBC_STRTOD_CONVERT_04,
 *     LLRQ_LIBC_STRTOD_CONVERT_09, LLRQ_LIBC_STRTOD_CONVERT_10}
 * - @hlrid{HLRQ_LIBC_STRTOD_CONVERT_02}: If @p{subject->form} is
 *   @p{NUMBER_DECIMAL} or @p{NUMBER_HEX}, the number at @p{subject->digits},
 *   with the sign of @p{subject->negative}, rounded to the precision of
 *   @p format in the current rounding direction, is beyond the largest finite
 *   value of @p format, and that direction is @p{FE_TONEAREST}, @p{FE_UPWARD}
 *   for a positive number or @p{FE_DOWNWARD} for a negative one, @p convert()
 *   shall write the bytes of the infinity of that sign at @p bytes, set
 *   @p errno to @p{ERANGE}, and store @p{subject->end} at @p{*endptr} if
 *   @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_CONVERT_01, LLRQ_LIBC_STRTOD_CONVERT_02,
 *     LLRQ_LIBC_STRTOD_CONVERT_03, LLRQ_LIBC_STRTOD_CONVERT_04,
 *     LLRQ_LIBC_STRTOD_CONVERT_08, LLRQ_LIBC_STRTOD_CONVERT_09,
 *     LLRQ_LIBC_STRTOD_CONVERT_10}
 * - @hlrid{HLRQ_LIBC_STRTOD_CONVERT_03}: If @p{subject->form} is
 *   @p{NUMBER_DECIMAL} or @p{NUMBER_HEX} and the value of @p format to which
 *   the number at @p{subject->digits}, with the sign of @p{subject->negative},
 *   rounds in the current rounding direction is subnormal or 0 and differs
 *   from the number, @p convert() shall write the bytes of that value at
 *   @p bytes, set @p errno to @p{ERANGE}, and store @p{subject->end} at
 *   @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_CONVERT_01, LLRQ_LIBC_STRTOD_CONVERT_02,
 *     LLRQ_LIBC_STRTOD_CONVERT_03, LLRQ_LIBC_STRTOD_CONVERT_04,
 *     LLRQ_LIBC_STRTOD_CONVERT_08, LLRQ_LIBC_STRTOD_CONVERT_09,
 *     LLRQ_LIBC_STRTOD_CONVERT_10}
 * - @hlrid{HLRQ_LIBC_STRTOD_CONVERT_04}: If @p{subject->form} is
 *   @p{NUMBER_INFINITY}, @p convert() shall write at @p bytes the bytes of the
 *   infinity of @p format with the sign of @p{subject->negative}, and store
 *   @p{subject->end} at @p{*endptr} if @p endptr is not @p NULL, without
 *   changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_CONVERT_01, LLRQ_LIBC_STRTOD_CONVERT_05,
 *     LLRQ_LIBC_STRTOD_CONVERT_09, LLRQ_LIBC_STRTOD_CONVERT_10}
 * - @hlrid{HLRQ_LIBC_STRTOD_CONVERT_05}: If @p{subject->form} is
 *   @p{NUMBER_NAN}, @p convert() shall write at @p bytes the bytes of the quiet
 *   NaN of @p format whose significand is 2 to the power @p{format->frac_bits}
 *   plus 2 to the power @p{format->frac_bits - 1U}, with the sign of
 *   @p{subject->negative}, and store @p{subject->end} at @p{*endptr} if
 *   @p endptr is not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_CONVERT_01, LLRQ_LIBC_STRTOD_CONVERT_06,
 *     LLRQ_LIBC_STRTOD_CONVERT_09, LLRQ_LIBC_STRTOD_CONVERT_10}
 * - @hlrid{HLRQ_LIBC_STRTOD_CONVERT_06}: If @p{subject->form} is
 *   @p{NUMBER_NONE}, @p convert() shall write the bytes of 0 at @p bytes, and
 *   store @p{subject->end} at @p{*endptr} if @p endptr is not @p NULL, without
 *   changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_CONVERT_01, LLRQ_LIBC_STRTOD_CONVERT_07,
 *     LLRQ_LIBC_STRTOD_CONVERT_09, LLRQ_LIBC_STRTOD_CONVERT_10}
 * - @hlrid{HLRQ_LIBC_STRTOD_CONVERT_07}: If @p{subject->form} is
 *   @p{NUMBER_DECIMAL} or @p{NUMBER_HEX}, the number at @p{subject->digits},
 *   with the sign of @p{subject->negative}, rounded to the precision of
 *   @p format in the current rounding direction, is beyond the largest finite
 *   value of @p format, and that direction is @p{FE_TOWARDZERO}, @p{FE_UPWARD}
 *   for a negative number or @p{FE_DOWNWARD} for a positive one, @p convert()
 *   shall write the bytes of the largest finite value of @p format with that
 *   sign at @p bytes, set @p errno to @p{ERANGE}, and store @p{subject->end} at
 *   @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_CONVERT_01, LLRQ_LIBC_STRTOD_CONVERT_02,
 *     LLRQ_LIBC_STRTOD_CONVERT_03, LLRQ_LIBC_STRTOD_CONVERT_04,
 *     LLRQ_LIBC_STRTOD_CONVERT_08, LLRQ_LIBC_STRTOD_CONVERT_09,
 *     LLRQ_LIBC_STRTOD_CONVERT_10}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_01}: @p convert() shall start @p parts with
 *   a significand and an exponent field of 0, @p{parts.range} @p false,
 *   @p{parts.negative} @p{subject->negative}, and @p{parts.rounding} the result
 *   of @p{__libc_decimal_rounding()}, called once with @p{subject->negative}.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_01, HLRQ_LIBC_STRTOD_CONVERT_02,
 *     HLRQ_LIBC_STRTOD_CONVERT_03, HLRQ_LIBC_STRTOD_CONVERT_04,
 *     HLRQ_LIBC_STRTOD_CONVERT_05, HLRQ_LIBC_STRTOD_CONVERT_06,
 *     HLRQ_LIBC_STRTOD_CONVERT_07}
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_02}: If @p{subject->form} is
 *   @p{NUMBER_DECIMAL}, @p convert() shall call @p parse_decimal() once with
 *   @p{subject->digits} and @p a, then @p decimal_to_parts() once with @p a,
 *   @p format and the address of @p parts.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_01, HLRQ_LIBC_STRTOD_CONVERT_02,
 *     HLRQ_LIBC_STRTOD_CONVERT_03, HLRQ_LIBC_STRTOD_CONVERT_07}
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_03}: If @p{subject->form} is
 *   @p{NUMBER_HEX}, @p convert() shall call @p parse_hex() once with
 *   @p{subject->digits} and the address of @p number.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_01, HLRQ_LIBC_STRTOD_CONVERT_02,
 *     HLRQ_LIBC_STRTOD_CONVERT_03, HLRQ_LIBC_STRTOD_CONVERT_07}
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_04}: If and only if @p{subject->form} is
 *   @p{NUMBER_HEX} and the integer of @p number is not 0, @p convert() shall
 *   call @p round_binary() once with the address of @p number, @p format and
 *   the address of @p parts.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_01, HLRQ_LIBC_STRTOD_CONVERT_02,
 *     HLRQ_LIBC_STRTOD_CONVERT_03, HLRQ_LIBC_STRTOD_CONVERT_07}
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_05}: If @p{subject->form} is
 *   @p{NUMBER_INFINITY}, @p convert() shall call @p set_infinity() once with
 *   @p format and the address of @p parts.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_04}
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_06}: If @p{subject->form} is
 *   @p{NUMBER_NAN}, @p convert() shall call @p set_infinity() once with
 *   @p format and the address of @p parts, then @p set_bit() once with the
 *   address of @p parts and @p{format->frac_bits - 1U}.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_05}
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_07}: If @p{subject->form} is
 *   @p{NUMBER_NONE}, @p convert() shall leave @p parts as it is.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_06}
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_08}: If and only if @p{parts.range} is then
 *   @p true, @p convert() shall set @p errno to @p{ERANGE}.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_02, HLRQ_LIBC_STRTOD_CONVERT_03,
 *     HLRQ_LIBC_STRTOD_CONVERT_07}
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_09}: @p convert() shall then call
 *   @p assemble() once with @p format, the address of @p parts and @p bytes.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_01, HLRQ_LIBC_STRTOD_CONVERT_02,
 *     HLRQ_LIBC_STRTOD_CONVERT_03, HLRQ_LIBC_STRTOD_CONVERT_04,
 *     HLRQ_LIBC_STRTOD_CONVERT_05, HLRQ_LIBC_STRTOD_CONVERT_06,
 *     HLRQ_LIBC_STRTOD_CONVERT_07}
 * - @llrid{LLRQ_LIBC_STRTOD_CONVERT_10}: If and only if @p endptr is not
 *   @p NULL, @p convert() shall then store @p{subject->end} at @p{*endptr}.
 *   @traced_from{HLRQ_LIBC_STRTOD_CONVERT_01, HLRQ_LIBC_STRTOD_CONVERT_02,
 *     HLRQ_LIBC_STRTOD_CONVERT_03, HLRQ_LIBC_STRTOD_CONVERT_04,
 *     HLRQ_LIBC_STRTOD_CONVERT_05, HLRQ_LIBC_STRTOD_CONVERT_06,
 *     HLRQ_LIBC_STRTOD_CONVERT_07}
 *
 * @design
 * 1. Set the members of @p parts to @p{0U}, @p{0U}, @p{0U}, @p false,
 *    @p false and @p{ROUNDING_NEAREST}. @llrref{LLRQ_LIBC_STRTOD_CONVERT_01}
 * 2. Set @p{parts.negative} to @p{subject->negative}.
 *    @llrref{LLRQ_LIBC_STRTOD_CONVERT_01}
 * 3. Call @p{__libc_decimal_rounding()} with the argument
 *    @p{subject->negative}, and store the result in @p{parts.rounding}.
 *    @llrref{LLRQ_LIBC_STRTOD_CONVERT_01}
 * 4. Depending on @p{subject->form}: @llrref{LLRQ_LIBC_STRTOD_CONVERT_02},
 *    @llrref{LLRQ_LIBC_STRTOD_CONVERT_03},
 *    @llrref{LLRQ_LIBC_STRTOD_CONVERT_04},
 *    @llrref{LLRQ_LIBC_STRTOD_CONVERT_05},
 *    @llrref{LLRQ_LIBC_STRTOD_CONVERT_06}, @llrref{LLRQ_LIBC_STRTOD_CONVERT_07}
 *    1. Case @p{NUMBER_DECIMAL}: @llrref{LLRQ_LIBC_STRTOD_CONVERT_02}
 *       1. Call @p parse_decimal() with the arguments @p{subject->digits} and
 *          @p a.
 *       2. Call @p decimal_to_parts() with the arguments @p a, @p format and
 *          @p{&parts}.
 *       3. Leave the switch.
 *    2. Case @p{NUMBER_HEX}: @llrref{LLRQ_LIBC_STRTOD_CONVERT_03},
 *       @llrref{LLRQ_LIBC_STRTOD_CONVERT_04}
 *       1. Call @p parse_hex() with the arguments @p{subject->digits} and
 *          @p{&number}. @llrref{LLRQ_LIBC_STRTOD_CONVERT_03}
 *       2. If @p{number.hi} is not equal to @p{0U} or @p{number.lo} is not
 *          equal to @p{0U}: @llrref{LLRQ_LIBC_STRTOD_CONVERT_04}
 *          1. Call @p round_binary() with the arguments @p{&number}, @p format
 *             and @p{&parts}.
 *       3. Leave the switch.
 *    3. Case @p{NUMBER_INFINITY}: @llrref{LLRQ_LIBC_STRTOD_CONVERT_05}
 *       1. Call @p set_infinity() with the arguments @p format and @p{&parts}.
 *       2. Leave the switch.
 *    4. Case @p{NUMBER_NAN}: @llrref{LLRQ_LIBC_STRTOD_CONVERT_06}
 *       1. Call @p set_infinity() with the arguments @p format and @p{&parts}.
 *       2. Call @p set_bit() with the arguments @p{&parts} and
 *          @p{format->frac_bits - 1U}.
 *       3. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_LIBC_STRTOD_CONVERT_07}
 *       1. Leave the switch.
 * 5. If @p{parts.range} is true: @llrref{LLRQ_LIBC_STRTOD_CONVERT_08}
 *    1. Set @p errno to @p{ERANGE}.
 * 6. Call @p assemble() with the arguments @p format, @p{&parts} and @p bytes.
 *    @llrref{LLRQ_LIBC_STRTOD_CONVERT_09}
 * 7. If @p endptr is not @p NULL: @llrref{LLRQ_LIBC_STRTOD_CONVERT_10}
 *    1. Set @p{*endptr} to @p{subject->end}, as @p{char *}.
 *
 * @calls
 * - `__libc_decimal_rounding()`
 * - parse_decimal()
 * - decimal_to_parts()
 * - parse_hex()
 * - round_binary()
 * - set_infinity()
 * - set_bit()
 * - `__errno_location()`
 * - assemble()
 */
static void convert(const number_subject_t *subject, char **endptr,
                    const float_format_t *format, decimal_t *a,
                    uint8_t *bytes)
{
    hex_number_t number;
    float_parts_t parts = { 0U, 0U, 0U, false, false, ROUNDING_NEAREST };

    parts.negative = subject->negative;
    parts.rounding = __libc_decimal_rounding(subject->negative);
    switch (subject->form) {
    case NUMBER_DECIMAL:
        parse_decimal(subject->digits, a);
        decimal_to_parts(a, format, &parts);
        break;
    case NUMBER_HEX:
        parse_hex(subject->digits, &number);
        if ((number.hi != 0U) || (number.lo != 0U)) {
            round_binary(&number, format, &parts);
        }
        break;
    case NUMBER_INFINITY:
        set_infinity(format, &parts);
        break;
    case NUMBER_NAN:
        set_infinity(format, &parts);
        set_bit(&parts, format->frac_bits - 1U);
        break;
    default:
        /* No number: 0. */
        break;
    }
    if (parts.range) {
        errno = ERANGE;
    }
    assemble(format, &parts, bytes);
    if (endptr != NULL) {
        /*
         * MISRA C:2025 Rule 11.8 deviation: the standard strto*()
         * functions return the end of the number as a pointer to char
         * into the string they get as a pointer to const.
         */
        *endptr = (char *) subject->end;
    }
}

/**
 * @funcname strtod
 *
 * @description
 * Converts the number at the start of a string, after its white space, to a
 * double, rounded in the current rounding direction (C standard,
 * POSIX.1-2024): a decimal number, 0x or 0X and a hexadecimal number, INF or
 * INFINITY, or NAN with an optional sequence in parentheses, in any case, after
 * an optional sign. A value beyond the range of a double gives HUGE_VAL with
 * its sign, or the largest finite double with its sign if the direction
 * rounds it toward zero, and sets errno to ERANGE, as does a subnormal or 0
 * value that differs from the number.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the number,
 *   or nptr if there is none, is stored, or NULL.}
 * @endtable
 *
 * @return The value of the number, HUGE_VAL or the largest finite double with
 * its sign if it overflows, or 0 if there is none.
 *
 * @globals
 * @table
 * @row{double_format, const float_format_t, The format of double}
 * @endtable
 *
 * @locals
 * @table
 * @row{digits, uint8_t[DECIMAL_DIGITS_SHORT + DECIMAL_SHIFT_DIGITS], The digits
 *   of the decimal number}
 * @row{a, decimal_t, The decimal number read}
 * @row{subject, number_subject_t, The number found}
 * @row{value, float_bytes_t, The value and its bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOD_01}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), and the double to
 *   which it rounds in the current rounding direction is finite, and normal or
 *   equal to the number, @p strtod() shall return that value and store at
 *   @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after the
 *   number, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOD_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOD_02}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), the number, rounded
 *   to the precision of a double in the current rounding direction, is beyond
 *   the largest finite double, and that direction is @p{FE_TONEAREST},
 *   @p{FE_UPWARD} for a positive number or @p{FE_DOWNWARD} for a negative one,
 *   @p strtod() shall return @p{HUGE_VAL} with the sign of the number, set
 *   @p errno to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not
 *   @p NULL, the address of the byte after the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOD_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOD_03}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), and the double to
 *   which it rounds in the current rounding direction is subnormal or 0 and
 *   differs from the number, @p strtod() shall return that value, set @p errno
 *   to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not @p NULL, the
 *   address of the byte after the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOD_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOD_04}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, the letters INF in
 *   any case, @p strtod() shall return the infinity with the sign of the
 *   number, and store at @p{*endptr}, if @p endptr is not @p NULL, the address
 *   of the byte after the letters INFINITY in any case if they follow, and
 *   after INF if not, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOD_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOD_05}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, the letters NAN in
 *   any case, @p strtod() shall return a quiet NaN, negative after @p{'-'}, and
 *   store at @p{*endptr}, if @p endptr is not @p NULL, the address of the byte
 *   after a sequence of @p{'('}, letters, digits and @p{'_'}, and @p{')'} that
 *   follows NAN, or after NAN if none does, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOD_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOD_06}: If @p nptr holds none of these after
 *   its leading white-space bytes, @p strtod() shall return 0 and store @p nptr
 *   at @p{*endptr} if @p endptr is not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOD_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOD_07}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), the number, rounded
 *   to the precision of a double in the current rounding direction, is beyond
 *   the largest finite double, and that direction is @p{FE_TOWARDZERO},
 *   @p{FE_UPWARD} for a negative number or @p{FE_DOWNWARD} for a positive one,
 *   @p strtod() shall return the largest finite double with the sign of the
 *   number, set @p errno to @p{ERANGE}, and store at @p{*endptr}, if @p endptr
 *   is not @p NULL, the address of the byte after the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOD_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_STRTOD_01}: @p strtod() shall call @p scan() once
 *   with @p nptr and the address of @p subject, then @p convert() once with the
 *   address of @p subject, @p endptr, the address of @p{double_format}, the
 *   address of @p a, a decimal number of @p{DECIMAL_DIGITS_SHORT} digits in
 *   @p digits, and @p{value.bytes}, and return @p{value.d}.
 *   @traced_from{HLRQ_LIBC_STRTOD_STRTOD_01, HLRQ_LIBC_STRTOD_STRTOD_02,
 *     HLRQ_LIBC_STRTOD_STRTOD_03, HLRQ_LIBC_STRTOD_STRTOD_04,
 *     HLRQ_LIBC_STRTOD_STRTOD_05, HLRQ_LIBC_STRTOD_STRTOD_06,
 *     HLRQ_LIBC_STRTOD_STRTOD_07}
 *
 * @design
 * 1. Set the members of @p a to @p digits, @p{DECIMAL_DIGITS_SHORT}, @p{0U},
 *    @p 0, @p false and @p{ROUNDING_NEAREST}.
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOD_01}
 * 2. Call @p scan() with the arguments @p nptr and @p{&subject}.
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOD_01}
 * 3. Call @p convert() with the arguments @p{&subject}, @p endptr,
 *    @p{&double_format}, @p{&a} and @p{value.bytes}.
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOD_01}
 * 4. Return @p{value.d}. @llrref{LLRQ_LIBC_STRTOD_STRTOD_01}
 *
 * @calls
 * - scan()
 * - convert()
 */
double strtod(const char *nptr, char **endptr)
{
    uint8_t digits[DECIMAL_DIGITS_SHORT + DECIMAL_SHIFT_DIGITS];
    decimal_t a = { digits, DECIMAL_DIGITS_SHORT, 0U, 0, false,
                    ROUNDING_NEAREST };
    number_subject_t subject;
    float_bytes_t value;

    scan(nptr, &subject);
    convert(&subject, endptr, &double_format, &a, value.bytes);
    return value.d;
}

/**
 * @funcname strtof
 *
 * @description
 * Converts the number at the start of a string, after its white space, to a
 * float, rounded in the current rounding direction (C standard,
 * POSIX.1-2024): a decimal number, 0x or 0X and a hexadecimal number, INF or
 * INFINITY, or NAN with an optional sequence in parentheses, in any case, after
 * an optional sign. A value beyond the range of a float gives HUGE_VALF with
 * its sign, or the largest finite float with its sign if the direction rounds
 * it toward zero, and sets errno to ERANGE, as does a subnormal or 0 value that
 * differs from the number.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the number,
 *   or nptr if there is none, is stored, or NULL.}
 * @endtable
 *
 * @return The value of the number, HUGE_VALF or the largest finite float with
 * its sign if it overflows, or 0 if there is none.
 *
 * @globals
 * @table
 * @row{float_format, const float_format_t, The format of float}
 * @endtable
 *
 * @locals
 * @table
 * @row{digits, uint8_t[DECIMAL_DIGITS_SHORT + DECIMAL_SHIFT_DIGITS], The digits
 *   of the decimal number}
 * @row{a, decimal_t, The decimal number read}
 * @row{subject, number_subject_t, The number found}
 * @row{value, float_bytes_t, The value and its bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOF_01}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), and the float to
 *   which it rounds in the current rounding direction is finite, and normal or
 *   equal to the number, @p strtof() shall return that value and store at
 *   @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after the
 *   number, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOF_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOF_02}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), the number, rounded
 *   to the precision of a float in the current rounding direction, is beyond
 *   the largest finite float, and that direction is @p{FE_TONEAREST},
 *   @p{FE_UPWARD} for a positive number or @p{FE_DOWNWARD} for a negative one,
 *   @p strtof() shall return @p{HUGE_VALF} with the sign of the number, set
 *   @p errno to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not
 *   @p NULL, the address of the byte after the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOF_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOF_03}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), and the float to
 *   which it rounds in the current rounding direction is subnormal or 0 and
 *   differs from the number, @p strtof() shall return that value, set @p errno
 *   to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not @p NULL, the
 *   address of the byte after the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOF_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOF_04}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, the letters INF in
 *   any case, @p strtof() shall return the infinity with the sign of the
 *   number, and store at @p{*endptr}, if @p endptr is not @p NULL, the address
 *   of the byte after the letters INFINITY in any case if they follow, and
 *   after INF if not, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOF_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOF_05}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, the letters NAN in
 *   any case, @p strtof() shall return a quiet NaN, negative after @p{'-'}, and
 *   store at @p{*endptr}, if @p endptr is not @p NULL, the address of the byte
 *   after a sequence of @p{'('}, letters, digits and @p{'_'}, and @p{')'} that
 *   follows NAN, or after NAN if none does, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOF_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOF_06}: If @p nptr holds none of these after
 *   its leading white-space bytes, @p strtof() shall return 0 and store @p nptr
 *   at @p{*endptr} if @p endptr is not @p NULL, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOF_01}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOF_07}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), the number, rounded
 *   to the precision of a float in the current rounding direction, is beyond
 *   the largest finite float, and that direction is @p{FE_TOWARDZERO},
 *   @p{FE_UPWARD} for a negative number or @p{FE_DOWNWARD} for a positive one,
 *   @p strtof() shall return the largest finite float with the sign of the
 *   number, set @p errno to @p{ERANGE}, and store at @p{*endptr}, if @p endptr
 *   is not @p NULL, the address of the byte after the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_STRTOF_01}: @p strtof() shall call @p scan() once
 *   with @p nptr and the address of @p subject, then @p convert() once with the
 *   address of @p subject, @p endptr, the address of @p{float_format}, the
 *   address of @p a, a decimal number of @p{DECIMAL_DIGITS_SHORT} digits in
 *   @p digits, and @p{value.bytes}, and return @p{value.f}.
 *   @traced_from{HLRQ_LIBC_STRTOD_STRTOF_01, HLRQ_LIBC_STRTOD_STRTOF_02,
 *     HLRQ_LIBC_STRTOD_STRTOF_03, HLRQ_LIBC_STRTOD_STRTOF_04,
 *     HLRQ_LIBC_STRTOD_STRTOF_05, HLRQ_LIBC_STRTOD_STRTOF_06,
 *     HLRQ_LIBC_STRTOD_STRTOF_07}
 *
 * @design
 * 1. Set the members of @p a to @p digits, @p{DECIMAL_DIGITS_SHORT}, @p{0U},
 *    @p 0, @p false and @p{ROUNDING_NEAREST}.
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOF_01}
 * 2. Call @p scan() with the arguments @p nptr and @p{&subject}.
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOF_01}
 * 3. Call @p convert() with the arguments @p{&subject}, @p endptr,
 *    @p{&float_format}, @p{&a} and @p{value.bytes}.
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOF_01}
 * 4. Return @p{value.f}. @llrref{LLRQ_LIBC_STRTOD_STRTOF_01}
 *
 * @calls
 * - scan()
 * - convert()
 */
float strtof(const char *nptr, char **endptr)
{
    uint8_t digits[DECIMAL_DIGITS_SHORT + DECIMAL_SHIFT_DIGITS];
    decimal_t a = { digits, DECIMAL_DIGITS_SHORT, 0U, 0, false,
                    ROUNDING_NEAREST };
    number_subject_t subject;
    float_bytes_t value;

    scan(nptr, &subject);
    convert(&subject, endptr, &float_format, &a, value.bytes);
    return value.f;
}

/**
 * @funcname strtold
 *
 * @description
 * Converts the number at the start of a string, after its white space, to a
 * long double (the x87 extended format of x86_64, IEEE 754 binary128 on arm64),
 * rounded in the current rounding direction (C standard, POSIX.1-2024), as
 * strtod() does for a double. The digits of a decimal number are kept in
 * @p{DECIMAL_DIGITS_LONG + DECIMAL_SHIFT_DIGITS} bytes from malloc(): without
 * them, no number is converted and errno is ENOMEM.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @row{endptr, char **, [out] Where the address of the byte after the number,
 *   or nptr if there is none, is stored, or NULL.}
 * @endtable
 *
 * @return The value of the number, HUGE_VALL or the largest finite long double
 * with its sign if it overflows, or 0 if there is none or its digits cannot be
 * allocated.
 *
 * @globals
 * @table
 * @row{long_double_format, const float_format_t, The format of long double}
 * @endtable
 *
 * @locals
 * @table
 * @row{a, decimal_t, The decimal number read}
 * @row{subject, number_subject_t, The number found}
 * @row{value, float_bytes_t, The value and its bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOLD_01}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), and the long double
 *   to which it rounds in the current rounding direction is finite, and normal
 *   or equal to the number, @p strtold() shall return that value and store at
 *   @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after the
 *   number, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOLD_01, LLRQ_LIBC_STRTOD_STRTOLD_02,
 *     LLRQ_LIBC_STRTOD_STRTOLD_04}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOLD_02}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), the number, rounded
 *   to the precision of a long double in the current rounding direction, is
 *   beyond the largest finite long double, and that direction is
 *   @p{FE_TONEAREST}, @p{FE_UPWARD} for a positive number or @p{FE_DOWNWARD}
 *   for a negative one, @p strtold() shall return @p{HUGE_VALL} with the sign
 *   of the number, set @p errno to @p{ERANGE}, and store at @p{*endptr}, if
 *   @p endptr is not @p NULL, the address of the byte after the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOLD_01, LLRQ_LIBC_STRTOD_STRTOLD_02,
 *     LLRQ_LIBC_STRTOD_STRTOLD_04}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOLD_03}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), and the long double
 *   to which it rounds in the current rounding direction is subnormal or 0 and
 *   differs from the number, @p strtold() shall return that value, set @p errno
 *   to @p{ERANGE}, and store at @p{*endptr}, if @p endptr is not @p NULL, the
 *   address of the byte after the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOLD_01, LLRQ_LIBC_STRTOD_STRTOLD_02,
 *     LLRQ_LIBC_STRTOD_STRTOLD_04}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOLD_04}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, the letters INF in
 *   any case, @p strtold() shall return the infinity with the sign of the
 *   number, and store at @p{*endptr}, if @p endptr is not @p NULL, the address
 *   of the byte after the letters INFINITY in any case if they follow, and
 *   after INF if not, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOLD_01, LLRQ_LIBC_STRTOD_STRTOLD_02,
 *     LLRQ_LIBC_STRTOD_STRTOLD_04}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOLD_05}: If @p nptr holds, after its leading
 *   white-space bytes and an optional @p{'+'} or @p{'-'}, the letters NAN in
 *   any case, @p strtold() shall return a quiet NaN, negative after @p{'-'},
 *   and store at @p{*endptr}, if @p endptr is not @p NULL, the address of the
 *   byte after a sequence of @p{'('}, letters, digits and @p{'_'}, and @p{')'}
 *   that follows NAN, or after NAN if none does, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOLD_01, LLRQ_LIBC_STRTOD_STRTOLD_02,
 *     LLRQ_LIBC_STRTOD_STRTOLD_04}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOLD_06}: If @p nptr holds none of these after
 *   its leading white-space bytes, @p strtold() shall return 0 and store
 *   @p nptr at @p{*endptr} if @p endptr is not @p NULL, without changing
 *   @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOLD_01, LLRQ_LIBC_STRTOD_STRTOLD_02,
 *     LLRQ_LIBC_STRTOD_STRTOLD_04}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOLD_07}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number, and @p malloc() cannot allocate the
 *   @p{DECIMAL_DIGITS_LONG + DECIMAL_SHIFT_DIGITS} bytes of its digits,
 *   @p strtold() shall return 0, set @p errno to @p{ENOMEM}, and store @p nptr
 *   at @p{*endptr} if @p endptr is not @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOLD_01, LLRQ_LIBC_STRTOD_STRTOLD_02,
 *     LLRQ_LIBC_STRTOD_STRTOLD_03, LLRQ_LIBC_STRTOD_STRTOLD_04}
 * - @hlrid{HLRQ_LIBC_STRTOD_STRTOLD_08}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal number (an optional @p{'+'} or @p{'-'}, then
 *   decimal digits with at most one point and at least one digit, then an
 *   optional exponent: @p{'e'} or @p{'E'}, an optional sign and decimal digits)
 *   or a hexadecimal one (the same with @p{0x} or @p{0X} before hexadecimal
 *   digits, and @p{'p'} or @p{'P'} for @p{'e'} or @p{'E'}), the number, rounded
 *   to the precision of a long double in the current rounding direction, is
 *   beyond the largest finite long double, and that direction is
 *   @p{FE_TOWARDZERO}, @p{FE_UPWARD} for a negative number or @p{FE_DOWNWARD}
 *   for a positive one, @p strtold() shall return the largest finite long
 *   double with the sign of the number, set @p errno to @p{ERANGE}, and store
 *   at @p{*endptr}, if @p endptr is not @p NULL, the address of the byte after
 *   the number.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STRTOD_STRTOLD_01, LLRQ_LIBC_STRTOD_STRTOLD_02,
 *     LLRQ_LIBC_STRTOD_STRTOLD_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRTOD_STRTOLD_01}: @p strtold() shall call @p scan() once
 *   with @p nptr and the address of @p subject.
 *   @traced_from{HLRQ_LIBC_STRTOD_STRTOLD_01, HLRQ_LIBC_STRTOD_STRTOLD_02,
 *     HLRQ_LIBC_STRTOD_STRTOLD_03, HLRQ_LIBC_STRTOD_STRTOLD_04,
 *     HLRQ_LIBC_STRTOD_STRTOLD_05, HLRQ_LIBC_STRTOD_STRTOLD_06,
 *     HLRQ_LIBC_STRTOD_STRTOLD_07, HLRQ_LIBC_STRTOD_STRTOLD_08}
 * - @llrid{LLRQ_LIBC_STRTOD_STRTOLD_02}: If and only if @p{subject.form} is
 *   @p{NUMBER_DECIMAL}, @p strtold() shall call @p malloc() once with
 *   @p{DECIMAL_DIGITS_LONG + DECIMAL_SHIFT_DIGITS} and take its result as the
 *   digits of @p a.
 *   @traced_from{HLRQ_LIBC_STRTOD_STRTOLD_01, HLRQ_LIBC_STRTOD_STRTOLD_02,
 *     HLRQ_LIBC_STRTOD_STRTOLD_03, HLRQ_LIBC_STRTOD_STRTOLD_04,
 *     HLRQ_LIBC_STRTOD_STRTOLD_05, HLRQ_LIBC_STRTOD_STRTOLD_06,
 *     HLRQ_LIBC_STRTOD_STRTOLD_07, HLRQ_LIBC_STRTOD_STRTOLD_08}
 * - @llrid{LLRQ_LIBC_STRTOD_STRTOLD_03}: If and only if @p{subject.form} is
 *   @p{NUMBER_DECIMAL} and @p malloc() returns @p NULL, @p strtold() shall set
 *   @p{subject.form} to @p{NUMBER_NONE}, @p{subject.negative} to @p false and
 *   @p{subject.end} to @p nptr.
 *   @traced_from{HLRQ_LIBC_STRTOD_STRTOLD_07}
 * - @llrid{LLRQ_LIBC_STRTOD_STRTOLD_04}: @p strtold() shall then call
 *   @p convert() once with the address of @p subject, @p endptr, the address of
 *   @p{long_double_format}, the address of @p a, a decimal number of
 *   @p{DECIMAL_DIGITS_LONG} digits, and @p{value.bytes}, then @p free() once
 *   with the digits of @p a, @p NULL if none were allocated, and return
 *   @p{value.ld}.
 *   @traced_from{HLRQ_LIBC_STRTOD_STRTOLD_01, HLRQ_LIBC_STRTOD_STRTOLD_02,
 *     HLRQ_LIBC_STRTOD_STRTOLD_03, HLRQ_LIBC_STRTOD_STRTOLD_04,
 *     HLRQ_LIBC_STRTOD_STRTOLD_05, HLRQ_LIBC_STRTOD_STRTOLD_06,
 *     HLRQ_LIBC_STRTOD_STRTOLD_07, HLRQ_LIBC_STRTOD_STRTOLD_08}
 *
 * @design
 * 1. Set the members of @p a to @p NULL, @p{DECIMAL_DIGITS_LONG}, @p{0U}, @p 0,
 *    @p false and @p{ROUNDING_NEAREST}. @llrref{LLRQ_LIBC_STRTOD_STRTOLD_04}
 * 2. Call @p scan() with the arguments @p nptr and @p{&subject}.
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOLD_01}
 * 3. If @p{subject.form} is equal to @p{NUMBER_DECIMAL}:
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOLD_02}
 *    1. Call @p malloc() with the argument
 *       @p{DECIMAL_DIGITS_LONG + DECIMAL_SHIFT_DIGITS}, and store the result in
 *       @p{a.d}.
 *    2. If @p{a.d} is @p NULL: @llrref{LLRQ_LIBC_STRTOD_STRTOLD_03}
 *       1. Set @p{subject.form} to @p{NUMBER_NONE}.
 *       2. Set @p{subject.negative} to @p false.
 *       3. Set @p{subject.end} to @p nptr.
 * 4. Call @p convert() with the arguments @p{&subject}, @p endptr,
 *    @p{&long_double_format}, @p{&a} and @p{value.bytes}.
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOLD_04}
 * 5. Call @p free() with the argument @p{a.d}.
 *    @llrref{LLRQ_LIBC_STRTOD_STRTOLD_04}
 * 6. Return @p{value.ld}. @llrref{LLRQ_LIBC_STRTOD_STRTOLD_04}
 *
 * @calls
 * - scan()
 * - malloc()
 * - convert()
 * - free()
 */
long double strtold(const char *nptr, char **endptr)
{
    decimal_t a = { NULL, DECIMAL_DIGITS_LONG, 0U, 0, false,
                    ROUNDING_NEAREST };
    number_subject_t subject;
    float_bytes_t value;

    scan(nptr, &subject);
    if (subject.form == NUMBER_DECIMAL) {
        a.d = malloc(DECIMAL_DIGITS_LONG + DECIMAL_SHIFT_DIGITS);
        if (a.d == NULL) {
            subject.form = NUMBER_NONE;
            subject.negative = false;
            subject.end = nptr;
        }
    }
    convert(&subject, endptr, &long_double_format, &a, value.bytes);
    free(a.d);
    return value.ld;
}
