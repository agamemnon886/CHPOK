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
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The conversion engine of the functions of formatted input of libc (sscanf()
 * and vsscanf()): it checks a format, takes the arguments of
 * its conversion specifications, in their order or by their numbers, and
 * executes its directives on the input string; scan_number.c reads the numbers.
 */

/**
 * @file
 * The conversion engine of sscanf() and vsscanf().
 */

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "scan.h"

/*
 * MISRA C:2025 Rule 5.10, Rule 17.1, Rule 19.2, Rule 21.3 and Rule 11.5
 * deviation (this file): __libc_scan(), which sscanf() calls, has a name
 * reserved for the implementation (__libc_); the arguments are read with
 * va_arg() into the union scan_arg_t, each through the member of its type;
 * the arrays of the conversions with m come from malloc().
 */

/**
 * @funcname skip_space
 *
 * @description
 * Skips the white-space bytes of the input, as @p isspace() tells them in the C
 * locale.
 *
 * @params
 * @table
 * @row{st, scan_state_t *, [in,out] The state of the conversion.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_SKIP_SPACE_01}: @p skip_space() shall move the input
 *   position of @p st past the white-space bytes there, if any, to the first
 *   byte that is not one.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SKIP_SPACE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_SKIP_SPACE_01}: @p skip_space() shall increment
 *   @p{st->pos} while @p isspace(), called with the byte at @p{st->pos} as
 *   @p{unsigned char}, returns a value other than 0.
 *   @traced_from{HLRQ_LIBC_SCAN_SKIP_SPACE_01}
 *
 * @design
 * 1. While the result of @p isspace() for @p{(int)(uint8_t)st->input[st->pos]}
 *    is not equal to @p 0: @llrref{LLRQ_LIBC_SCAN_SKIP_SPACE_01}
 *    1. Increment @p{st->pos}.
 *
 * @calls
 * - isspace()
 */
static void skip_space(scan_state_t *st)
{
    while (isspace((int) (uint8_t) st->input[st->pos]) != 0) {
        st->pos++;
    }
}

/**
 * @funcname parse_width
 *
 * @description
 * Reads the decimal digits of a number of a conversion specification (an
 * argument number, a field width), none or more; a value above @p{SIZE_MAX}
 * stays @p{SIZE_MAX}.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{index, size_t *, [in,out] The index of the first digit; then of the byte
 *   after the digits.}
 * @endtable
 *
 * @return The value of the digits, 0 for none, at most @p{SIZE_MAX}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, size_t, The value read}
 * @row{digit, size_t, The value of a digit}
 * @row{i, size_t, The index of the next byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_PARSE_WIDTH_01}: @p parse_width() shall return the
 *   value of the decimal digits at @p{format[*index]}, 0 for none, or
 *   @p{SIZE_MAX} if it is greater, and set @p{*index} to the index of the byte
 *   after them.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_PARSE_WIDTH_01, LLRQ_LIBC_SCAN_PARSE_WIDTH_02,
 *     LLRQ_LIBC_SCAN_PARSE_WIDTH_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_WIDTH_01}: @p parse_width() shall read the
 *   bytes from @p{format[*index]} on while they are @p{'0'} to @p{'9'}, set
 *   @p{*index} to the index of the first other byte and return @p value, which
 *   starts at 0.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_WIDTH_01}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_WIDTH_02}: For each digit read, if @p value
 *   times 10 plus the digit is at most @p{SIZE_MAX}, @p parse_width() shall set
 *   @p value to it.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_WIDTH_01}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_WIDTH_03}: For each digit read, if @p value
 *   times 10 plus the digit is greater than @p{SIZE_MAX}, @p parse_width()
 *   shall set @p value to @p{SIZE_MAX}.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_WIDTH_01}
 *
 * @design
 * 1. Set @p value to @p{0U}. @llrref{LLRQ_LIBC_SCAN_PARSE_WIDTH_01}
 * 2. Set @p i to @p{*index}. @llrref{LLRQ_LIBC_SCAN_PARSE_WIDTH_01}
 * 3. While @p{format[i]} is greater than or equal to @p{'0'} and @p{format[i]}
 *    is less than or equal to @p{'9'}: @llrref{LLRQ_LIBC_SCAN_PARSE_WIDTH_01}
 *    1. Set @p digit to @p{(size_t)format[i] - (size_t)'0'}.
 *    2. If @p value is greater than @p{(SIZE_MAX - digit) / 10U}:
 *       @llrref{LLRQ_LIBC_SCAN_PARSE_WIDTH_03}
 *       1. Set @p value to @p{SIZE_MAX}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SCAN_PARSE_WIDTH_02}
 *       1. Set @p value to @p{(value * 10U) + digit}.
 *    4. Increment @p i.
 * 4. Set @p{*index} to @p i. @llrref{LLRQ_LIBC_SCAN_PARSE_WIDTH_01}
 * 5. Return @p value. @llrref{LLRQ_LIBC_SCAN_PARSE_WIDTH_01}
 *
 * @calls
 * None.
 */
static size_t parse_width(const char *format, size_t *index)
{
    size_t value = 0U;
    size_t digit;
    size_t i = *index;

    while ((format[i] >= '0') && (format[i] <= '9')) {
        digit = (size_t) format[i] - (size_t) '0';
        if (value > ((SIZE_MAX - digit) / 10U)) {
            value = SIZE_MAX;
        } else {
            value = (value * 10U) + digit;
        }
        i++;
    }
    *index = i;
    return value;
}

/**
 * @funcname scan_type
 *
 * @description
 * Gives the type of the argument of a conversion specification of sscanf(),
 * from its conversion character, its @p m and its length modifier.
 *
 * @params
 * @table
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @endtable
 *
 * @return The type of the argument, or @p{SCAN_ARG_NONE} if the specification
 * is invalid.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{types, static const scan_arg_e[6][9], The type of the argument of each
 *   row of conversions, for each length modifier, @p{SCAN_ARG_NONE} where it
 *   doesn't apply}
 * @row{type, scan_arg_e, The type}
 * @row{row, uint32_t, The row of the conversion character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_TYPE_01}: If the conversion character of @p spec
 *   takes its length modifier, and @p m is used only with @p{%%c}, @p{%%s} or
 *   @p{%[}, @p scan_type() shall return the type of its argument: for @p{%%d},
 *   @p{%%i} and @p{%%n} a pointer to @p{int} (no length modifier),
 *   @p{signed char} (@p{hh}), @p{short} (@p{h}), @p{long} (@p{l}),
 *   @p{long long} (@p{ll}), @p{intmax_t} (@p{j}) or @p{ptrdiff_t} (@p{z},
 *   @p{t}); for @p{%%o}, @p{%%u}, @p{%%x} and @p{%%X} a pointer to the unsigned
 *   types of those, @p{size_t} for @p{z} and @p{t}; for the floating
 *   conversions a pointer to @p{float} (none), @p{double} (@p{l}) or
 *   @p{long double} (@p{L}); for @p{%%c}, @p{%%s} and @p{%[} a pointer to
 *   @p{char} (none) or @p{wchar_t} (@p{l}), or with @p m a pointer to a pointer
 *   to them; for @p{%%p} a pointer to a pointer to @p{void} (none).
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_TYPE_01, LLRQ_LIBC_SCAN_SCAN_TYPE_02}
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_TYPE_02}: If the conversion character of @p spec
 *   is not one, doesn't take its length modifier, or has @p m without being
 *   @p c, @p s or @p{[}, @p scan_type() shall return @p{SCAN_ARG_NONE}.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_TYPE_01, LLRQ_LIBC_SCAN_SCAN_TYPE_02,
 *     LLRQ_LIBC_SCAN_SCAN_TYPE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_TYPE_01}: @p scan_type() shall take the row of
 *   @p types of @p{spec->conversion}: 0 for @p d, @p i and @p n, 1 for @p o,
 *   @p u, @p x and @p X, 2 for the floating conversions, 4 for @p c, @p s and
 *   @p{[} with @p{spec->alloc} @p true and 3 without, 5 for @p p.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_TYPE_01, HLRQ_LIBC_SCAN_SCAN_TYPE_02}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_TYPE_02}: If the row is less than 6 and
 *   @p{spec->alloc} is @p false or the row is 4, @p scan_type() shall return
 *   the element of @p types in that row and in the column of @p{spec->length}:
 *   for @p{%%d}, @p{%%i} and @p{%%n} a pointer to @p{int} (no length modifier),
 *   @p{signed char} (@p{hh}), @p{short} (@p{h}), @p{long} (@p{l}),
 *   @p{long long} (@p{ll}), @p{intmax_t} (@p{j}) or @p{ptrdiff_t} (@p{z},
 *   @p{t}); for @p{%%o}, @p{%%u}, @p{%%x} and @p{%%X} a pointer to the unsigned
 *   types of those, @p{size_t} for @p{z} and @p{t}; for the floating
 *   conversions a pointer to @p{float} (none), @p{double} (@p{l}) or
 *   @p{long double} (@p{L}); for @p{%%c}, @p{%%s} and @p{%[} a pointer to
 *   @p{char} (none) or @p{wchar_t} (@p{l}), or with @p m a pointer to a pointer
 *   to them; for @p{%%p} a pointer to a pointer to @p{void} (none); and
 *   @p{SCAN_ARG_NONE} for the other length modifiers.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_TYPE_01, HLRQ_LIBC_SCAN_SCAN_TYPE_02}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_TYPE_03}: For any other @p{spec->conversion}, or
 *   @p{spec->alloc} @p true with a row other than 4, @p scan_type() shall
 *   return @p{SCAN_ARG_NONE}.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_TYPE_02}
 *
 * @design
 * 1. Set @p type to @p{SCAN_ARG_NONE}. @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_03}
 * 2. Depending on @p{spec->conversion}: @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_01},
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_03}
 *    1. Case @p{'d'}, @p{'i'} or @p{'n'}: @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_01}
 *       1. Set @p row to @p{0U}.
 *       2. Leave the switch.
 *    2. Case @p{'o'}, @p{'u'}, @p{'x'} or @p{'X'}:
 *       @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_01}
 *       1. Set @p row to @p{1U}.
 *       2. Leave the switch.
 *    3. Case @p{'a'}, @p{'A'}, @p{'e'}, @p{'E'}, @p{'f'}, @p{'F'}, @p{'g'} or
 *       @p{'G'}: @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_01}
 *       1. Set @p row to @p{2U}.
 *       2. Leave the switch.
 *    4. Case @p{'c'}, @p{'s'} or @p{'['}: @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_01}
 *       1. If @p{spec->alloc} is @p true:
 *          1. Set @p row to @p{4U}.
 *       2. Otherwise:
 *          1. Set @p row to @p{3U}.
 *       3. Leave the switch.
 *    5. Case @p{'p'}: @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_01}
 *       1. Set @p row to @p{5U}.
 *       2. Leave the switch.
 *    6. Otherwise (default): @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_03}
 *       1. Set @p row to @p{6U}.
 *       2. Leave the switch.
 * 3. If @p row is less than @p{6U} and (@p{spec->alloc} is @p false or @p row
 *    is equal to @p{4U}): @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_02}
 *    1. Set @p type to @p{types[row][(uint32_t)spec->length]}.
 * 4. Return @p type. @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_02},
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_TYPE_03}
 *
 * @calls
 * None.
 */
static scan_arg_e scan_type(const scan_spec_t *spec)
{
    static const scan_arg_e types[6][9] = {
        { SCAN_ARG_INT, SCAN_ARG_SCHAR, SCAN_ARG_SHORT, SCAN_ARG_LONG,
          SCAN_ARG_LLONG, SCAN_ARG_INTMAX, SCAN_ARG_PTRDIFF,
          SCAN_ARG_PTRDIFF, SCAN_ARG_NONE },
        { SCAN_ARG_UINT, SCAN_ARG_UCHAR, SCAN_ARG_USHORT, SCAN_ARG_ULONG,
          SCAN_ARG_ULLONG, SCAN_ARG_UINTMAX, SCAN_ARG_SIZE, SCAN_ARG_SIZE,
          SCAN_ARG_NONE },
        { SCAN_ARG_FLOAT, SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_DOUBLE,
          SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_NONE,
          SCAN_ARG_LDOUBLE },
        { SCAN_ARG_CHARS, SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_WCHARS,
          SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_NONE,
          SCAN_ARG_NONE },
        { SCAN_ARG_PCHARS, SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_PWCHARS,
          SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_NONE,
          SCAN_ARG_NONE },
        { SCAN_ARG_POINTER, SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_NONE,
          SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_NONE, SCAN_ARG_NONE,
          SCAN_ARG_NONE }
    };
    scan_arg_e type = SCAN_ARG_NONE;
    uint32_t row;

    switch (spec->conversion) {
        case 'd':
        case 'i':
        case 'n':
            row = 0U;
            break;
        case 'o':
        case 'u':
        case 'x':
        case 'X':
            row = 1U;
            break;
        case 'a':
        case 'A':
        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'g':
        case 'G':
            row = 2U;
            break;
        case 'c':
        case 's':
        case '[':
            if (spec->alloc) {
                row = 4U;
            } else {
                row = 3U;
            }
            break;
        case 'p':
            row = 5U;
            break;
        default:
            row = 6U;
            break;
    }
    if ((row < 6U) && (!spec->alloc || (row == 4U))) {
        type = types[row][(uint32_t) spec->length];
    }
    return type;
}

/**
 * @funcname parse_set
 *
 * @description
 * Reads the scanlist of a conversion @p{%[}, from the byte after its @p{[} to
 * its closing @p{]}: a @p{]} first, or after a @p{^}, is part of the list.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{index, size_t *, [in,out] The index of the byte after the @p{[}; then of
 *   the byte after the closing @p{]}.}
 * @row{spec, scan_spec_t *, [out] The specification; its @p set_start and
 *   @p set_end are set.}
 * @endtable
 *
 * @return @p true if the scanlist is closed, @p false if the format ends first.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{valid, bool, Whether the scanlist is closed}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_PARSE_SET_01}: If the scanlist at @p{format[*index]}
 *   ends with a @p{]} (not counting one first or after a first @p{^}),
 *   @p parse_set() shall set @p{spec->set_start} to @p{*index} and
 *   @p{spec->set_end} to the index of that @p{]}, set @p{*index} past it and
 *   return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_PARSE_SET_01, LLRQ_LIBC_SCAN_PARSE_SET_02,
 *     LLRQ_LIBC_SCAN_PARSE_SET_03}
 * - @hlrid{HLRQ_LIBC_SCAN_PARSE_SET_02}: If the format ends before that @p{]},
 *   @p parse_set() shall set @p{spec->set_end} and @p{*index} to the index of
 *   its null byte and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_PARSE_SET_01, LLRQ_LIBC_SCAN_PARSE_SET_02,
 *     LLRQ_LIBC_SCAN_PARSE_SET_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SET_01}: @p parse_set() shall set
 *   @p{spec->set_start} to @p{*index}, and move past a @p{'^'} there if any,
 *   then past a @p{']'} if any.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SET_01, HLRQ_LIBC_SCAN_PARSE_SET_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SET_02}: @p parse_set() shall then move past
 *   the bytes that are neither @p{']'} nor @p{'\0'}, and set @p{spec->set_end}
 *   to the index reached.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SET_01, HLRQ_LIBC_SCAN_PARSE_SET_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SET_03}: If the byte reached is @p{']'},
 *   @p parse_set() shall set @p{*index} past it and return @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SET_01}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SET_04}: If the byte reached is @p{'\0'},
 *   @p parse_set() shall set @p{*index} to its index and return @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SET_02}
 *
 * @design
 * 1. Set @p i to @p{*index}. @llrref{LLRQ_LIBC_SCAN_PARSE_SET_01}
 * 2. Set @p{spec->set_start} to @p i. @llrref{LLRQ_LIBC_SCAN_PARSE_SET_01}
 * 3. If @p{format[i]} is equal to @p{'^'}: @llrref{LLRQ_LIBC_SCAN_PARSE_SET_01}
 *    1. Increment @p i.
 * 4. If @p{format[i]} is equal to @p{']'}: @llrref{LLRQ_LIBC_SCAN_PARSE_SET_01}
 *    1. Increment @p i.
 * 5. While @p{format[i]} is not equal to @p{']'} and @p{format[i]} is not equal
 *    to @p{'\0'}: @llrref{LLRQ_LIBC_SCAN_PARSE_SET_02}
 *    1. Increment @p i.
 * 6. Set @p valid to @p{format[i] == ']'}.
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SET_03}, @llrref{LLRQ_LIBC_SCAN_PARSE_SET_04}
 * 7. Set @p{spec->set_end} to @p i. @llrref{LLRQ_LIBC_SCAN_PARSE_SET_02}
 * 8. If @p valid is @p true: @llrref{LLRQ_LIBC_SCAN_PARSE_SET_03}
 *    1. Increment @p i.
 * 9. Set @p{*index} to @p i. @llrref{LLRQ_LIBC_SCAN_PARSE_SET_03},
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SET_04}
 * 10. Return @p valid. @llrref{LLRQ_LIBC_SCAN_PARSE_SET_03},
 *     @llrref{LLRQ_LIBC_SCAN_PARSE_SET_04}
 *
 * @calls
 * None.
 */
static bool parse_set(const char *format, size_t *index, scan_spec_t *spec)
{
    size_t i = *index;
    bool valid;

    spec->set_start = i;
    if (format[i] == '^') {
        i++;
    }
    if (format[i] == ']') {
        i++;
    }
    while ((format[i] != ']') && (format[i] != '\0')) {
        i++;
    }
    valid = format[i] == ']';
    spec->set_end = i;
    if (valid) {
        i++;
    }
    *index = i;
    return valid;
}

