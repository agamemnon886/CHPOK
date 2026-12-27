/*
 * This file is part of the SoftFloat IEEE Floating-Point Arithmetic Package,
 * Release 3e, by John R. Hauser.
 *
 * Copyright 2011, 2012, 2013, 2014, 2015, 2016, 2017 The Regents of the
 * University of California.  All rights reserved.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *  1. Redistributions of source code must retain the above copyright notice,
 *     this list of conditions, and the following disclaimer.
 *
 *  2. Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions, and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 *  3. Neither the name of the University nor the names of its contributors may
 *     be used to endorse or promote products derived from this software without
 *     specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS "AS IS", AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE, ARE
 * DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: ported from Berkeley SoftFloat 3e
 * (source/f32_to_f128.c, f64_to_f128.c, f128_to_f32.c, f128_to_f64.c,
 * f128_to_i32_r_minMag.c, f128_to_i64_r_minMag.c, f128_to_ui32_r_minMag.c,
 * f128_to_ui64_r_minMag.c, i32_to_f128.c, i64_to_f128.c, ui32_to_f128.c and
 * ui64_to_f128.c) to libpok's mathematical library
 * (libpok/libm/arm64/softfloat), in one file: the functions have the names that
 * the compiler calls, __extendsftf2() ... __floatunditf(); the conversions to
 * integers return the types of the compiler's interface and always raise the
 * inexact exception (their argument exact is left out, true); __fixtfdi()
 * compares two unsigned integers where f128_to_i64_r_minMag() compared a signed
 * one with an unsigned one; the exponent isn't limited before the rounding,
 * which an int_fast16_t of 64 bits doesn't need; the exceptions are the flags
 * of FPSR, through feraiseexcept(), instead of the variable of SoftFloat; the
 * names of the external functions are reserved ones (__sf_ for softfloat_); the
 * structures and the unions are the typedefs of softfloat.h; the switches of
 * the configuration are resolved (SOFTFLOAT_FAST_INT64, little endian); the
 * file and the functions have Doxygen headers, with their requirements. One
 * space on each side of the binary operators, also in the code that the
 * comments quote; the bodies of if, else and loops are in braces; if and else
 * instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * The conversions of long double on arm64, binary128 numbers, in software: the
 * functions that the compiler calls to convert them from and to float, double
 * and the integers (libm, from Berkeley SoftFloat 3e).
 */

#include <fenv.h>
#include <stdbool.h>
#include <stdint.h>

#include "softfloat.h"

/**
 * @funcname __extendsftf2
 *
 * @description
 * Converts a float to a long double, which is exact: the function that the
 * compiler calls for this conversion, which arm64 has no instruction for
 * (SoftFloat's f32_to_f128()).
 *
 * @params
 * @table
 * @row{a, float32_t, [in] The number.}
 * @endtable
 *
 * @return The long double with the value of @p a, or a quiet NaN for a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui32_f32_t, @p a and its bits}
 * @row{uiA, uint_fast32_t, The bits of @p{a}}
 * @row{sign, bool, The sign of @p{a}: true if it is negative}
 * @row{exp, int_fast16_t, The biased exponent of @p a, then that of its
 *   normalized significand less 1}
 * @row{frac, uint_fast32_t, The fraction of @p a, then its normalized
 *   significand}
 * @row{commonNaN, sf_common_nan_t, @p a as a NaN of no format}
 * @row{uiZ, sf_uint128_t, The bits of the result}
 * @row{normExpSig, sf_exp16_sig32_t, A subnormal @p a, normalized}
 * @row{uZ, sf_ui128_f128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___EXTENDSFTF2_01}: If @p a is not a NaN,
 *   @p{__extendsftf2()} shall return the long double with the value and the
 *   sign of @p a, a zero or an infinity included, and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___EXTENDSFTF2_01,
 *     LLRQ_LIBM_CONV___EXTENDSFTF2_03, LLRQ_LIBM_CONV___EXTENDSFTF2_04,
 *     LLRQ_LIBM_CONV___EXTENDSFTF2_05, LLRQ_LIBM_CONV___EXTENDSFTF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___EXTENDSFTF2_02}: If @p a is a quiet NaN,
 *   @p{__extendsftf2()} shall return the quiet NaN with the sign of @p a whose
 *   fraction is that of @p a followed by bits 0, and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___EXTENDSFTF2_01,
 *     LLRQ_LIBM_CONV___EXTENDSFTF2_02}
 * - @hlrid{HLRQ_LIBM_CONV___EXTENDSFTF2_03}: If @p a is a signaling NaN,
 *   @p{__extendsftf2()} shall return the quiet NaN with the sign of @p a whose
 *   fraction is that of @p a, with its upper bit set, followed by bits 0, and
 *   raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___EXTENDSFTF2_01,
 *     LLRQ_LIBM_CONV___EXTENDSFTF2_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___EXTENDSFTF2_01}: @p{__extendsftf2()} shall take
 *   from the bits of @p a its sign @p sign, its biased exponent @p exp and its
 *   fraction @p frac.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDSFTF2_01,
 *     HLRQ_LIBM_CONV___EXTENDSFTF2_02, HLRQ_LIBM_CONV___EXTENDSFTF2_03}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDSFTF2_02}: If @p exp is 0xFF and @p frac is
 *   not 0, @p{__extendsftf2()} shall call @p{__sf_f32UIToCommonNaN()} once with
 *   the bits of @p a, then @p{__sf_commonNaNToF128UI()} once with the NaN that
 *   it stores, and return the number whose bits are its result.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDSFTF2_02,
 *     HLRQ_LIBM_CONV___EXTENDSFTF2_03}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDSFTF2_03}: If @p exp is 0xFF and @p frac is
 *   0, @p{__extendsftf2()} shall return the infinity with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDSFTF2_01}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDSFTF2_04}: If @p exp and @p frac are 0,
 *   @p{__extendsftf2()} shall return the zero with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDSFTF2_01}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDSFTF2_05}: If @p exp is 0 and @p frac is not
 *   0, @p{__extendsftf2()} shall call @p{__sf_normSubnormalF32Sig()} once with
 *   @p frac, and set @p exp to the exponent of its result less 1 and @p frac to
 *   its significand.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDSFTF2_01}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDSFTF2_06}: If @p exp is not 0xFF and @p exp
 *   or @p frac is not 0, @p{__extendsftf2()} shall return the number with the
 *   sign @p sign, whose bits are @p{packToF128UI64( sign, exp + 0x3F80,
 *   (uint_fast64_t) frac << 25 )}, with @p exp and @p frac normalized if @p exp
 *   was 0, and 64 bits 0.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDSFTF2_01}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_01}
 * 2. Set @p uiA to @p uA.ui. @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_01}
 * 3. Set @p sign to @p{signF32UI( uiA )}.
 *    @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_01}
 * 4. Set @p exp to @p{expF32UI( uiA )}.
 *    @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_01}
 * 5. Set @p frac to @p{fracF32UI( uiA )}.
 *    @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_01}
 * 6. If @p exp is equal to @p{0xFF}: @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_02},
 *    @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_03}
 *    1. If @p frac is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_02}
 *       1. Call @p{__sf_f32UIToCommonNaN()} with the arguments @p uiA and
 *          @p{&commonNaN}.
 *       2. Call @p{__sf_commonNaNToF128UI()} with the argument @p{&commonNaN},
 *          and store the result in @p uiZ.
 *    2. Otherwise: @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_03}
 *       1. Set @p uiZ.v64 to @p{packToF128UI64( sign, 0x7FFF, 0 )}.
 *       2. Set @p uiZ.v0 to @p 0.
 *    3. Go to the label @p uiZ.
 * 7. If @p exp is equal to @p 0: @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_04},
 *    @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_05}
 *    1. If @p frac is equal to @p 0: @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_04}
 *       1. Set @p uiZ.v64 to @p{packToF128UI64( sign, 0, 0 )}.
 *       2. Set @p uiZ.v0 to @p 0.
 *       3. Go to the label @p uiZ.
 *    2. Call @p{__sf_normSubnormalF32Sig()} with the argument @p frac, and
 *       store the result in @p normExpSig.
 *       @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_05}
 *    3. Set @p exp to @p{normExpSig.exp - 1}.
 *       @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_05}
 *    4. Set @p frac to @p normExpSig.sig.
 *       @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_05}
 * 8. Set @p uiZ.v64 to @p{packToF128UI64( sign, exp + 0x3F80, (uint_fast64_t)
 *    frac << 25 )}. @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_06}
 * 9. Set @p uiZ.v0 to @p 0. @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_06}
 * 10. Label @p{uiZ}: @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_02},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_03},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_04},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_06}
 * 11. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_02},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_03},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_04},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_06}
 * 12. Return @p uZ.f. @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_02},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_03},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_04},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDSFTF2_06}
 *
 * @calls
 * - `__sf_f32UIToCommonNaN()`
 * - `__sf_commonNaNToF128UI()`
 * - `__sf_normSubnormalF32Sig()`
 */
