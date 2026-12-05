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
 * This file also incorporates work covered by POK License.
 * Copyright (c) 2007-2009 POK team
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: comment update for 64-bit
 * targets.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: rewritten with
 * fixed-width and Boolean types, a parsed conversion specification and one
 * break per switch clause (no fall-through, no GNU case ranges); characters
 * are emitted as char. %p and %z now read a pointer and a size_t (they read
 * an unsigned int, which truncated 64-bit values), and the most negative
 * %d value is printed without overflow.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: digits is
 * defined in the function that uses it; deviations are documented where a
 * guideline can't be followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the types are moved to
 * libpok/libc/stdio/printf_emitter.h; struct emitter is the typedef emitter_t,
 * struct format_spec is the typedef format_spec_t.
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
 * The formatting of libpok's printf() family: the conversions %%s, %%p, %%x,
 * %%d, %%i, %%u, %%f, %%c and %%, with a field width, the 0 flag, a precision
 * and the l, ll and z length modifiers, emitted character by character.
 */

/*
 * MISRA C:2025 Rule 17.1 deviation (this file): the arguments of the printf()
 * family are read with va_arg().
 */
#include "printf_emitter.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): the format string is walked
 * with a pointer into it.
 */

/**
 * @funcname emit
 *
 * @description
 * Emits one character with an emitter's output function.
 *
 * @params
 * @table
 * @row{e, const emitter_t *, [in] The emitter.}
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
 *
 * @llr
 *
 * @design
 * 1. Call the function @p{e->emit_character} with the arguments @p c and
 *    @p{e->private_data}.
 *
 * @calls
 * - @p{e->emit_character()} (indirect)
 */
static void emit(const emitter_t *e, char c)
{
    e->emit_character(c, e->private_data);
}

/**
 * @funcname print_num
 *
 * @description
 * Emits a number in a base, with its sign and the padding of the field width
 * (zeros after the sign, or spaces before it).
 *
 * @params
 * @table
 * @row{e, const emitter_t *, [in] The emitter.}
 * @row{value, uint64_t, [in] The magnitude.}
 * @row{base, uint32_t, [in] The base (10 or 16).}
 * @row{pad, int32_t, [in] The field width.}
 * @row{neg, bool, [in] Whether a minus sign comes first.}
 * @row{pad_with_zero, bool, [in] Whether to pad with zeros.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{digit_str, char[32], The digits, least significant first}
 * @row{digits, static const char[17], The digit characters}
 * @row{rest, uint64_t, The part not converted yet}
 * @row{size, int32_t, The number of digits}
 * @row{width, int32_t, The width left for the digits}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p size to @p 0.
 * 2. Set @p width to @p pad.
 * 3. Set @p rest to @p value.
 * 4. Repeat the following while @p rest is not equal to @p{0U} (at least once):
 *    1. Set @p{digit_str[size]} to @p{digits[rest % base]}.
 *    2. Divide @p rest by @p base.
 *    3. Increment @p size.
 * 5. If @p neg is true:
 *    1. Decrement @p width.
 * 6. If @p pad_with_zero is true:
 *    1. If @p neg is true:
 *       1. Call @p emit() with the arguments @p e and @p{'-'}.
 *    2. While @p size is less than @p{width}:
 *       1. Call @p emit() with the arguments @p e and @p{'0'}.
 *       2. Decrement @p width.
 * 7. Otherwise:
 *    1. While @p size is less than @p{width}:
 *       1. Call @p emit() with the arguments @p e and @p{' '}.
 *       2. Decrement @p width.
 *    2. If @p neg is true:
 *       1. Call @p emit() with the arguments @p e and @p{'-'}.
 * 8. While @p size is greater than @p 0:
 *    1. Decrement @p size.
 *    2. Call @p emit() with the arguments @p e and @p{digit_str[size]}.
 *
 * @calls
 * - emit()
 */
static void print_num(const emitter_t *e,
                      uint64_t value,
                      uint32_t base,
                      int32_t pad,
                      bool neg,
                      bool pad_with_zero)
{
    static const char digits[] = "0123456789abcdef";

    char digit_str[32]; //64-bit number in octal base is 22 digits long
    int32_t size = 0;
    int32_t width = pad;
    uint64_t rest = value;

    do {
        digit_str[size] = digits[rest % base];
        rest /= base;
        size++;
    } while (rest != 0U);

    if (neg) {
        width--;
    }

    if (pad_with_zero) {
        if (neg) {
            emit(e, '-');
        }
        while (size < width) {
            emit(e, '0');
            width--;
        }
    } else {
        while (size < width) {
            emit(e, ' ');
            width--;
        }
        if (neg) {
            emit(e, '-');
        }
    }

    while (size > 0) {
        size--;
        emit(e, digit_str[size]);
    }
}