/**
 * @funcname parse_scan_spec
 *
 * @description
 * Reads a conversion specification of sscanf(), from the byte after its @p{%}:
 * its argument number @p{n$}, its @p{*}, its field width, its @p m, its length
 * modifier, its conversion character and its scanlist, and checks it.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{start, size_t, [in] The index of the byte after the @p{%}.}
 * @row{spec, scan_spec_t *, [out] The specification.}
 * @row{next, size_t *, [out] The index of the byte after it, or of the null
 *   byte that ends the format.}
 * @endtable
 *
 * @return 0 for a valid specification, @p{EINVAL} for an invalid one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{value, size_t, The digits after the @p{%}}
 * @row{valid, bool, Whether the specification is valid so far}
 * @row{more, bool, Whether @p{*} and a field width may follow}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01}: If the conversion specification
 *   after the @p{%} at @p{format[start - 1U]} is valid, @p parse_scan_spec()
 *   shall store in @p{*spec} its argument number n of @p{%%n$} (0 without one),
 *   whether it has @p{*}, its field width (@p{SCAN_NO_WIDTH} without one),
 *   whether it has @p m, its length modifier, its conversion character and the
 *   bounds of its scanlist, set @p{*next} to the index of the byte after it,
 *   and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_03,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_04, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_06,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_07, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_08,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_09, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_10,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_11, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_12,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_14}
 * - @hlrid{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}: If that specification has an
 *   argument number greater than @p{NL_ARGMAX}, a field width of 0, a @p{*} or
 *   a field width with @p{%%n}, a scanlist without its @p{]}, a conversion
 *   character that is not one or doesn't take its length modifier or its @p m,
 *   or no conversion character before the end of the format,
 *   @p parse_scan_spec() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_03,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_04, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_05,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_06, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_07,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_08, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_09,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_10, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_11,
 *     LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_12, LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_13}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01}: @p parse_scan_spec() shall set
 *   @p{spec->position} to 0, @p{spec->suppress} and @p{spec->alloc} to
 *   @p false, @p{spec->width} to @p{SCAN_NO_WIDTH}, and @p{spec->set_start} and
 *   @p{spec->set_end} to 0.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}: If and only if @p{format[start]}
 *   is from @p{'1'} to @p{'9'}, @p parse_scan_spec() shall call
 *   @p parse_width() once to read the digits there.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_03}: If those digits are not followed
 *   by @p{'$'}, @p parse_scan_spec() shall take their value as the field width,
 *   and read no @p{*} and no field width after them.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_04}: If those digits are followed by
 *   @p{'$'} and their value is at most @p{NL_ARGMAX}, @p parse_scan_spec()
 *   shall set @p{spec->position} to it and move past the @p{'$'}.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_05}: If those digits are followed by
 *   @p{'$'} and their value is greater than @p{NL_ARGMAX}, @p parse_scan_spec()
 *   shall take the specification as invalid and move past the @p{'$'}.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_06}: Unless the digits at
 *   @p{format[start]} were a field width, @p parse_scan_spec() shall set
 *   @p{spec->suppress} to @p true and move past a @p{'*'} if one follows.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_07}: Unless the digits at
 *   @p{format[start]} were a field width, if a digit follows,
 *   @p parse_scan_spec() shall read the field width with @p parse_width(),
 *   once, and take the specification as invalid if it is 0.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_08}: If and only if a @p{'m'}
 *   follows, @p parse_scan_spec() shall set @p{spec->alloc} to @p true and move
 *   past it.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_09}: @p parse_scan_spec() shall set
 *   @p{spec->length} to the result of @p{__libc_format_length()}, called once,
 *   @p{spec->conversion} to the byte reached, and move past it unless it is
 *   @p{'\0'}.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_10}: If and only if
 *   @p{spec->conversion} is @p{'['}, @p parse_scan_spec() shall call
 *   @p parse_set() once and take the specification as invalid if it returns
 *   @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_11}: If @p{spec->conversion} is
 *   @p{'n'} and @p{spec->suppress} is @p true or @p{spec->width} is not
 *   @p{SCAN_NO_WIDTH}, @p parse_scan_spec() shall take the specification as
 *   invalid.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_12}: @p parse_scan_spec() shall set
 *   @p{*next} to the index reached.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01,
 *     HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_13}: If the specification is invalid,
 *   or it is valid and @p scan_type(), called once with @p spec, returns
 *   @p{SCAN_ARG_NONE}, @p parse_scan_spec() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 * - @llrid{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_14}: If the specification is valid
 *   and @p scan_type() doesn't return @p{SCAN_ARG_NONE}, @p parse_scan_spec()
 *   shall return 0.
 *   @traced_from{HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01}
 *
 * @design
 * 1. Set @p i to @p start. @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_12}
 * 2. Set @p valid to @p true. @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_13},
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_14}
 * 3. Set @p more to @p true. @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_06},
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_07}
 * 4. Set @p{spec->position} to @p{0U}.
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01}
 * 5. Set @p{spec->suppress} to @p false.
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01}
 * 6. Set @p{spec->width} to @p{SCAN_NO_WIDTH}.
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01}
 * 7. Set @p{spec->alloc} to @p false.
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01}
 * 8. Set @p{spec->set_start} to @p{0U}.
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01}
 * 9. Set @p{spec->set_end} to @p{0U}.
 *    @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_01}
 * 10. If @p{format[i]} is greater than or equal to @p{'1'} and @p{format[i]} is
 *     less than or equal to @p{'9'}: @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02}
 *     1. Call @p parse_width() with the arguments @p format and @p{&i}, and
 *        store the result in @p value.
 *     2. If @p{format[i]} is not equal to @p{'$'}:
 *        @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_03}
 *        1. Set @p{spec->width} to @p value.
 *        2. Set @p more to @p false.
 *     3. Otherwise, if @p value is less than or equal to @p{(size_t)NL_ARGMAX}:
 *        @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_04}
 *        1. Set @p{spec->position} to @p{(uint32_t)value}.
 *        2. Increment @p i.
 *     4. Otherwise: @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_05}
 *        1. Set @p valid to @p false.
 *        2. Increment @p i.
 * 11. If @p more is @p true: @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_06},
 *     @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_07}
 *     1. If @p{format[i]} is equal to @p{'*'}:
 *        @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_06}
 *        1. Set @p{spec->suppress} to @p true.
 *        2. Increment @p i.
 *     2. If @p{format[i]} is greater than or equal to @p{'0'} and @p{format[i]}
 *        is less than or equal to @p{'9'}:
 *        @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_07}
 *        1. Call @p parse_width() with the arguments @p format and @p{&i}, and
 *           store the result in @p{spec->width}.
 *        2. If @p{spec->width} is equal to @p{0U}:
 *           1. Set @p valid to @p false.
 * 12. If @p{format[i]} is equal to @p{'m'}:
 *     @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_08}
 *     1. Set @p{spec->alloc} to @p true.
 *     2. Increment @p i.
 * 13. Call @p{__libc_format_length()} with the arguments @p format and @p{&i},
 *     and store the result in @p{spec->length}.
 *     @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_09}
 * 14. Set @p{spec->conversion} to @p{format[i]}.
 *     @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_09}
 * 15. If @p{format[i]} is not equal to @p{'\0'}:
 *     @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_09}
 *     1. Increment @p i.
 * 16. If @p{spec->conversion} is equal to @p{'['}:
 *     @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_10}
 *     1. Call @p parse_set() with the arguments @p format, @p{&i} and @p spec,
 *        and set @p valid to the result and @p valid.
 * 17. If @p{spec->conversion} is equal to @p{'n'} and (@p{spec->suppress} is
 *     @p true or @p{spec->width} is not equal to @p{SCAN_NO_WIDTH}):
 *     @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_11}
 *     1. Set @p valid to @p false.
 * 18. Set @p{*next} to @p i. @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_12}
 * 19. If @p valid is @p true and the result of @p scan_type() for @p spec is
 *     not equal to @p{SCAN_ARG_NONE}:
 *     @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_14}
 *     1. Return @p 0.
 * 20. Otherwise: @llrref{LLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_13}
 *     1. Return @p{EINVAL}.
 *
 * @calls
 * - parse_width()
 * - `__libc_format_length()`
 * - parse_set()
 * - scan_type()
 */
static int32_t parse_scan_spec(const char *format, size_t start,
                               scan_spec_t *spec, size_t *next)
{
    size_t i = start;
    size_t value;
    bool valid = true;
    bool more = true;

    spec->position = 0U;
    spec->suppress = false;
    spec->width = SCAN_NO_WIDTH;
    spec->alloc = false;
    spec->set_start = 0U;
    spec->set_end = 0U;
    if ((format[i] >= '1') && (format[i] <= '9')) {
        value = parse_width(format, &i);
        if (format[i] != '$') {
            spec->width = value;
            more = false;
        } else if (value <= (size_t) NL_ARGMAX) {
            spec->position = (uint32_t) value;
            i++;
        } else {
            valid = false;
            i++;
        }
    }
    if (more) {
        if (format[i] == '*') {
            spec->suppress = true;
            i++;
        }
        if ((format[i] >= '0') && (format[i] <= '9')) {
            spec->width = parse_width(format, &i);
            if (spec->width == 0U) {
                valid = false;
            }
        }
    }
    if (format[i] == 'm') {
        spec->alloc = true;
        i++;
    }
    spec->length = __libc_format_length(format, &i);
    spec->conversion = format[i];
    if (format[i] != '\0') {
        i++;
    }
    if (spec->conversion == '[') {
        valid = parse_set(format, &i, spec) && valid;
    }
    if ((spec->conversion == 'n') &&
        (spec->suppress || (spec->width != SCAN_NO_WIDTH))) {
        valid = false;
    }
    *next = i;
    if (valid && (scan_type(spec) != SCAN_ARG_NONE)) {
        return 0;
    } else {
        return EINVAL;
    }
}

/**
 * @funcname scan_record
 *
 * @description
 * Records the type of a numbered argument of sscanf(), and checks that it is
 * the type that the other specifications give it.
 *
 * @params
 * @table
 * @row{scan, scan_scan_t *, [in,out] What the format says of its arguments.}
 * @row{number, uint32_t, [in] The argument number, from 1 to @p{NL_ARGMAX}.}
 * @row{type, scan_arg_e, [in] Its type.}
 * @endtable
 *
 * @return @p true if the type is the one recorded, if any; @p false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{valid, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_RECORD_01}: If no type is recorded for
 *   @p number, @p scan_record() shall record @p type for it, raise
 *   @p{scan->count} to @p number if it is less, and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_RECORD_01, LLRQ_LIBC_SCAN_SCAN_RECORD_03,
 *     LLRQ_LIBC_SCAN_SCAN_RECORD_04}
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_RECORD_02}: If @p type is recorded for
 *   @p number, @p scan_record() shall raise @p{scan->count} to @p number if it
 *   is less, and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_RECORD_02, LLRQ_LIBC_SCAN_SCAN_RECORD_03,
 *     LLRQ_LIBC_SCAN_SCAN_RECORD_04}
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_RECORD_03}: If another type is recorded for
 *   @p number, @p scan_record() shall raise @p{scan->count} to @p number if it
 *   is less, and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_RECORD_02, LLRQ_LIBC_SCAN_SCAN_RECORD_03,
 *     LLRQ_LIBC_SCAN_SCAN_RECORD_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RECORD_01}: If @p{scan->types[number - 1U]} is
 *   @p{SCAN_ARG_NONE}, @p scan_record() shall set it to @p type.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RECORD_01}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RECORD_02}: If @p{scan->types[number - 1U]} is
 *   not @p{SCAN_ARG_NONE}, @p scan_record() shall set @p valid to @p true if it
 *   is @p type and to @p false if not.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RECORD_02, HLRQ_LIBC_SCAN_SCAN_RECORD_03}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RECORD_03}: If and only if @p number is greater
 *   than @p{scan->count}, @p scan_record() shall set @p{scan->count} to
 *   @p number.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RECORD_01, HLRQ_LIBC_SCAN_SCAN_RECORD_02,
 *     HLRQ_LIBC_SCAN_SCAN_RECORD_03}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RECORD_04}: @p scan_record() shall return
 *   @p valid, which starts @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RECORD_01, HLRQ_LIBC_SCAN_SCAN_RECORD_02,
 *     HLRQ_LIBC_SCAN_SCAN_RECORD_03}
 *
 * @design
 * 1. Set @p valid to @p true. @llrref{LLRQ_LIBC_SCAN_SCAN_RECORD_04}
 * 2. If @p{scan->types[number - 1U]} is equal to @p{SCAN_ARG_NONE}:
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_RECORD_01}
 *    1. Set @p{scan->types[number - 1U]} to @p type.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SCAN_SCAN_RECORD_02}
 *    1. Set @p valid to @p{scan->types[number - 1U] == type}.
 * 4. If @p number is greater than @p{scan->count}:
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_RECORD_03}
 *    1. Set @p{scan->count} to @p number.
 * 5. Return @p valid. @llrref{LLRQ_LIBC_SCAN_SCAN_RECORD_04}
 *
 * @calls
 * None.
 */
static bool scan_record(scan_scan_t *scan, uint32_t number, scan_arg_e type)
{
    bool valid = true;

    if (scan->types[number - 1U] == SCAN_ARG_NONE) {
        scan->types[number - 1U] = type;
    } else {
        valid = scan->types[number - 1U] == type;
    }
    if (number > scan->count) {
        scan->count = number;
    }
    return valid;
}

/**
 * @funcname scan_spec_args
 *
 * @description
 * Adds what a conversion specification of sscanf() says of its argument to what
 * the format says: a numbered one records the type of its argument; a
 * suppressed one takes none; a format doesn't mix numbered and unnumbered
 * specifications that take an argument.
 *
 * @params
 * @table
 * @row{scan, scan_scan_t *, [in,out] What the format says of its arguments.}
 * @row{spec, const scan_spec_t *, [in] A valid conversion specification.}
 * @endtable
 *
 * @return @p true if the specification agrees with the others, @p false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{valid, bool, Whether the type of its argument agrees}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_01}: If @p spec suppresses its
 *   assignment, @p scan_spec_args() shall leave @p{*scan} as it is and return
 *   @p true unless the format already has both forms of specifications.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_01,
 *     LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_04, LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_05}
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_02}: If @p spec is numbered and
 *   doesn't suppress, @p scan_spec_args() shall set @p{scan->numbered} to
 *   @p true, record the type of its argument for its number with
 *   @p scan_record(), and return @p true if that type agrees and the format has
 *   no unnumbered specification with an argument, @p false if not.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_02,
 *     LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_04, LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_05}
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_03}: If @p spec is unnumbered and
 *   doesn't suppress, @p scan_spec_args() shall set @p{scan->unnumbered} to
 *   @p true and return @p true if the format has no numbered specification,
 *   @p false if it has one.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_03,
 *     LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_04, LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_01}: If @p{spec->suppress} is @p true,
 *   @p scan_spec_args() shall change nothing in @p{*scan}.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_01}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_02}: If @p{spec->suppress} is @p false
 *   and @p{spec->position} is not 0, @p scan_spec_args() shall set
 *   @p{scan->numbered} to @p true and @p valid to the result of
 *   @p scan_record(), called once with @p scan, @p{spec->position} and the
 *   result of @p scan_type() for @p spec.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_02}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_03}: If @p{spec->suppress} is @p false
 *   and @p{spec->position} is 0, @p scan_spec_args() shall set
 *   @p{scan->unnumbered} to @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_03}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_04}: If @p valid is @p true and
 *   @p{scan->numbered} and @p{scan->unnumbered} are not both @p true,
 *   @p scan_spec_args() shall return @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_01,
 *     HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_02, HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_03}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_05}: If @p valid is @p false, or
 *   @p{scan->numbered} and @p{scan->unnumbered} are both @p true,
 *   @p scan_spec_args() shall return @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_01,
 *     HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_02, HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_03}
 *
 * @design
 * 1. Set @p valid to @p true. @llrref{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_04}
 * 2. If @p{spec->suppress} is @p true:
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_01}
 * 3. Otherwise, if @p{spec->position} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_02}
 *    1. Set @p{scan->numbered} to @p true.
 *    2. Call @p scan_type() with the argument @p spec, then @p scan_record()
 *       with the arguments @p scan, @p{spec->position} and that result, and
 *       store the result in @p valid.
 * 4. Otherwise: @llrref{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_03}
 *    1. Set @p{scan->unnumbered} to @p true.
 * 5. Return @p{valid && !(scan->numbered && scan->unnumbered)}.
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_04},
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_05}
 *
 * @calls
 * - scan_type()
 * - scan_record()
 */
static bool scan_spec_args(scan_scan_t *scan, const scan_spec_t *spec)
{
    bool valid = true;

    if (spec->suppress) {
        /* No argument: allowed in both forms of format. */
    } else if (spec->position != 0U) {
        scan->numbered = true;
        valid = scan_record(scan, spec->position, scan_type(spec));
    } else {
        scan->unnumbered = true;
    }
    return valid && !(scan->numbered && scan->unnumbered);
}