float128_t __extendsftf2( float32_t a )
{
    sf_ui32_f32_t uA;
    uint_fast32_t uiA;
    bool sign;
    int_fast16_t exp;
    uint_fast32_t frac;
    sf_common_nan_t commonNaN;
    sf_uint128_t uiZ;
    sf_exp16_sig32_t normExpSig;
    sf_ui128_f128_t uZ;

    uA.f = a;
    uiA = uA.ui;
    sign = signF32UI( uiA );
    exp = expF32UI( uiA );
    frac = fracF32UI( uiA );
    if ( exp == 0xFF ) {
        if ( frac ) {
            __sf_f32UIToCommonNaN( uiA, &commonNaN );
            uiZ = __sf_commonNaNToF128UI( &commonNaN );
        } else {
            uiZ.v64 = packToF128UI64( sign, 0x7FFF, 0 );
            uiZ.v0 = 0;
        }
        goto uiZ;
    }
    if ( ! exp ) {
        if ( ! frac ) {
            uiZ.v64 = packToF128UI64( sign, 0, 0 );
            uiZ.v0 = 0;
            goto uiZ;
        }
        normExpSig = __sf_normSubnormalF32Sig( frac );
        exp = normExpSig.exp - 1;
        frac = normExpSig.sig;
    }
    uiZ.v64 = packToF128UI64( sign, exp + 0x3F80, (uint_fast64_t) frac << 25 );
    uiZ.v0 = 0;
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __extenddftf2
 *
 * @description
 * Converts a double to a long double, which is exact: the function that the
 * compiler calls for this conversion, which arm64 has no instruction for
 * (SoftFloat's f64_to_f128()).
 *
 * @params
 * @table
 * @row{a, float64_t, [in] The number.}
 * @endtable
 *
 * @return The long double with the value of @p a, or a quiet NaN for a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui64_f64_t, @p a and its bits}
 * @row{uiA, uint_fast64_t, The bits of @p{a}}
 * @row{sign, bool, The sign of @p{a}: true if it is negative}
 * @row{exp, int_fast16_t, The biased exponent of @p a, then that of its
 *   normalized significand less 1}
 * @row{frac, uint_fast64_t, The fraction of @p a, then its normalized
 *   significand}
 * @row{commonNaN, sf_common_nan_t, @p a as a NaN of no format}
 * @row{uiZ, sf_uint128_t, The bits of the result}
 * @row{normExpSig, sf_exp16_sig64_t, A subnormal @p a, normalized}
 * @row{frac128, sf_uint128_t, The fraction of the result}
 * @row{uZ, sf_ui128_f128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___EXTENDDFTF2_01}: If @p a is not a NaN,
 *   @p{__extenddftf2()} shall return the long double with the value and the
 *   sign of @p a, a zero or an infinity included, and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___EXTENDDFTF2_01,
 *     LLRQ_LIBM_CONV___EXTENDDFTF2_03, LLRQ_LIBM_CONV___EXTENDDFTF2_04,
 *     LLRQ_LIBM_CONV___EXTENDDFTF2_05, LLRQ_LIBM_CONV___EXTENDDFTF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___EXTENDDFTF2_02}: If @p a is a quiet NaN,
 *   @p{__extenddftf2()} shall return the quiet NaN with the sign of @p a whose
 *   fraction is that of @p a followed by bits 0, and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___EXTENDDFTF2_01,
 *     LLRQ_LIBM_CONV___EXTENDDFTF2_02}
 * - @hlrid{HLRQ_LIBM_CONV___EXTENDDFTF2_03}: If @p a is a signaling NaN,
 *   @p{__extenddftf2()} shall return the quiet NaN with the sign of @p a whose
 *   fraction is that of @p a, with its upper bit set, followed by bits 0, and
 *   raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___EXTENDDFTF2_01,
 *     LLRQ_LIBM_CONV___EXTENDDFTF2_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___EXTENDDFTF2_01}: @p{__extenddftf2()} shall take
 *   from the bits of @p a its sign @p sign, its biased exponent @p exp and its
 *   fraction @p frac.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDDFTF2_01,
 *     HLRQ_LIBM_CONV___EXTENDDFTF2_02, HLRQ_LIBM_CONV___EXTENDDFTF2_03}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDDFTF2_02}: If @p exp is 0x7FF and @p frac is
 *   not 0, @p{__extenddftf2()} shall call @p{__sf_f64UIToCommonNaN()} once with
 *   the bits of @p a, then @p{__sf_commonNaNToF128UI()} once with the NaN that
 *   it stores, and return the number whose bits are its result.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDDFTF2_02,
 *     HLRQ_LIBM_CONV___EXTENDDFTF2_03}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDDFTF2_03}: If @p exp is 0x7FF and @p frac is
 *   0, @p{__extenddftf2()} shall return the infinity with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDDFTF2_01}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDDFTF2_04}: If @p exp and @p frac are 0,
 *   @p{__extenddftf2()} shall return the zero with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDDFTF2_01}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDDFTF2_05}: If @p exp is 0 and @p frac is not
 *   0, @p{__extenddftf2()} shall call @p{__sf_normSubnormalF64Sig()} once with
 *   @p frac, and set @p exp to the exponent of its result less 1 and @p frac to
 *   its significand.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDDFTF2_01}
 * - @llrid{LLRQ_LIBM_CONV___EXTENDDFTF2_06}: If @p exp is not 0x7FF and @p exp
 *   or @p frac is not 0, @p{__extenddftf2()} shall shift @p frac left by 60
 *   bits into the 128 bits of @p frac128 with @p{__sf_shortShiftLeft128()},
 *   called once, and return the number whose bits are
 *   @p{packToF128UI64( sign, exp + 0x3C00, frac128.v64 )} and @p frac128.v0,
 *   with @p exp and @p frac normalized if @p exp was 0.
 *   @traced_from{HLRQ_LIBM_CONV___EXTENDDFTF2_01}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_01}
 * 2. Set @p uiA to @p uA.ui. @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_01}
 * 3. Set @p sign to @p{signF64UI( uiA )}.
 *    @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_01}
 * 4. Set @p exp to @p{expF64UI( uiA )}.
 *    @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_01}
 * 5. Set @p frac to @p{fracF64UI( uiA )}.
 *    @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_01}
 * 6. If @p exp is equal to @p{0x7FF}: @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_02},
 *    @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_03}
 *    1. If @p frac is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_02}
 *       1. Call @p{__sf_f64UIToCommonNaN()} with the arguments @p uiA and
 *          @p{&commonNaN}.
 *       2. Call @p{__sf_commonNaNToF128UI()} with the argument @p{&commonNaN},
 *          and store the result in @p uiZ.
 *    2. Otherwise: @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_03}
 *       1. Set @p uiZ.v64 to @p{packToF128UI64( sign, 0x7FFF, 0 )}.
 *       2. Set @p uiZ.v0 to @p 0.
 *    3. Go to the label @p uiZ.
 * 7. If @p exp is equal to @p 0: @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_04},
 *    @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_05}
 *    1. If @p frac is equal to @p 0: @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_04}
 *       1. Set @p uiZ.v64 to @p{packToF128UI64( sign, 0, 0 )}.
 *       2. Set @p uiZ.v0 to @p 0.
 *       3. Go to the label @p uiZ.
 *    2. Call @p{__sf_normSubnormalF64Sig()} with the argument @p frac, and
 *       store the result in @p normExpSig.
 *       @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_05}
 *    3. Set @p exp to @p{normExpSig.exp - 1}.
 *       @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_05}
 *    4. Set @p frac to @p normExpSig.sig.
 *       @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_05}
 * 8. Call @p{__sf_shortShiftLeft128()} with the arguments @p 0, @p frac and
 *    @p 60, and store the result in @p frac128.
 *    @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_06}
 * 9. Set @p uiZ.v64 to @p{packToF128UI64( sign, exp + 0x3C00, frac128.v64 )}.
 *    @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_06}
 * 10. Set @p uiZ.v0 to @p frac128.v0. @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_06}
 * 11. Label @p{uiZ}: @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_02},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_03},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_04},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_06}
 * 12. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_02},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_03},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_04},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_06}
 * 13. Return @p uZ.f. @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_02},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_03},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_04},
 *     @llrref{LLRQ_LIBM_CONV___EXTENDDFTF2_06}
 *
 * @calls
 * - `__sf_f64UIToCommonNaN()`
 * - `__sf_commonNaNToF128UI()`
 * - `__sf_normSubnormalF64Sig()`
 * - `__sf_shortShiftLeft128()`
 */
float128_t __extenddftf2( float64_t a )
{
    sf_ui64_f64_t uA;
    uint_fast64_t uiA;
    bool sign;
    int_fast16_t exp;
    uint_fast64_t frac;
    sf_common_nan_t commonNaN;
    sf_uint128_t uiZ;
    sf_exp16_sig64_t normExpSig;
    sf_uint128_t frac128;
    sf_ui128_f128_t uZ;

    uA.f = a;
    uiA = uA.ui;
    sign = signF64UI( uiA );
    exp = expF64UI( uiA );
    frac = fracF64UI( uiA );
    if ( exp == 0x7FF ) {
        if ( frac ) {
            __sf_f64UIToCommonNaN( uiA, &commonNaN );
            uiZ = __sf_commonNaNToF128UI( &commonNaN );
        } else {
            uiZ.v64 = packToF128UI64( sign, 0x7FFF, 0 );
            uiZ.v0 = 0;
        }
        goto uiZ;
    }
    if ( ! exp ) {
        if ( ! frac ) {
            uiZ.v64 = packToF128UI64( sign, 0, 0 );
            uiZ.v0 = 0;
            goto uiZ;
        }
        normExpSig = __sf_normSubnormalF64Sig( frac );
        exp = normExpSig.exp - 1;
        frac = normExpSig.sig;
    }
    frac128 = __sf_shortShiftLeft128( 0, frac, 60 );
    uiZ.v64 = packToF128UI64( sign, exp + 0x3C00, frac128.v64 );
    uiZ.v0 = frac128.v0;
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __trunctfsf2
 *
 * @description
 * Converts a long double to a float, rounded in the current rounding direction:
 * the function that the compiler calls for this conversion, which arm64 has no
 * instruction for (SoftFloat's f128_to_f32()).
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The number.}
 * @endtable
 *
 * @return The float nearest to @p a in the rounding direction, an infinity or a
 * quiet NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{sign, bool, The sign of @p{a}: true if it is negative}
 * @row{exp, int_fast32_t, The biased exponent of @p a, then the exponent for
 *   the rounding}
 * @row{frac64, uint_fast64_t, The upper bits of the fraction of @p{a}}
 * @row{commonNaN, sf_common_nan_t, @p a as a NaN of no format}
 * @row{uiZ, uint_fast32_t, The bits of a result that is not rounded}
 * @row{frac32, uint_fast32_t, The fraction of @p a, for the rounding}
 * @row{uZ, sf_ui32_f32_t, A result that is not rounded}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFSF2_01}: If @p a is finite and is a float,
 *   @p{__trunctfsf2()} shall return it, with the sign of @p a, and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFSF2_01, LLRQ_LIBM_CONV___TRUNCTFSF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFSF2_05, LLRQ_LIBM_CONV___TRUNCTFSF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFSF2_02}: If @p a is finite and is not a
 *   float and is not below the least normal float in magnitude, and if, rounded
 *   in the current rounding direction, it is not above the largest finite float
 *   in magnitude, @p{__trunctfsf2()} shall return it rounded and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFSF2_01, LLRQ_LIBM_CONV___TRUNCTFSF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFSF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFSF2_03}: If @p a is finite and is below the
 *   least normal float in magnitude and is not a float, @p{__trunctfsf2()}
 *   shall return it rounded to a multiple of the least subnormal float in the
 *   current rounding direction, and raise @p{FE_UNDERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFSF2_01, LLRQ_LIBM_CONV___TRUNCTFSF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFSF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFSF2_04}: If @p a is finite and, rounded to
 *   24 bits in the current rounding direction, is above the largest finite
 *   float in magnitude, and the direction is @p{FE_TONEAREST} or the one toward
 *   the infinity with the sign of @p a, @p{__trunctfsf2()} shall return that
 *   infinity and raise @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFSF2_01, LLRQ_LIBM_CONV___TRUNCTFSF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFSF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFSF2_05}: If @p a is finite and, rounded to
 *   24 bits in the current rounding direction, is above the largest finite
 *   float in magnitude, and the direction is @p{FE_TOWARDZERO} or the one away
 *   from the infinity with the sign of @p a, @p{__trunctfsf2()} shall return
 *   the largest finite float with that sign and raise @p{FE_OVERFLOW} and
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFSF2_01, LLRQ_LIBM_CONV___TRUNCTFSF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFSF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFSF2_06}: If @p a is an infinity,
 *   @p{__trunctfsf2()} shall return the infinity with its sign and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFSF2_01, LLRQ_LIBM_CONV___TRUNCTFSF2_03}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFSF2_07}: If @p a is a quiet NaN,
 *   @p{__trunctfsf2()} shall return the quiet NaN with the sign of @p a whose
 *   fraction is the upper bits of that of @p a, and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFSF2_01, LLRQ_LIBM_CONV___TRUNCTFSF2_02}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFSF2_08}: If @p a is a signaling NaN,
 *   @p{__trunctfsf2()} shall return the quiet NaN with the sign of @p a whose
 *   fraction is the upper bits of that of @p a, with its upper bit set, and
 *   raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFSF2_01, LLRQ_LIBM_CONV___TRUNCTFSF2_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFSF2_01}: @p{__trunctfsf2()} shall take from
 *   the bits of @p a its upper and lower 64 bits, @p uiA64 and @p uiA0, its
 *   sign @p sign, its biased exponent @p exp and the upper 48 bits of its
 *   fraction, @p frac64, with bit 0 set if @p uiA0 is not 0.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFSF2_01,
 *     HLRQ_LIBM_CONV___TRUNCTFSF2_02, HLRQ_LIBM_CONV___TRUNCTFSF2_03,
 *     HLRQ_LIBM_CONV___TRUNCTFSF2_04, HLRQ_LIBM_CONV___TRUNCTFSF2_05,
 *     HLRQ_LIBM_CONV___TRUNCTFSF2_06, HLRQ_LIBM_CONV___TRUNCTFSF2_07,
 *     HLRQ_LIBM_CONV___TRUNCTFSF2_08}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFSF2_02}: If @p exp is 0x7FFF and @p frac64
 *   is not 0, @p{__trunctfsf2()} shall call @p{__sf_f128UIToCommonNaN()} once
 *   with @p uiA64 and @p uiA0, then @p{__sf_commonNaNToF32UI()} once with the
 *   NaN that it stores, and return the number whose bits are its result.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFSF2_07,
 *     HLRQ_LIBM_CONV___TRUNCTFSF2_08}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFSF2_03}: If @p exp is 0x7FFF and @p frac64
 *   is 0, @p{__trunctfsf2()} shall return the infinity with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFSF2_06}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFSF2_04}: If @p exp is not 0x7FFF,
 *   @p{__trunctfsf2()} shall set @p frac32 to @p frac64 shifted right by 18
 *   bits with @p{__sf_shortShiftRightJam64()}, called once.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFSF2_01,
 *     HLRQ_LIBM_CONV___TRUNCTFSF2_02, HLRQ_LIBM_CONV___TRUNCTFSF2_03,
 *     HLRQ_LIBM_CONV___TRUNCTFSF2_04, HLRQ_LIBM_CONV___TRUNCTFSF2_05}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFSF2_05}: If @p exp and @p frac32 are 0,
 *   @p{__trunctfsf2()} shall return the zero with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFSF2_01}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFSF2_06}: If @p exp is not 0x7FFF and @p exp
 *   or @p frac32 is not 0, @p{__trunctfsf2()} shall call
 *   @p{__sf_roundPackToF32()} once with @p sign, @p{exp - 0x3F81} and
 *   @p{frac32 | 0x40000000}, and return its result.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFSF2_01,
 *     HLRQ_LIBM_CONV___TRUNCTFSF2_02, HLRQ_LIBM_CONV___TRUNCTFSF2_03,
 *     HLRQ_LIBM_CONV___TRUNCTFSF2_04, HLRQ_LIBM_CONV___TRUNCTFSF2_05}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_01}
 * 4. Set @p sign to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_01}
 * 5. Set @p exp to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_01}
 * 6. Set @p frac64 to @p{fracF128UI64( uiA64 ) | (uiA0 != 0)}.
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_01}
 * 7. If @p exp is equal to @p{0x7FFF}: @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_02},
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_03}
 *    1. If @p frac64 is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_02}
 *       1. Call @p{__sf_f128UIToCommonNaN()} with the arguments @p uiA64,
 *          @p uiA0 and @p{&commonNaN}.
 *       2. Call @p{__sf_commonNaNToF32UI()} with the argument @p{&commonNaN},
 *          and store the result in @p uiZ.
 *    2. Otherwise: @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_03}
 *       1. Set @p uiZ to @p{packToF32UI( sign, 0xFF, 0 )}.
 *    3. Go to the label @p uiZ.
 * 8. Call @p{__sf_shortShiftRightJam64()} with the arguments @p frac64 and
 *    @p 18, and store the result in @p frac32.
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_04}
 * 9. If @p{exp | frac32} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_05}
 *    1. Set @p uiZ to @p{packToF32UI( sign, 0, 0 )}.
 *    2. Go to the label @p uiZ.
 * 10. Subtract @p{0x3F81} from @p exp. @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_06}
 * 11. Call @p{__sf_roundPackToF32()} with the arguments @p sign, @p exp and
 *     @p{frac32 | 0x40000000}, and return its result.
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_06}
 * 12. Label @p{uiZ}: @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_02},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_03},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_05}
 * 13. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_02},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_03},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_05}
 * 14. Return @p uZ.f. @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_02},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_03},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFSF2_05}
 *
 * @calls
 * - `__sf_f128UIToCommonNaN()`
 * - `__sf_commonNaNToF32UI()`
 * - `__sf_shortShiftRightJam64()`
 * - `__sf_roundPackToF32()`
 */
