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
 * (source/s_normSubnormalF32Sig.c, s_normSubnormalF64Sig.c, s_roundPackToF32.c,
 * s_roundPackToF64.c and, from source/ARM-VFPv2, s_f32UIToCommonNaN.c,
 * s_f64UIToCommonNaN.c, s_f128UIToCommonNaN.c, s_commonNaNToF32UI.c,
 * s_commonNaNToF64UI.c and s_commonNaNToF128UI.c) to libpok's mathematical
 * library (libpok/libm/arm64/softfloat), in one file: the rounding direction is
 * that of FPCR and the exceptions are the flags of FPSR, through fegetround()
 * and feraiseexcept(), instead of the variables of SoftFloat; the rounding to
 * nearest with ties away from zero, the rounding to odd and the detection of
 * tininess after rounding, which arm64 doesn't have, are left out; the names of
 * the external functions are reserved ones (__sf_ for softfloat_); the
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
 * The steps of the conversions of binary128 numbers: the subnormal numbers, the
 * rounding to float and double, and the NaNs (libm, from Berkeley SoftFloat
 * 3e).
 */

#include <fenv.h>
#include <stdbool.h>
#include <stdint.h>

#include "softfloat.h"

/**
 * @funcname __sf_normSubnormalF32Sig
 *
 * @description
 * Normalizes the significand of a subnormal float: shifts it left until its
 * leading bit is at the place of the implicit bit of a normal number, and gives
 * the exponent that keeps the value (softfloat_normSubnormalF32Sig() of
 * SoftFloat).
 *
 * @params
 * @table
 * @row{sig, uint_fast32_t, [in] The fraction, not 0.}
 * @endtable
 *
 * @return The exponent, 0 or less, and the significand.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{shiftDist, int_fast8_t, The distance of the shift}
 * @row{z, sf_exp16_sig32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF32SIG_01}: If @p sig is not 0
 *   and is less than 2 raised to the power 23, @p{__sf_normSubnormalF32Sig()}
 *   shall return the significand @p sig shifted left so that its leading bit is
 *   bit 23, and the exponent 1 less the distance of the shift.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF32SIG_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF32SIG_01}:
 *   @p{__sf_normSubnormalF32Sig()} shall set @p shiftDist to the result of
 *   @p{__sf_countLeadingZeros32()}, called once with @p sig, less 8, and return
 *   the exponent @p{1 - shiftDist} and the significand @p sig shifted left by
 *   @p shiftDist bits.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF32SIG_01}
 *
 * @design
 * 1. Call @p{__sf_countLeadingZeros32()} with the argument @p sig, and set
 *    @p shiftDist to its result less @p 8.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF32SIG_01}
 * 2. Set @p z.exp to @p{1 - shiftDist}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF32SIG_01}
 * 3. Set @p z.sig to @p{sig << shiftDist}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF32SIG_01}
 * 4. Return @p z. @llrref{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF32SIG_01}
 *
 * @calls
 * - `__sf_countLeadingZeros32()`
 */
sf_exp16_sig32_t __sf_normSubnormalF32Sig( uint_fast32_t sig )
{
    int_fast8_t shiftDist;
    sf_exp16_sig32_t z;

    shiftDist = __sf_countLeadingZeros32( sig ) - 8;
    z.exp = 1 - shiftDist;
    z.sig = sig << shiftDist;
    return z;

}

/**
 * @funcname __sf_normSubnormalF64Sig
 *
 * @description
 * Normalizes the significand of a subnormal double: shifts it left until its
 * leading bit is at the place of the implicit bit of a normal number, and gives
 * the exponent that keeps the value (softfloat_normSubnormalF64Sig() of
 * SoftFloat).
 *
 * @params
 * @table
 * @row{sig, uint_fast64_t, [in] The fraction, not 0.}
 * @endtable
 *
 * @return The exponent, 0 or less, and the significand.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{shiftDist, int_fast8_t, The distance of the shift}
 * @row{z, sf_exp16_sig64_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF64SIG_01}: If @p sig is not 0
 *   and is less than 2 raised to the power 52, @p{__sf_normSubnormalF64Sig()}
 *   shall return the significand @p sig shifted left so that its leading bit is
 *   bit 52, and the exponent 1 less the distance of the shift.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF64SIG_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF64SIG_01}:
 *   @p{__sf_normSubnormalF64Sig()} shall set @p shiftDist to the result of
 *   @p{__sf_countLeadingZeros64()}, called once with @p sig, less 11, and
 *   return the exponent @p{1 - shiftDist} and the significand @p sig shifted
 *   left by @p shiftDist bits.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF64SIG_01}
 *
 * @design
 * 1. Call @p{__sf_countLeadingZeros64()} with the argument @p sig, and set
 *    @p shiftDist to its result less @p 11.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF64SIG_01}
 * 2. Set @p z.exp to @p{1 - shiftDist}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF64SIG_01}
 * 3. Set @p z.sig to @p{sig << shiftDist}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF64SIG_01}
 * 4. Return @p z. @llrref{LLRQ_LIBM_S_CONV___SF_NORMSUBNORMALF64SIG_01}
 *
 * @calls
 * - `__sf_countLeadingZeros64()`
 */
