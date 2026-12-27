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
 * Modified by Kirill Brazhnikov, 2026-12-12: __libc_decimal_assign() and
 * __libc_decimal_round() are added for the floating conversions of printf(),
 * which also use the shifts.
 *
 * Modified by Kirill Brazhnikov, 2026-12-16: the rounding follows the rule of
 * the decimal number (to nearest, toward zero or away from zero), which
 * __libc_decimal_rounding() gives from the current rounding direction;
 * __libc_decimal_round() also rounds to no digit kept.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator; the requirement of div10() that had two "shall" is
 * split.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The decimal numbers of libc: the exact multiplication and
 * division of a decimal number by powers of 2, and its rounding, with which
 * strtod(), strtof() and strtold() convert decimal digits to a floating type,
 * and printf() and the like a floating value to decimal digits.
 */

/**
 * @file
 * The decimal numbers of libc: their shifts by powers of 2 and their
 * rounding.
 */

/*
 * MISRA C:2025 Rule 21.12 deviation: the conversions round in the current
 * rounding direction, which __libc_decimal_rounding() reads with fegetround()
 * of <fenv.h>, as the C standard and POSIX.1-2024 ask.
 */
#include <fenv.h>
#include "decimal.h"

/*
 * MISRA C:2025 Rule 5.10 deviation (this file): the functions that other
 * files of the C library call have names reserved for the implementation
 * (__libc_), not to take names of the application.
 */

/**
 * @funcname __libc_decimal_trim
 *
 * @description
 * Drops the zeros at the end of the digits of a decimal number, and makes the
 * point of a number without digits 0, so that the number has the form that
 * @p{decimal_t} describes; its value is the same.
 *
 * @params
 * @table
 * @row{a, decimal_t *, [in,out] The decimal number.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_01}: If one of the @p{a->nd}
 *   digits of @p a is not 0, @p{__libc_decimal_trim()} shall set @p{a->nd} to
 *   the number of its digits up to the last one that is not 0, leaving
 *   @p{a->dp} as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_01}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_02}: If @p a has no digit, or
 *   all its digits are 0, @p{__libc_decimal_trim()} shall set @p{a->nd} and
 *   @p{a->dp} to 0.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_01}: @p{__libc_decimal_trim()}
 *   shall decrement @p{a->nd} while it is greater than 0 and
 *   @p{a->d[a->nd - 1U]} is 0.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_02}: If and only if @p{a->nd}
 *   is then 0, @p{__libc_decimal_trim()} shall set @p{a->dp} to 0.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_02}
 *
 * @design
 * 1. While @p{a->nd} is greater than @p{0U} and @p{a->d[a->nd - 1U]} is equal
 *    to @p{0U}: @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_01}
 *    1. Decrement @p{a->nd}.
 * 2. If @p{a->nd} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_TRIM_02}
 *    1. Set @p{a->dp} to @p 0.
 *
 * @calls
 * None.
 */
void __libc_decimal_trim(decimal_t *a)
{
    while ((a->nd > 0U) && (a->d[a->nd - 1U] == 0U)) {
        a->nd--;
    }
    if (a->nd == 0U) {
        a->dp = 0;
    }
}

/**
 * @funcname right_shift
 *
 * @description
 * Divides a decimal number that is not 0 by 2 to the power k, from its first
 * digit on: the digits of the quotient replace those of the number, and those
 * after the first @p{a->size} are dropped, @p{a->trunc} being set if one of
 * them is not 0.
 *
 * @params
 * @table
 * @row{a, decimal_t *, [in,out] The decimal number, not 0.}
 * @row{k, uint32_t, [in] The number of bits, 1 to @p{DECIMAL_SHIFT_MAX}.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{r, size_t, The index of the next digit read}
 * @row{w, size_t, The index of the next digit written}
 * @row{n, uint64_t, The part read and not yet divided}
 * @row{digit, uint64_t, The next digit of the quotient}
 * @row{mask, uint64_t, The bits below bit @p k}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01}: If @p a is not 0, @p k is from 1
 *   to @p{DECIMAL_SHIFT_MAX} and the quotient of @p a by 2 to the power @p k
 *   has at most @p{a->size} significant digits, @p right_shift() shall set @p a
 *   to that quotient, leaving @p{a->trunc} as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01,
 *     LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02, LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_03,
 *     LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_04, LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_05,
 *     LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_06, LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_09}
 * - @hlrid{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}: If @p a is not 0, @p k is from 1
 *   to @p{DECIMAL_SHIFT_MAX} and that quotient has more than @p{a->size}
 *   significant digits, @p right_shift() shall set @p a to its first
 *   @p{a->size} significant digits, and set @p{a->trunc} to @p true if one of
 *   the others is not 0, leaving it as it is if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01,
 *     LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02, LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_03,
 *     LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_04, LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_05,
 *     LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_06, LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_07,
 *     LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_08, LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_09}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01}: @p right_shift() shall read
 *   digits into @p n, from the first digit of @p a, while @p{n >> k} is 0, and
 *   then subtract the number of digits read minus 1 from @p{a->dp}.
 *   @traced_from{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}: If a digit of @p a is left to
 *   read, @p right_shift() shall set @p n to @p{(n * 10U) + a->d[r]}.
 *   @traced_from{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_03}: If no digit of @p a is left to
 *   read, @p right_shift() shall set @p n to @p{n * 10U}.
 *   @traced_from{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_04}: While digits of @p a are left to
 *   read, @p right_shift() shall write @p{n >> k} as the next digit of @p a
 *   from @p{a->d[0]} on, keep only the bits of @p n below bit @p k, and set
 *   @p n to @p{(n * 10U) + a->d[r]}.
 *   @traced_from{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_05}: When all the digits are read,
 *   @p right_shift() shall take @p{n >> k} as the next digit, keep only the
 *   bits of @p n below bit @p k, and set @p n to @p{n * 10U}, while @p n is
 *   not 0.
 *   @traced_from{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_06}: If fewer than @p{a->size} digits
 *   are written, @p right_shift() shall write that digit after them.
 *   @traced_from{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_07}: If @p{a->size} digits are written
 *   and the digit is greater than 0, @p right_shift() shall set @p{a->trunc} to
 *   @p true.
 *   @traced_from{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_08}: If @p{a->size} digits are written
 *   and the digit is 0, @p right_shift() shall leave @p{a->trunc} as it is.
 *   @traced_from{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_09}: @p right_shift() shall then set
 *   @p{a->nd} to the number of digits written and call
 *   @p{__libc_decimal_trim()} once with @p a.
 *   @traced_from{HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 *
 * @design
 * 1. Set @p r to @p{0U}. @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01}
 * 2. Set @p w to @p{0U}. @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_04}
 * 3. Set @p n to @p{0U}. @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01}
 * 4. Set @p mask to @p{((uint64_t)1U << k) - 1U}.
 *    @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_04},
 *    @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_05}
 * 5. While @p{n >> k} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01}
 *    1. If @p r is less than @p{a->nd}:
 *       @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_02}
 *       1. Set @p n to @p{(n * 10U) + a->d[r]}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_03}
 *       1. Set @p n to @p{n * 10U}.
 *    3. Increment @p r.
 * 6. Subtract @p{(int32_t)r - 1} from @p{a->dp}.
 *    @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_01}
 * 7. While @p r is less than @p{a->nd}:
 *    @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_04}
 *    1. Set @p digit to @p{n >> k}.
 *    2. Keep only the bits @p mask of @p n.
 *    3. Set @p{a->d[w]} to @p{(uint8_t)digit}.
 *    4. Increment @p w.
 *    5. Set @p n to @p{(n * 10U) + a->d[r]}.
 *    6. Increment @p r.
 * 8. While @p n is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_05}
 *    1. Set @p digit to @p{n >> k}.
 *    2. Keep only the bits @p mask of @p n.
 *    3. If @p w is less than @p{a->size}:
 *       @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_06}
 *       1. Set @p{a->d[w]} to @p{(uint8_t)digit}.
 *       2. Increment @p w.
 *    4. Otherwise, if @p digit is greater than @p{0U}:
 *       @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_07},
 *       @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_08}
 *       1. Set @p{a->trunc} to @p true.
 *    5. Set @p n to @p{n * 10U}.
 * 9. Set @p{a->nd} to @p w. @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_09}
 * 10. Call @p{__libc_decimal_trim()} with the argument @p a.
 *     @llrref{LLRQ_LIBC_DECIMAL_RIGHT_SHIFT_09}
 *
 * @calls
 * - `__libc_decimal_trim()`
 */