float32_t __trunctfsf2( float128_t a )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    bool sign;
    int_fast32_t exp;
    uint_fast64_t frac64;
    sf_common_nan_t commonNaN;
    uint_fast32_t uiZ, frac32;
    sf_ui32_f32_t uZ;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    sign = signF128UI64( uiA64 );
    exp = expF128UI64( uiA64 );
    frac64 = fracF128UI64( uiA64 ) | (uiA0 != 0);
    if ( exp == 0x7FFF ) {
        if ( frac64 ) {
            __sf_f128UIToCommonNaN( uiA64, uiA0, &commonNaN );
            uiZ = __sf_commonNaNToF32UI( &commonNaN );
        } else {
            uiZ = packToF32UI( sign, 0xFF, 0 );
        }
        goto uiZ;
    }
    frac32 = __sf_shortShiftRightJam64( frac64, 18 );
    if ( ! (exp | frac32) ) {
        uiZ = packToF32UI( sign, 0, 0 );
        goto uiZ;
    }
    exp -= 0x3F81;
    return __sf_roundPackToF32( sign, exp, frac32 | 0x40000000 );
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __trunctfdf2
 *
 * @description
 * Converts a long double to a double, rounded in the current rounding
 * direction: the function that the compiler calls for this conversion, which
 * arm64 has no instruction for (SoftFloat's f128_to_f64()).
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The number.}
 * @endtable
 *
 * @return The double nearest to @p a in the rounding direction, an infinity or
 * a quiet NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{sign, bool, The sign of @p{a}: true if it is negative}
 * @row{exp, int_fast32_t, The biased exponent of @p a, then the exponent for
 *   the rounding}
 * @row{frac64, uint_fast64_t, The upper bits of the fraction of @p{a}}
 * @row{frac0, uint_fast64_t, The lower 64 bits of the fraction of @p{a}}
 * @row{commonNaN, sf_common_nan_t, @p a as a NaN of no format}
 * @row{uiZ, uint_fast64_t, The bits of a result that is not rounded}
 * @row{frac128, sf_uint128_t, The fraction of @p a, for the rounding}
 * @row{uZ, sf_ui64_f64_t, A result that is not rounded}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFDF2_01}: If @p a is finite and is a double,
 *   @p{__trunctfdf2()} shall return it, with the sign of @p a, and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFDF2_01, LLRQ_LIBM_CONV___TRUNCTFDF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFDF2_05, LLRQ_LIBM_CONV___TRUNCTFDF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFDF2_02}: If @p a is finite and is not a
 *   double and is not below the least normal double in magnitude, and if,
 *   rounded in the current rounding direction, it is not above the largest
 *   finite double in magnitude, @p{__trunctfdf2()} shall return it rounded and
 *   raise @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFDF2_01, LLRQ_LIBM_CONV___TRUNCTFDF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFDF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFDF2_03}: If @p a is finite and is below the
 *   least normal double in magnitude and is not a double, @p{__trunctfdf2()}
 *   shall return it rounded to a multiple of the least subnormal double in the
 *   current rounding direction, and raise @p{FE_UNDERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFDF2_01, LLRQ_LIBM_CONV___TRUNCTFDF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFDF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFDF2_04}: If @p a is finite and, rounded to
 *   53 bits in the current rounding direction, is above the largest finite
 *   double in magnitude, and the direction is @p{FE_TONEAREST} or the one
 *   toward the infinity with the sign of @p a, @p{__trunctfdf2()} shall return
 *   that infinity and raise @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFDF2_01, LLRQ_LIBM_CONV___TRUNCTFDF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFDF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFDF2_05}: If @p a is finite and, rounded to
 *   53 bits in the current rounding direction, is above the largest finite
 *   double in magnitude, and the direction is @p{FE_TOWARDZERO} or the one away
 *   from the infinity with the sign of @p a, @p{__trunctfdf2()} shall return
 *   the largest finite double with that sign and raise @p{FE_OVERFLOW} and
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFDF2_01, LLRQ_LIBM_CONV___TRUNCTFDF2_04,
 *     LLRQ_LIBM_CONV___TRUNCTFDF2_06}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFDF2_06}: If @p a is an infinity,
 *   @p{__trunctfdf2()} shall return the infinity with its sign and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFDF2_01, LLRQ_LIBM_CONV___TRUNCTFDF2_03}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFDF2_07}: If @p a is a quiet NaN,
 *   @p{__trunctfdf2()} shall return the quiet NaN with the sign of @p a whose
 *   fraction is the upper bits of that of @p a, and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFDF2_01, LLRQ_LIBM_CONV___TRUNCTFDF2_02}
 * - @hlrid{HLRQ_LIBM_CONV___TRUNCTFDF2_08}: If @p a is a signaling NaN,
 *   @p{__trunctfdf2()} shall return the quiet NaN with the sign of @p a whose
 *   fraction is the upper bits of that of @p a, with its upper bit set, and
 *   raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___TRUNCTFDF2_01, LLRQ_LIBM_CONV___TRUNCTFDF2_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFDF2_01}: @p{__trunctfdf2()} shall take from
 *   the bits of @p a its upper and lower 64 bits, @p uiA64 and @p uiA0, its
 *   sign @p sign, its biased exponent @p exp and its fraction, @p frac64 (the
 *   upper 48 bits) and @p frac0 (the lower 64 bits).
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFDF2_01,
 *     HLRQ_LIBM_CONV___TRUNCTFDF2_02, HLRQ_LIBM_CONV___TRUNCTFDF2_03,
 *     HLRQ_LIBM_CONV___TRUNCTFDF2_04, HLRQ_LIBM_CONV___TRUNCTFDF2_05,
 *     HLRQ_LIBM_CONV___TRUNCTFDF2_06, HLRQ_LIBM_CONV___TRUNCTFDF2_07,
 *     HLRQ_LIBM_CONV___TRUNCTFDF2_08}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFDF2_02}: If @p exp is 0x7FFF and
 *   @p{frac64 | frac0} is not 0, @p{__trunctfdf2()} shall call
 *   @p{__sf_f128UIToCommonNaN()} once with @p uiA64 and @p uiA0, then
 *   @p{__sf_commonNaNToF64UI()} once with the NaN that it stores, and return
 *   the number whose bits are its result.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFDF2_07,
 *     HLRQ_LIBM_CONV___TRUNCTFDF2_08}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFDF2_03}: If @p exp is 0x7FFF and
 *   @p{frac64 | frac0} is 0, @p{__trunctfdf2()} shall return the infinity with
 *   the sign @p sign.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFDF2_06}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFDF2_04}: If @p exp is not 0x7FFF,
 *   @p{__trunctfdf2()} shall shift @p frac64 and @p frac0 left by 14 bits with
 *   @p{__sf_shortShiftLeft128()}, called once, and set @p frac64 to the upper
 *   half of the result, with bit 0 set if the lower half is not 0.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFDF2_01,
 *     HLRQ_LIBM_CONV___TRUNCTFDF2_02, HLRQ_LIBM_CONV___TRUNCTFDF2_03,
 *     HLRQ_LIBM_CONV___TRUNCTFDF2_04, HLRQ_LIBM_CONV___TRUNCTFDF2_05}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFDF2_05}: If @p exp and the shifted @p frac64
 *   are 0, @p{__trunctfdf2()} shall return the zero with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFDF2_01}
 * - @llrid{LLRQ_LIBM_CONV___TRUNCTFDF2_06}: If @p exp is not 0x7FFF and @p exp
 *   or the shifted @p frac64 is not 0, @p{__trunctfdf2()} shall call
 *   @p{__sf_roundPackToF64()} once with @p sign, @p{exp - 0x3C01} and
 *   @p{frac64 | 0x4000000000000000}, and return its result.
 *   @traced_from{HLRQ_LIBM_CONV___TRUNCTFDF2_01,
 *     HLRQ_LIBM_CONV___TRUNCTFDF2_02, HLRQ_LIBM_CONV___TRUNCTFDF2_03,
 *     HLRQ_LIBM_CONV___TRUNCTFDF2_04, HLRQ_LIBM_CONV___TRUNCTFDF2_05}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_01}
 * 4. Set @p sign to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_01}
 * 5. Set @p exp to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_01}
 * 6. Set @p frac64 to @p{fracF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_01}
 * 7. Set @p frac0 to @p uiA0. @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_01}
 * 8. If @p exp is equal to @p{0x7FFF}: @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_02},
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_03}
 *    1. If @p{frac64 | frac0} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_02}
 *       1. Call @p{__sf_f128UIToCommonNaN()} with the arguments @p uiA64,
 *          @p uiA0 and @p{&commonNaN}.
 *       2. Call @p{__sf_commonNaNToF64UI()} with the argument @p{&commonNaN},
 *          and store the result in @p uiZ.
 *    2. Otherwise: @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_03}
 *       1. Set @p uiZ to @p{packToF64UI( sign, 0x7FF, 0 )}.
 *    3. Go to the label @p uiZ.
 * 9. Call @p{__sf_shortShiftLeft128()} with the arguments @p frac64, @p frac0
 *    and @p 14, and store the result in @p frac128.
 *    @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_04}
 * 10. Set @p frac64 to @p{frac128.v64 | (frac128.v0 != 0)}.
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_04}
 * 11. If @p{exp | frac64} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_05}
 *     1. Set @p uiZ to @p{packToF64UI( sign, 0, 0 )}.
 *     2. Go to the label @p uiZ.
 * 12. Subtract @p{0x3C01} from @p exp. @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_06}
 * 13. Call @p{__sf_roundPackToF64()} with the arguments @p sign, @p exp and
 *     @p{frac64 | UINT64_C( 0x4000000000000000 )}, and return its result.
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_06}
 * 14. Label @p{uiZ}: @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_02},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_03},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_05}
 * 15. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_02},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_03},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_05}
 * 16. Return @p uZ.f. @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_02},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_03},
 *     @llrref{LLRQ_LIBM_CONV___TRUNCTFDF2_05}
 *
 * @calls
 * - `__sf_f128UIToCommonNaN()`
 * - `__sf_commonNaNToF64UI()`
 * - `__sf_shortShiftLeft128()`
 * - `__sf_roundPackToF64()`
 */
