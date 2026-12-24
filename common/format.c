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
 * Modified by Kirill Brazhnikov, 2026-11-15: made from
 * hypervisor/core/printf.c, as the formatter that the hypervisor shares
 * with the kernel: the characters go to a function of the caller
 * (jet_format()) instead of the hypervisor console, and a precision limits
 * the characters of a string, as in the formatter of the kernel that this
 * one replaces.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: requirements with more than one
 * "shall" are split into requirements of one "shall" each.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the signed types that are read
 * from the variable arguments are written with the keyword signed; if and else
 * instead of the conditional operator.
 */

/**
 * @file
 * Formatted output shared by the kernel and the hypervisor: jet_format()
 * gives the characters of a printf format and its arguments to a function
 * of its caller. Conversions: %%d (%%i), %%u, %%x, %%p, %%s, %%c and %%; the
 * flag 0, a field width, a precision (for %%s: the maximum number of
 * characters), and the length modifiers l, ll and z. Anything else is
 * written as it is.
 */

#include <common/format.h>

/*
 * MISRA C:2025 Rule 17.1 deviation (this file): the variable arguments of
 * the caller are read with va_arg().
 */

/**
 * @funcname put
 *
 * @description
 * Gives a character to the output function of the caller of jet_format().
 *
 * @params
 * @table
 * @row{out, const format_out_t *, [in] The output.}
 * @row{c, char, [in] The character.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_FORMAT_PUT_01}: @p put() shall give one character of the
 *   formatted output to the output function of the caller.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_PUT_01}
 *
 * @llr
 * - @llrid{LLRQ_FORMAT_PUT_01}: @p put() shall call the function @p{emit} of
 *   @p out once with @p c and @p data of @p out.
 *   @traced_from{HLRQ_FORMAT_PUT_01}
 *
 * @design
 * 1. Call the function @p{out->emit} with the arguments @p c and @p{out->data}.
 *    @llrref{LLRQ_FORMAT_PUT_01}
 *
 * @calls
 * - @p{out->emit()} (indirect)
 */
static void put(const format_out_t *out, char c)
{
    out->emit(c, out->data);
}

/**
 * @funcname put_repeated
 *
 * @description
 * Adds several copies of a character to the output (padding).
 *
 * @params
 * @table
 * @row{out, const format_out_t *, [in] The output.}
 * @row{c, char, [in] The character.}
 * @row{count, uint32_t, [in] The number of copies.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The copy being added}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FORMAT_PUT_REPEATED_01}: @p put_repeated() shall give a number
 *   of copies of a character to the output, for padding.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_PUT_REPEATED_01}
 *
 * @llr
 * - @llrid{LLRQ_FORMAT_PUT_REPEATED_01}: @p put_repeated() shall call @p put()
 *   @p count times with @p out and @p c, and not at all if @p count is 0.
 *   @traced_from{HLRQ_FORMAT_PUT_REPEATED_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p count, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_FORMAT_PUT_REPEATED_01}
 *    1. Call @p put() with the arguments @p out and @p c.
 *
 * @calls
 * - put()
 */
static void put_repeated(const format_out_t *out, char c, uint32_t count)
{
    for (uint32_t i = 0U; i < count; i++) {
        put(out, c);
    }
}