static void right_shift(decimal_t *a, uint32_t k)
{
    size_t r = 0U;
    size_t w = 0U;
    uint64_t n = 0U;
    uint64_t digit;
    uint64_t mask = ((uint64_t) 1U << k) - 1U;

    while ((n >> k) == 0U) {
        if (r < a->nd) {
            n = (n * 10U) + a->d[r];
        } else {
            n = n * 10U;
        }
        r++;
    }
    a->dp -= (int32_t) r - 1;
    while (r < a->nd) {
        digit = n >> k;
        n &= mask;
        a->d[w] = (uint8_t) digit;
        w++;
        n = (n * 10U) + a->d[r];
        r++;
    }
    while (n > 0U) {
        digit = n >> k;
        n &= mask;
        if (w < a->size) {
            a->d[w] = (uint8_t) digit;
            w++;
        } else if (digit > 0U) {
            a->trunc = true;
        } else {
            /* A zero dropped: the value is the same. */
        }
        n = n * 10U;
    }
    a->nd = w;
    __libc_decimal_trim(a);
}

/**
 * @funcname move_to_front
 *
 * @description
 * Makes the digits from @p{a->d[start]} to @p{a->d[end - 1U]} the digits of a
 * decimal number, moved to its first digits: the first @p{a->size} of them are
 * kept, @p{a->trunc} being set if one of the others is not 0, and the zeros at
 * the end are dropped. It ends a left shift.
 *
 * @params
 * @table
 * @row{a, decimal_t *, [in,out] The decimal number.}
 * @row{start, size_t, [in] The index of the first digit.}
 * @row{end, size_t, [in] The index after the last digit, at most
 *   @p{a->size + DECIMAL_SHIFT_DIGITS}.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of a digit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01}: If @p end minus @p start is at
 *   most @p{a->size}, @p move_to_front() shall make the digits from
 *   @p{a->d[start]} to @p{a->d[end - 1U]}, without the zeros at their end, the
 *   digits of @p a, leaving @p{a->trunc} as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01,
 *     LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02, LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_04,
 *     LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_05}
 * - @hlrid{HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02}: If @p end minus @p start is
 *   greater than @p{a->size}, @p move_to_front() shall make the first
 *   @p{a->size} of those digits, without the zeros at their end, the digits of
 *   @p a, and set @p{a->trunc} to @p true if one of the others is not 0,
 *   leaving it as it is if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01,
 *     LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02, LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_03,
 *     LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_04, LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01}: @p move_to_front() shall copy
 *   @p{a->d[i]} to @p{a->d[i - start]} for each @p i from @p start to
 *   @p{end - 1U}, in increasing order, and set @p{a->nd} to @p{end - start}.
 *   @traced_from{HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01,
 *     HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02}: @p move_to_front() shall then
 *   test each digit from @p{a->d[a->size]} to @p{a->d[a->nd - 1U]}.
 *   @traced_from{HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01,
 *     HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_03}: If and only if a digit tested
 *   is not 0, @p move_to_front() shall set @p{a->trunc} to @p true.
 *   @traced_from{HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_04}: If and only if @p{a->nd} is
 *   greater than @p{a->size}, @p move_to_front() shall set @p{a->nd} to
 *   @p{a->size}.
 *   @traced_from{HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01,
 *     HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_05}: @p move_to_front() shall then
 *   call @p{__libc_decimal_trim()} once with @p a.
 *   @traced_from{HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01,
 *     HLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02}
 *
 * @design
 * 1. Set @p i to @p start; then while @p i is less than @p end, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01}
 *    1. Set @p{a->d[i - start]} to @p{a->d[i]}.
 * 2. Set @p{a->nd} to @p{end - start}.
 *    @llrref{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_01}
 * 3. Set @p i to @p{a->size}; then while @p i is less than @p{a->nd}, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_02}
 *    1. If @p{a->d[i]} is not equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_03}
 *       1. Set @p{a->trunc} to @p true.
 * 4. If @p{a->nd} is greater than @p{a->size}:
 *    @llrref{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_04}
 *    1. Set @p{a->nd} to @p{a->size}.
 * 5. Call @p{__libc_decimal_trim()} with the argument @p a.
 *    @llrref{LLRQ_LIBC_DECIMAL_MOVE_TO_FRONT_05}
 *
 * @calls
 * - `__libc_decimal_trim()`
 */
static void move_to_front(decimal_t *a, size_t start, size_t end)
{
    size_t i;

    for (i = start; i < end; i++) {
        a->d[i - start] = a->d[i];
    }
    a->nd = end - start;
    for (i = a->size; i < a->nd; i++) {
        if (a->d[i] != 0U) {
            a->trunc = true;
        }
    }
    if (a->nd > a->size) {
        a->nd = a->size;
    }
    __libc_decimal_trim(a);
}