float64_t __trunctfdf2( float128_t a )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    bool sign;
    int_fast32_t exp;
    uint_fast64_t frac64, frac0;
    sf_common_nan_t commonNaN;
    uint_fast64_t uiZ;
    sf_uint128_t frac128;
    sf_ui64_f64_t uZ;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    sign = signF128UI64( uiA64 );
    exp = expF128UI64( uiA64 );
    frac64 = fracF128UI64( uiA64 );
    frac0 = uiA0;
    if ( exp == 0x7FFF ) {
        if ( frac64 | frac0 ) {
            __sf_f128UIToCommonNaN( uiA64, uiA0, &commonNaN );
            uiZ = __sf_commonNaNToF64UI( &commonNaN );
        } else {
            uiZ = packToF64UI( sign, 0x7FF, 0 );
        }
        goto uiZ;
    }
    frac128 = __sf_shortShiftLeft128( frac64, frac0, 14 );
    frac64 = frac128.v64 | (frac128.v0 != 0);
    if ( ! (exp | frac64) ) {
        uiZ = packToF64UI( sign, 0, 0 );
        goto uiZ;
    }
    exp -= 0x3C01;
    return
        __sf_roundPackToF64(
            sign, exp, frac64 | UINT64_C( 0x4000000000000000 ) );
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __fixtfsi
 *
 * @description
 * Converts a long double to a signed integer of 32 bits, rounded toward zero
 * whatever the rounding direction: the function that the compiler calls for
 * this conversion, which arm64 has no instruction for (SoftFloat's
 * f128_to_i32_r_minMag() with its argument @p{exact} true). A value out of the
 * range of the type is an invalid operation with a saturated result, and a NaN
 * one that gives 0, as for the instructions of arm64 that convert a double.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The number.}
 * @endtable
 *
 * @return @p a rounded toward zero, @p{INT32_MAX} or @p{INT32_MIN} if it is out
 * of range, or 0 for a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{exp, int_fast32_t, The biased exponent of @p{a}}
 * @row{sig64, uint_fast64_t, The upper bits of the significand of @p{a}}
 * @row{shiftDist, int_fast32_t, How far right @p sig64 is shifted for the units
 *   to be its bit 0, to the left if it is negative}
 * @row{sign, bool, The sign of @p{a}: true if it is negative}
 * @row{absZ, int_fast32_t, The magnitude of the result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFSI_01}: If @p a is an integer from
 *   @p{INT32_MIN} to @p{INT32_MAX}, @p{__fixtfsi()} shall return it (0 for a
 *   zero of either sign) and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFSI_01, LLRQ_LIBM_CONV___FIXTFSI_02,
 *     LLRQ_LIBM_CONV___FIXTFSI_04, LLRQ_LIBM_CONV___FIXTFSI_09,
 *     LLRQ_LIBM_CONV___FIXTFSI_10, LLRQ_LIBM_CONV___FIXTFSI_11,
 *     LLRQ_LIBM_CONV___FIXTFSI_12}
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFSI_02}: If @p a is finite and not an integer,
 *   and @p a rounded toward zero is from @p{INT32_MIN} to @p{INT32_MAX},
 *   @p{__fixtfsi()} shall return @p a rounded toward zero and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFSI_01, LLRQ_LIBM_CONV___FIXTFSI_03,
 *     LLRQ_LIBM_CONV___FIXTFSI_05, LLRQ_LIBM_CONV___FIXTFSI_09,
 *     LLRQ_LIBM_CONV___FIXTFSI_10, LLRQ_LIBM_CONV___FIXTFSI_11,
 *     LLRQ_LIBM_CONV___FIXTFSI_12}
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFSI_03}: If @p a is not a NaN and @p a rounded
 *   toward zero is above @p{INT32_MAX}, an infinity included, @p{__fixtfsi()}
 *   shall return @p{INT32_MAX} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFSI_01, LLRQ_LIBM_CONV___FIXTFSI_08}
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFSI_04}: If @p a is not a NaN and @p a rounded
 *   toward zero is below @p{INT32_MIN}, an infinity included, @p{__fixtfsi()}
 *   shall return @p{INT32_MIN} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFSI_01, LLRQ_LIBM_CONV___FIXTFSI_07}
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFSI_05}: If @p a is a NaN, quiet or signaling,
 *   @p{__fixtfsi()} shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFSI_01, LLRQ_LIBM_CONV___FIXTFSI_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_01}: @p{__fixtfsi()} shall take from the
 *   bits of @p a its sign @p sign, its biased exponent @p exp and the upper 48
 *   bits of its fraction, @p sig64, with bit 0 set if the lower 64 bits are not
 *   0, and set @p shiftDist to @p{0x402F - exp}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_01, HLRQ_LIBM_CONV___FIXTFSI_02,
 *     HLRQ_LIBM_CONV___FIXTFSI_03, HLRQ_LIBM_CONV___FIXTFSI_04,
 *     HLRQ_LIBM_CONV___FIXTFSI_05}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_02}: If @p shiftDist is 49 or more (the
 *   magnitude of @p a is below 1) and @p exp and @p sig64 are 0,
 *   @p{__fixtfsi()} shall return 0 without calling @p feraiseexcept().
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_01}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_03}: If @p shiftDist is 49 or more (the
 *   magnitude of @p a is below 1) and @p exp or @p sig64 is not 0,
 *   @p{__fixtfsi()} shall call @p feraiseexcept() once with @p{FE_INEXACT} and
 *   return 0.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_04}: If @p shiftDist is 17, @p a is
 *   negative and @p sig64 is 0, @p{__fixtfsi()} shall return @p{INT32_MIN}
 *   without calling @p feraiseexcept().
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_01}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_05}: If @p shiftDist is 17, @p a is
 *   negative and @p sig64 is not 0 and is less than 0x20000, @p{__fixtfsi()}
 *   shall call @p feraiseexcept() once with @p{FE_INEXACT} and return
 *   @p{INT32_MIN}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_06}: If @p exp is 0x7FFF and @p sig64 is
 *   not 0, @p{__fixtfsi()} shall call @p feraiseexcept() once with
 *   @p{FE_INVALID} and return @p{i32_fromNaN}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_05}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_07}: If @p shiftDist is less than 18, @p a
 *   is negative and not a NaN, and @p shiftDist is not 17 or @p sig64 is
 *   0x20000 or more, @p{__fixtfsi()} shall call @p feraiseexcept() once with
 *   @p{FE_INVALID} and return @p{i32_fromNegOverflow}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_04}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_08}: If @p shiftDist is less than 18 and
 *   @p a is positive and not a NaN, @p{__fixtfsi()} shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return
 *   @p{i32_fromPosOverflow}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_03}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_09}: If @p shiftDist is from 18 to 48,
 *   @p{__fixtfsi()} shall set bit 48 of @p sig64 and set @p absZ to @p sig64
 *   shifted right by @p shiftDist bits.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_01, HLRQ_LIBM_CONV___FIXTFSI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_10}: If and only if @p shiftDist is from 18
 *   to 48 and a bit shifted out of @p sig64 is not 0, @p{__fixtfsi()} shall
 *   call @p feraiseexcept() once with @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_01, HLRQ_LIBM_CONV___FIXTFSI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_11}: If @p shiftDist is from 18 to 48 and
 *   @p a is negative, @p{__fixtfsi()} shall return @p{-absZ}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_01, HLRQ_LIBM_CONV___FIXTFSI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFSI_12}: If @p shiftDist is from 18 to 48 and
 *   @p a is positive, @p{__fixtfsi()} shall return @p absZ.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFSI_01, HLRQ_LIBM_CONV___FIXTFSI_02}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_CONV___FIXTFSI_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_CONV___FIXTFSI_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_CONV___FIXTFSI_01}
 * 4. Set @p exp to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXTFSI_01}
 * 5. Set @p sig64 to @p{fracF128UI64( uiA64 ) | (uiA0 != 0)}.
 *    @llrref{LLRQ_LIBM_CONV___FIXTFSI_01}
 * 6. Set @p shiftDist to @p{0x402F - exp}. @llrref{LLRQ_LIBM_CONV___FIXTFSI_01}
 * 7. If @p shiftDist is greater than or equal to @p 49:
 *    @llrref{LLRQ_LIBM_CONV___FIXTFSI_02}, @llrref{LLRQ_LIBM_CONV___FIXTFSI_03}
 *    1. If @p{exp | sig64} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___FIXTFSI_03}
 *       1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *    2. Return @p 0.
 * 8. Set @p sign to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXTFSI_01}
 * 9. If @p shiftDist is less than @p 18: @llrref{LLRQ_LIBM_CONV___FIXTFSI_04},
 *    @llrref{LLRQ_LIBM_CONV___FIXTFSI_05},
 *    @llrref{LLRQ_LIBM_CONV___FIXTFSI_06},
 *    @llrref{LLRQ_LIBM_CONV___FIXTFSI_07}, @llrref{LLRQ_LIBM_CONV___FIXTFSI_08}
 *    1. If @p sign is true, @p shiftDist is equal to @p 17 and @p sig64 is less
 *       than @p{UINT64_C( 0x0000000000020000 )}:
 *       @llrref{LLRQ_LIBM_CONV___FIXTFSI_04},
 *       @llrref{LLRQ_LIBM_CONV___FIXTFSI_05}
 *       1. If @p sig64 is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_CONV___FIXTFSI_05}
 *          1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *       2. Return @p{-0x7FFFFFFF - 1}.
 *    2. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *       @llrref{LLRQ_LIBM_CONV___FIXTFSI_06},
 *       @llrref{LLRQ_LIBM_CONV___FIXTFSI_07},
 *       @llrref{LLRQ_LIBM_CONV___FIXTFSI_08}
 *    3. If @p exp is equal to @p{0x7FFF} and @p sig64 is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___FIXTFSI_06}
 *       1. Return @p{i32_fromNaN}.
 *    4. Otherwise, if @p sign is true: @llrref{LLRQ_LIBM_CONV___FIXTFSI_07}
 *       1. Return @p{i32_fromNegOverflow}.
 *    5. Otherwise: @llrref{LLRQ_LIBM_CONV___FIXTFSI_08}
 *       1. Return @p{i32_fromPosOverflow}.
 * 10. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sig64.
 *     @llrref{LLRQ_LIBM_CONV___FIXTFSI_09}
 * 11. Set @p absZ to @p{sig64 >> shiftDist}.
 *     @llrref{LLRQ_LIBM_CONV___FIXTFSI_09}
 * 12. If @p{(uint_fast64_t) (uint_fast32_t) absZ << shiftDist} is not equal to
 *     @p{sig64}: @llrref{LLRQ_LIBM_CONV___FIXTFSI_10}
 *     1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 * 13. If @p sign is true: @llrref{LLRQ_LIBM_CONV___FIXTFSI_11}
 *     1. Return @p{-absZ}.
 * 14. Otherwise: @llrref{LLRQ_LIBM_CONV___FIXTFSI_12}
 *     1. Return @p absZ.
 *
 * @calls
 * - feraiseexcept()
 */
int32_t __fixtfsi( float128_t a )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    int_fast32_t exp;
    uint_fast64_t sig64;
    int_fast32_t shiftDist;
    bool sign;
    int_fast32_t absZ;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    exp = expF128UI64( uiA64 );
    sig64 = fracF128UI64( uiA64 ) | (uiA0 != 0);
    shiftDist = 0x402F - exp;
    if ( 49 <= shiftDist ) {
        if ( exp | sig64 ) {
            (void) feraiseexcept( FE_INEXACT );
        }
        return 0;
    }
    sign = signF128UI64( uiA64 );
    if ( shiftDist < 18 ) {
        if (
            sign && (shiftDist == 17)
                && (sig64 < UINT64_C( 0x0000000000020000 ))
        ) {
            if ( sig64 ) {
                (void) feraiseexcept( FE_INEXACT );
            }
            return -0x7FFFFFFF - 1;
        }
        (void) feraiseexcept( FE_INVALID );
        if ( (exp == 0x7FFF) && sig64 ) {
            return i32_fromNaN;
        } else if ( sign ) {
            return i32_fromNegOverflow;
        } else {
            return i32_fromPosOverflow;
        }
    }
    sig64 |= UINT64_C( 0x0001000000000000 );
    absZ = sig64 >> shiftDist;
    if ( (uint_fast64_t) (uint_fast32_t) absZ << shiftDist != sig64 ) {
        (void) feraiseexcept( FE_INEXACT );
    }
    if ( sign ) {
        return -absZ;
    } else {
        return absZ;
    }

}