/**
 * @funcname put_number
 *
 * @description
 * Adds a number in base 10 or 16, with its sign and the padding of the
 * field width (zeros after the sign, or spaces before it).
 *
 * @params
 * @table
 * @row{out, const format_out_t *, [in] The output.}
 * @row{value, uint64_t, [in] The magnitude of the number.}
 * @row{base, uint32_t, [in] 10 or 16.}
 * @row{negative, bool, [in] Whether a minus sign comes first.}
 * @row{conv, const format_conv_t *, [in] The conversion: zero padding and field
 *   width.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{digit_chars, static const char[17], The digit characters}
 * @row{digits, char[FORMAT_NUMBER_DIGITS], The digits, least significant first}
 * @row{count, uint32_t, The number of digits}
 * @row{rest, uint64_t, The part of the value not yet converted}
 * @row{length, uint32_t, The length of the number with its sign}
 * @row{padding, uint32_t, The padding up to the field width}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FORMAT_PUT_NUMBER_01}: @p put_number() shall give a number to
 *   the output in base 10 or 16, with its sign and padded to the field width:
 *   with zeros after the sign, or with spaces before it.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_PUT_NUMBER_01, LLRQ_FORMAT_PUT_NUMBER_02,
 *     LLRQ_FORMAT_PUT_NUMBER_03, LLRQ_FORMAT_PUT_NUMBER_04,
 *     LLRQ_FORMAT_PUT_NUMBER_05, LLRQ_FORMAT_PUT_NUMBER_06}
 *
 * @llr
 * - @llrid{LLRQ_FORMAT_PUT_NUMBER_01}: @p put_number() shall end with the calls
 *   of @p put() with @p out and each digit of @p value in the base @p base (a
 *   character of @p{"0123456789abcdef"}), from the highest digit on, without
 *   leading zeros, and with the one digit @p{'0'} for the value 0.
 *   @traced_from{HLRQ_FORMAT_PUT_NUMBER_01}
 * - @llrid{LLRQ_FORMAT_PUT_NUMBER_02}: If @p width of @p conv is greater than
 *   the length of the number (the number of its digits, plus 1 if and only if
 *   @p negative is true), @p put_number() shall give @p width minus that length
 *   to @p put_repeated() as the count.
 *   @traced_from{HLRQ_FORMAT_PUT_NUMBER_01}
 * - @llrid{LLRQ_FORMAT_PUT_NUMBER_03}: If @p width of @p conv is not greater
 *   than the length of the number, @p put_number() shall give 0 to
 *   @p put_repeated() as the count.
 *   @traced_from{HLRQ_FORMAT_PUT_NUMBER_01}
 * - @llrid{LLRQ_FORMAT_PUT_NUMBER_04}: If @p zero_pad of @p conv is true,
 *   @p put_number() shall call @p put_repeated() once with @p out, @p{'0'} and
 *   the count, after the sign and before the digits.
 *   @traced_from{HLRQ_FORMAT_PUT_NUMBER_01}
 * - @llrid{LLRQ_FORMAT_PUT_NUMBER_05}: If @p zero_pad of @p conv is false,
 *   @p put_number() shall call @p put_repeated() once with @p out, @p{' '} and
 *   the count, before the sign and the digits.
 *   @traced_from{HLRQ_FORMAT_PUT_NUMBER_01}
 * - @llrid{LLRQ_FORMAT_PUT_NUMBER_06}: If and only if @p negative is true,
 *   @p put_number() shall call @p put() once with @p out and @p{'-'} as the
 *   sign.
 *   @traced_from{HLRQ_FORMAT_PUT_NUMBER_01}
 *
 * @design
 * 1. Set @p count to @p{0U}. @llrref{LLRQ_FORMAT_PUT_NUMBER_01}
 * 2. Set @p rest to @p value. @llrref{LLRQ_FORMAT_PUT_NUMBER_01}
 * 3. Set @p padding to @p{0U}. @llrref{LLRQ_FORMAT_PUT_NUMBER_03}
 * 4. Repeat the following while @p rest is not equal to @p{0U} (at least once):
 *    @llrref{LLRQ_FORMAT_PUT_NUMBER_01}
 *    1. Set @p{digits[count]} to @p{digit_chars[rest % base]}.
 *    2. Divide @p rest by @p base.
 *    3. Increment @p count.
 * 5. If @p negative is true: @llrref{LLRQ_FORMAT_PUT_NUMBER_02},
 *    @llrref{LLRQ_FORMAT_PUT_NUMBER_03}
 *    1. Set @p length to @p{count + 1U}.
 * 6. Otherwise: @llrref{LLRQ_FORMAT_PUT_NUMBER_02},
 *    @llrref{LLRQ_FORMAT_PUT_NUMBER_03}
 *    1. Set @p length to @p count.
 * 7. If @p{conv->width} is greater than @p{length}:
 *    @llrref{LLRQ_FORMAT_PUT_NUMBER_02}, @llrref{LLRQ_FORMAT_PUT_NUMBER_03}
 *    1. Set @p padding to @p{conv->width - length}.
 *       @llrref{LLRQ_FORMAT_PUT_NUMBER_02}
 * 8. If @p{conv->zero_pad} is true: @llrref{LLRQ_FORMAT_PUT_NUMBER_04},
 *    @llrref{LLRQ_FORMAT_PUT_NUMBER_06}
 *    1. If @p negative is true: @llrref{LLRQ_FORMAT_PUT_NUMBER_06}
 *       1. Call @p put() with the arguments @p out and @p{'-'}.
 *    2. Call @p put_repeated() with the arguments @p out, @p{'0'} and
 *       @p padding. @llrref{LLRQ_FORMAT_PUT_NUMBER_04}
 * 9. Otherwise: @llrref{LLRQ_FORMAT_PUT_NUMBER_05},
 *    @llrref{LLRQ_FORMAT_PUT_NUMBER_06}
 *    1. Call @p put_repeated() with the arguments @p out, @p{' '} and
 *       @p padding. @llrref{LLRQ_FORMAT_PUT_NUMBER_05}
 *    2. If @p negative is true: @llrref{LLRQ_FORMAT_PUT_NUMBER_06}
 *       1. Call @p put() with the arguments @p out and @p{'-'}.
 * 10. While @p count is greater than @p{0U}: @llrref{LLRQ_FORMAT_PUT_NUMBER_01}
 *     1. Decrement @p count.
 *     2. Call @p put() with the arguments @p out and @p{digits[count]}.
 *
 * @calls
 * - put()
 * - put_repeated()
 */
static void put_number(const format_out_t *out, uint64_t value, uint32_t base,
                       bool negative, const format_conv_t *conv)
{
    static const char digit_chars[] = "0123456789abcdef";
    char digits[FORMAT_NUMBER_DIGITS];
    uint32_t count = 0U;
    uint64_t rest = value;
    uint32_t length;
    uint32_t padding = 0U;

    do {
        digits[count] = digit_chars[rest % base];
        rest /= base;
        count++;
    } while (rest != 0U);

    if (negative) {
        length = count + 1U;
    } else {
        length = count;
    }
    if (conv->width > length) {
        padding = conv->width - length;
    }
    if (conv->zero_pad) {
        if (negative) {
            put(out, '-');
        }
        put_repeated(out, '0', padding);
    } else {
        put_repeated(out, ' ', padding);
        if (negative) {
            put(out, '-');
        }
    }
    while (count > 0U) {
        count--;
        put(out, digits[count]);
    }
}

