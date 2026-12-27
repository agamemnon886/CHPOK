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
 * current rounding direction, which __libc_decimal_rounding() gives for the
 * sign of the value, instead of to nearest.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator; the low level requirements of put_hex() and
 * put_scientific() that said what is written after the call of
 * __libc_format_begin() are requirements of their own; the requirements of
 * exponent_width() and __libc_format_float() that had two "shall" are split.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The floating conversions of the functions of formatted output of libc (%a,
 * %e, %f, %g and their uppercase forms): a value is taken apart
 * from its bytes; it is written in hexadecimal from its bits, or in decimal
 * from its exact decimal form, which decimal.c makes, rounded in the current
 * rounding direction.
 */

/**
 * @file
 * The floating conversions of printf() and the like.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include "format.h"
#include "../stdlib/decimal.h"

/*
 * MISRA C:2025 Rule 5.10, Rule 19.2, Rule 21.3 and Rule 11.5 deviation
 * (this file): __libc_format_float() is called from format.c, so it has a
 * name reserved for the implementation (__libc_); a floating value is
 * taken apart from its bytes through the union float_bytes_t, and the
 * argument through the union format_arg_t; the decimal digits of a long
 * double too long for the stack come from malloc(), as a pointer to
 * uint8_t.
 */

/*
 * MISRA C:2025 Rule 8.9 deviation: the binary formats of double and long
 * double are defined together, the one of long double for each
 * architecture.
 */

/* IEEE 754 binary64. */
static const float_format_t double_layout = {
    52U, 52U, 11U, 2047U, -1023, 310, -330
};

#if __LDBL_MANT_DIG__ == 64
/* The x87 extended format of x86_64, its first bit explicit. */
static const float_format_t long_double_layout = {
    63U, 64U, 15U, 32767U, -16383, 4933, -4960
};
#else
/* IEEE 754 binary128, of arm64. */
static const float_format_t long_double_layout = {
    112U, 112U, 15U, 32767U, -16383, 4933, -4970
};
#endif

/**
 * @funcname read_bits
 *
 * @description
 * Reads bits of the bytes of a floating value, from a bit on, as an integer.
 *
 * @params
 * @table
 * @row{bytes, const uint8_t *, [in] The bytes, the lowest bits first.}
 * @row{pos, uint32_t, [in] The first bit, bit 0 being the lowest bit of
 *   @p{bytes[0]}.}
 * @row{count, uint32_t, [in] The number of bits, at most 64.}
 * @endtable
 *
 * @return The bits, bit @p pos as bit 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint64_t, The bits read}
 * @row{i, uint32_t, The index of a bit of @p value}
 * @row{bit, uint32_t, The index of a bit of @p bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_READ_BITS_01}: @p read_bits() shall return
 *   the @p count bits of @p bytes from bit @p pos on, bit @p pos being bit 0 of
 *   the result and bit k of @p bytes bit k modulo 8 of @p{bytes[k / 8]}, and 0
 *   in the bits above them.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_02, LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_01}: @p read_bits() shall examine
 *   bit @p{pos + i} of @p bytes for each @p i from 0 to @p count minus 1, and
 *   then return @p value, which starts at 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_READ_BITS_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_02}: If bit @p{pos + i} of @p bytes
 *   is set, @p read_bits() shall set bit @p i of @p value.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_READ_BITS_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_03}: If bit @p{pos + i} of @p bytes
 *   is not set, @p read_bits() shall leave @p value as it is.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_READ_BITS_01}
 *
 * @design
 * 1. Set @p value to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p count, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_01}
 *    1. Set @p bit to @p{pos + i}.
 *    2. If @p{(((uint32_t)bytes[bit / 8U] >> (bit % 8U)) & 1U)} is not equal to
 *       @p{0U}: @llrref{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_02},
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_03}
 *       1. Set the bits @p{(uint64_t)1U << i} in @p value.
 *          @llrref{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_02}
 * 3. Return @p value. @llrref{LLRQ_LIBC_FORMAT_FLOAT_READ_BITS_01}
 *
 * @calls
 * None.
 */
static uint64_t read_bits(const uint8_t *bytes, uint32_t pos, uint32_t count)
{
    uint64_t value = 0U;
    uint32_t i;
    uint32_t bit;

    for (i = 0U; i < count; i++) {
        bit = pos + i;
        if ((((uint32_t) bytes[bit / 8U] >> (bit % 8U)) & 1U) != 0U) {
            value |= (uint64_t) 1U << i;
        }
    }
    return value;
}

/**
 * @funcname decompose
 *
 * @description
 * Takes a floating value apart from its bytes in the binary format of its type:
 * its sign, its class and, for a finite value, its significand and the power of
 * 2 by which it is multiplied.
 *
 * @params
 * @table
 * @row{format, const float_format_t *, [in] The binary format of the type.}
 * @row{bytes, const uint8_t *, [in] The bytes of the value.}
 * @row{x, format_float_t *, [out] The value taken apart.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{biased, uint32_t, The exponent field}
 * @row{frac_hi, uint64_t, Bits 64 to 127 of the fraction after the first bit}
 * @row{frac_lo, uint64_t, Bits 0 to 63 of it}
 * @row{field, uint32_t, The exponent field, 1 for 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01}: If the exponent field of
 *   @p bytes is @p{format->exp_ones} and the bits of the fraction field after
 *   the first bit of the significand (its @p{format->frac_bits} lowest bits)
 *   are 0, @p decompose() shall set @p{x->class} to @p{FORMAT_CLASS_INFINITY},
 *   @p{x->negative} to whether the sign bit is set and @p{x->exp} to 0.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_029}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02, LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02}: If the exponent field of
 *   @p bytes is @p{format->exp_ones} and those bits are not all 0,
 *   @p decompose() shall set @p{x->class} to @p{FORMAT_CLASS_NAN},
 *   @p{x->negative} to whether the sign bit is set and @p{x->exp} to 0.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_029}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02, LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03}: If the exponent field is not
 *   @p{format->exp_ones} and the significand is 0, @p decompose() shall set
 *   @p{x->class} to @p{FORMAT_CLASS_ZERO}, @p{x->negative} to whether the sign
 *   bit is set, @p{x->hi} and @p{x->lo} to 0 and @p{x->exp} to 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02, LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_06, LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_07,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_08, LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_09,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_10}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}: If the exponent field e is not
 *   @p{format->exp_ones} and the significand is not 0, @p decompose() shall set
 *   @p{x->class} to @p{FORMAT_CLASS_FINITE}, @p{x->negative} to whether the
 *   sign bit is set, @p{x->hi} and @p{x->lo} to the significand (the fraction
 *   field, with the first bit 1 if e is not 0 in a format whose first bit is
 *   not in the field) and @p{x->exp} to e (1 if e is 0) plus @p{format->bias}
 *   minus @p{format->frac_bits}, so that the value is the significand times 2
 *   to the power @p{x->exp}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02, LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_06, LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_07,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_08, LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_09,
 *     LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01}: If @p{format->field_bits} is
 *   greater than 64, @p decompose() shall set @p{x->lo} and @p frac_lo to the
 *   bits 0 to 63 of @p bytes, and @p{x->hi} and @p frac_hi to the bits 64 to
 *   @p{format->field_bits} minus 1, read with @p read_bits().
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02, HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02}: If @p{format->field_bits} is
 *   at most 64, @p decompose() shall set @p{x->lo} to the bits 0 to
 *   @p{format->field_bits} minus 1 of @p bytes, @p frac_lo to the bits 0 to
 *   @p{format->frac_bits} minus 1, read with @p read_bits(), and @p{x->hi} and
 *   @p frac_hi to 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02, HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03}: @p decompose() shall set
 *   @p biased to the @p{format->exp_bits} bits from bit @p{format->field_bits},
 *   @p{x->negative} to @p true if the bit after them is 1 and to @p false if it
 *   is 0, read with @p read_bits(), and @p{x->exp} to 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02, HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}: If @p biased is
 *   @p{format->exp_ones} and @p frac_hi and @p frac_lo are 0, @p decompose()
 *   shall set @p{x->class} to @p{FORMAT_CLASS_INFINITY}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_05}: If @p biased is
 *   @p{format->exp_ones} and @p frac_hi or @p frac_lo is not 0, @p decompose()
 *   shall set @p{x->class} to @p{FORMAT_CLASS_NAN}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_06}: If @p biased is not
 *   @p{format->exp_ones}, @p decompose() shall set @p field to 1 if @p biased
 *   is 0 and to @p biased if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_07}: If @p biased is neither
 *   @p{format->exp_ones} nor 0, @p{format->field_bits} is @p{format->frac_bits}
 *   and @p{format->frac_bits} is at least 64, @p decompose() shall set bit
 *   @p{format->frac_bits} minus 64 of @p{x->hi}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_08}: If @p biased is neither
 *   @p{format->exp_ones} nor 0, @p{format->field_bits} is @p{format->frac_bits}
 *   and @p{format->frac_bits} is less than 64, @p decompose() shall set bit
 *   @p{format->frac_bits} of @p{x->lo}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_09}: If @p biased is neither
 *   @p{format->exp_ones} nor 0 and @p{format->field_bits} is not
 *   @p{format->frac_bits}, @p decompose() shall leave @p{x->hi} and @p{x->lo}
 *   as they are.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_10}: If @p biased is not
 *   @p{format->exp_ones} and @p{x->hi} and @p{x->lo} are then 0, @p decompose()
 *   shall set @p{x->class} to @p{FORMAT_CLASS_ZERO}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_11}: If @p biased is not
 *   @p{format->exp_ones} and @p{x->hi} or @p{x->lo} is then not 0,
 *   @p decompose() shall set @p{x->class} to @p{FORMAT_CLASS_FINITE} and
 *   @p{x->exp} to @p field plus @p{format->bias} minus @p{format->frac_bits}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 *
 * @design
 * 1. Set @p frac_hi to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02}
 * 2. If @p{format->field_bits} is greater than @p{64U}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_01}
 *    1. Call @p read_bits() with the arguments @p bytes, @p{0U} and @p{64U},
 *       and store the result in @p{x->lo}.
 *    2. Call @p read_bits() with the arguments @p bytes, @p{64U} and
 *       @p{format->field_bits - 64U}, and store the result in @p{x->hi}.
 *    3. Set @p frac_lo to @p{x->lo}.
 *    4. Set @p frac_hi to @p{x->hi}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_02}
 *    1. Call @p read_bits() with the arguments @p bytes, @p{0U} and
 *       @p{format->field_bits}, and store the result in @p{x->lo}.
 *    2. Set @p{x->hi} to @p{0U}.
 *    3. Call @p read_bits() with the arguments @p bytes, @p{0U} and
 *       @p{format->frac_bits}, and store the result in @p frac_lo.
 * 4. Call @p read_bits() with the arguments @p bytes, @p{format->field_bits}
 *    and @p{format->exp_bits}, and store the result, as @p{uint32_t}, in
 *    @p biased. @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03}
 * 5. Call @p read_bits() with the arguments @p bytes,
 *    @p{format->field_bits + format->exp_bits} and @p{1U}, and set
 *    @p{x->negative} to whether the result is not equal to @p{0U}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03}
 * 6. Set @p{x->exp} to @p 0. @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_03}
 * 7. If @p biased is equal to @p{format->exp_ones}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_05}
 *    1. If @p frac_hi is equal to @p{0U} and @p frac_lo is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_04}
 *       1. Set @p{x->class} to @p{FORMAT_CLASS_INFINITY}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_05}
 *       1. Set @p{x->class} to @p{FORMAT_CLASS_NAN}.
 * 8. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_06},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_07},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_08},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_09},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_10},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_11}
 *    1. Set @p field to @p biased. @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_06}
 *    2. If @p biased is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_06}
 *       1. Set @p field to @p{1U}.
 *    3. Otherwise, if @p{format->field_bits} is equal to @p{format->frac_bits}:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_07},
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_08},
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_09}
 *       1. If @p{format->frac_bits} is greater than or equal to @p{64U}:
 *          @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_07}
 *          1. Set the bits @p{(uint64_t)1U << (format->frac_bits - 64U)} in
 *             @p{x->hi}.
 *       2. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_08}
 *          1. Set the bits @p{(uint64_t)1U << format->frac_bits} in @p{x->lo}.
 *    4. If @p{x->hi} is equal to @p{0U} and @p{x->lo} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_10}
 *       1. Set @p{x->class} to @p{FORMAT_CLASS_ZERO}.
 *    5. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_DECOMPOSE_11}
 *       1. Set @p{x->class} to @p{FORMAT_CLASS_FINITE}.
 *       2. Set @p{x->exp} to
 *          @p{((int32_t)field + format->bias) - (int32_t)format->frac_bits}.
 *
 * @calls
 * - read_bits()
 */