/**
 * @funcname check_format
 *
 * @description
 * Reads all the conversion specifications of a format of sscanf() before any
 * input is read: checks each of them, checks that the format doesn't mix
 * numbered and unnumbered ones, and gives the type of each numbered argument,
 * all of them from the first to the last being taken.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format, a string.}
 * @row{scan, scan_scan_t *, [out] What the format says of its arguments.}
 * @endtable
 *
 * @return 0 for a valid format, else @p{EINVAL}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{spec, scan_spec_t, A conversion specification}
 * @row{i, size_t, The index of the next byte of @p format}
 * @row{k, uint32_t, The index of an argument}
 * @row{error, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_CHECK_FORMAT_01}: If every conversion specification
 *   of @p format is valid, the format doesn't mix numbered and unnumbered ones
 *   that take an argument, takes no numbered argument with two types and takes
 *   every argument from the first to the greatest number, @p check_format()
 *   shall set @p{scan->numbered} and @p{scan->unnumbered} to whether it has
 *   those specifications, @p{scan->count} to the greatest number (0 without
 *   one) and @p{scan->types} to the type of each numbered argument, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CHECK_FORMAT_01, LLRQ_LIBC_SCAN_CHECK_FORMAT_02,
 *     LLRQ_LIBC_SCAN_CHECK_FORMAT_03, LLRQ_LIBC_SCAN_CHECK_FORMAT_04,
 *     LLRQ_LIBC_SCAN_CHECK_FORMAT_05, LLRQ_LIBC_SCAN_CHECK_FORMAT_06,
 *     LLRQ_LIBC_SCAN_CHECK_FORMAT_07, LLRQ_LIBC_SCAN_CHECK_FORMAT_08}
 * - @hlrid{HLRQ_LIBC_SCAN_CHECK_FORMAT_02}: If a conversion specification of
 *   @p format is invalid, or the format mixes numbered and unnumbered ones,
 *   takes a numbered argument with two types, or doesn't take one of the
 *   numbers from 1 to the greatest, @p check_format() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CHECK_FORMAT_01, LLRQ_LIBC_SCAN_CHECK_FORMAT_02,
 *     LLRQ_LIBC_SCAN_CHECK_FORMAT_03, LLRQ_LIBC_SCAN_CHECK_FORMAT_04,
 *     LLRQ_LIBC_SCAN_CHECK_FORMAT_05, LLRQ_LIBC_SCAN_CHECK_FORMAT_06,
 *     LLRQ_LIBC_SCAN_CHECK_FORMAT_07, LLRQ_LIBC_SCAN_CHECK_FORMAT_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_CHECK_FORMAT_01}: @p check_format() shall set
 *   @p{scan->numbered} and @p{scan->unnumbered} to @p false, @p{scan->count} to
 *   0 and the @p{NL_ARGMAX} elements of @p{scan->types} to @p{SCAN_ARG_NONE}.
 *   @traced_from{HLRQ_LIBC_SCAN_CHECK_FORMAT_01,
 *     HLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 * - @llrid{LLRQ_LIBC_SCAN_CHECK_FORMAT_02}: @p check_format() shall read the
 *   bytes of @p format from the first while the byte reached is not @p{'\0'}
 *   and @p error is 0.
 *   @traced_from{HLRQ_LIBC_SCAN_CHECK_FORMAT_01,
 *     HLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 * - @llrid{LLRQ_LIBC_SCAN_CHECK_FORMAT_03}: If the byte reached is not
 *   @p{'%%'}, @p check_format() shall move to the next one.
 *   @traced_from{HLRQ_LIBC_SCAN_CHECK_FORMAT_01,
 *     HLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 * - @llrid{LLRQ_LIBC_SCAN_CHECK_FORMAT_04}: If the byte reached is @p{'%%'} and
 *   the next one is @p{'%%'}, @p check_format() shall move past both.
 *   @traced_from{HLRQ_LIBC_SCAN_CHECK_FORMAT_01,
 *     HLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 * - @llrid{LLRQ_LIBC_SCAN_CHECK_FORMAT_05}: If the byte reached is @p{'%%'} and
 *   the next one is not @p{'%%'}, @p check_format() shall call
 *   @p parse_scan_spec() once with @p format and the index of that next byte,
 *   store the result in @p error, and move to the index after the
 *   specification.
 *   @traced_from{HLRQ_LIBC_SCAN_CHECK_FORMAT_01,
 *     HLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 * - @llrid{LLRQ_LIBC_SCAN_CHECK_FORMAT_06}: If and only if @p parse_scan_spec()
 *   returns 0, @p check_format() shall call @p scan_spec_args() once with
 *   @p scan and the specification, and set @p error to @p{EINVAL} if it returns
 *   @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_CHECK_FORMAT_01,
 *     HLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 * - @llrid{LLRQ_LIBC_SCAN_CHECK_FORMAT_07}: If and only if @p error is 0 after
 *   the last byte, @p check_format() shall set @p error to @p{EINVAL} if one of
 *   the first @p{scan->count} elements of @p{scan->types} is @p{SCAN_ARG_NONE}.
 *   @traced_from{HLRQ_LIBC_SCAN_CHECK_FORMAT_01,
 *     HLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 * - @llrid{LLRQ_LIBC_SCAN_CHECK_FORMAT_08}: @p check_format() shall return
 *   @p error.
 *   @traced_from{HLRQ_LIBC_SCAN_CHECK_FORMAT_01,
 *     HLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_02},
 *    @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_08}
 * 3. Set @p{scan->numbered} to @p false.
 *    @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_01}
 * 4. Set @p{scan->unnumbered} to @p false.
 *    @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_01}
 * 5. Set @p{scan->count} to @p{0U}. @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_01}
 * 6. Set @p k to @p{0U}; then while @p k is less than @p{(uint32_t)NL_ARGMAX},
 *    repeat (after each pass: increment @p k):
 *    @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_01}
 *    1. Set @p{scan->types[k]} to @p{SCAN_ARG_NONE}.
 * 7. While @p{format[i]} is not equal to @p{'\0'} and @p error is equal to
 *    @p 0: @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_02}
 *    1. If @p{format[i]} is not equal to @p{'%%'}:
 *       @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_03}
 *       1. Increment @p i.
 *    2. Otherwise, if @p{format[i + 1U]} is equal to @p{'%%'}:
 *       @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_04}
 *       1. Add @p{2U} to @p i.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_05},
 *       @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_06}
 *       1. Call @p parse_scan_spec() with the arguments @p format, @p{i + 1U},
 *          @p{&spec} and @p{&i}, and store the result in @p error.
 *          @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_05}
 *       2. If @p error is equal to @p 0:
 *          @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_06}
 *          1. Call @p scan_spec_args() with the arguments @p scan and
 *             @p{&spec}; if the result is @p false:
 *             1. Set @p error to @p{EINVAL}.
 * 8. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_07}
 *    1. Set @p k to @p{0U}; then while @p k is less than @p{scan->count},
 *       repeat (after each pass: increment @p k):
 *       1. If @p{scan->types[k]} is equal to @p{SCAN_ARG_NONE}:
 *          1. Set @p error to @p{EINVAL}.
 * 9. Return @p error. @llrref{LLRQ_LIBC_SCAN_CHECK_FORMAT_08}
 *
 * @calls
 * - parse_scan_spec()
 * - scan_spec_args()
 */
static int32_t check_format(const char *format, scan_scan_t *scan)
{
    scan_spec_t spec;
    size_t i = 0U;
    uint32_t k;
    int32_t error = 0;

    scan->numbered = false;
    scan->unnumbered = false;
    scan->count = 0U;
    for (k = 0U; k < (uint32_t) NL_ARGMAX; k++) {
        scan->types[k] = SCAN_ARG_NONE;
    }
    while ((format[i] != '\0') && (error == 0)) {
        if (format[i] != '%') {
            i++;
        } else if (format[i + 1U] == '%') {
            i += 2U;
        } else {
            error = parse_scan_spec(format, i + 1U, &spec, &i);
            if (error == 0) {
                if (!scan_spec_args(scan, &spec)) {
                    error = EINVAL;
                }
            }
        }
    }
    if (error == 0) {
        for (k = 0U; k < scan->count; k++) {
            if (scan->types[k] == SCAN_ARG_NONE) {
                error = EINVAL;
            }
        }
    }
    return error;
}

/**
 * @funcname read_pointer
 *
 * @description
 * Reads the next argument of a list of arguments of sscanf(), a pointer of a
 * given type, into the member of an argument for that type.
 *
 * @params
 * @table
 * @row{ap, va_list *, [in,out] The list of arguments.}
 * @row{type, scan_arg_e, [in] The type of the argument.}
 * @row{arg, scan_arg_t *, [out] The argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_READ_POINTER_01}: If @p type is not
 *   @p{SCAN_ARG_NONE}, @p read_pointer() shall read the next argument of
 *   @p{*ap}, of the pointer type that @p type names, and store it in the member
 *   of @p{*arg} for that type.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SCAN_READ_POINTER_01}
 * - @hlrid{HLRQ_LIBC_SCAN_READ_POINTER_02}: If @p type is @p{SCAN_ARG_NONE},
 *   @p read_pointer() shall read no argument and leave @p{*arg} as it is.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SCAN_READ_POINTER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_READ_POINTER_01}: @p read_pointer() shall read the
 *   next argument of @p{*ap} with @p va_arg(), once, of the type and into the
 *   member that @p type gives: @p{SCAN_ARG_SCHAR}: @p{signed char *} into
 *   @p{arg->hh}; @p{SCAN_ARG_SHORT}: @p{short *} into @p{arg->h};
 *   @p{SCAN_ARG_INT}: @p{int *} into @p{arg->i}; @p{SCAN_ARG_LONG}: @p{long *}
 *   into @p{arg->l}; @p{SCAN_ARG_LLONG}: @p{long long *} into @p{arg->ll};
 *   @p{SCAN_ARG_INTMAX}: @p{intmax_t *} into @p{arg->j}; @p{SCAN_ARG_PTRDIFF}:
 *   @p{ptrdiff_t *} into @p{arg->t}; @p{SCAN_ARG_UCHAR}: @p{unsigned char *}
 *   into @p{arg->uhh}; @p{SCAN_ARG_USHORT}: @p{unsigned short *} into
 *   @p{arg->uh}; @p{SCAN_ARG_UINT}: @p{unsigned int *} into @p{arg->u};
 *   @p{SCAN_ARG_ULONG}: @p{unsigned long *} into @p{arg->ul};
 *   @p{SCAN_ARG_ULLONG}: @p{unsigned long long *} into @p{arg->ull};
 *   @p{SCAN_ARG_UINTMAX}: @p{uintmax_t *} into @p{arg->uj}; @p{SCAN_ARG_SIZE}:
 *   @p{size_t *} into @p{arg->z}; @p{SCAN_ARG_FLOAT}: @p{float *} into
 *   @p{arg->f}; @p{SCAN_ARG_DOUBLE}: @p{double *} into @p{arg->d};
 *   @p{SCAN_ARG_LDOUBLE}: @p{long double *} into @p{arg->ld};
 *   @p{SCAN_ARG_CHARS}: @p{char *} into @p{arg->s}; @p{SCAN_ARG_WCHARS}:
 *   @p{wchar_t *} into @p{arg->ws}; @p{SCAN_ARG_PCHARS}: @p{char **} into
 *   @p{arg->ps}; @p{SCAN_ARG_PWCHARS}: @p{wchar_t **} into @p{arg->pws};
 *   @p{SCAN_ARG_POINTER}: @p{void **} into @p{arg->p}.
 *   @traced_from{HLRQ_LIBC_SCAN_READ_POINTER_01}
 * - @llrid{LLRQ_LIBC_SCAN_READ_POINTER_02}: For any other @p type,
 *   @p read_pointer() shall read no argument.
 *   @traced_from{HLRQ_LIBC_SCAN_READ_POINTER_02}
 *
 * @design
 * 1. Depending on @p type: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01},
 *    @llrref{LLRQ_LIBC_SCAN_READ_POINTER_02}
 *    1. Case @p{SCAN_ARG_SCHAR}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{signed char *}, and store the result in @p{arg->hh}.
 *       2. Leave the switch.
 *    2. Case @p{SCAN_ARG_SHORT}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{short *}, and store the result in @p{arg->h}.
 *       2. Leave the switch.
 *    3. Case @p{SCAN_ARG_INT}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and @p{int *},
 *          and store the result in @p{arg->i}.
 *       2. Leave the switch.
 *    4. Case @p{SCAN_ARG_LONG}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and @p{long *},
 *          and store the result in @p{arg->l}.
 *       2. Leave the switch.
 *    5. Case @p{SCAN_ARG_LLONG}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{long long *}, and store the result in @p{arg->ll}.
 *       2. Leave the switch.
 *    6. Case @p{SCAN_ARG_INTMAX}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{intmax_t *}, and store the result in @p{arg->j}.
 *       2. Leave the switch.
 *    7. Case @p{SCAN_ARG_PTRDIFF}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{ptrdiff_t *}, and store the result in @p{arg->t}.
 *       2. Leave the switch.
 *    8. Case @p{SCAN_ARG_UCHAR}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{unsigned char *}, and store the result in @p{arg->uhh}.
 *       2. Leave the switch.
 *    9. Case @p{SCAN_ARG_USHORT}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{unsigned short *}, and store the result in @p{arg->uh}.
 *       2. Leave the switch.
 *    10. Case @p{SCAN_ARG_UINT}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{unsigned int *}, and store the result in @p{arg->u}.
 *        2. Leave the switch.
 *    11. Case @p{SCAN_ARG_ULONG}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{unsigned long *}, and store the result in @p{arg->ul}.
 *        2. Leave the switch.
 *    12. Case @p{SCAN_ARG_ULLONG}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{unsigned long long *}, and store the result in @p{arg->ull}.
 *        2. Leave the switch.
 *    13. Case @p{SCAN_ARG_UINTMAX}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{uintmax_t *}, and store the result in @p{arg->uj}.
 *        2. Leave the switch.
 *    14. Case @p{SCAN_ARG_SIZE}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{size_t *}, and store the result in @p{arg->z}.
 *        2. Leave the switch.
 *    15. Case @p{SCAN_ARG_FLOAT}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{float *}, and store the result in @p{arg->f}.
 *        2. Leave the switch.
 *    16. Case @p{SCAN_ARG_DOUBLE}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{double *}, and store the result in @p{arg->d}.
 *        2. Leave the switch.
 *    17. Case @p{SCAN_ARG_LDOUBLE}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{long double *}, and store the result in @p{arg->ld}.
 *        2. Leave the switch.
 *    18. Case @p{SCAN_ARG_CHARS}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{char *}, and store the result in @p{arg->s}.
 *        2. Leave the switch.
 *    19. Case @p{SCAN_ARG_WCHARS}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{wchar_t *}, and store the result in @p{arg->ws}.
 *        2. Leave the switch.
 *    20. Case @p{SCAN_ARG_PCHARS}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{char **}, and store the result in @p{arg->ps}.
 *        2. Leave the switch.
 *    21. Case @p{SCAN_ARG_PWCHARS}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{wchar_t **}, and store the result in @p{arg->pws}.
 *        2. Leave the switch.
 *    22. Case @p{SCAN_ARG_POINTER}: @llrref{LLRQ_LIBC_SCAN_READ_POINTER_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{void **}, and store the result in @p{arg->p}.
 *        2. Leave the switch.
 *    23. Otherwise (default): @llrref{LLRQ_LIBC_SCAN_READ_POINTER_02}
 *        1. Leave the switch.
 *
 * @calls
 * None.
 */
static void read_pointer(va_list *ap, scan_arg_e type, scan_arg_t *arg)
{
    switch (type) {
        case SCAN_ARG_SCHAR:
            arg->hh = va_arg(*ap, signed char *);
            break;
        case SCAN_ARG_SHORT:
            arg->h = va_arg(*ap, short *);
            break;
        case SCAN_ARG_INT:
            arg->i = va_arg(*ap, int *);
            break;
        case SCAN_ARG_LONG:
            arg->l = va_arg(*ap, long *);
            break;
        case SCAN_ARG_LLONG:
            arg->ll = va_arg(*ap, long long *);
            break;
        case SCAN_ARG_INTMAX:
            arg->j = va_arg(*ap, intmax_t *);
            break;
        case SCAN_ARG_PTRDIFF:
            arg->t = va_arg(*ap, ptrdiff_t *);
            break;
        case SCAN_ARG_UCHAR:
            arg->uhh = va_arg(*ap, unsigned char *);
            break;
        case SCAN_ARG_USHORT:
            arg->uh = va_arg(*ap, unsigned short *);
            break;
        case SCAN_ARG_UINT:
            arg->u = va_arg(*ap, unsigned int *);
            break;
        case SCAN_ARG_ULONG:
            arg->ul = va_arg(*ap, unsigned long *);
            break;
        case SCAN_ARG_ULLONG:
            arg->ull = va_arg(*ap, unsigned long long *);
            break;
        case SCAN_ARG_UINTMAX:
            arg->uj = va_arg(*ap, uintmax_t *);
            break;
        case SCAN_ARG_SIZE:
            arg->z = va_arg(*ap, size_t *);
            break;
        case SCAN_ARG_FLOAT:
            arg->f = va_arg(*ap, float *);
            break;
        case SCAN_ARG_DOUBLE:
            arg->d = va_arg(*ap, double *);
            break;
        case SCAN_ARG_LDOUBLE:
            arg->ld = va_arg(*ap, long double *);
            break;
        case SCAN_ARG_CHARS:
            arg->s = va_arg(*ap, char *);
            break;
        case SCAN_ARG_WCHARS:
            arg->ws = va_arg(*ap, wchar_t *);
            break;
        case SCAN_ARG_PCHARS:
            arg->ps = va_arg(*ap, char **);
            break;
        case SCAN_ARG_PWCHARS:
            arg->pws = va_arg(*ap, wchar_t **);
            break;
        case SCAN_ARG_POINTER:
            arg->p = va_arg(*ap, void **);
            break;
        default:
            /* SCAN_ARG_NONE: no argument. */
            break;
    }
}

