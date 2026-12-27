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
 * (source/s_addMagsF128.c, s_subMagsF128.c, s_normRoundPackToF128.c,
 * s_roundPackToF128.c, s_normSubnormalF128Sig.c and
 * ARM-VFPv2/s_propagateNaNF128UI.c) to libpok's mathematical library
 * (libpok/libm/arm64/softfloat), in one file: the rounding direction is that of
 * FPCR and the exceptions are the flags of FPSR, through fegetround() and
 * feraiseexcept(), instead of the variables of SoftFloat; the rounding to
 * nearest with ties away from zero, the rounding to odd and the detection of
 * tininess after rounding, which arm64 doesn't have, are left out; the names of
 * the external functions are reserved ones (__sf_ for softfloat_); the
 * structures and the union are the typedefs of softfloat.h; the switches of the
 * configuration are resolved (SOFTFLOAT_FAST_INT64, little endian); the file
 * and the functions have Doxygen headers, with their requirements. One space on
 * each side of the binary operators, also in the code that the comments quote;
 * the bodies of if, else and loops are in braces; if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * The steps of the arithmetic of binary128 numbers: the magnitudes, the
 * rounding and the NaNs (libm, from Berkeley SoftFloat 3e).
 */

#include <fenv.h>
#include <stdbool.h>
#include <stdint.h>

#include "softfloat.h"

/**
 * @funcname __sf_addMagsF128
 *
 * @description
 * Adds the magnitudes of two binary128 numbers, A and B, given by their bits,
 * and gives the sum a sign: the sum of two numbers of the same sign, or the
 * difference of two numbers of opposite signs (softfloat_addMagsF128() of
 * SoftFloat).
 *
 * @params
 * @table
 * @row{uiA64, uint_fast64_t, [in] The upper 64 bits of the first operand, A.}
 * @row{uiA0, uint_fast64_t, [in] The lower 64 bits of A.}
 * @row{uiB64, uint_fast64_t, [in] The upper 64 bits of the second operand, B.}
 * @row{uiB0, uint_fast64_t, [in] The lower 64 bits of B.}
 * @row{signZ, bool, [in] The sign of the result, that of A: true for a negative
 *   one.}
 * @endtable
 *
 * @return The sum of the magnitudes with the sign @p signZ, rounded, an
 * infinity or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{expA, int_fast32_t, The biased exponent of A}
 * @row{sigA, sf_uint128_t, The significand of A}
 * @row{expB, int_fast32_t, The biased exponent of B}
 * @row{sigB, sf_uint128_t, The significand of B}
 * @row{expDiff, int_fast32_t, The difference of the exponents, then the
 *   distance of the alignment}
 * @row{uiZ, sf_uint128_t, The bits of a result that is not rounded}
 * @row{sigZ, sf_uint128_t, The significand of the sum}
 * @row{expZ, int_fast32_t, The exponent of the sum}
 * @row{sigZExtra, uint_fast64_t, The bits of the sum below @p{sigZ}}
 * @row{sig128Extra, sf_uint128_extra_t, A shifted significand}
 * @row{uZ, sf_ui128_f128_t, A result that is not rounded}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}: If A and B are finite,
 *   @p{__sf_addMagsF128()} shall return the sum of their magnitudes, with the
 *   sign @p signZ, rounded to a long double in the current rounding direction,
 *   and raise the floating-point exceptions of that rounding: @p{FE_INEXACT} if
 *   the sum is not exact, @p{FE_OVERFLOW} and @p{FE_INEXACT} if it overflows,
 *   none if it is exact.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_05,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_06,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_07,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_08,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_09,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_10,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_11,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_12,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_13,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_14,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}: If A is an infinity and B is
 *   not a NaN, @p{__sf_addMagsF128()} shall return A and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}: If B is an infinity and A is
 *   finite, @p{__sf_addMagsF128()} shall return the infinity with the sign
 *   @p signZ and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_04}: If A or B is a NaN and
 *   neither is a signaling NaN, @p{__sf_addMagsF128()} shall return the NaN,
 *   that of A if both are NaNs, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_05}: If A or B is a signaling NaN,
 *   @p{__sf_addMagsF128()} shall return that NaN, that of A if both are
 *   signaling NaNs, made quiet, and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}: @p{__sf_addMagsF128()} shall
 *   set @p expA and @p sigA to the biased exponent and the fraction of A,
 *   @p expB and @p sigB to those of B, and @p expDiff to @p{expA - expB}.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01,
 *     HLRQ_LIBM_S_F128___SF_ADDMAGSF128_02,
 *     HLRQ_LIBM_S_F128___SF_ADDMAGSF128_03,
 *     HLRQ_LIBM_S_F128___SF_ADDMAGSF128_04,
 *     HLRQ_LIBM_S_F128___SF_ADDMAGSF128_05}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}: If @p expA is 0x7FFF,
 *   @p expDiff is 0 and @p sigA or @p sigB is not 0, or @p expB is 0x7FFF,
 *   @p expDiff is less than 0 and @p sigB is not 0, or @p expA is 0x7FFF,
 *   @p expDiff is greater than 0 and @p sigA is not 0, @p{__sf_addMagsF128()}
 *   shall call @p{__sf_propagateNaNF128UI()} once with @p uiA64, @p uiA0,
 *   @p uiB64 and @p uiB0, and return the number whose bits are its result.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_04,
 *     HLRQ_LIBM_S_F128___SF_ADDMAGSF128_05}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}: If @p expA is 0x7FFF, @p sigA
 *   is 0, and @p expDiff is greater than 0, or is 0 with @p sigB 0,
 *   @p{__sf_addMagsF128()} shall return the number whose bits are @p uiA64 and
 *   @p uiA0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04}: If @p expB is 0x7FFF, @p sigB
 *   is 0 and @p expDiff is less than 0, @p{__sf_addMagsF128()} shall return the
 *   infinity with the sign @p signZ.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_05}: If @p expA and @p expB are 0,
 *   @p{__sf_addMagsF128()} shall return the number with the sign @p signZ whose
 *   other bits are the sum of @p sigA and @p sigB, computed with
 *   @p{__sf_add128()} called once (a carry into bit 112 makes it a normal
 *   number).
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_06}: If @p expA and @p expB are
 *   equal and neither 0 nor 0x7FFF, @p{__sf_addMagsF128()} shall set @p sigZ to
 *   the sum of @p sigA and @p sigB, computed with @p{__sf_add128()} called
 *   once, set bit 49 of @p sigZ.v64 (the sum of the implicit bits), and set
 *   @p expZ to @p expA and @p sigZExtra to 0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_07}: If @p expDiff is less than 0,
 *   @p expB is not 0x7FFF and @p expA is not 0, @p{__sf_addMagsF128()} shall
 *   set @p expZ to @p expB, set bit 48 of @p sigA.v64 and shift @p sigA right
 *   by @p{-expDiff} bits into @p sigA and @p sigZExtra with
 *   @p{__sf_shiftRightJam128Extra()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_08}: If @p expDiff is less than
 *   -1, @p expB is not 0x7FFF and @p expA is 0, @p{__sf_addMagsF128()} shall
 *   set @p expZ to @p expB, increment @p expDiff and shift @p sigA right by
 *   @p{-expDiff} bits into @p sigA and @p sigZExtra with
 *   @p{__sf_shiftRightJam128Extra()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_09}: If @p expDiff is -1 and
 *   @p expA is 0, @p{__sf_addMagsF128()} shall set @p expZ to @p expB, set
 *   @p sigZExtra to 0 and leave @p sigA as it is.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_10}: If @p expDiff is greater than
 *   0, @p expA is not 0x7FFF and @p expB is not 0, @p{__sf_addMagsF128()} shall
 *   set @p expZ to @p expA, set bit 48 of @p sigB.v64 and shift @p sigB right
 *   by @p expDiff bits into @p sigB and @p sigZExtra with
 *   @p{__sf_shiftRightJam128Extra()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_11}: If @p expDiff is greater than
 *   1, @p expA is not 0x7FFF and @p expB is 0, @p{__sf_addMagsF128()} shall set
 *   @p expZ to @p expA, decrement @p expDiff and shift @p sigB right by
 *   @p expDiff bits into @p sigB and @p sigZExtra with
 *   @p{__sf_shiftRightJam128Extra()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_12}: If @p expDiff is 1 and
 *   @p expB is 0, @p{__sf_addMagsF128()} shall set @p expZ to @p expA, set
 *   @p sigZExtra to 0 and leave @p sigB as it is.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_13}: If @p expDiff is not 0 and A
 *   and B are finite, @p{__sf_addMagsF128()} shall set @p sigZ to the sum of
 *   @p sigA, with bit 48 of its upper half set (the implicit bit of the operand
 *   that was not shifted), and @p sigB, computed with @p{__sf_add128()} called
 *   once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_14}: If @p expDiff is not 0, A and
 *   B are finite and @p sigZ.v64 is less than @p{0x0002000000000000},
 *   @p{__sf_addMagsF128()} shall decrement @p expZ, call
 *   @p{__sf_roundPackToF128()} once with @p signZ, @p expZ, @p sigZ.v64,
 *   @p sigZ.v0 and @p sigZExtra, and return its result.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}: If A and B are finite and
 *   @p expA or @p expB is not 0, and if @p expDiff is 0 or @p sigZ.v64 is
 *   @p{0x0002000000000000} or more, @p{__sf_addMagsF128()} shall shift @p sigZ
 *   and @p sigZExtra right by 1 bit with @p{__sf_shortShiftRightJam128Extra()},
 *   called once, call @p{__sf_roundPackToF128()} once with @p signZ, @p expZ,
 *   @p sigZ.v64, @p sigZ.v0 and @p sigZExtra, and return its result.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 *
 * @design
 * 1. Set @p expA to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * 2. Set @p sigA.v64 to @p{fracF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * 3. Set @p sigA.v0 to @p uiA0. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * 4. Set @p expB to @p{expF128UI64( uiB64 )}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * 5. Set @p sigB.v64 to @p{fracF128UI64( uiB64 )}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * 6. Set @p sigB.v0 to @p uiB0. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * 7. Set @p expDiff to @p{expA - expB}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_01}
 * 8. If @p expDiff is equal to @p 0:
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_05},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_06}
 *    1. If @p expA is equal to @p{0x7FFF}:
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 *       1. If @p{sigA.v64 | sigA.v0 | sigB.v64 | sigB.v0} is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}
 *          1. Go to the label @p{propagateNaN}.
 *       2. Set @p uiZ.v64 to @p uiA64.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 *       3. Set @p uiZ.v0 to @p uiA0.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 *       4. Go to the label @p uiZ.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 *    2. Call @p{__sf_add128()} with the arguments @p sigA.v64, @p sigA.v0,
 *       @p sigB.v64 and @p sigB.v0, and store the result in @p sigZ.
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_05},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_06}
 *    3. If @p expA is equal to @p 0:
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_05}
 *       1. Set @p uiZ.v64 to @p{packToF128UI64( signZ, 0, sigZ.v64 )}.
 *       2. Set @p uiZ.v0 to @p sigZ.v0.
 *       3. Go to the label @p uiZ.
 *    4. Set @p expZ to @p expA. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_06}
 *    5. Set the bits @p{UINT64_C( 0x0002000000000000 )} in @p sigZ.v64.
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_06}
 *    6. Set @p sigZExtra to @p 0. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_06}
 *    7. Go to the label @p{shiftRight1}.
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_06},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}
 * 9. If @p expDiff is less than @p 0:
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_07},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_08},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_09}
 *    1. If @p expB is equal to @p{0x7FFF}:
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04}
 *       1. If @p{sigB.v64 | sigB.v0} is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}
 *          1. Go to the label @p{propagateNaN}.
 *       2. Set @p uiZ.v64 to @p{packToF128UI64( signZ, 0x7FFF, 0 )}.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04}
 *       3. Set @p uiZ.v0 to @p 0. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04}
 *       4. Go to the label @p uiZ.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04}
 *    2. Set @p expZ to @p expB. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_07},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_08},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_09}
 *    3. If @p expA is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_07}
 *       1. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sigA.v64.
 *    4. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_08},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_09}
 *       1. Increment @p expDiff.
 *       2. Set @p sigZExtra to @p 0.
 *       3. If @p expDiff is equal to @p 0:
 *          @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_09}
 *          1. Go to the label @p{newlyAligned}.
 *    5. Call @p{__sf_shiftRightJam128Extra()} with the arguments @p sigA.v64,
 *       @p sigA.v0, @p 0 and @p{-expDiff}, and store the result in
 *       @p sig128Extra. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_07},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_08}
 *    6. Set @p sigA to @p sig128Extra.v.
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_07},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_08}
 *    7. Set @p sigZExtra to @p sig128Extra.extra.
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_07},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_08}
 * 10. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_10},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_11},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_12}
 *     1. If @p expA is equal to @p{0x7FFF}:
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02},
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 *        1. If @p{sigA.v64 | sigA.v0} is not equal to @p 0:
 *           @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}
 *           1. Go to the label @p{propagateNaN}.
 *        2. Set @p uiZ.v64 to @p uiA64.
 *           @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 *        3. Set @p uiZ.v0 to @p uiA0.
 *           @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 *        4. Go to the label @p uiZ.
 *           @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03}
 *     2. Set @p expZ to @p expA. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_10},
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_11},
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_12}
 *     3. If @p expB is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_10}
 *        1. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sigB.v64.
 *     4. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_11},
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_12}
 *        1. Decrement @p expDiff.
 *        2. Set @p sigZExtra to @p 0.
 *        3. If @p expDiff is equal to @p 0:
 *           @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_12}
 *           1. Go to the label @p{newlyAligned}.
 *     5. Call @p{__sf_shiftRightJam128Extra()} with the arguments @p sigB.v64,
 *        @p sigB.v0, @p 0 and @p expDiff, and store the result in
 *        @p sig128Extra. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_10},
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_11}
 *     6. Set @p sigB to @p sig128Extra.v.
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_10},
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_11}
 *     7. Set @p sigZExtra to @p sig128Extra.extra.
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_10},
 *        @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_11}
 * 11. Label @p{newlyAligned}: @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_13}
 * 12. Call @p{__sf_add128()} with the arguments
 *     @p{sigA.v64 | UINT64_C( 0x0001000000000000 )}, @p sigA.v0, @p sigB.v64
 *     and @p sigB.v0, and store the result in @p sigZ.
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_13}
 * 13. Decrement @p expZ. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_14}
 * 14. If @p sigZ.v64 is less than @p{UINT64_C( 0x0002000000000000 )}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_14}
 *     1. Go to the label @p{roundAndPack}.
 * 15. Increment @p expZ. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}
 * 16. Label @p{shiftRight1}: @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}
 * 17. Call @p{__sf_shortShiftRightJam128Extra()} with the arguments
 *     @p sigZ.v64, @p sigZ.v0, @p sigZExtra and @p 1, and store the result in
 *     @p sig128Extra. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}
 * 18. Set @p sigZ to @p sig128Extra.v.
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}
 * 19. Set @p sigZExtra to @p sig128Extra.extra.
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}
 * 20. Label @p{roundAndPack}: @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_14},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}
 * 21. Call @p{__sf_roundPackToF128()} with the arguments @p signZ, @p expZ,
 *     @p sigZ.v64, @p sigZ.v0 and @p sigZExtra, and return its result.
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_14},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_15}
 * 22. Label @p{propagateNaN}: @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}
 * 23. Call @p{__sf_propagateNaNF128UI()} with the arguments @p uiA64, @p uiA0,
 *     @p uiB64 and @p uiB0, and store the result in @p uiZ.
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02}
 * 24. Label @p{uiZ}: @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_05}
 * 25. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_05}
 * 26. Return @p uZ.f. @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_03},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_04},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ADDMAGSF128_05}
 *
 * @calls
 * - `__sf_add128()`
 * - `__sf_shiftRightJam128Extra()`
 * - `__sf_shortShiftRightJam128Extra()`
 * - `__sf_roundPackToF128()`
 * - `__sf_propagateNaNF128UI()`
 */