/**
 * @funcname put_string
 *
 * @description
 * Adds a string, right-aligned in the field width, and at most as many of
 * its characters as the precision, if one is given; a NULL pointer is
 * written as "(null)".
 *
 * @params
 * @table
 * @row{out, const format_out_t *, [in] The output.}
 * @row{s, const char *, [in] The string, or NULL.}
 * @row{conv, const format_conv_t *, [in] The conversion: field width and
 *   precision.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{text, const char *, The string, or "(null)"}
 * @row{length, uint32_t, The number of characters written}
 * @row{i, uint32_t, The index of the character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FORMAT_PUT_STRING_01}: @p put_string() shall give a string to
 *   the output, right-aligned in the field width, at most as many characters as
 *   a precision that is given, and @p{"(null)"} for NULL.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_PUT_STRING_01, LLRQ_FORMAT_PUT_STRING_02,
 *     LLRQ_FORMAT_PUT_STRING_03, LLRQ_FORMAT_PUT_STRING_04,
 *     LLRQ_FORMAT_PUT_STRING_05}
 *
 * @llr
 * - @llrid{LLRQ_FORMAT_PUT_STRING_01}: If @p s is not NULL, @p put_string()
 *   shall take as the text the string at @p s.
 *   @traced_from{HLRQ_FORMAT_PUT_STRING_01}
 * - @llrid{LLRQ_FORMAT_PUT_STRING_02}: If @p precision of @p conv is greater
 *   than 0 and less than the number of characters of the text before its
 *   @p{'\0'}, @p put_string() shall call @p put() with @p out and each of the
 *   first @p precision characters of the text, in their order.
 *   @traced_from{HLRQ_FORMAT_PUT_STRING_01}
 * - @llrid{LLRQ_FORMAT_PUT_STRING_03}: If @p precision of @p conv is 0 or is
 *   not less than the number of characters of the text before its @p{'\0'},
 *   @p put_string() shall call @p put() with @p out and each character of the
 *   text before its @p{'\0'}, in their order.
 *   @traced_from{HLRQ_FORMAT_PUT_STRING_01}
 * - @llrid{LLRQ_FORMAT_PUT_STRING_04}: If and only if @p width of @p conv is
 *   greater than the number of characters given to @p put(), @p put_string()
 *   shall first call @p put_repeated() once with @p out, @p{' '} and @p width
 *   minus that number.
 *   @traced_from{HLRQ_FORMAT_PUT_STRING_01}
 * - @llrid{LLRQ_FORMAT_PUT_STRING_05}: If @p s is NULL, @p put_string() shall
 *   take as the text @p{"(null)"}.
 *   @traced_from{HLRQ_FORMAT_PUT_STRING_01}
 *
 * @design
 * 1. Set @p length to @p{0U}. @llrref{LLRQ_FORMAT_PUT_STRING_02},
 *    @llrref{LLRQ_FORMAT_PUT_STRING_03}
 * 2. If @p s is not NULL: @llrref{LLRQ_FORMAT_PUT_STRING_01}
 *    1. Set @p text to @p s.
 * 3. Otherwise: @llrref{LLRQ_FORMAT_PUT_STRING_05}
 *    1. Set @p text to @p{"(null)"}.
 * 4. While @p{text[length]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_FORMAT_PUT_STRING_02}, @llrref{LLRQ_FORMAT_PUT_STRING_03}
 *    1. Increment @p length.
 * 5. If @p{conv->precision} is greater than @p{0U} and @p{conv->precision} is
 *    less than @p{length}: @llrref{LLRQ_FORMAT_PUT_STRING_02},
 *    @llrref{LLRQ_FORMAT_PUT_STRING_03}
 *    1. Set @p length to @p{conv->precision}.
 *       @llrref{LLRQ_FORMAT_PUT_STRING_02}
 * 6. If @p{conv->width} is greater than @p{length}:
 *    @llrref{LLRQ_FORMAT_PUT_STRING_04}
 *    1. Call @p put_repeated() with the arguments @p out, @p{' '} and
 *       @p{conv->width - length}.
 * 7. Set @p i to @p{0U}; then while @p i is less than @p length, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_FORMAT_PUT_STRING_02},
 *    @llrref{LLRQ_FORMAT_PUT_STRING_03}
 *    1. Call @p put() with the arguments @p out and @p{text[i]}.
 *
 * @calls
 * - put_repeated()
 * - put()
 */
static void put_string(const format_out_t *out, const char *s,
                       const format_conv_t *conv)
{
    const char *text;
    uint32_t length = 0U;

    if (s != NULL) {
        text = s;
    } else {
        text = "(null)";
    }
    while (text[length] != '\0') {
        length++;
    }
    if ((conv->precision > 0U) && (conv->precision < length)) {
        length = conv->precision;
    }
    if (conv->width > length) {
        put_repeated(out, ' ', conv->width - length);
    }
    for (uint32_t i = 0U; i < length; i++) {
        put(out, text[i]);
    }
}