static void decompose(const float_format_t *format, const uint8_t *bytes,
                      format_float_t *x)
{
    uint32_t biased;
    uint64_t frac_hi = 0U;
    uint64_t frac_lo;
    uint32_t field;

    if (format->field_bits > 64U) {
        x->lo = read_bits(bytes, 0U, 64U);
        x->hi = read_bits(bytes, 64U, format->field_bits - 64U);
        frac_lo = x->lo;
        frac_hi = x->hi;
    } else {
        x->lo = read_bits(bytes, 0U, format->field_bits);
        x->hi = 0U;
        frac_lo = read_bits(bytes, 0U, format->frac_bits);
    }
    biased = (uint32_t) read_bits(bytes, format->field_bits,
                                  format->exp_bits);
    x->negative = read_bits(bytes, format->field_bits + format->exp_bits,
                            1U) != 0U;
    x->exp = 0;
    if (biased == format->exp_ones) {
        if ((frac_hi == 0U) && (frac_lo == 0U)) {
            x->class = FORMAT_CLASS_INFINITY;
        } else {
            x->class = FORMAT_CLASS_NAN;
        }
    } else {
        field = biased;
        if (biased == 0U) {
            field = 1U;
        } else if (format->field_bits == format->frac_bits) {
            if (format->frac_bits >= 64U) {
                x->hi |= (uint64_t) 1U << (format->frac_bits - 64U);
            } else {
                x->lo |= (uint64_t) 1U << format->frac_bits;
            }
        } else {
            /* The first bit is in the fraction field. */
        }
        if ((x->hi == 0U) && (x->lo == 0U)) {
            x->class = FORMAT_CLASS_ZERO;
        } else {
            x->class = FORMAT_CLASS_FINITE;
            x->exp = ((int32_t) field + format->bias) -
                (int32_t) format->frac_bits;
        }
    }
}

/**
 * @funcname leading_bit
 *
 * @description
 * Gives the index of the highest bit set of a 128-bit integer.
 *
 * @params
 * @table
 * @row{hi, uint64_t, [in] Bits 64 to 127 of the integer.}
 * @row{lo, uint64_t, [in] Bits 0 to 63 of it.}
 * @endtable
 *
 * @return The index of its highest bit set, 0 to 127, or 0 if it is 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bit, uint32_t, The index}
 * @row{rest, uint64_t, The half that holds the bit, shifted}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_01}: If @p hi or @p lo is not 0,
 *   @p leading_bit() shall return the index of the highest bit set of the
 *   integer @p{hi * 2^64 + lo}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_03}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_02}: If @p hi and @p lo are 0,
 *   @p leading_bit() shall return 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_01}: If @p hi is not 0,
 *   @p leading_bit() shall start from @p hi and the index 64.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_02}: If @p hi is 0,
 *   @p leading_bit() shall start from @p lo and the index 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_03}: @p leading_bit() shall shift
 *   the half it started from right by 1 and increment the index while that half
 *   is greater than 1, and then return the index.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_02}
 *
 * @design
 * 1. Set @p bit to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_02}
 * 2. Set @p rest to @p lo. @llrref{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_02}
 * 3. If @p hi is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_01}
 *    1. Set @p bit to @p{64U}.
 *    2. Set @p rest to @p hi.
 * 4. While @p rest is greater than @p{1U}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_03}
 *    1. Shift @p rest right by @p 1 bits.
 *    2. Increment @p bit.
 * 5. Return @p bit. @llrref{LLRQ_LIBC_FORMAT_FLOAT_LEADING_BIT_03}
 *
 * @calls
 * None.
 */
static uint32_t leading_bit(uint64_t hi, uint64_t lo)
{
    uint32_t bit = 0U;
    uint64_t rest = lo;

    if (hi != 0U) {
        bit = 64U;
        rest = hi;
    }
    while (rest > 1U) {
        rest >>= 1;
        bit++;
    }
    return bit;
}

/**
 * @funcname bit_at
 *
 * @description
 * Gives a bit of the significand of a floating value, 0 below its bit 0.
 *
 * @params
 * @table
 * @row{x, const format_float_t *, [in] The value.}
 * @row{pos, int32_t, [in] The index of the bit, below 128.}
 * @endtable
 *
 * @return The bit, 0 or 1.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bit, uint32_t, The bit}
 * @row{n, uint32_t, Its index in its half}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_BIT_AT_01}: If @p pos is from 0 to 127,
 *   @p bit_at() shall return bit @p pos of the significand
 *   @p{x->hi * 2^64 + x->lo}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_02}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_BIT_AT_02}: If @p pos is negative,
 *   @p bit_at() shall return 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_01}: If @p pos is at least 64,
 *   @p bit_at() shall return bit @p pos minus 64 of @p{x->hi}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_BIT_AT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_02}: If @p pos is from 0 to 63,
 *   @p bit_at() shall return bit @p pos of @p{x->lo}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_BIT_AT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_03}: If @p pos is negative,
 *   @p bit_at() shall return 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_BIT_AT_02}
 *
 * @design
 * 1. Set @p bit to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_03}
 * 2. If @p pos is greater than or equal to @p 64:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_01}
 *    1. Set @p n to @p{(uint32_t)pos - 64U}.
 *    2. Set @p bit to @p{(uint32_t)((x->hi >> n) & 1U)}.
 * 3. Otherwise, if @p pos is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_02}
 *    1. Set @p n to @p{(uint32_t)pos}.
 *    2. Set @p bit to @p{(uint32_t)((x->lo >> n) & 1U)}.
 * 4. Return @p bit. @llrref{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_01},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_02},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_BIT_AT_03}
 *
 * @calls
 * None.
 */
static uint32_t bit_at(const format_float_t *x, int32_t pos)
{
    uint32_t bit = 0U;
    uint32_t n;

    if (pos >= 64) {
        n = (uint32_t) pos - 64U;
        bit = (uint32_t) ((x->hi >> n) & 1U);
    } else if (pos >= 0) {
        n = (uint32_t) pos;
        bit = (uint32_t) ((x->lo >> n) & 1U);
    } else {
        /* A bit below the significand: 0. */
    }
    return bit;
}

/**
 * @funcname digit_bound
 *
 * @description
 * Bounds the number of significant digits of the exact decimal form of a finite
 * value or 0, and of each number that its conversion goes through: the
 * significand of b bits times 2 to the power e has at most (b + e) log10(2) + 1
 * of them for e not negative, and b log10(2) + (-e) log10(5) + 1 for e
 * negative.
 *
 * @params
 * @table
 * @row{x, const format_float_t *, [in] The value, finite or 0.}
 * @endtable
 *
 * @return The bound.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bits, uint64_t, The number of bits b of the significand}
 * @row{scaled, uint64_t, The bound times @p{FORMAT_LOG_SCALE}}
 * @row{shift, uint64_t, The absolute value of @p{x->exp}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_01}: If @p{x->exp} is not
 *   negative, @p digit_bound() shall return
 *   @p{((b + x->exp) * FORMAT_LOG10_2) / FORMAT_LOG_SCALE + 1}, b being the
 *   index of the highest bit set of the significand plus 1.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_04}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_02}: If @p{x->exp} is negative,
 *   @p digit_bound() shall return @p{(b * FORMAT_LOG10_2 + (-x->exp) *
 *   FORMAT_LOG10_5) / FORMAT_LOG_SCALE + 1}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_01}: @p digit_bound() shall set
 *   @p bits to the result of @p leading_bit(), called once with @p{x->hi} and
 *   @p{x->lo}, plus 1.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_02}: If @p{x->exp} is not
 *   negative, @p digit_bound() shall set @p scaled to @p bits plus @p{x->exp},
 *   times @p{FORMAT_LOG10_2}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_03}: If @p{x->exp} is negative,
 *   @p digit_bound() shall set @p scaled to @p bits times @p{FORMAT_LOG10_2}
 *   plus minus @p{x->exp} times @p{FORMAT_LOG10_5}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_04}: @p digit_bound() shall
 *   return @p scaled divided by @p{FORMAT_LOG_SCALE}, plus 1.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_02}
 *
 * @design
 * 1. Call @p leading_bit() with the arguments @p{x->hi} and @p{x->lo}, and set
 *    @p bits to the result, as @p{uint64_t}, plus @p{1U}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_01}
 * 2. If @p{x->exp} is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_02}
 *    1. Set @p shift to @p{(uint64_t)x->exp}.
 *    2. Set @p scaled to @p{(bits + shift) * FORMAT_LOG10_2}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_03}
 *    1. Set @p shift to @p{0U - (uint64_t)(int64_t)x->exp}.
 *    2. Set @p scaled to
 *       @p{(bits * FORMAT_LOG10_2) + (shift * FORMAT_LOG10_5)}.
 * 4. Return @p{(size_t)(scaled / FORMAT_LOG_SCALE) + 1U}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_BOUND_04}
 *
 * @calls
 * - leading_bit()
 */
static size_t digit_bound(const format_float_t *x)
{
    uint64_t bits = (uint64_t) leading_bit(x->hi, x->lo) + 1U;
    uint64_t scaled;
    uint64_t shift;

    if (x->exp >= 0) {
        shift = (uint64_t) x->exp;
        scaled = (bits + shift) * FORMAT_LOG10_2;
    } else {
        shift = 0U - (uint64_t) (int64_t) x->exp;
        scaled = (bits * FORMAT_LOG10_2) + (shift * FORMAT_LOG10_5);
    }
    return (size_t) (scaled / FORMAT_LOG_SCALE) + 1U;
}