float128_t
 __sf_addMagsF128(
     uint_fast64_t uiA64,
     uint_fast64_t uiA0,
     uint_fast64_t uiB64,
     uint_fast64_t uiB0,
     bool signZ
 )
{
    int_fast32_t expA;
    sf_uint128_t sigA;
    int_fast32_t expB;
    sf_uint128_t sigB;
    int_fast32_t expDiff;
    sf_uint128_t uiZ, sigZ;
    int_fast32_t expZ;
    uint_fast64_t sigZExtra;
    sf_uint128_extra_t sig128Extra;
    sf_ui128_f128_t uZ;

    expA = expF128UI64( uiA64 );
    sigA.v64 = fracF128UI64( uiA64 );
    sigA.v0 = uiA0;
    expB = expF128UI64( uiB64 );
    sigB.v64 = fracF128UI64( uiB64 );
    sigB.v0 = uiB0;
    expDiff = expA - expB;
    if ( ! expDiff ) {
        if ( expA == 0x7FFF ) {
            if ( sigA.v64 | sigA.v0 | sigB.v64 | sigB.v0 ) {
                goto propagateNaN;
            }
            uiZ.v64 = uiA64;
            uiZ.v0 = uiA0;
            goto uiZ;
        }
        sigZ = __sf_add128( sigA.v64, sigA.v0, sigB.v64, sigB.v0 );
        if ( ! expA ) {
            uiZ.v64 = packToF128UI64( signZ, 0, sigZ.v64 );
            uiZ.v0 = sigZ.v0;
            goto uiZ;
        }
        expZ = expA;
        sigZ.v64 |= UINT64_C( 0x0002000000000000 );
        sigZExtra = 0;
        goto shiftRight1;
    }
    if ( expDiff < 0 ) {
        if ( expB == 0x7FFF ) {
            if ( sigB.v64 | sigB.v0 ) {
                goto propagateNaN;
            }
            uiZ.v64 = packToF128UI64( signZ, 0x7FFF, 0 );
            uiZ.v0 = 0;
            goto uiZ;
        }
        expZ = expB;
        if ( expA ) {
            sigA.v64 |= UINT64_C( 0x0001000000000000 );
        } else {
            ++expDiff;
            sigZExtra = 0;
            if ( ! expDiff ) {
                goto newlyAligned;
            }
        }
        sig128Extra =
            __sf_shiftRightJam128Extra( sigA.v64, sigA.v0, 0, -expDiff );
        sigA = sig128Extra.v;
        sigZExtra = sig128Extra.extra;
    } else {
        if ( expA == 0x7FFF ) {
            if ( sigA.v64 | sigA.v0 ) {
                goto propagateNaN;
            }
            uiZ.v64 = uiA64;
            uiZ.v0 = uiA0;
            goto uiZ;
        }
        expZ = expA;
        if ( expB ) {
            sigB.v64 |= UINT64_C( 0x0001000000000000 );
        } else {
            --expDiff;
            sigZExtra = 0;
            if ( ! expDiff ) {
                goto newlyAligned;
            }
        }
        sig128Extra =
            __sf_shiftRightJam128Extra( sigB.v64, sigB.v0, 0, expDiff );
        sigB = sig128Extra.v;
        sigZExtra = sig128Extra.extra;
    }
 newlyAligned:
    sigZ =
        __sf_add128(
            sigA.v64 | UINT64_C( 0x0001000000000000 ),
            sigA.v0,
            sigB.v64,
            sigB.v0
        );
    --expZ;
    if ( sigZ.v64 < UINT64_C( 0x0002000000000000 ) ) {
        goto roundAndPack;
    }
    ++expZ;
 shiftRight1:
    sig128Extra =
        __sf_shortShiftRightJam128Extra(
            sigZ.v64, sigZ.v0, sigZExtra, 1 );
    sigZ = sig128Extra.v;
    sigZExtra = sig128Extra.extra;
 roundAndPack:
    return
        __sf_roundPackToF128( signZ, expZ, sigZ.v64, sigZ.v0, sigZExtra );
 propagateNaN:
    uiZ = __sf_propagateNaNF128UI( uiA64, uiA0, uiB64, uiB0 );
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __sf_subMagsF128
 *
 * @description
 * Subtracts the magnitudes of two binary128 numbers, A and B, given by their
 * bits, and gives the difference a sign: the sum of two numbers of opposite
 * signs, or the difference of two numbers of the same sign
 * (softfloat_subMagsF128() of SoftFloat).
 *
 * @params
 * @table
 * @row{uiA64, uint_fast64_t, [in] The upper 64 bits of the first operand, A.}
 * @row{uiA0, uint_fast64_t, [in] The lower 64 bits of A.}
 * @row{uiB64, uint_fast64_t, [in] The upper 64 bits of the second operand, B.}
 * @row{uiB0, uint_fast64_t, [in] The lower 64 bits of B.}
 * @row{signZ, bool, [in] The sign of the result if the magnitude of A is the
 *   larger, that of A: true for a negative one.}
 * @endtable
 *
 * @return The difference of the magnitudes, rounded, a zero, an infinity or a
 * NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{expA, int_fast32_t, The biased exponent of A}
 * @row{sigA, sf_uint128_t, The significand of A, shifted left by 4 bits}
 * @row{expB, int_fast32_t, The biased exponent of B}
 * @row{sigB, sf_uint128_t, The significand of B, shifted left by 4 bits}
 * @row{sigZ, sf_uint128_t, The significand of the difference}
 * @row{expDiff, int_fast32_t, The difference of the exponents, then the
 *   distance of the alignment}
 * @row{expZ, int_fast32_t, The exponent of the difference}
 * @row{uiZ, sf_uint128_t, The bits of a result that is not rounded}
 * @row{uZ, sf_ui128_f128_t, That result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}: If A and B are finite and
 *   their magnitudes differ, @p{__sf_subMagsF128()} shall return the difference
 *   of the magnitudes, with the sign @p signZ if that of A is the larger and
 *   with the opposite sign if that of B is, rounded to a long double in the
 *   current rounding direction, and raise @p{FE_INEXACT} if it is not exact, no
 *   floating-point exception if it is.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_05,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_08,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_09,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_10,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_11,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_12,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_13,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_14,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_15,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_16,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_17,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_18}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_02}: If A and B are finite, their
 *   magnitudes are equal and the rounding direction is not @p{FE_DOWNWARD},
 *   @p{__sf_subMagsF128()} shall return +0 and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_04}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_03}: If A and B are finite, their
 *   magnitudes are equal and the rounding direction is @p{FE_DOWNWARD},
 *   @p{__sf_subMagsF128()} shall return -0 and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_04}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_04}: If A is an infinity and B is
 *   finite, @p{__sf_subMagsF128()} shall return A and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_05}: If B is an infinity and A is
 *   finite, @p{__sf_subMagsF128()} shall return the infinity with the sign
 *   opposite to @p signZ and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_06}: If A and B are infinities,
 *   @p{__sf_subMagsF128()} shall return the default NaN (positive and quiet,
 *   the other bits of its fraction 0) and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}: If A or B is a NaN and
 *   neither is a signaling NaN, @p{__sf_subMagsF128()} shall return the NaN,
 *   that of A if both are NaNs, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_08}: If A or B is a signaling NaN,
 *   @p{__sf_subMagsF128()} shall return that NaN, that of A if both are
 *   signaling NaNs, made quiet, and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01,
 *     LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}: @p{__sf_subMagsF128()} shall
 *   set @p expA to the biased exponent of A and @p sigA to its fraction shifted
 *   left by 4 bits with @p{__sf_shortShiftLeft128()}, set @p expB and @p sigB
 *   in the same way from B, and set @p expDiff to @p{expA - expB}.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01,
 *     HLRQ_LIBM_S_F128___SF_SUBMAGSF128_02,
 *     HLRQ_LIBM_S_F128___SF_SUBMAGSF128_03,
 *     HLRQ_LIBM_S_F128___SF_SUBMAGSF128_04,
 *     HLRQ_LIBM_S_F128___SF_SUBMAGSF128_05,
 *     HLRQ_LIBM_S_F128___SF_SUBMAGSF128_06,
 *     HLRQ_LIBM_S_F128___SF_SUBMAGSF128_07,
 *     HLRQ_LIBM_S_F128___SF_SUBMAGSF128_08}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02}: If @p expA is 0x7FFF,
 *   @p expDiff is 0 and @p sigA or @p sigB is not 0, or @p expB is 0x7FFF,
 *   @p expDiff is less than 0 and @p sigB is not 0, or @p expA is 0x7FFF,
 *   @p expDiff is greater than 0 and @p sigA is not 0, @p{__sf_subMagsF128()}
 *   shall call @p{__sf_propagateNaNF128UI()} once with @p uiA64, @p uiA0,
 *   @p uiB64 and @p uiB0, and return the number whose bits are its result.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_07,
 *     HLRQ_LIBM_S_F128___SF_SUBMAGSF128_08}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03}: If @p expA and @p expB are
 *   0x7FFF and @p sigA and @p sigB are 0, @p{__sf_subMagsF128()} shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return the number whose
 *   bits are @p{defaultNaNF128UI64} and @p{defaultNaNF128UI0}.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_06}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_04}: If @p expA and @p expB are
 *   equal and not 0x7FFF and @p sigA and @p sigB are equal,
 *   @p{__sf_subMagsF128()} shall call @p fegetround() once and return the zero
 *   that is negative if and only if its result is @p{FE_DOWNWARD}.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_02,
 *     HLRQ_LIBM_S_F128___SF_SUBMAGSF128_03}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_05}: If @p expA and @p expB are
 *   equal and not 0x7FFF and @p sigA and @p sigB differ, @p{__sf_subMagsF128()}
 *   shall set @p expZ to @p expA, or to 1 if @p expA is 0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06}: If @p expB is 0x7FFF,
 *   @p expDiff is less than 0 and @p sigB is 0, @p{__sf_subMagsF128()} shall
 *   return the infinity whose sign is the opposite of @p signZ.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_05}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}: If @p expA is 0x7FFF,
 *   @p expDiff is greater than 0 and @p sigA is 0, @p{__sf_subMagsF128()} shall
 *   return the number whose bits are @p uiA64 and @p uiA0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_04}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_08}: If @p expDiff is less than 0,
 *   @p expB is not 0x7FFF and @p expA is not 0, @p{__sf_subMagsF128()} shall
 *   set bit 52 of @p sigA.v64 and shift @p sigA right by @p{-expDiff} bits with
 *   @p{__sf_shiftRightJam128()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_09}: If @p expDiff is less than
 *   -1, @p expB is not 0x7FFF and @p expA is 0, @p{__sf_subMagsF128()} shall
 *   increment @p expDiff and shift @p sigA right by @p{-expDiff} bits with
 *   @p{__sf_shiftRightJam128()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_10}: If @p expDiff is -1 and
 *   @p expA is 0, @p{__sf_subMagsF128()} shall leave @p sigA as it is.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_11}: If @p expDiff is less than 0
 *   and @p expB is not 0x7FFF, @p{__sf_subMagsF128()} shall set @p expZ to
 *   @p expB and set bit 52 of @p sigB.v64.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_12}: If @p expDiff is greater than
 *   0, @p expA is not 0x7FFF and @p expB is not 0, @p{__sf_subMagsF128()} shall
 *   set bit 52 of @p sigB.v64 and shift @p sigB right by @p expDiff bits with
 *   @p{__sf_shiftRightJam128()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_13}: If @p expDiff is greater than
 *   1, @p expA is not 0x7FFF and @p expB is 0, @p{__sf_subMagsF128()} shall
 *   decrement @p expDiff and shift @p sigB right by @p expDiff bits with
 *   @p{__sf_shiftRightJam128()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_14}: If @p expDiff is 1 and
 *   @p expB is 0, @p{__sf_subMagsF128()} shall leave @p sigB as it is.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_15}: If @p expDiff is greater than
 *   0 and @p expA is not 0x7FFF, @p{__sf_subMagsF128()} shall set @p expZ to
 *   @p expA and set bit 52 of @p sigA.v64.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_16}: If A and B are finite, and
 *   @p expDiff is less than 0 or is 0 with @p sigA less than @p sigB,
 *   @p{__sf_subMagsF128()} shall invert @p signZ and set @p sigZ to @p sigB
 *   less @p sigA, computed with @p{__sf_sub128()} called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_17}: If A and B are finite, and
 *   @p expDiff is greater than 0 or is 0 with @p sigB less than @p sigA,
 *   @p{__sf_subMagsF128()} shall leave @p signZ as it is and set @p sigZ to
 *   @p sigA less @p sigB, computed with @p{__sf_sub128()} called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_18}: If A and B are finite and
 *   their magnitudes differ, @p{__sf_subMagsF128()} shall call
 *   @p{__sf_normRoundPackToF128()} once with @p signZ, @p{expZ - 5},
 *   @p sigZ.v64 and @p sigZ.v0, and return its result.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 *
 * @design
 * 1. Set @p expA to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * 2. Set @p sigA.v64 to @p{fracF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * 3. Set @p sigA.v0 to @p uiA0. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * 4. Set @p expB to @p{expF128UI64( uiB64 )}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * 5. Set @p sigB.v64 to @p{fracF128UI64( uiB64 )}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * 6. Set @p sigB.v0 to @p uiB0. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * 7. Call @p{__sf_shortShiftLeft128()} with the arguments @p sigA.v64,
 *    @p sigA.v0 and @p 4, and store the result in @p sigA.
 *    @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * 8. Call @p{__sf_shortShiftLeft128()} with the arguments @p sigB.v64,
 *    @p sigB.v0 and @p 4, and store the result in @p sigB.
 *    @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * 9. Set @p expDiff to @p{expA - expB}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_01}
 * 10. If @p expDiff is greater than @p 0:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_12},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_13},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_14},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_15}
 *     1. Go to the label @p{expABigger}.
 * 11. If @p expDiff is less than @p 0:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_08},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_09},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_10},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_11}
 *     1. Go to the label @p{expBBigger}.
 * 12. If @p expA is equal to @p{0x7FFF}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03}
 *     1. If @p{sigA.v64 | sigA.v0 | sigB.v64 | sigB.v0} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02}
 *        1. Go to the label @p{propagateNaN}.
 *     2. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03}
 *     3. Set @p uiZ.v64 to @p{defaultNaNF128UI64}.
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03}
 *     4. Set @p uiZ.v0 to @p{defaultNaNF128UI0}.
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03}
 *     5. Go to the label @p uiZ. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03}
 * 13. Set @p expZ to @p expA. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_05}
 * 14. If @p expZ is equal to @p 0:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_05}
 *     1. Set @p expZ to @p 1.
 * 15. If @p sigB.v64 is less than @p{sigA.v64}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_17}
 *     1. Go to the label @p{aBigger}.
 * 16. If @p sigA.v64 is less than @p{sigB.v64}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_16}
 *     1. Go to the label @p{bBigger}.
 * 17. If @p sigB.v0 is less than @p{sigA.v0}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_17}
 *     1. Go to the label @p{aBigger}.
 * 18. If @p sigA.v0 is less than @p{sigB.v0}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_16}
 *     1. Go to the label @p{bBigger}.
 * 19. Call @p fegetround(), and set @p uiZ.v64 to
 *     @p{packToF128UI64( (fegetround() == FE_DOWNWARD), 0, 0 )}.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_04}
 * 20. Set @p uiZ.v0 to @p 0. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_04}
 * 21. Go to the label @p uiZ. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_04}
 * 22. Label @p{expBBigger}: @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_08},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_09},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_10},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_11}
 * 23. If @p expB is equal to @p{0x7FFF}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06}
 *     1. If @p{sigB.v64 | sigB.v0} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02}
 *        1. Go to the label @p{propagateNaN}.
 *     2. Set @p uiZ.v64 to @p{packToF128UI64( signZ ^ 1, 0x7FFF, 0 )}.
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06}
 *     3. Set @p uiZ.v0 to @p 0. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06}
 *     4. Go to the label @p uiZ. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06}
 * 24. If @p expA is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_08}
 *     1. Set the bits @p{UINT64_C( 0x0010000000000000 )} in @p sigA.v64.
 * 25. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_09},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_10}
 *     1. Increment @p expDiff.
 *     2. If @p expDiff is equal to @p 0:
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_10}
 *        1. Go to the label @p{newlyAlignedBBigger}.
 * 26. Call @p{__sf_shiftRightJam128()} with the arguments @p sigA.v64,
 *     @p sigA.v0 and @p{-expDiff}, and store the result in @p sigA.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_08},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_09}
 * 27. Label @p{newlyAlignedBBigger}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_10},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_11}
 * 28. Set @p expZ to @p expB. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_11}
 * 29. Set the bits @p{UINT64_C( 0x0010000000000000 )} in @p sigB.v64.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_11}
 * 30. Label @p{bBigger}: @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_16}
 * 31. Set @p signZ to @p{! signZ}.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_16}
 * 32. Call @p{__sf_sub128()} with the arguments @p sigB.v64, @p sigB.v0,
 *     @p sigA.v64 and @p sigA.v0, and store the result in @p sigZ.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_16}
 * 33. Go to the label @p{normRoundPack}.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_16},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_18}
 * 34. Label @p{expABigger}: @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_12},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_13},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_14},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_15}
 * 35. If @p expA is equal to @p{0x7FFF}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}
 *     1. If @p{sigA.v64 | sigA.v0} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02}
 *        1. Go to the label @p{propagateNaN}.
 *     2. Set @p uiZ.v64 to @p uiA64.
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}
 *     3. Set @p uiZ.v0 to @p uiA0.
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}
 *     4. Go to the label @p uiZ. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}
 * 36. If @p expB is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_12}
 *     1. Set the bits @p{UINT64_C( 0x0010000000000000 )} in @p sigB.v64.
 * 37. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_13},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_14}
 *     1. Decrement @p expDiff.
 *     2. If @p expDiff is equal to @p 0:
 *        @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_14}
 *        1. Go to the label @p{newlyAlignedABigger}.
 * 38. Call @p{__sf_shiftRightJam128()} with the arguments @p sigB.v64,
 *     @p sigB.v0 and @p expDiff, and store the result in @p sigB.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_12},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_13}
 * 39. Label @p{newlyAlignedABigger}:
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_14},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_15}
 * 40. Set @p expZ to @p expA. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_15}
 * 41. Set the bits @p{UINT64_C( 0x0010000000000000 )} in @p sigA.v64.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_15}
 * 42. Label @p{aBigger}: @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_17}
 * 43. Call @p{__sf_sub128()} with the arguments @p sigA.v64, @p sigA.v0,
 *     @p sigB.v64 and @p sigB.v0, and store the result in @p sigZ.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_17}
 * 44. Label @p{normRoundPack}: @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_18}
 * 45. Call @p{__sf_normRoundPackToF128()} with the arguments @p signZ,
 *     @p{expZ - 5}, @p sigZ.v64 and @p sigZ.v0, and return its result.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_18}
 * 46. Label @p{propagateNaN}: @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02}
 * 47. Call @p{__sf_propagateNaNF128UI()} with the arguments @p uiA64, @p uiA0,
 *     @p uiB64 and @p uiB0, and store the result in @p uiZ.
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02}
 * 48. Label @p{uiZ}: @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_04},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}
 * 49. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_04},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}
 * 50. Return @p uZ.f. @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_02},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_03},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_04},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_06},
 *     @llrref{LLRQ_LIBM_S_F128___SF_SUBMAGSF128_07}
 *
 * @calls
 * - `__sf_shortShiftLeft128()`
 * - feraiseexcept()
 * - fegetround()
 * - `__sf_shiftRightJam128()`
 * - `__sf_sub128()`
 * - `__sf_normRoundPackToF128()`
 * - `__sf_propagateNaNF128UI()`
 */