/**
 * @funcname left_shift
 *
 * @description
 * Multiplies a decimal number that is not 0 by 2 to the power k, from its last
 * digit back: the digits of the product are written from
 * @p{a->d[a->nd + DECIMAL_SHIFT_DIGITS - 1U]} down, then moved to the first
 * digits by @p move_to_front(), which keeps the first @p{a->size} of them.
 *
 * @params
 * @table
 * @row{a, decimal_t *, [in,out] The decimal number, not 0.}
 * @row{k, uint32_t, [in] The number of bits, 1 to @p{DECIMAL_SHIFT_MAX}.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{r, size_t, The index of the next digit read}
 * @row{w, size_t, The index of the last digit written}
 * @row{end, size_t, The index after the last digit written}
 * @row{added, size_t, The number of digits that the product has more than the
 *   number}
 * @row{n, uint64_t, The digit shifted and the carry}
 * @row{quo, uint64_t, @p n divided by 10}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL_LEFT_SHIFT_01}: If @p a is not 0, @p k is from 1
 *   to @p{DECIMAL_SHIFT_MAX} and the product of @p a by 2 to the power @p k has
 *   at most @p{a->size} significant digits, @p left_shift() shall set @p a to
 *   that product, leaving @p{a->trunc} as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_01,
 *     LLRQ_LIBC_DECIMAL_LEFT_SHIFT_02, LLRQ_LIBC_DECIMAL_LEFT_SHIFT_03,
 *     LLRQ_LIBC_DECIMAL_LEFT_SHIFT_04}
 * - @hlrid{HLRQ_LIBC_DECIMAL_LEFT_SHIFT_02}: If @p a is not 0, @p k is from 1
 *   to @p{DECIMAL_SHIFT_MAX} and that product has more than @p{a->size}
 *   significant digits, @p left_shift() shall set @p a to its first @p{a->size}
 *   significant digits, and set @p{a->trunc} to @p true if one of the others is
 *   not 0, leaving it as it is if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_01,
 *     LLRQ_LIBC_DECIMAL_LEFT_SHIFT_02, LLRQ_LIBC_DECIMAL_LEFT_SHIFT_03,
 *     LLRQ_LIBC_DECIMAL_LEFT_SHIFT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_01}: @p left_shift() shall read the
 *   digits of @p a from the last to the first, and for each add the digit times
 *   2 to the power @p k to @p n, write the remainder of @p n by 10 before the
 *   digits written, from @p{a->d[a->nd + DECIMAL_SHIFT_DIGITS - 1U]} down, and
 *   set @p n to its quotient by 10.
 *   @traced_from{HLRQ_LIBC_DECIMAL_LEFT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_LEFT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_02}: @p left_shift() shall then, while
 *   @p n is not 0, write the remainder of @p n by 10 before the digits written
 *   and set @p n to its quotient by 10.
 *   @traced_from{HLRQ_LIBC_DECIMAL_LEFT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_LEFT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_03}: @p left_shift() shall add the
 *   number of digits written minus @p{a->nd} to @p{a->dp}.
 *   @traced_from{HLRQ_LIBC_DECIMAL_LEFT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_LEFT_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_04}: @p left_shift() shall then call
 *   @p move_to_front() once with @p a, the index of the first digit written and
 *   the index after the last.
 *   @traced_from{HLRQ_LIBC_DECIMAL_LEFT_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL_LEFT_SHIFT_02}
 *
 * @design
 * 1. Set @p r to @p{a->nd}. @llrref{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_01}
 * 2. Set @p w to @p{a->nd + DECIMAL_SHIFT_DIGITS}.
 *    @llrref{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_01}
 * 3. Set @p end to @p w. @llrref{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_04}
 * 4. Set @p n to @p{0U}. @llrref{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_01}
 * 5. While @p r is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_01}
 *    1. Decrement @p r.
 *    2. Decrement @p w.
 *    3. Add @p{(uint64_t)a->d[r] << k} to @p n.
 *    4. Set @p quo to @p{n / 10U}.
 *    5. Set @p{a->d[w]} to @p{(uint8_t)(n - (10U * quo))}.
 *    6. Set @p n to @p quo.
 * 6. While @p n is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_02}
 *    1. Decrement @p w.
 *    2. Set @p quo to @p{n / 10U}.
 *    3. Set @p{a->d[w]} to @p{(uint8_t)(n - (10U * quo))}.
 *    4. Set @p n to @p quo.
 * 7. Set @p added to @p{DECIMAL_SHIFT_DIGITS - w}.
 *    @llrref{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_03}
 * 8. Add @p{(int32_t)added} to @p{a->dp}.
 *    @llrref{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_03}
 * 9. Call @p move_to_front() with the arguments @p a, @p w and @p end.
 *    @llrref{LLRQ_LIBC_DECIMAL_LEFT_SHIFT_04}
 *
 * @calls
 * - move_to_front()
 */
static void left_shift(decimal_t *a, uint32_t k)
{
    size_t r = a->nd;
    size_t w = a->nd + DECIMAL_SHIFT_DIGITS;
    size_t end = w;
    size_t added;
    uint64_t n = 0U;
    uint64_t quo;

    while (r > 0U) {
        r--;
        w--;
        n += (uint64_t) a->d[r] << k;
        quo = n / 10U;
        a->d[w] = (uint8_t) (n - (10U * quo));
        n = quo;
    }
    while (n > 0U) {
        w--;
        quo = n / 10U;
        a->d[w] = (uint8_t) (n - (10U * quo));
        n = quo;
    }
    added = DECIMAL_SHIFT_DIGITS - w;
    a->dp += (int32_t) added;
    move_to_front(a, w, end);
}

/**
 * @funcname __libc_decimal_shift
 *
 * @description
 * Multiplies a decimal number by 2 to the power k, or divides it by 2 to the
 * power -k if k is less than 0, in steps of at most @p{DECIMAL_SHIFT_MAX} bits,
 * keeping the first @p{a->size} significant digits: the scaling with which the
 * conversions between decimal digits and the floating types move a number into
 * a range. A number 0 stays 0.
 *
 * @params
 * @table
 * @row{a, decimal_t *, [in,out] The decimal number.}
 * @row{k, int32_t, [in] The power of 2.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{rest, int32_t, The part of the shift not done yet}
 * @row{count, int32_t, The number of bits of the last right shift}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_01}: If @p a is 0,
 *   @p{__libc_decimal_shift()} shall leave it as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_01}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_02}: If @p a is not 0 and
 *   @p k is greater than 0, @p{__libc_decimal_shift()} shall set @p a to the
 *   first @p{a->size} significant digits of its value times 2 to the power
 *   @p k, and set @p{a->trunc} to @p true if one of the digits after them is
 *   not 0, leaving it as it is if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_02,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_04}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_03}: If @p a is not 0 and
 *   @p k is less than 0, @p{__libc_decimal_shift()} shall set @p a to the first
 *   @p{a->size} significant digits of its value divided by 2 to the power
 *   @p{-k}, and set @p{a->trunc} to @p true if one of the digits after them is
 *   not 0, leaving it as it is if not.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_03,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_05}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_04}: If @p k is 0,
 *   @p{__libc_decimal_shift()} shall leave @p a as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_01}: If and only if @p{a->nd}
 *   is greater than 0, @p{__libc_decimal_shift()} shall shift @p a.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_02,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_03,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_04}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_02}: While @p rest is greater
 *   than @p{DECIMAL_SHIFT_MAX}, @p{__libc_decimal_shift()} shall call
 *   @p left_shift() with @p a and @p{DECIMAL_SHIFT_MAX}, and subtract
 *   @p{DECIMAL_SHIFT_MAX} from @p rest, which starts at @p k.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_03}: While @p rest is less
 *   than @p{-DECIMAL_SHIFT_MAX}, @p{__libc_decimal_shift()} shall call
 *   @p right_shift() with @p a and @p{DECIMAL_SHIFT_MAX}, and add
 *   @p{DECIMAL_SHIFT_MAX} to @p rest.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_03}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_04}: If @p rest is then
 *   greater than 0, @p{__libc_decimal_shift()} shall call @p left_shift() once
 *   with @p a and @p rest.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_05}: If @p rest is then less
 *   than 0, @p{__libc_decimal_shift()} shall call @p right_shift() once with
 *   @p a and @p{-rest}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_03}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_06}: If @p rest is then 0,
 *   @p{__libc_decimal_shift()} shall make no other call.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_04}
 *
 * @design
 * 1. Set @p rest to @p k. @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_02},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_03},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_04},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_05}
 * 2. If @p{a->nd} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_01}
 *    1. While @p rest is greater than @p{(int32_t)DECIMAL_SHIFT_MAX}:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_02}
 *       1. Call @p left_shift() with the arguments @p a and
 *          @p{DECIMAL_SHIFT_MAX}.
 *       2. Subtract @p{(int32_t)DECIMAL_SHIFT_MAX} from @p rest.
 *    2. While @p rest is less than @p{-(int32_t)DECIMAL_SHIFT_MAX}:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_03}
 *       1. Call @p right_shift() with the arguments @p a and
 *          @p{DECIMAL_SHIFT_MAX}.
 *       2. Add @p{(int32_t)DECIMAL_SHIFT_MAX} to @p rest.
 *    3. If @p rest is greater than @p 0:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_04}
 *       1. Call @p left_shift() with the arguments @p a and @p{(uint32_t)rest}.
 *    4. Otherwise, if @p rest is less than @p 0:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_05},
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_SHIFT_06}
 *       1. Set @p count to @p{-rest}.
 *       2. Call @p right_shift() with the arguments @p a and
 *          @p{(uint32_t)count}.
 *
 * @calls
 * - left_shift()
 * - right_shift()
 */