sf_exp16_sig64_t __sf_normSubnormalF64Sig( uint_fast64_t sig )
{
    int_fast8_t shiftDist;
    sf_exp16_sig64_t z;

    shiftDist = __sf_countLeadingZeros64( sig ) - 11;
    z.exp = 1 - shiftDist;
    z.sig = sig << shiftDist;
    return z;

}

/**
 * @funcname __sf_roundPackToF32
 *
 * @description
 * Makes a float from a sign, an exponent and a significand with 7 more bits,
 * rounded in the current rounding direction, with the exceptions of the
 * rounding (softfloat_roundPackToF32() of SoftFloat): the last step of the
 * conversion to float. The magnitude of the number before rounding (which its
 * requirements call the magnitude) is @p sig times 2 raised to the power
 * @p{exp - 156}. Bit 30 of @p sig is its leading bit; the callers give no
 * other.
 *
 * @params
 * @table
 * @row{sign, bool, [in] The sign: true for a negative number.}
 * @row{exp, int_fast16_t, [in] The exponent, one less than the biased exponent
 *   of the number, which the leading bit of the significand adds to it.}
 * @row{sig, uint_fast32_t, [in] The significand, whose lowest 7 bits are below
 *   the last place of the result; its bit 0 is also set for any bit lost
 *   below.}
 * @endtable
 *
 * @return The number, rounded, or an infinity.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{roundingMode, int, The rounding direction}
 * @row{awayMode, int, The rounding direction away from zero for the sign}
 * @row{roundNearEven, bool, Whether the direction is to nearest}
 * @row{roundIncrement, uint_fast8_t, What is added to the significand to round
 *   it}
 * @row{roundBits, uint_fast8_t, The bits of the significand that are rounded
 *   off}
 * @row{uiZ, uint_fast32_t, The bits of the result}
 * @row{uZ, sf_ui32_f32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01}: If the magnitude is a
 *   float, @p{__sf_roundPackToF32()} shall return the number with the sign
 *   @p sign and that magnitude, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_09,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_10,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_11,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_12,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_15}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02}: If the magnitude is not a
 *   float and is not below the least normal float, and if, rounded in the
 *   current rounding direction, it is not above the largest finite float,
 *   @p{__sf_roundPackToF32()} shall return the number with the sign @p sign,
 *   rounded and raise @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_09,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_10,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_11,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_12,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_15}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03}: If the magnitude is below
 *   the least normal float and is not a float, @p{__sf_roundPackToF32()} shall
 *   return the number with the sign @p sign, rounded to a multiple of the least
 *   subnormal float in the current rounding direction, and raise
 *   @p{FE_UNDERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_09,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_10,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_11,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_12,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_15}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04}: If the magnitude, rounded
 *   to 24 bits in the current rounding direction, is above the largest finite
 *   float, and the direction is @p{FE_TONEAREST} or the one toward the infinity
 *   with the sign @p sign, @p{__sf_roundPackToF32()} shall return that infinity
 *   and raise @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_06,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_07,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_15}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}: If the magnitude, rounded
 *   to 24 bits in the current rounding direction, is above the largest finite
 *   float, and the direction is @p{FE_TOWARDZERO} or the one away from the
 *   infinity with the sign @p sign, @p{__sf_roundPackToF32()} shall return the
 *   largest finite float with that sign and raise @p{FE_OVERFLOW} and
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_06,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_08,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_15}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01}: @p{__sf_roundPackToF32()}
 *   shall set @p roundingMode to the result of @p fegetround(), called once,
 *   and @p roundNearEven to true if it is @p{FE_TONEAREST}, and to false if it
 *   is not.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02}: If @p roundNearEven is
 *   true, @p{__sf_roundPackToF32()} shall set @p roundIncrement to 0x40, half
 *   of the last place of the result.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03}: If @p roundNearEven is
 *   false and @p roundingMode is the direction away from zero,
 *   @p{__sf_roundPackToF32()} shall set @p roundIncrement to 0x7F.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04}: If @p exp is less than 0,
 *   @p{__sf_roundPackToF32()} shall shift @p sig right by @p{-exp} bits with
 *   @p{__sf_shiftRightJam32()}, called once, and set @p exp to 0.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}: If and only if @p exp was
 *   less than 0 and the lowest 7 bits of the shifted @p sig are not 0,
 *   @p{__sf_roundPackToF32()} shall call @p feraiseexcept() once with
 *   @p{FE_UNDERFLOW} (arm64 detects tininess before rounding).
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_06}: If @p exp is greater than
 *   0xFD, or @p exp is 0xFD and @p{sig + roundIncrement} is 0x80000000 or more
 *   (the number overflows), @p{__sf_roundPackToF32()} shall call
 *   @p feraiseexcept() once with @p{FE_OVERFLOW | FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_07}: If the number overflows
 *   (LLR 06) and @p roundIncrement is not 0, @p{__sf_roundPackToF32()} shall
 *   return the infinity with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_08}: If the number overflows
 *   (LLR 06) and @p roundIncrement is 0, @p{__sf_roundPackToF32()} shall return
 *   the largest finite float with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_09}: If and only if the number
 *   does not overflow (LLR 06) and the lowest 7 bits of @p sig (shifted, if
 *   @p exp was less than 0) are not 0, @p{__sf_roundPackToF32()} shall call
 *   @p feraiseexcept() once with @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_10}: If the number does not
 *   overflow (LLR 06), @p{__sf_roundPackToF32()} shall add @p roundIncrement to
 *   @p sig, shift the sum right by 7 bits, and clear bit 0 of it if and only if
 *   @p roundNearEven is true and the lowest 7 bits of @p sig before the
 *   addition were 0x40 (a tie, rounded to even).
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_11}: If and only if the number
 *   does not overflow (LLR 06) and @p sig, rounded and shifted, is 0,
 *   @p{__sf_roundPackToF32()} shall set @p exp to 0.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_12}: If the number does not
 *   overflow (LLR 06), @p{__sf_roundPackToF32()} shall return the number whose
 *   bits are @p{packToF32UI( sign, exp, sig )}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_13}: If @p roundNearEven is
 *   false and @p roundingMode is not the direction away from zero,
 *   @p{__sf_roundPackToF32()} shall set @p roundIncrement to 0.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_14}: If @p sign is true,
 *   @p{__sf_roundPackToF32()} shall take @p{FE_DOWNWARD} as the direction away
 *   from zero.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_15}: If @p sign is false,
 *   @p{__sf_roundPackToF32()} shall take @p{FE_UPWARD} as the direction away
 *   from zero.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 *
 * @design
 * 1. Call @p fegetround(), and store the result in @p roundingMode.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01}
 * 2. Set @p roundNearEven to @p{(roundingMode == FE_TONEAREST)}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_01}
 * 3. Set @p roundIncrement to @p{0x40}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_02}
 * 4. If @p roundNearEven is false:
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_13}
 *    1. If @p sign is true: @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_14}
 *       1. Set @p awayMode to @p{FE_DOWNWARD}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_15}
 *       1. Set @p awayMode to @p{FE_UPWARD}.
 *    3. If @p roundingMode is equal to @p awayMode:
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_03}
 *       1. Set @p roundIncrement to @p{0x7F}.
 *    4. Otherwise: @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_13}
 *       1. Set @p roundIncrement to @p 0.
 * 5. Set @p roundBits to @p{sig & 0x7F}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_09},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_10}
 * 6. If @p{(unsigned int) exp} is greater than or equal to @p{0xFD}:
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_06},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_07},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_08}
 *    1. If @p exp is less than @p 0:
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04},
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 *       1. Call @p{__sf_shiftRightJam32()} with the arguments @p sig and
 *          @p{-exp}, and store the result in @p sig.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04}
 *       2. Set @p exp to @p 0. @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04}
 *       3. Set @p roundBits to @p{sig & 0x7F}.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_04},
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 *       4. If @p roundBits is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_05}
 *          1. Call @p feraiseexcept() with the argument @p{FE_UNDERFLOW}.
 *    2. Otherwise, if @p exp is greater than @p{0xFD} or
 *       @p{sig + roundIncrement} is greater than or equal to @p{0x80000000}:
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_06},
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_07},
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_08}
 *       1. Call @p feraiseexcept() with the argument
 *          @p{FE_OVERFLOW | FE_INEXACT}.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_06}
 *       2. Set @p uiZ to @p{packToF32UI( sign, 0xFF, 0 ) - ! roundIncrement}.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_07},
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_08}
 *       3. Go to the label @p uiZ.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_07},
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_08}
 * 7. Set @p sig to @p{(sig + roundIncrement) >> 7}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_10}
 * 8. If @p roundBits is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_09}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 * 9. Clear the bits @p{(! (roundBits ^ 0x40) & roundNearEven)} in @p sig.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_10}
 * 10. If @p sig is equal to @p 0:
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_11}
 *     1. Set @p exp to @p 0.
 * 11. Set @p uiZ to @p{packToF32UI( sign, exp, sig )}.
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_12}
 * 12. Label @p{uiZ}: @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_07},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_08},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_12}
 * 13. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_07},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_08},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_12}
 * 14. Return @p uZ.f. @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_07},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_08},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF32_12}
 *
 * @calls
 * - fegetround()
 * - `__sf_shiftRightJam32()`
 * - feraiseexcept()
 */