/**
 * @funcname exponent_width
 *
 * @description
 * Gives the number of bytes of an exponent as @p put_exponent() writes it: its
 * sign and its decimal digits, at least a given number of them.
 *
 * @params
 * @table
 * @row{value, int32_t, [in] The exponent.}
 * @row{min, size_t, [in] The least number of digits.}
 * @endtable
 *
 * @return The number of bytes.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{rest, uint32_t, The digits not yet counted}
 * @row{n, size_t, The number of digits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_01}: @p exponent_width() shall
 *   return 1 plus the number of decimal digits of the absolute value of
 *   @p value, or plus @p min if that is greater.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_04,
 *     LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_01}: If @p value is negative,
 *   @p exponent_width() shall set @p rest to 0 minus @p value, as @p{uint32_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_02}: If @p value is not
 *   negative, @p exponent_width() shall set @p rest to @p value.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_03}: @p exponent_width() shall
 *   count the decimal digits of @p rest, at least one, dividing it by 10 after
 *   each.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_04}: If and only if that count
 *   is less than @p min, @p exponent_width() shall take @p min instead.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_05}: @p exponent_width() shall
 *   return the count plus 1.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_01}
 *
 * @design
 * 1. Set @p n to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_03}
 * 2. If @p value is less than @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_01}
 *    1. Set @p rest to @p{0U - (uint32_t)value}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_02}
 *    1. Set @p rest to @p{(uint32_t)value}.
 * 4. Repeat, while @p rest is not equal to @p{0U} after the pass:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_03}
 *    1. Set @p rest to @p{rest / 10U}.
 *    2. Increment @p n.
 * 5. If @p n is less than @p min:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_04}
 *    1. Set @p n to @p min.
 * 6. Return @p{n + 1U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_EXPONENT_WIDTH_05}
 *
 * @calls
 * None.
 */
static size_t exponent_width(int32_t value, size_t min)
{
    uint32_t rest;
    size_t n = 0U;

    if (value < 0) {
        rest = 0U - (uint32_t) value;
    } else {
        rest = (uint32_t) value;
    }
    do {
        rest /= 10U;
        n++;
    } while (rest != 0U);
    if (n < min) {
        n = min;
    }
    return n + 1U;
}

/**
 * @funcname put_exponent
 *
 * @description
 * Writes an exponent: its sign, @p{-} or @p{+}, and its decimal digits, at
 * least a given number of them.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{value, int32_t, [in] The exponent.}
 * @row{min, size_t, [in] The least number of digits.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{digits, char[10], The digits, the least significant first}
 * @row{rest, uint32_t, The digits not yet stored}
 * @row{n, size_t, The number of digits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_01}: @p put_exponent() shall
 *   write @p{'-'} if @p value is negative and @p{'+'} if not, then the decimal
 *   digits of the absolute value of @p value, with zeros before them up to
 *   @p min digits.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_04,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_01}: If @p value is negative,
 *   @p put_exponent() shall call @p{__libc_format_put()} once with @p{'-'} and
 *   set @p rest to 0 minus @p value, as @p{uint32_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_02}: If @p value is not
 *   negative, @p put_exponent() shall call @p{__libc_format_put()} once with
 *   @p{'+'} and set @p rest to @p value.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_03}: @p put_exponent() shall
 *   store the decimal digits of @p rest in @p digits, at least one, the least
 *   significant first.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_04}: If and only if the number
 *   of digits is less than @p min, @p put_exponent() shall then call
 *   @p{__libc_format_repeat()} once with @p{'0'} and @p min minus the number of
 *   digits.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_05}: @p put_exponent() shall
 *   then call @p{__libc_format_put()} once for each digit, the most significant
 *   first.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_01}
 *
 * @design
 * 1. Set @p n to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_03}
 * 2. If @p value is less than @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_01}
 *    1. Call @p{__libc_format_put()} with the arguments @p st and @p{'-'}.
 *    2. Set @p rest to @p{0U - (uint32_t)value}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_02}
 *    1. Call @p{__libc_format_put()} with the arguments @p st and @p{'+'}.
 *    2. Set @p rest to @p{(uint32_t)value}.
 * 4. Repeat, while @p rest is not equal to @p{0U} after the pass:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_03}
 *    1. Set @p{digits[n]} to @p{"0123456789"[rest % 10U]}.
 *    2. Set @p rest to @p{rest / 10U}.
 *    3. Increment @p n.
 * 5. If @p n is less than @p min:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_04}
 *    1. Call @p{__libc_format_repeat()} with the arguments @p st, @p{'0'} and
 *       @p{min - n}.
 * 6. While @p n is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_EXPONENT_05}
 *    1. Decrement @p n.
 *    2. Call @p{__libc_format_put()} with the arguments @p st and
 *       @p{digits[n]}.
 *
 * @calls
 * - `__libc_format_put()`
 * - `__libc_format_repeat()`
 */
static void put_exponent(format_state_t *st, int32_t value, size_t min)
{
    char digits[10];
    uint32_t rest;
    size_t n = 0U;

    if (value < 0) {
        __libc_format_put(st, '-');
        rest = 0U - (uint32_t) value;
    } else {
        __libc_format_put(st, '+');
        rest = (uint32_t) value;
    }
    do {
        digits[n] = "0123456789"[rest % 10U];
        rest /= 10U;
        n++;
    } while (rest != 0U);
    if (n < min) {
        __libc_format_repeat(st, '0', min - n);
    }
    while (n > 0U) {
        n--;
        __libc_format_put(st, digits[n]);
    }
}

/**
 * @funcname is_upper
 *
 * @description
 * Tells whether a conversion character is an uppercase letter, which asks for
 * an uppercase result: @p{'A'}, @p{'E'}, @p{'F'} or @p{'G'}.
 *
 * @params
 * @table
 * @row{conversion, char, [in] The conversion character.}
 * @endtable
 *
 * @return @p true for an uppercase letter, @p false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_01}: If @p conversion is from
 *   @p{'A'} to @p{'Z'}, @p is_upper() shall return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_01}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_02}: If @p conversion is less than
 *   @p{'A'} or greater than @p{'Z'}, @p is_upper() shall return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_01}: If @p conversion is greater
 *   than or equal to @p{'A'} and less than or equal to @p{'Z'}, @p is_upper()
 *   shall return @p true.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_02}: If @p conversion is less than
 *   @p{'A'} or greater than @p{'Z'}, @p is_upper() shall return @p false.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_02}
 *
 * @design
 * 1. Return @p{(conversion >= 'A') && (conversion <= 'Z')}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_01},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_IS_UPPER_02}
 *
 * @calls
 * None.
 */
static bool is_upper(char conversion)
{
    return (conversion >= 'A') && (conversion <= 'Z');
}

/**
 * @funcname put_special
 *
 * @description
 * Writes the floating conversion of an infinity or a NaN: @p inf or @p nan, in
 * uppercase for an uppercase conversion character, after its sign, in a field
 * padded with spaces.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{x, const format_float_t *, [in] The value, an infinity or a NaN.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{text, const char *, The letters}
 * @row{i, size_t, The index of a letter}
 * @row{after, size_t, The spaces after the field}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01}: If @p x is an infinity,
 *   @p put_special() shall write @p{"inf"}, or @p{"INF"} for an uppercase
 *   conversion character, as the body of a field that @p{__libc_format_begin()}
 *   starts with the sign that @p{__libc_format_sign()} gives for the sign bit
 *   of @p x, padded with spaces (the flag @p{0} has no effect).
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_029}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_05,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_06}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02}: If @p x is a NaN,
 *   @p put_special() shall write @p{"nan"}, or @p{"NAN"} for an uppercase
 *   conversion character, in the same way.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_029}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_04,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_05,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01}: If @p{x->class} is
 *   @p{FORMAT_CLASS_INFINITY} and @p is_upper() returns @p true for
 *   @p{spec->conversion}, @p put_special() shall take @p{"INF"}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02}: If @p{x->class} is
 *   @p{FORMAT_CLASS_INFINITY} and @p is_upper() returns @p false,
 *   @p put_special() shall take @p{"inf"}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_03}: If @p{x->class} is not
 *   @p{FORMAT_CLASS_INFINITY} and @p is_upper() returns @p true,
 *   @p put_special() shall take @p{"NAN"}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_04}: If @p{x->class} is not
 *   @p{FORMAT_CLASS_INFINITY} and @p is_upper() returns @p false,
 *   @p put_special() shall take @p{"nan"}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_05}: @p put_special() shall call
 *   @p{__libc_format_begin()} once with @p st, @p spec, the result of
 *   @p{__libc_format_sign()}, called once with @p spec and @p{x->negative}, 3,
 *   @p false and the address of @p after, and, if it returns @p true, call
 *   @p{__libc_format_put()} once for each of the 3 letters and
 *   @p{__libc_format_repeat()} once with @p{' '} and @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_06}: If @p{__libc_format_begin()}
 *   returns @p false, @p put_special() shall write nothing.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02}
 *
 * @design
 * 1. If @p{x->class} is equal to @p{FORMAT_CLASS_INFINITY}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02}
 *    1. If @p{is_upper(spec->conversion)} is true:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01}
 *       1. Set @p text to @p{"INF"}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02}
 *       1. Set @p text to @p{"inf"}.
 * 2. Otherwise, if @p{is_upper(spec->conversion)} is true:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_03}
 *    1. Set @p text to @p{"NAN"}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_04}
 *    1. Set @p text to @p{"nan"}.
 * 4. Call @p{__libc_format_sign()} with the arguments @p spec and
 *    @p{x->negative}, then @p{__libc_format_begin()} with the arguments @p st,
 *    @p spec, that result, @p{3U}, @p false and @p{&after}; if the result is
 *    @p true: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_05},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_06}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p{3U}, repeat (after
 *       each pass: increment @p i):
 *       1. Call @p{__libc_format_put()} with the arguments @p st and
 *          @p{text[i]}.
 *    2. Call @p{__libc_format_repeat()} with the arguments @p st, @p{' '} and
 *       @p after.
 *
 * @calls
 * - is_upper()
 * - `__libc_format_sign()`
 * - `__libc_format_begin()`
 * - `__libc_format_put()`
 * - `__libc_format_repeat()`
 */
static void put_special(format_state_t *st, const format_spec_t *spec,
                        const format_float_t *x)
{
    const char *text;
    size_t i;
    size_t after;

    if (x->class == FORMAT_CLASS_INFINITY) {
        if (is_upper(spec->conversion)) {
            text = "INF";
        } else {
            text = "inf";
        }
    } else if (is_upper(spec->conversion)) {
        text = "NAN";
    } else {
        text = "nan";
    }
    if (__libc_format_begin(st, spec,
                            __libc_format_sign(spec, x->negative), 3U,
                            false, &after)) {
        for (i = 0U; i < 3U; i++) {
            __libc_format_put(st, text[i]);
        }
        __libc_format_repeat(st, ' ', after);
    }
}