/**
 * @funcname get_pointer
 *
 * @description
 * Gives the argument of a conversion of sscanf(): the next one of the list in
 * an unnumbered format, the one of its number in a numbered format.
 *
 * @params
 * @table
 * @row{st, const scan_state_t *, [in] The state of the conversion.}
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{arg, scan_arg_t *, [out] The argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_GET_POINTER_01}: If @p{st->args} is not @p NULL (a
 *   numbered format), @p get_pointer() shall store in @p{*arg} the argument
 *   numbered @p{spec->position}.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_GET_POINTER_01}
 * - @hlrid{HLRQ_LIBC_SCAN_GET_POINTER_02}: If @p{st->args} is @p NULL,
 *   @p get_pointer() shall read the next argument of @p{*st->ap}, of the type
 *   that @p scan_type() gives for @p spec, as @p read_pointer() does.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SCAN_GET_POINTER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_GET_POINTER_01}: If @p{st->args} is not @p NULL,
 *   @p get_pointer() shall copy @p{st->args[spec->position - 1U]} to @p{*arg}.
 *   @traced_from{HLRQ_LIBC_SCAN_GET_POINTER_01}
 * - @llrid{LLRQ_LIBC_SCAN_GET_POINTER_02}: If @p{st->args} is @p NULL,
 *   @p get_pointer() shall call @p read_pointer() once with @p{st->ap}, the
 *   result of @p scan_type() for @p spec, and @p arg.
 *   @traced_from{HLRQ_LIBC_SCAN_GET_POINTER_02}
 *
 * @design
 * 1. If @p{st->args} is not equal to @p NULL:
 *    @llrref{LLRQ_LIBC_SCAN_GET_POINTER_01}
 *    1. Set @p{*arg} to @p{st->args[spec->position - 1U]}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_SCAN_GET_POINTER_02}
 *    1. Call @p scan_type() with the argument @p spec, then @p read_pointer()
 *       with the arguments @p{st->ap}, that result and @p arg.
 *
 * @calls
 * - scan_type()
 * - read_pointer()
 */
static void get_pointer(const scan_state_t *st, const scan_spec_t *spec,
                    scan_arg_t *arg)
{
    if (st->args != NULL) {
        *arg = st->args[spec->position - 1U];
    } else {
        read_pointer(st->ap, scan_type(spec), arg);
    }
}

/**
 * @funcname fail
 *
 * @description
 * Ends a conversion of sscanf() with a failure: a matching failure (an input
 * that doesn't match), or an input failure (the end of the input, or an error).
 *
 * @params
 * @table
 * @row{st, scan_state_t *, [in,out] The state of the conversion.}
 * @row{matching, bool, [in] Whether it is a matching failure.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_FAIL_01}: @p fail() shall mark the conversion of
 *   @p st as ended, by a matching failure if @p matching is @p true and by an
 *   input failure if not.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_FAIL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_FAIL_01}: @p fail() shall set @p{st->ended} to
 *   @p true and @p{st->matching} to @p matching.
 *   @traced_from{HLRQ_LIBC_SCAN_FAIL_01}
 *
 * @design
 * 1. Set @p{st->ended} to @p true. @llrref{LLRQ_LIBC_SCAN_FAIL_01}
 * 2. Set @p{st->matching} to @p matching. @llrref{LLRQ_LIBC_SCAN_FAIL_01}
 *
 * @calls
 * None.
 */
static void fail(scan_state_t *st, bool matching)
{
    st->ended = true;
    st->matching = matching;
}

/**
 * @funcname clamp_signed
 *
 * @description
 * Gives the value of an integer read by sscanf() in a signed type whose limits
 * are given: the value itself, or the nearest limit if it is out of them.
 *
 * @params
 * @table
 * @row{number, const scan_number_t *, [in] The integer read.}
 * @row{min, intmax_t, [in] The least value of the type.}
 * @row{max, intmax_t, [in] The greatest value of the type.}
 * @endtable
 *
 * @return The value, from @p min to @p max.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, intmax_t, The result}
 * @row{negated, uintmax_t, The magnitude negated modulo 2 to the power 64}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_CLAMP_SIGNED_01}: If the integer is from @p min to
 *   @p max, @p clamp_signed() shall return it.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CLAMP_SIGNED_01, LLRQ_LIBC_SCAN_CLAMP_SIGNED_03,
 *     LLRQ_LIBC_SCAN_CLAMP_SIGNED_05}
 * - @hlrid{HLRQ_LIBC_SCAN_CLAMP_SIGNED_02}: If the integer is less than @p min,
 *   @p clamp_signed() shall return @p min.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CLAMP_SIGNED_01, LLRQ_LIBC_SCAN_CLAMP_SIGNED_02}
 * - @hlrid{HLRQ_LIBC_SCAN_CLAMP_SIGNED_03}: If the integer is greater than
 *   @p max, @p clamp_signed() shall return @p max.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CLAMP_SIGNED_01, LLRQ_LIBC_SCAN_CLAMP_SIGNED_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_CLAMP_SIGNED_01}: @p clamp_signed() shall take the
 *   integer as negative if @p{number->negative} is @p true, and as not negative
 *   if not.
 *   @traced_from{HLRQ_LIBC_SCAN_CLAMP_SIGNED_01,
 *     HLRQ_LIBC_SCAN_CLAMP_SIGNED_02, HLRQ_LIBC_SCAN_CLAMP_SIGNED_03}
 * - @llrid{LLRQ_LIBC_SCAN_CLAMP_SIGNED_02}: If the integer is negative and
 *   @p{number->overflow} is @p true or its magnitude is greater than minus
 *   @p min, @p clamp_signed() shall return @p min.
 *   @traced_from{HLRQ_LIBC_SCAN_CLAMP_SIGNED_02}
 * - @llrid{LLRQ_LIBC_SCAN_CLAMP_SIGNED_03}: If the integer is negative,
 *   @p{number->overflow} is @p false and its magnitude is at most minus @p min,
 *   @p clamp_signed() shall return minus the magnitude.
 *   @traced_from{HLRQ_LIBC_SCAN_CLAMP_SIGNED_01}
 * - @llrid{LLRQ_LIBC_SCAN_CLAMP_SIGNED_04}: If the integer is not negative and
 *   @p{number->overflow} is @p true or its magnitude is greater than @p max,
 *   @p clamp_signed() shall return @p max.
 *   @traced_from{HLRQ_LIBC_SCAN_CLAMP_SIGNED_03}
 * - @llrid{LLRQ_LIBC_SCAN_CLAMP_SIGNED_05}: If the integer is not negative,
 *   @p{number->overflow} is @p false and its magnitude is at most @p max,
 *   @p clamp_signed() shall return the magnitude.
 *   @traced_from{HLRQ_LIBC_SCAN_CLAMP_SIGNED_01}
 *
 * @design
 * 1. If @p{number->negative} is @p true:
 *    @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_01},
 *    @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_02},
 *    @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_03}
 *    1. If @p{number->overflow} is @p true or @p{number->magnitude} is greater
 *       than @p{0U - (uintmax_t)min}: @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_02}
 *       1. Set @p value to @p min.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_03}
 *       1. Set @p negated to @p{0U - number->magnitude}.
 *       2. Set @p value to @p{(intmax_t)negated}.
 * 2. Otherwise, if @p{number->overflow} is @p true or @p{number->magnitude} is
 *    greater than @p{(uintmax_t)max}: @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_04}
 *    1. Set @p value to @p max.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_05}
 *    1. Set @p value to @p{(intmax_t)number->magnitude}.
 * 4. Return @p value. @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_02},
 *    @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_03},
 *    @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_04},
 *    @llrref{LLRQ_LIBC_SCAN_CLAMP_SIGNED_05}
 *
 * @calls
 * None.
 */
static intmax_t clamp_signed(const scan_number_t *number, intmax_t min,
                             intmax_t max)
{
    intmax_t value;
    uintmax_t negated;

    if (number->negative) {
        if (number->overflow ||
            (number->magnitude > (0U - (uintmax_t) min))) {
            value = min;
        } else {
            negated = 0U - number->magnitude;
            value = (intmax_t) negated;
        }
    } else if (number->overflow || (number->magnitude > (uintmax_t) max)) {
        value = max;
    } else {
        value = (intmax_t) number->magnitude;
    }
    return value;
}

/**
 * @funcname clamp_unsigned
 *
 * @description
 * Gives the value of an integer read by sscanf() in an unsigned type whose
 * greatest value is given: a negative integer is first negated in uintmax_t, as
 * strtoumax() does, then the value is the greatest of the type if it is
 * greater.
 *
 * @params
 * @table
 * @row{number, const scan_number_t *, [in] The integer read.}
 * @row{max, uintmax_t, [in] The greatest value of the type.}
 * @endtable
 *
 * @return The value, at most @p max.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uintmax_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01}: If the magnitude of the integer
 *   is at most @p{UINTMAX_MAX}, @p clamp_unsigned() shall return the magnitude,
 *   negated modulo 2 to the power 64 if the integer is negative, or @p max if
 *   that is greater.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01,
 *     LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_02, LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_03}
 * - @hlrid{HLRQ_LIBC_SCAN_CLAMP_UNSIGNED_02}: If the magnitude of the integer
 *   is greater than @p{UINTMAX_MAX}, @p clamp_unsigned() shall return @p max.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01,
 *     LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01}: @p clamp_unsigned() shall take
 *   @p{UINTMAX_MAX} if @p{number->overflow} is @p true, and
 *   @p{number->magnitude} if not.
 *   @traced_from{HLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01,
 *     HLRQ_LIBC_SCAN_CLAMP_UNSIGNED_02}
 * - @llrid{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_02}: If @p{number->overflow} is
 *   @p false and @p{number->negative} is @p true, @p clamp_unsigned() shall
 *   take 0 minus the magnitude instead.
 *   @traced_from{HLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01}
 * - @llrid{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_03}: @p clamp_unsigned() shall return
 *   the value taken, or @p max if it is greater.
 *   @traced_from{HLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01,
 *     HLRQ_LIBC_SCAN_CLAMP_UNSIGNED_02}
 *
 * @design
 * 1. Set @p value to @p{UINTMAX_MAX}. @llrref{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01}
 * 2. If @p{number->overflow} is @p false:
 *    @llrref{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01},
 *    @llrref{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_02}
 *    1. Set @p value to @p{number->magnitude}.
 *    2. If @p{number->negative} is @p true:
 *       @llrref{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_02}
 *       1. Set @p value to @p{0U - value}.
 * 3. If @p value is greater than @p max:
 *    @llrref{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_03}
 *    1. Set @p value to @p max.
 * 4. Return @p value. @llrref{LLRQ_LIBC_SCAN_CLAMP_UNSIGNED_03}
 *
 * @calls
 * None.
 */
static uintmax_t clamp_unsigned(const scan_number_t *number, uintmax_t max)
{
    uintmax_t value = UINTMAX_MAX;

    if (!number->overflow) {
        value = number->magnitude;
        if (number->negative) {
            value = 0U - value;
        }
    }
    if (value > max) {
        value = max;
    }
    return value;
}

/**
 * @funcname store_integer
 *
 * @description
 * Stores an integer read by sscanf() in the object of the argument, of the type
 * of the conversion: the value, or the nearest limit of the type if it is out
 * of them; for @p{%%p} the pointer with that address.
 *
 * @params
 * @table
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{arg, const scan_arg_t *, [in] The argument, a pointer to the object.}
 * @row{number, const scan_number_t *, [in] The integer read.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_INTEGER_01}: If the type of @p spec is a signed
 *   integer type, @p store_integer() shall store in the object that @p arg
 *   points to the integer, or the limit of the type nearest to it if it is out
 *   of them.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_INTEGER_01}
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_INTEGER_02}: If the type of @p spec is an
 *   unsigned integer type, @p store_integer() shall store in the object the
 *   integer, negated modulo 2 to the power 64 if it is negative, or the
 *   greatest value of the type if it is greater.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_INTEGER_02}
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_INTEGER_03}: If @p spec is a conversion
 *   @p{%%p}, @p store_integer() shall store in the object the pointer whose
 *   address is the integer, as @p{uintptr_t}.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_031}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_INTEGER_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_STORE_INTEGER_01}: For the signed types that
 *   @p scan_type() gives for @p spec, @p store_integer() shall store the result
 *   of @p clamp_signed(), called once with @p number and the limits of the
 *   type, in: @p{SCAN_ARG_SCHAR}: @p{*arg->hh}, @p{signed char} between
 *   @p{SCHAR_MIN} and @p{SCHAR_MAX}; @p{SCAN_ARG_SHORT}: @p{*arg->h}, @p{short}
 *   between @p{SHRT_MIN} and @p{SHRT_MAX}; @p{SCAN_ARG_INT}: @p{*arg->i},
 *   @p{int} between @p{INT_MIN} and @p{INT_MAX}; @p{SCAN_ARG_LONG}:
 *   @p{*arg->l}, @p{long} between @p{LONG_MIN} and @p{LONG_MAX};
 *   @p{SCAN_ARG_LLONG}: @p{*arg->ll}, @p{long long} between @p{LLONG_MIN} and
 *   @p{LLONG_MAX}; @p{SCAN_ARG_INTMAX}: @p{*arg->j}, @p{intmax_t} between
 *   @p{INTMAX_MIN} and @p{INTMAX_MAX}; @p{SCAN_ARG_PTRDIFF}: @p{*arg->t},
 *   @p{ptrdiff_t} between @p{PTRDIFF_MIN} and @p{PTRDIFF_MAX}.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_INTEGER_01}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_INTEGER_02}: For the unsigned types,
 *   @p store_integer() shall store the result of @p clamp_unsigned(), called
 *   once with @p number and the greatest value of the type, in:
 *   @p{SCAN_ARG_UCHAR}: @p{*arg->uhh}, @p{unsigned char} up to @p{UCHAR_MAX};
 *   @p{SCAN_ARG_USHORT}: @p{*arg->uh}, @p{unsigned short} up to @p{USHRT_MAX};
 *   @p{SCAN_ARG_UINT}: @p{*arg->u}, @p{unsigned int} up to @p{UINT_MAX};
 *   @p{SCAN_ARG_ULONG}: @p{*arg->ul}, @p{unsigned long} up to @p{ULONG_MAX};
 *   @p{SCAN_ARG_ULLONG}: @p{*arg->ull}, @p{unsigned long long} up to
 *   @p{ULLONG_MAX}; @p{SCAN_ARG_UINTMAX}: @p{*arg->uj}, @p{uintmax_t} up to
 *   @p{UINTMAX_MAX}; @p{SCAN_ARG_SIZE}: @p{*arg->z}, @p{size_t} up to
 *   @p{SIZE_MAX}.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_INTEGER_03}: For any other type
 *   (@p{SCAN_ARG_POINTER}), @p store_integer() shall store in @p{*arg->p} the
 *   result of @p clamp_unsigned() with @p number and @p{UINTPTR_MAX}, converted
 *   to @p{void *}.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_INTEGER_03}
 *
 * @design
 * 1. Call @p scan_type() with the argument @p spec; depending on the result:
 *    @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_01},
 *    @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_02},
 *    @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_03}
 *    1. Case @p{SCAN_ARG_SCHAR}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_01}
 *       1. Call @p clamp_signed() with the arguments @p number, @p{SCHAR_MIN}
 *          and @p{SCHAR_MAX}, and store the result, as @p{signed char}, in
 *          @p{*arg->hh}.
 *       2. Leave the switch.
 *    2. Case @p{SCAN_ARG_SHORT}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_01}
 *       1. Call @p clamp_signed() with the arguments @p number, @p{SHRT_MIN}
 *          and @p{SHRT_MAX}, and store the result, as @p{short}, in
 *          @p{*arg->h}.
 *       2. Leave the switch.
 *    3. Case @p{SCAN_ARG_INT}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_01}
 *       1. Call @p clamp_signed() with the arguments @p number, @p{INT_MIN} and
 *          @p{INT_MAX}, and store the result, as @p{int}, in @p{*arg->i}.
 *       2. Leave the switch.
 *    4. Case @p{SCAN_ARG_LONG}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_01}
 *       1. Call @p clamp_signed() with the arguments @p number, @p{LONG_MIN}
 *          and @p{LONG_MAX}, and store the result, as @p{long}, in @p{*arg->l}.
 *       2. Leave the switch.
 *    5. Case @p{SCAN_ARG_LLONG}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_01}
 *       1. Call @p clamp_signed() with the arguments @p number, @p{LLONG_MIN}
 *          and @p{LLONG_MAX}, and store the result, as @p{long long}, in
 *          @p{*arg->ll}.
 *       2. Leave the switch.
 *    6. Case @p{SCAN_ARG_INTMAX}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_01}
 *       1. Call @p clamp_signed() with the arguments @p number, @p{INTMAX_MIN}
 *          and @p{INTMAX_MAX}, and store the result, as @p{intmax_t}, in
 *          @p{*arg->j}.
 *       2. Leave the switch.
 *    7. Case @p{SCAN_ARG_PTRDIFF}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_01}
 *       1. Call @p clamp_signed() with the arguments @p number, @p{PTRDIFF_MIN}
 *          and @p{PTRDIFF_MAX}, and store the result, as @p{ptrdiff_t}, in
 *          @p{*arg->t}.
 *       2. Leave the switch.
 *    8. Case @p{SCAN_ARG_UCHAR}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_02}
 *       1. Call @p clamp_unsigned() with the arguments @p number and
 *          @p{UCHAR_MAX}, and store the result, as @p{unsigned char}, in
 *          @p{*arg->uhh}.
 *       2. Leave the switch.
 *    9. Case @p{SCAN_ARG_USHORT}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_02}
 *       1. Call @p clamp_unsigned() with the arguments @p number and
 *          @p{USHRT_MAX}, and store the result, as @p{unsigned short}, in
 *          @p{*arg->uh}.
 *       2. Leave the switch.
 *    10. Case @p{SCAN_ARG_UINT}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_02}
 *        1. Call @p clamp_unsigned() with the arguments @p number and
 *           @p{UINT_MAX}, and store the result, as @p{unsigned int}, in
 *           @p{*arg->u}.
 *        2. Leave the switch.
 *    11. Case @p{SCAN_ARG_ULONG}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_02}
 *        1. Call @p clamp_unsigned() with the arguments @p number and
 *           @p{ULONG_MAX}, and store the result, as @p{unsigned long}, in
 *           @p{*arg->ul}.
 *        2. Leave the switch.
 *    12. Case @p{SCAN_ARG_ULLONG}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_02}
 *        1. Call @p clamp_unsigned() with the arguments @p number and
 *           @p{ULLONG_MAX}, and store the result, as @p{unsigned long long}, in
 *           @p{*arg->ull}.
 *        2. Leave the switch.
 *    13. Case @p{SCAN_ARG_UINTMAX}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_02}
 *        1. Call @p clamp_unsigned() with the arguments @p number and
 *           @p{UINTMAX_MAX}, and store the result, as @p{uintmax_t}, in
 *           @p{*arg->uj}.
 *        2. Leave the switch.
 *    14. Case @p{SCAN_ARG_SIZE}: @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_02}
 *        1. Call @p clamp_unsigned() with the arguments @p number and
 *           @p{SIZE_MAX}, and store the result, as @p{size_t}, in @p{*arg->z}.
 *        2. Leave the switch.
 *    15. Otherwise (default): @llrref{LLRQ_LIBC_SCAN_STORE_INTEGER_03}
 *        1. Call @p clamp_unsigned() with the arguments @p number and
 *           @p{UINTPTR_MAX}, and store the result, as @p{uintptr_t} converted
 *           to @p{void *}, in @p{*arg->p}.
 *        2. Leave the switch.
 *
 * @calls
 * - scan_type()
 * - clamp_signed()
 * - clamp_unsigned()
 */