/**
 * @funcname __fixtfdi
 *
 * @description
 * Converts a long double to a signed integer of 64 bits, rounded toward zero
 * whatever the rounding direction: the function that the compiler calls for
 * this conversion, which arm64 has no instruction for (SoftFloat's
 * f128_to_i64_r_minMag() with its argument @p{exact} true). A value out of the
 * range of the type is an invalid operation with a saturated result, and a NaN
 * one that gives 0, as for the instructions of arm64 that convert a double.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The number.}
 * @endtable
 *
 * @return @p a rounded toward zero, @p{INT64_MAX} or @p{INT64_MIN} if it is out
 * of range, or 0 for a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{sign, bool, The sign of @p{a}: true if it is negative}
 * @row{exp, int_fast32_t, The biased exponent of @p{a}}
 * @row{sig64, uint_fast64_t, The upper bits of the significand of @p{a}}
 * @row{sig0, uint_fast64_t, The lower 64 bits of the significand of @p{a}}
 * @row{shiftDist, int_fast32_t, How far right @p sig64 is shifted for the units
 *   to be its bit 0, to the left if it is negative}
 * @row{negShiftDist, int_fast8_t, The opposite of @p shiftDist, if it is
 *   negative}
 * @row{absZ, int_fast64_t, The magnitude of the result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFDI_01}: If @p a is an integer from
 *   @p{INT64_MIN} to @p{INT64_MAX}, @p{__fixtfdi()} shall return it (0 for a
 *   zero of either sign) and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFDI_01, LLRQ_LIBM_CONV___FIXTFDI_02,
 *     LLRQ_LIBM_CONV___FIXTFDI_07, LLRQ_LIBM_CONV___FIXTFDI_08,
 *     LLRQ_LIBM_CONV___FIXTFDI_09, LLRQ_LIBM_CONV___FIXTFDI_11,
 *     LLRQ_LIBM_CONV___FIXTFDI_12, LLRQ_LIBM_CONV___FIXTFDI_13,
 *     LLRQ_LIBM_CONV___FIXTFDI_14}
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFDI_02}: If @p a is finite and not an integer,
 *   and @p a rounded toward zero is from @p{INT64_MIN} to @p{INT64_MAX},
 *   @p{__fixtfdi()} shall return @p a rounded toward zero and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFDI_01, LLRQ_LIBM_CONV___FIXTFDI_03,
 *     LLRQ_LIBM_CONV___FIXTFDI_07, LLRQ_LIBM_CONV___FIXTFDI_08,
 *     LLRQ_LIBM_CONV___FIXTFDI_10, LLRQ_LIBM_CONV___FIXTFDI_11,
 *     LLRQ_LIBM_CONV___FIXTFDI_12, LLRQ_LIBM_CONV___FIXTFDI_13,
 *     LLRQ_LIBM_CONV___FIXTFDI_14}
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFDI_03}: If @p a is not a NaN and @p a rounded
 *   toward zero is above @p{INT64_MAX}, an infinity included, @p{__fixtfdi()}
 *   shall return @p{INT64_MAX} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFDI_01, LLRQ_LIBM_CONV___FIXTFDI_06}
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFDI_04}: If @p a is not a NaN and @p a rounded
 *   toward zero is below @p{INT64_MIN}, an infinity included, @p{__fixtfdi()}
 *   shall return @p{INT64_MIN} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFDI_01, LLRQ_LIBM_CONV___FIXTFDI_05}
 * - @hlrid{HLRQ_LIBM_CONV___FIXTFDI_05}: If @p a is a NaN, quiet or signaling,
 *   @p{__fixtfdi()} shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXTFDI_01, LLRQ_LIBM_CONV___FIXTFDI_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_01}: @p{__fixtfdi()} shall take from the
 *   bits of @p a its sign @p sign, its biased exponent @p exp and its fraction,
 *   @p sig64 (the upper 48 bits) and @p sig0 (the lower 64 bits), and set
 *   @p shiftDist to @p{0x402F - exp}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_01, HLRQ_LIBM_CONV___FIXTFDI_02,
 *     HLRQ_LIBM_CONV___FIXTFDI_03, HLRQ_LIBM_CONV___FIXTFDI_04,
 *     HLRQ_LIBM_CONV___FIXTFDI_05}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_02}: If @p uiA64 is 0xC03E000000000000 and
 *   @p sig0 is 0 (@p a is @p{INT64_MIN}), @p{__fixtfdi()} shall return
 *   @p{INT64_MIN} without calling @p feraiseexcept().
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_01}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_03}: If @p uiA64 is 0xC03E000000000000 and
 *   @p sig0 is not 0 and is less than 0x0002000000000000, @p{__fixtfdi()} shall
 *   call @p feraiseexcept() once with @p{FE_INEXACT} and return @p{INT64_MIN}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_04}: If @p exp is 0x7FFF and @p sig64 or
 *   @p sig0 is not 0, @p{__fixtfdi()} shall call @p feraiseexcept() once with
 *   @p{FE_INVALID} and return @p{i64_fromNaN}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_05}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_05}: If @p shiftDist is less than -14, @p a
 *   is negative and not a NaN, and @p uiA64 is not 0xC03E000000000000 or
 *   @p sig0 is 0x0002000000000000 or more, @p{__fixtfdi()} shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return
 *   @p{i64_fromNegOverflow}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_04}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_06}: If @p shiftDist is less than -14 and
 *   @p a is positive and not a NaN, @p{__fixtfdi()} shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return
 *   @p{i64_fromPosOverflow}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_03}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_07}: If @p shiftDist is from -14 to -1,
 *   @p{__fixtfdi()} shall set bit 48 of @p sig64 and shift the 128 bits of
 *   @p sig64 and @p sig0 left by @p{-shiftDist} bits, whose upper half is
 *   @p absZ.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_01, HLRQ_LIBM_CONV___FIXTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_08}: If and only if @p shiftDist is from
 *   -14 to -1 and the lower half of the shifted bits is not 0, @p{__fixtfdi()}
 *   shall call @p feraiseexcept() once with @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_01, HLRQ_LIBM_CONV___FIXTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_09}: If @p shiftDist is 49 or more (the
 *   magnitude of @p a is below 1) and @p exp, @p sig64 and @p sig0 are 0,
 *   @p{__fixtfdi()} shall return 0 without calling @p feraiseexcept().
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_01}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_10}: If @p shiftDist is 49 or more (the
 *   magnitude of @p a is below 1) and @p exp, @p sig64 or @p sig0 is not 0,
 *   @p{__fixtfdi()} shall call @p feraiseexcept() once with @p{FE_INEXACT} and
 *   return 0.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_11}: If @p shiftDist is from 0 to 48,
 *   @p{__fixtfdi()} shall set bit 48 of @p sig64 and set @p absZ to @p sig64
 *   shifted right by @p shiftDist bits.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_01, HLRQ_LIBM_CONV___FIXTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_12}: If and only if @p shiftDist is from 0
 *   to 48 and @p sig0 or a bit shifted out of @p sig64 is not 0,
 *   @p{__fixtfdi()} shall call @p feraiseexcept() once with @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_01, HLRQ_LIBM_CONV___FIXTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_13}: If @p shiftDist is from -14 to 48 and
 *   @p a is negative, @p{__fixtfdi()} shall return @p{-absZ}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_01, HLRQ_LIBM_CONV___FIXTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXTFDI_14}: If @p shiftDist is from -14 to 48 and
 *   @p a is positive, @p{__fixtfdi()} shall return @p absZ.
 *   @traced_from{HLRQ_LIBM_CONV___FIXTFDI_01, HLRQ_LIBM_CONV___FIXTFDI_02}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_CONV___FIXTFDI_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_CONV___FIXTFDI_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_CONV___FIXTFDI_01}
 * 4. Set @p sign to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXTFDI_01}
 * 5. Set @p exp to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXTFDI_01}
 * 6. Set @p sig64 to @p{fracF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXTFDI_01}
 * 7. Set @p sig0 to @p uiA0. @llrref{LLRQ_LIBM_CONV___FIXTFDI_01}
 * 8. Set @p shiftDist to @p{0x402F - exp}. @llrref{LLRQ_LIBM_CONV___FIXTFDI_01}
 * 9. If @p shiftDist is less than @p 0: @llrref{LLRQ_LIBM_CONV___FIXTFDI_02},
 *    @llrref{LLRQ_LIBM_CONV___FIXTFDI_03},
 *    @llrref{LLRQ_LIBM_CONV___FIXTFDI_04},
 *    @llrref{LLRQ_LIBM_CONV___FIXTFDI_05},
 *    @llrref{LLRQ_LIBM_CONV___FIXTFDI_06},
 *    @llrref{LLRQ_LIBM_CONV___FIXTFDI_07}, @llrref{LLRQ_LIBM_CONV___FIXTFDI_08}
 *    1. If @p shiftDist is less than @p -14:
 *       @llrref{LLRQ_LIBM_CONV___FIXTFDI_02},
 *       @llrref{LLRQ_LIBM_CONV___FIXTFDI_03},
 *       @llrref{LLRQ_LIBM_CONV___FIXTFDI_04},
 *       @llrref{LLRQ_LIBM_CONV___FIXTFDI_05},
 *       @llrref{LLRQ_LIBM_CONV___FIXTFDI_06}
 *       1. If @p uiA64 is equal to @p{UINT64_C( 0xC03E000000000000 )} and
 *          @p sig0 is less than @p{UINT64_C( 0x0002000000000000 )}:
 *          @llrref{LLRQ_LIBM_CONV___FIXTFDI_02},
 *          @llrref{LLRQ_LIBM_CONV___FIXTFDI_03}
 *          1. If @p sig0 is not equal to @p 0:
 *             @llrref{LLRQ_LIBM_CONV___FIXTFDI_03}
 *             1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *          2. Return @p{-INT64_C( 0x7FFFFFFFFFFFFFFF ) - 1}.
 *       2. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *          @llrref{LLRQ_LIBM_CONV___FIXTFDI_04},
 *          @llrref{LLRQ_LIBM_CONV___FIXTFDI_05},
 *          @llrref{LLRQ_LIBM_CONV___FIXTFDI_06}
 *       3. If @p exp is equal to @p{0x7FFF} and @p{sig64 | sig0} is not equal
 *          to @p 0: @llrref{LLRQ_LIBM_CONV___FIXTFDI_04}
 *          1. Return @p{i64_fromNaN}.
 *       4. Otherwise, if @p sign is true: @llrref{LLRQ_LIBM_CONV___FIXTFDI_05}
 *          1. Return @p{i64_fromNegOverflow}.
 *       5. Otherwise: @llrref{LLRQ_LIBM_CONV___FIXTFDI_06}
 *          1. Return @p{i64_fromPosOverflow}.
 *    2. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sig64.
 *       @llrref{LLRQ_LIBM_CONV___FIXTFDI_07}
 *    3. Set @p negShiftDist to @p{-shiftDist}.
 *       @llrref{LLRQ_LIBM_CONV___FIXTFDI_07}
 *    4. Set @p absZ to @p{sig64 << negShiftDist | sig0 >> (shiftDist & 63)}.
 *       @llrref{LLRQ_LIBM_CONV___FIXTFDI_07}
 *    5. If @p{(uint64_t) (sig0 << negShiftDist)} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___FIXTFDI_08}
 *       1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 * 10. Otherwise: @llrref{LLRQ_LIBM_CONV___FIXTFDI_09},
 *     @llrref{LLRQ_LIBM_CONV___FIXTFDI_10},
 *     @llrref{LLRQ_LIBM_CONV___FIXTFDI_11},
 *     @llrref{LLRQ_LIBM_CONV___FIXTFDI_12}
 *     1. If @p shiftDist is greater than or equal to @p 49:
 *        @llrref{LLRQ_LIBM_CONV___FIXTFDI_09},
 *        @llrref{LLRQ_LIBM_CONV___FIXTFDI_10}
 *        1. If @p{exp | sig64 | sig0} is not equal to @p 0:
 *           @llrref{LLRQ_LIBM_CONV___FIXTFDI_10}
 *           1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *        2. Return @p 0.
 *     2. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sig64.
 *        @llrref{LLRQ_LIBM_CONV___FIXTFDI_11}
 *     3. Set @p absZ to @p{sig64 >> shiftDist}.
 *        @llrref{LLRQ_LIBM_CONV___FIXTFDI_11}
 *     4. If @p sig0 is not equal to @p 0 or @p{(uint_fast64_t) absZ <<
 *        shiftDist} is not equal to @p{sig64}:
 *        @llrref{LLRQ_LIBM_CONV___FIXTFDI_12}
 *        1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 * 11. If @p sign is true: @llrref{LLRQ_LIBM_CONV___FIXTFDI_13}
 *     1. Return @p{-absZ}.
 * 12. Otherwise: @llrref{LLRQ_LIBM_CONV___FIXTFDI_14}
 *     1. Return @p absZ.
 *
 * @calls
 * - feraiseexcept()
 */