void __libc_decimal_shift(decimal_t *a, int32_t k)
{
    int32_t rest = k;
    int32_t count;

    if (a->nd > 0U) {
        while (rest > (int32_t) DECIMAL_SHIFT_MAX) {
            left_shift(a, DECIMAL_SHIFT_MAX);
            rest -= (int32_t) DECIMAL_SHIFT_MAX;
        }
        while (rest < -(int32_t) DECIMAL_SHIFT_MAX) {
            right_shift(a, DECIMAL_SHIFT_MAX);
            rest += (int32_t) DECIMAL_SHIFT_MAX;
        }
        if (rest > 0) {
            left_shift(a, (uint32_t) rest);
        } else if (rest < 0) {
            count = -rest;
            right_shift(a, (uint32_t) count);
        } else {
            /* No shift: the number is the same. */
        }
    }
}

/**
 * @funcname mul10_add
 *
 * @description
 * Multiplies a 128-bit integer, in two halves of 64 bits, by 10 and adds a
 * digit: a step of the conversion of decimal digits to an integer.
 *
 * @params
 * @table
 * @row{hi, uint64_t *, [in,out] Bits 64 to 127 of the integer.}
 * @row{lo, uint64_t *, [in,out] Bits 0 to 63 of the integer.}
 * @row{digit, uint64_t, [in] The digit, 0 to 9.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{eight, uint64_t, The low half times 8, modulo 2 to the power 64}
 * @row{two, uint64_t, The low half times 2, modulo 2 to the power 64}
 * @row{carry, uint64_t, The carry into the high half}
 * @row{sum, uint64_t, @p eight plus @p two, modulo 2 to the power 64}
 * @row{result, uint64_t, @p sum plus @p digit, modulo 2 to the power 64}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL_MUL10_ADD_01}: If the integer @p{*hi} times 2 to
 *   the power 64 plus @p{*lo}, times 10, plus @p digit, is less than 2 to the
 *   power 128, @p mul10_add() shall store it in @p{*hi} (bits 64 to 127) and
 *   @p{*lo} (bits 0 to 63).
 *   @traced_from{SRQ_LIBC_STDLIB_012}
 *   @traces_to{LLRQ_LIBC_DECIMAL_MUL10_ADD_01, LLRQ_LIBC_DECIMAL_MUL10_ADD_02,
 *     LLRQ_LIBC_DECIMAL_MUL10_ADD_03, LLRQ_LIBC_DECIMAL_MUL10_ADD_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL_MUL10_ADD_01}: @p mul10_add() shall take
 *   @p{(*lo >> 61) + (*lo >> 63)} as the carry and @p{(*lo << 3) + (*lo << 1)},
 *   modulo 2 to the power 64, as the sum.
 *   @traced_from{HLRQ_LIBC_DECIMAL_MUL10_ADD_01}
 * - @llrid{LLRQ_LIBC_DECIMAL_MUL10_ADD_02}: If and only if the sum is less than
 *   @p{*lo << 3}, @p mul10_add() shall increment the carry.
 *   @traced_from{HLRQ_LIBC_DECIMAL_MUL10_ADD_01}
 * - @llrid{LLRQ_LIBC_DECIMAL_MUL10_ADD_03}: If and only if the sum plus
 *   @p digit, modulo 2 to the power 64, is less than the sum, @p mul10_add()
 *   shall increment the carry.
 *   @traced_from{HLRQ_LIBC_DECIMAL_MUL10_ADD_01}
 * - @llrid{LLRQ_LIBC_DECIMAL_MUL10_ADD_04}: @p mul10_add() shall store
 *   @p{*hi * 10U} plus the carry in @p{*hi}, and the sum plus @p digit, modulo
 *   2 to the power 64, in @p{*lo}.
 *   @traced_from{HLRQ_LIBC_DECIMAL_MUL10_ADD_01}
 *
 * @design
 * 1. Set @p eight to @p{*lo << 3}. @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_01}
 * 2. Set @p two to @p{*lo << 1}. @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_01}
 * 3. Set @p carry to @p{(*lo >> 61) + (*lo >> 63)}.
 *    @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_01}
 * 4. Set @p sum to @p{eight + two}. @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_01}
 * 5. If @p sum is less than @p eight: @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_02}
 *    1. Increment @p carry.
 * 6. Set @p result to @p{sum + digit}. @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_03},
 *    @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_04}
 * 7. If @p result is less than @p sum: @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_03}
 *    1. Increment @p carry.
 * 8. Set @p{*hi} to @p{(*hi * 10U) + carry}.
 *    @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_04}
 * 9. Set @p{*lo} to @p result. @llrref{LLRQ_LIBC_DECIMAL_MUL10_ADD_04}
 *
 * @calls
 * None.
 */
static void mul10_add(uint64_t *hi, uint64_t *lo, uint64_t digit)
{
    uint64_t eight = *lo << 3;
    uint64_t two = *lo << 1;
    uint64_t carry = (*lo >> 61) + (*lo >> 63);
    uint64_t sum = eight + two;
    uint64_t result;

    if (sum < eight) {
        carry++;
    }
    result = sum + digit;
    if (result < sum) {
        carry++;
    }
    *hi = (*hi * 10U) + carry;
    *lo = result;
}