float128_t
 __sf_subMagsF128(
     uint_fast64_t uiA64,
     uint_fast64_t uiA0,
     uint_fast64_t uiB64,
     uint_fast64_t uiB0,
     bool signZ
 )
{
    int_fast32_t expA;
    sf_uint128_t sigA;
    int_fast32_t expB;
    sf_uint128_t sigB, sigZ;
    int_fast32_t expDiff, expZ;
    sf_uint128_t uiZ;
    sf_ui128_f128_t uZ;

    expA = expF128UI64( uiA64 );
    sigA.v64 = fracF128UI64( uiA64 );
    sigA.v0 = uiA0;
    expB = expF128UI64( uiB64 );
    sigB.v64 = fracF128UI64( uiB64 );
    sigB.v0 = uiB0;
    sigA = __sf_shortShiftLeft128( sigA.v64, sigA.v0, 4 );
    sigB = __sf_shortShiftLeft128( sigB.v64, sigB.v0, 4 );
    expDiff = expA - expB;
    if ( 0 < expDiff ) {
        goto expABigger;
    }
    if ( expDiff < 0 ) {
        goto expBBigger;
    }
    if ( expA == 0x7FFF ) {
        if ( sigA.v64 | sigA.v0 | sigB.v64 | sigB.v0 ) {
            goto propagateNaN;
        }
        (void) feraiseexcept( FE_INVALID );
        uiZ.v64 = defaultNaNF128UI64;
        uiZ.v0 = defaultNaNF128UI0;
        goto uiZ;
    }
    expZ = expA;
    if ( ! expZ ) {
        expZ = 1;
    }
    if ( sigB.v64 < sigA.v64 ) {
        goto aBigger;
    }
    if ( sigA.v64 < sigB.v64 ) {
        goto bBigger;
    }
    if ( sigB.v0 < sigA.v0 ) {
        goto aBigger;
    }
    if ( sigA.v0 < sigB.v0 ) {
        goto bBigger;
    }
    uiZ.v64 =
        packToF128UI64(
            (fegetround() == FE_DOWNWARD), 0, 0 );
    uiZ.v0 = 0;
    goto uiZ;
 expBBigger:
    if ( expB == 0x7FFF ) {
        if ( sigB.v64 | sigB.v0 ) {
            goto propagateNaN;
        }
        uiZ.v64 = packToF128UI64( signZ ^ 1, 0x7FFF, 0 );
        uiZ.v0 = 0;
        goto uiZ;
    }
    if ( expA ) {
        sigA.v64 |= UINT64_C( 0x0010000000000000 );
    } else {
        ++expDiff;
        if ( ! expDiff ) {
            goto newlyAlignedBBigger;
        }
    }
    sigA = __sf_shiftRightJam128( sigA.v64, sigA.v0, -expDiff );
 newlyAlignedBBigger:
    expZ = expB;
    sigB.v64 |= UINT64_C( 0x0010000000000000 );
 bBigger:
    signZ = ! signZ;
    sigZ = __sf_sub128( sigB.v64, sigB.v0, sigA.v64, sigA.v0 );
    goto normRoundPack;
 expABigger:
    if ( expA == 0x7FFF ) {
        if ( sigA.v64 | sigA.v0 ) {
            goto propagateNaN;
        }
        uiZ.v64 = uiA64;
        uiZ.v0 = uiA0;
        goto uiZ;
    }
    if ( expB ) {
        sigB.v64 |= UINT64_C( 0x0010000000000000 );
    } else {
        --expDiff;
        if ( ! expDiff ) {
            goto newlyAlignedABigger;
        }
    }
    sigB = __sf_shiftRightJam128( sigB.v64, sigB.v0, expDiff );
 newlyAlignedABigger:
    expZ = expA;
    sigA.v64 |= UINT64_C( 0x0010000000000000 );
 aBigger:
    sigZ = __sf_sub128( sigA.v64, sigA.v0, sigB.v64, sigB.v0 );
 normRoundPack:
    return __sf_normRoundPackToF128( signZ, expZ - 5, sigZ.v64, sigZ.v0 );
 propagateNaN:
    uiZ = __sf_propagateNaNF128UI( uiA64, uiA0, uiB64, uiB0 );
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __sf_normRoundPackToF128
 *
 * @description
 * Makes a binary128 number from a sign, an exponent and a significand whose
 * leading bit may be at any place: it moves that bit to its place (bit 112) and
 * rounds the number if it needs to (softfloat_normRoundPackToF128() of
 * SoftFloat).
 *
 * @params
 * @table
 * @row{sign, bool, [in] The sign: true for a negative number.}
 * @row{exp, int_fast32_t, [in] The exponent, one less than the biased exponent
 *   of the number if bit 112 of the significand is its leading bit.}
 * @row{sig64, uint_fast64_t, [in] The upper 64 bits of the significand.}
 * @row{sig0, uint_fast64_t, [in] The lower 64 bits of the significand.}
 * @endtable
 *
 * @return The number, rounded.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{shiftDist, int_fast8_t, The distance of the leading bit from its place,
 *   positive to the left}
 * @row{sig128, sf_uint128_t, The significand, shifted left}
 * @row{uZ, sf_ui128_f128_t, A result that needs no rounding}
 * @row{sigExtra, uint_fast64_t, The bits of the significand below bit 0}
 * @row{sig128Extra, sf_uint128_extra_t, The significand, shifted right}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01}: If @p sig64 or
 *   @p sig0 is not 0, @p{__sf_normRoundPackToF128()} shall return the number
 *   with the sign @p sign whose magnitude is the integer of 128 bits that
 *   @p sig64 (its upper half) and @p sig0 make, times 2 raised to the power
 *   @p{exp - 16494}, rounded to a long double in the current rounding
 *   direction, and raise the floating-point exceptions of that rounding: none
 *   if it is exact.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01,
 *     LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02,
 *     LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_03,
 *     LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_04,
 *     LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_06,
 *     LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_07}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02}: If @p sig64 and
 *   @p sig0 are 0 and @p exp is from 113 to 32877,
 *   @p{__sf_normRoundPackToF128()} shall return the zero with the sign @p sign
 *   and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01,
 *     LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02,
 *     LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_03,
 *     LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01}: If and only if
 *   @p sig64 is 0, @p{__sf_normRoundPackToF128()} shall subtract 64 from
 *   @p exp, set @p sig64 to @p sig0 and set @p sig0 to 0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02}
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02}:
 *   @p{__sf_normRoundPackToF128()} shall set @p shiftDist to the result of
 *   @p{__sf_countLeadingZeros64()}, called once with @p sig64, less 15, and
 *   subtract it from @p exp.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02}
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_03}: If and only if
 *   @p shiftDist is greater than 0, @p{__sf_normRoundPackToF128()} shall shift
 *   @p sig64 and @p sig0 left by @p shiftDist bits with
 *   @p{__sf_shortShiftLeft128()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02}
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_04}: If @p shiftDist is 0
 *   or more, @p exp is from 0 to 0x7FFC, and @p sig64 or @p sig0 is not 0,
 *   @p{__sf_normRoundPackToF128()} shall return the number whose bits are
 *   @p{packToF128UI64( sign, exp, sig64 )} and @p sig0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_05}: If @p shiftDist is 0
 *   or more, @p exp is from 0 to 0x7FFC, and @p sig64 and @p sig0 are 0,
 *   @p{__sf_normRoundPackToF128()} shall return the zero with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02}
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_06}: If @p shiftDist is 0
 *   or more and @p exp is less than 0 or greater than 0x7FFC,
 *   @p{__sf_normRoundPackToF128()} shall call @p{__sf_roundPackToF128()} once
 *   with @p sign, @p exp, @p sig64, @p sig0 and 0, and return its result.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_07}: If @p shiftDist is
 *   less than 0, @p{__sf_normRoundPackToF128()} shall shift @p sig64 and
 *   @p sig0 right by @p{-shiftDist} bits into @p sig64, @p sig0 and @p sigExtra
 *   with @p{__sf_shortShiftRightJam128Extra()}, called once, call
 *   @p{__sf_roundPackToF128()} once with @p sign, @p exp, @p sig64, @p sig0 and
 *   @p sigExtra, and return its result.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01}
 *
 * @design
 * 1. If @p sig64 is equal to @p 0:
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_01}
 *    1. Subtract @p 64 from @p exp.
 *    2. Set @p sig64 to @p sig0.
 *    3. Set @p sig0 to @p 0.
 * 2. Set @p shiftDist to @p{__sf_countLeadingZeros64( sig64 ) - 15}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02}
 * 3. Subtract @p shiftDist from @p exp.
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_02}
 * 4. If @p shiftDist is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_03},
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_04},
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_05},
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_06}
 *    1. If @p shiftDist is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_03}
 *       1. Call @p{__sf_shortShiftLeft128()} with the arguments @p sig64,
 *          @p sig0 and @p shiftDist, and store the result in @p sig128.
 *       2. Set @p sig64 to @p sig128.v64.
 *       3. Set @p sig0 to @p sig128.v0.
 *    2. If @p{(uint32_t) exp} is less than @p{0x7FFD}:
 *       @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_04},
 *       @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_05}
 *       1. If @p{sig64 | sig0} is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_04}
 *          1. Set @p uZ.ui.v64 to @p{packToF128UI64( sign, exp, sig64 )}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_05}
 *          1. Set @p uZ.ui.v64 to @p{packToF128UI64( sign, 0, sig64 )}.
 *       3. Set @p uZ.ui.v0 to @p sig0.
 *       4. Return @p uZ.f.
 *    3. Set @p sigExtra to @p 0.
 *       @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_06}
 * 5. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_07}
 *    1. Call @p{__sf_shortShiftRightJam128Extra()} with the arguments @p sig64,
 *       @p sig0, @p 0 and @p{-shiftDist}, and store the result in
 *       @p sig128Extra.
 *    2. Set @p sig64 to @p sig128Extra.v.v64.
 *    3. Set @p sig0 to @p sig128Extra.v.v0.
 *    4. Set @p sigExtra to @p sig128Extra.extra.
 * 6. Call @p{__sf_roundPackToF128()} with the arguments @p sign, @p exp,
 *    @p sig64, @p sig0 and @p sigExtra, and return its result.
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_06},
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMROUNDPACKTOF128_07}
 *
 * @calls
 * - `__sf_countLeadingZeros64()`
 * - `__sf_shortShiftLeft128()`
 * - `__sf_shortShiftRightJam128Extra()`
 * - `__sf_roundPackToF128()`
 */