/**
 * @funcname unsigned_argument
 *
 * @description
 * Reads the next variable argument as an unsigned number of the
 * conversion's length (unsigned int, unsigned long or unsigned long long).
 *
 * @params
 * @table
 * @row{conv, const format_conv_t *, [in] The conversion: the number of l
 *   modifiers.}
 * @row{args, va_list *, [in,out] The variable arguments.}
 * @endtable
 *
 * @return The argument.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint64_t, The argument}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FORMAT_UNSIGNED_ARGUMENT_01}: @p unsigned_argument() shall take
 *   the next argument as an unsigned number of the length of the conversion.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_UNSIGNED_ARGUMENT_01,
 *     LLRQ_FORMAT_UNSIGNED_ARGUMENT_02, LLRQ_FORMAT_UNSIGNED_ARGUMENT_03}
 *
 * @llr
 * - @llrid{LLRQ_FORMAT_UNSIGNED_ARGUMENT_01}: If @p longs of @p conv is 2 or
 *   more, @p unsigned_argument() shall return the next argument of @p args,
 *   taken as an @p{unsigned long long}.
 *   @traced_from{HLRQ_FORMAT_UNSIGNED_ARGUMENT_01}
 * - @llrid{LLRQ_FORMAT_UNSIGNED_ARGUMENT_02}: If @p longs of @p conv is 1,
 *   @p unsigned_argument() shall return the next argument of @p args, taken as
 *   an @p{unsigned long}.
 *   @traced_from{HLRQ_FORMAT_UNSIGNED_ARGUMENT_01}
 * - @llrid{LLRQ_FORMAT_UNSIGNED_ARGUMENT_03}: If @p longs of @p conv is 0,
 *   @p unsigned_argument() shall return the next argument of @p args, taken as
 *   an @p{unsigned int}.
 *   @traced_from{HLRQ_FORMAT_UNSIGNED_ARGUMENT_01}
 *
 * @design
 * 1. If @p{conv->longs} is greater than or equal to @p{2U}:
 *    @llrref{LLRQ_FORMAT_UNSIGNED_ARGUMENT_01}
 *    1. Set @p value to @p{va_arg(*args, unsigned long long)}.
 * 2. Otherwise, if @p{conv->longs} is equal to @p{1U}:
 *    @llrref{LLRQ_FORMAT_UNSIGNED_ARGUMENT_02}
 *    1. Set @p value to @p{va_arg(*args, unsigned long)}.
 * 3. Otherwise: @llrref{LLRQ_FORMAT_UNSIGNED_ARGUMENT_03}
 *    1. Set @p value to @p{va_arg(*args, unsigned int)}.
 * 4. Return @p value. @llrref{LLRQ_FORMAT_UNSIGNED_ARGUMENT_01},
 *    @llrref{LLRQ_FORMAT_UNSIGNED_ARGUMENT_02},
 *    @llrref{LLRQ_FORMAT_UNSIGNED_ARGUMENT_03}
 *
 * @calls
 * None.
 */
static uint64_t unsigned_argument(const format_conv_t *conv,
                                  va_list *args)
{
    uint64_t value;

    if (conv->longs >= 2U) {
        value = va_arg(*args, unsigned long long);
    } else if (conv->longs == 1U) {
        value = va_arg(*args, unsigned long);
    } else {
        value = va_arg(*args, unsigned int);
    }
    return value;
}

/**
 * @funcname signed_argument
 *
 * @description
 * Reads the next variable argument as a signed number of the conversion's
 * length (signed int, signed long or signed long long).
 *
 * @params
 * @table
 * @row{conv, const format_conv_t *, [in] The conversion: the number of l
 *   modifiers.}
 * @row{args, va_list *, [in,out] The variable arguments.}
 * @endtable
 *
 * @return The argument.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, int64_t, The argument}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FORMAT_SIGNED_ARGUMENT_01}: @p signed_argument() shall take the
 *   next argument as a signed number of the length of the conversion.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_SIGNED_ARGUMENT_01, LLRQ_FORMAT_SIGNED_ARGUMENT_02,
 *     LLRQ_FORMAT_SIGNED_ARGUMENT_03}
 *
 * @llr
 * - @llrid{LLRQ_FORMAT_SIGNED_ARGUMENT_01}: If @p longs of @p conv is 2 or
 *   more, @p signed_argument() shall return the next argument of @p args, taken
 *   as a @p{signed long long}.
 *   @traced_from{HLRQ_FORMAT_SIGNED_ARGUMENT_01}
 * - @llrid{LLRQ_FORMAT_SIGNED_ARGUMENT_02}: If @p longs of @p conv is 1,
 *   @p signed_argument() shall return the next argument of @p args, taken as a
 *   @p{signed long}.
 *   @traced_from{HLRQ_FORMAT_SIGNED_ARGUMENT_01}
 * - @llrid{LLRQ_FORMAT_SIGNED_ARGUMENT_03}: If @p longs of @p conv is 0,
 *   @p signed_argument() shall return the next argument of @p args, taken as a
 *   @p{signed int}.
 *   @traced_from{HLRQ_FORMAT_SIGNED_ARGUMENT_01}
 *
 * @design
 * 1. If @p{conv->longs} is greater than or equal to @p{2U}:
 *    @llrref{LLRQ_FORMAT_SIGNED_ARGUMENT_01}
 *    1. Set @p value to @p{va_arg(*args, signed long long)}.
 * 2. Otherwise, if @p{conv->longs} is equal to @p{1U}:
 *    @llrref{LLRQ_FORMAT_SIGNED_ARGUMENT_02}
 *    1. Set @p value to @p{va_arg(*args, signed long)}.
 * 3. Otherwise: @llrref{LLRQ_FORMAT_SIGNED_ARGUMENT_03}
 *    1. Set @p value to @p{va_arg(*args, signed int)}.
 * 4. Return @p value. @llrref{LLRQ_FORMAT_SIGNED_ARGUMENT_01},
 *    @llrref{LLRQ_FORMAT_SIGNED_ARGUMENT_02},
 *    @llrref{LLRQ_FORMAT_SIGNED_ARGUMENT_03}
 *
 * @calls
 * None.
 */
static int64_t signed_argument(const format_conv_t *conv, va_list *args)
{
    int64_t value;

    if (conv->longs >= 2U) {
        value = va_arg(*args, signed long long);
    } else if (conv->longs == 1U) {
        value = va_arg(*args, signed long);
    } else {
        value = va_arg(*args, signed int);
    }
    return value;
}