float32_t
 __sf_roundPackToF32( bool sign, int_fast16_t exp, uint_fast32_t sig )
{
    int roundingMode;
    int awayMode;
    bool roundNearEven;
    uint_fast8_t roundIncrement, roundBits;
    uint_fast32_t uiZ;
    sf_ui32_f32_t uZ;

    roundingMode = fegetround();
    roundNearEven = (roundingMode == FE_TONEAREST);
    roundIncrement = 0x40;
    if ( ! roundNearEven ) {
        if ( sign ) {
            awayMode = FE_DOWNWARD;
        } else {
            awayMode = FE_UPWARD;
        }
        if ( roundingMode == awayMode ) {
            roundIncrement = 0x7F;
        } else {
            roundIncrement = 0;
        }
    }
    roundBits = sig & 0x7F;
    if ( 0xFD <= (unsigned int) exp ) {
        if ( exp < 0 ) {
            sig = __sf_shiftRightJam32( sig, -exp );
            exp = 0;
            roundBits = sig & 0x7F;
            if ( roundBits ) {
                (void) feraiseexcept( FE_UNDERFLOW );
            }
        } else if ( (0xFD < exp) || (0x80000000 <= sig + roundIncrement) ) {
            (void) feraiseexcept(
                FE_OVERFLOW | FE_INEXACT );
            uiZ = packToF32UI( sign, 0xFF, 0 ) - ! roundIncrement;
            goto uiZ;
        }
    }
    sig = (sig + roundIncrement) >> 7;
    if ( roundBits ) {
        (void) feraiseexcept( FE_INEXACT );
    }
    sig &= ~(uint_fast32_t) (! (roundBits ^ 0x40) & roundNearEven);
    if ( ! sig ) {
        exp = 0;
    }
    uiZ = packToF32UI( sign, exp, sig );
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __sf_roundPackToF64
 *
 * @description
 * Makes a double from a sign, an exponent and a significand with 10 more bits,
 * rounded in the current rounding direction, with the exceptions of the
 * rounding (softfloat_roundPackToF64() of SoftFloat): the last step of the
 * conversion to double. The magnitude of the number before rounding (which its
 * requirements call the magnitude) is @p sig times 2 raised to the power
 * @p{exp - 1084}. Bit 62 of @p sig is its leading bit; the callers give no
 * other.
 *
 * @params
 * @table
 * @row{sign, bool, [in] The sign: true for a negative number.}
 * @row{exp, int_fast16_t, [in] The exponent, one less than the biased exponent
 *   of the number, which the leading bit of the significand adds to it, from
 *   -15361 to 17405.}
 * @row{sig, uint_fast64_t, [in] The significand, whose lowest 10 bits are below
 *   the last place of the result; its bit 0 is also set for any bit lost
 *   below.}
 * @endtable
 *
 * @return The number, rounded, or an infinity.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{roundingMode, int, The rounding direction}
 * @row{awayMode, int, The rounding direction away from zero for the sign}
 * @row{roundNearEven, bool, Whether the direction is to nearest}
 * @row{roundIncrement, uint_fast16_t, What is added to the significand to round
 *   it}
 * @row{roundBits, uint_fast16_t, The bits of the significand that are rounded
 *   off}
 * @row{uiZ, uint_fast64_t, The bits of the result}
 * @row{uZ, sf_ui64_f64_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01}: If the magnitude is a
 *   double, @p{__sf_roundPackToF64()} shall return the number with the sign
 *   @p sign and that magnitude, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_09,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_10,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_11,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_12,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_15}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02}: If the magnitude is not a
 *   double and is not below the least normal double, and if, rounded in the
 *   current rounding direction, it is not above the largest finite double,
 *   @p{__sf_roundPackToF64()} shall return the number with the sign @p sign,
 *   rounded and raise @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_09,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_10,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_11,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_12,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_15}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03}: If the magnitude is below
 *   the least normal double and is not a double, @p{__sf_roundPackToF64()}
 *   shall return the number with the sign @p sign, rounded to a multiple of the
 *   least subnormal double in the current rounding direction, and raise
 *   @p{FE_UNDERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_09,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_10,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_11,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_12,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_15}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04}: If the magnitude, rounded
 *   to 53 bits in the current rounding direction, is above the largest finite
 *   double, and the direction is @p{FE_TONEAREST} or the one toward the
 *   infinity with the sign @p sign, @p{__sf_roundPackToF64()} shall return that
 *   infinity and raise @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_06,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_07,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_15}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}: If the magnitude, rounded
 *   to 53 bits in the current rounding direction, is above the largest finite
 *   double, and the direction is @p{FE_TOWARDZERO} or the one away from the
 *   infinity with the sign @p sign, @p{__sf_roundPackToF64()} shall return the
 *   largest finite double with that sign and raise @p{FE_OVERFLOW} and
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_06,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_08,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_13,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_14,
 *     LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_15}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01}: @p{__sf_roundPackToF64()}
 *   shall set @p roundingMode to the result of @p fegetround(), called once,
 *   and @p roundNearEven to true if it is @p{FE_TONEAREST}, and to false if it
 *   is not.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02}: If @p roundNearEven is
 *   true, @p{__sf_roundPackToF64()} shall set @p roundIncrement to 0x200, half
 *   of the last place of the result.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03}: If @p roundNearEven is
 *   false and @p roundingMode is the direction away from zero,
 *   @p{__sf_roundPackToF64()} shall set @p roundIncrement to 0x3FF.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04}: If @p exp is less than 0,
 *   @p{__sf_roundPackToF64()} shall shift @p sig right by @p{-exp} bits with
 *   @p{__sf_shiftRightJam64()}, called once, and set @p exp to 0.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}: If and only if @p exp was
 *   less than 0 and the lowest 10 bits of the shifted @p sig are not 0,
 *   @p{__sf_roundPackToF64()} shall call @p feraiseexcept() once with
 *   @p{FE_UNDERFLOW} (arm64 detects tininess before rounding).
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_06}: If @p exp is greater than
 *   0x7FD, or @p exp is 0x7FD and @p{sig + roundIncrement} is
 *   0x8000000000000000 or more (the number overflows),
 *   @p{__sf_roundPackToF64()} shall call @p feraiseexcept() once with
 *   @p{FE_OVERFLOW | FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_07}: If the number overflows
 *   (LLR 06) and @p roundIncrement is not 0, @p{__sf_roundPackToF64()} shall
 *   return the infinity with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_08}: If the number overflows
 *   (LLR 06) and @p roundIncrement is 0, @p{__sf_roundPackToF64()} shall return
 *   the largest finite double with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_09}: If and only if the number
 *   does not overflow (LLR 06) and the lowest 10 bits of @p sig (shifted, if
 *   @p exp was less than 0) are not 0, @p{__sf_roundPackToF64()} shall call
 *   @p feraiseexcept() once with @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_10}: If the number does not
 *   overflow (LLR 06), @p{__sf_roundPackToF64()} shall add @p roundIncrement to
 *   @p sig, shift the sum right by 10 bits, and clear bit 0 of it if and only
 *   if @p roundNearEven is true and the lowest 10 bits of @p sig before the
 *   addition were 0x200 (a tie, rounded to even).
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_11}: If and only if the number
 *   does not overflow (LLR 06) and @p sig, rounded and shifted, is 0,
 *   @p{__sf_roundPackToF64()} shall set @p exp to 0.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_12}: If the number does not
 *   overflow (LLR 06), @p{__sf_roundPackToF64()} shall return the number whose
 *   bits are @p{packToF64UI( sign, exp, sig )}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_13}: If @p roundNearEven is
 *   false and @p roundingMode is not the direction away from zero,
 *   @p{__sf_roundPackToF64()} shall set @p roundIncrement to 0.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_14}: If @p sign is true,
 *   @p{__sf_roundPackToF64()} shall take @p{FE_DOWNWARD} as the direction away
 *   from zero.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_15}: If @p sign is false,
 *   @p{__sf_roundPackToF64()} shall take @p{FE_UPWARD} as the direction away
 *   from zero.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04,
 *     HLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 *
 * @design
 * 1. Call @p fegetround(), and store the result in @p roundingMode.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01}
 * 2. Set @p roundNearEven to @p{(roundingMode == FE_TONEAREST)}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_01}
 * 3. Set @p roundIncrement to @p{0x200}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_02}
 * 4. If @p roundNearEven is false:
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_13}
 *    1. If @p sign is true: @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_14}
 *       1. Set @p awayMode to @p{FE_DOWNWARD}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_15}
 *       1. Set @p awayMode to @p{FE_UPWARD}.
 *    3. If @p roundingMode is equal to @p awayMode:
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_03}
 *       1. Set @p roundIncrement to @p{0x3FF}.
 *    4. Otherwise: @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_13}
 *       1. Set @p roundIncrement to @p 0.
 * 5. Set @p roundBits to @p{sig & 0x3FF}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_09},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_10}
 * 6. If @p{(uint16_t) exp} is greater than or equal to @p{0x7FD}:
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_06},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_07},
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_08}
 *    1. If @p exp is less than @p 0:
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04},
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 *       1. Call @p{__sf_shiftRightJam64()} with the arguments @p sig and
 *          @p{-exp}, and store the result in @p sig.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04}
 *       2. Set @p exp to @p 0. @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04}
 *       3. Set @p roundBits to @p{sig & 0x3FF}.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_04},
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 *       4. If @p roundBits is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_05}
 *          1. Call @p feraiseexcept() with the argument @p{FE_UNDERFLOW}.
 *    2. Otherwise, if @p exp is greater than @p{0x7FD} or
 *       @p{sig + roundIncrement} is greater than or equal to
 *       @p{UINT64_C( 0x8000000000000000 )}:
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_06},
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_07},
 *       @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_08}
 *       1. Call @p feraiseexcept() with the argument
 *          @p{FE_OVERFLOW | FE_INEXACT}.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_06}
 *       2. Set @p uiZ to @p{packToF64UI( sign, 0x7FF, 0 ) - ! roundIncrement}.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_07},
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_08}
 *       3. Go to the label @p uiZ.
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_07},
 *          @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_08}
 * 7. Set @p sig to @p{(sig + roundIncrement) >> 10}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_10}
 * 8. If @p roundBits is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_09}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 * 9. Clear the bits @p{(! (roundBits ^ 0x200) & roundNearEven)} in @p sig.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_10}
 * 10. If @p sig is equal to @p 0:
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_11}
 *     1. Set @p exp to @p 0.
 * 11. Set @p uiZ to @p{packToF64UI( sign, exp, sig )}.
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_12}
 * 12. Label @p{uiZ}: @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_07},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_08},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_12}
 * 13. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_07},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_08},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_12}
 * 14. Return @p uZ.f. @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_07},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_08},
 *     @llrref{LLRQ_LIBM_S_CONV___SF_ROUNDPACKTOF64_12}
 *
 * @calls
 * - fegetround()
 * - `__sf_shiftRightJam64()`
 * - feraiseexcept()
 */