/**
 * @funcname round_up
 *
 * @description
 * Tells whether a decimal number cut after its first nd digits is rounded up,
 * to one unit more of the last digit kept, by the rule @p{a->rounding}: away
 * from zero when a digit after them is not 0 or @p{a->trunc} is set; to
 * nearest, ties to even, when the digits after them make more than half a unit
 * of the last one kept, or exactly half of it (a single 5) with @p{a->trunc}
 * set, which makes the number a little greater, or with the last digit kept
 * odd; never toward zero. An nd of 0 or less keeps no digit: the unit of the
 * last digit kept is then 10 to the power @p{a->dp - nd}.
 *
 * @params
 * @table
 * @row{a, const decimal_t *, [in] The decimal number.}
 * @row{nd, int64_t, [in] The number of digits kept, maybe 0 or less.}
 * @endtable
 *
 * @return true if the number is rounded up, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{up, bool, The result}
 * @row{n, size_t, The number of digits kept, as an index}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL_ROUND_UP_01}: If @p{a->rounding} is
 *   @p{ROUNDING_NEAREST}, @p nd is from 0 to @p{a->nd} minus 1, and the digits
 *   of @p a after its first @p nd make more than half a unit of the last digit
 *   kept, or exactly half of it with @p{a->trunc} true or with the last digit
 *   kept odd, @p round_up() shall return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_STDIO_001,
 *     SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL_ROUND_UP_02, LLRQ_LIBC_DECIMAL_ROUND_UP_03,
 *     LLRQ_LIBC_DECIMAL_ROUND_UP_05}
 * - @hlrid{HLRQ_LIBC_DECIMAL_ROUND_UP_02}: If @p{a->rounding} is
 *   @p{ROUNDING_NEAREST}, and @p nd is less than 0, or not less than
 *   @p{a->nd}, or the digits of @p a after its first @p nd make less than half
 *   a unit of the last digit kept, or exactly half of it with @p{a->trunc}
 *   false and the last digit kept even or with @p nd 0, @p round_up() shall
 *   return @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029, SRQ_LIBC_STDIO_001,
 *     SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL_ROUND_UP_01, LLRQ_LIBC_DECIMAL_ROUND_UP_04,
 *     LLRQ_LIBC_DECIMAL_ROUND_UP_06}
 * - @hlrid{HLRQ_LIBC_DECIMAL_ROUND_UP_03}: If @p{a->rounding} is
 *   @p{ROUNDING_AWAY}, and @p a is not 0 with @p nd less than @p{a->nd}, or
 *   @p{a->trunc} is true, @p round_up() shall return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_029, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL_ROUND_UP_07}
 * - @hlrid{HLRQ_LIBC_DECIMAL_ROUND_UP_04}: If @p{a->rounding} is
 *   @p{ROUNDING_AWAY}, @p{a->trunc} is false, and @p a is 0 or @p nd is not
 *   less than @p{a->nd}, @p round_up() shall return @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_029, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL_ROUND_UP_08}
 * - @hlrid{HLRQ_LIBC_DECIMAL_ROUND_UP_05}: If @p{a->rounding} is
 *   @p{ROUNDING_TOWARD_ZERO}, @p round_up() shall return @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_029, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL_ROUND_UP_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL_ROUND_UP_01}: If @p{a->rounding} is
 *   @p{ROUNDING_TOWARD_ZERO}, or is @p{ROUNDING_NEAREST} with @p nd less than 0
 *   or greater than or equal to @p{a->nd}, @p round_up() shall return
 *   @p false.
 *   @traced_from{HLRQ_LIBC_DECIMAL_ROUND_UP_02, HLRQ_LIBC_DECIMAL_ROUND_UP_05}
 * - @llrid{LLRQ_LIBC_DECIMAL_ROUND_UP_02}: If @p{a->rounding} is
 *   @p{ROUNDING_NEAREST}, @p nd is from 0 to @p{a->nd} minus 1, @p{a->d[nd]}
 *   is @p{DECIMAL_HALF_DIGIT}, @p nd plus 1 is @p{a->nd} and @p{a->trunc} is
 *   @p true, @p round_up() shall return @p true.
 *   @traced_from{HLRQ_LIBC_DECIMAL_ROUND_UP_01}
 * - @llrid{LLRQ_LIBC_DECIMAL_ROUND_UP_03}: If @p{a->rounding} is
 *   @p{ROUNDING_NEAREST}, @p nd is from 0 to @p{a->nd} minus 1, @p{a->d[nd]}
 *   is @p{DECIMAL_HALF_DIGIT}, @p nd plus 1 is @p{a->nd}, @p{a->trunc} is
 *   @p false, @p nd is greater than 0 and @p{a->d[nd - 1U]} is odd,
 *   @p round_up() shall return @p true.
 *   @traced_from{HLRQ_LIBC_DECIMAL_ROUND_UP_01}
 * - @llrid{LLRQ_LIBC_DECIMAL_ROUND_UP_04}: If @p{a->rounding} is
 *   @p{ROUNDING_NEAREST}, @p nd is from 0 to @p{a->nd} minus 1, @p{a->d[nd]}
 *   is @p{DECIMAL_HALF_DIGIT}, @p nd plus 1 is @p{a->nd}, @p{a->trunc} is
 *   @p false, and @p nd is 0 or @p{a->d[nd - 1U]} is even, @p round_up() shall
 *   return @p false.
 *   @traced_from{HLRQ_LIBC_DECIMAL_ROUND_UP_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_ROUND_UP_05}: If @p{a->rounding} is
 *   @p{ROUNDING_NEAREST}, @p nd is from 0 to @p{a->nd} minus 1, and
 *   @p{a->d[nd]} is greater than @p{DECIMAL_HALF_DIGIT}, or is
 *   @p{DECIMAL_HALF_DIGIT} with @p nd plus 1 less than @p{a->nd}, @p round_up()
 *   shall return @p true.
 *   @traced_from{HLRQ_LIBC_DECIMAL_ROUND_UP_01}
 * - @llrid{LLRQ_LIBC_DECIMAL_ROUND_UP_06}: If @p{a->rounding} is
 *   @p{ROUNDING_NEAREST}, @p nd is from 0 to @p{a->nd} minus 1, and
 *   @p{a->d[nd]} is less than @p{DECIMAL_HALF_DIGIT}, @p round_up() shall
 *   return @p false.
 *   @traced_from{HLRQ_LIBC_DECIMAL_ROUND_UP_02}
 * - @llrid{LLRQ_LIBC_DECIMAL_ROUND_UP_07}: If @p{a->rounding} is
 *   @p{ROUNDING_AWAY}, and @p{a->nd} is greater than 0 with @p nd less than
 *   @p{a->nd}, or @p{a->trunc} is @p true, @p round_up() shall return
 *   @p true.
 *   @traced_from{HLRQ_LIBC_DECIMAL_ROUND_UP_03}
 * - @llrid{LLRQ_LIBC_DECIMAL_ROUND_UP_08}: If @p{a->rounding} is
 *   @p{ROUNDING_AWAY}, @p{a->trunc} is @p false, and @p{a->nd} is 0 or @p nd
 *   is greater than or equal to @p{a->nd}, @p round_up() shall return
 *   @p false.
 *   @traced_from{HLRQ_LIBC_DECIMAL_ROUND_UP_04}
 *
 * @design
 * 1. Set @p up to @p false. @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_01}
 * 2. If @p{a->rounding} is equal to @p{ROUNDING_AWAY}:
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_07},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_08}
 *    1. Set @p up to
 *       @p{((a->nd > 0U) && (nd < (int64_t)a->nd)) || a->trunc}.
 * 3. Otherwise, if @p{a->rounding} is equal to @p{ROUNDING_NEAREST}, @p nd is
 *    greater than or equal to @p 0 and @p nd is less than @p{(int64_t)a->nd}:
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_02},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_03},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_04},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_05},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_06}
 *    1. Set @p n to @p{(size_t)nd}.
 *    2. If @p{a->d[n]} is equal to @p{DECIMAL_HALF_DIGIT} and @p{n + 1U} is
 *       equal to @p{a->nd}: @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_02},
 *       @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_03},
 *       @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_04}
 *       1. If @p{a->trunc} is true: @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_02}
 *          1. Set @p up to @p true.
 *       2. Otherwise: @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_03},
 *          @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_04}
 *          1. Set @p up to @p{(n > 0U) && ((a->d[n - 1U] & 1U) == 1U)}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_05},
 *       @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_06}
 *       1. Set @p up to @p{a->d[n] >= DECIMAL_HALF_DIGIT}.
 * 4. Return @p up. @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_01},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_02},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_03},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_04},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_05},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_06},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_07},
 *    @llrref{LLRQ_LIBC_DECIMAL_ROUND_UP_08}
 *
 * @calls
 * None.
 */
static bool round_up(const decimal_t *a, int64_t nd)
{
    bool up = false;
    size_t n;

    if (a->rounding == ROUNDING_AWAY) {
        up = ((a->nd > 0U) && (nd < (int64_t) a->nd)) || a->trunc;
    } else if ((a->rounding == ROUNDING_NEAREST) && (nd >= 0) &&
               (nd < (int64_t) a->nd)) {
        n = (size_t) nd;
        if ((a->d[n] == DECIMAL_HALF_DIGIT) && ((n + 1U) == a->nd)) {
            if (a->trunc) {
                up = true;
            } else {
                up = (n > 0U) && ((a->d[n - 1U] & 1U) == 1U);
            }
        } else {
            up = a->d[n] >= DECIMAL_HALF_DIGIT;
        }
    } else {
        /* Toward zero, or to nearest with no digit after the first nd. */
    }
    return up;
}