int64_t __fixtfdi( float128_t a )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    bool sign;
    int_fast32_t exp;
    uint_fast64_t sig64, sig0;
    int_fast32_t shiftDist;
    int_fast8_t negShiftDist;
    int_fast64_t absZ;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    sign = signF128UI64( uiA64 );
    exp = expF128UI64( uiA64 );
    sig64 = fracF128UI64( uiA64 );
    sig0 = uiA0;
    shiftDist = 0x402F - exp;
    if ( shiftDist < 0 ) {
        if ( shiftDist < -14 ) {
            if (
                   (uiA64 == UINT64_C( 0xC03E000000000000 ))
                && (sig0 < UINT64_C( 0x0002000000000000 ))
            ) {
                if ( sig0 ) {
                    (void) feraiseexcept( FE_INEXACT );
                }
                return -INT64_C( 0x7FFFFFFFFFFFFFFF ) - 1;
            }
            (void) feraiseexcept( FE_INVALID );
            if ( (exp == 0x7FFF) && (sig64 | sig0) ) {
                return i64_fromNaN;
            } else if ( sign ) {
                return i64_fromNegOverflow;
            } else {
                return i64_fromPosOverflow;
            }
        }
        sig64 |= UINT64_C( 0x0001000000000000 );
        negShiftDist = -shiftDist;
        absZ = sig64 << negShiftDist | sig0 >> (shiftDist & 63);
        if ( (uint64_t) (sig0 << negShiftDist) ) {
            (void) feraiseexcept( FE_INEXACT );
        }
    } else {
        if ( 49 <= shiftDist ) {
            if ( exp | sig64 | sig0 ) {
                (void) feraiseexcept( FE_INEXACT );
            }
            return 0;
        }
        sig64 |= UINT64_C( 0x0001000000000000 );
        absZ = sig64 >> shiftDist;
        if ( sig0 || ((uint_fast64_t) absZ << shiftDist != sig64) ) {
            (void) feraiseexcept( FE_INEXACT );
        }
    }
    if ( sign ) {
        return -absZ;
    } else {
        return absZ;
    }

}

/**
 * @funcname __fixunstfsi
 *
 * @description
 * Converts a long double to an unsigned integer of 32 bits, rounded toward zero
 * whatever the rounding direction: the function that the compiler calls for
 * this conversion, which arm64 has no instruction for (SoftFloat's
 * f128_to_ui32_r_minMag() with its argument @p{exact} true). A value out of the
 * range of the type is an invalid operation with a saturated result, and a NaN
 * one that gives 0, as for the instructions of arm64 that convert a double.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The number.}
 * @endtable
 *
 * @return @p a rounded toward zero, @p{UINT32_MAX} if it is above the range, 0
 * if it is below the range, or 0 for a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{exp, int_fast32_t, The biased exponent of @p{a}}
 * @row{sig64, uint_fast64_t, The upper bits of the significand of @p{a}}
 * @row{shiftDist, int_fast32_t, How far right @p sig64 is shifted for the units
 *   to be its bit 0, to the left if it is negative}
 * @row{sign, bool, The sign of @p{a}: true if it is negative}
 * @row{z, uint_fast32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFSI_01}: If @p a is an integer from 0 to
 *   @p{UINT32_MAX}, @p{__fixunstfsi()} shall return it (0 for a zero of either
 *   sign) and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFSI_01, LLRQ_LIBM_CONV___FIXUNSTFSI_02,
 *     LLRQ_LIBM_CONV___FIXUNSTFSI_07, LLRQ_LIBM_CONV___FIXUNSTFSI_08}
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFSI_02}: If @p a is finite and not an
 *   integer, and @p a rounded toward zero is from 0 to @p{UINT32_MAX},
 *   @p{__fixunstfsi()} shall return @p a rounded toward zero and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFSI_01, LLRQ_LIBM_CONV___FIXUNSTFSI_03,
 *     LLRQ_LIBM_CONV___FIXUNSTFSI_07, LLRQ_LIBM_CONV___FIXUNSTFSI_08}
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFSI_03}: If @p a is not a NaN and @p a
 *   rounded toward zero is above @p{UINT32_MAX}, an infinity included,
 *   @p{__fixunstfsi()} shall return @p{UINT32_MAX} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFSI_01, LLRQ_LIBM_CONV___FIXUNSTFSI_06}
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFSI_04}: If @p a is not a NaN and @p a
 *   rounded toward zero is below 0, an infinity included, @p{__fixunstfsi()}
 *   shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFSI_01, LLRQ_LIBM_CONV___FIXUNSTFSI_05}
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFSI_05}: If @p a is a NaN, quiet or
 *   signaling, @p{__fixunstfsi()} shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFSI_01, LLRQ_LIBM_CONV___FIXUNSTFSI_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFSI_01}: @p{__fixunstfsi()} shall take from
 *   the bits of @p a its sign @p sign, its biased exponent @p exp and the upper
 *   48 bits of its fraction, @p sig64, with bit 0 set if the lower 64 bits are
 *   not 0, and set @p shiftDist to @p{0x402F - exp}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFSI_01,
 *     HLRQ_LIBM_CONV___FIXUNSTFSI_02, HLRQ_LIBM_CONV___FIXUNSTFSI_03,
 *     HLRQ_LIBM_CONV___FIXUNSTFSI_04, HLRQ_LIBM_CONV___FIXUNSTFSI_05}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFSI_02}: If @p shiftDist is 49 or more (the
 *   magnitude of @p a is below 1) and @p exp and @p sig64 are 0,
 *   @p{__fixunstfsi()} shall return 0 without calling @p feraiseexcept().
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFSI_01}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFSI_03}: If @p shiftDist is 49 or more (the
 *   magnitude of @p a is below 1) and @p exp or @p sig64 is not 0,
 *   @p{__fixunstfsi()} shall call @p feraiseexcept() once with @p{FE_INEXACT}
 *   and return 0.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFSI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFSI_04}: If @p exp is 0x7FFF and @p sig64 is
 *   not 0, @p{__fixunstfsi()} shall call @p feraiseexcept() once with
 *   @p{FE_INVALID} and return @p{ui32_fromNaN}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFSI_05}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFSI_05}: If @p shiftDist is less than 49 and
 *   @p a is negative and not a NaN, @p{__fixunstfsi()} shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return
 *   @p{ui32_fromNegOverflow}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFSI_04}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFSI_06}: If @p shiftDist is less than 17 and
 *   @p a is positive and not a NaN, @p{__fixunstfsi()} shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return
 *   @p{ui32_fromPosOverflow}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFSI_03}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFSI_07}: If @p shiftDist is from 17 to 48
 *   and @p a is positive, @p{__fixunstfsi()} shall set bit 48 of @p sig64 and
 *   return @p sig64 shifted right by @p shiftDist bits.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFSI_01,
 *     HLRQ_LIBM_CONV___FIXUNSTFSI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFSI_08}: If and only if @p shiftDist is from
 *   17 to 48, @p a is positive and a bit shifted out of @p sig64 is not 0,
 *   @p{__fixunstfsi()} shall call @p feraiseexcept() once with @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFSI_01,
 *     HLRQ_LIBM_CONV___FIXUNSTFSI_02}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_01}
 * 4. Set @p exp to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_01}
 * 5. Set @p sig64 to @p{fracF128UI64( uiA64 ) | (uiA0 != 0)}.
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_01}
 * 6. Set @p shiftDist to @p{0x402F - exp}.
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_01}
 * 7. If @p shiftDist is greater than or equal to @p 49:
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_02},
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_03}
 *    1. If @p{exp | sig64} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_03}
 *       1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *    2. Return @p 0.
 * 8. Set @p sign to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_01}
 * 9. If @p sign is true or @p shiftDist is less than @p 17:
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_04},
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_05},
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_06}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *    2. If @p exp is equal to @p{0x7FFF} and @p sig64 is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_04}
 *       1. Return @p{ui32_fromNaN}.
 *    3. Otherwise, if @p sign is true: @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_05}
 *       1. Return @p{ui32_fromNegOverflow}.
 *    4. Otherwise: @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_06}
 *       1. Return @p{ui32_fromPosOverflow}.
 * 10. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sig64.
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_07}
 * 11. Set @p z to @p{sig64 >> shiftDist}.
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_07}
 * 12. If @p{(uint_fast64_t) z << shiftDist} is not equal to @p{sig64}:
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_08}
 *     1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 * 13. Return @p z. @llrref{LLRQ_LIBM_CONV___FIXUNSTFSI_07}
 *
 * @calls
 * - feraiseexcept()
 */
uint32_t __fixunstfsi( float128_t a )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    int_fast32_t exp;
    uint_fast64_t sig64;
    int_fast32_t shiftDist;
    bool sign;
    uint_fast32_t z;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    exp = expF128UI64( uiA64 );
    sig64 = fracF128UI64( uiA64 ) | (uiA0 != 0);
    shiftDist = 0x402F - exp;
    if ( 49 <= shiftDist ) {
        if ( exp | sig64 ) {
            (void) feraiseexcept( FE_INEXACT );
        }
        return 0;
    }
    sign = signF128UI64( uiA64 );
    if ( sign || (shiftDist < 17) ) {
        (void) feraiseexcept( FE_INVALID );
        if ( (exp == 0x7FFF) && sig64 ) {
            return ui32_fromNaN;
        } else if ( sign ) {
            return ui32_fromNegOverflow;
        } else {
            return ui32_fromPosOverflow;
        }
    }
    sig64 |= UINT64_C( 0x0001000000000000 );
    z = sig64 >> shiftDist;
    if ( (uint_fast64_t) z << shiftDist != sig64 ) {
        (void) feraiseexcept( FE_INEXACT );
    }
    return z;

}