float128_t
 __sf_normRoundPackToF128(
     bool sign, int_fast32_t exp, uint_fast64_t sig64, uint_fast64_t sig0 )
{
    int_fast8_t shiftDist;
    sf_uint128_t sig128;
    sf_ui128_f128_t uZ;
    uint_fast64_t sigExtra;
    sf_uint128_extra_t sig128Extra;

    if ( ! sig64 ) {
        exp -= 64;
        sig64 = sig0;
        sig0 = 0;
    }
    shiftDist = __sf_countLeadingZeros64( sig64 ) - 15;
    exp -= shiftDist;
    if ( 0 <= shiftDist ) {
        if ( shiftDist ) {
            sig128 = __sf_shortShiftLeft128( sig64, sig0, shiftDist );
            sig64 = sig128.v64;
            sig0 = sig128.v0;
        }
        if ( (uint32_t) exp < 0x7FFD ) {
            if ( sig64 | sig0 ) {
                uZ.ui.v64 = packToF128UI64( sign, exp, sig64 );
            } else {
                uZ.ui.v64 = packToF128UI64( sign, 0, sig64 );
            }
            uZ.ui.v0 = sig0;
            return uZ.f;
        }
        sigExtra = 0;
    } else {
        sig128Extra =
            __sf_shortShiftRightJam128Extra( sig64, sig0, 0, -shiftDist );
        sig64 = sig128Extra.v.v64;
        sig0 = sig128Extra.v.v0;
        sigExtra = sig128Extra.extra;
    }
    return __sf_roundPackToF128( sign, exp, sig64, sig0, sigExtra );

}