float64_t
 __sf_roundPackToF64( bool sign, int_fast16_t exp, uint_fast64_t sig )
{
    int roundingMode;
    int awayMode;
    bool roundNearEven;
    uint_fast16_t roundIncrement, roundBits;
    uint_fast64_t uiZ;
    sf_ui64_f64_t uZ;

    roundingMode = fegetround();
    roundNearEven = (roundingMode == FE_TONEAREST);
    roundIncrement = 0x200;
    if ( ! roundNearEven ) {
        if ( sign ) {
            awayMode = FE_DOWNWARD;
        } else {
            awayMode = FE_UPWARD;
        }
        if ( roundingMode == awayMode ) {
            roundIncrement = 0x3FF;
        } else {
            roundIncrement = 0;
        }
    }
    roundBits = sig & 0x3FF;
    if ( 0x7FD <= (uint16_t) exp ) {
        if ( exp < 0 ) {
            sig = __sf_shiftRightJam64( sig, -exp );
            exp = 0;
            roundBits = sig & 0x3FF;
            if ( roundBits ) {
                (void) feraiseexcept( FE_UNDERFLOW );
            }
        } else if (
            (0x7FD < exp)
                || (UINT64_C( 0x8000000000000000 ) <= sig + roundIncrement)
        ) {
            (void) feraiseexcept(
                FE_OVERFLOW | FE_INEXACT );
            uiZ = packToF64UI( sign, 0x7FF, 0 ) - ! roundIncrement;
            goto uiZ;
        }
    }
    sig = (sig + roundIncrement) >> 10;
    if ( roundBits ) {
        (void) feraiseexcept( FE_INEXACT );
    }
    sig &= ~(uint_fast64_t) (! (roundBits ^ 0x200) & roundNearEven);
    if ( ! sig ) {
        exp = 0;
    }
    uiZ = packToF64UI( sign, exp, sig );
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __sf_f32UIToCommonNaN
 *
 * @description
 * Takes the sign and the fraction of a NaN, a float given by its bits, for a
 * conversion to another format (softfloat_f32UIToCommonNaN() of SoftFloat). A
 * signaling NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{uiA, uint_fast32_t, [in] The bits of the NaN.}
 * @row{zPtr, sf_common_nan_t *, [out] The sign and the fraction.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_01}: If the NaN is a quiet
 *   one, @p{__sf_f32UIToCommonNaN()} shall store at @p zPtr its sign and its
 *   fraction, from bit 63 of the upper 64 bits downward, and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_01,
 *     LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_02}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_02}: If the NaN is a
 *   signaling one, @p{__sf_f32UIToCommonNaN()} shall store at @p zPtr its sign
 *   and its fraction, from bit 63 of the upper 64 bits downward, and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_01,
 *     LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_01}: If and only if
 *   @p{softfloat_isSigNaNF32UI( uiA )} is true, @p{__sf_f32UIToCommonNaN()}
 *   shall call @p feraiseexcept() once with @p{FE_INVALID}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_01,
 *     HLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_02}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_02}:
 *   @p{__sf_f32UIToCommonNaN()} shall set @p{zPtr->sign} to @p{uiA >> 31},
 *   @p{zPtr->v64} to @p uiA shifted left by 41 bits and @p{zPtr->v0} to 0.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_01,
 *     HLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_02}
 *
 * @design
 * 1. If @p{softfloat_isSigNaNF32UI( uiA )} is true:
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_01}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 * 2. Set @p{zPtr->sign} to @p{uiA >> 31}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_02}
 * 3. Set @p{zPtr->v64} to @p{(uint_fast64_t) uiA << 41}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_02}
 * 4. Set @p{zPtr->v0} to @p 0.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F32UITOCOMMONNAN_02}
 *
 * @calls
 * - feraiseexcept()
 */