/**
 * @funcname __fixunstfdi
 *
 * @description
 * Converts a long double to an unsigned integer of 64 bits, rounded toward zero
 * whatever the rounding direction: the function that the compiler calls for
 * this conversion, which arm64 has no instruction for (SoftFloat's
 * f128_to_ui64_r_minMag() with its argument @p{exact} true). A value out of the
 * range of the type is an invalid operation with a saturated result, and a NaN
 * one that gives 0, as for the instructions of arm64 that convert a double.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The number.}
 * @endtable
 *
 * @return @p a rounded toward zero, @p{UINT64_MAX} if it is above the range, 0
 * if it is below the range, or 0 for a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{sign, bool, The sign of @p{a}: true if it is negative}
 * @row{exp, int_fast32_t, The biased exponent of @p{a}}
 * @row{sig64, uint_fast64_t, The upper bits of the significand of @p{a}}
 * @row{sig0, uint_fast64_t, The lower 64 bits of the significand of @p{a}}
 * @row{shiftDist, int_fast32_t, How far right @p sig64 is shifted for the units
 *   to be its bit 0, to the left if it is negative}
 * @row{negShiftDist, int_fast8_t, The opposite of @p shiftDist, if it is
 *   negative}
 * @row{z, uint_fast64_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFDI_01}: If @p a is an integer from 0 to
 *   @p{UINT64_MAX}, @p{__fixunstfdi()} shall return it (0 for a zero of either
 *   sign) and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFDI_01, LLRQ_LIBM_CONV___FIXUNSTFDI_05,
 *     LLRQ_LIBM_CONV___FIXUNSTFDI_06, LLRQ_LIBM_CONV___FIXUNSTFDI_07,
 *     LLRQ_LIBM_CONV___FIXUNSTFDI_09, LLRQ_LIBM_CONV___FIXUNSTFDI_10}
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFDI_02}: If @p a is finite and not an
 *   integer, and @p a rounded toward zero is from 0 to @p{UINT64_MAX},
 *   @p{__fixunstfdi()} shall return @p a rounded toward zero and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFDI_01, LLRQ_LIBM_CONV___FIXUNSTFDI_05,
 *     LLRQ_LIBM_CONV___FIXUNSTFDI_06, LLRQ_LIBM_CONV___FIXUNSTFDI_08,
 *     LLRQ_LIBM_CONV___FIXUNSTFDI_09, LLRQ_LIBM_CONV___FIXUNSTFDI_10}
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFDI_03}: If @p a is not a NaN and @p a
 *   rounded toward zero is above @p{UINT64_MAX}, an infinity included,
 *   @p{__fixunstfdi()} shall return @p{UINT64_MAX} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFDI_01, LLRQ_LIBM_CONV___FIXUNSTFDI_04}
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFDI_04}: If @p a is not a NaN and @p a
 *   rounded toward zero is below 0, an infinity included, @p{__fixunstfdi()}
 *   shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFDI_01, LLRQ_LIBM_CONV___FIXUNSTFDI_03}
 * - @hlrid{HLRQ_LIBM_CONV___FIXUNSTFDI_05}: If @p a is a NaN, quiet or
 *   signaling, @p{__fixunstfdi()} shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FIXUNSTFDI_01, LLRQ_LIBM_CONV___FIXUNSTFDI_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_01}: @p{__fixunstfdi()} shall take from
 *   the bits of @p a its sign @p sign, its biased exponent @p exp and its
 *   fraction, @p sig64 (the upper 48 bits) and @p sig0 (the lower 64 bits), and
 *   set @p shiftDist to @p{0x402F - exp}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_01,
 *     HLRQ_LIBM_CONV___FIXUNSTFDI_02, HLRQ_LIBM_CONV___FIXUNSTFDI_03,
 *     HLRQ_LIBM_CONV___FIXUNSTFDI_04, HLRQ_LIBM_CONV___FIXUNSTFDI_05}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_02}: If @p exp is 0x7FFF and @p sig64 or
 *   @p sig0 is not 0, @p{__fixunstfdi()} shall call @p feraiseexcept() once
 *   with @p{FE_INVALID} and return @p{ui64_fromNaN}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_05}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_03}: If @p shiftDist is less than 49 and
 *   @p a is negative and not a NaN, @p{__fixunstfdi()} shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return
 *   @p{ui64_fromNegOverflow}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_04}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_04}: If @p shiftDist is less than -15
 *   and @p a is positive and not a NaN, @p{__fixunstfdi()} shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return
 *   @p{ui64_fromPosOverflow}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_03}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_05}: If @p shiftDist is from -15 to -1
 *   and @p a is positive, @p{__fixunstfdi()} shall set bit 48 of @p sig64 and
 *   shift the 128 bits of @p sig64 and @p sig0 left by @p{-shiftDist} bits,
 *   whose upper half is @p z, and return @p z.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_01,
 *     HLRQ_LIBM_CONV___FIXUNSTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_06}: If and only if @p shiftDist is from
 *   -15 to -1, @p a is positive and the lower half of the shifted bits is not
 *   0, @p{__fixunstfdi()} shall call @p feraiseexcept() once with
 *   @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_01,
 *     HLRQ_LIBM_CONV___FIXUNSTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_07}: If @p shiftDist is 49 or more (the
 *   magnitude of @p a is below 1) and @p exp, @p sig64 and @p sig0 are 0,
 *   @p{__fixunstfdi()} shall return 0 without calling @p feraiseexcept().
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_01}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_08}: If @p shiftDist is 49 or more (the
 *   magnitude of @p a is below 1) and @p exp, @p sig64 or @p sig0 is not 0,
 *   @p{__fixunstfdi()} shall call @p feraiseexcept() once with @p{FE_INEXACT}
 *   and return 0.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_09}: If @p shiftDist is from 0 to 48 and
 *   @p a is positive, @p{__fixunstfdi()} shall set bit 48 of @p sig64 and
 *   return @p sig64 shifted right by @p shiftDist bits.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_01,
 *     HLRQ_LIBM_CONV___FIXUNSTFDI_02}
 * - @llrid{LLRQ_LIBM_CONV___FIXUNSTFDI_10}: If and only if @p shiftDist is from
 *   0 to 48, @p a is positive, and @p sig0 or a bit shifted out of @p sig64 is
 *   not 0, @p{__fixunstfdi()} shall call @p feraiseexcept() once with
 *   @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_CONV___FIXUNSTFDI_01,
 *     HLRQ_LIBM_CONV___FIXUNSTFDI_02}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_01}
 * 4. Set @p sign to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_01}
 * 5. Set @p exp to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_01}
 * 6. Set @p sig64 to @p{fracF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_01}
 * 7. Set @p sig0 to @p uiA0. @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_01}
 * 8. Set @p shiftDist to @p{0x402F - exp}.
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_01}
 * 9. If @p shiftDist is less than @p 0:
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_02},
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_03},
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_04},
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_05},
 *    @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_06}
 *    1. If @p sign is true or @p shiftDist is less than @p -15:
 *       @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_02},
 *       @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_03},
 *       @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_04}
 *       1. Go to the label @p{invalid}.
 *    2. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sig64.
 *       @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_05}
 *    3. Set @p negShiftDist to @p{-shiftDist}.
 *       @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_05}
 *    4. Set @p z to @p{sig64 << negShiftDist | sig0 >> (shiftDist & 63)}.
 *       @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_05}
 *    5. If @p{(uint64_t) (sig0 << negShiftDist)} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_06}
 *       1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 * 10. Otherwise: @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_03},
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_07},
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_08},
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_09},
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_10}
 *     1. If @p shiftDist is greater than or equal to @p 49:
 *        @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_07},
 *        @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_08}
 *        1. If @p{exp | sig64 | sig0} is not equal to @p 0:
 *           @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_08}
 *           1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *        2. Return @p 0.
 *     2. If @p sign is true: @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_03}
 *        1. Go to the label @p{invalid}.
 *     3. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sig64.
 *        @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_09}
 *     4. Set @p z to @p{sig64 >> shiftDist}.
 *        @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_09}
 *     5. If @p sig0 is not equal to @p 0 or @p{z << shiftDist} is not equal to
 *        @p{sig64}: @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_10}
 *        1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 * 11. Return @p z. @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_05},
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_09}
 * 12. Label @p{invalid}: @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_02},
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_03},
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_04}
 * 13. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_02},
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_03},
 *     @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_04}
 * 14. If @p exp is equal to @p{0x7FFF} and @p{sig64 | sig0} is not equal to
 *     @p 0: @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_02}
 *     1. Return @p{ui64_fromNaN}.
 * 15. Otherwise, if @p sign is true: @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_03}
 *     1. Return @p{ui64_fromNegOverflow}.
 * 16. Otherwise: @llrref{LLRQ_LIBM_CONV___FIXUNSTFDI_04}
 *     1. Return @p{ui64_fromPosOverflow}.
 *
 * @calls
 * - feraiseexcept()
 */
uint64_t __fixunstfdi( float128_t a )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    bool sign;
    int_fast32_t exp;
    uint_fast64_t sig64, sig0;
    int_fast32_t shiftDist;
    int_fast8_t negShiftDist;
    uint_fast64_t z;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    sign = signF128UI64( uiA64 );
    exp = expF128UI64( uiA64 );
    sig64 = fracF128UI64( uiA64 );
    sig0 = uiA0;
    shiftDist = 0x402F - exp;
    if ( shiftDist < 0 ) {
        if ( sign || (shiftDist < -15) ) {
            goto invalid;
        }
        sig64 |= UINT64_C( 0x0001000000000000 );
        negShiftDist = -shiftDist;
        z = sig64 << negShiftDist | sig0 >> (shiftDist & 63);
        if ( (uint64_t) (sig0 << negShiftDist) ) {
            (void) feraiseexcept( FE_INEXACT );
        }
    } else {
        if ( 49 <= shiftDist ) {
            if ( exp | sig64 | sig0 ) {
                (void) feraiseexcept( FE_INEXACT );
            }
            return 0;
        }
        if ( sign ) {
            goto invalid;
        }
        sig64 |= UINT64_C( 0x0001000000000000 );
        z = sig64 >> shiftDist;
        if ( sig0 || (z << shiftDist != sig64) ) {
            (void) feraiseexcept( FE_INEXACT );
        }
    }
    return z;
 invalid:
    (void) feraiseexcept( FE_INVALID );
    if ( (exp == 0x7FFF) && (sig64 | sig0) ) {
        return ui64_fromNaN;
    } else if ( sign ) {
        return ui64_fromNegOverflow;
    } else {
        return ui64_fromPosOverflow;
    }

}

/**
 * @funcname __floatsitf
 *
 * @description
 * Converts a signed integer of 32 bits to a long double, which is exact: the
 * function that the compiler calls for this conversion, which arm64 has no
 * instruction for (SoftFloat's i32_to_f128()).
 *
 * @params
 * @table
 * @row{a, int32_t, [in] The integer.}
 * @endtable
 *
 * @return The long double with the value of @p a.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uiZ64, uint_fast64_t, The upper 64 bits of the result}
 * @row{sign, bool, Whether @p a is negative}
 * @row{absA, uint_fast32_t, The magnitude of @p{a}}
 * @row{shiftDist, int_fast8_t, The distance from the leading bit of @p absA to
 *   that of the significand}
 * @row{uZ, sf_ui128_f128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___FLOATSITF_01}: @p{__floatsitf()} shall return @p a
 *   converted to a long double, which is exact (+0 if @p a is 0), and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FLOATSITF_01, LLRQ_LIBM_CONV___FLOATSITF_02,
 *     LLRQ_LIBM_CONV___FLOATSITF_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___FLOATSITF_01}: If @p a is 0, @p{__floatsitf()}
 *   shall return +0 without calling @p{__sf_countLeadingZeros32()}.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATSITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATSITF_02}: If @p a is not 0, @p{__floatsitf()}
 *   shall set @p sign to true if @p a is less than 0 and to false if it is not,
 *   @p absA to the magnitude of @p a, and @p shiftDist to the result of
 *   @p{__sf_countLeadingZeros32()}, called once with @p absA, plus 17.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATSITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATSITF_03}: If @p a is not 0, @p{__floatsitf()}
 *   shall return the number whose bits are @p{packToF128UI64( sign, 0x402E -
 *   shiftDist, (uint_fast64_t) absA << shiftDist )} and 64 bits 0.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATSITF_01}
 *
 * @design
 * 1. Set @p uiZ64 to @p 0. @llrref{LLRQ_LIBM_CONV___FLOATSITF_01}
 * 2. If @p a is not equal to @p 0: @llrref{LLRQ_LIBM_CONV___FLOATSITF_02},
 *    @llrref{LLRQ_LIBM_CONV___FLOATSITF_03}
 *    1. Set @p sign to @p{(a < 0)}. @llrref{LLRQ_LIBM_CONV___FLOATSITF_02}
 *    2. If @p sign is true: @llrref{LLRQ_LIBM_CONV___FLOATSITF_02}
 *       1. Set @p absA to @p{-(uint_fast32_t) a}.
 *    3. Otherwise: @llrref{LLRQ_LIBM_CONV___FLOATSITF_02}
 *       1. Set @p absA to @p{(uint_fast32_t) a}.
 *    4. Call @p{__sf_countLeadingZeros32()} with the argument @p absA, and set
 *       @p shiftDist to its result plus @p 17.
 *       @llrref{LLRQ_LIBM_CONV___FLOATSITF_02}
 *    5. Set @p uiZ64 to @p{packToF128UI64( sign, 0x402E - shiftDist,
 *       (uint_fast64_t) absA << shiftDist )}.
 *       @llrref{LLRQ_LIBM_CONV___FLOATSITF_03}
 * 3. Set @p uZ.ui.v64 to @p uiZ64. @llrref{LLRQ_LIBM_CONV___FLOATSITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATSITF_03}
 * 4. Set @p uZ.ui.v0 to @p 0. @llrref{LLRQ_LIBM_CONV___FLOATSITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATSITF_03}
 * 5. Return @p uZ.f. @llrref{LLRQ_LIBM_CONV___FLOATSITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATSITF_03}
 *
 * @calls
 * - `__sf_countLeadingZeros32()`
 */
float128_t __floatsitf( int32_t a )
{
    uint_fast64_t uiZ64;
    bool sign;
    uint_fast32_t absA;
    int_fast8_t shiftDist;
    sf_ui128_f128_t uZ;

    uiZ64 = 0;
    if ( a ) {
        sign = (a < 0);
        if ( sign ) {
            absA = -(uint_fast32_t) a;
        } else {
            absA = (uint_fast32_t) a;
        }
        shiftDist = __sf_countLeadingZeros32( absA ) + 17;
        uiZ64 =
            packToF128UI64(
                sign, 0x402E - shiftDist, (uint_fast64_t) absA << shiftDist );
    }
    uZ.ui.v64 = uiZ64;
    uZ.ui.v0 = 0;
    return uZ.f;

}