/**
 * @funcname hex_round_up
 *
 * @description
 * Tells whether a hexadecimal fraction cut after a number of digits rounds up,
 * by the rule rounding: away from zero when a digit dropped is not 0, never
 * toward zero, and to nearest, and of two equally near to the one whose last
 * digit is even.
 *
 * @params
 * @table
 * @row{digits, const uint8_t *, [in] The digits of the fraction, 0 to 15.}
 * @row{count, size_t, [in] Their number.}
 * @row{keep, size_t, [in] The number of digits kept, less than @p count.}
 * @row{lead, uint32_t, [in] The digit before the point.}
 * @row{rounding, decimal_rounding_e, [in] The rule of the rounding.}
 * @endtable
 *
 * @return @p true if the digits kept are increased, @p false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{last, uint32_t, The last digit kept}
 * @row{rest, bool, Whether a digit after @p{digits[keep]} is not 0}
 * @row{up, bool, The result}
 * @row{i, size_t, The index of a digit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01}: If @p rounding is
 *   @p{ROUNDING_NEAREST} and the digits from @p{digits[keep]} on are more than
 *   half a unit of the last digit kept, or exactly half of it and that digit
 *   (@p lead if @p keep is 0) is odd, @p hex_round_up() shall return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_04}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02}: If @p rounding is
 *   @p{ROUNDING_NEAREST} and those digits are less than half a unit, or exactly
 *   half and the last digit kept is even, @p hex_round_up() shall return
 *   @p false.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_04}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_03}: If @p rounding is
 *   @p{ROUNDING_AWAY} and one of the digits from @p{digits[keep]} to
 *   @p{digits[count - 1U]} is not 0, @p hex_round_up() shall return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_04}: If @p rounding is
 *   @p{ROUNDING_AWAY} and the digits from @p{digits[keep]} to
 *   @p{digits[count - 1U]} are 0, @p hex_round_up() shall return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_05}: If @p rounding is
 *   @p{ROUNDING_TOWARD_ZERO}, @p hex_round_up() shall return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01}: @p hex_round_up() shall set
 *   @p rest to @p true if one of the digits after @p{digits[keep]}, up to
 *   @p{digits[count - 1U]}, is not 0, and to @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02,
 *     HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02}: @p hex_round_up() shall set
 *   @p last to @p{digits[keep - 1U]} if @p keep is greater than 0, and to
 *   @p lead if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_03}: If @p rounding is neither
 *   @p{ROUNDING_AWAY} nor @p{ROUNDING_TOWARD_ZERO} and @p{digits[keep]} is
 *   @p{FORMAT_HEX_HALF_DIGIT}, @p hex_round_up() shall return @p true if
 *   @p rest is @p true or @p last is odd, and @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_04}: If @p rounding is neither
 *   @p{ROUNDING_AWAY} nor @p{ROUNDING_TOWARD_ZERO} and @p{digits[keep]} is not
 *   @p{FORMAT_HEX_HALF_DIGIT}, @p hex_round_up() shall return @p true if it is
 *   greater than @p{FORMAT_HEX_HALF_DIGIT}, and @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_05}: If @p rounding is
 *   @p{ROUNDING_AWAY}, @p hex_round_up() shall return @p true if
 *   @p{digits[keep]} is not 0 or @p rest is @p true, and @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_06}: If @p rounding is
 *   @p{ROUNDING_TOWARD_ZERO}, @p hex_round_up() shall return @p false.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_05}
 *
 * @design
 * 1. Set @p last to @p lead. @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02}
 * 2. Set @p rest to @p false. @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01}
 * 3. Set @p i to @p{keep + 1U}; then while @p i is less than @p count, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_01}
 *    1. If @p{digits[i]} is not equal to @p{0U}:
 *       1. Set @p rest to @p true.
 * 4. If @p keep is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_02}
 *    1. Set @p last to @p{digits[keep - 1U]}.
 * 5. If @p rounding is equal to @p{ROUNDING_AWAY}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_05}
 *    1. Set @p up to @p{(digits[keep] != 0U) || rest}.
 * 6. Otherwise, if @p rounding is equal to @p{ROUNDING_TOWARD_ZERO}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_06}
 *    1. Set @p up to @p false.
 * 7. Otherwise, if @p{digits[keep]} is equal to @p{FORMAT_HEX_HALF_DIGIT}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_03}
 *    1. Set @p up to @p{rest || ((last & 1U) == 1U)}.
 * 8. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_04}
 *    1. Set @p up to @p{digits[keep] > FORMAT_HEX_HALF_DIGIT}.
 * 9. Return @p up. @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_03},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_04},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_05},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_ROUND_UP_06}
 *
 * @calls
 * None.
 */
static bool hex_round_up(const uint8_t *digits, size_t count, size_t keep,
                         uint32_t lead, decimal_rounding_e rounding)
{
    uint32_t last = lead;
    bool rest = false;
    bool up;
    size_t i;

    for (i = keep + 1U; i < count; i++) {
        if (digits[i] != 0U) {
            rest = true;
        }
    }
    if (keep > 0U) {
        last = digits[keep - 1U];
    }
    if (rounding == ROUNDING_AWAY) {
        up = (digits[keep] != 0U) || rest;
    } else if (rounding == ROUNDING_TOWARD_ZERO) {
        up = false;
    } else if (digits[keep] == FORMAT_HEX_HALF_DIGIT) {
        up = rest || ((last & 1U) == 1U);
    } else {
        up = digits[keep] > FORMAT_HEX_HALF_DIGIT;
    }
    return up;
}

/**
 * @funcname hex_digits
 *
 * @description
 * Gives the hexadecimal digits of a finite value after its first one, which is
 * 1: the bits of its significand after the highest one set, four by four, and
 * the power of 2 of that first digit.
 *
 * @params
 * @table
 * @row{x, const format_float_t *, [in] The value, finite.}
 * @row{digits, uint8_t *, [out] The digits, 0 to 15, at least
 *   @p{FORMAT_HEX_DIGITS} of them.}
 * @row{power2, int32_t *, [out] The power of 2 of the first digit.}
 * @endtable
 *
 * @return The number of digits, up to the last one that is not 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{top, uint32_t, The index of the highest bit set}
 * @row{value, uint32_t, A digit}
 * @row{pos, int32_t, The index of the lowest bit of a digit}
 * @row{count, size_t, The number of digits}
 * @row{i, size_t, The index of a digit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_01}: @p hex_digits() shall store
 *   in @p digits the hexadecimal digits of the bits of the significand of @p x
 *   after its highest bit set, the first digit from the four bits after it,
 *   zeros after its bit 0, set @p{*power2} to @p{x->exp} plus the index of that
 *   bit, and return the number of digits up to the last one that is not 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_01}: @p hex_digits() shall set
 *   @p top to the result of @p leading_bit(), called once with @p{x->hi} and
 *   @p{x->lo}, @p count to @p top plus 3, divided by 4, and @p{*power2} to
 *   @p{x->exp} plus @p top.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_02}: @p hex_digits() shall set
 *   each digit @p i from 0 to @p count minus 1 to the bits
 *   @p{top - 4 * (i + 1)} to @p{top - 4 * (i + 1) + 3} of the significand, each
 *   read with @p bit_at().
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_03}: @p hex_digits() shall
 *   decrement @p count while it is greater than 0 and @p{digits[count - 1U]} is
 *   0, and then return it.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_01}
 *
 * @design
 * 1. Call @p leading_bit() with the arguments @p{x->hi} and @p{x->lo}, and
 *    store the result in @p top. @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_01}
 * 2. Set @p count to @p{((size_t)top + 3U) / 4U}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_01}
 * 3. Set @p{*power2} to @p{x->exp + (int32_t)top}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_01}
 * 4. Set @p i to @p{0U}; then while @p i is less than @p count, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_02}
 *    1. Set @p pos to @p{(int32_t)top - (4 * ((int32_t)i + 1))}.
 *    2. Call @p bit_at() with the arguments @p x and @p{pos + 3}, @p{pos + 2},
 *       @p{pos + 1} and @p pos, and set @p value to the results shifted left by
 *       3, 2, 1 and 0 bits, combined.
 *    3. Set @p{digits[i]} to @p{(uint8_t)value}.
 * 5. While @p count is greater than @p{0U} and @p{digits[count - 1U]} is equal
 *    to @p{0U}: @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_03}
 *    1. Decrement @p count.
 * 6. Return @p count. @llrref{LLRQ_LIBC_FORMAT_FLOAT_HEX_DIGITS_03}
 *
 * @calls
 * - leading_bit()
 * - bit_at()
 */
static size_t hex_digits(const format_float_t *x, uint8_t *digits,
                         int32_t *power2)
{
    uint32_t top = leading_bit(x->hi, x->lo);
    uint32_t value;
    int32_t pos;
    size_t count = ((size_t) top + 3U) / 4U;
    size_t i;

    *power2 = x->exp + (int32_t) top;
    for (i = 0U; i < count; i++) {
        pos = (int32_t) top - (4 * ((int32_t) i + 1));
        value = (bit_at(x, pos + 3) << 3) | (bit_at(x, pos + 2) << 2) |
            (bit_at(x, pos + 1) << 1) | bit_at(x, pos);
        digits[i] = (uint8_t) value;
    }
    while ((count > 0U) && (digits[count - 1U] == 0U)) {
        count--;
    }
    return count;
}

/**
 * @funcname round_hex
 *
 * @description
 * Rounds a hexadecimal value to a number of digits after its point, by the
 * rule rounding: increases the digits kept by one unit of the last if the
 * digits cut ask for it.
 *
 * @params
 * @table
 * @row{digits, uint8_t *, [in,out] The digits after the point, 0 to 15.}
 * @row{count, size_t, [in] Their number.}
 * @row{keep, size_t, [in] The number of digits kept, less than @p count.}
 * @row{lead, uint32_t *, [in,out] The digit before the point.}
 * @row{rounding, decimal_rounding_e, [in] The rule of the rounding.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index after the digit increased}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_01}: If @p hex_round_up() returns
 *   @p true for the digits and @p rounding, @p round_hex() shall add one unit
 *   of the last digit kept to the value of @p{*lead} and the first @p keep
 *   digits: the digits 15 at their end become 0 and the digit before them, or
 *   @p{*lead} if there is none, is increased by 1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_02, LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_04}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_02}: If @p hex_round_up() returns
 *   @p false, @p round_hex() shall leave @p digits and @p{*lead} as they are.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_01}: @p round_hex() shall call
 *   @p hex_round_up() once with @p digits, @p count, @p keep, @p{*lead} and
 *   @p rounding.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_02}: If it returns @p true,
 *   @p round_hex() shall set to 0 the digits 15 before index @p keep, from the
 *   last kept down, while they are 15.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_03}: If it returns @p true and all
 *   the @p keep digits were 15, @p round_hex() shall add 1 to @p{*lead}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_04}: If it returns @p true and a
 *   digit before them is not 15, @p round_hex() shall increment that digit.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_05}: If it returns @p false,
 *   @p round_hex() shall leave @p digits and @p{*lead} as they are.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_02}
 *
 * @design
 * 1. Set @p i to @p keep. @llrref{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_02}
 * 2. Call @p hex_round_up() with the arguments @p digits, @p count, @p keep,
 *    @p{*lead} and @p rounding; if the result is @p true:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_01},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_02},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_03},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_04},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_05}
 *    1. While @p i is greater than @p{0U} and @p{digits[i - 1U]} is equal to
 *       @p{15U}: @llrref{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_02}
 *       1. Set @p{digits[i - 1U]} to @p{0U}.
 *       2. Decrement @p i.
 *    2. If @p i is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_03}
 *       1. Add @p{1U} to @p{*lead}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_ROUND_HEX_04}
 *       1. Increment @p{digits[i - 1U]}.
 *
 * @calls
 * - hex_round_up()
 */
static void round_hex(uint8_t *digits, size_t count, size_t keep,
                      uint32_t *lead, decimal_rounding_e rounding)
{
    size_t i = keep;

    if (hex_round_up(digits, count, keep, *lead, rounding)) {
        while ((i > 0U) && (digits[i - 1U] == 15U)) {
            digits[i - 1U] = 0U;
            i--;
        }
        if (i == 0U) {
            *lead += 1U;
        } else {
            digits[i - 1U]++;
        }
    }
}