/*
 * MISRA C:2025 Rule 11.6 deviation: %p gives the pointer whose address is
 * the integer read.
 */
static void store_integer(const scan_spec_t *spec, const scan_arg_t *arg,
                          const scan_number_t *number)
{
    switch (scan_type(spec)) {
        case SCAN_ARG_SCHAR:
            *arg->hh = (signed char) clamp_signed(number, SCHAR_MIN,
                                                  SCHAR_MAX);
            break;
        case SCAN_ARG_SHORT:
            *arg->h = (short) clamp_signed(number, SHRT_MIN, SHRT_MAX);
            break;
        case SCAN_ARG_INT:
            *arg->i = (int) clamp_signed(number, INT_MIN, INT_MAX);
            break;
        case SCAN_ARG_LONG:
            *arg->l = (long) clamp_signed(number, LONG_MIN, LONG_MAX);
            break;
        case SCAN_ARG_LLONG:
            *arg->ll = (long long) clamp_signed(number, LLONG_MIN,
                                                LLONG_MAX);
            break;
        case SCAN_ARG_INTMAX:
            *arg->j = clamp_signed(number, INTMAX_MIN, INTMAX_MAX);
            break;
        case SCAN_ARG_PTRDIFF:
            *arg->t = (ptrdiff_t) clamp_signed(number, PTRDIFF_MIN,
                                               PTRDIFF_MAX);
            break;
        case SCAN_ARG_UCHAR:
            *arg->uhh = (unsigned char) clamp_unsigned(number, UCHAR_MAX);
            break;
        case SCAN_ARG_USHORT:
            *arg->uh = (unsigned short) clamp_unsigned(number, USHRT_MAX);
            break;
        case SCAN_ARG_UINT:
            *arg->u = (unsigned int) clamp_unsigned(number, UINT_MAX);
            break;
        case SCAN_ARG_ULONG:
            *arg->ul = (unsigned long) clamp_unsigned(number, ULONG_MAX);
            break;
        case SCAN_ARG_ULLONG:
            *arg->ull = (unsigned long long) clamp_unsigned(number,
                                                            ULLONG_MAX);
            break;
        case SCAN_ARG_UINTMAX:
            *arg->uj = clamp_unsigned(number, UINTMAX_MAX);
            break;
        case SCAN_ARG_SIZE:
            *arg->z = (size_t) clamp_unsigned(number, SIZE_MAX);
            break;
        default:
            /* %p: the address that the integer gives. */
            *arg->p = (void *) (uintptr_t) clamp_unsigned(number, UINTPTR_MAX);
            break;
    }
}

/**
 * @funcname convert_integer
 *
 * @description
 * Does an integer conversion of sscanf() (@p{%%d}, @p{%%i}, @p{%%o}, @p{%%u},
 * @p{%%x}, @p{%%X}, @p{%%p}): reads the integer at the input position in its
 * base and stores it, unless the assignment is suppressed.
 *
 * @params
 * @table
 * @row{st, scan_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{base, uint32_t, [in] The base: 8, 10, 16, or 0 for @p{%%i}.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{number, scan_number_t, The integer read}
 * @row{arg, scan_arg_t, The argument}
 * @row{len, size_t, The length of the input item}
 * @row{valid, bool, Whether it is an integer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_INTEGER_01}: If the input item at the input
 *   position, the longest one that can begin an integer of @p base, at most
 *   @p{spec->width} bytes long, is an integer, @p convert_integer() shall move
 *   the input position past it and, unless @p{spec->suppress} is @p true, store
 *   it as @p store_integer() does and count it as assigned.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_INTEGER_01,
 *     LLRQ_LIBC_SCAN_CONVERT_INTEGER_03, LLRQ_LIBC_SCAN_CONVERT_INTEGER_04}
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_INTEGER_02}: If that item is not an integer,
 *   @p convert_integer() shall end the conversion with a matching failure.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_INTEGER_01,
 *     LLRQ_LIBC_SCAN_CONVERT_INTEGER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_INTEGER_01}: @p convert_integer() shall call
 *   @p{__libc_scan_integer()} once with the input at @p{st->pos},
 *   @p{spec->width}, @p base, the address of @p number and the address of
 *   @p valid.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_INTEGER_01,
 *     HLRQ_LIBC_SCAN_CONVERT_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_INTEGER_02}: If @p valid is then @p false,
 *   @p convert_integer() shall call @p fail() once with @p st and @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_INTEGER_02}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_INTEGER_03}: If @p valid is @p true,
 *   @p convert_integer() shall add the length of the item to @p{st->pos} and
 *   set @p{st->converted} to @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_INTEGER_01}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_INTEGER_04}: If @p valid is @p true and
 *   @p{spec->suppress} is @p false, @p convert_integer() shall call
 *   @p get_pointer() once and @p store_integer() once with @p spec, the
 *   argument and the address of @p number, and increment @p{st->assigned}.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_INTEGER_01}
 *
 * @design
 * 1. Call @p{__libc_scan_integer()} with the arguments @p{&st->input[st->pos]},
 *    @p{spec->width}, @p base, @p{&number} and @p{&valid}, and store the result
 *    in @p len. @llrref{LLRQ_LIBC_SCAN_CONVERT_INTEGER_01}
 * 2. If @p valid is @p false: @llrref{LLRQ_LIBC_SCAN_CONVERT_INTEGER_02}
 *    1. Call @p fail() with the arguments @p st and @p true.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SCAN_CONVERT_INTEGER_03},
 *    @llrref{LLRQ_LIBC_SCAN_CONVERT_INTEGER_04}
 *    1. Add @p len to @p{st->pos}. @llrref{LLRQ_LIBC_SCAN_CONVERT_INTEGER_03}
 *    2. Set @p{st->converted} to @p true.
 *       @llrref{LLRQ_LIBC_SCAN_CONVERT_INTEGER_03}
 *    3. If @p{spec->suppress} is @p false:
 *       @llrref{LLRQ_LIBC_SCAN_CONVERT_INTEGER_04}
 *       1. Call @p get_pointer() with the arguments @p st, @p spec and
 *          @p{&arg}.
 *       2. Call @p store_integer() with the arguments @p spec, @p{&arg} and
 *          @p{&number}.
 *       3. Increment @p{st->assigned}.
 *
 * @calls
 * - `__libc_scan_integer()`
 * - fail()
 * - get_pointer()
 * - store_integer()
 */
static void convert_integer(scan_state_t *st, const scan_spec_t *spec,
                            uint32_t base)
{
    scan_number_t number;
    scan_arg_t arg;
    size_t len;
    bool valid;

    len = __libc_scan_integer(&st->input[st->pos], spec->width, base,
                              &number, &valid);
    if (!valid) {
        fail(st, true);
    } else {
        st->pos += len;
        st->converted = true;
        if (!spec->suppress) {
            get_pointer(st, spec, &arg);
            store_integer(spec, &arg, &number);
            st->assigned++;
        }
    }
}

/**
 * @funcname convert_float
 *
 * @description
 * Does a floating conversion of sscanf(): reads the number at the input
 * position and stores it, unless the assignment is suppressed.
 *
 * @params
 * @table
 * @row{st, scan_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arg, scan_arg_t, The argument}
 * @row{len, size_t, The length of the input item}
 * @row{valid, bool, Whether it is a number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_FLOAT_01}: If the input item at the input
 *   position, the longest one that can begin a floating number, at most
 *   @p{spec->width} bytes long, is one and @p{spec->suppress} is @p true,
 *   @p convert_float() shall move the input position past it.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_FLOAT_01,
 *     LLRQ_LIBC_SCAN_CONVERT_FLOAT_03}
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_FLOAT_02}: If that item is a number and
 *   @p{spec->suppress} is @p false, @p convert_float() shall store its value as
 *   @p{__libc_scan_float_value()} does, move the input position past it and
 *   count it as assigned.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_FLOAT_01,
 *     LLRQ_LIBC_SCAN_CONVERT_FLOAT_04}
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_FLOAT_03}: If that item is not a number,
 *   @p convert_float() shall end the conversion with a matching failure.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_FLOAT_01,
 *     LLRQ_LIBC_SCAN_CONVERT_FLOAT_02}
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_FLOAT_04}: If @p{__libc_scan_float_value()}
 *   fails (no memory), @p convert_float() shall end the conversion with an
 *   input failure and keep @p errno as the error.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_FLOAT_01,
 *     LLRQ_LIBC_SCAN_CONVERT_FLOAT_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_FLOAT_01}: @p convert_float() shall call
 *   @p{__libc_scan_float()} once with the input at @p{st->pos}, @p{spec->width}
 *   and the address of @p valid.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_FLOAT_01,
 *     HLRQ_LIBC_SCAN_CONVERT_FLOAT_02, HLRQ_LIBC_SCAN_CONVERT_FLOAT_03,
 *     HLRQ_LIBC_SCAN_CONVERT_FLOAT_04}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_FLOAT_02}: If @p valid is then @p false,
 *   @p convert_float() shall call @p fail() once with @p st and @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_FLOAT_03}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_FLOAT_03}: If @p valid is @p true and
 *   @p{spec->suppress} is @p true, @p convert_float() shall add the length of
 *   the item to @p{st->pos} and set @p{st->converted} to @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_FLOAT_01}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_FLOAT_04}: If @p valid is @p true and
 *   @p{spec->suppress} is @p false, @p convert_float() shall call
 *   @p get_pointer() once and @p{__libc_scan_float_value()} once with the input
 *   at @p{st->pos}, the length, @p{spec->width}, @p spec and the argument, and,
 *   if it returns @p true, add the length to @p{st->pos}, set @p{st->converted}
 *   to @p true and increment @p{st->assigned}.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_FLOAT_02}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_FLOAT_05}: If @p{__libc_scan_float_value()}
 *   returns @p false, @p convert_float() shall set @p{st->error} to @p errno
 *   and call @p fail() once with @p st and @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_FLOAT_04}
 *
 * @design
 * 1. Call @p{__libc_scan_float()} with the arguments @p{&st->input[st->pos]},
 *    @p{spec->width} and @p{&valid}, and store the result in @p len.
 *    @llrref{LLRQ_LIBC_SCAN_CONVERT_FLOAT_01}
 * 2. If @p valid is @p false: @llrref{LLRQ_LIBC_SCAN_CONVERT_FLOAT_02}
 *    1. Call @p fail() with the arguments @p st and @p true.
 * 3. Otherwise, if @p{spec->suppress} is @p true:
 *    @llrref{LLRQ_LIBC_SCAN_CONVERT_FLOAT_03}
 *    1. Add @p len to @p{st->pos}.
 *    2. Set @p{st->converted} to @p true.
 * 4. Otherwise: @llrref{LLRQ_LIBC_SCAN_CONVERT_FLOAT_04},
 *    @llrref{LLRQ_LIBC_SCAN_CONVERT_FLOAT_05}
 *    1. Call @p get_pointer() with the arguments @p st, @p spec and @p{&arg}.
 *       @llrref{LLRQ_LIBC_SCAN_CONVERT_FLOAT_04}
 *    2. Call @p{__libc_scan_float_value()} with the arguments
 *       @p{&st->input[st->pos]}, @p len, @p{spec->width}, @p spec and @p{&arg};
 *       if the result is @p true: @llrref{LLRQ_LIBC_SCAN_CONVERT_FLOAT_04}
 *       1. Add @p len to @p{st->pos}.
 *       2. Set @p{st->converted} to @p true.
 *       3. Increment @p{st->assigned}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SCAN_CONVERT_FLOAT_05}
 *       1. Set @p{st->error} to @p errno.
 *       2. Call @p fail() with the arguments @p st and @p false.
 *
 * @calls
 * - `__libc_scan_float()`
 * - fail()
 * - get_pointer()
 * - `__libc_scan_float_value()`
 * - `__errno_location()`
 */
static void convert_float(scan_state_t *st, const scan_spec_t *spec)
{
    scan_arg_t arg;
    size_t len;
    bool valid;

    len = __libc_scan_float(&st->input[st->pos], spec->width, &valid);
    if (!valid) {
        fail(st, true);
    } else if (spec->suppress) {
        st->pos += len;
        st->converted = true;
    } else {
        get_pointer(st, spec, &arg);
        if (__libc_scan_float_value(&st->input[st->pos], len, spec->width,
                                    spec, &arg)) {
            st->pos += len;
            st->converted = true;
            st->assigned++;
        } else {
            st->error = errno;
            fail(st, false);
        }
    }
}

/**
 * @funcname make_set
 *
 * @description
 * Makes the bitmap of the scanset of a conversion @p{%[}: the bytes of its
 * scanlist, a @p{-} between two bytes standing for the bytes from the first to
 * the second, or every other byte after a @p{^}.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{set, uint8_t *, [out] The bitmap, @p{SCAN_SET_BYTES} bytes: bit c modulo
 *   8 of byte c divided by 8 is set for each byte c of the set.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of a byte of the scanlist}
 * @row{k, uint32_t, The index of a byte of the bitmap}
 * @row{c, uint32_t, A byte of the scanlist}
 * @row{last, uint32_t, The byte after a @p{-}}
 * @row{negate, bool, Whether the scanlist starts with @p{^}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_MAKE_SET_01}: If the scanlist of @p spec doesn't
 *   start with @p{^}, @p make_set() shall set in @p set the bits of its bytes,
 *   a @p{-} that is neither the first nor the last byte of the list standing
 *   for the bytes from the one before it to the one after it (only those two if
 *   the first is greater), and clear the others.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_030}
 *   @traces_to{LLRQ_LIBC_SCAN_MAKE_SET_01, LLRQ_LIBC_SCAN_MAKE_SET_02,
 *     LLRQ_LIBC_SCAN_MAKE_SET_03, LLRQ_LIBC_SCAN_MAKE_SET_04}
 * - @hlrid{HLRQ_LIBC_SCAN_MAKE_SET_02}: If the scanlist starts with @p{^},
 *   @p make_set() shall set the bits of the bytes that the rest of the list
 *   doesn't give, and clear the others.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_030}
 *   @traces_to{LLRQ_LIBC_SCAN_MAKE_SET_01, LLRQ_LIBC_SCAN_MAKE_SET_02,
 *     LLRQ_LIBC_SCAN_MAKE_SET_03, LLRQ_LIBC_SCAN_MAKE_SET_04,
 *     LLRQ_LIBC_SCAN_MAKE_SET_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_MAKE_SET_01}: @p make_set() shall clear the
 *   @p{SCAN_SET_BYTES} bytes of @p set, and start at @p{spec->set_start}, after
 *   a @p{'^'} there if any, which makes the set negated.
 *   @traced_from{HLRQ_LIBC_SCAN_MAKE_SET_01, HLRQ_LIBC_SCAN_MAKE_SET_02}
 * - @llrid{LLRQ_LIBC_SCAN_MAKE_SET_02}: @p make_set() shall set the bit of each
 *   byte of the scanlist up to @p{spec->set_end}.
 *   @traced_from{HLRQ_LIBC_SCAN_MAKE_SET_01, HLRQ_LIBC_SCAN_MAKE_SET_02}
 * - @llrid{LLRQ_LIBC_SCAN_MAKE_SET_03}: If a byte of the list is followed by
 *   @p{'-'} and that @p{'-'} is not the last byte of the list, @p make_set()
 *   shall set the bits of the bytes from it to the byte after the @p{'-'}, and
 *   of that byte, and go on after it.
 *   @traced_from{HLRQ_LIBC_SCAN_MAKE_SET_01, HLRQ_LIBC_SCAN_MAKE_SET_02}
 * - @llrid{LLRQ_LIBC_SCAN_MAKE_SET_04}: If a byte of the list is not followed
 *   by @p{'-'}, or the @p{'-'} is the last byte, @p make_set() shall go on with
 *   the next byte.
 *   @traced_from{HLRQ_LIBC_SCAN_MAKE_SET_01, HLRQ_LIBC_SCAN_MAKE_SET_02}
 * - @llrid{LLRQ_LIBC_SCAN_MAKE_SET_05}: If and only if the set is negated,
 *   @p make_set() shall then invert each byte of @p set.
 *   @traced_from{HLRQ_LIBC_SCAN_MAKE_SET_02}
 *
 * @design
 * 1. Set @p i to @p{spec->set_start}. @llrref{LLRQ_LIBC_SCAN_MAKE_SET_01}
 * 2. Set @p negate to @p{format[i] == '^'}. @llrref{LLRQ_LIBC_SCAN_MAKE_SET_01}
 * 3. Set @p k to @p{0U}; then while @p k is less than @p{SCAN_SET_BYTES},
 *    repeat (after each pass: increment @p k):
 *    @llrref{LLRQ_LIBC_SCAN_MAKE_SET_01}
 *    1. Set @p{set[k]} to @p{0U}.
 * 4. If @p negate is @p true: @llrref{LLRQ_LIBC_SCAN_MAKE_SET_01}
 *    1. Increment @p i.
 * 5. While @p i is less than @p{spec->set_end}:
 *    @llrref{LLRQ_LIBC_SCAN_MAKE_SET_02}
 *    1. Set @p c to @p{(uint32_t)(uint8_t)format[i]}.
 *    2. Set the bits @p{(uint8_t)(1U << (c % 8U))} in @p{set[c / 8U]}.
 *    3. If @p{format[i + 1U]} is equal to @p{'-'} and @p{i + 2U} is less than
 *       @p{spec->set_end}: @llrref{LLRQ_LIBC_SCAN_MAKE_SET_03}
 *       1. Set @p last to @p{(uint32_t)(uint8_t)format[i + 2U]}.
 *       2. While @p c is less than @p last:
 *          1. Increment @p c.
 *          2. Set the bits @p{(uint8_t)(1U << (c % 8U))} in @p{set[c / 8U]}.
 *       3. Set the bits @p{(uint8_t)(1U << (last % 8U))} in @p{set[last / 8U]}.
 *       4. Add @p{2U} to @p i.
 *    4. Increment @p i. @llrref{LLRQ_LIBC_SCAN_MAKE_SET_04}
 * 6. If @p negate is @p true: @llrref{LLRQ_LIBC_SCAN_MAKE_SET_05}
 *    1. Set @p k to @p{0U}; then while @p k is less than @p{SCAN_SET_BYTES},
 *       repeat (after each pass: increment @p k):
 *       1. Set @p{set[k]} to @p{(uint8_t)~set[k]}.
 *
 * @calls
 * None.
 */