/**
 * @funcname print_string
 *
 * @description
 * Emits a string ("(null)" for NULL), right-aligned in the field width, cut to
 * the precision if one is given.
 *
 * @params
 * @table
 * @row{e, const emitter_t *, [in] The emitter.}
 * @row{str, const char *, [in] The string, or NULL.}
 * @row{spec, const format_spec_t *, [in] The conversion: width and precision.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @row{len, size_t, The number of characters emitted}
 * @row{s, const char *, The string, or "(null)"}
 * @row{width, size_t, The field width}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p s to @p str if @p str is not NULL, otherwise @p{"(null)"}.
 * 2. Call @p strlen() with the argument @p s, and store the result in @p len.
 * 3. Set @p width to @p{(size_t) spec->pad} if @p{spec->pad} is greater than
 *    @p 0, otherwise @p{0U}.
 * 4. If @p{spec->precision} is greater than @p 0 and
 *    @p{(size_t) spec->precision} is less than @p{len}:
 *    1. Set @p len to @p{(size_t) spec->precision}.
 * 5. While @p width is greater than @p{len}:
 *    1. Call @p emit() with the arguments @p e and @p{' '}.
 *    2. Decrement @p width.
 * 6. Set @p i to @p{0U}; then while @p i is less than @p len, repeat (after
 *    each pass: increment @p i):
 *    1. Call @p emit() with the arguments @p e and @p{s[i]}.
 *
 * @calls
 * - strlen()
 * - emit()
 */
static void print_string(const emitter_t *e, const char *str,
                         const format_spec_t *spec)
{
    const char *s = (str != NULL) ? str : "(null)";
    size_t len = strlen(s);
    size_t width = (spec->pad > 0) ? (size_t) spec->pad : 0U;

    if ((spec->precision > 0) && ((size_t) spec->precision < len)) {
        len = (size_t) spec->precision;
    }

    while (width > len) {
        emit(e, ' ');
        width--;
    }
    for (size_t i = 0U; i < len; i++) {
        emit(e, s[i]);
    }
}

/**
 * @funcname get_unsigned
 *
 * @description
 * Reads the next variable argument as an unsigned number of the length given by
 * the specification.
 *
 * @params
 * @table
 * @row{spec, const format_spec_t *, [in] The conversion: its length.}
 * @row{parg, va_list *, [in,out] The variable arguments.}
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
 *
 * @llr
 *
 * @design
 * 1. If @p{spec->length} is equal to @p{2U}:
 *    1. Set @p value to @p{va_arg(*parg, unsigned long long)}.
 * 2. Otherwise, if @p{spec->length} is equal to @p{1U}:
 *    1. Set @p value to @p{va_arg(*parg, unsigned long)}.
 * 3. Otherwise:
 *    1. Set @p value to @p{va_arg(*parg, unsigned int)}.
 * 4. Return @p value.
 *
 * @calls
 * None.
 */
static uint64_t get_unsigned(const format_spec_t *spec, va_list *parg)
{
    uint64_t value;

    if (spec->length == 2U) {
        value = va_arg(*parg, unsigned long long);
    } else if (spec->length == 1U) {
        value = va_arg(*parg, unsigned long);
    } else {
        value = va_arg(*parg, unsigned int);
    }
    return value;
}

/**
 * @funcname get_signed
 *
 * @description
 * Reads the next variable argument as a signed number of the length given by
 * the specification.
 *
 * @params
 * @table
 * @row{spec, const format_spec_t *, [in] The conversion: its length.}
 * @row{parg, va_list *, [in,out] The variable arguments.}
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
 *
 * @llr
 *
 * @design
 * 1. If @p{spec->length} is equal to @p{2U}:
 *    1. Set @p value to @p{va_arg(*parg, long long)}.
 * 2. Otherwise, if @p{spec->length} is equal to @p{1U}:
 *    1. Set @p value to @p{va_arg(*parg, long)}.
 * 3. Otherwise:
 *    1. Set @p value to @p{va_arg(*parg, int)}.
 * 4. Return @p value.
 *
 * @calls
 * None.
 */
static int64_t get_signed(const format_spec_t *spec, va_list *parg)
{
    int64_t value;

    if (spec->length == 2U) {
        value = va_arg(*parg, long long);
    } else if (spec->length == 1U) {
        value = va_arg(*parg, long);
    } else {
        value = va_arg(*parg, int);
    }
    return value;
}