/**
 * @funcname put_hex
 *
 * @description
 * Writes a conversion @p{%%a} or @p{%%A} of a finite value or 0: @p{0x}, a
 * hexadecimal digit, 1 for a value that is not 0, the point and the digits
 * after it, then @p p and the decimal exponent of 2, after its sign, in a
 * field.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{x, const format_float_t *, [in] The value, finite or 0.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{digits, uint8_t[FORMAT_HEX_DIGITS], The digits after the point}
 * @row{prefix, char[4], The sign and @p{0x}}
 * @row{set, const char *, The hexadecimal digits}
 * @row{sign, const char *, The sign}
 * @row{lead, uint32_t, The digit before the point}
 * @row{power2, int32_t, The exponent of 2}
 * @row{count, size_t, The number of digits, up to the last that is not 0}
 * @row{prec, size_t, The number of digits written}
 * @row{i, size_t, The index of a byte or a digit}
 * @row{len, size_t, The number of bytes after the prefix}
 * @row{after, size_t, The spaces after the field}
 * @row{upper, bool, Whether the conversion is @p{%%A}}
 * @row{point, bool, Whether a point is written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01}: @p put_hex() shall write, as the
 *   body of a field that @p{__libc_format_begin()} starts with the sign that
 *   @p{__libc_format_sign()} gives for the sign bit of @p x followed by
 *   @p{"0x"} (@p{"0X"} for @p{%%A}) as its prefix: the digit 1 for a value that
 *   is not 0 and 0 for 0, then the point and the hexadecimal digits after it
 *   (@p{"abcdef"} for @p{%%a}, @p{"ABCDEF"} for @p{%%A}), then @p p (@p P), the
 *   sign of the exponent of 2 of the first digit and its decimal digits, 0
 *   for 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02, LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_06,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_07, LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_08,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_09, LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_10,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_11, LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_12}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02}: If @p{spec->precision} is
 *   @p{FORMAT_NO_PRECISION}, @p put_hex() shall write all the digits after the
 *   point up to the last one that is not 0, the value being exact, and no point
 *   if there is none and the flag @p{#} is not set.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02, LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_05,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_09, LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_10,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_12}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03}: If @p{spec->precision} is not
 *   negative, @p put_hex() shall write that many digits after the point, zeros
 *   after the last one, the value rounded to them in the current rounding
 *   direction, its first digit 2 if the rounding carries into it, and no point
 *   if it is 0 and the flag @p{#} is not set.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02, LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_04, LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_09,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_10, LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_12}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_04}: @p put_hex() shall pad the field
 *   with zeros after the prefix if the flag @p{0} is set, and with spaces if
 *   not.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_10,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_12}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01}: If @p{x->class} is
 *   @p{FORMAT_CLASS_FINITE}, @p put_hex() shall set @p lead to 1 and @p count
 *   to the result of @p hex_digits(), called once with @p x, @p digits and the
 *   address of @p power2.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02, HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02}: If @p{x->class} is not
 *   @p{FORMAT_CLASS_FINITE}, @p put_hex() shall set @p lead, @p count and
 *   @p power2 to 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02, HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03}: If @p{spec->precision} is not
 *   negative and less than @p count, @p put_hex() shall call @p round_hex()
 *   once with @p digits, @p count, @p{spec->precision}, the address of
 *   @p lead and the result of @p{__libc_decimal_rounding()}, called once with
 *   @p{x->negative}, and set @p count to @p{spec->precision}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_04}: If @p{spec->precision} is not
 *   negative, @p put_hex() shall set @p prec to it.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_05}: If @p{spec->precision} is
 *   negative, @p put_hex() shall set @p prec to @p count.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_06}: If @p is_upper(), called once
 *   with @p{spec->conversion}, returns @p true, @p put_hex() shall take the
 *   digits @p{"0123456789ABCDEF"}, @p{'X'} and @p{'P'}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_07}: If @p is_upper() returns
 *   @p false, @p put_hex() shall take the digits @p{"0123456789abcdef"},
 *   @p{'x'} and @p{'p'}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_08}: @p put_hex() shall set @p prefix
 *   to the bytes of the result of @p{__libc_format_sign()}, called once with
 *   @p spec and @p{x->negative}, followed by @p{'0'}, the @p{'x'} or @p{'X'}
 *   and a null byte.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_09}: @p put_hex() shall set @p point
 *   to @p true if @p prec is greater than 0 or @p{FORMAT_FLAG_HASH} is set in
 *   @p{spec->flags}, and to @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02, HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_10}: @p put_hex() shall call
 *   @p{__libc_format_begin()} once with @p st, @p spec, @p prefix, 1, plus 1 if
 *   @p point is @p true, plus @p prec plus 1 plus the result of
 *   @p exponent_width() for @p power2 and 1, @p true if @p{FORMAT_FLAG_ZERO} is
 *   set in @p{spec->flags} and @p false if not, and the address of @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02, HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_11}: If @p{__libc_format_begin()}
 *   returns @p false, @p put_hex() shall write nothing.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_12}: If @p{__libc_format_begin()}
 *   returns @p true, @p put_hex() shall write with @p{__libc_format_put()} the
 *   digit @p lead, the point if @p point is @p true, the @p prec digits,
 *   @p{digits[i]} below @p count and @p{'0'} after, and the @p{'p'} or @p{'P'},
 *   then call @p put_exponent() once with @p st, @p power2 and 1, and
 *   @p{__libc_format_repeat()} once with @p{' '} and @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02, HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_04}
 *
 * @design
 * 1. Set @p set to @p{"0123456789abcdef"}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_07}
 * 2. Call @p{__libc_format_sign()} with the arguments @p spec and
 *    @p{x->negative}, and store the result in @p sign.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_08}
 * 3. Set @p lead to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02}
 * 4. Set @p power2 to @p 0. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02}
 * 5. Set @p count to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02}
 * 6. Call @p is_upper() with the argument @p{spec->conversion}, and store the
 *    result in @p upper. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_06},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_07}
 * 7. If @p{x->class} is equal to @p{FORMAT_CLASS_FINITE}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01}
 *    1. Set @p lead to @p{1U}.
 *    2. Call @p hex_digits() with the arguments @p x, @p digits and
 *       @p{&power2}, and store the result in @p count.
 * 8. Set @p prec to @p count. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_05}
 * 9. If @p{spec->precision} is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_04}
 *    1. Set @p prec to @p{(size_t)spec->precision}.
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_04}
 *    2. If @p prec is less than @p count:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03}
 *       1. Call @p{__libc_decimal_rounding()} with the argument
 *          @p{x->negative}, then @p round_hex() with the arguments @p digits,
 *          @p count, @p prec, @p{&lead} and that result.
 *       2. Set @p count to @p prec.
 * 10. If @p upper is @p true: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_06}
 *     1. Set @p set to @p{"0123456789ABCDEF"}.
 * 11. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_08}
 * 12. While @p{sign[i]} is not equal to @p{'\0'}:
 *     @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_08}
 *     1. Set @p{prefix[i]} to @p{sign[i]}.
 *     2. Increment @p i.
 * 13. Set @p{prefix[i]} to @p{'0'}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_08}
 * 14. If @p upper is @p true: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_06},
 *     @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_08}
 *     1. Set @p{prefix[i + 1U]} to @p{'X'}.
 * 15. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_07},
 *     @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_08}
 *     1. Set @p{prefix[i + 1U]} to @p{'x'}.
 * 16. Set @p{prefix[i + 2U]} to @p{'\0'}.
 *     @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_08}
 * 17. Set @p point to
 *     @p{(prec > 0U) || ((spec->flags & FORMAT_FLAG_HASH) != 0U)}.
 *     @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_09}
 * 18. Call @p exponent_width() with the arguments @p power2 and @p{1U}, and set
 *     @p len to @p prec plus that result, plus @p{2U}.
 *     @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_10}
 * 19. If @p point is @p true: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_10}
 *     1. Increment @p len.
 * 20. Call @p{__libc_format_begin()} with the arguments @p st, @p spec,
 *     @p prefix, @p len, @p{(spec->flags & FORMAT_FLAG_ZERO) != 0U} and
 *     @p{&after}; if the result is @p true:
 *     @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_10},
 *     @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_11},
 *     @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_12}
 *     1. Call @p{__libc_format_put()} with the arguments @p st and
 *        @p{set[lead]}.
 *     2. If @p point is @p true:
 *        1. Call @p{__libc_format_put()} with the arguments @p st and @p{'.'}.
 *     3. Set @p i to @p{0U}; then while @p i is less than @p prec, repeat
 *        (after each pass: increment @p i):
 *        1. If @p i is less than @p count:
 *           1. Call @p{__libc_format_put()} with the arguments @p st and
 *              @p{set[digits[i]]}.
 *        2. Otherwise:
 *           1. Call @p{__libc_format_put()} with the arguments @p st and
 *              @p{'0'}.
 *     4. If @p upper is @p true: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_06}
 *        1. Call @p{__libc_format_put()} with the arguments @p st and @p{'P'}.
 *     5. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_07}
 *        1. Call @p{__libc_format_put()} with the arguments @p st and @p{'p'}.
 *     6. Call @p put_exponent() with the arguments @p st, @p power2 and @p{1U}.
 *     7. Call @p{__libc_format_repeat()} with the arguments @p st, @p{' '} and
 *        @p after.
 *
 * @calls
 * - `__libc_format_sign()`
 * - is_upper()
 * - hex_digits()
 * - `__libc_decimal_rounding()`
 * - round_hex()
 * - exponent_width()
 * - `__libc_format_begin()`
 * - `__libc_format_put()`
 * - put_exponent()
 * - `__libc_format_repeat()`
 */
static void put_hex(format_state_t *st, const format_spec_t *spec,
                    const format_float_t *x)
{
    uint8_t digits[FORMAT_HEX_DIGITS];
    char prefix[4];
    const char *set = "0123456789abcdef";
    const char *sign = __libc_format_sign(spec, x->negative);
    uint32_t lead = 0U;
    int32_t power2 = 0;
    size_t count = 0U;
    size_t prec;
    size_t i;
    size_t len;
    size_t after;
    bool upper = is_upper(spec->conversion);
    bool point;

    if (x->class == FORMAT_CLASS_FINITE) {
        lead = 1U;
        count = hex_digits(x, digits, &power2);
    }
    prec = count;
    if (spec->precision >= 0) {
        prec = (size_t) spec->precision;
        if (prec < count) {
            round_hex(digits, count, prec, &lead,
                      __libc_decimal_rounding(x->negative));
            count = prec;
        }
    }
    if (upper) {
        set = "0123456789ABCDEF";
    }
    i = 0U;
    while (sign[i] != '\0') {
        prefix[i] = sign[i];
        i++;
    }
    prefix[i] = '0';
    if (upper) {
        prefix[i + 1U] = 'X';
    } else {
        prefix[i + 1U] = 'x';
    }
    prefix[i + 2U] = '\0';
    point = (prec > 0U) || ((spec->flags & FORMAT_FLAG_HASH) != 0U);
    len = prec + exponent_width(power2, 1U) + 2U;
    if (point) {
        len++;
    }
    if (__libc_format_begin(st, spec, prefix, len,
                            (spec->flags & FORMAT_FLAG_ZERO) != 0U,
                            &after)) {
        __libc_format_put(st, set[lead]);
        if (point) {
            __libc_format_put(st, '.');
        }
        for (i = 0U; i < prec; i++) {
            if (i < count) {
                __libc_format_put(st, set[digits[i]]);
            } else {
                __libc_format_put(st, '0');
            }
        }
        if (upper) {
            __libc_format_put(st, 'P');
        } else {
            __libc_format_put(st, 'p');
        }
        put_exponent(st, power2, 1U);
        __libc_format_repeat(st, ' ', after);
    }
}