void __sf_f32UIToCommonNaN( uint_fast32_t uiA, sf_common_nan_t *zPtr )
{

    if ( softfloat_isSigNaNF32UI( uiA ) ) {
        (void) feraiseexcept( FE_INVALID );
    }
    zPtr->sign = uiA >> 31;
    zPtr->v64 = (uint_fast64_t) uiA << 41;
    zPtr->v0 = 0;

}

/**
 * @funcname __sf_f64UIToCommonNaN
 *
 * @description
 * Takes the sign and the fraction of a NaN, a double given by its bits, for a
 * conversion to another format (softfloat_f64UIToCommonNaN() of SoftFloat). A
 * signaling NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{uiA, uint_fast64_t, [in] The bits of the NaN.}
 * @row{zPtr, sf_common_nan_t *, [out] The sign and the fraction.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_01}: If the NaN is a quiet
 *   one, @p{__sf_f64UIToCommonNaN()} shall store at @p zPtr its sign and its
 *   fraction, from bit 63 of the upper 64 bits downward, and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_01,
 *     LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_02}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_02}: If the NaN is a
 *   signaling one, @p{__sf_f64UIToCommonNaN()} shall store at @p zPtr its sign
 *   and its fraction, from bit 63 of the upper 64 bits downward, and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_01,
 *     LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_01}: If and only if
 *   @p{softfloat_isSigNaNF64UI( uiA )} is true, @p{__sf_f64UIToCommonNaN()}
 *   shall call @p feraiseexcept() once with @p{FE_INVALID}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_01,
 *     HLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_02}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_02}:
 *   @p{__sf_f64UIToCommonNaN()} shall set @p{zPtr->sign} to @p{uiA >> 63},
 *   @p{zPtr->v64} to @p uiA shifted left by 12 bits and @p{zPtr->v0} to 0.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_01,
 *     HLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_02}
 *
 * @design
 * 1. If @p{softfloat_isSigNaNF64UI( uiA )} is true:
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_01}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 * 2. Set @p{zPtr->sign} to @p{uiA >> 63}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_02}
 * 3. Set @p{zPtr->v64} to @p{uiA << 12}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_02}
 * 4. Set @p{zPtr->v0} to @p 0.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F64UITOCOMMONNAN_02}
 *
 * @calls
 * - feraiseexcept()
 */