/**
 * @funcname print_float
 *
 * @description
 * Emits a floating number that isn't negative: its integer part, a point and
 * the digits of the precision (truncated).
 *
 * @params
 * @table
 * @row{e, const emitter_t *, [in] The emitter.}
 * @row{value, long double, [in] The magnitude.}
 * @row{pad, int32_t, [in] The field width.}
 * @row{precision, int32_t, [in] The number of digits after the point.}
 * @row{neg, bool, [in] Whether a minus sign comes first.}
 * @row{pad_with_zero, bool, [in] Whether to pad with zeros.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fractional, long double, The fractional part, then scaled by the
 *   precision}
 * @row{i, int32_t, The number of digits scaled}
 * @row{int_part, uint64_t, The integer part}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p int_part to @p{(uint64_t) value}.
 * 2. Set @p fractional to @p{value - (long double) int_part}.
 * 3. Call @p print_num() with the arguments @p e, @p int_part, @p{10U},
 *    @p{pad - (precision + 1)}, @p neg and @p pad_with_zero.
 * 4. Call @p emit() with the arguments @p e and @p{'.'}.
 * 5. Set @p i to @p 0; then while @p i is less than @p precision, repeat (after
 *    each pass: increment @p i):
 *    1. Multiply @p fractional by @p{10.0L}.
 * 6. Call @p print_num() with the arguments @p e, @p{(uint64_t) fractional},
 *    @p{10U}, @p precision, @p false and @p true.
 *
 * @calls
 * - print_num()
 * - emit()
 */
static void print_float(const emitter_t *e,
                        long double value,
                        int32_t pad,
                        int32_t precision,
                        bool neg,
                        bool pad_with_zero)
{
    uint64_t int_part = (uint64_t) value;
    long double fractional = value - (long double) int_part;

    print_num(e, int_part, 10U, pad - (precision + 1), neg, pad_with_zero);

    emit(e, '.');

    for (int32_t i = 0; i < precision; i++) {
        fractional *= 10.0L;
    }
    print_num(e, (uint64_t) fractional, 10U, precision, false, true);
}

/**
 * @funcname print_conversion
 *
 * @description
 * Emits one conversion with its specification and the next argument; an unknown
 * conversion is emitted as it is.
 *
 * @params
 * @table
 * @row{e, const emitter_t *, [in] The emitter.}
 * @row{conversion, char, [in] The conversion character.}
 * @row{spec, const format_spec_t *, [in] The width, precision, length and
 *   flags.}
 * @row{parg, va_list *, [in,out] The variable arguments.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, uintptr_t, The argument of %%p}
 * @row{magnitude, uint64_t, Its magnitude}
 * @row{precision, int32_t, The precision of %%f (6 by default)}
 * @row{value, int64_t, The argument of %%d and %%i, or of %%f}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Depending on @p{conversion}:
 *    1. Case @p{'s'}:
 *       1. Call @p print_string() with the arguments @p e,
 *          @p{va_arg(*parg, const char *)} and @p spec.
 *       2. Leave the switch.
 *    2. Case @p{'p'}:
 *       1. Set @p address to @p{(uintptr_t) va_arg(*parg, void *)}.
 *       2. Call @p emit() with the arguments @p e and @p{'0'}.
 *       3. Call @p emit() with the arguments @p e and @p{'x'}.
 *       4. Call @p print_num() with the arguments @p e, @p address, @p{16U},
 *          @p{spec->pad}, @p false and @p{spec->pad_with_zero}.
 *       5. Leave the switch.
 *    3. Case @p{'x'}:
 *       1. Call @p print_num() with the arguments @p e,
 *          @p{get_unsigned(spec, parg)}, @p{16U}, @p{spec->pad}, @p false and
 *          @p{spec->pad_with_zero}.
 *       2. Leave the switch.
 *    4. Case @p{'d'} or @p{'i'}:
 *       1. Call @p get_signed() with the arguments @p spec and @p parg, and
 *          store the result in @p value.
 *       2. Set @p magnitude to @p{(0U - (uint64_t) value)} if @p value is less
 *          than @p 0, otherwise @p{(uint64_t) value}.
 *       3. Call @p print_num() with the arguments @p e, @p magnitude, @p{10U},
 *          @p{spec->pad}, @p{value < 0} and @p{spec->pad_with_zero}.
 *       4. Leave the switch.
 *    5. Case @p{'u'}:
 *       1. Call @p print_num() with the arguments @p e,
 *          @p{get_unsigned(spec, parg)}, @p{10U}, @p{spec->pad}, @p false and
 *          @p{spec->pad_with_zero}.
 *       2. Leave the switch.
 *    6. Case @p{'f'}:
 *       1. Set @p precision to @p 6 if @p{spec->precision} is equal to @p 0,
 *          otherwise @p{spec->precision}.
 *       2. If @p{spec->length} is equal to @p{2U}:
 *          1. Set @p value to @p{va_arg(*parg, long double)}.
 *       3. Otherwise:
 *          1. Set @p value to @p{va_arg(*parg, double)}.
 *       4. Call @p print_float() with the arguments @p e, @p{-value} if
 *          @p value is less than @p{0.0L}, otherwise @p value, @p{spec->pad},
 *          @p precision, @p{value < 0.0L} and @p{spec->pad_with_zero}.
 *       5. Leave the switch.
 *    7. Case @p{'c'}:
 *       1. Call @p emit() with the arguments @p e and
 *          @p{(char) va_arg(*parg, int)}.
 *       2. Leave the switch.
 *    8. Case @p{'%%'}:
 *       1. Call @p emit() with the arguments @p e and @p{'%%'}.
 *       2. Leave the switch.
 *    9. Otherwise (default):
 *       1. Call @p emit() with the arguments @p e and @p{'%%'}.
 *       2. Call @p emit() with the arguments @p e and @p conversion.
 *       3. Leave the switch.
 *
 * @calls
 * - print_string()
 * - emit()
 * - print_num()
 * - get_unsigned()
 * - get_signed()
 * - print_float()
 */