/**
 * @funcname digit_at
 *
 * @description
 * Gives a digit of a decimal number as a character: @p{'0'} beyond its digits.
 *
 * @params
 * @table
 * @row{a, const decimal_t *, [in] The decimal number.}
 * @row{index, int64_t, [in] The index of the digit, maybe negative.}
 * @endtable
 *
 * @return The digit, @p{'0'} to @p{'9'}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c, char, The digit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_01}: If @p index is from 0 to
 *   @p{a->nd} minus 1, @p digit_at() shall return the character of the digit
 *   @p{a->d[index]}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_01}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_02}: If @p index is negative or not
 *   less than @p{a->nd}, @p digit_at() shall return @p{'0'}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_01}: If @p index is greater than or
 *   equal to 0 and less than @p{a->nd}, @p digit_at() shall return
 *   @p{"0123456789"[a->d[index]]}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_02}: If @p index is less than 0 or
 *   greater than or equal to @p{a->nd}, @p digit_at() shall return @p{'0'}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_02}
 *
 * @design
 * 1. Set @p c to @p{'0'}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_02}
 * 2. If @p index is greater than or equal to @p 0 and @p index is less than
 *    @p{(int64_t)a->nd}: @llrref{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_01}
 *    1. Set @p c to @p{"0123456789"[a->d[index]]}.
 * 3. Return @p c. @llrref{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_01},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_DIGIT_AT_02}
 *
 * @calls
 * None.
 */
static char digit_at(const decimal_t *a, int64_t index)
{
    char c = '0';

    if ((index >= 0) && (index < (int64_t) a->nd)) {
        c = "0123456789"[a->d[index]];
    }
    return c;
}

/**
 * @funcname put_scientific
 *
 * @description
 * Writes a conversion @p{%%e} or @p{%%E} of a decimal number: its first digit,
 * the point and the digits after it, then @p e and the decimal exponent, after
 * its sign, in a field.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{a, decimal_t *, [in,out] The decimal number, exact; it is rounded.}
 * @row{prec, size_t, [in] The number of digits after the point.}
 * @row{negative, bool, [in] Whether the value is negative.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{power10, int32_t, The decimal exponent}
 * @row{len, size_t, The number of bytes after the sign}
 * @row{after, size_t, The spaces after the field}
 * @row{i, size_t, The index of a digit}
 * @row{point, bool, Whether a point is written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01}: @p put_scientific() shall
 *   round @p a to @p prec plus 1 significant digits, by the rule
 *   @p{a->rounding}, and write, as the body of a field that
 *   @p{__libc_format_begin()} starts with the sign that
 *   @p{__libc_format_sign()} gives for @p negative: its first digit (0 for 0),
 *   a point if @p prec is greater than 0 or the flag @p{#} is set, its next
 *   @p prec digits, @p{'e'} (@p{'E'} for @p{%%E}), and the sign and at least
 *   two decimal digits of its decimal exponent, 0 for 0.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_04,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_05,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_06,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_07,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_08}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02}: @p put_scientific() shall
 *   pad the field with zeros after the sign if the flag @p{0} is set, and with
 *   spaces if not.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_04,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_05,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01}: @p put_scientific() shall
 *   call @p{__libc_decimal_round()} once with @p a and @p prec plus 1.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02}: @p put_scientific() shall
 *   set @p power10 to @p{a->dp} minus 1 if @p{a->nd} is then greater than 0,
 *   and to 0 if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_03}: @p put_scientific() shall
 *   set @p point to @p true if @p prec is greater than 0 or
 *   @p{FORMAT_FLAG_HASH} is set in @p{spec->flags}, and to @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_04}: @p put_scientific() shall
 *   call @p{__libc_format_begin()} once with @p st, @p spec, the result of
 *   @p{__libc_format_sign()}, called once with @p spec and @p negative, 1, plus
 *   1 if @p point is @p true, plus @p prec plus 1 plus the result of
 *   @p exponent_width() for @p power10 and 2, @p true if @p{FORMAT_FLAG_ZERO}
 *   is set in @p{spec->flags} and @p false if not, and the address of @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_05}: If
 *   @p{__libc_format_begin()} returns @p false, @p put_scientific() shall write
 *   nothing.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_06}: If
 *   @p{__libc_format_begin()} returns @p true, @p put_scientific() shall write
 *   with @p{__libc_format_put()} the digit 0 of @p a, the point if @p point is
 *   @p true, the digits 1 to @p prec, as @p digit_at() gives them, and the
 *   letter of the exponent, then call @p put_exponent() once with @p st,
 *   @p power10 and 2, and @p{__libc_format_repeat()} once with @p{' '} and
 *   @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_07}: If @p is_upper() returns
 *   @p true for @p{spec->conversion}, @p put_scientific() shall write @p{'E'}
 *   as the letter of the exponent.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_08}: If @p is_upper() returns
 *   @p false for @p{spec->conversion}, @p put_scientific() shall write @p{'e'}
 *   as the letter of the exponent.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01}
 *
 * @design
 * 1. Set @p power10 to @p 0. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02}
 * 2. Set @p point to
 *    @p{(prec > 0U) || ((spec->flags & FORMAT_FLAG_HASH) != 0U)}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_03}
 * 3. Call @p{__libc_decimal_round()} with the arguments @p a and
 *    @p{(int64_t)prec + 1}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01}
 * 4. If @p{a->nd} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02}
 *    1. Set @p power10 to @p{a->dp - 1}.
 * 5. Call @p exponent_width() with the arguments @p power10 and @p{2U}, and set
 *    @p len to @p prec plus that result, plus @p{2U}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_04}
 * 6. If @p point is @p true: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_04}
 *    1. Increment @p len.
 * 7. Call @p{__libc_format_sign()} with the arguments @p spec and @p negative,
 *    then @p{__libc_format_begin()} with the arguments @p st, @p spec, that
 *    result, @p len, @p{(spec->flags & FORMAT_FLAG_ZERO) != 0U} and @p{&after};
 *    if the result is @p true:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_04},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_05},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_06},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_07},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_08}
 *    1. Call @p digit_at() with the arguments @p a and @p 0, then
 *       @p{__libc_format_put()} with the arguments @p st and that result.
 *    2. If @p point is @p true:
 *       1. Call @p{__libc_format_put()} with the arguments @p st and @p{'.'}.
 *    3. Set @p i to @p{1U}; then while @p i is less than or equal to @p prec,
 *       repeat (after each pass: increment @p i):
 *       1. Call @p digit_at() with the arguments @p a and @p{(int64_t)i}, then
 *          @p{__libc_format_put()} with the arguments @p st and that result.
 *    4. If @p{is_upper(spec->conversion)} is true:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_07}
 *       1. Call @p{__libc_format_put()} with the arguments @p st and @p{'E'}.
 *    5. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_08}
 *       1. Call @p{__libc_format_put()} with the arguments @p st and @p{'e'}.
 *    6. Call @p put_exponent() with the arguments @p st, @p power10 and @p{2U}.
 *    7. Call @p{__libc_format_repeat()} with the arguments @p st, @p{' '} and
 *       @p after.
 *
 * @calls
 * - `__libc_decimal_round()`
 * - exponent_width()
 * - `__libc_format_sign()`
 * - `__libc_format_begin()`
 * - digit_at()
 * - `__libc_format_put()`
 * - is_upper()
 * - put_exponent()
 * - `__libc_format_repeat()`
 */
static void put_scientific(format_state_t *st, const format_spec_t *spec,
                           decimal_t *a, size_t prec, bool negative)
{
    int32_t power10 = 0;
    size_t len;
    size_t after;
    size_t i;
    bool point = (prec > 0U) || ((spec->flags & FORMAT_FLAG_HASH) != 0U);

    __libc_decimal_round(a, (int64_t) prec + 1);
    if (a->nd > 0U) {
        power10 = a->dp - 1;
    }
    len = prec + exponent_width(power10, 2U) + 2U;
    if (point) {
        len++;
    }
    if (__libc_format_begin(st, spec, __libc_format_sign(spec, negative),
                            len, (spec->flags & FORMAT_FLAG_ZERO) != 0U,
                            &after)) {
        __libc_format_put(st, digit_at(a, 0));
        if (point) {
            __libc_format_put(st, '.');
        }
        for (i = 1U; i <= prec; i++) {
            __libc_format_put(st, digit_at(a, (int64_t) i));
        }
        if (is_upper(spec->conversion)) {
            __libc_format_put(st, 'E');
        } else {
            __libc_format_put(st, 'e');
        }
        put_exponent(st, power10, 2U);
        __libc_format_repeat(st, ' ', after);
    }
}

/**
 * @funcname put_fixed
 *
 * @description
 * Writes a conversion @p{%%f} or @p{%%F} of a decimal number: its integer
 * digits, the point and the digits after it, after its sign, in a field.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{a, decimal_t *, [in,out] The decimal number, exact; it is rounded.}
 * @row{prec, size_t, [in] The number of digits after the point.}
 * @row{negative, bool, [in] Whether the value is negative.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{whole, size_t, The number of digits before the point}
 * @row{len, size_t, The number of bytes after the sign}
 * @row{after, size_t, The spaces after the field}
 * @row{i, size_t, The index of a digit}
 * @row{point, bool, Whether a point is written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01}: @p put_fixed() shall round
 *   @p a to @p prec digits after its point, by the rule @p{a->rounding}, and
 *   write, as the body of a field that @p{__libc_format_begin()} starts with
 *   the sign that @p{__libc_format_sign()} gives for @p negative: its digits
 *   before the point (one 0 if it is less than 1), a point if @p prec is
 *   greater than 0 or the flag @p{#} is set, and its first @p prec digits after
 *   the point.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_02, LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_04, LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_05,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_06}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_02}: @p put_fixed() shall pad the
 *   field with zeros after the sign if the flag @p{0} is set, and with spaces
 *   if not.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_04, LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01}: @p put_fixed() shall call
 *   @p{__libc_decimal_round()} once with @p a and @p{a->dp} plus @p prec.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_02}: @p put_fixed() shall set
 *   @p whole to @p{a->dp} if it is then greater than 0, and to 1 if not, and
 *   @p point to @p true if @p prec is greater than 0 or @p{FORMAT_FLAG_HASH} is
 *   set in @p{spec->flags}, and to @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_03}: @p put_fixed() shall call
 *   @p{__libc_format_begin()} once with @p st, @p spec, the result of
 *   @p{__libc_format_sign()}, called once with @p spec and @p negative,
 *   @p whole plus 1 if @p point is @p true plus @p prec, @p true if
 *   @p{FORMAT_FLAG_ZERO} is set in @p{spec->flags} and @p false if not, and the
 *   address of @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_04}: If @p{__libc_format_begin()}
 *   returns @p true and @p{a->dp} is greater than 0, @p put_fixed() shall write
 *   with @p{__libc_format_put()} the digits 0 to @p whole minus 1 of @p a, as
 *   @p digit_at() gives them.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_05}: If @p{__libc_format_begin()}
 *   returns @p true and @p{a->dp} is not greater than 0, @p put_fixed() shall
 *   call @p{__libc_format_put()} once with @p{'0'}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_06}: If @p{__libc_format_begin()}
 *   returns @p true, @p put_fixed() shall then write with
 *   @p{__libc_format_put()} the point if @p point is @p true and the digits
 *   @p{a->dp} to @p{a->dp} plus @p prec minus 1 of @p a, as @p digit_at() gives
 *   them, and call @p{__libc_format_repeat()} once with @p{' '} and @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_07}: If @p{__libc_format_begin()}
 *   returns @p false, @p put_fixed() shall write nothing.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_02}
 *
 * @design
 * 1. Set @p whole to @p{1U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_02}
 * 2. Set @p point to
 *    @p{(prec > 0U) || ((spec->flags & FORMAT_FLAG_HASH) != 0U)}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_02}
 * 3. Call @p{__libc_decimal_round()} with the arguments @p a and
 *    @p{(int64_t)a->dp + (int64_t)prec}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01}
 * 4. If @p{a->dp} is greater than @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_02}
 *    1. Set @p whole to @p{(size_t)a->dp}.
 * 5. Set @p len to @p{whole + prec}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_03}
 * 6. If @p point is @p true: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_03}
 *    1. Increment @p len.
 * 7. Call @p{__libc_format_sign()} with the arguments @p spec and @p negative,
 *    then @p{__libc_format_begin()} with the arguments @p st, @p spec, that
 *    result, @p len, @p{(spec->flags & FORMAT_FLAG_ZERO) != 0U} and @p{&after};
 *    if the result is @p true: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_03},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_07}
 *    1. If @p{a->dp} is greater than @p 0:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_04}
 *       1. Set @p i to @p{0U}; then while @p i is less than @p whole, repeat
 *          (after each pass: increment @p i):
 *          1. Call @p digit_at() with the arguments @p a and @p{(int64_t)i},
 *             then @p{__libc_format_put()} with the arguments @p st and that
 *             result.
 *    2. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_05}
 *       1. Call @p{__libc_format_put()} with the arguments @p st and @p{'0'}.
 *    3. If @p point is @p true: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_06}
 *       1. Call @p{__libc_format_put()} with the arguments @p st and @p{'.'}.
 *    4. Set @p i to @p{0U}; then while @p i is less than @p prec, repeat (after
 *       each pass: increment @p i):
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_06}
 *       1. Call @p digit_at() with the arguments @p a and
 *          @p{(int64_t)a->dp + (int64_t)i}, then @p{__libc_format_put()} with
 *          the arguments @p st and that result.
 *    5. Call @p{__libc_format_repeat()} with the arguments @p st, @p{' '} and
 *       @p after. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_06}
 *
 * @calls
 * - `__libc_decimal_round()`
 * - `__libc_format_sign()`
 * - `__libc_format_begin()`
 * - digit_at()
 * - `__libc_format_put()`
 * - `__libc_format_repeat()`
 */