/**
 * @funcname __libc_decimal_rounded_integer
 *
 * @description
 * Rounds a decimal number to an integer by the rule @p{a->rounding}, which
 * round_up() applies (a number with @p{a->trunc} set being a little greater
 * than its digits), and stores it as a 128-bit integer in two halves of 64
 * bits.
 *
 * @params
 * @table
 * @row{a, const decimal_t *, [in] The decimal number, less than 2 to the power
 *   128 minus 1.}
 * @row{hi, uint64_t *, [out] Set to bits 64 to 127 of the integer.}
 * @row{lo, uint64_t *, [out] Set to bits 0 to 63 of the integer.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of a digit}
 * @row{point, size_t, The number of digits before the point, 0 if @p{a->dp} is
 *   less than 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01}: If @p a is
 *   less than 2 to the power 128 minus 1, and @p{a->rounding} is
 *   @p{ROUNDING_TOWARD_ZERO}, or is @p{ROUNDING_NEAREST} with the part of @p a
 *   after the point less than half, or exactly half with @p{a->trunc} false
 *   and its integer part even, or is @p{ROUNDING_AWAY} with @p a an integer
 *   and @p{a->trunc} false, @p{__libc_decimal_rounded_integer()} shall store
 *   its integer part in @p{*hi} (bits 64 to 127) and @p{*lo} (bits 0 to 63).
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_03,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_04}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02}: If @p a is
 *   less than 2 to the power 128 minus 1, and @p{a->rounding} is
 *   @p{ROUNDING_NEAREST} with the part of @p a after the point more than half,
 *   or exactly half with @p{a->trunc} true or its integer part odd, or is
 *   @p{ROUNDING_AWAY} with @p a not an integer or @p{a->trunc} true,
 *   @p{__libc_decimal_rounded_integer()} shall store its integer part plus 1 in
 *   @p{*hi} (bits 64 to 127) and @p{*lo} (bits 0 to 63).
 *   @traced_from{SRQ_LIBC_STDLIB_012, SRQ_LIBC_STDLIB_029}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_03,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_04,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01}:
 *   @p{__libc_decimal_rounded_integer()} shall set @p{*hi} and @p{*lo} to 0,
 *   then call @p mul10_add() once for each of the first @p{a->dp} digits of
 *   @p a, none if @p{a->dp} is less than or equal to 0, in order, with @p hi,
 *   @p lo and the digit.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02}: If the index
 *   of the digit is less than @p{a->nd}, @p{__libc_decimal_rounded_integer()}
 *   shall call @p mul10_add() with @p{a->d[i]} as the digit.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_03}: If the index
 *   of the digit is greater than or equal to @p{a->nd},
 *   @p{__libc_decimal_rounded_integer()} shall call @p mul10_add() with 0 as
 *   the digit.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_04}: If and only if
 *   @p round_up() returns @p true for @p a and @p{a->dp},
 *   @p{__libc_decimal_rounded_integer()} shall then increment @p{*lo}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_05}: If and only if
 *   @p{*lo} is then 0, @p{__libc_decimal_rounded_integer()} shall increment
 *   @p{*hi}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02}
 *
 * @design
 * 1. Set @p point to @p{0U}.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01}
 * 2. Set @p{*hi} to @p{0U}.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01}
 * 3. Set @p{*lo} to @p{0U}.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01}
 * 4. If @p{a->dp} is greater than @p 0:
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01}
 *    1. Set @p point to @p{(size_t)a->dp}.
 * 5. Set @p i to @p{0U}; then while @p i is less than @p point, repeat (after
 *    each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_01}
 *    1. If @p i is less than @p{a->nd}:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_02}
 *       1. Call @p mul10_add() with the arguments @p hi, @p lo and @p{a->d[i]}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_03}
 *       1. Call @p mul10_add() with the arguments @p hi, @p lo and @p{0U}.
 * 6. If the result of @p round_up() with the arguments @p a and
 *    @p{(int64_t)a->dp} is true:
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_04}
 *    1. Add @p{1U} to @p{*lo}.
 *    2. If @p{*lo} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDED_INTEGER_05}
 *       1. Add @p{1U} to @p{*hi}.
 *
 * @calls
 * - mul10_add()
 * - round_up()
 */
void __libc_decimal_rounded_integer(const decimal_t *a, uint64_t *hi,
                                    uint64_t *lo)
{
    size_t i;
    size_t point = 0U;

    *hi = 0U;
    *lo = 0U;
    if (a->dp > 0) {
        point = (size_t) a->dp;
    }
    for (i = 0U; i < point; i++) {
        if (i < a->nd) {
            mul10_add(hi, lo, a->d[i]);
        } else {
            mul10_add(hi, lo, 0U);
        }
    }
    if (round_up(a, (int64_t) a->dp)) {
        *lo += 1U;
        if (*lo == 0U) {
            *hi += 1U;
        }
    }
}

/**
 * @funcname div10
 *
 * @description
 * Divides a 128-bit integer, held as four 32-bit parts, by 10.
 *
 * @params
 * @table
 * @row{limbs, uint32_t *, [in,out] The integer, its most significant 32 bits
 *   first; then the quotient.}
 * @endtable
 *
 * @return The remainder, 0 to 9.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{rest, uint64_t, The remainder so far}
 * @row{part, uint64_t, The remainder and the next part}
 * @row{i, uint32_t, The index of a part}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL_DIV10_01}: @p div10() shall replace the integer
 *   that @p{limbs[0]} to @p{limbs[3]} hold, @p{limbs[0]} its most significant
 *   32 bits, by its quotient by 10, and return the remainder.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL_DIV10_01, LLRQ_LIBC_DECIMAL_DIV10_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL_DIV10_01}: For each @p i from 0 to 3, @p div10()
 *   shall set @p{limbs[i]} to the quotient by 10 of the remainder so far
 *   shifted left by 32 bits plus @p{limbs[i]}, and the remainder so far to the
 *   remainder of that division, starting from 0.
 *   @traced_from{HLRQ_LIBC_DECIMAL_DIV10_01}
 * - @llrid{LLRQ_LIBC_DECIMAL_DIV10_02}: @p div10() shall return the last
 *   remainder.
 *   @traced_from{HLRQ_LIBC_DECIMAL_DIV10_01}
 *
 * @design
 * 1. Set @p rest to @p{0U}. @llrref{LLRQ_LIBC_DECIMAL_DIV10_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{4U}, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_LIBC_DECIMAL_DIV10_01}
 *    1. Set @p part to @p{(rest << 32) | limbs[i]}.
 *    2. Set @p{limbs[i]} to @p{(uint32_t)(part / 10U)}.
 *    3. Set @p rest to @p{part % 10U}.
 * 3. Return @p{(uint32_t)rest}. @llrref{LLRQ_LIBC_DECIMAL_DIV10_02}
 *
 * @calls
 * None.
 */
static uint32_t div10(uint32_t *limbs)
{
    uint64_t rest = 0U;
    uint64_t part;
    uint32_t i;

    for (i = 0U; i < 4U; i++) {
        part = (rest << 32) | limbs[i];
        limbs[i] = (uint32_t) (part / 10U);
        rest = part % 10U;
    }
    return (uint32_t) rest;
}