static void make_set(const char *format, const scan_spec_t *spec,
                     uint8_t *set)
{
    size_t i = spec->set_start;
    uint32_t k;
    uint32_t c;
    uint32_t last;
    bool negate = format[i] == '^';

    for (k = 0U; k < SCAN_SET_BYTES; k++) {
        set[k] = 0U;
    }
    if (negate) {
        i++;
    }
    while (i < spec->set_end) {
        c = (uint32_t) (uint8_t) format[i];
        set[c / 8U] |= (uint8_t) (1U << (c % 8U));
        if ((format[i + 1U] == '-') && ((i + 2U) < spec->set_end)) {
            last = (uint32_t) (uint8_t) format[i + 2U];
            while (c < last) {
                c++;
                set[c / 8U] |= (uint8_t) (1U << (c % 8U));
            }
            set[last / 8U] |= (uint8_t) (1U << (last % 8U));
            i += 2U;
        }
        i++;
    }
    if (negate) {
        for (k = 0U; k < SCAN_SET_BYTES; k++) {
            set[k] = (uint8_t) ~set[k];
        }
    }
}

/**
 * @funcname chars_length
 *
 * @description
 * Gives the length of the input item of a conversion @p{%%c}, @p{%%s} or
 * @p{%[}: the bytes up to the field width (1 for @p{%%c} without one), up to a
 * white-space byte for @p{%%s}, and those of the scanset for @p{%[}.
 *
 * @params
 * @table
 * @row{st, const scan_state_t *, [in] The state of the conversion.}
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{format, const char *, [in] The format.}
 * @endtable
 *
 * @return The number of bytes of the item, maybe 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{set, uint8_t[SCAN_SET_BYTES], The scanset of @p{%[}}
 * @row{s, const char *, The input at its position}
 * @row{limit, size_t, The greatest length}
 * @row{len, size_t, The length}
 * @row{c, uint32_t, A byte of the input}
 * @row{more, bool, Whether the item goes on}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_CHARS_LENGTH_01}: For @p{%%c}, @p chars_length()
 *   shall return the number of bytes of the input from its position up to its
 *   end or up to @p{spec->width}, 1 without a field width.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CHARS_LENGTH_01, LLRQ_LIBC_SCAN_CHARS_LENGTH_02}
 * - @hlrid{HLRQ_LIBC_SCAN_CHARS_LENGTH_02}: For @p{%%s}, @p chars_length()
 *   shall return the number of bytes from the input position that are not
 *   white-space bytes, up to the end of the input or up to @p{spec->width}.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CHARS_LENGTH_03}
 * - @hlrid{HLRQ_LIBC_SCAN_CHARS_LENGTH_03}: For @p{%[}, @p chars_length() shall
 *   return the number of bytes from the input position that are in the scanset
 *   of @p spec, up to the end of the input or up to @p{spec->width}.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_030}
 *   @traces_to{LLRQ_LIBC_SCAN_CHARS_LENGTH_04, LLRQ_LIBC_SCAN_CHARS_LENGTH_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_CHARS_LENGTH_01}: If @p{spec->conversion} is @p{'c'},
 *   @p chars_length() shall take as the limit @p{spec->width}, or 1 if it is
 *   @p{SCAN_NO_WIDTH}.
 *   @traced_from{HLRQ_LIBC_SCAN_CHARS_LENGTH_01}
 * - @llrid{LLRQ_LIBC_SCAN_CHARS_LENGTH_02}: If @p{spec->conversion} is @p{'c'},
 *   @p chars_length() shall count the bytes from the input position while the
 *   count is less than the limit and the byte is not @p{'\0'}.
 *   @traced_from{HLRQ_LIBC_SCAN_CHARS_LENGTH_01}
 * - @llrid{LLRQ_LIBC_SCAN_CHARS_LENGTH_03}: If @p{spec->conversion} is @p{'s'},
 *   @p chars_length() shall count the bytes while the count is less than
 *   @p{spec->width}, the byte is not @p{'\0'} and @p isspace() returns 0 for
 *   it.
 *   @traced_from{HLRQ_LIBC_SCAN_CHARS_LENGTH_02}
 * - @llrid{LLRQ_LIBC_SCAN_CHARS_LENGTH_04}: If @p{spec->conversion} is neither
 *   @p{'c'} nor @p{'s'}, @p chars_length() shall call @p make_set() once with
 *   @p format, @p spec and @p set, and count the bytes while the count is less
 *   than @p{spec->width}, the byte is not @p{'\0'} and its bit in @p set is
 *   set.
 *   @traced_from{HLRQ_LIBC_SCAN_CHARS_LENGTH_03}
 * - @llrid{LLRQ_LIBC_SCAN_CHARS_LENGTH_05}: @p chars_length() shall return the
 *   count.
 *   @traced_from{HLRQ_LIBC_SCAN_CHARS_LENGTH_03}
 *
 * @design
 * 1. Set @p s to @p{&st->input[st->pos]}.
 *    @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_02},
 *    @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_03},
 *    @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_04}
 * 2. Set @p limit to @p{spec->width}. @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_01}
 * 3. Set @p len to @p{0U}. @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_05}
 * 4. Set @p more to @p true. @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_04}
 * 5. If @p{spec->conversion} is equal to @p{'c'}:
 *    @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_01},
 *    @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_02}
 *    1. If @p limit is equal to @p{SCAN_NO_WIDTH}:
 *       @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_01}
 *       1. Set @p limit to @p{1U}.
 *    2. While @p len is less than @p limit and @p{s[len]} is not equal to
 *       @p{'\0'}: @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_02}
 *       1. Increment @p len.
 * 6. Otherwise, if @p{spec->conversion} is equal to @p{'s'}:
 *    @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_03}
 *    1. While @p len is less than @p limit and @p{s[len]} is not equal to
 *       @p{'\0'} and the result of @p isspace() for @p{(int)(uint8_t)s[len]} is
 *       equal to @p 0:
 *       1. Increment @p len.
 * 7. Otherwise: @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_04}
 *    1. Call @p make_set() with the arguments @p format, @p spec and @p set.
 *    2. While @p more is @p true and @p len is less than @p limit and
 *       @p{s[len]} is not equal to @p{'\0'}:
 *       1. Set @p c to @p{(uint32_t)(uint8_t)s[len]}.
 *       2. If @p{(set[c / 8U] & (uint8_t)(1U << (c % 8U)))} is not equal to
 *          @p{0U}:
 *          1. Increment @p len.
 *       3. Otherwise:
 *          1. Set @p more to @p false.
 * 8. Return @p len. @llrref{LLRQ_LIBC_SCAN_CHARS_LENGTH_05}
 *
 * @calls
 * - isspace()
 * - make_set()
 */
static size_t chars_length(const scan_state_t *st, const scan_spec_t *spec,
                           const char *format)
{
    uint8_t set[SCAN_SET_BYTES];
    const char *s = &st->input[st->pos];
    size_t limit = spec->width;
    size_t len = 0U;
    uint32_t c;
    bool more = true;

    if (spec->conversion == 'c') {
        if (limit == SCAN_NO_WIDTH) {
            limit = 1U;
        }
        while ((len < limit) && (s[len] != '\0')) {
            len++;
        }
    } else if (spec->conversion == 's') {
        while ((len < limit) && (s[len] != '\0') &&
               (isspace((int) (uint8_t) s[len]) == 0)) {
            len++;
        }
    } else {
        make_set(format, spec, set);
        while (more && (len < limit) && (s[len] != '\0')) {
            c = (uint32_t) (uint8_t) s[len];
            if ((set[c / 8U] & (uint8_t) (1U << (c % 8U))) != 0U) {
                len++;
            } else {
                more = false;
            }
        }
    }
    return len;
}

/**
 * @funcname store_bytes
 *
 * @description
 * Stores the bytes of the input item of a conversion @p{%%c}, @p{%%s} or @p{%[}
 * as they are, followed by a null byte for @p{%%s} and @p{%[}: in the array of
 * the argument, or in one from malloc() with @p m.
 *
 * @params
 * @table
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{arg, const scan_arg_t *, [in] The argument: the array, or with @p m the
 *   object that receives its address.}
 * @row{s, const char *, [in] The bytes of the item.}
 * @row{len, size_t, [in] Their number.}
 * @endtable
 *
 * @return @p true if they are stored, @p false if @p malloc() returned @p NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bytes, char *, The array}
 * @row{end, size_t, The number of elements stored}
 * @row{i, size_t, The index of a byte}
 * @row{stored, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_BYTES_01}: If @p{spec->alloc} is @p false,
 *   @p store_bytes() shall store the @p len bytes at @p s as they are in the
 *   array @p{arg->s}, followed by a null byte unless @p{spec->conversion} is
 *   @p{'c'}, and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_BYTES_01, LLRQ_LIBC_SCAN_STORE_BYTES_03,
 *     LLRQ_LIBC_SCAN_STORE_BYTES_04}
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_BYTES_02}: If @p{spec->alloc} is @p true and
 *   @p malloc() gives the array, @p store_bytes() shall store them in it in the
 *   same way, store its address in @p{*arg->ps} and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_BYTES_01, LLRQ_LIBC_SCAN_STORE_BYTES_02,
 *     LLRQ_LIBC_SCAN_STORE_BYTES_04}
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_BYTES_03}: If @p{spec->alloc} is @p true and
 *   @p malloc() returns @p NULL, @p store_bytes() shall store @p NULL in
 *   @p{*arg->ps} and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_BYTES_01, LLRQ_LIBC_SCAN_STORE_BYTES_02,
 *     LLRQ_LIBC_SCAN_STORE_BYTES_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_STORE_BYTES_01}: @p store_bytes() shall take as the
 *   number of elements @p len, plus 1 unless @p{spec->conversion} is @p{'c'}.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_BYTES_01, HLRQ_LIBC_SCAN_STORE_BYTES_02,
 *     HLRQ_LIBC_SCAN_STORE_BYTES_03}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_BYTES_02}: If @p{spec->alloc} is @p true,
 *   @p store_bytes() shall call @p malloc() once for that number of elements
 *   and store its result in @p{*arg->ps}.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_BYTES_02, HLRQ_LIBC_SCAN_STORE_BYTES_03}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_BYTES_03}: If @p{spec->alloc} is @p false,
 *   @p store_bytes() shall take the array @p{arg->s}.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_BYTES_01}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_BYTES_04}: If @p{spec->alloc} is @p false or
 *   @p malloc() didn't return @p NULL, @p store_bytes() shall copy the @p len
 *   bytes as they are to the array, store a null byte after them if the number
 *   of elements is greater than @p len, and return @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_BYTES_01, HLRQ_LIBC_SCAN_STORE_BYTES_02}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_BYTES_05}: If @p malloc() returned @p NULL,
 *   @p store_bytes() shall return @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_BYTES_03}
 *
 * @design
 * 1. Set @p end to @p len. @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_01}
 * 2. Set @p stored to @p true. @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_04},
 *    @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_05}
 * 3. If @p{spec->conversion} is not equal to @p{'c'}:
 *    @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_01}
 *    1. Set @p end to @p{len + 1U}.
 * 4. If @p{spec->alloc} is @p true: @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_02}
 *    1. Call @p malloc() with the argument @p end, and store the result in
 *       @p bytes.
 *    2. Set @p{*arg->ps} to @p bytes.
 *    3. Set @p stored to @p{bytes != NULL}.
 *       @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_05}
 * 5. Otherwise: @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_03}
 *    1. Set @p bytes to @p{arg->s}.
 * 6. If @p stored is @p true: @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_04}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p len, repeat (after
 *       each pass: increment @p i):
 *       1. Set @p{bytes[i]} to @p{s[i]}.
 *    2. If @p end is greater than @p len:
 *       1. Set @p{bytes[len]} to @p{'\0'}.
 * 7. Return @p stored. @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_04},
 *    @llrref{LLRQ_LIBC_SCAN_STORE_BYTES_05}
 *
 * @calls
 * - malloc()
 */
static bool store_bytes(const scan_spec_t *spec, const scan_arg_t *arg,
                        const char *s, size_t len)
{
    char *bytes;
    size_t end = len;
    size_t i;
    bool stored = true;

    if (spec->conversion != 'c') {
        end = len + 1U;
    }
    if (spec->alloc) {
        bytes = malloc(end);
        *arg->ps = bytes;
        stored = bytes != NULL;
    } else {
        bytes = arg->s;
    }
    if (stored) {
        for (i = 0U; i < len; i++) {
            bytes[i] = s[i];
        }
        if (end > len) {
            bytes[len] = '\0';
        }
    }
    return stored;
}

/**
 * @funcname store_wide
 *
 * @description
 * Stores the bytes of the input item of a conversion @p{%%c}, @p{%%s} or @p{%[}
 * as wide characters of the same codes, followed by a null wide character for
 * @p{%%s} and @p{%[}: in the array of the argument, or in one from malloc()
 * with @p m.
 *
 * @params
 * @table
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{arg, const scan_arg_t *, [in] The argument: the array, or with @p m the
 *   object that receives its address.}
 * @row{s, const char *, [in] The bytes of the item.}
 * @row{len, size_t, [in] Their number.}
 * @endtable
 *
 * @return @p true if they are stored, @p false if @p malloc() returned @p NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{wide, wchar_t *, The array}
 * @row{end, size_t, The number of elements stored}
 * @row{i, size_t, The index of a byte}
 * @row{stored, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_WIDE_01}: If @p{spec->alloc} is @p false,
 *   @p store_wide() shall store the @p len bytes at @p s as wide characters of
 *   the same codes in the array @p{arg->ws}, followed by a null wide character
 *   unless @p{spec->conversion} is @p{'c'}, and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_LOCALE_005}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_WIDE_01, LLRQ_LIBC_SCAN_STORE_WIDE_03,
 *     LLRQ_LIBC_SCAN_STORE_WIDE_04}
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_WIDE_02}: If @p{spec->alloc} is @p true and
 *   @p malloc() gives the array, @p store_wide() shall store them in it in the
 *   same way, store its address in @p{*arg->pws} and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_LOCALE_005}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_WIDE_01, LLRQ_LIBC_SCAN_STORE_WIDE_02,
 *     LLRQ_LIBC_SCAN_STORE_WIDE_04}
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_WIDE_03}: If @p{spec->alloc} is @p true and
 *   @p malloc() returns @p NULL, @p store_wide() shall store @p NULL in
 *   @p{*arg->pws} and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_LOCALE_005}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_WIDE_01, LLRQ_LIBC_SCAN_STORE_WIDE_02,
 *     LLRQ_LIBC_SCAN_STORE_WIDE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_STORE_WIDE_01}: @p store_wide() shall take as the
 *   number of elements @p len, plus 1 unless @p{spec->conversion} is @p{'c'}.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_WIDE_01, HLRQ_LIBC_SCAN_STORE_WIDE_02,
 *     HLRQ_LIBC_SCAN_STORE_WIDE_03}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_WIDE_02}: If @p{spec->alloc} is @p true,
 *   @p store_wide() shall call @p malloc() once for that number of elements and
 *   store its result in @p{*arg->pws}.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_WIDE_02, HLRQ_LIBC_SCAN_STORE_WIDE_03}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_WIDE_03}: If @p{spec->alloc} is @p false,
 *   @p store_wide() shall take the array @p{arg->ws}.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_WIDE_01}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_WIDE_04}: If @p{spec->alloc} is @p false or
 *   @p malloc() didn't return @p NULL, @p store_wide() shall copy the @p len
 *   bytes as wide characters of the same codes to the array, store a null wide
 *   character after them if the number of elements is greater than @p len, and
 *   return @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_WIDE_01, HLRQ_LIBC_SCAN_STORE_WIDE_02}
 * - @llrid{LLRQ_LIBC_SCAN_STORE_WIDE_05}: If @p malloc() returned @p NULL,
 *   @p store_wide() shall return @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_WIDE_03}
 *
 * @design
 * 1. Set @p end to @p len. @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_01}
 * 2. Set @p stored to @p true. @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_04},
 *    @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_05}
 * 3. If @p{spec->conversion} is not equal to @p{'c'}:
 *    @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_01}
 *    1. Set @p end to @p{len + 1U}.
 * 4. If @p{spec->alloc} is @p true: @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_02}
 *    1. Call @p malloc() with the argument @p{end * sizeof(wchar_t)}, and store
 *       the result in @p wide.
 *    2. Set @p{*arg->pws} to @p wide.
 *    3. Set @p stored to @p{wide != NULL}.
 *       @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_05}
 * 5. Otherwise: @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_03}
 *    1. Set @p wide to @p{arg->ws}.
 * 6. If @p stored is @p true: @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_04}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p len, repeat (after
 *       each pass: increment @p i):
 *       1. Set @p{wide[i]} to @p{(wchar_t)(uint8_t)s[i]}.
 *    2. If @p end is greater than @p len:
 *       1. Set @p{wide[len]} to @p{L'\0'}.
 * 7. Return @p stored. @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_04},
 *    @llrref{LLRQ_LIBC_SCAN_STORE_WIDE_05}
 *
 * @calls
 * - malloc()
 */