static void put_fixed(format_state_t *st, const format_spec_t *spec,
                      decimal_t *a, size_t prec, bool negative)
{
    size_t whole = 1U;
    size_t len;
    size_t after;
    size_t i;
    bool point = (prec > 0U) || ((spec->flags & FORMAT_FLAG_HASH) != 0U);

    __libc_decimal_round(a, (int64_t) a->dp + (int64_t) prec);
    if (a->dp > 0) {
        whole = (size_t) a->dp;
    }
    len = whole + prec;
    if (point) {
        len++;
    }
    if (__libc_format_begin(st, spec, __libc_format_sign(spec, negative),
                            len, (spec->flags & FORMAT_FLAG_ZERO) != 0U,
                            &after)) {
        if (a->dp > 0) {
            for (i = 0U; i < whole; i++) {
                __libc_format_put(st, digit_at(a, (int64_t) i));
            }
        } else {
            __libc_format_put(st, '0');
        }
        if (point) {
            __libc_format_put(st, '.');
        }
        for (i = 0U; i < prec; i++) {
            __libc_format_put(st, digit_at(a, (int64_t) a->dp +
                                          (int64_t) i));
        }
        __libc_format_repeat(st, ' ', after);
    }
}

/**
 * @funcname put_general
 *
 * @description
 * Writes a conversion @p{%%g} or @p{%%G} of a decimal number: with P
 * significant digits (the precision, 6 without one, 1 for 0), as @p put_fixed()
 * writes it if its decimal exponent X after the rounding is from -4 to P minus
 * 1, and as @p put_scientific() writes it if not, without the zeros at the end
 * of its fraction unless the flag @p{#} is set.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{a, decimal_t *, [in,out] The decimal number, exact; it is rounded.}
 * @row{negative, bool, [in] Whether the value is negative.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, int64_t, The number of significant digits P}
 * @row{power10, int64_t, The decimal exponent X}
 * @row{prec, int64_t, The number of digits after the point}
 * @row{shown, int64_t, The digits after the point up to the last that is not 0}
 * @row{hash, bool, Whether the flag @p{#} is set}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01}: @p put_general() shall round
 *   @p a to P significant digits, P being @p{spec->precision}, 6 if it is
 *   @p{FORMAT_NO_PRECISION} and 1 if it is 0, by the rule @p{a->rounding},
 *   and, X being its decimal exponent then (0 for 0), write it as
 *   @p put_fixed() does with P minus 1 minus X digits after the point if P is
 *   greater than X and X is at least -4.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_04,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_05,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_06,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_09}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02}: If X is at least P or less
 *   than -4, @p put_general() shall write @p a as @p put_scientific() does with
 *   P minus 1 digits after the point.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_04,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_07,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_08}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_03}: If the flag @p{#} is not
 *   set, @p put_general() shall leave out the zeros at the end of the digits
 *   after the point, and the point if no digit is left after it.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_06,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_08,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_09}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01}: If @p{spec->precision} is 0,
 *   @p put_general() shall set @p p to 1.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02}: If @p{spec->precision} is
 *   greater than 0, @p put_general() shall set @p p to it.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_03}: If @p{spec->precision} is
 *   negative, @p put_general() shall set @p p to 6.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_04}: @p put_general() shall call
 *   @p{__libc_decimal_round()} once with @p a and @p p, then set @p power10 to
 *   @p{a->dp} minus 1 if @p{a->nd} is greater than 0, and to 0 if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_05}: If @p p is greater than
 *   @p power10, @p power10 is at least -4, and the flag @p{#} is set or
 *   @p{a->nd} minus @p{a->dp} is at least @p p minus 1 minus @p power10,
 *   @p put_general() shall call @p put_fixed() once with @p st, @p spec, @p a,
 *   @p p minus 1 minus @p power10 and @p negative.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_06}: If @p p is greater than
 *   @p power10, @p power10 is at least -4, the flag @p{#} is not set, and
 *   @p{a->nd} minus @p{a->dp} is greater than 0 and less than @p p minus 1
 *   minus @p power10, @p put_general() shall call @p put_fixed() once with
 *   @p st, @p spec, @p a, @p{a->nd} minus @p{a->dp} and @p negative.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_03}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_07}: If @p p is not greater than
 *   @p power10 or @p power10 is less than -4, and the flag @p{#} is set or
 *   @p{a->nd} minus 1 is at least @p p minus 1, @p put_general() shall call
 *   @p put_scientific() once with @p st, @p spec, @p a, @p p minus 1 and
 *   @p negative.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_08}: If @p p is not greater than
 *   @p power10 or @p power10 is less than -4, the flag @p{#} is not set and
 *   @p{a->nd} minus 1 is less than @p p minus 1, @p put_general() shall call
 *   @p put_scientific() once with @p st, @p spec, @p a, @p{a->nd} minus 1 and
 *   @p negative.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_03}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_09}: If @p p is greater than
 *   @p power10, @p power10 is at least -4, the flag @p{#} is not set, and
 *   @p{a->nd} minus @p{a->dp} is not greater than 0 and is less than @p p minus
 *   1 minus @p power10, @p put_general() shall call @p put_fixed() once with
 *   @p st, @p spec, @p a, 0 and @p negative.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_03}
 *
 * @design
 * 1. Set @p p to @p 6. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_03}
 * 2. Set @p power10 to @p 0. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_04}
 * 3. Set @p hash to @p{(spec->flags & FORMAT_FLAG_HASH) != 0U}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_05},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_06},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_07},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_08},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_09}
 * 4. If @p{spec->precision} is equal to @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01}
 *    1. Set @p p to @p 1.
 * 5. Otherwise, if @p{spec->precision} is greater than @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_02}
 *    1. Set @p p to @p{spec->precision}.
 * 6. Call @p{__libc_decimal_round()} with the arguments @p a and @p p.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_04}
 * 7. If @p{a->nd} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_04}
 *    1. Set @p power10 to @p{(int64_t)a->dp - 1}.
 * 8. If @p p is greater than @p power10 and @p power10 is greater than or equal
 *    to @p{-4}: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_05},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_06},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_09}
 *    1. Set @p prec to @p{p - 1 - power10}.
 *    2. Set @p shown to @p{(int64_t)a->nd - (int64_t)a->dp}.
 *    3. If @p hash is @p false and @p shown is less than @p prec:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_06},
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_09}
 *       1. If @p shown is greater than @p 0:
 *          @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_06}
 *          1. Set @p prec to @p shown.
 *       2. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_09}
 *          1. Set @p prec to @p 0.
 *    4. Call @p put_fixed() with the arguments @p st, @p spec, @p a,
 *       @p{(size_t)prec} and @p negative.
 * 9. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_07},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_08}
 *    1. Set @p prec to @p{p - 1}.
 *    2. Set @p shown to @p{(int64_t)a->nd - 1}.
 *    3. If @p hash is @p false and @p shown is less than @p prec:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_08}
 *       1. Set @p prec to @p shown.
 *    4. Call @p put_scientific() with the arguments @p st, @p spec, @p a,
 *       @p{(size_t)prec} and @p negative.
 *
 * @calls
 * - `__libc_decimal_round()`
 * - put_fixed()
 * - put_scientific()
 */
static void put_general(format_state_t *st, const format_spec_t *spec,
                        decimal_t *a, bool negative)
{
    int64_t p = 6;
    int64_t power10 = 0;
    int64_t prec;
    int64_t shown;
    bool hash = (spec->flags & FORMAT_FLAG_HASH) != 0U;

    if (spec->precision == 0) {
        p = 1;
    } else if (spec->precision > 0) {
        p = spec->precision;
    } else {
        /* No precision: 6. */
    }
    __libc_decimal_round(a, p);
    if (a->nd > 0U) {
        power10 = (int64_t) a->dp - 1;
    }
    if ((p > power10) && (power10 >= -4)) {
        prec = p - 1 - power10;
        shown = (int64_t) a->nd - (int64_t) a->dp;
        if (!hash && (shown < prec)) {
            if (shown > 0) {
                prec = shown;
            } else {
                prec = 0;
            }
        }
        put_fixed(st, spec, a, (size_t) prec, negative);
    } else {
        prec = p - 1;
        shown = (int64_t) a->nd - 1;
        if (!hash && (shown < prec)) {
            prec = shown;
        }
        put_scientific(st, spec, a, (size_t) prec, negative);
    }
}