/**
 * @funcname __libc_decimal_assign
 *
 * @description
 * Makes a decimal number of a 128-bit integer: the significand of a floating
 * value, which @p{__libc_decimal_shift()} then multiplies by its power of 2.
 *
 * @params
 * @table
 * @row{a, decimal_t *, [out] The decimal number; its digits and their number
 *   are set.}
 * @row{hi, uint64_t, [in] Bits 64 to 127 of the integer.}
 * @row{lo, uint64_t, [in] Bits 0 to 63 of it.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{limbs, uint32_t[4], The integer, then its quotients by 10, the most
 *   significant 32 bits first}
 * @row{reversed, uint8_t[DECIMAL_INTEGER_DIGITS], Its digits, the least
 *   significant first}
 * @row{n, size_t, The number of digits}
 * @row{i, size_t, The index of a digit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01}:
 *   @p{__libc_decimal_assign()} shall set @p a to the decimal number of the
 *   integer @p{hi * 2^64 + lo}: its digits without the zeros at their end, its
 *   point after its last digit (@p{a->dp} the number of its digits),
 *   @p{a->trunc} @p false, and no digit and the point 0 for 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_02,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01}:
 *   @p{__libc_decimal_assign()} shall set @p{limbs[0]} to @p{limbs[3]} to bits
 *   96 to 127, 64 to 95, 32 to 63 and 0 to 31 of the integer.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_02}: While one of
 *   @p{limbs[0]} to @p{limbs[3]} is not 0, @p{__libc_decimal_assign()} shall
 *   call @p div10() once with @p limbs and store its result as the next digit
 *   of @p reversed.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_03}:
 *   @p{__libc_decimal_assign()} shall then copy the digits of @p reversed to
 *   @p{a->d}, the most significant first, set @p{a->nd} and @p{a->dp} to their
 *   number and @p{a->trunc} to @p false, and call @p{__libc_decimal_trim()}
 *   once with @p a.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01}
 *
 * @design
 * 1. Set @p n to @p{0U}. @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_02}
 * 2. Set @p{limbs[0]} to @p{(uint32_t)(hi >> 32)}.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01}
 * 3. Set @p{limbs[1]} to @p{(uint32_t)hi}.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01}
 * 4. Set @p{limbs[2]} to @p{(uint32_t)(lo >> 32)}.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01}
 * 5. Set @p{limbs[3]} to @p{(uint32_t)lo}.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_01}
 * 6. While @p{(limbs[0] | limbs[1] | limbs[2] | limbs[3])} is not equal to
 *    @p{0U}: @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_02}
 *    1. Call @p div10() with the argument @p limbs, and store the result, as
 *       @p{uint8_t}, in @p{reversed[n]}.
 *    2. Increment @p n.
 * 7. Set @p i to @p{0U}; then while @p i is less than @p n, repeat (after each
 *    pass: increment @p i): @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_03}
 *    1. Set @p{a->d[i]} to @p{reversed[n - 1U - i]}.
 * 8. Set @p{a->nd} to @p n. @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_03}
 * 9. Set @p{a->dp} to @p{(int32_t)n}.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_03}
 * 10. Set @p{a->trunc} to @p false.
 *     @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_03}
 * 11. Call @p{__libc_decimal_trim()} with the argument @p a.
 *     @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ASSIGN_03}
 *
 * @calls
 * - div10()
 * - `__libc_decimal_trim()`
 */
void __libc_decimal_assign(decimal_t *a, uint64_t hi, uint64_t lo)
{
    uint32_t limbs[4];
    uint8_t reversed[DECIMAL_INTEGER_DIGITS];
    size_t n = 0U;
    size_t i;

    limbs[0] = (uint32_t) (hi >> 32);
    limbs[1] = (uint32_t) hi;
    limbs[2] = (uint32_t) (lo >> 32);
    limbs[3] = (uint32_t) lo;
    while ((limbs[0] | limbs[1] | limbs[2] | limbs[3]) != 0U) {
        reversed[n] = (uint8_t) div10(limbs);
        n++;
    }
    for (i = 0U; i < n; i++) {
        a->d[i] = reversed[n - 1U - i];
    }
    a->nd = n;
    a->dp = (int32_t) n;
    a->trunc = false;
    __libc_decimal_trim(a);
}

/**
 * @funcname __libc_decimal_round
 *
 * @description
 * Rounds a decimal number to its first nd significant digits by the rule
 * @p{a->rounding}, which round_up() applies: to nearest, and of two equally
 * near to the one whose last digit is even, toward zero or away from zero; the
 * rounding of the conversions @p{%%e}, @p{%%f} and @p{%%g} of printf(), whose
 * numbers are exact (@p{a->trunc} false). An nd of 0 or less keeps no digit:
 * the number becomes 0, or one unit of the digit at nd, 10 to the power
 * @p{a->dp - nd}.
 *
 * @params
 * @table
 * @row{a, decimal_t *, [in,out] The decimal number.}
 * @row{nd, int64_t, [in] The number of digits kept, maybe not less than
 *   @p{a->nd}, or 0 or less; @p{a->dp} or more if it is less than 0.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The number of digits kept, 0 if @p nd is 0 or less, then
 *   the number of digits before the one increased}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01}: If @p nd is from 1 to
 *   @p{a->nd} minus 1, and @p{a->rounding} is @p{ROUNDING_AWAY}, or is
 *   @p{ROUNDING_NEAREST} with the digits after the first @p nd more than half a
 *   unit of the last one kept, or exactly half of it with @p{a->trunc} @p true
 *   or the last digit kept odd, @p{__libc_decimal_round()} shall set @p a to
 *   its first @p nd digits increased by one unit of the last: the digits 9 at
 *   their end dropped and the digit before them incremented, or the single
 *   digit 1 with @p{a->dp} increased by 1 if all of them are 9.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_02,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_02}: If @p nd is from 1 to
 *   @p{a->nd} minus 1, and @p{a->rounding} is @p{ROUNDING_TOWARD_ZERO}, or is
 *   @p{ROUNDING_NEAREST} with the digits after the first @p nd less than half a
 *   unit of the last one kept, or exactly half with @p{a->trunc} @p false and
 *   the last digit kept even, @p{__libc_decimal_round()} shall set @p a to its
 *   first @p nd digits without the zeros at their end.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_05}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03}: If @p nd is not less
 *   than @p{a->nd}, or @p a is 0, @p{__libc_decimal_round()} shall leave @p a
 *   as it is.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_05,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_06}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04}: If @p nd is 0 or less,
 *   @p a is not 0, and @p{a->rounding} is @p{ROUNDING_AWAY}, or is
 *   @p{ROUNDING_NEAREST} with @p nd 0 and the first digit of @p a greater than
 *   5, or 5 with other digits after it or @p{a->trunc} @p true,
 *   @p{__libc_decimal_round()} shall set @p a to the single digit 1, with
 *   @p{a->dp} increased by 1 minus @p nd.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_02,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_07}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_05}: If @p nd is 0 or less,
 *   @p a is not 0, and @p{a->rounding} is @p{ROUNDING_TOWARD_ZERO}, or is
 *   @p{ROUNDING_NEAREST} with @p nd less than 0, or with @p nd 0 and the first
 *   digit of @p a less than 5, or a single 5 with @p{a->trunc} @p false,
 *   @p{__libc_decimal_round()} shall set @p a to 0, without digits and with
 *   @p{a->dp} 0.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01}: If @p nd is less than
 *   @p{a->nd}, @p{__libc_decimal_round()} shall call @p round_up() once with
 *   @p a and @p nd, and take @p nd as the number of digits kept if it is
 *   greater than 0, and 0 if not.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_02,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_05}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_02}: If @p round_up() returns
 *   @p true, @p{__libc_decimal_round()} shall go down from the number of
 *   digits kept while the digit before is @p{DECIMAL_DIGIT_MAX}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03}: If @p round_up() returns
 *   @p true and no digit is left before that place (all the digits kept are
 *   @p{DECIMAL_DIGIT_MAX}, or none is kept), @p{__libc_decimal_round()} shall
 *   set @p{a->d[0]} to 1 and @p{a->nd} to 1, and increment @p{a->dp}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04}: If @p round_up() returns
 *   @p true and a digit is left before that place, @p{__libc_decimal_round()}
 *   shall increment the last such digit, at index @p i minus 1, and set
 *   @p{a->nd} to @p i.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_05}: If @p round_up() returns
 *   @p false, @p{__libc_decimal_round()} shall set @p{a->nd} to the number of
 *   digits kept and call @p{__libc_decimal_trim()} once with @p a.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_02,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_05}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_06}: If @p nd is greater than
 *   or equal to @p{a->nd}, @p{__libc_decimal_round()} shall leave @p a as it
 *   is.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_07}: If and only if
 *   @p round_up() returns @p true, no digit is left before that place, and
 *   @p nd is less than 0, @p{__libc_decimal_round()} shall first subtract
 *   @p nd from @p{a->dp}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01}
 * 2. If @p nd is less than @p{(int64_t)a->nd}:
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_02},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_05},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_06},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_07}
 *    1. If @p nd is greater than @p 0:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01}
 *       1. Set @p i to @p{(size_t)nd}.
 *    2. Call @p round_up() with the arguments @p a and @p nd; if the result is
 *       @p true: @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_01},
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_02},
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03},
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04},
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_07}
 *       1. While @p i is greater than @p{0U} and @p{a->d[i - 1U]} is equal to
 *          @p{DECIMAL_DIGIT_MAX}:
 *          @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_02}
 *          1. Decrement @p i.
 *       2. If @p i is equal to @p{0U}:
 *          @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03},
 *          @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_07}
 *          1. If @p nd is less than @p 0:
 *             @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_07}
 *             1. Subtract @p{(int32_t)nd} from @p{a->dp}.
 *          2. Set @p{a->d[0]} to @p{1U}.
 *             @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03}
 *          3. Set @p{a->nd} to @p{1U}.
 *             @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03}
 *          4. Increment @p{a->dp}.
 *             @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_03}
 *       3. Otherwise: @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_04}
 *          1. Increment @p{a->d[i - 1U]}.
 *          2. Set @p{a->nd} to @p i.
 *    3. Otherwise: @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUND_05}
 *       1. Set @p{a->nd} to @p i.
 *       2. Call @p{__libc_decimal_trim()} with the argument @p a.
 *
 * @calls
 * - round_up()
 * - `__libc_decimal_trim()`
 */