static bool store_wide(const scan_spec_t *spec, const scan_arg_t *arg,
                       const char *s, size_t len)
{
    wchar_t *wide;
    size_t end = len;
    size_t i;
    bool stored = true;

    if (spec->conversion != 'c') {
        end = len + 1U;
    }
    if (spec->alloc) {
        wide = malloc(end * sizeof(wchar_t));
        *arg->pws = wide;
        stored = wide != NULL;
    } else {
        wide = arg->ws;
    }
    if (stored) {
        for (i = 0U; i < len; i++) {
            wide[i] = (wchar_t) (uint8_t) s[i];
        }
        if (end > len) {
            wide[len] = L'\0';
        }
    }
    return stored;
}

/**
 * @funcname convert_chars
 *
 * @description
 * Does a conversion @p{%%c}, @p{%%s} or @p{%[} of sscanf(): reads its input
 * item and stores its bytes, or wide characters with @p l, unless the
 * assignment is suppressed.
 *
 * @params
 * @table
 * @row{st, scan_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{format, const char *, [in] The format.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arg, scan_arg_t, The argument}
 * @row{len, size_t, The length of the input item}
 * @row{short_c, bool, Whether @p{%%c} has fewer bytes than its field width}
 * @row{stored, bool, Whether the item is stored}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_CHARS_01}: If the input item that
 *   @p chars_length() gives is empty, or shorter than the field width of a
 *   @p{%%c}, @p convert_chars() shall end the conversion with a matching
 *   failure.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_CHARS_01,
 *     LLRQ_LIBC_SCAN_CONVERT_CHARS_02}
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_CHARS_02}: If the item is not empty nor short
 *   and @p{spec->suppress} is @p true, @p convert_chars() shall move the input
 *   position past it.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_CHARS_01,
 *     LLRQ_LIBC_SCAN_CONVERT_CHARS_03}
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_CHARS_03}: If the item is not empty nor short
 *   and @p{spec->suppress} is @p false, @p convert_chars() shall store it as
 *   @p store_wide() does with the length modifier @p l, and as @p store_bytes()
 *   does without, move the input position past it and count it as assigned.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_LOCALE_005}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_CHARS_01,
 *     LLRQ_LIBC_SCAN_CONVERT_CHARS_04, LLRQ_LIBC_SCAN_CONVERT_CHARS_05}
 * - @hlrid{HLRQ_LIBC_SCAN_CONVERT_CHARS_04}: If the item can't be stored (no
 *   memory for @p m), @p convert_chars() shall set @p{st->error} to @p{ENOMEM}
 *   and end the conversion with an input failure.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_CONVERT_CHARS_01,
 *     LLRQ_LIBC_SCAN_CONVERT_CHARS_04, LLRQ_LIBC_SCAN_CONVERT_CHARS_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_CHARS_01}: @p convert_chars() shall call
 *   @p chars_length() once with @p st, @p spec and @p format.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_CHARS_01,
 *     HLRQ_LIBC_SCAN_CONVERT_CHARS_02, HLRQ_LIBC_SCAN_CONVERT_CHARS_03,
 *     HLRQ_LIBC_SCAN_CONVERT_CHARS_04}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_CHARS_02}: If the length is 0, or
 *   @p{spec->conversion} is @p{'c'}, @p{spec->width} is not @p{SCAN_NO_WIDTH}
 *   and the length is less than it, @p convert_chars() shall call @p fail()
 *   once with @p st and @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_CHARS_01}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_CHARS_03}: If the length is not 0 nor short
 *   and @p{spec->suppress} is @p true, @p convert_chars() shall add it to
 *   @p{st->pos} and set @p{st->converted} to @p true.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_CHARS_02}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_CHARS_04}: If the length is not 0 nor short
 *   and @p{spec->suppress} is @p false, @p convert_chars() shall call
 *   @p get_pointer() once, then @p store_wide() once if @p{spec->length} is
 *   @p{FORMAT_LENGTH_L} and @p store_bytes() once if not, with @p spec, the
 *   argument, the input at @p{st->pos} and the length.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_CHARS_03,
 *     HLRQ_LIBC_SCAN_CONVERT_CHARS_04}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_CHARS_05}: If the item is stored,
 *   @p convert_chars() shall add its length to @p{st->pos}, set
 *   @p{st->converted} to @p true and increment @p{st->assigned}.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_CHARS_03}
 * - @llrid{LLRQ_LIBC_SCAN_CONVERT_CHARS_06}: If the item is not stored,
 *   @p convert_chars() shall set @p{st->error} to @p{ENOMEM} and call @p fail()
 *   once with @p st and @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_CONVERT_CHARS_04}
 *
 * @design
 * 1. Call @p chars_length() with the arguments @p st, @p spec and @p format,
 *    and store the result in @p len. @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_01}
 * 2. Set @p short_c to @p{(spec->conversion == 'c') && (spec->width !=
 *    SCAN_NO_WIDTH) && (len < spec->width)}.
 *    @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_02}
 * 3. If @p len is equal to @p{0U} or @p short_c is @p true:
 *    @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_02}
 *    1. Call @p fail() with the arguments @p st and @p true.
 * 4. Otherwise, if @p{spec->suppress} is @p true:
 *    @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_03}
 *    1. Add @p len to @p{st->pos}.
 *    2. Set @p{st->converted} to @p true.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_04},
 *    @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_05},
 *    @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_06}
 *    1. Call @p get_pointer() with the arguments @p st, @p spec and @p{&arg}.
 *       @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_04}
 *    2. If @p{spec->length} is equal to @p{FORMAT_LENGTH_L}:
 *       @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_04}
 *       1. Call @p store_wide() with the arguments @p spec, @p{&arg},
 *          @p{&st->input[st->pos]} and @p len, and store the result in
 *          @p stored.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_04}
 *       1. Call @p store_bytes() with the arguments @p spec, @p{&arg},
 *          @p{&st->input[st->pos]} and @p len, and store the result in
 *          @p stored.
 *    4. If @p stored is @p true: @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_05}
 *       1. Add @p len to @p{st->pos}.
 *       2. Set @p{st->converted} to @p true.
 *       3. Increment @p{st->assigned}.
 *    5. Otherwise: @llrref{LLRQ_LIBC_SCAN_CONVERT_CHARS_06}
 *       1. Set @p{st->error} to @p{ENOMEM}.
 *       2. Call @p fail() with the arguments @p st and @p false.
 *
 * @calls
 * - chars_length()
 * - fail()
 * - get_pointer()
 * - store_wide()
 * - store_bytes()
 */
static void convert_chars(scan_state_t *st, const scan_spec_t *spec,
                          const char *format)
{
    scan_arg_t arg;
    size_t len = chars_length(st, spec, format);
    bool short_c = (spec->conversion == 'c') &&
        (spec->width != SCAN_NO_WIDTH) && (len < spec->width);
    bool stored;

    if ((len == 0U) || short_c) {
        fail(st, true);
    } else if (spec->suppress) {
        st->pos += len;
        st->converted = true;
    } else {
        get_pointer(st, spec, &arg);
        if (spec->length == FORMAT_LENGTH_L) {
            stored = store_wide(spec, &arg, &st->input[st->pos], len);
        } else {
            stored = store_bytes(spec, &arg, &st->input[st->pos], len);
        }
        if (stored) {
            st->pos += len;
            st->converted = true;
            st->assigned++;
        } else {
            st->error = ENOMEM;
            fail(st, false);
        }
    }
}

/**
 * @funcname store_read
 *
 * @description
 * Does a conversion @p{%%n} of sscanf(): stores the number of bytes of the
 * input read so far in the object of the argument.
 *
 * @params
 * @table
 * @row{st, const scan_state_t *, [in] The state of the conversion.}
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{number, scan_number_t, The number of bytes read}
 * @row{arg, scan_arg_t, The argument}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_STORE_READ_01}: @p store_read() shall store the
 *   number of bytes of the input read so far in the object of the argument of
 *   @p spec, as @p store_integer() does, without counting it as assigned.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_STORE_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_STORE_READ_01}: @p store_read() shall set @p number
 *   to @p{st->pos}, not negative and not too great, and call @p get_pointer()
 *   once and @p store_integer() once with @p spec, the argument and the address
 *   of @p number.
 *   @traced_from{HLRQ_LIBC_SCAN_STORE_READ_01}
 *
 * @design
 * 1. Set @p{number.magnitude} to @p{st->pos}.
 *    @llrref{LLRQ_LIBC_SCAN_STORE_READ_01}
 * 2. Set @p{number.negative} to @p false. @llrref{LLRQ_LIBC_SCAN_STORE_READ_01}
 * 3. Set @p{number.overflow} to @p false. @llrref{LLRQ_LIBC_SCAN_STORE_READ_01}
 * 4. Call @p get_pointer() with the arguments @p st, @p spec and @p{&arg}.
 *    @llrref{LLRQ_LIBC_SCAN_STORE_READ_01}
 * 5. Call @p store_integer() with the arguments @p spec, @p{&arg} and
 *    @p{&number}. @llrref{LLRQ_LIBC_SCAN_STORE_READ_01}
 *
 * @calls
 * - get_pointer()
 * - store_integer()
 */
static void store_read(const scan_state_t *st, const scan_spec_t *spec)
{
    scan_number_t number;
    scan_arg_t arg;

    number.magnitude = st->pos;
    number.negative = false;
    number.overflow = false;
    get_pointer(st, spec, &arg);
    store_integer(spec, &arg, &number);
}

/**
 * @funcname scan_convert
 *
 * @description
 * Does a conversion specification of sscanf(): skips the white-space bytes of
 * the input except for @p{%%c}, @p{%[} and @p{%%n}, and does the conversion, or
 * ends with an input failure at the end of the input.
 *
 * @params
 * @table
 * @row{st, scan_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const scan_spec_t *, [in] The conversion specification.}
 * @row{format, const char *, [in] The format.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_CONVERT_01}: Unless @p{spec->conversion} is
 *   @p{'c'}, @p{'['} or @p{'n'}, @p scan_convert() shall first skip the
 *   white-space bytes of the input.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_CONVERT_01}
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_CONVERT_02}: For @p{%%n}, @p scan_convert()
 *   shall store the number of bytes read as @p store_read() does.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_CONVERT_02}
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_CONVERT_03}: If the input is then at its end,
 *   @p scan_convert() shall end the conversion with an input failure, except
 *   for @p{%%n}.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_CONVERT_03}
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_CONVERT_04}: If not, @p scan_convert() shall do
 *   the conversion: as @p convert_integer() does in base 10 for @p{%%d} and
 *   @p{%%u}, 0 for @p{%%i}, 8 for @p{%%o}, 16 for @p{%%x}, @p{%%X} and @p{%%p};
 *   as @p convert_chars() does for @p{%%c}, @p{%%s} and @p{%[}; as
 *   @p convert_float() does for the others.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_031}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_CONVERT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_CONVERT_01}: If and only if @p{spec->conversion}
 *   is neither @p{'c'}, @p{'['} nor @p{'n'}, @p scan_convert() shall call
 *   @p skip_space() once with @p st.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_CONVERT_01}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_CONVERT_02}: If @p{spec->conversion} is @p{'n'},
 *   @p scan_convert() shall call @p store_read() once with @p st and @p spec.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_CONVERT_02}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_CONVERT_03}: If @p{spec->conversion} is not
 *   @p{'n'} and the byte at @p{st->pos} is @p{'\0'}, @p scan_convert() shall
 *   call @p fail() once with @p st and @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_CONVERT_03}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_CONVERT_04}: If @p{spec->conversion} is not
 *   @p{'n'} and the byte at @p{st->pos} is not @p{'\0'}, @p scan_convert()
 *   shall call, once: @p convert_integer() with @p st, @p spec and 10 for
 *   @p{'d'} and @p{'u'}, 0 for @p{'i'}, 8 for @p{'o'}, 16 for @p{'x'}, @p{'X'}
 *   and @p{'p'}; @p convert_chars() with @p st, @p spec and @p format for
 *   @p{'c'}, @p{'s'} and @p{'['}; @p convert_float() with @p st and @p spec for
 *   any other conversion character.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_CONVERT_04}
 *
 * @design
 * 1. If @p{spec->conversion} is not equal to @p{'c'} and @p{spec->conversion}
 *    is not equal to @p{'['} and @p{spec->conversion} is not equal to @p{'n'}:
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_CONVERT_01}
 *    1. Call @p skip_space() with the argument @p st.
 * 2. If @p{spec->conversion} is equal to @p{'n'}:
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_CONVERT_02}
 *    1. Call @p store_read() with the arguments @p st and @p spec.
 * 3. Otherwise, if @p{st->input[st->pos]} is equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_CONVERT_03}
 *    1. Call @p fail() with the arguments @p st and @p false.
 * 4. Otherwise: @llrref{LLRQ_LIBC_SCAN_SCAN_CONVERT_04}
 *    1. Depending on @p{spec->conversion}:
 *       1. Case @p{'d'} or @p{'u'}:
 *          1. Call @p convert_integer() with the arguments @p st, @p spec and
 *             @p{10U}.
 *          2. Leave the switch.
 *       2. Case @p{'i'}:
 *          1. Call @p convert_integer() with the arguments @p st, @p spec and
 *             @p{0U}.
 *          2. Leave the switch.
 *       3. Case @p{'o'}:
 *          1. Call @p convert_integer() with the arguments @p st, @p spec and
 *             @p{8U}.
 *          2. Leave the switch.
 *       4. Case @p{'x'}, @p{'X'} or @p{'p'}:
 *          1. Call @p convert_integer() with the arguments @p st, @p spec and
 *             @p{16U}.
 *          2. Leave the switch.
 *       5. Case @p{'c'}, @p{'s'} or @p{'['}:
 *          1. Call @p convert_chars() with the arguments @p st, @p spec and
 *             @p format.
 *          2. Leave the switch.
 *       6. Otherwise (default):
 *          1. Call @p convert_float() with the arguments @p st and @p spec.
 *          2. Leave the switch.
 *
 * @calls
 * - skip_space()
 * - store_read()
 * - fail()
 * - convert_integer()
 * - convert_chars()
 * - convert_float()
 */
static void scan_convert(scan_state_t *st, const scan_spec_t *spec,
                         const char *format)
{
    if ((spec->conversion != 'c') && (spec->conversion != '[') &&
        (spec->conversion != 'n')) {
        skip_space(st);
    }
    if (spec->conversion == 'n') {
        store_read(st, spec);
    } else if (st->input[st->pos] == '\0') {
        fail(st, false);
    } else {
        switch (spec->conversion) {
            case 'd':
            case 'u':
                convert_integer(st, spec, 10U);
                break;
            case 'i':
                convert_integer(st, spec, 0U);
                break;
            case 'o':
                convert_integer(st, spec, 8U);
                break;
            case 'x':
            case 'X':
            case 'p':
                convert_integer(st, spec, 16U);
                break;
            case 'c':
            case 's':
            case '[':
                convert_chars(st, spec, format);
                break;
            default:
                convert_float(st, spec);
                break;
        }
    }
}

/**
 * @funcname match_byte
 *
 * @description
 * Executes an ordinary byte of the format of sscanf(), or the @p{%} of @p{%%}:
 * the next byte of the input must be it.
 *
 * @params
 * @table
 * @row{st, scan_state_t *, [in,out] The state of the conversion.}
 * @row{c, char, [in] The byte of the format.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_MATCH_BYTE_01}: If the byte at the input position is
 *   @p c, @p match_byte() shall move the input position past it.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_MATCH_BYTE_01}
 * - @hlrid{HLRQ_LIBC_SCAN_MATCH_BYTE_02}: If that byte is another byte,
 *   @p match_byte() shall end the conversion with a matching failure.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_MATCH_BYTE_02}
 * - @hlrid{HLRQ_LIBC_SCAN_MATCH_BYTE_03}: If the input is at its end,
 *   @p match_byte() shall end the conversion with an input failure.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_MATCH_BYTE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_MATCH_BYTE_01}: If @p{st->input[st->pos]} is @p c,
 *   @p match_byte() shall increment @p{st->pos}.
 *   @traced_from{HLRQ_LIBC_SCAN_MATCH_BYTE_01}
 * - @llrid{LLRQ_LIBC_SCAN_MATCH_BYTE_02}: If @p{st->input[st->pos]} is not
 *   @p c, @p match_byte() shall call @p fail() once with @p st, and @p true if
 *   that byte is not @p{'\0'} and @p false if it is.
 *   @traced_from{HLRQ_LIBC_SCAN_MATCH_BYTE_02, HLRQ_LIBC_SCAN_MATCH_BYTE_03}
 *
 * @design
 * 1. If @p{st->input[st->pos]} is equal to @p c:
 *    @llrref{LLRQ_LIBC_SCAN_MATCH_BYTE_01}
 *    1. Increment @p{st->pos}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_SCAN_MATCH_BYTE_02}
 *    1. Call @p fail() with the arguments @p st and
 *       @p{st->input[st->pos] != '\0'}.
 *
 * @calls
 * - fail()
 */