static void print_conversion(const emitter_t *e, char conversion,
                             const format_spec_t *spec, va_list *parg)
{
    switch (conversion) {
        case 's':
            print_string(e, va_arg(*parg, const char *), spec);
            break;
        case 'p':
            {
                /*
                 * MISRA C:2025 Rule 11.6 deviation: %p prints the address
                 * held by a pointer.
                 */
                uintptr_t address = (uintptr_t) va_arg(*parg, void *);

                emit(e, '0');
                emit(e, 'x');
                print_num(e, address, 16U, spec->pad, false,
                          spec->pad_with_zero);
            }
            break;
        case 'x':
            print_num(e, get_unsigned(spec, parg), 16U, spec->pad, false,
                      spec->pad_with_zero);
            break;
        case 'd':
        case 'i':
            {
                int64_t value = get_signed(spec, parg);
                uint64_t magnitude = (value < 0) ? (0U - (uint64_t) value)
                    : (uint64_t) value;

                print_num(e, magnitude, 10U, spec->pad, value < 0,
                          spec->pad_with_zero);
            }
            break;
        case 'u':
            print_num(e, get_unsigned(spec, parg), 10U, spec->pad, false,
                      spec->pad_with_zero);
            break;
        case 'f':
            {
                long double value;
                int32_t precision = (spec->precision == 0) ? 6
                    : spec->precision;

                if (spec->length == 2U) {
                    value = va_arg(*parg, long double);
                } else {
                    value = va_arg(*parg, double);
                }
                print_float(e, (value < 0.0L) ? -value : value, spec->pad,
                    precision, value < 0.0L, spec->pad_with_zero);
            }
            break;
        case 'c':
            //TODO implement l!=0 case
            emit(e, (char) va_arg(*parg, int));
            break;
        case '%':
            emit(e, '%');
            break;
        default:
            emit(e, '%');
            emit(e, conversion);
            break;
    }
}

/**
 * @funcname handle_fmt
 *
 * @description
 * Parses a conversion specification (without the leading '%%') from the format
 * and emits the characters it produces.
 *
 * @params
 * @table
 * @row{e, const emitter_t *, [in] The emitter.}
 * @row{format, const char *, [in] The format, after the %.}
 * @row{parg, va_list *, [in,out] The variable arguments.}
 * @endtable
 *
 * @return The format after the conversion.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c, char, The character of the format}
 * @row{digit, int32_t, The value of a digit}
 * @row{f, const char *, The format being read}
 * @row{parsing, bool, Whether the specification goes on}
 * @row{spec, format_spec_t, The conversion specification}
 * @row{was_dot, bool, Whether a precision follows}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p spec to @p{{ 0U, 0, 0, false }}.
 * 2. Set @p was_dot to @p false.
 * 3. Set @p parsing to @p true.
 * 4. Set @p f to @p format.
 * 5. While @p parsing is true:
 *    1. Set @p c to the value at @p f.
 *    2. If @p c is greater than or equal to @p{'0'} and @p c is less than or
 *       equal to @p{'9'}:
 *       1. Set @p digit to @p{c - '0'}.
 *       2. If @p was_dot is true:
 *          1. Set @p spec.precision to @p{(spec.precision * 10) + digit}.
 *       3. Otherwise, if @p digit is equal to @p 0 and @p spec.pad is equal to
 *          @p 0:
 *          1. Set @p spec.pad_with_zero to @p true.
 *       4. Otherwise:
 *          1. Set @p spec.pad to @p{(spec.pad * 10) + digit}.
 *       5. Increment @p f.
 *    3. Otherwise, if @p c is equal to @p{'l'}:
 *       1. Increment @p spec.length.
 *       2. Increment @p f.
 *    4. Otherwise, if @p c is equal to @p{'z'}:
 *       1. Set @p spec.length to @p{1U}.
 *       2. Increment @p f.
 *    5. Otherwise, if @p c is equal to @p{'.'}:
 *       1. Set @p was_dot to @p true.
 *       2. Increment @p f.
 *    6. Otherwise:
 *       1. Set @p parsing to @p false.
 * 6. If the value at @p f is not equal to @p{'\0'}:
 *    1. Call @p print_conversion() with the arguments @p e, the value at @p f,
 *       the address of @p spec and @p parg.
 *    2. Increment @p f.
 * 7. Return @p f.
 *
 * @calls
 * - print_conversion()
 */