/**
 * @funcname __sf_roundPackToF128
 *
 * @description
 * Makes a binary128 number from a sign, an exponent and a significand with 64
 * more bits, rounded in the current rounding direction, with the exceptions of
 * the rounding (softfloat_roundPackToF128() of SoftFloat): the last step of
 * every operation. The magnitude of the number before rounding (which its
 * requirements call the magnitude) is the integer of 128 bits that @p sig64
 * (its upper half) and @p sig0 make, plus the fraction @p sigExtra divided by 2
 * raised to the power 64, times 2 raised to the power @p{exp - 16494}. Bit 112
 * of the integer is its leading bit; the callers give no other.
 *
 * @params
 * @table
 * @row{sign, bool, [in] The sign: true for a negative number.}
 * @row{exp, int_fast32_t, [in] The exponent, one less than the biased exponent
 *   of the number, which the leading bit of the significand adds to it.}
 * @row{sig64, uint_fast64_t, [in] The upper 64 bits of the significand, from
 *   @p{0x0001000000000000} to @p{0x0001FFFFFFFFFFFF}.}
 * @row{sig0, uint_fast64_t, [in] The lower 64 bits of the significand.}
 * @row{sigExtra, uint_fast64_t, [in] The bits of the significand below bit 0;
 *   its bit 0 is also set for any bit lost below.}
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
 * @row{doIncrement, bool, Whether the significand is rounded up in magnitude}
 * @row{sig128Extra, sf_uint128_extra_t, The significand of a subnormal result}
 * @row{uiZ64, uint_fast64_t, The upper 64 bits of the result}
 * @row{uiZ0, uint_fast64_t, The lower 64 bits of the result}
 * @row{sig128, sf_uint128_t, The significand, rounded up}
 * @row{uZ, sf_ui128_f128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01}: If the magnitude is a
 *   long double, @p{__sf_roundPackToF128()} shall return the number with the
 *   sign @p sign and that magnitude, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_09,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_12,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_14,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_15}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02}: If the magnitude is not a
 *   long double and is not below the least normal long double, and if, rounded
 *   in the current rounding direction, it is not above the largest finite long
 *   double, @p{__sf_roundPackToF128()} shall return the number with the sign
 *   @p sign, rounded, and raise @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_09,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_10,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_12,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_14,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_15}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}: If the magnitude is below
 *   the least normal long double and is not a long double,
 *   @p{__sf_roundPackToF128()} shall return the number with the sign @p sign,
 *   rounded to a multiple of the least subnormal long double in the current
 *   rounding direction, and raise @p{FE_UNDERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_09,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_10,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_11,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_12,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_14,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_15}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}: If the magnitude, rounded
 *   to 113 bits in the current rounding direction, is above the largest finite
 *   long double, and the direction is @p{FE_TONEAREST} or the one toward the
 *   infinity with the sign @p sign, @p{__sf_roundPackToF128()} shall return
 *   that infinity and raise @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_06,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_14,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_15}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}: If the magnitude, rounded
 *   to 113 bits in the current rounding direction, is above the largest finite
 *   long double, and the direction is @p{FE_TOWARDZERO} or the one away from
 *   the infinity with the sign @p sign, @p{__sf_roundPackToF128()} shall return
 *   the largest finite long double with that sign and raise @p{FE_OVERFLOW} and
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_06,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_14,
 *     LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_15}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01}:
 *   @p{__sf_roundPackToF128()} shall set @p roundingMode to the result of
 *   @p fegetround(), called once, and @p roundNearEven to true if it is
 *   @p{FE_TONEAREST}, and to false if it is not.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02}: If @p roundNearEven is
 *   true, @p{__sf_roundPackToF128()} shall set @p doIncrement to true if
 *   @p sigExtra is @p{0x8000000000000000} or more, and to false if it is less.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}: If @p roundNearEven is
 *   false, @p{__sf_roundPackToF128()} shall set @p doIncrement to true if
 *   @p roundingMode is the direction away from zero and @p sigExtra is not 0,
 *   and to false if @p roundingMode is not that direction or @p sigExtra is 0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}: If @p exp is less than 0,
 *   @p{__sf_roundPackToF128()} shall shift @p sig64, @p sig0 and @p sigExtra
 *   right by @p{-exp} bits with @p{__sf_shiftRightJam128Extra()}, called once,
 *   set @p exp to 0, and set @p doIncrement again as LLR 02 and LLR 03 say,
 *   from the new @p sigExtra.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}: If and only if @p exp was
 *   less than 0 and the shifted @p sigExtra is not 0,
 *   @p{__sf_roundPackToF128()} shall call @p feraiseexcept() once with
 *   @p{FE_UNDERFLOW} (arm64 detects tininess before rounding).
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_06}: If @p exp is greater than
 *   0x7FFD, or @p exp is 0x7FFD, @p{__sf_eq128()}, called once, tells that
 *   @p sig64 is @p{0x0001FFFFFFFFFFFF} and @p sig0 is @p{0xFFFFFFFFFFFFFFFF},
 *   and @p doIncrement is true (the number overflows),
 *   @p{__sf_roundPackToF128()} shall call @p feraiseexcept() once with
 *   @p{FE_OVERFLOW | FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07}: If the number overflows
 *   (LLR 06), and @p roundNearEven is true or @p roundingMode is the direction
 *   away from zero, @p{__sf_roundPackToF128()} shall return the infinity with
 *   the sign @p sign.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08}: If the number overflows
 *   (LLR 06), @p roundNearEven is false and @p roundingMode is not the
 *   direction away from zero, @p{__sf_roundPackToF128()} shall return the
 *   largest finite long double with the sign @p sign.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_09}: If and only if the number
 *   does not overflow (LLR 06) and @p sigExtra (shifted, if @p exp was less
 *   than 0) is not 0, @p{__sf_roundPackToF128()} shall call @p feraiseexcept()
 *   once with @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_10}: If the number does not
 *   overflow (LLR 06) and @p doIncrement is true, @p{__sf_roundPackToF128()}
 *   shall add 1 to @p sig64 and @p sig0 with @p{__sf_add128()}, called once,
 *   and clear bit 0 of @p sig0 if and only if @p roundNearEven is true and the
 *   lowest 63 bits of @p sigExtra are 0 (a tie, rounded to even).
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_11}: If the number does not
 *   overflow (LLR 06), @p doIncrement is false and @p sig64 and @p sig0 are 0,
 *   @p{__sf_roundPackToF128()} shall set @p exp to 0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_12}: If the number does not
 *   overflow (LLR 06), @p doIncrement is false and @p sig64 or @p sig0 is not
 *   0, @p{__sf_roundPackToF128()} shall leave @p exp, @p sig64 and @p sig0 as
 *   they are.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13}: If the number does not
 *   overflow (LLR 06), @p{__sf_roundPackToF128()} shall return the number whose
 *   bits are @p{packToF128UI64( sign, exp, sig64 )} and @p sig0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_14}: If @p sign is true,
 *   @p{__sf_roundPackToF128()} shall take @p{FE_DOWNWARD} as the direction away
 *   from zero.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}
 * - @llrid{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_15}: If @p sign is false,
 *   @p{__sf_roundPackToF128()} shall take @p{FE_UPWARD} as the direction away
 *   from zero.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04,
 *     HLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}
 *
 * @design
 * 1. Call @p fegetround(), and store the result in @p roundingMode.
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01}
 * 2. If @p sign is true: @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_14}
 *    1. Set @p awayMode to @p{FE_DOWNWARD}.
 * 3. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_15}
 *    1. Set @p awayMode to @p{FE_UPWARD}.
 * 4. Set @p roundNearEven to @p{(roundingMode == FE_TONEAREST)}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_01}
 * 5. Set @p doIncrement to @p{(UINT64_C( 0x8000000000000000 ) <= sigExtra)}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_02}
 * 6. If @p roundNearEven is false:
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_03}
 *    1. Set @p doIncrement to @p{(roundingMode == awayMode) && sigExtra}.
 * 7. If @p{(uint32_t) exp} is greater than or equal to @p{0x7FFD}:
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_06},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07},
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08}
 *    1. If @p exp is less than @p 0:
 *       @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}
 *       1. Call @p{__sf_shiftRightJam128Extra()} with the arguments @p sig64,
 *          @p sig0, @p sigExtra and @p{-exp}, and store the result in
 *          @p sig128Extra. @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}
 *       2. Set @p sig64 to @p sig128Extra.v.v64.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}
 *       3. Set @p sig0 to @p sig128Extra.v.v0.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}
 *       4. Set @p sigExtra to @p sig128Extra.extra.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}
 *       5. Set @p exp to @p 0.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}
 *       6. If @p sigExtra is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_05}
 *          1. Call @p feraiseexcept() with the argument @p{FE_UNDERFLOW}.
 *       7. Set @p doIncrement to
 *          @p{(UINT64_C( 0x8000000000000000 ) <= sigExtra)}.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}
 *       8. If @p roundNearEven is false:
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_04}
 *          1. Set @p doIncrement to @p{(roundingMode == awayMode) && sigExtra}.
 *    2. Otherwise, if @p exp is greater than @p{0x7FFD}, or @p exp is equal to
 *       @p{0x7FFD} and the result of @p{__sf_eq128()}, called with the
 *       arguments @p sig64, @p sig0, @p{UINT64_C( 0x0001FFFFFFFFFFFF )} and
 *       @p{UINT64_C( 0xFFFFFFFFFFFFFFFF )}, is true and @p doIncrement is true:
 *       @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_06},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07},
 *       @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08}
 *       1. Call @p feraiseexcept() with the argument
 *          @p{FE_OVERFLOW | FE_INEXACT}.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_06}
 *       2. If @p roundNearEven is true or @p roundingMode is equal to
 *          @p awayMode: @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07}
 *          1. Set @p uiZ64 to @p{packToF128UI64( sign, 0x7FFF, 0 )}.
 *          2. Set @p uiZ0 to @p 0.
 *       3. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08}
 *          1. Set @p uiZ64 to @p{packToF128UI64( sign, 0x7FFE, UINT64_C(
 *             0x0000FFFFFFFFFFFF ) )}.
 *          2. Set @p uiZ0 to @p{UINT64_C( 0xFFFFFFFFFFFFFFFF )}.
 *       4. Go to the label @p{uiZ}.
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07},
 *          @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08}
 * 8. If @p sigExtra is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_09}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 * 9. If @p doIncrement is true:
 *    @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_10}
 *    1. Call @p{__sf_add128()} with the arguments @p sig64, @p sig0, @p 0 and
 *       @p 1, and store the result in @p sig128.
 *    2. Set @p sig64 to @p sig128.v64.
 *    3. Set @p sig0 to @p{sig128.v0 & ~(uint64_t) (! (sigExtra & UINT64_C(
 *       0x7FFFFFFFFFFFFFFF )) & roundNearEven)}.
 * 10. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_11},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_12}
 *     1. If @p{sig64 | sig0} is equal to @p 0:
 *        @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_11},
 *        @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_12}
 *        1. Set @p exp to @p 0.
 * 11. Set @p uiZ64 to @p{packToF128UI64( sign, exp, sig64 )}.
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13}
 * 12. Set @p uiZ0 to @p sig0. @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13}
 * 13. Label @p{uiZ}: @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13}
 * 14. Set @p uZ.ui.v64 to @p uiZ64.
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13}
 * 15. Set @p uZ.ui.v0 to @p uiZ0.
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13}
 * 16. Return @p uZ.f. @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_07},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_08},
 *     @llrref{LLRQ_LIBM_S_F128___SF_ROUNDPACKTOF128_13}
 *
 * @calls
 * - fegetround()
 * - `__sf_shiftRightJam128Extra()`
 * - feraiseexcept()
 * - `__sf_eq128()`
 * - `__sf_add128()`
 */