static void match_byte(scan_state_t *st, char c)
{
    if (st->input[st->pos] == c) {
        st->pos++;
    } else {
        fail(st, st->input[st->pos] != '\0');
    }
}

/**
 * @funcname scan_run
 *
 * @description
 * Executes the directives of a valid format of sscanf() in their order:
 * white-space bytes, ordinary bytes, @p{%%} and conversion specifications,
 * until the end of the format or a failure.
 *
 * @params
 * @table
 * @row{st, scan_state_t *, [in,out] The state of the conversion.}
 * @row{format, const char *, [in] The format, checked by @p check_format().}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{spec, scan_spec_t, A conversion specification}
 * @row{i, size_t, The index of the next byte of @p format}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_RUN_01}: @p scan_run() shall execute the
 *   directives of @p format in their order until its end or the first failure:
 *   a white-space byte skips the white-space bytes of the input, an ordinary
 *   byte and the @p{%} of @p{%%} (after white space) must be the next input
 *   byte, and a conversion specification is done as @p scan_convert() does.
 *   @traced_from{SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_RUN_01, LLRQ_LIBC_SCAN_SCAN_RUN_02,
 *     LLRQ_LIBC_SCAN_SCAN_RUN_03, LLRQ_LIBC_SCAN_SCAN_RUN_04,
 *     LLRQ_LIBC_SCAN_SCAN_RUN_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RUN_01}: @p scan_run() shall read the bytes of
 *   @p format from the first while the byte reached is not @p{'\0'} and
 *   @p{st->ended} is @p false.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RUN_01}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RUN_02}: If the byte reached is a white-space
 *   byte (@p isspace()), @p scan_run() shall call @p skip_space() once with
 *   @p st and move to the next byte.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RUN_01}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RUN_03}: If the byte reached is neither a
 *   white-space byte nor @p{'%%'}, @p scan_run() shall call @p match_byte()
 *   once with @p st and that byte, and move to the next byte.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RUN_01}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RUN_04}: If the byte reached is @p{'%%'} and the
 *   next one is @p{'%%'}, @p scan_run() shall call @p skip_space() and then
 *   @p match_byte() with @p st and @p{'%%'}, once each, and move past both.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RUN_01}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RUN_05}: If the byte reached is @p{'%%'} and the
 *   next one is not @p{'%%'}, @p scan_run() shall call @p parse_scan_spec()
 *   once, ignoring its result, then @p scan_convert() once with @p st, the
 *   specification and @p format, and move past the specification.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RUN_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_01}
 * 2. While @p{format[i]} is not equal to @p{'\0'} and @p{st->ended} is
 *    @p false: @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_01}
 *    1. If the result of @p isspace() for @p{(int)(uint8_t)format[i]} is not
 *       equal to @p 0: @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_02}
 *       1. Call @p skip_space() with the argument @p st.
 *       2. Increment @p i.
 *    2. Otherwise, if @p{format[i]} is not equal to @p{'%%'}:
 *       @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_03}
 *       1. Call @p match_byte() with the arguments @p st and @p{format[i]}.
 *       2. Increment @p i.
 *    3. Otherwise, if @p{format[i + 1U]} is equal to @p{'%%'}:
 *       @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_04}
 *       1. Call @p skip_space() with the argument @p st.
 *       2. Call @p match_byte() with the arguments @p st and @p{'%%'}.
 *       3. Add @p{2U} to @p i.
 *    4. Otherwise: @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_05}
 *       1. Call @p parse_scan_spec() with the arguments @p format, @p{i + 1U},
 *          @p{&spec} and @p{&i}, and discard the result.
 *       2. Call @p scan_convert() with the arguments @p st, @p{&spec} and
 *          @p format.
 *
 * @calls
 * - isspace()
 * - skip_space()
 * - match_byte()
 * - parse_scan_spec()
 * - scan_convert()
 */
static void scan_run(scan_state_t *st, const char *format)
{
    scan_spec_t spec;
    size_t i = 0U;

    while ((format[i] != '\0') && !st->ended) {
        if (isspace((int) (uint8_t) format[i]) != 0) {
            skip_space(st);
            i++;
        } else if (format[i] != '%') {
            match_byte(st, format[i]);
            i++;
        } else if (format[i + 1U] == '%') {
            skip_space(st);
            match_byte(st, '%');
            i += 2U;
        } else {
            (void) parse_scan_spec(format, i + 1U, &spec, &i);
            scan_convert(st, &spec, format);
        }
    }
}

/**
 * @funcname scan_run_numbered
 *
 * @description
 * Executes a valid numbered format of sscanf(): reads all its arguments first,
 * in their order, then the directives, taking each argument by its number.
 *
 * @params
 * @table
 * @row{st, scan_state_t *, [in,out] The state of the conversion.}
 * @row{format, const char *, [in] The format, checked by @p check_format().}
 * @row{scan, const scan_scan_t *, [in] The types of its arguments.}
 * @row{ap, va_list *, [in,out] The list of arguments.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{args, scan_arg_t[NL_ARGMAX], The arguments}
 * @row{k, uint32_t, The index of an argument}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_01}: @p scan_run_numbered() shall
 *   read the arguments 1 to @p{scan->count} of @p{*ap} in their order, each
 *   with its type in @p{scan->types}, then execute @p format as @p scan_run()
 *   does, taking each argument by its number from those, and set @p{st->args}
 *   back to @p NULL.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_01,
 *     LLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_01}: @p scan_run_numbered() shall
 *   call @p read_pointer() once for each @p k from 0 to @p{scan->count} minus
 *   1, with @p ap, @p{scan->types[k]} and the address of @p{args[k]}.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_01}
 * - @llrid{LLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_02}: @p scan_run_numbered() shall
 *   then set @p{st->args} to @p args, call @p scan_run() once with @p st and
 *   @p format, and set @p{st->args} to @p NULL.
 *   @traced_from{HLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_01}
 *
 * @design
 * 1. Set @p k to @p{0U}; then while @p k is less than @p{scan->count}, repeat
 *    (after each pass: increment @p k):
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_01}
 *    1. Call @p read_pointer() with the arguments @p ap, @p{scan->types[k]} and
 *       @p{&args[k]}.
 * 2. Set @p{st->args} to @p args. @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_02}
 * 3. Call @p scan_run() with the arguments @p st and @p format.
 *    @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_02}
 * 4. Set @p{st->args} to @p NULL. @llrref{LLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_02}
 *
 * @calls
 * - read_pointer()
 * - scan_run()
 */
static void scan_run_numbered(scan_state_t *st, const char *format,
                              const scan_scan_t *scan, va_list *ap)
{
    scan_arg_t args[NL_ARGMAX];
    uint32_t k;

    for (k = 0U; k < scan->count; k++) {
        read_pointer(ap, scan->types[k], &args[k]);
    }
    st->args = args;
    scan_run(st, format);
    st->args = NULL;
}

/**
 * @funcname __libc_scan
 *
 * @description
 * Reads input from a string under the control of a format, and stores the
 * results in the objects that the arguments point to: the engine of sscanf()
 * and vsscanf(). A format is checked whole before any input is read; a numbered
 * format has its arguments read first.
 *
 * @params
 * @table
 * @row{input, const char *, [in] The input, a string.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{ap, va_list, [in] The arguments, pointers to the objects.}
 * @endtable
 *
 * @return The number of input items assigned, or @p{EOF} if the input ended or
 * an error occurred before the first conversion completed, or the format is
 * invalid.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{st, scan_state_t, The state of the conversion}
 * @row{scan, scan_scan_t, What the format says of its arguments}
 * @row{args, va_list, A copy of @p ap}
 * @row{error, int32_t, The result of the check of the format}
 * @row{result, int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCAN___LIBC_SCAN_01}: If @p format is valid and all its
 *   directives are executed, @p{__libc_scan()} shall store the results of its
 *   conversions and return the number of items assigned.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SCAN___LIBC_SCAN_01, LLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_03, LLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_06, LLRQ_LIBC_SCAN___LIBC_SCAN_07,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_09}
 * - @hlrid{HLRQ_LIBC_SCAN___LIBC_SCAN_02}: If @p format is valid and a matching
 *   failure ends the conversion, @p{__libc_scan()} shall return the number of
 *   items assigned before it.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SCAN___LIBC_SCAN_01, LLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_03, LLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_06, LLRQ_LIBC_SCAN___LIBC_SCAN_07,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_09}
 * - @hlrid{HLRQ_LIBC_SCAN___LIBC_SCAN_03}: If @p format is valid and the input
 *   ends (an input failure) before the first conversion completes,
 *   @p{__libc_scan()} shall return @p{EOF}.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SCAN___LIBC_SCAN_01, LLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_03, LLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_06, LLRQ_LIBC_SCAN___LIBC_SCAN_08}
 * - @hlrid{HLRQ_LIBC_SCAN___LIBC_SCAN_04}: If @p format is valid and the input
 *   ends after a conversion completed, @p{__libc_scan()} shall return the
 *   number of items assigned.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009}
 *   @traces_to{LLRQ_LIBC_SCAN___LIBC_SCAN_01, LLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_03, LLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_06, LLRQ_LIBC_SCAN___LIBC_SCAN_07,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_09}
 * - @hlrid{HLRQ_LIBC_SCAN___LIBC_SCAN_05}: If a conversion of @p m or @p{%%Lf}
 *   fails for lack of memory, @p{__libc_scan()} shall set @p errno to
 *   @p{ENOMEM} and return @p{EOF} if no conversion completed before, and the
 *   number of items assigned if one did.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SCAN___LIBC_SCAN_01, LLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_03, LLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_05, LLRQ_LIBC_SCAN___LIBC_SCAN_06,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_07, LLRQ_LIBC_SCAN___LIBC_SCAN_08,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_09}
 * - @hlrid{HLRQ_LIBC_SCAN___LIBC_SCAN_06}: If @p format is invalid,
 *   @p{__libc_scan()} shall read no input, set @p errno to @p{EINVAL} and
 *   return @p{EOF}.
 *   @traced_from{SRQ_LIBC_STDIO_008, SRQ_LIBC_STDIO_009, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SCAN___LIBC_SCAN_01, LLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     LLRQ_LIBC_SCAN___LIBC_SCAN_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCAN___LIBC_SCAN_01}: @p{__libc_scan()} shall set the
 *   members of @p st: @p{st.input} to @p input, the position, the count of
 *   assigned items and @p{st.error} to 0, @p{st.converted}, @p{st.ended} and
 *   @p{st.matching} to @p false, @p{st.ap} and @p{st.args} to @p NULL, copy
 *   @p ap to @p args with @p va_copy(), and call @p check_format() once with
 *   @p format and the address of @p scan.
 *   @traced_from{HLRQ_LIBC_SCAN___LIBC_SCAN_01, HLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_03, HLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_05, HLRQ_LIBC_SCAN___LIBC_SCAN_06}
 * - @llrid{LLRQ_LIBC_SCAN___LIBC_SCAN_02}: If @p check_format() returns an
 *   error, @p{__libc_scan()} shall set @p errno to it and return @p{EOF}.
 *   @traced_from{HLRQ_LIBC_SCAN___LIBC_SCAN_01, HLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_03, HLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_05, HLRQ_LIBC_SCAN___LIBC_SCAN_06}
 * - @llrid{LLRQ_LIBC_SCAN___LIBC_SCAN_03}: If @p check_format() returns 0 and
 *   @p{scan.numbered} is @p true, @p{__libc_scan()} shall call
 *   @p scan_run_numbered() once with the address of @p st, @p format, the
 *   address of @p scan and the address of @p args.
 *   @traced_from{HLRQ_LIBC_SCAN___LIBC_SCAN_01, HLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_03, HLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_05}
 * - @llrid{LLRQ_LIBC_SCAN___LIBC_SCAN_04}: If @p check_format() returns 0 and
 *   @p{scan.numbered} is @p false, @p{__libc_scan()} shall set @p{st.ap} to the
 *   address of @p args and call @p scan_run() once with the address of @p st
 *   and @p format.
 *   @traced_from{HLRQ_LIBC_SCAN___LIBC_SCAN_01, HLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_03, HLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_05}
 * - @llrid{LLRQ_LIBC_SCAN___LIBC_SCAN_05}: If and only if @p{st.error} is then
 *   not 0, @p{__libc_scan()} shall set @p errno to it.
 *   @traced_from{HLRQ_LIBC_SCAN___LIBC_SCAN_05}
 * - @llrid{LLRQ_LIBC_SCAN___LIBC_SCAN_06}: @p{__libc_scan()} shall end @p args
 *   with @p va_end().
 *   @traced_from{HLRQ_LIBC_SCAN___LIBC_SCAN_01, HLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_03, HLRQ_LIBC_SCAN___LIBC_SCAN_04,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_05, HLRQ_LIBC_SCAN___LIBC_SCAN_06}
 * - @llrid{LLRQ_LIBC_SCAN___LIBC_SCAN_07}: If @p check_format() returned 0,
 *   @p st.converted is @p true, @p st.matching is @p true or @p st.ended is
 *   @p false, and @p st.assigned is not greater than @p{INT_MAX},
 *   @p{__libc_scan()} shall return @p st.assigned.
 *   @traced_from{HLRQ_LIBC_SCAN___LIBC_SCAN_01, HLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_04, HLRQ_LIBC_SCAN___LIBC_SCAN_05}
 * - @llrid{LLRQ_LIBC_SCAN___LIBC_SCAN_08}: If @p check_format() returned 0,
 *   @p{st.converted} and @p{st.matching} are @p false and @p{st.ended} is
 *   @p true, @p{__libc_scan()} shall return @p{EOF}.
 *   @traced_from{HLRQ_LIBC_SCAN___LIBC_SCAN_03, HLRQ_LIBC_SCAN___LIBC_SCAN_05}
 * - @llrid{LLRQ_LIBC_SCAN___LIBC_SCAN_09}: If @p check_format() returned 0,
 *   @p st.converted is @p true, @p st.matching is @p true or @p st.ended is
 *   @p false, and @p st.assigned is greater than @p{INT_MAX}, @p{__libc_scan()}
 *   shall return @p{INT_MAX}.
 *   @traced_from{HLRQ_LIBC_SCAN___LIBC_SCAN_01, HLRQ_LIBC_SCAN___LIBC_SCAN_02,
 *     HLRQ_LIBC_SCAN___LIBC_SCAN_04, HLRQ_LIBC_SCAN___LIBC_SCAN_05}
 *
 * @design
 * 1. Set @p result to @p{EOF}. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_02},
 *    @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_08}
 * 2. Set @p{st.input} to @p input. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 3. Set @p{st.pos} to @p{0U}. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 4. Set @p{st.assigned} to @p{0U}. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 5. Set @p{st.converted} to @p false. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 6. Set @p{st.ended} to @p false. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 7. Set @p{st.matching} to @p false. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 8. Set @p{st.error} to @p 0. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 9. Set @p{st.ap} to @p NULL. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 10. Set @p{st.args} to @p NULL. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 11. Use the macro @p va_copy() with the arguments @p args and @p ap.
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 12. Call @p check_format() with the arguments @p format and @p{&scan}, and
 *     store the result in @p error. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_01}
 * 13. If @p error is not equal to @p 0: @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_02}
 *     1. Set @p errno to @p error.
 * 14. Otherwise: @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_03},
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_04},
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_05},
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_07},
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_08},
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_09}
 *     1. If @p{scan.numbered} is @p true:
 *        @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_03}
 *        1. Call @p scan_run_numbered() with the arguments @p{&st}, @p format,
 *           @p{&scan} and @p{&args}.
 *     2. Otherwise: @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_04}
 *        1. Set @p{st.ap} to @p{&args}.
 *        2. Call @p scan_run() with the arguments @p{&st} and @p format.
 *     3. If @p{st.error} is not equal to @p 0:
 *        @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_05}
 *        1. Set @p errno to @p{st.error}.
 *     4. If @p{st.converted} is @p true or @p{st.matching} is @p true or
 *        @p{st.ended} is @p false: @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_07},
 *        @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_09}
 *        1. If @p st.assigned is greater than @p{(size_t) INT_MAX}:
 *           @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_09}
 *           1. Set @p result to @p{INT_MAX}.
 *        2. Otherwise: @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_07}
 *           1. Set @p result to @p{(int) st.assigned}.
 * 15. Use the macro @p va_end() with the argument @p args.
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_06}
 * 16. Return @p result. @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_02},
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_07},
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_08},
 *     @llrref{LLRQ_LIBC_SCAN___LIBC_SCAN_09}
 *
 * @calls
 * - check_format()
 * - `__errno_location()`
 * - scan_run_numbered()
 * - scan_run()
 */
int __libc_scan(const char *input, const char *format, va_list ap)
{
    scan_state_t st;
    scan_scan_t scan;
    va_list args;
    int32_t error;
    int result = EOF;

    st.input = input;
    st.pos = 0U;
    st.assigned = 0U;
    st.converted = false;
    st.ended = false;
    st.matching = false;
    st.error = 0;
    st.ap = NULL;
    st.args = NULL;
    va_copy(args, ap);
    error = check_format(format, &scan);
    if (error != 0) {
        errno = error;
    } else {
        if (scan.numbered) {
            scan_run_numbered(&st, format, &scan, &args);
        } else {
            st.ap = &args;
            scan_run(&st, format);
        }
        if (st.error != 0) {
            errno = st.error;
        }
        if (st.converted || st.matching || !st.ended) {
            if (st.assigned > (size_t) INT_MAX) {
                result = INT_MAX;
            } else {
                result = (int) st.assigned;
            }
        }
    }
    va_end(args);
    return result;
}