/**
 * @funcname __floatditf
 *
 * @description
 * Converts a signed integer of 64 bits to a long double, which is exact: the
 * function that the compiler calls for this conversion, which arm64 has no
 * instruction for (SoftFloat's i64_to_f128()).
 *
 * @params
 * @table
 * @row{a, int64_t, [in] The integer.}
 * @endtable
 *
 * @return The long double with the value of @p a.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uiZ64, uint_fast64_t, The upper 64 bits of the result}
 * @row{uiZ0, uint_fast64_t, The lower 64 bits of the result}
 * @row{sign, bool, Whether @p a is negative}
 * @row{absA, uint_fast64_t, The magnitude of @p{a}}
 * @row{shiftDist, int_fast8_t, The distance from the leading bit of @p absA to
 *   that of the significand}
 * @row{zSig, sf_uint128_t, The significand of the result}
 * @row{uZ, sf_ui128_f128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___FLOATDITF_01}: @p{__floatditf()} shall return @p a
 *   converted to a long double, which is exact (+0 if @p a is 0), and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FLOATDITF_01, LLRQ_LIBM_CONV___FLOATDITF_02,
 *     LLRQ_LIBM_CONV___FLOATDITF_03, LLRQ_LIBM_CONV___FLOATDITF_04,
 *     LLRQ_LIBM_CONV___FLOATDITF_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___FLOATDITF_01}: If @p a is 0, @p{__floatditf()}
 *   shall return +0 without calling @p{__sf_countLeadingZeros64()}.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATDITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATDITF_02}: If @p a is not 0, @p{__floatditf()}
 *   shall set @p sign to true if @p a is less than 0 and to false if it is not,
 *   @p absA to the magnitude of @p a, and @p shiftDist to the result of
 *   @p{__sf_countLeadingZeros64()}, called once with @p absA, plus 49.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATDITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATDITF_03}: If @p a is not 0 and @p shiftDist is
 *   64 or more, @p{__floatditf()} shall set the upper half of @p zSig to
 *   @p absA shifted left by @p{shiftDist - 64} bits and its lower half to 0.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATDITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATDITF_04}: If @p a is not 0 and @p shiftDist is
 *   less than 64, @p{__floatditf()} shall set @p zSig to @p absA shifted left
 *   by @p shiftDist bits with @p{__sf_shortShiftLeft128()}, called once.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATDITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATDITF_05}: If @p a is not 0, @p{__floatditf()}
 *   shall return the number whose bits are
 *   @p{packToF128UI64( sign, 0x406E - shiftDist, zSig.v64 )} and @p zSig.v0.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATDITF_01}
 *
 * @design
 * 1. If @p a is equal to @p 0: @llrref{LLRQ_LIBM_CONV___FLOATDITF_01}
 *    1. Set @p uiZ64 to @p 0.
 *    2. Set @p uiZ0 to @p 0.
 * 2. Otherwise: @llrref{LLRQ_LIBM_CONV___FLOATDITF_02},
 *    @llrref{LLRQ_LIBM_CONV___FLOATDITF_03},
 *    @llrref{LLRQ_LIBM_CONV___FLOATDITF_04},
 *    @llrref{LLRQ_LIBM_CONV___FLOATDITF_05}
 *    1. Set @p sign to @p{(a < 0)}. @llrref{LLRQ_LIBM_CONV___FLOATDITF_02}
 *    2. If @p sign is true: @llrref{LLRQ_LIBM_CONV___FLOATDITF_02}
 *       1. Set @p absA to @p{-(uint_fast64_t) a}.
 *    3. Otherwise: @llrref{LLRQ_LIBM_CONV___FLOATDITF_02}
 *       1. Set @p absA to @p{(uint_fast64_t) a}.
 *    4. Call @p{__sf_countLeadingZeros64()} with the argument @p absA, and set
 *       @p shiftDist to its result plus @p 49.
 *       @llrref{LLRQ_LIBM_CONV___FLOATDITF_02}
 *    5. If @p shiftDist is greater than or equal to @p 64:
 *       @llrref{LLRQ_LIBM_CONV___FLOATDITF_03}
 *       1. Set @p zSig.v64 to @p{absA << (shiftDist - 64)}.
 *       2. Set @p zSig.v0 to @p 0.
 *    6. Otherwise: @llrref{LLRQ_LIBM_CONV___FLOATDITF_04}
 *       1. Call @p{__sf_shortShiftLeft128()} with the arguments @p 0, @p absA
 *          and @p shiftDist, and store the result in @p zSig.
 *    7. Set @p uiZ64 to
 *       @p{packToF128UI64( sign, 0x406E - shiftDist, zSig.v64 )}.
 *       @llrref{LLRQ_LIBM_CONV___FLOATDITF_05}
 *    8. Set @p uiZ0 to @p zSig.v0. @llrref{LLRQ_LIBM_CONV___FLOATDITF_05}
 * 3. Set @p uZ.ui.v64 to @p uiZ64. @llrref{LLRQ_LIBM_CONV___FLOATDITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATDITF_05}
 * 4. Set @p uZ.ui.v0 to @p uiZ0. @llrref{LLRQ_LIBM_CONV___FLOATDITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATDITF_05}
 * 5. Return @p uZ.f. @llrref{LLRQ_LIBM_CONV___FLOATDITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATDITF_05}
 *
 * @calls
 * - `__sf_countLeadingZeros64()`
 * - `__sf_shortShiftLeft128()`
 */
float128_t __floatditf( int64_t a )
{
    uint_fast64_t uiZ64, uiZ0;
    bool sign;
    uint_fast64_t absA;
    int_fast8_t shiftDist;
    sf_uint128_t zSig;
    sf_ui128_f128_t uZ;

    if ( ! a ) {
        uiZ64 = 0;
        uiZ0 = 0;
    } else {
        sign = (a < 0);
        if ( sign ) {
            absA = -(uint_fast64_t) a;
        } else {
            absA = (uint_fast64_t) a;
        }
        shiftDist = __sf_countLeadingZeros64( absA ) + 49;
        if ( 64 <= shiftDist ) {
            zSig.v64 = absA << (shiftDist - 64);
            zSig.v0 = 0;
        } else {
            zSig = __sf_shortShiftLeft128( 0, absA, shiftDist );
        }
        uiZ64 = packToF128UI64( sign, 0x406E - shiftDist, zSig.v64 );
        uiZ0 = zSig.v0;
    }
    uZ.ui.v64 = uiZ64;
    uZ.ui.v0 = uiZ0;
    return uZ.f;

}

/**
 * @funcname __floatunsitf
 *
 * @description
 * Converts an unsigned integer of 32 bits to a long double, which is exact: the
 * function that the compiler calls for this conversion, which arm64 has no
 * instruction for (SoftFloat's ui32_to_f128()).
 *
 * @params
 * @table
 * @row{a, uint32_t, [in] The integer.}
 * @endtable
 *
 * @return The long double with the value of @p a.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uiZ64, uint_fast64_t, The upper 64 bits of the result}
 * @row{shiftDist, int_fast8_t, The distance from the leading bit of @p a to
 *   that of the significand}
 * @row{uZ, sf_ui128_f128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___FLOATUNSITF_01}: @p{__floatunsitf()} shall return
 *   @p a converted to a long double, which is exact (+0 if @p a is 0), and
 *   raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FLOATUNSITF_01,
 *     LLRQ_LIBM_CONV___FLOATUNSITF_02, LLRQ_LIBM_CONV___FLOATUNSITF_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___FLOATUNSITF_01}: If @p a is 0, @p{__floatunsitf()}
 *   shall return +0 without calling @p{__sf_countLeadingZeros32()}.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATUNSITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATUNSITF_02}: If @p a is not 0,
 *   @p{__floatunsitf()} shall set @p shiftDist to the result of
 *   @p{__sf_countLeadingZeros32()}, called once with @p a, plus 17.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATUNSITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATUNSITF_03}: If @p a is not 0,
 *   @p{__floatunsitf()} shall return the number whose bits are
 *   @p{packToF128UI64( 0, 0x402E - shiftDist, (uint_fast64_t) a << shiftDist )}
 *   and 64 bits 0.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATUNSITF_01}
 *
 * @design
 * 1. Set @p uiZ64 to @p 0. @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_01}
 * 2. If @p a is not equal to @p 0: @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_02},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_03}
 *    1. Call @p{__sf_countLeadingZeros32()} with the argument @p a, and set
 *       @p shiftDist to its result plus @p 17.
 *       @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_02}
 *    2. Set @p uiZ64 to @p{packToF128UI64( 0, 0x402E - shiftDist,
 *       (uint_fast64_t) a << shiftDist )}.
 *       @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_03}
 * 3. Set @p uZ.ui.v64 to @p uiZ64. @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_03}
 * 4. Set @p uZ.ui.v0 to @p 0. @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_03}
 * 5. Return @p uZ.f. @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNSITF_03}
 *
 * @calls
 * - `__sf_countLeadingZeros32()`
 */
float128_t __floatunsitf( uint32_t a )
{
    uint_fast64_t uiZ64;
    int_fast8_t shiftDist;
    sf_ui128_f128_t uZ;

    uiZ64 = 0;
    if ( a ) {
        shiftDist = __sf_countLeadingZeros32( a ) + 17;
        uiZ64 =
            packToF128UI64(
                0, 0x402E - shiftDist, (uint_fast64_t) a << shiftDist );
    }
    uZ.ui.v64 = uiZ64;
    uZ.ui.v0 = 0;
    return uZ.f;

}

/**
 * @funcname __floatunditf
 *
 * @description
 * Converts an unsigned integer of 64 bits to a long double, which is exact: the
 * function that the compiler calls for this conversion, which arm64 has no
 * instruction for (SoftFloat's ui64_to_f128()).
 *
 * @params
 * @table
 * @row{a, uint64_t, [in] The integer.}
 * @endtable
 *
 * @return The long double with the value of @p a.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uiZ64, uint_fast64_t, The upper 64 bits of the result}
 * @row{uiZ0, uint_fast64_t, The lower 64 bits of the result}
 * @row{shiftDist, int_fast8_t, The distance from the leading bit of @p a to
 *   that of the significand}
 * @row{zSig, sf_uint128_t, The significand of the result}
 * @row{uZ, sf_ui128_f128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CONV___FLOATUNDITF_01}: @p{__floatunditf()} shall return
 *   @p a converted to a long double, which is exact (+0 if @p a is 0), and
 *   raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_CONV___FLOATUNDITF_01,
 *     LLRQ_LIBM_CONV___FLOATUNDITF_02, LLRQ_LIBM_CONV___FLOATUNDITF_03,
 *     LLRQ_LIBM_CONV___FLOATUNDITF_04, LLRQ_LIBM_CONV___FLOATUNDITF_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CONV___FLOATUNDITF_01}: If @p a is 0, @p{__floatunditf()}
 *   shall return +0 without calling @p{__sf_countLeadingZeros64()}.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATUNDITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATUNDITF_02}: If @p a is not 0,
 *   @p{__floatunditf()} shall set @p shiftDist to the result of
 *   @p{__sf_countLeadingZeros64()}, called once with @p a, plus 49.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATUNDITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATUNDITF_03}: If @p a is not 0 and @p shiftDist
 *   is 64 or more, @p{__floatunditf()} shall set the upper half of @p zSig to
 *   @p a shifted left by @p{shiftDist - 64} bits and its lower half to 0.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATUNDITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATUNDITF_04}: If @p a is not 0 and @p shiftDist
 *   is less than 64, @p{__floatunditf()} shall set @p zSig to @p a shifted left
 *   by @p shiftDist bits with @p{__sf_shortShiftLeft128()}, called once.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATUNDITF_01}
 * - @llrid{LLRQ_LIBM_CONV___FLOATUNDITF_05}: If @p a is not 0,
 *   @p{__floatunditf()} shall return the number whose bits are
 *   @p{packToF128UI64( 0, 0x406E - shiftDist, zSig.v64 )} and @p zSig.v0.
 *   @traced_from{HLRQ_LIBM_CONV___FLOATUNDITF_01}
 *
 * @design
 * 1. If @p a is equal to @p 0: @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_01}
 *    1. Set @p uiZ64 to @p 0.
 *    2. Set @p uiZ0 to @p 0.
 * 2. Otherwise: @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_02},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_03},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_04},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_05}
 *    1. Call @p{__sf_countLeadingZeros64()} with the argument @p a, and set
 *       @p shiftDist to its result plus @p 49.
 *       @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_02}
 *    2. If @p shiftDist is greater than or equal to @p 64:
 *       @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_03}
 *       1. Set @p zSig.v64 to @p{a << (shiftDist - 64)}.
 *       2. Set @p zSig.v0 to @p 0.
 *    3. Otherwise: @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_04}
 *       1. Call @p{__sf_shortShiftLeft128()} with the arguments @p 0, @p a and
 *          @p shiftDist, and store the result in @p zSig.
 *    4. Set @p uiZ64 to @p{packToF128UI64( 0, 0x406E - shiftDist, zSig.v64 )}.
 *       @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_05}
 *    5. Set @p uiZ0 to @p zSig.v0. @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_05}
 * 3. Set @p uZ.ui.v64 to @p uiZ64. @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_05}
 * 4. Set @p uZ.ui.v0 to @p uiZ0. @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_05}
 * 5. Return @p uZ.f. @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_01},
 *    @llrref{LLRQ_LIBM_CONV___FLOATUNDITF_05}
 *
 * @calls
 * - `__sf_countLeadingZeros64()`
 * - `__sf_shortShiftLeft128()`
 */
float128_t __floatunditf( uint64_t a )
{
    uint_fast64_t uiZ64, uiZ0;
    int_fast8_t shiftDist;
    sf_uint128_t zSig;
    sf_ui128_f128_t uZ;

    if ( ! a ) {
        uiZ64 = 0;
        uiZ0 = 0;
    } else {
        shiftDist = __sf_countLeadingZeros64( a ) + 49;
        if ( 64 <= shiftDist ) {
            zSig.v64 = a << (shiftDist - 64);
            zSig.v0 = 0;
        } else {
            zSig = __sf_shortShiftLeft128( 0, a, shiftDist );
        }
        uiZ64 = packToF128UI64( 0, 0x406E - shiftDist, zSig.v64 );
        uiZ0 = zSig.v0;
    }
    uZ.ui.v64 = uiZ64;
    uZ.ui.v0 = uiZ0;
    return uZ.f;

}