/**
 * @funcname put_conversion
 *
 * @description
 * Adds the output of one conversion, with the next argument.
 *
 * @params
 * @table
 * @row{out, const format_out_t *, [in] The output.}
 * @row{c, char, [in] The conversion character.}
 * @row{conv, const format_conv_t *, [in] The flags, field width, precision and
 *   length of the conversion.}
 * @row{args, va_list *, [in,out] The variable arguments.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, int64_t, The argument of %%d and %%i}
 * @row{magnitude, uint64_t, Its magnitude (that of the most negative value fits
 *   too)}
 * @row{address, uintptr_t, The argument of %%p}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FORMAT_PUT_CONVERSION_01}: @p put_conversion() shall give the
 *   output of one conversion with the next argument: signed and unsigned
 *   decimal, hexadecimal, pointer, string, character and the percent sign.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_PUT_CONVERSION_01, LLRQ_FORMAT_PUT_CONVERSION_02,
 *     LLRQ_FORMAT_PUT_CONVERSION_03, LLRQ_FORMAT_PUT_CONVERSION_04,
 *     LLRQ_FORMAT_PUT_CONVERSION_05, LLRQ_FORMAT_PUT_CONVERSION_06,
 *     LLRQ_FORMAT_PUT_CONVERSION_07, LLRQ_FORMAT_PUT_CONVERSION_08}
 * - @hlrid{HLRQ_FORMAT_PUT_CONVERSION_02}: @p put_conversion() shall give an
 *   unknown conversion as it is written.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_PUT_CONVERSION_09}
 *
 * @llr
 * - @llrid{LLRQ_FORMAT_PUT_CONVERSION_01}: If @p c is @p{'d'} or @p{'i'} and
 *   the result of @p signed_argument() for @p conv and @p args is less than 0,
 *   @p put_conversion() shall call @p put_number() once with @p out, 0 minus
 *   that result as an unsigned number, the base 10, true and @p conv.
 *   @traced_from{HLRQ_FORMAT_PUT_CONVERSION_01}
 * - @llrid{LLRQ_FORMAT_PUT_CONVERSION_02}: If @p c is @p{'d'} or @p{'i'} and
 *   the result of @p signed_argument() for @p conv and @p args is not less than
 *   0, @p put_conversion() shall call @p put_number() once with @p out, that
 *   result, the base 10, false and @p conv.
 *   @traced_from{HLRQ_FORMAT_PUT_CONVERSION_01}
 * - @llrid{LLRQ_FORMAT_PUT_CONVERSION_03}: If @p c is @p{'u'},
 *   @p put_conversion() shall call @p put_number() once with @p out, the result
 *   of @p unsigned_argument() for @p conv and @p args, the base 10, false and
 *   @p conv.
 *   @traced_from{HLRQ_FORMAT_PUT_CONVERSION_01}
 * - @llrid{LLRQ_FORMAT_PUT_CONVERSION_04}: If @p c is @p{'x'},
 *   @p put_conversion() shall call @p put_number() once with @p out, the result
 *   of @p unsigned_argument() for @p conv and @p args, the base 16, false and
 *   @p conv.
 *   @traced_from{HLRQ_FORMAT_PUT_CONVERSION_01}
 * - @llrid{LLRQ_FORMAT_PUT_CONVERSION_05}: If @p c is @p{'p'},
 *   @p put_conversion() shall call @p put() with @p out and @p{'0'}, then
 *   @p put() with @p out and @p{'x'}, and then @p put_number() with @p out, the
 *   next argument of @p args (taken as a @p{void *}) as a number, the base 16,
 *   false and @p conv.
 *   @traced_from{HLRQ_FORMAT_PUT_CONVERSION_01}
 * - @llrid{LLRQ_FORMAT_PUT_CONVERSION_06}: If @p c is @p{'s'},
 *   @p put_conversion() shall call @p put_string() once with @p out, the next
 *   argument of @p args (taken as a @p{const char *}) and @p conv.
 *   @traced_from{HLRQ_FORMAT_PUT_CONVERSION_01}
 * - @llrid{LLRQ_FORMAT_PUT_CONVERSION_07}: If @p c is @p{'c'},
 *   @p put_conversion() shall call @p put() once with @p out and the next
 *   argument of @p args (taken as a @p{signed int}) converted to @p char.
 *   @traced_from{HLRQ_FORMAT_PUT_CONVERSION_01}
 * - @llrid{LLRQ_FORMAT_PUT_CONVERSION_08}: If @p c is @p{'%%'},
 *   @p put_conversion() shall call @p put() once with @p out and @p{'%%'}.
 *   @traced_from{HLRQ_FORMAT_PUT_CONVERSION_01}
 * - @llrid{LLRQ_FORMAT_PUT_CONVERSION_09}: If @p c is none of @p{'d'}, @p{'i'},
 *   @p{'u'}, @p{'x'}, @p{'p'}, @p{'s'}, @p{'c'} and @p{'%%'},
 *   @p put_conversion() shall call @p put() with @p out and @p{'%%'}, and then
 *   @p put() with @p out and @p c.
 *   @traced_from{HLRQ_FORMAT_PUT_CONVERSION_02}
 *
 * @design
 * 1. Depending on @p{c}: @llrref{LLRQ_FORMAT_PUT_CONVERSION_01},
 *    @llrref{LLRQ_FORMAT_PUT_CONVERSION_02},
 *    @llrref{LLRQ_FORMAT_PUT_CONVERSION_03},
 *    @llrref{LLRQ_FORMAT_PUT_CONVERSION_04},
 *    @llrref{LLRQ_FORMAT_PUT_CONVERSION_05},
 *    @llrref{LLRQ_FORMAT_PUT_CONVERSION_06},
 *    @llrref{LLRQ_FORMAT_PUT_CONVERSION_07},
 *    @llrref{LLRQ_FORMAT_PUT_CONVERSION_08},
 *    @llrref{LLRQ_FORMAT_PUT_CONVERSION_09}
 *    1. Case @p{'d'} or @p{'i'}: @llrref{LLRQ_FORMAT_PUT_CONVERSION_01},
 *       @llrref{LLRQ_FORMAT_PUT_CONVERSION_02}
 *       1. Call @p signed_argument() with the arguments @p conv and @p args,
 *          and store the result in @p value.
 *       2. If @p value is less than @p 0:
 *          @llrref{LLRQ_FORMAT_PUT_CONVERSION_01}
 *          1. Set @p magnitude to @p{0U - (uint64_t) value}.
 *       3. Otherwise: @llrref{LLRQ_FORMAT_PUT_CONVERSION_02}
 *          1. Set @p magnitude to @p{(uint64_t) value}.
 *       4. Call @p put_number() with the arguments @p out, @p magnitude,
 *          @p{10U}, @p{value < 0} and @p conv.
 *       5. Leave the switch.
 *    2. Case @p{'u'}: @llrref{LLRQ_FORMAT_PUT_CONVERSION_03}
 *       1. Call @p put_number() with the arguments @p out,
 *          @p{unsigned_argument(conv, args)}, @p{10U}, @p false and @p conv.
 *       2. Leave the switch.
 *    3. Case @p{'x'}: @llrref{LLRQ_FORMAT_PUT_CONVERSION_04}
 *       1. Call @p put_number() with the arguments @p out,
 *          @p{unsigned_argument(conv, args)}, @p{16U}, @p false and @p conv.
 *       2. Leave the switch.
 *    4. Case @p{'p'}: @llrref{LLRQ_FORMAT_PUT_CONVERSION_05}
 *       1. Set @p address to @p{(uintptr_t) va_arg(*args, void *)}.
 *       2. Call @p put() with the arguments @p out and @p{'0'}.
 *       3. Call @p put() with the arguments @p out and @p{'x'}.
 *       4. Call @p put_number() with the arguments @p out, @p address, @p{16U},
 *          @p false and @p conv.
 *       5. Leave the switch.
 *    5. Case @p{'s'}: @llrref{LLRQ_FORMAT_PUT_CONVERSION_06}
 *       1. Call @p put_string() with the arguments @p out,
 *          @p{va_arg(*args, const char *)} and @p conv.
 *       2. Leave the switch.
 *    6. Case @p{'c'}: @llrref{LLRQ_FORMAT_PUT_CONVERSION_07}
 *       1. Call @p put() with the arguments @p out and
 *          @p{(char) va_arg(*args, signed int)}.
 *       2. Leave the switch.
 *    7. Case @p{'%%'}: @llrref{LLRQ_FORMAT_PUT_CONVERSION_08}
 *       1. Call @p put() with the arguments @p out and @p{'%%'}.
 *       2. Leave the switch.
 *    8. Otherwise (default): @llrref{LLRQ_FORMAT_PUT_CONVERSION_09}
 *       1. Call @p put() with the arguments @p out and @p{'%%'}.
 *       2. Call @p put() with the arguments @p out and @p c.
 *       3. Leave the switch.
 *
 * @calls
 * - signed_argument()
 * - put_number()
 * - unsigned_argument()
 * - put()
 * - put_string()
 */