void __sf_f64UIToCommonNaN( uint_fast64_t uiA, sf_common_nan_t *zPtr )
{

    if ( softfloat_isSigNaNF64UI( uiA ) ) {
        (void) feraiseexcept( FE_INVALID );
    }
    zPtr->sign = uiA >> 63;
    zPtr->v64 = uiA << 12;
    zPtr->v0 = 0;

}

/**
 * @funcname __sf_f128UIToCommonNaN
 *
 * @description
 * Takes the sign and the fraction of a NaN, a long double given by its bits,
 * for a conversion to another format (softfloat_f128UIToCommonNaN() of
 * SoftFloat). A signaling NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{uiA64, uint_fast64_t, [in] The upper 64 bits of the NaN.}
 * @row{uiA0, uint_fast64_t, [in] The lower 64 bits of the NaN.}
 * @row{zPtr, sf_common_nan_t *, [out] The sign and the fraction.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{NaNSig, sf_uint128_t, The fraction, from its upper bit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_01}: If the NaN is a quiet
 *   one, @p{__sf_f128UIToCommonNaN()} shall store at @p zPtr its sign and its
 *   fraction, from bit 63 of the upper 64 bits downward, and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_01,
 *     LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}: If the NaN is a
 *   signaling one, @p{__sf_f128UIToCommonNaN()} shall store at @p zPtr its sign
 *   and its fraction, from bit 63 of the upper 64 bits downward, and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_01,
 *     LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_01}: If and only if
 *   @p{softfloat_isSigNaNF128UI( uiA64, uiA0 )} is true,
 *   @p{__sf_f128UIToCommonNaN()} shall call @p feraiseexcept() once with
 *   @p{FE_INVALID}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_01,
 *     HLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}
 * - @llrid{LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}:
 *   @p{__sf_f128UIToCommonNaN()} shall set @p{zPtr->sign} to @p{uiA64 >> 63},
 *   and @p{zPtr->v64} and @p{zPtr->v0} to the halves of the 128 bits of
 *   @p uiA64 and @p uiA0 shifted left by 16 bits with
 *   @p{__sf_shortShiftLeft128()}, called once.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_01,
 *     HLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}
 *
 * @design
 * 1. If @p{softfloat_isSigNaNF128UI( uiA64, uiA0 )} is true:
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_01}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 * 2. Call @p{__sf_shortShiftLeft128()} with the arguments @p uiA64, @p uiA0 and
 *    @p 16, and store the result in @p NaNSig.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}
 * 3. Set @p{zPtr->sign} to @p{uiA64 >> 63}.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}
 * 4. Set @p{zPtr->v64} to @p NaNSig.v64.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}
 * 5. Set @p{zPtr->v0} to @p NaNSig.v0.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_F128UITOCOMMONNAN_02}
 *
 * @calls
 * - feraiseexcept()
 * - `__sf_shortShiftLeft128()`
 */