float128_t
 __sf_roundPackToF128(
     bool sign,
     int_fast32_t exp,
     uint_fast64_t sig64,
     uint_fast64_t sig0,
     uint_fast64_t sigExtra
 )
{
    int roundingMode;
    int awayMode;
    bool roundNearEven, doIncrement;
    sf_uint128_extra_t sig128Extra;
    uint_fast64_t uiZ64, uiZ0;
    sf_uint128_t sig128;
    sf_ui128_f128_t uZ;

    roundingMode = fegetround();
    if ( sign ) {
        awayMode = FE_DOWNWARD;
    } else {
        awayMode = FE_UPWARD;
    }
    roundNearEven = (roundingMode == FE_TONEAREST);
    doIncrement = (UINT64_C( 0x8000000000000000 ) <= sigExtra);
    if ( ! roundNearEven ) {
        doIncrement = (roundingMode == awayMode) && sigExtra;
    }
    if ( 0x7FFD <= (uint32_t) exp ) {
        if ( exp < 0 ) {
            sig128Extra =
                __sf_shiftRightJam128Extra( sig64, sig0, sigExtra, -exp );
            sig64 = sig128Extra.v.v64;
            sig0 = sig128Extra.v.v0;
            sigExtra = sig128Extra.extra;
            exp = 0;
            if ( sigExtra ) {
                (void) feraiseexcept( FE_UNDERFLOW );
            }
            doIncrement = (UINT64_C( 0x8000000000000000 ) <= sigExtra);
            if ( ! roundNearEven ) {
                doIncrement = (roundingMode == awayMode) && sigExtra;
            }
        } else if (
               (0x7FFD < exp)
            || ((exp == 0x7FFD)
                    && __sf_eq128(
                           sig64,
                           sig0,
                           UINT64_C( 0x0001FFFFFFFFFFFF ),
                           UINT64_C( 0xFFFFFFFFFFFFFFFF )
                       )
                    && doIncrement)
        ) {
            (void) feraiseexcept(
                FE_OVERFLOW | FE_INEXACT );
            if ( roundNearEven || (roundingMode == awayMode) ) {
                uiZ64 = packToF128UI64( sign, 0x7FFF, 0 );
                uiZ0 = 0;
            } else {
                uiZ64 =
                    packToF128UI64(
                        sign, 0x7FFE, UINT64_C( 0x0000FFFFFFFFFFFF ) );
                uiZ0 = UINT64_C( 0xFFFFFFFFFFFFFFFF );
            }
            goto uiZ;
        }
    }
    if ( sigExtra ) {
        (void) feraiseexcept( FE_INEXACT );
    }
    if ( doIncrement ) {
        sig128 = __sf_add128( sig64, sig0, 0, 1 );
        sig64 = sig128.v64;
        sig0 =
            sig128.v0
                & ~(uint64_t)
                       (! (sigExtra & UINT64_C( 0x7FFFFFFFFFFFFFFF ))
                            & roundNearEven);
    } else {
        if ( ! (sig64 | sig0) ) {
            exp = 0;
        }
    }
    uiZ64 = packToF128UI64( sign, exp, sig64 );
    uiZ0 = sig0;
 uiZ:
    uZ.ui.v64 = uiZ64;
    uZ.ui.v0 = uiZ0;
    return uZ.f;

}