//XXX for now precision is used only for floating points and strings
static const char * handle_fmt(const emitter_t *e,
    const char* format, va_list* parg)
{
    format_spec_t spec = { 0U, 0, 0, false };
    bool was_dot = false; // There was '.' in the specification.
    bool parsing = true;
    const char *f = format;

    while (parsing) {
        char c = *f;

        if ((c >= '0') && (c <= '9')) {
            int32_t digit = c - '0';

            if (was_dot) {
                spec.precision = (spec.precision * 10) + digit;
            } else if ((digit == 0) && (spec.pad == 0)) {
                spec.pad_with_zero = true;
            } else {
                spec.pad = (spec.pad * 10) + digit;
            }
            f++;
        } else if (c == 'l') {
            spec.length++;
            f++;
        } else if (c == 'z') {
            // size_t is unsigned long on the LP64 targets.
            spec.length = 1U;
            f++;
        } else if (c == '.') {
            was_dot = true;
            f++;
        } else {
            parsing = false;
        }
    }

    if (*f != '\0') {
        print_conversion(e, *f, &spec, parg);
        f++;
    }
    return f;
}

/**
 * @funcname printf_emitter
 *
 * @description
 * For each character that a format and its arguments determine, calls an output
 * function. Where va_list is an array type (e.g. x86_64), the va_list argument
 * is really a pointer and can't be passed by reference, so a copy of it is
 * used.
 *
 * @params
 * @table
 * @row{emit_character, emit_character_t, [in] The output function.}
 * @row{private_data, void *, [in] The data of the output function.}
 * @row{format, const char *, [in] The format.}
 * @row{arg, va_list, [in] The variable arguments.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arg1, va_list, The copy of the variable arguments}
 * @row{e, emitter_t, The emitter}
 * @row{f, const char *, The format being read}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p f to @p format.
 * 2. Set @p e.emit_character to @p emit_character.
 * 3. Set @p e.private_data to @p private_data.
 * 4. Use the macro @p va_copy() with the arguments @p arg1 and @p arg.
 * 5. While the value at @p f is not equal to @p{'\0'}:
 *    1. If the value at @p f is equal to @p{'%%'}:
 *       1. Call @p handle_fmt() with the arguments the address of @p e,
 *          @p{f + 1} and the address of @p arg1, and store the result in @p f.
 *    2. Otherwise:
 *       1. Call @p emit() with the arguments the address of @p e and the value
 *          at @p f.
 *       2. Increment @p f.
 * 6. Use the macro @p va_end() with the argument @p arg1.
 *
 * @calls
 * - handle_fmt()
 * - emit()
 */
void printf_emitter(emit_character_t emit_character, void *private_data,
    const char* format, va_list arg)
{
    emitter_t e;
    const char *f = format;

    e.emit_character = emit_character;
    e.private_data = private_data;

    /*
     * Where va_list is an array type (e.g. x86_64), our 'va_list' argument
     * is really a pointer, so we cannot pass a reference to it.
     *
     * Because of that we create our copy of the arg.
     *
     * After va_copy() do not forget to call va_end() at the end.
     */
    va_list arg1;

    va_copy(arg1, arg);

    while (*f != '\0') {
        if (*f == '%') {
            f = handle_fmt(&e, f + 1, &arg1);
        } else {
            emit(&e, *f);
            f++;
        }
    }

    va_end(arg1);
}