void
 __sf_f128UIToCommonNaN(
     uint_fast64_t uiA64, uint_fast64_t uiA0, sf_common_nan_t *zPtr )
{
    sf_uint128_t NaNSig;

    if ( softfloat_isSigNaNF128UI( uiA64, uiA0 ) ) {
        (void) feraiseexcept( FE_INVALID );
    }
    NaNSig = __sf_shortShiftLeft128( uiA64, uiA0, 16 );
    zPtr->sign = uiA64 >> 63;
    zPtr->v64 = NaNSig.v64;
    zPtr->v0 = NaNSig.v0;

}

/**
 * @funcname __sf_commonNaNToF32UI
 *
 * @description
 * Makes the bits of a quiet float NaN from the sign and the fraction of a NaN
 * of another format (softfloat_commonNaNToF32UI() of SoftFloat).
 *
 * @params
 * @table
 * @row{aPtr, const sf_common_nan_t *, [in] The sign and the fraction.}
 * @endtable
 *
 * @return The bits of the NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_COMMONNANTOF32UI_01}:
 *   @p{__sf_commonNaNToF32UI()} shall return the bits of the quiet float NaN
 *   with the sign @p{aPtr->sign}, whose fraction is the upper 23 bits of
 *   @p{aPtr->v64}, with its upper bit set.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF32UI_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF32UI_01}:
 *   @p{__sf_commonNaNToF32UI()} shall return the bits 0x7FC00000, with bit 31
 *   set to @p{aPtr->sign} and the bits of @p{aPtr->v64} shifted right by 41
 *   bits set.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_COMMONNANTOF32UI_01}
 *
 * @design
 * 1. Return @p{(uint_fast32_t) aPtr->sign << 31 | 0x7FC00000 | aPtr->v64 >>
 *    41}. @llrref{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF32UI_01}
 *
 * @calls
 * None.
 */