static void put_conversion(const format_out_t *out, char c,
                           const format_conv_t *conv, va_list *args)
{
    switch (c) {
        case 'd':
        case 'i':
            {
                int64_t value = signed_argument(conv, args);
                uint64_t magnitude;

                // The magnitude of the most negative value fits too.
                if (value < 0) {
                    magnitude = 0U - (uint64_t) value;
                } else {
                    magnitude = (uint64_t) value;
                }
                put_number(out, magnitude, 10U, value < 0, conv);
            }
            break;
        case 'u':
            put_number(out, unsigned_argument(conv, args), 10U, false,
                       conv);
            break;
        case 'x':
            put_number(out, unsigned_argument(conv, args), 16U, false,
                       conv);
            break;
        case 'p':
            {
                /*
                 * MISRA C:2025 Rule 11.6 deviation: %p prints the
                 * address held by a pointer.
                 */
                uintptr_t address = (uintptr_t) va_arg(*args, void *);

                put(out, '0');
                put(out, 'x');
                put_number(out, address, 16U, false, conv);
            }
            break;
        case 's':
            put_string(out, va_arg(*args, const char *), conv);
            break;
        case 'c':
            put(out, (char) va_arg(*args, signed int));
            break;
        case '%':
            put(out, '%');
            break;
        default:
            put(out, '%');
            put(out, c);
            break;
    }
}