/**
 * @funcname __sf_normSubnormalF128Sig
 *
 * @description
 * Normalizes the significand of a subnormal binary128 number: shifts it left
 * until its leading bit is at the place of the implicit bit of a normal number,
 * and gives the exponent that keeps the value (softfloat_normSubnormalF128Sig()
 * of SoftFloat).
 *
 * @params
 * @table
 * @row{sig64, uint_fast64_t, [in] The upper 48 bits of the fraction.}
 * @row{sig0, uint_fast64_t, [in] The lower 64 bits of the fraction.}
 * @endtable
 *
 * @return The exponent, 0 or less, and the significand.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{shiftDist, int_fast8_t, The distance of the shift, less 64 if @p sig64
 *   is 0}
 * @row{z, sf_exp32_sig128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01}: If @p sig64 or
 *   @p sig0 is not 0 and @p sig64 is less than @p{0x0001000000000000},
 *   @p{__sf_normSubnormalF128Sig()} shall return the significand of 128 bits
 *   that @p sig64 (its upper half) and @p sig0 make, shifted left so that its
 *   leading bit is bit 112, and the exponent 1 less the distance of the shift.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01,
 *     LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_02,
 *     LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_03,
 *     LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01}: If @p sig64 is 0,
 *   @p{__sf_normSubnormalF128Sig()} shall set @p shiftDist to the result of
 *   @p{__sf_countLeadingZeros64()}, called once with @p sig0, less 15, and
 *   return the exponent @p{-63 - shiftDist}.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_02}: If @p sig64 is 0 and
 *   @p shiftDist is less than 0, @p{__sf_normSubnormalF128Sig()} shall return
 *   the significand whose upper half is @p sig0 shifted right by @p{-shiftDist}
 *   bits and whose lower half is @p sig0 shifted left by @p{shiftDist & 63}
 *   bits.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_03}: If @p sig64 is 0 and
 *   @p shiftDist is 0 or more, @p{__sf_normSubnormalF128Sig()} shall return the
 *   significand whose upper half is @p sig0 shifted left by @p shiftDist bits
 *   and whose lower half is 0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01}
 * - @llrid{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_04}: If @p sig64 is not
 *   0, @p{__sf_normSubnormalF128Sig()} shall set @p shiftDist to the result of
 *   @p{__sf_countLeadingZeros64()}, called once with @p sig64, less 15, and
 *   return the exponent @p{1 - shiftDist} and the significand shifted left by
 *   @p shiftDist bits with @p{__sf_shortShiftLeft128()}, called once.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01}
 *
 * @design
 * 1. If @p sig64 is equal to @p 0:
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01},
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_02},
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_03}
 *    1. Set @p shiftDist to @p{__sf_countLeadingZeros64( sig0 ) - 15}.
 *       @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01}
 *    2. Set @p z.exp to @p{-63 - shiftDist}.
 *       @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01}
 *    3. If @p shiftDist is less than @p 0:
 *       @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_02}
 *       1. Set @p z.sig.v64 to @p{sig0 >> -shiftDist}.
 *       2. Set @p z.sig.v0 to @p{sig0 << (shiftDist & 63)}.
 *    4. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_03}
 *       1. Set @p z.sig.v64 to @p{sig0 << shiftDist}.
 *       2. Set @p z.sig.v0 to @p 0.
 * 2. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_04}
 *    1. Set @p shiftDist to @p{__sf_countLeadingZeros64( sig64 ) - 15}.
 *    2. Set @p z.exp to @p{1 - shiftDist}.
 *    3. Call @p{__sf_shortShiftLeft128()} with the arguments @p sig64, @p sig0
 *       and @p shiftDist, and store the result in @p z.sig.
 * 3. Return @p z. @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_01},
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_02},
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_03},
 *    @llrref{LLRQ_LIBM_S_F128___SF_NORMSUBNORMALF128SIG_04}
 *
 * @calls
 * - `__sf_countLeadingZeros64()`
 * - `__sf_shortShiftLeft128()`
 */