/**
 * @funcname put_decimal
 *
 * @description
 * Writes a conversion @p{%%e}, @p{%%E}, @p{%%f}, @p{%%F}, @p{%%g} or @p{%%G} of
 * a finite value or 0: makes its exact decimal form, in
 * @p{DECIMAL_DIGITS_SHORT} digits on the stack if they hold it and in
 * @p{DECIMAL_DIGITS_LONG} digits from malloc() if not, and writes it in the
 * style of the conversion.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{x, const format_float_t *, [in] The value, finite or 0.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{digits, uint8_t[DECIMAL_DIGITS_SHORT + DECIMAL_SHIFT_DIGITS], The digits
 *   on the stack}
 * @row{heap, uint8_t *, The digits from malloc(), or NULL}
 * @row{a, decimal_t, The value as a decimal number}
 * @row{prec, size_t, The precision, 6 without one}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01}: If the result of
 *   @p digit_bound() for @p x is at most @p{DECIMAL_DIGITS_SHORT}, or
 *   @p malloc() gives the memory that it asks for, @p put_decimal() shall write
 *   the exact decimal value of @p x, rounded in the current rounding direction
 *   for the sign of @p x, as @p put_scientific() does for @p{%%e} and
 *   @p{%%E}, as @p put_fixed() does for @p{%%f} and @p{%%F}, with
 *   @p{spec->precision} digits after the point, 6 without a precision, and as
 *   @p put_general() does for @p{%%g} and @p{%%G}, and free that memory.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_028}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_03,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_05,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_06,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_07}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_02}: If that result is greater
 *   than @p{DECIMAL_DIGITS_SHORT} and @p malloc() returns @p NULL,
 *   @p put_decimal() shall set @p{st->error} to @p{ENOMEM}, writing nothing.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_02,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_04,
 *     LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01}: @p put_decimal() shall set
 *   @p{a.d} to @p digits and @p{a.size} to @p{DECIMAL_DIGITS_SHORT}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_02}: If and only if
 *   @p digit_bound(), called once with @p x, returns more than
 *   @p{DECIMAL_DIGITS_SHORT}, @p put_decimal() shall call @p malloc() once with
 *   @p{DECIMAL_DIGITS_LONG + DECIMAL_SHIFT_DIGITS}, and set @p heap and @p{a.d}
 *   to its result and @p{a.size} to @p{DECIMAL_DIGITS_LONG}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_03}: @p put_decimal() shall set
 *   @p prec to @p{spec->precision} if it is not negative, and to 6 if it is.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_04}: If @p{a.d} is @p NULL,
 *   @p put_decimal() shall set @p{st->error} to @p{ENOMEM}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_05}: If @p{a.d} is not @p NULL,
 *   @p put_decimal() shall call @p{__libc_decimal_assign()} once with the
 *   address of @p a, @p{x->hi} and @p{x->lo}, set @p{a.rounding} to the result
 *   of @p{__libc_decimal_rounding()}, called once with @p{x->negative}, then
 *   call @p{__libc_decimal_shift()} once with the address of @p a and
 *   @p{x->exp}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_06}: If @p{a.d} is not @p NULL,
 *   @p put_decimal() shall then call, once, @p put_scientific() with @p st,
 *   @p spec, the address of @p a, @p prec and @p{x->negative} for @p{'e'} and
 *   @p{'E'}, @p put_fixed() with the same arguments for @p{'f'} and @p{'F'},
 *   and @p put_general() with @p st, @p spec, the address of @p a and
 *   @p{x->negative} for any other conversion character.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_07}: @p put_decimal() shall call
 *   @p free() once with @p heap.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01,
 *     HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_02}
 *
 * @design
 * 1. Set @p heap to @p NULL. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_07}
 * 2. Set @p prec to @p{6U}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_03}
 * 3. Set @p{a.d} to @p digits. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01}
 * 4. Set @p{a.size} to @p{DECIMAL_DIGITS_SHORT}.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01}
 * 5. Call @p digit_bound() with the argument @p x; if the result is greater
 *    than @p{DECIMAL_DIGITS_SHORT}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_02}
 *    1. Call @p malloc() with the argument
 *       @p{DECIMAL_DIGITS_LONG + DECIMAL_SHIFT_DIGITS}, and store the result in
 *       @p heap.
 *    2. Set @p{a.d} to @p heap.
 *    3. Set @p{a.size} to @p{DECIMAL_DIGITS_LONG}.
 * 6. If @p{spec->precision} is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_03}
 *    1. Set @p prec to @p{(size_t)spec->precision}.
 * 7. If @p{a.d} is equal to @p NULL:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_04}
 *    1. Set @p{st->error} to @p{ENOMEM}.
 * 8. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_05},
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_06}
 *    1. Call @p{__libc_decimal_assign()} with the arguments @p{&a}, @p{x->hi}
 *       and @p{x->lo}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_05}
 *    2. Call @p{__libc_decimal_rounding()} with the argument @p{x->negative},
 *       and store the result in @p{a.rounding}.
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_05}
 *    3. Call @p{__libc_decimal_shift()} with the arguments @p{&a} and
 *       @p{x->exp}. @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_05}
 *    4. Depending on @p{spec->conversion}:
 *       @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_06}
 *       1. Case @p{'e'} or @p{'E'}:
 *          1. Call @p put_scientific() with the arguments @p st, @p spec,
 *             @p{&a}, @p prec and @p{x->negative}.
 *          2. Leave the switch.
 *       2. Case @p{'f'} or @p{'F'}:
 *          1. Call @p put_fixed() with the arguments @p st, @p spec, @p{&a},
 *             @p prec and @p{x->negative}.
 *          2. Leave the switch.
 *       3. Otherwise (default):
 *          1. Call @p put_general() with the arguments @p st, @p spec, @p{&a}
 *             and @p{x->negative}.
 *          2. Leave the switch.
 * 9. Call @p free() with the argument @p heap.
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_07}
 *
 * @calls
 * - digit_bound()
 * - malloc()
 * - `__libc_decimal_assign()`
 * - `__libc_decimal_rounding()`
 * - `__libc_decimal_shift()`
 * - put_scientific()
 * - put_fixed()
 * - put_general()
 * - free()
 */
static void put_decimal(format_state_t *st, const format_spec_t *spec,
                        const format_float_t *x)
{
    uint8_t digits[DECIMAL_DIGITS_SHORT + DECIMAL_SHIFT_DIGITS];
    uint8_t *heap = NULL;
    decimal_t a;
    size_t prec = 6U;

    a.d = digits;
    a.size = DECIMAL_DIGITS_SHORT;
    if (digit_bound(x) > DECIMAL_DIGITS_SHORT) {
        heap = malloc(DECIMAL_DIGITS_LONG + DECIMAL_SHIFT_DIGITS);
        a.d = heap;
        a.size = DECIMAL_DIGITS_LONG;
    }
    if (spec->precision >= 0) {
        prec = (size_t) spec->precision;
    }
    if (a.d == NULL) {
        st->error = ENOMEM;
    } else {
        __libc_decimal_assign(&a, x->hi, x->lo);
        a.rounding = __libc_decimal_rounding(x->negative);
        __libc_decimal_shift(&a, x->exp);
        switch (spec->conversion) {
            case 'e':
            case 'E':
                put_scientific(st, spec, &a, prec, x->negative);
                break;
            case 'f':
            case 'F':
                put_fixed(st, spec, &a, prec, x->negative);
                break;
            default:
                put_general(st, spec, &a, x->negative);
                break;
        }
    }
    free(heap);
}

/**
 * @funcname __libc_format_float
 *
 * @description
 * Writes a floating conversion (@p{%%a}, @p{%%A}, @p{%%e}, @p{%%E}, @p{%%f},
 * @p{%%F}, @p{%%g}, @p{%%G}) of a double, or of a long double with the length
 * modifier @p L: takes the value apart from its bytes and writes it as an
 * infinity or NaN, in hexadecimal or in decimal.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{arg, const format_arg_t *, [in] The argument, in @p{arg->d} or
 *   @p{arg->ld}.}
 * @endtable
 *
 * @globals
 * @table
 * @row{double_layout, const float_format_t, The binary format of double}
 * @row{long_double_layout, const float_format_t, That of long double}
 * @endtable
 *
 * @locals
 * @table
 * @row{value, float_bytes_t, The value and its bytes}
 * @row{x, format_float_t, The value taken apart}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_01}: If @p{spec->length}
 *   is @p{FORMAT_LENGTH_BIG_L}, @p{__libc_format_float()} shall convert
 *   @p{arg->ld} in the long double format of the target, the x87 extended
 *   format on x86_64 and IEEE 754 binary128 on arm64.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_01}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02}: If the value is an
 *   infinity or a NaN, @p{__libc_format_float()} shall write it as
 *   @p put_special() does.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_029}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_01,
 *     LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02,
 *     LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_03}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_03}: If the value is
 *   finite or 0 and @p{spec->conversion} is @p{'a'} or @p{'A'},
 *   @p{__libc_format_float()} shall write it as @p put_hex() does.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_01,
 *     LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02,
 *     LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_04}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_04}: If the value is
 *   finite or 0 and @p{spec->conversion} is neither @p{'a'} nor @p{'A'},
 *   @p{__libc_format_float()} shall write it as @p put_decimal() does.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_01,
 *     LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02,
 *     LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_05}: If @p{spec->length}
 *   is not @p{FORMAT_LENGTH_BIG_L}, @p{__libc_format_float()} shall convert
 *   @p{arg->d} as an IEEE 754 binary64 double.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_01}: If @p{spec->length}
 *   is @p{FORMAT_LENGTH_BIG_L}, @p{__libc_format_float()} shall set
 *   @p{value.ld} to @p{arg->ld} and call @p decompose() once with the address
 *   of @p{long_double_layout}, @p{value.bytes} and the address of @p x.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_01,
 *     HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02,
 *     HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_03,
 *     HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_04}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02}: If @p{spec->length}
 *   is not @p{FORMAT_LENGTH_BIG_L}, @p{__libc_format_float()} shall set
 *   @p{value.d} to @p{arg->d} and call @p decompose() once with the address of
 *   @p{double_layout}, @p{value.bytes} and the address of @p x.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02,
 *     HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_03,
 *     HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_04,
 *     HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_05}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_03}: If @p{x.class} is
 *   @p{FORMAT_CLASS_INFINITY} or @p{FORMAT_CLASS_NAN},
 *   @p{__libc_format_float()} shall call @p put_special() once with @p st,
 *   @p spec and the address of @p x.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_04}: If @p{x.class} is
 *   neither, and @p{spec->conversion} is @p{'a'} or @p{'A'},
 *   @p{__libc_format_float()} shall call @p put_hex() once with @p st, @p spec
 *   and the address of @p x.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_03}
 * - @llrid{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_05}: If @p{x.class} is
 *   neither, and @p{spec->conversion} is neither @p{'a'} nor @p{'A'},
 *   @p{__libc_format_float()} shall call @p put_decimal() once with @p st,
 *   @p spec and the address of @p x.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_04}
 *
 * @design
 * 1. If @p{spec->length} is equal to @p{FORMAT_LENGTH_BIG_L}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_01}
 *    1. Set @p{value.ld} to @p{arg->ld}.
 *    2. Call @p decompose() with the arguments @p{&long_double_layout},
 *       @p{value.bytes} and @p{&x}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_02}
 *    1. Set @p{value.d} to @p{arg->d}.
 *    2. Call @p decompose() with the arguments @p{&double_layout},
 *       @p{value.bytes} and @p{&x}.
 * 3. If @p{x.class} is equal to @p{FORMAT_CLASS_INFINITY} or @p{x.class} is
 *    equal to @p{FORMAT_CLASS_NAN}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_03}
 *    1. Call @p put_special() with the arguments @p st, @p spec and @p{&x}.
 * 4. Otherwise, if @p{spec->conversion} is equal to @p{'a'} or
 *    @p{spec->conversion} is equal to @p{'A'}:
 *    @llrref{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_04}
 *    1. Call @p put_hex() with the arguments @p st, @p spec and @p{&x}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_05}
 *    1. Call @p put_decimal() with the arguments @p st, @p spec and @p{&x}.
 *
 * @calls
 * - decompose()
 * - put_special()
 * - put_hex()
 * - put_decimal()
 */
void __libc_format_float(format_state_t *st, const format_spec_t *spec,
                         const format_arg_t *arg)
{
    float_bytes_t value;
    format_float_t x;

    if (spec->length == FORMAT_LENGTH_BIG_L) {
        value.ld = arg->ld;
        decompose(&long_double_layout, value.bytes, &x);
    } else {
        value.d = arg->d;
        decompose(&double_layout, value.bytes, &x);
    }
    if ((x.class == FORMAT_CLASS_INFINITY) || (x.class == FORMAT_CLASS_NAN)) {
        put_special(st, spec, &x);
    } else if ((spec->conversion == 'a') || (spec->conversion == 'A')) {
        put_hex(st, spec, &x);
    } else {
        put_decimal(st, spec, &x);
    }
}