/**
 * @funcname is_digit
 *
 * @description
 * Tells whether a character is a decimal digit.
 *
 * @params
 * @table
 * @row{c, char, [in] The character.}
 * @endtable
 *
 * @return true for '0' to '9'.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_FORMAT_IS_DIGIT_01}: If a character of a format is a decimal
 *   digit, @p is_digit() shall return true.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_IS_DIGIT_01}
 * - @hlrid{HLRQ_FORMAT_IS_DIGIT_02}: If a character of a format is not a
 *   decimal digit, @p is_digit() shall return false.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_FORMAT_IS_DIGIT_02}
 *
 * @llr
 * - @llrid{LLRQ_FORMAT_IS_DIGIT_01}: If @p c is not less than @p{'0'} and is
 *   not greater than @p{'9'}, @p is_digit() shall return true.
 *   @traced_from{HLRQ_FORMAT_IS_DIGIT_01}
 * - @llrid{LLRQ_FORMAT_IS_DIGIT_02}: If @p c is less than @p{'0'} or is greater
 *   than @p{'9'}, @p is_digit() shall return false.
 *   @traced_from{HLRQ_FORMAT_IS_DIGIT_02}
 *
 * @design
 * 1. Return @p{(c >= '0') && (c <= '9')}. @llrref{LLRQ_FORMAT_IS_DIGIT_01},
 *    @llrref{LLRQ_FORMAT_IS_DIGIT_02}
 *
 * @calls
 * None.
 */
static bool is_digit(char c)
{
    return (c >= '0') && (c <= '9');
}