uint_fast32_t __sf_commonNaNToF32UI( const sf_common_nan_t *aPtr )
{

    return (uint_fast32_t) aPtr->sign << 31 | 0x7FC00000 | aPtr->v64 >> 41;

}

/**
 * @funcname __sf_commonNaNToF64UI
 *
 * @description
 * Makes the bits of a quiet double NaN from the sign and the fraction of a NaN
 * of another format (softfloat_commonNaNToF64UI() of SoftFloat).
 *
 * @params
 * @table
 * @row{aPtr, const sf_common_nan_t *, [in] The sign and the fraction.}
 * @endtable
 *
 * @return The bits of the NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_COMMONNANTOF64UI_01}:
 *   @p{__sf_commonNaNToF64UI()} shall return the bits of the quiet double NaN
 *   with the sign @p{aPtr->sign}, whose fraction is the upper 52 bits of
 *   @p{aPtr->v64}, with its upper bit set.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF64UI_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF64UI_01}:
 *   @p{__sf_commonNaNToF64UI()} shall return the bits 0x7FF8000000000000, with
 *   bit 63 set to @p{aPtr->sign} and the bits of @p{aPtr->v64} shifted right by
 *   12 bits set.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_COMMONNANTOF64UI_01}
 *
 * @design
 * 1. Return @p{(uint_fast64_t) aPtr->sign << 63 | UINT64_C( 0x7FF8000000000000
 *    ) | aPtr->v64 >> 12}. @llrref{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF64UI_01}
 *
 * @calls
 * None.
 */
uint_fast64_t __sf_commonNaNToF64UI( const sf_common_nan_t *aPtr )
{

    return
        (uint_fast64_t) aPtr->sign << 63 | UINT64_C( 0x7FF8000000000000 )
            | aPtr->v64 >> 12;

}

/**
 * @funcname __sf_commonNaNToF128UI
 *
 * @description
 * Makes the bits of a quiet long double NaN from the sign and the fraction of a
 * NaN of another format (softfloat_commonNaNToF128UI() of SoftFloat).
 *
 * @params
 * @table
 * @row{aPtr, const sf_common_nan_t *, [in] The sign and the fraction.}
 * @endtable
 *
 * @return The bits of the NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uiZ, sf_uint128_t, The bits of the NaN}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_CONV___SF_COMMONNANTOF128UI_01}:
 *   @p{__sf_commonNaNToF128UI()} shall return the bits of the quiet long double
 *   NaN with the sign @p{aPtr->sign}, whose fraction is the upper 112 bits of
 *   the 128 that @p{aPtr->v64} (the upper half) and @p{aPtr->v0} make, with its
 *   upper bit set.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF128UI_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF128UI_01}:
 *   @p{__sf_commonNaNToF128UI()} shall shift the 128 bits of @p{aPtr->v64} and
 *   @p{aPtr->v0} right by 16 bits with @p{__sf_shortShiftRight128()}, called
 *   once, and return the result with the bits 0x7FFF800000000000 of its upper
 *   half set and bit 63 of it set to @p{aPtr->sign}.
 *   @traced_from{HLRQ_LIBM_S_CONV___SF_COMMONNANTOF128UI_01}
 *
 * @design
 * 1. Call @p{__sf_shortShiftRight128()} with the arguments @p{aPtr->v64},
 *    @p{aPtr->v0} and @p 16, and store the result in @p uiZ.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF128UI_01}
 * 2. Set the bits @p{(uint_fast64_t) aPtr->sign << 63 | UINT64_C(
 *    0x7FFF800000000000 )} in @p uiZ.v64.
 *    @llrref{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF128UI_01}
 * 3. Return @p uiZ. @llrref{LLRQ_LIBM_S_CONV___SF_COMMONNANTOF128UI_01}
 *
 * @calls
 * - `__sf_shortShiftRight128()`
 */
sf_uint128_t __sf_commonNaNToF128UI( const sf_common_nan_t *aPtr )
{
    sf_uint128_t uiZ;

    uiZ = __sf_shortShiftRight128( aPtr->v64, aPtr->v0, 16 );
    uiZ.v64 |= (uint_fast64_t) aPtr->sign << 63 |
        UINT64_C( 0x7FFF800000000000 );
    return uiZ;

}