void __libc_decimal_round(decimal_t *a, int64_t nd)
{
    size_t i = 0U;

    if (nd < (int64_t) a->nd) {
        if (nd > 0) {
            i = (size_t) nd;
        }
        if (round_up(a, nd)) {
            while ((i > 0U) && (a->d[i - 1U] == DECIMAL_DIGIT_MAX)) {
                i--;
            }
            if (i == 0U) {
                if (nd < 0) {
                    a->dp -= (int32_t) nd;
                }
                a->d[0] = 1U;
                a->nd = 1U;
                a->dp++;
            } else {
                a->d[i - 1U]++;
                a->nd = i;
            }
        } else {
            a->nd = i;
            __libc_decimal_trim(a);
        }
    }
}

/**
 * @funcname __libc_decimal_rounding
 *
 * @description
 * Gives the rule by which the conversions round the magnitude of a value of a
 * sign: the current rounding direction of the floating-point environment
 * (C standard, POSIX.1-2024), which strtod() and the like and the floating
 * conversions of printf() follow; @p{FE_UPWARD} rounds a positive value away
 * from zero and a negative one toward zero, @p{FE_DOWNWARD} the other way.
 *
 * @params
 * @table
 * @row{negative, bool, [in] Whether the value is negative.}
 * @endtable
 *
 * @return The rule: @p{ROUNDING_NEAREST}, @p{ROUNDING_TOWARD_ZERO} or
 * @p{ROUNDING_AWAY}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{rounding, decimal_rounding_e, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_01}: If the current
 *   rounding direction of the calling process is @p{FE_TONEAREST},
 *   @p{__libc_decimal_rounding()} shall return @p{ROUNDING_NEAREST}.
 *   @traced_from{SRQ_LIBC_STDLIB_029, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_07}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_02}: If the current
 *   rounding direction of the calling process is @p{FE_TOWARDZERO}, or
 *   @p{FE_UPWARD} with @p negative @p true, or @p{FE_DOWNWARD} with
 *   @p negative @p false, @p{__libc_decimal_rounding()} shall return
 *   @p{ROUNDING_TOWARD_ZERO}.
 *   @traced_from{SRQ_LIBC_STDLIB_029, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_02,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_03,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_06}
 * - @hlrid{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_03}: If the current
 *   rounding direction of the calling process is @p{FE_UPWARD} with
 *   @p negative @p false, or @p{FE_DOWNWARD} with @p negative @p true,
 *   @p{__libc_decimal_rounding()} shall return @p{ROUNDING_AWAY}.
 *   @traced_from{SRQ_LIBC_STDLIB_029, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_01,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_04,
 *     LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_01}:
 *   @p{__libc_decimal_rounding()} shall call @p fegetround() once.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_01,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_02,
 *     HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_03}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_02}: If @p fegetround()
 *   returns @p{FE_TOWARDZERO}, @p{__libc_decimal_rounding()} shall return
 *   @p{ROUNDING_TOWARD_ZERO}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_03}: If @p fegetround()
 *   returns @p{FE_UPWARD} and @p negative is @p true,
 *   @p{__libc_decimal_rounding()} shall return @p{ROUNDING_TOWARD_ZERO}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_04}: If @p fegetround()
 *   returns @p{FE_UPWARD} and @p negative is @p false,
 *   @p{__libc_decimal_rounding()} shall return @p{ROUNDING_AWAY}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_03}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_05}: If @p fegetround()
 *   returns @p{FE_DOWNWARD} and @p negative is @p true,
 *   @p{__libc_decimal_rounding()} shall return @p{ROUNDING_AWAY}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_03}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_06}: If @p fegetround()
 *   returns @p{FE_DOWNWARD} and @p negative is @p false,
 *   @p{__libc_decimal_rounding()} shall return @p{ROUNDING_TOWARD_ZERO}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_02}
 * - @llrid{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_07}: If @p fegetround()
 *   returns neither @p{FE_TOWARDZERO}, @p{FE_UPWARD} nor @p{FE_DOWNWARD},
 *   @p{__libc_decimal_rounding()} shall return @p{ROUNDING_NEAREST}.
 *   @traced_from{HLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_01}
 *
 * @design
 * 1. Set @p rounding to @p{ROUNDING_NEAREST}.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_07}
 * 2. Depending on the result of @p fegetround():
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_01}
 *    1. Case @p{FE_TOWARDZERO}:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_02}
 *       1. Set @p rounding to @p{ROUNDING_TOWARD_ZERO}.
 *       2. Leave the switch.
 *    2. Case @p{FE_UPWARD}:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_03},
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_04}
 *       1. If @p negative is true:
 *          @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_03}
 *          1. Set @p rounding to @p{ROUNDING_TOWARD_ZERO}.
 *       2. Otherwise: @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_04}
 *          1. Set @p rounding to @p{ROUNDING_AWAY}.
 *       3. Leave the switch.
 *    3. Case @p{FE_DOWNWARD}:
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_05},
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_06}
 *       1. If @p negative is true:
 *          @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_05}
 *          1. Set @p rounding to @p{ROUNDING_AWAY}.
 *       2. Otherwise: @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_06}
 *          1. Set @p rounding to @p{ROUNDING_TOWARD_ZERO}.
 *       3. Leave the switch.
 *    4. Otherwise (default):
 *       @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_07}
 *       1. Leave the switch.
 * 3. Return @p rounding.
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_02},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_03},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_04},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_05},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_06},
 *    @llrref{LLRQ_LIBC_DECIMAL___LIBC_DECIMAL_ROUNDING_07}
 *
 * @calls
 * - fegetround()
 */
decimal_rounding_e __libc_decimal_rounding(bool negative)
{
    decimal_rounding_e rounding = ROUNDING_NEAREST;

    switch (fegetround()) {
    case FE_TOWARDZERO:
        rounding = ROUNDING_TOWARD_ZERO;
        break;
    case FE_UPWARD:
        if (negative) {
            rounding = ROUNDING_TOWARD_ZERO;
        } else {
            rounding = ROUNDING_AWAY;
        }
        break;
    case FE_DOWNWARD:
        if (negative) {
            rounding = ROUNDING_AWAY;
        } else {
            rounding = ROUNDING_TOWARD_ZERO;
        }
        break;
    default:
        /* FE_TONEAREST: to nearest. */
        break;
    }
    return rounding;
}