/**
 * @funcname jet_format
 *
 * @description
 * Formatted output: gives the characters of a format, with its conversions
 * replaced by the arguments, to a function of the caller, one at a time
 * (the conversions of this file). printf() and snprintf() of the kernel and
 * hv_printf() of the hypervisor call it.
 *
 * @params
 * @table
 * @row{emit, format_emit_fn_t, [in] The function that takes the characters.}
 * @row{data, void *, [in] The data of the caller, passed to emit.}
 * @row{format, const char *, [in] The format.}
 * @row{args, va_list *, [in,out] The arguments of the conversions.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{out, format_out_t, The output: emit and data}
 * @row{i, size_t, The index in the format}
 * @row{conv, format_conv_t, The conversion being read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FORMAT_JET_FORMAT_01}: @p jet_format() shall give the
 *   characters of a format to an output function of the caller, one at a time,
 *   with each conversion replaced by its argument, formatted with its flags,
 *   width, precision and length.
 *   @traced_from{SRQ_JET_LIB_002, SRQ_HV_LIB_001, SRQ_JET_CONS_002}
 *   @traces_to{LLRQ_FORMAT_JET_FORMAT_01, LLRQ_FORMAT_JET_FORMAT_02,
 *     LLRQ_FORMAT_JET_FORMAT_03, LLRQ_FORMAT_JET_FORMAT_04,
 *     LLRQ_FORMAT_JET_FORMAT_05, LLRQ_FORMAT_JET_FORMAT_06,
 *     LLRQ_FORMAT_JET_FORMAT_07, LLRQ_FORMAT_JET_FORMAT_08,
 *     LLRQ_FORMAT_JET_FORMAT_09}
 *
 * @llr
 * - @llrid{LLRQ_FORMAT_JET_FORMAT_01}: For each character of @p format before
 *   its @p{'\0'} that is not @p{'%%'} and is not part of a conversion,
 *   @p jet_format() shall call @p put() once with an output made of @p{emit}
 *   and @p data, and the character.
 *   @traced_from{HLRQ_FORMAT_JET_FORMAT_01}
 * - @llrid{LLRQ_FORMAT_JET_FORMAT_02}: @p jet_format() shall set @p zero_pad of
 *   the conversion that a @p{'%%'} starts to true if a @p{'0'} follows the
 *   @p{'%%'}, and to false if it does not.
 *   @traced_from{HLRQ_FORMAT_JET_FORMAT_01}
 * - @llrid{LLRQ_FORMAT_JET_FORMAT_03}: @p jet_format() shall set @p width of
 *   the conversion to the decimal number of the digits (@p is_digit()) that
 *   follow, and to 0 if no digit follows.
 *   @traced_from{HLRQ_FORMAT_JET_FORMAT_01}
 * - @llrid{LLRQ_FORMAT_JET_FORMAT_04}: If a @p{'.'} follows, @p jet_format()
 *   shall set @p precision of the conversion to the decimal number of the
 *   digits (@p is_digit()) that follow the @p{'.'}, and to 0 if no digit
 *   follows it.
 *   @traced_from{HLRQ_FORMAT_JET_FORMAT_01}
 * - @llrid{LLRQ_FORMAT_JET_FORMAT_05}: If no @p{'.'} follows, @p jet_format()
 *   shall set @p precision of the conversion to 0.
 *   @traced_from{HLRQ_FORMAT_JET_FORMAT_01}
 * - @llrid{LLRQ_FORMAT_JET_FORMAT_06}: For each @p{'l'} that follows, before a
 *   character that is neither @p{'l'} nor @p{'z'}, @p jet_format() shall add 1
 *   to @p longs of the conversion, which is 0 at first.
 *   @traced_from{HLRQ_FORMAT_JET_FORMAT_01}
 * - @llrid{LLRQ_FORMAT_JET_FORMAT_07}: For each @p{'z'} that follows, before a
 *   character that is neither @p{'l'} nor @p{'z'}, @p jet_format() shall set
 *   @p longs of the conversion to 1.
 *   @traced_from{HLRQ_FORMAT_JET_FORMAT_01}
 * - @llrid{LLRQ_FORMAT_JET_FORMAT_08}: If the character that follows these is
 *   not @p{'\0'}, @p jet_format() shall call @p put_conversion() once with the
 *   output, that character, the conversion and @p args, and go on with the
 *   character after it.
 *   @traced_from{HLRQ_FORMAT_JET_FORMAT_01}
 * - @llrid{LLRQ_FORMAT_JET_FORMAT_09}: If the character that follows these is
 *   @p{'\0'}, @p jet_format() shall return without calling @p put_conversion().
 *   @traced_from{HLRQ_FORMAT_JET_FORMAT_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_FORMAT_JET_FORMAT_01},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_02}, @llrref{LLRQ_FORMAT_JET_FORMAT_03},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_04}, @llrref{LLRQ_FORMAT_JET_FORMAT_05},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_06}, @llrref{LLRQ_FORMAT_JET_FORMAT_07},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_08}, @llrref{LLRQ_FORMAT_JET_FORMAT_09}
 * 2. Set @p out.emit to @p{emit}. @llrref{LLRQ_FORMAT_JET_FORMAT_01},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_08}
 * 3. Set @p out.data to @p data. @llrref{LLRQ_FORMAT_JET_FORMAT_01},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_08}
 * 4. While @p{format[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_01}, @llrref{LLRQ_FORMAT_JET_FORMAT_02},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_03}, @llrref{LLRQ_FORMAT_JET_FORMAT_04},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_05}, @llrref{LLRQ_FORMAT_JET_FORMAT_06},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_07}, @llrref{LLRQ_FORMAT_JET_FORMAT_08},
 *    @llrref{LLRQ_FORMAT_JET_FORMAT_09}
 *    1. If @p{format[i]} is not equal to @p{'%%'}:
 *       @llrref{LLRQ_FORMAT_JET_FORMAT_01}
 *       1. Call @p put() with the arguments the address of @p out and
 *          @p{format[i]}.
 *       2. Increment @p i.
 *    2. Otherwise: @llrref{LLRQ_FORMAT_JET_FORMAT_02},
 *       @llrref{LLRQ_FORMAT_JET_FORMAT_03}, @llrref{LLRQ_FORMAT_JET_FORMAT_04},
 *       @llrref{LLRQ_FORMAT_JET_FORMAT_05}, @llrref{LLRQ_FORMAT_JET_FORMAT_06},
 *       @llrref{LLRQ_FORMAT_JET_FORMAT_07}, @llrref{LLRQ_FORMAT_JET_FORMAT_08},
 *       @llrref{LLRQ_FORMAT_JET_FORMAT_09}
 *       1. Set @p conv to @p{{ false, 0U, 0U, 0U }}.
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_02},
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_03},
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_05},
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_06}
 *       2. Increment @p i.
 *       3. If @p{format[i]} is equal to @p{'0'}:
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_02}
 *          1. Set @p conv.zero_pad to @p true.
 *          2. Increment @p i.
 *       4. While @p{is_digit(format[i])} is true:
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_03}
 *          1. Set @p conv.width to
 *             @p{(conv.width * 10U) + ((uint32_t) format[i] - (uint32_t) '0')}.
 *          2. Increment @p i.
 *       5. If @p{format[i]} is equal to @p{'.'}:
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_04},
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_05}
 *          1. Increment @p i.
 *          2. While @p{is_digit(format[i])} is true:
 *             1. Set @p conv.precision to @p{(conv.precision * 10U) +
 *                ((uint32_t) format[i] - (uint32_t) '0')}.
 *             2. Increment @p i.
 *       6. While @p{format[i]} is equal to @p{'l'} or @p{format[i]} is equal to
 *          @p{'z'}: @llrref{LLRQ_FORMAT_JET_FORMAT_06},
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_07}
 *          1. If @p{format[i]} is equal to @p{'z'}:
 *             @llrref{LLRQ_FORMAT_JET_FORMAT_07}
 *             1. Set @p conv.longs to @p{1U}.
 *          2. Otherwise: @llrref{LLRQ_FORMAT_JET_FORMAT_06}
 *             1. Increment @p conv.longs.
 *          3. Increment @p i.
 *       7. If @p{format[i]} is not equal to @p{'\0'}:
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_08},
 *          @llrref{LLRQ_FORMAT_JET_FORMAT_09}
 *          1. Call @p put_conversion() with the arguments the address of
 *             @p out, @p{format[i]}, the address of @p conv and @p args.
 *          2. Increment @p i.
 *
 * @calls
 * - put()
 * - is_digit()
 * - put_conversion()
 */
void jet_format(format_emit_fn_t emit, void *data, const char *format,
                va_list *args)
{
    format_out_t out;
    size_t i = 0U;

    out.emit = emit;
    out.data = data;
    while (format[i] != '\0') {
        // Ordinary characters are copied; % starts a conversion.
        if (format[i] != '%') {
            put(&out, format[i]);
            i++;
        } else {
            format_conv_t conv = { false, 0U, 0U, 0U };

            i++;
            if (format[i] == '0') {
                conv.zero_pad = true;
                i++;
            }
            while (is_digit(format[i])) {
                conv.width = (conv.width * 10U)
                             + ((uint32_t) format[i] - (uint32_t) '0');
                i++;
            }
            if (format[i] == '.') {
                i++;
                while (is_digit(format[i])) {
                    conv.precision = (conv.precision * 10U)
                                     + ((uint32_t) format[i] - (uint32_t) '0');
                    i++;
                }
            }
            while ((format[i] == 'l') || (format[i] == 'z')) {
                if (format[i] == 'z') {
                    conv.longs = 1U;
                } else {
                    conv.longs++;
                }
                i++;
            }
            if (format[i] != '\0') {
                put_conversion(&out, format[i], &conv, args);
                i++;
            }
        }
    }
}