sf_exp32_sig128_t
 __sf_normSubnormalF128Sig( uint_fast64_t sig64, uint_fast64_t sig0 )
{
    int_fast8_t shiftDist;
    sf_exp32_sig128_t z;

    if ( ! sig64 ) {
        shiftDist = __sf_countLeadingZeros64( sig0 ) - 15;
        z.exp = -63 - shiftDist;
        if ( shiftDist < 0 ) {
            z.sig.v64 = sig0 >> -shiftDist;
            z.sig.v0 = sig0 << (shiftDist & 63);
        } else {
            z.sig.v64 = sig0 << shiftDist;
            z.sig.v0 = 0;
        }
    } else {
        shiftDist = __sf_countLeadingZeros64( sig64 ) - 15;
        z.exp = 1 - shiftDist;
        z.sig = __sf_shortShiftLeft128( sig64, sig0, shiftDist );
    }
    return z;

}

/**
 * @funcname __sf_propagateNaNF128UI
 *
 * @description
 * Chooses the NaN that an operation on two binary128 numbers, A and B, returns
 * when at least one of them is a NaN, as the instructions of arm64 do: a
 * signaling NaN before a quiet one, then A before B; the result is quiet
 * (softfloat_propagateNaNF128UI() of SoftFloat, for the ARM VFPv2). The numbers
 * are given by their bits.
 *
 * @params
 * @table
 * @row{uiA64, uint_fast64_t, [in] The upper 64 bits of the first operand, A.}
 * @row{uiA0, uint_fast64_t, [in] The lower 64 bits of A.}
 * @row{uiB64, uint_fast64_t, [in] The upper 64 bits of the second operand, B.}
 * @row{uiB0, uint_fast64_t, [in] The lower 64 bits of B.}
 * @endtable
 *
 * @return The bits of the NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{isSigNaNA, bool, Whether A is a signaling NaN}
 * @row{uiZ, sf_uint128_t, The bits of the result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_01}: If neither A nor B is
 *   a signaling NaN and at least one of them is a NaN,
 *   @p{__sf_propagateNaNF128UI()} shall return the bits of the NaN, those of A
 *   if both are NaNs, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_01,
 *     LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02,
 *     LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_03,
 *     LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_04}
 * - @hlrid{HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02}: If A or B is a
 *   signaling NaN, @p{__sf_propagateNaNF128UI()} shall return the bits of that
 *   NaN, those of A if both are signaling NaNs, with the upper bit of its
 *   fraction set (a quiet NaN), and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_01,
 *     LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02,
 *     LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_03,
 *     LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_01}:
 *   @p{__sf_propagateNaNF128UI()} shall set @p isSigNaNA to true if A is a
 *   signaling NaN, and to false if it is not.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_01,
 *     HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02}
 * - @llrid{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02}: If and only if
 *   @p isSigNaNA is true or B is a signaling NaN, @p{__sf_propagateNaNF128UI()}
 *   shall call @p feraiseexcept() once with @p{FE_INVALID}.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_01,
 *     HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02}
 * - @llrid{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_03}: If @p isSigNaNA is
 *   true, or B is not a signaling NaN and A is a NaN,
 *   @p{__sf_propagateNaNF128UI()} shall return @p uiA64, with bit 47 set, and
 *   @p uiA0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_01,
 *     HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02}
 * - @llrid{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_04}: If @p isSigNaNA is
 *   false, and B is a signaling NaN or A is not a NaN,
 *   @p{__sf_propagateNaNF128UI()} shall return @p uiB64, with bit 47 set, and
 *   @p uiB0.
 *   @traced_from{HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_01,
 *     HLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02}
 *
 * @design
 * 1. Set @p isSigNaNA to @p{softfloat_isSigNaNF128UI( uiA64, uiA0 )}.
 *    @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_01}
 * 2. If @p isSigNaNA is true or @p{softfloat_isSigNaNF128UI( uiB64, uiB0 )}
 *    holds: @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02},
 *    @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_03},
 *    @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_04}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *       @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_02}
 *    2. If @p isSigNaNA is true:
 *       @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_03}
 *       1. Go to the label @p{returnNonsigA}.
 *    3. Go to the label @p{returnNonsigB}.
 *       @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_04}
 * 3. If @p{isNaNF128UI( uiA64, uiA0 )} holds:
 *    @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_03}
 *    1. Label @p{returnNonsigA}:
 *    2. Set @p uiZ.v64 to @p uiA64.
 *    3. Set @p uiZ.v0 to @p uiA0.
 * 4. Otherwise: @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_04}
 *    1. Label @p{returnNonsigB}:
 *    2. Set @p uiZ.v64 to @p uiB64.
 *    3. Set @p uiZ.v0 to @p uiB0.
 * 5. Set the bits @p{UINT64_C( 0x0000800000000000 )} in @p uiZ.v64.
 *    @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_03},
 *    @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_04}
 * 6. Return @p uiZ. @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_03},
 *    @llrref{LLRQ_LIBM_S_F128___SF_PROPAGATENANF128UI_04}
 *
 * @calls
 * - feraiseexcept()
 */
sf_uint128_t
 __sf_propagateNaNF128UI(
     uint_fast64_t uiA64,
     uint_fast64_t uiA0,
     uint_fast64_t uiB64,
     uint_fast64_t uiB0
 )
{
    bool isSigNaNA;
    sf_uint128_t uiZ;

    isSigNaNA = softfloat_isSigNaNF128UI( uiA64, uiA0 );
    if ( isSigNaNA || softfloat_isSigNaNF128UI( uiB64, uiB0 ) ) {
        (void) feraiseexcept( FE_INVALID );
        if ( isSigNaNA ) {
            goto returnNonsigA;
        }
        goto returnNonsigB;
    }
    if ( isNaNF128UI( uiA64, uiA0 ) ) {
 returnNonsigA:
        uiZ.v64 = uiA64;
        uiZ.v0 = uiA0;
    } else {
 returnNonsigB:
        uiZ.v64 = uiB64;
        uiZ.v0 = uiB0;
    }
    uiZ.v64 |= UINT64_C( 0x0000800000000000 );
    return uiZ;

}
