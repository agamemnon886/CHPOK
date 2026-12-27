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
 * (source/f128_add.c, f128_sub.c, f128_mul.c, f128_div.c, f128_eq.c, f128_lt.c
 * and f128_le.c) to libpok's mathematical library
 * (libpok/libm/arm64/softfloat), in one file: f128_add(), f128_sub(),
 * f128_mul() and f128_div() have the names that the compiler calls, __addtf3(),
 * __subtf3(), __multf3() and __divtf3(); the sum and the difference call the
 * functions of the magnitudes directly, not through a pointer (INLINE_LEVEL 2);
 * the rounding direction is that of FPCR and the exceptions are the flags of
 * FPSR, through fegetround() and feraiseexcept(), instead of the variables of
 * SoftFloat; the names of the other external functions are reserved ones
 * (__sf_f128_ for f128_, __sf_ for softfloat_); the structures and the union
 * are the typedefs of softfloat.h; the switches of the configuration are
 * resolved (SOFTFLOAT_FAST_INT64, little endian); the file and the functions
 * have Doxygen headers, with their requirements. One space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * The arithmetic and the comparisons of long double on arm64, binary128
 * numbers, in software: the functions that the compiler calls for the
 * arithmetic operators, and those that tf.c compares with (libm, from Berkeley
 * SoftFloat 3e).
 */

#include <fenv.h>
#include <stdbool.h>
#include <stdint.h>

#include "softfloat.h"

/**
 * @funcname __addtf3
 *
 * @description
 * Adds two binary128 numbers, correctly rounded in the current rounding
 * direction: the function that the compiler calls for the operator + of long
 * double, which arm64 has no instruction for (SoftFloat's f128_add()). The
 * magnitudes are added or subtracted according to the signs.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first operand.}
 * @row{b, float128_t, [in] The second operand.}
 * @endtable
 *
 * @return The sum, rounded, an infinity or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{signA, bool, The sign of @p{a}: true if it is negative}
 * @row{uB, sf_ui128_f128_t, @p b and its bits}
 * @row{uiB64, uint_fast64_t, The upper 64 bits of @p{b}}
 * @row{uiB0, uint_fast64_t, The lower 64 bits of @p{b}}
 * @row{signB, bool, The sign of @p{b}: true if it is negative}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_01}: If @p a and @p b are finite and their
 *   exact sum is a long double other than 0, @p{__addtf3()} shall return it and
 *   raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_02,
 *     LLRQ_LIBM_F128___ADDTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_02}: If @p a and @p b are finite and their
 *   exact sum is not a long double, and if that sum, rounded in the current
 *   rounding direction, is not above the largest finite long double in
 *   magnitude, @p{__addtf3()} shall return the rounded sum and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_02,
 *     LLRQ_LIBM_F128___ADDTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_03}: If @p a and @p b are finite and their
 *   exact sum, rounded to 113 bits in the current rounding direction, is above
 *   the largest finite long double in magnitude, and if the direction is
 *   @p{FE_TONEAREST} or the one toward the infinity with the sign of the sum,
 *   @p{__addtf3()} shall return that infinity and raise @p{FE_OVERFLOW} and
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_02}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_04}: If @p a and @p b are finite and their
 *   exact sum, rounded to 113 bits in the current rounding direction, is above
 *   the largest finite long double in magnitude, and if the direction is
 *   @p{FE_TOWARDZERO} or the one away from the infinity with the sign of the
 *   sum, @p{__addtf3()} shall return the largest finite long double with that
 *   sign and raise @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_02}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_05}: If @p a and @p b are zeros of the same
 *   sign, @p{__addtf3()} shall return @p a and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_02}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_06}: If @p a and @p b are finite, are not
 *   zeros of the same sign, their exact sum is 0 and the rounding direction is
 *   not @p{FE_DOWNWARD}, @p{__addtf3()} shall return +0 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_07}: If @p a and @p b are finite, are not
 *   zeros of the same sign, their exact sum is 0 and the rounding direction is
 *   @p{FE_DOWNWARD}, @p{__addtf3()} shall return -0 and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_08}: If the exact sum of @p a and @p b is
 *   infinite (one of them is an infinity and the other is finite, or they are
 *   infinities of the same sign), @p{__addtf3()} shall return that infinity and
 *   raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_02,
 *     LLRQ_LIBM_F128___ADDTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_09}: If @p a and @p b are infinities of
 *   opposite signs, @p{__addtf3()} shall return the default NaN (positive and
 *   quiet, the other bits of its fraction 0) and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_10}: If @p a or @p b is a NaN and neither is
 *   a signaling NaN, @p{__addtf3()} shall return the NaN, that of @p a if both
 *   are NaNs, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_02,
 *     LLRQ_LIBM_F128___ADDTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___ADDTF3_11}: If @p a or @p b is a signaling NaN,
 *   @p{__addtf3()} shall return that NaN, that of @p a if both are signaling
 *   NaNs, made quiet (the upper bit of its fraction set), and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___ADDTF3_01, LLRQ_LIBM_F128___ADDTF3_02,
 *     LLRQ_LIBM_F128___ADDTF3_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_F128___ADDTF3_01}: @p{__addtf3()} shall set @p uA.f to
 *   @p a, @p uiA64 to @p uA.ui.v64, @p uiA0 to @p uA.ui.v0 and @p signA to the
 *   sign of @p uiA64, and @p uB.f, @p uiB64, @p uiB0 and @p signB in the same
 *   way from @p b.
 *   @traced_from{HLRQ_LIBM_F128___ADDTF3_01, HLRQ_LIBM_F128___ADDTF3_02,
 *     HLRQ_LIBM_F128___ADDTF3_03, HLRQ_LIBM_F128___ADDTF3_04,
 *     HLRQ_LIBM_F128___ADDTF3_05, HLRQ_LIBM_F128___ADDTF3_06,
 *     HLRQ_LIBM_F128___ADDTF3_07, HLRQ_LIBM_F128___ADDTF3_08,
 *     HLRQ_LIBM_F128___ADDTF3_09, HLRQ_LIBM_F128___ADDTF3_10,
 *     HLRQ_LIBM_F128___ADDTF3_11}
 * - @llrid{LLRQ_LIBM_F128___ADDTF3_02}: If @p signA is equal to @p signB,
 *   @p{__addtf3()} shall call @p{__sf_addMagsF128()} once with @p uiA64,
 *   @p uiA0, @p uiB64, @p uiB0 and @p signA, and return its result.
 *   @traced_from{HLRQ_LIBM_F128___ADDTF3_01, HLRQ_LIBM_F128___ADDTF3_02,
 *     HLRQ_LIBM_F128___ADDTF3_03, HLRQ_LIBM_F128___ADDTF3_04,
 *     HLRQ_LIBM_F128___ADDTF3_05, HLRQ_LIBM_F128___ADDTF3_08,
 *     HLRQ_LIBM_F128___ADDTF3_10, HLRQ_LIBM_F128___ADDTF3_11}
 * - @llrid{LLRQ_LIBM_F128___ADDTF3_03}: If @p signA is not equal to @p signB,
 *   @p{__addtf3()} shall call @p{__sf_subMagsF128()} once with @p uiA64,
 *   @p uiA0, @p uiB64, @p uiB0 and @p signA, and return its result.
 *   @traced_from{HLRQ_LIBM_F128___ADDTF3_01, HLRQ_LIBM_F128___ADDTF3_02,
 *     HLRQ_LIBM_F128___ADDTF3_06, HLRQ_LIBM_F128___ADDTF3_07,
 *     HLRQ_LIBM_F128___ADDTF3_08, HLRQ_LIBM_F128___ADDTF3_09,
 *     HLRQ_LIBM_F128___ADDTF3_10, HLRQ_LIBM_F128___ADDTF3_11}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_F128___ADDTF3_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_F128___ADDTF3_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_F128___ADDTF3_01}
 * 4. Set @p signA to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___ADDTF3_01}
 * 5. Set @p uB.f to @p b. @llrref{LLRQ_LIBM_F128___ADDTF3_01}
 * 6. Set @p uiB64 to @p uB.ui.v64. @llrref{LLRQ_LIBM_F128___ADDTF3_01}
 * 7. Set @p uiB0 to @p uB.ui.v0. @llrref{LLRQ_LIBM_F128___ADDTF3_01}
 * 8. Set @p signB to @p{signF128UI64( uiB64 )}.
 *    @llrref{LLRQ_LIBM_F128___ADDTF3_01}
 * 9. If @p signA is equal to @p{signB}: @llrref{LLRQ_LIBM_F128___ADDTF3_02}
 *    1. Call @p{__sf_addMagsF128()} with the arguments @p uiA64, @p uiA0,
 *       @p uiB64, @p uiB0 and @p signA, and return its result.
 * 10. Otherwise: @llrref{LLRQ_LIBM_F128___ADDTF3_03}
 *     1. Call @p{__sf_subMagsF128()} with the arguments @p uiA64, @p uiA0,
 *        @p uiB64, @p uiB0 and @p signA, and return its result.
 *
 * @calls
 * - `__sf_addMagsF128()`
 * - `__sf_subMagsF128()`
 */
float128_t __addtf3( float128_t a, float128_t b )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    bool signA;
    sf_ui128_f128_t uB;
    uint_fast64_t uiB64, uiB0;
    bool signB;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    signA = signF128UI64( uiA64 );
    uB.f = b;
    uiB64 = uB.ui.v64;
    uiB0 = uB.ui.v0;
    signB = signF128UI64( uiB64 );
    if ( signA == signB ) {
        return __sf_addMagsF128( uiA64, uiA0, uiB64, uiB0, signA );
    } else {
        return __sf_subMagsF128( uiA64, uiA0, uiB64, uiB0, signA );
    }

}

/**
 * @funcname __subtf3
 *
 * @description
 * Subtracts a binary128 number, @p b, from another, @p a, correctly rounded in
 * the current rounding direction: the function that the compiler calls for the
 * operator - of long double, which arm64 has no instruction for (SoftFloat's
 * f128_sub()). The magnitudes are added or subtracted according to the signs.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first operand.}
 * @row{b, float128_t, [in] The second operand.}
 * @endtable
 *
 * @return The difference, rounded, an infinity or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{signA, bool, The sign of @p{a}: true if it is negative}
 * @row{uB, sf_ui128_f128_t, @p b and its bits}
 * @row{uiB64, uint_fast64_t, The upper 64 bits of @p{b}}
 * @row{uiB0, uint_fast64_t, The lower 64 bits of @p{b}}
 * @row{signB, bool, The sign of @p{b}: true if it is negative}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_01}: If @p a and @p b are finite and their
 *   exact difference is a long double other than 0, @p{__subtf3()} shall return
 *   it and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_02,
 *     LLRQ_LIBM_F128___SUBTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_02}: If @p a and @p b are finite and their
 *   exact difference is not a long double, and if that difference, rounded in
 *   the current rounding direction, is not above the largest finite long double
 *   in magnitude, @p{__subtf3()} shall return the rounded difference and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_02,
 *     LLRQ_LIBM_F128___SUBTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_03}: If @p a and @p b are finite and their
 *   exact difference, rounded to 113 bits in the current rounding direction, is
 *   above the largest finite long double in magnitude, and if the direction is
 *   @p{FE_TONEAREST} or the one toward the infinity with the sign of the
 *   difference, @p{__subtf3()} shall return that infinity and raise
 *   @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_04}: If @p a and @p b are finite and their
 *   exact difference, rounded to 113 bits in the current rounding direction, is
 *   above the largest finite long double in magnitude, and if the direction is
 *   @p{FE_TOWARDZERO} or the one away from the infinity with the sign of the
 *   difference, @p{__subtf3()} shall return the largest finite long double with
 *   that sign and raise @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_05}: If @p a and @p b are zeros of opposite
 *   signs, @p{__subtf3()} shall return @p a and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_06}: If @p a and @p b are finite, are not
 *   zeros of opposite signs, their exact difference is 0 and the rounding
 *   direction is not @p{FE_DOWNWARD}, @p{__subtf3()} shall return +0 and raise
 *   no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_02}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_07}: If @p a and @p b are finite, are not
 *   zeros of opposite signs, their exact difference is 0 and the rounding
 *   direction is @p{FE_DOWNWARD}, @p{__subtf3()} shall return -0 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_02}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_08}: If the exact difference of @p a and
 *   @p b is infinite (one of them is an infinity and the other is finite, or
 *   they are infinities of opposite signs), @p{__subtf3()} shall return that
 *   infinity and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_02,
 *     LLRQ_LIBM_F128___SUBTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_09}: If @p a and @p b are infinities of the
 *   same sign, @p{__subtf3()} shall return the default NaN (positive and quiet,
 *   the other bits of its fraction 0) and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_02}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_10}: If @p a or @p b is a NaN and neither is
 *   a signaling NaN, @p{__subtf3()} shall return the NaN, that of @p a if both
 *   are NaNs, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_02,
 *     LLRQ_LIBM_F128___SUBTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___SUBTF3_11}: If @p a or @p b is a signaling NaN,
 *   @p{__subtf3()} shall return that NaN, that of @p a if both are signaling
 *   NaNs, made quiet (the upper bit of its fraction set), and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___SUBTF3_01, LLRQ_LIBM_F128___SUBTF3_02,
 *     LLRQ_LIBM_F128___SUBTF3_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_F128___SUBTF3_01}: @p{__subtf3()} shall set @p uA.f to
 *   @p a, @p uiA64 to @p uA.ui.v64, @p uiA0 to @p uA.ui.v0 and @p signA to the
 *   sign of @p uiA64, and @p uB.f, @p uiB64, @p uiB0 and @p signB in the same
 *   way from @p b.
 *   @traced_from{HLRQ_LIBM_F128___SUBTF3_01, HLRQ_LIBM_F128___SUBTF3_02,
 *     HLRQ_LIBM_F128___SUBTF3_03, HLRQ_LIBM_F128___SUBTF3_04,
 *     HLRQ_LIBM_F128___SUBTF3_05, HLRQ_LIBM_F128___SUBTF3_06,
 *     HLRQ_LIBM_F128___SUBTF3_07, HLRQ_LIBM_F128___SUBTF3_08,
 *     HLRQ_LIBM_F128___SUBTF3_09, HLRQ_LIBM_F128___SUBTF3_10,
 *     HLRQ_LIBM_F128___SUBTF3_11}
 * - @llrid{LLRQ_LIBM_F128___SUBTF3_02}: If @p signA is equal to @p signB,
 *   @p{__subtf3()} shall call @p{__sf_subMagsF128()} once with @p uiA64,
 *   @p uiA0, @p uiB64, @p uiB0 and @p signA, and return its result.
 *   @traced_from{HLRQ_LIBM_F128___SUBTF3_01, HLRQ_LIBM_F128___SUBTF3_02,
 *     HLRQ_LIBM_F128___SUBTF3_06, HLRQ_LIBM_F128___SUBTF3_07,
 *     HLRQ_LIBM_F128___SUBTF3_08, HLRQ_LIBM_F128___SUBTF3_09,
 *     HLRQ_LIBM_F128___SUBTF3_10, HLRQ_LIBM_F128___SUBTF3_11}
 * - @llrid{LLRQ_LIBM_F128___SUBTF3_03}: If @p signA is not equal to @p signB,
 *   @p{__subtf3()} shall call @p{__sf_addMagsF128()} once with @p uiA64,
 *   @p uiA0, @p uiB64, @p uiB0 and @p signA, and return its result.
 *   @traced_from{HLRQ_LIBM_F128___SUBTF3_01, HLRQ_LIBM_F128___SUBTF3_02,
 *     HLRQ_LIBM_F128___SUBTF3_03, HLRQ_LIBM_F128___SUBTF3_04,
 *     HLRQ_LIBM_F128___SUBTF3_05, HLRQ_LIBM_F128___SUBTF3_08,
 *     HLRQ_LIBM_F128___SUBTF3_10, HLRQ_LIBM_F128___SUBTF3_11}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_F128___SUBTF3_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_F128___SUBTF3_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_F128___SUBTF3_01}
 * 4. Set @p signA to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___SUBTF3_01}
 * 5. Set @p uB.f to @p b. @llrref{LLRQ_LIBM_F128___SUBTF3_01}
 * 6. Set @p uiB64 to @p uB.ui.v64. @llrref{LLRQ_LIBM_F128___SUBTF3_01}
 * 7. Set @p uiB0 to @p uB.ui.v0. @llrref{LLRQ_LIBM_F128___SUBTF3_01}
 * 8. Set @p signB to @p{signF128UI64( uiB64 )}.
 *    @llrref{LLRQ_LIBM_F128___SUBTF3_01}
 * 9. If @p signA is equal to @p{signB}: @llrref{LLRQ_LIBM_F128___SUBTF3_02}
 *    1. Call @p{__sf_subMagsF128()} with the arguments @p uiA64, @p uiA0,
 *       @p uiB64, @p uiB0 and @p signA, and return its result.
 * 10. Otherwise: @llrref{LLRQ_LIBM_F128___SUBTF3_03}
 *     1. Call @p{__sf_addMagsF128()} with the arguments @p uiA64, @p uiA0,
 *        @p uiB64, @p uiB0 and @p signA, and return its result.
 *
 * @calls
 * - `__sf_subMagsF128()`
 * - `__sf_addMagsF128()`
 */
float128_t __subtf3( float128_t a, float128_t b )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    bool signA;
    sf_ui128_f128_t uB;
    uint_fast64_t uiB64, uiB0;
    bool signB;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    signA = signF128UI64( uiA64 );
    uB.f = b;
    uiB64 = uB.ui.v64;
    uiB0 = uB.ui.v0;
    signB = signF128UI64( uiB64 );
    if ( signA == signB ) {
        return __sf_subMagsF128( uiA64, uiA0, uiB64, uiB0, signA );
    } else {
        return __sf_addMagsF128( uiA64, uiA0, uiB64, uiB0, signA );
    }

}

/**
 * @funcname __multf3
 *
 * @description
 * Multiplies two binary128 numbers, correctly rounded in the current rounding
 * direction: the function that the compiler calls for the operator * of long
 * double, which arm64 has no instruction for (SoftFloat's f128_mul()). The
 * upper 128 bits of the product of the significands are computed exactly, with
 * the bits lost below them in @p sigZExtra.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first operand.}
 * @row{b, float128_t, [in] The second operand.}
 * @endtable
 *
 * @return The product, rounded, an infinity or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{signA, bool, The sign of @p{a}: true if it is negative}
 * @row{expA, int_fast32_t, The biased exponent of @p a, below 1 once a
 *   subnormal @p a is normalized}
 * @row{sigA, sf_uint128_t, The significand of @p{a}}
 * @row{uB, sf_ui128_f128_t, @p b and its bits}
 * @row{uiB64, uint_fast64_t, The upper 64 bits of @p{b}}
 * @row{uiB0, uint_fast64_t, The lower 64 bits of @p{b}}
 * @row{signB, bool, The sign of @p{b}: true if it is negative}
 * @row{expB, int_fast32_t, The biased exponent of @p b, below 1 once a
 *   subnormal @p b is normalized}
 * @row{sigB, sf_uint128_t, The significand of @p{b}}
 * @row{signZ, bool, The sign of the product}
 * @row{magBits, uint_fast64_t, The bits of the factor of an infinity, without
 *   its sign: 0 for a zero}
 * @row{normExpSig, sf_exp32_sig128_t, A subnormal operand, normalized}
 * @row{expZ, int_fast32_t, The exponent of the product}
 * @row{sig256Z, uint64_t[4], The product of the significands, the lowest 64
 *   bits first}
 * @row{sigZExtra, uint_fast64_t, The bits of the product below @p{sigZ}}
 * @row{sigZ, sf_uint128_t, The significand of the product}
 * @row{sig128Extra, sf_uint128_extra_t, The significand of the product,
 *   shifted}
 * @row{uiZ, sf_uint128_t, The bits of a result that is not rounded}
 * @row{uZ, sf_ui128_f128_t, That result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_01}: If @p a and @p b are finite and their
 *   exact product is a long double other than 0, @p{__multf3()} shall return it
 *   and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_07,
 *     LLRQ_LIBM_F128___MULTF3_08, LLRQ_LIBM_F128___MULTF3_09,
 *     LLRQ_LIBM_F128___MULTF3_10, LLRQ_LIBM_F128___MULTF3_11}
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_02}: If @p a and @p b are finite and their
 *   exact product is not a long double and is not below the least normal long
 *   double in magnitude, and if that product, rounded in the current rounding
 *   direction, is not above the largest finite long double in magnitude,
 *   @p{__multf3()} shall return the rounded product and raise @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_07,
 *     LLRQ_LIBM_F128___MULTF3_08, LLRQ_LIBM_F128___MULTF3_09,
 *     LLRQ_LIBM_F128___MULTF3_10, LLRQ_LIBM_F128___MULTF3_11}
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_03}: If @p a and @p b are finite and their
 *   exact product is not 0, is below the least normal long double in magnitude
 *   and is not a long double, @p{__multf3()} shall return it rounded to a
 *   multiple of the least subnormal long double in the current rounding
 *   direction, and raise @p{FE_UNDERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_07,
 *     LLRQ_LIBM_F128___MULTF3_08, LLRQ_LIBM_F128___MULTF3_09,
 *     LLRQ_LIBM_F128___MULTF3_10, LLRQ_LIBM_F128___MULTF3_11}
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_04}: If @p a and @p b are finite and their
 *   exact product, rounded to 113 bits in the current rounding direction, is
 *   above the largest finite long double in magnitude, and if the direction is
 *   @p{FE_TONEAREST} or the one toward the infinity with the sign of the
 *   product, @p{__multf3()} shall return that infinity and raise
 *   @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_07,
 *     LLRQ_LIBM_F128___MULTF3_08, LLRQ_LIBM_F128___MULTF3_09,
 *     LLRQ_LIBM_F128___MULTF3_10, LLRQ_LIBM_F128___MULTF3_11}
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_05}: If @p a and @p b are finite and their
 *   exact product, rounded to 113 bits in the current rounding direction, is
 *   above the largest finite long double in magnitude, and if the direction is
 *   @p{FE_TOWARDZERO} or the one away from the infinity with the sign of the
 *   product, @p{__multf3()} shall return the largest finite long double with
 *   that sign and raise @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_07,
 *     LLRQ_LIBM_F128___MULTF3_08, LLRQ_LIBM_F128___MULTF3_09,
 *     LLRQ_LIBM_F128___MULTF3_10, LLRQ_LIBM_F128___MULTF3_11}
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_06}: If @p a and @p b are finite and at
 *   least one of them is a zero, @p{__multf3()} shall return a zero (-0 if
 *   exactly one of @p a and @p b has its sign bit set, else +0) and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_06,
 *     LLRQ_LIBM_F128___MULTF3_07}
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_07}: If one of @p a and @p b is an infinity
 *   and the other is neither a zero nor a NaN, @p{__multf3()} shall return an
 *   infinity (-infinity if exactly one of @p a and @p b has its sign bit set,
 *   else +infinity) and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_03,
 *     LLRQ_LIBM_F128___MULTF3_04}
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_08}: If one of @p a and @p b is an infinity
 *   and the other is a zero, @p{__multf3()} shall return the default NaN
 *   (positive and quiet, the other bits of its fraction 0) and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_05}
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_09}: If @p a or @p b is a NaN and neither is
 *   a signaling NaN, @p{__multf3()} shall return the NaN, that of @p a if both
 *   are NaNs, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_02}
 * - @hlrid{HLRQ_LIBM_F128___MULTF3_10}: If @p a or @p b is a signaling NaN,
 *   @p{__multf3()} shall return that NaN, that of @p a if both are signaling
 *   NaNs, made quiet (the upper bit of its fraction set), and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___MULTF3_01, LLRQ_LIBM_F128___MULTF3_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_F128___MULTF3_01}: @p{__multf3()} shall take from the bits
 *   of @p a its upper and lower 64 bits, @p uiA64 and @p uiA0, its sign
 *   @p signA, its biased exponent @p expA and its fraction @p sigA, take
 *   @p uiB64, @p uiB0, @p signB, @p expB and @p sigB in the same way from @p b,
 *   and set @p signZ to true if @p signA and @p signB differ, and to false if
 *   they do not.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_01, HLRQ_LIBM_F128___MULTF3_02,
 *     HLRQ_LIBM_F128___MULTF3_03, HLRQ_LIBM_F128___MULTF3_04,
 *     HLRQ_LIBM_F128___MULTF3_05, HLRQ_LIBM_F128___MULTF3_06,
 *     HLRQ_LIBM_F128___MULTF3_07, HLRQ_LIBM_F128___MULTF3_08,
 *     HLRQ_LIBM_F128___MULTF3_09, HLRQ_LIBM_F128___MULTF3_10}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_02}: If @p expA is 0x7FFF and @p sigA is not
 *   0, or @p expA is 0x7FFF, @p expB is 0x7FFF and @p sigB is not 0, or @p expA
 *   is not 0x7FFF, @p expB is 0x7FFF and @p sigB is not 0, @p{__multf3()} shall
 *   call @p{__sf_propagateNaNF128UI()} once with @p uiA64, @p uiA0, @p uiB64
 *   and @p uiB0, and return the number whose bits are its result.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_09, HLRQ_LIBM_F128___MULTF3_10}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_03}: If @p expA is 0x7FFF, @p sigA is 0,
 *   @p b is not a NaN and @p{expB | sigB.v64 | sigB.v0} is not 0,
 *   @p{__multf3()} shall return the infinity with the sign @p signZ.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_07}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_04}: If @p expA is not 0x7FFF, @p expB is
 *   0x7FFF, @p sigB is 0 and @p{expA | sigA.v64 | sigA.v0} is not 0,
 *   @p{__multf3()} shall return the infinity with the sign @p signZ.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_07}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_05}: If @p expA is 0x7FFF, @p sigA is 0 and
 *   @p{expB | sigB.v64 | sigB.v0} is 0, or @p expB is 0x7FFF, @p sigB is 0 and
 *   @p{expA | sigA.v64 | sigA.v0} is 0, @p{__multf3()} shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return the number whose
 *   bits are @p{defaultNaNF128UI64} and @p{defaultNaNF128UI0}.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_08}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_06}: If neither @p expA nor @p expB is
 *   0x7FFF, and @p expA and @p sigA are 0 or @p expB and @p sigB are 0,
 *   @p{__multf3()} shall return the zero with the sign @p signZ.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_06}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_07}: If neither @p expA nor @p expB is
 *   0x7FFF, @p expA is 0 and @p sigA is not 0, @p{__multf3()} shall call
 *   @p{__sf_normSubnormalF128Sig()} once with @p sigA.v64 and @p sigA.v0, and
 *   take @p expA and @p sigA from its result.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_01, HLRQ_LIBM_F128___MULTF3_02,
 *     HLRQ_LIBM_F128___MULTF3_03, HLRQ_LIBM_F128___MULTF3_04,
 *     HLRQ_LIBM_F128___MULTF3_05, HLRQ_LIBM_F128___MULTF3_06}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_08}: If @p a and @p b are finite and neither
 *   is a zero, and @p expB is 0, @p{__multf3()} shall call
 *   @p{__sf_normSubnormalF128Sig()} once with @p sigB.v64 and @p sigB.v0, and
 *   take @p expB and @p sigB from its result.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_01, HLRQ_LIBM_F128___MULTF3_02,
 *     HLRQ_LIBM_F128___MULTF3_03, HLRQ_LIBM_F128___MULTF3_04,
 *     HLRQ_LIBM_F128___MULTF3_05}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_09}: If @p a and @p b are finite and neither
 *   is a zero, @p{__multf3()} shall set @p expZ to @p{expA + expB - 0x4000},
 *   set bit 48 of @p sigA.v64, shift @p sigB left by 16 bits with
 *   @p{__sf_shortShiftLeft128()}, store the product of @p sigA and @p sigB in
 *   @p sig256Z with @p{__sf_mul128To256M()}, set @p sigZExtra to
 *   @p{sig256Z[1]}, with bit 0 set if @p{sig256Z[0]} is not 0, and @p sigZ to
 *   the sum of the upper 128 bits of @p sig256Z and @p sigA, computed with
 *   @p{__sf_add128()}.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_01, HLRQ_LIBM_F128___MULTF3_02,
 *     HLRQ_LIBM_F128___MULTF3_03, HLRQ_LIBM_F128___MULTF3_04,
 *     HLRQ_LIBM_F128___MULTF3_05}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_10}: If @p a and @p b are finite and neither
 *   is a zero, and @p sigZ.v64 is then @p{0x0002000000000000} or more,
 *   @p{__multf3()} shall increment @p expZ and shift @p sigZ and @p sigZExtra
 *   right by 1 bit with @p{__sf_shortShiftRightJam128Extra()}, called once.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_01, HLRQ_LIBM_F128___MULTF3_02,
 *     HLRQ_LIBM_F128___MULTF3_03, HLRQ_LIBM_F128___MULTF3_04,
 *     HLRQ_LIBM_F128___MULTF3_05}
 * - @llrid{LLRQ_LIBM_F128___MULTF3_11}: If @p a and @p b are finite and neither
 *   is a zero, @p{__multf3()} shall call @p{__sf_roundPackToF128()} once with
 *   @p signZ, @p expZ, @p sigZ.v64, @p sigZ.v0 and @p sigZExtra, and return its
 *   result.
 *   @traced_from{HLRQ_LIBM_F128___MULTF3_01, HLRQ_LIBM_F128___MULTF3_02,
 *     HLRQ_LIBM_F128___MULTF3_03, HLRQ_LIBM_F128___MULTF3_04,
 *     HLRQ_LIBM_F128___MULTF3_05}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 4. Set @p signA to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 5. Set @p expA to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 6. Set @p sigA.v64 to @p{fracF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 7. Set @p sigA.v0 to @p uiA0. @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 8. Set @p uB.f to @p b. @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 9. Set @p uiB64 to @p uB.ui.v64. @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 10. Set @p uiB0 to @p uB.ui.v0. @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 11. Set @p signB to @p{signF128UI64( uiB64 )}.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 12. Set @p expB to @p{expF128UI64( uiB64 )}.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 13. Set @p sigB.v64 to @p{fracF128UI64( uiB64 )}.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 14. Set @p sigB.v0 to @p uiB0. @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 15. Set @p signZ to @p{signA ^ signB}. @llrref{LLRQ_LIBM_F128___MULTF3_01}
 * 16. If @p expA is equal to @p{0x7FFF}: @llrref{LLRQ_LIBM_F128___MULTF3_02},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_03}, @llrref{LLRQ_LIBM_F128___MULTF3_05}
 *     1. If @p{sigA.v64 | sigA.v0} is not equal to @p 0, or @p expB is equal to
 *        @p{0x7FFF} and @p{sigB.v64 | sigB.v0} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___MULTF3_02}
 *        1. Go to the label @p{propagateNaN}.
 *     2. Set @p magBits to @p{expB | sigB.v64 | sigB.v0}.
 *        @llrref{LLRQ_LIBM_F128___MULTF3_03},
 *        @llrref{LLRQ_LIBM_F128___MULTF3_05}
 *     3. Go to the label @p{infArg}. @llrref{LLRQ_LIBM_F128___MULTF3_03},
 *        @llrref{LLRQ_LIBM_F128___MULTF3_05}
 * 17. If @p expB is equal to @p{0x7FFF}: @llrref{LLRQ_LIBM_F128___MULTF3_02},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_04}, @llrref{LLRQ_LIBM_F128___MULTF3_05}
 *     1. If @p{sigB.v64 | sigB.v0} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___MULTF3_02}
 *        1. Go to the label @p{propagateNaN}.
 *     2. Set @p magBits to @p{expA | sigA.v64 | sigA.v0}.
 *        @llrref{LLRQ_LIBM_F128___MULTF3_04},
 *        @llrref{LLRQ_LIBM_F128___MULTF3_05}
 *     3. Go to the label @p{infArg}. @llrref{LLRQ_LIBM_F128___MULTF3_04},
 *        @llrref{LLRQ_LIBM_F128___MULTF3_05}
 * 18. If @p expA is equal to @p 0: @llrref{LLRQ_LIBM_F128___MULTF3_06},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_07}
 *     1. If @p{sigA.v64 | sigA.v0} is equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___MULTF3_06}
 *        1. Go to the label @p{zero}.
 *     2. Call @p{__sf_normSubnormalF128Sig()} with the arguments @p sigA.v64
 *        and @p sigA.v0, and store the result in @p normExpSig.
 *        @llrref{LLRQ_LIBM_F128___MULTF3_07}
 *     3. Set @p expA to @p normExpSig.exp. @llrref{LLRQ_LIBM_F128___MULTF3_07}
 *     4. Set @p sigA to @p normExpSig.sig. @llrref{LLRQ_LIBM_F128___MULTF3_07}
 * 19. If @p expB is equal to @p 0: @llrref{LLRQ_LIBM_F128___MULTF3_06},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_08}
 *     1. If @p{sigB.v64 | sigB.v0} is equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___MULTF3_06}
 *        1. Go to the label @p{zero}.
 *     2. Call @p{__sf_normSubnormalF128Sig()} with the arguments @p sigB.v64
 *        and @p sigB.v0, and store the result in @p normExpSig.
 *        @llrref{LLRQ_LIBM_F128___MULTF3_08}
 *     3. Set @p expB to @p normExpSig.exp. @llrref{LLRQ_LIBM_F128___MULTF3_08}
 *     4. Set @p sigB to @p normExpSig.sig. @llrref{LLRQ_LIBM_F128___MULTF3_08}
 * 20. Set @p expZ to @p{expA + expB - 0x4000}.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_09}
 * 21. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sigA.v64.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_09}
 * 22. Call @p{__sf_shortShiftLeft128()} with the arguments @p sigB.v64,
 *     @p sigB.v0 and @p 16, and store the result in @p sigB.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_09}
 * 23. Call @p{__sf_mul128To256M()} with the arguments @p sigA.v64, @p sigA.v0,
 *     @p sigB.v64, @p sigB.v0 and @p sig256Z.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_09}
 * 24. Set @p sigZExtra to @p{sig256Z[1] | (sig256Z[0] != 0)}.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_09}
 * 25. Call @p{__sf_add128()} with the arguments @p{sig256Z[3]}, @p{sig256Z[2]},
 *     @p sigA.v64 and @p sigA.v0, and store the result in @p sigZ.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_09}
 * 26. If @p sigZ.v64 is greater than or equal to
 *     @p{UINT64_C( 0x0002000000000000 )}: @llrref{LLRQ_LIBM_F128___MULTF3_10}
 *     1. Increment @p expZ.
 *     2. Call @p{__sf_shortShiftRightJam128Extra()} with the arguments
 *        @p sigZ.v64, @p sigZ.v0, @p sigZExtra and @p 1, and store the result
 *        in @p sig128Extra.
 *     3. Set @p sigZ to @p sig128Extra.v.
 *     4. Set @p sigZExtra to @p sig128Extra.extra.
 * 27. Call @p{__sf_roundPackToF128()} with the arguments @p signZ, @p expZ,
 *     @p sigZ.v64, @p sigZ.v0 and @p sigZExtra, and return its result.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_11}
 * 28. Label @p{propagateNaN}: @llrref{LLRQ_LIBM_F128___MULTF3_02}
 * 29. Call @p{__sf_propagateNaNF128UI()} with the arguments @p uiA64, @p uiA0,
 *     @p uiB64 and @p uiB0, and store the result in @p uiZ.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_02}
 * 30. Go to the label @p uiZ. @llrref{LLRQ_LIBM_F128___MULTF3_02}
 * 31. Label @p{infArg}: @llrref{LLRQ_LIBM_F128___MULTF3_03},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_04}, @llrref{LLRQ_LIBM_F128___MULTF3_05}
 * 32. If @p magBits is equal to @p 0: @llrref{LLRQ_LIBM_F128___MULTF3_05}
 *     1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *     2. Set @p uiZ.v64 to @p{defaultNaNF128UI64}.
 *     3. Set @p uiZ.v0 to @p{defaultNaNF128UI0}.
 *     4. Go to the label @p uiZ.
 * 33. Set @p uiZ.v64 to @p{packToF128UI64( signZ, 0x7FFF, 0 )}.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_03}, @llrref{LLRQ_LIBM_F128___MULTF3_04}
 * 34. Go to the label @p{uiZ0}. @llrref{LLRQ_LIBM_F128___MULTF3_03},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_04}
 * 35. Label @p{zero}: @llrref{LLRQ_LIBM_F128___MULTF3_06}
 * 36. Set @p uiZ.v64 to @p{packToF128UI64( signZ, 0, 0 )}.
 *     @llrref{LLRQ_LIBM_F128___MULTF3_06}
 * 37. Label @p{uiZ0}: @llrref{LLRQ_LIBM_F128___MULTF3_03},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_04}, @llrref{LLRQ_LIBM_F128___MULTF3_06}
 * 38. Set @p uiZ.v0 to @p 0. @llrref{LLRQ_LIBM_F128___MULTF3_03},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_04}, @llrref{LLRQ_LIBM_F128___MULTF3_06}
 * 39. Label @p{uiZ}: @llrref{LLRQ_LIBM_F128___MULTF3_02},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_03}, @llrref{LLRQ_LIBM_F128___MULTF3_04},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_05}, @llrref{LLRQ_LIBM_F128___MULTF3_06}
 * 40. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_F128___MULTF3_02},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_03}, @llrref{LLRQ_LIBM_F128___MULTF3_04},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_05}, @llrref{LLRQ_LIBM_F128___MULTF3_06}
 * 41. Return @p uZ.f. @llrref{LLRQ_LIBM_F128___MULTF3_02},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_03}, @llrref{LLRQ_LIBM_F128___MULTF3_04},
 *     @llrref{LLRQ_LIBM_F128___MULTF3_05}, @llrref{LLRQ_LIBM_F128___MULTF3_06}
 *
 * @calls
 * - `__sf_normSubnormalF128Sig()`
 * - `__sf_shortShiftLeft128()`
 * - `__sf_mul128To256M()`
 * - `__sf_add128()`
 * - `__sf_shortShiftRightJam128Extra()`
 * - `__sf_roundPackToF128()`
 * - `__sf_propagateNaNF128UI()`
 * - feraiseexcept()
 */
float128_t __multf3( float128_t a, float128_t b )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    bool signA;
    int_fast32_t expA;
    sf_uint128_t sigA;
    sf_ui128_f128_t uB;
    uint_fast64_t uiB64, uiB0;
    bool signB;
    int_fast32_t expB;
    sf_uint128_t sigB;
    bool signZ;
    uint_fast64_t magBits;
    sf_exp32_sig128_t normExpSig;
    int_fast32_t expZ;
    uint64_t sig256Z[4];
    uint_fast64_t sigZExtra;
    sf_uint128_t sigZ;
    sf_uint128_extra_t sig128Extra;
    sf_uint128_t uiZ;
    sf_ui128_f128_t uZ;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    signA = signF128UI64( uiA64 );
    expA = expF128UI64( uiA64 );
    sigA.v64 = fracF128UI64( uiA64 );
    sigA.v0 = uiA0;
    uB.f = b;
    uiB64 = uB.ui.v64;
    uiB0 = uB.ui.v0;
    signB = signF128UI64( uiB64 );
    expB = expF128UI64( uiB64 );
    sigB.v64 = fracF128UI64( uiB64 );
    sigB.v0 = uiB0;
    signZ = signA ^ signB;
    if ( expA == 0x7FFF ) {
        if (
            (sigA.v64 | sigA.v0) || ((expB == 0x7FFF) && (sigB.v64 | sigB.v0))
        ) {
            goto propagateNaN;
        }
        magBits = expB | sigB.v64 | sigB.v0;
        goto infArg;
    }
    if ( expB == 0x7FFF ) {
        if ( sigB.v64 | sigB.v0 ) {
            goto propagateNaN;
        }
        magBits = expA | sigA.v64 | sigA.v0;
        goto infArg;
    }
    if ( ! expA ) {
        if ( ! (sigA.v64 | sigA.v0) ) {
            goto zero;
        }
        normExpSig = __sf_normSubnormalF128Sig( sigA.v64, sigA.v0 );
        expA = normExpSig.exp;
        sigA = normExpSig.sig;
    }
    if ( ! expB ) {
        if ( ! (sigB.v64 | sigB.v0) ) {
            goto zero;
        }
        normExpSig = __sf_normSubnormalF128Sig( sigB.v64, sigB.v0 );
        expB = normExpSig.exp;
        sigB = normExpSig.sig;
    }
    expZ = expA + expB - 0x4000;
    sigA.v64 |= UINT64_C( 0x0001000000000000 );
    sigB = __sf_shortShiftLeft128( sigB.v64, sigB.v0, 16 );
    __sf_mul128To256M( sigA.v64, sigA.v0, sigB.v64, sigB.v0, sig256Z );
    sigZExtra = sig256Z[1] | (sig256Z[0] != 0);
    sigZ =
        __sf_add128(
            sig256Z[3], sig256Z[2],
            sigA.v64, sigA.v0
        );
    if ( UINT64_C( 0x0002000000000000 ) <= sigZ.v64 ) {
        ++expZ;
        sig128Extra =
            __sf_shortShiftRightJam128Extra(
                sigZ.v64, sigZ.v0, sigZExtra, 1 );
        sigZ = sig128Extra.v;
        sigZExtra = sig128Extra.extra;
    }
    return
        __sf_roundPackToF128( signZ, expZ, sigZ.v64, sigZ.v0, sigZExtra );
 propagateNaN:
    uiZ = __sf_propagateNaNF128UI( uiA64, uiA0, uiB64, uiB0 );
    goto uiZ;
 infArg:
    if ( ! magBits ) {
        (void) feraiseexcept( FE_INVALID );
        uiZ.v64 = defaultNaNF128UI64;
        uiZ.v0 = defaultNaNF128UI0;
        goto uiZ;
    }
    uiZ.v64 = packToF128UI64( signZ, 0x7FFF, 0 );
    goto uiZ0;
 zero:
    uiZ.v64 = packToF128UI64( signZ, 0, 0 );
 uiZ0:
    uiZ.v0 = 0;
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __divtf3
 *
 * @description
 * Divides a binary128 number, @p a, by another, @p b, correctly rounded in the
 * current rounding direction: the function that the compiler calls for the
 * operator / of long double, which arm64 has no instruction for (SoftFloat's
 * f128_div()). The quotient of the significands is computed 29 bits at a time,
 * from the remainder and an approximation of the reciprocal of the divisor; the
 * last bits are corrected with the remainder only where they decide the
 * rounding.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first operand.}
 * @row{b, float128_t, [in] The second operand.}
 * @endtable
 *
 * @return The quotient, rounded, an infinity or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{signA, bool, The sign of @p{a}: true if it is negative}
 * @row{expA, int_fast32_t, The biased exponent of @p a, below 1 once a
 *   subnormal @p a is normalized}
 * @row{sigA, sf_uint128_t, The significand of @p{a}}
 * @row{uB, sf_ui128_f128_t, @p b and its bits}
 * @row{uiB64, uint_fast64_t, The upper 64 bits of @p{b}}
 * @row{uiB0, uint_fast64_t, The lower 64 bits of @p{b}}
 * @row{signB, bool, The sign of @p{b}: true if it is negative}
 * @row{expB, int_fast32_t, The biased exponent of @p b, below 1 once a
 *   subnormal @p b is normalized}
 * @row{sigB, sf_uint128_t, The significand of @p{b}}
 * @row{signZ, bool, The sign of the quotient}
 * @row{normExpSig, sf_exp32_sig128_t, A subnormal operand, normalized}
 * @row{expZ, int_fast32_t, The exponent of the quotient}
 * @row{rem, sf_uint128_t, The remainder}
 * @row{recip32, uint_fast32_t, The approximation of the reciprocal of the
 *   significand of @p{b}}
 * @row{ix, int, The index in @p qs of the digit of the quotient}
 * @row{q64, uint_fast64_t, The estimate of a digit, with 32 bits of fraction}
 * @row{q, uint_fast32_t, A digit of the quotient, 29 bits}
 * @row{term, sf_uint128_t, The product of the divisor and a digit, then the
 *   middle digit in its place}
 * @row{qs, uint_fast32_t[3], The first three digits of the quotient, the lowest
 *   first}
 * @row{sigZExtra, uint_fast64_t, The bits of the quotient below @p{sigZ}}
 * @row{sigZ, sf_uint128_t, The significand of the quotient}
 * @row{uiZ, sf_uint128_t, The bits of a result that is not rounded}
 * @row{uZ, sf_ui128_f128_t, That result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_01}: If @p a is finite, @p b is finite and
 *   not 0, and their exact quotient is a long double other than 0,
 *   @p{__divtf3()} shall return it and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_07,
 *     LLRQ_LIBM_F128___DIVTF3_08, LLRQ_LIBM_F128___DIVTF3_09,
 *     LLRQ_LIBM_F128___DIVTF3_10, LLRQ_LIBM_F128___DIVTF3_11,
 *     LLRQ_LIBM_F128___DIVTF3_12, LLRQ_LIBM_F128___DIVTF3_13,
 *     LLRQ_LIBM_F128___DIVTF3_14, LLRQ_LIBM_F128___DIVTF3_15,
 *     LLRQ_LIBM_F128___DIVTF3_16, LLRQ_LIBM_F128___DIVTF3_17,
 *     LLRQ_LIBM_F128___DIVTF3_18}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_02}: If @p a is finite, @p b is finite and
 *   not 0, and their exact quotient is not a long double and is not below the
 *   least normal long double in magnitude, and if that quotient, rounded in the
 *   current rounding direction, is not above the largest finite long double in
 *   magnitude, @p{__divtf3()} shall return the rounded quotient and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_07,
 *     LLRQ_LIBM_F128___DIVTF3_08, LLRQ_LIBM_F128___DIVTF3_09,
 *     LLRQ_LIBM_F128___DIVTF3_10, LLRQ_LIBM_F128___DIVTF3_11,
 *     LLRQ_LIBM_F128___DIVTF3_12, LLRQ_LIBM_F128___DIVTF3_13,
 *     LLRQ_LIBM_F128___DIVTF3_14, LLRQ_LIBM_F128___DIVTF3_15,
 *     LLRQ_LIBM_F128___DIVTF3_16, LLRQ_LIBM_F128___DIVTF3_17,
 *     LLRQ_LIBM_F128___DIVTF3_18}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_03}: If @p a is finite, @p b is finite and
 *   not 0, and their exact quotient is not 0, is below the least normal long
 *   double in magnitude and is not a long double, @p{__divtf3()} shall return
 *   it rounded to a multiple of the least subnormal long double in the current
 *   rounding direction, and raise @p{FE_UNDERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_07,
 *     LLRQ_LIBM_F128___DIVTF3_08, LLRQ_LIBM_F128___DIVTF3_09,
 *     LLRQ_LIBM_F128___DIVTF3_10, LLRQ_LIBM_F128___DIVTF3_11,
 *     LLRQ_LIBM_F128___DIVTF3_12, LLRQ_LIBM_F128___DIVTF3_13,
 *     LLRQ_LIBM_F128___DIVTF3_14, LLRQ_LIBM_F128___DIVTF3_15,
 *     LLRQ_LIBM_F128___DIVTF3_16, LLRQ_LIBM_F128___DIVTF3_17,
 *     LLRQ_LIBM_F128___DIVTF3_18}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_04}: If @p a is finite, @p b is finite and
 *   not 0, and their exact quotient, rounded to 113 bits in the current
 *   rounding direction, is above the largest finite long double in magnitude,
 *   and if the direction is @p{FE_TONEAREST} or the one toward the infinity
 *   with the sign of the quotient, @p{__divtf3()} shall return that infinity
 *   and raise @p{FE_OVERFLOW} and @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_07,
 *     LLRQ_LIBM_F128___DIVTF3_08, LLRQ_LIBM_F128___DIVTF3_09,
 *     LLRQ_LIBM_F128___DIVTF3_10, LLRQ_LIBM_F128___DIVTF3_11,
 *     LLRQ_LIBM_F128___DIVTF3_12, LLRQ_LIBM_F128___DIVTF3_13,
 *     LLRQ_LIBM_F128___DIVTF3_14, LLRQ_LIBM_F128___DIVTF3_15,
 *     LLRQ_LIBM_F128___DIVTF3_16, LLRQ_LIBM_F128___DIVTF3_17,
 *     LLRQ_LIBM_F128___DIVTF3_18}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_05}: If @p a is finite, @p b is finite and
 *   not 0, and their exact quotient, rounded to 113 bits in the current
 *   rounding direction, is above the largest finite long double in magnitude,
 *   and if the direction is @p{FE_TOWARDZERO} or the one away from the infinity
 *   with the sign of the quotient, @p{__divtf3()} shall return the largest
 *   finite long double with that sign and raise @p{FE_OVERFLOW} and
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_07,
 *     LLRQ_LIBM_F128___DIVTF3_08, LLRQ_LIBM_F128___DIVTF3_09,
 *     LLRQ_LIBM_F128___DIVTF3_10, LLRQ_LIBM_F128___DIVTF3_11,
 *     LLRQ_LIBM_F128___DIVTF3_12, LLRQ_LIBM_F128___DIVTF3_13,
 *     LLRQ_LIBM_F128___DIVTF3_14, LLRQ_LIBM_F128___DIVTF3_15,
 *     LLRQ_LIBM_F128___DIVTF3_16, LLRQ_LIBM_F128___DIVTF3_17,
 *     LLRQ_LIBM_F128___DIVTF3_18}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_06}: If @p a is a zero and @p b is neither a
 *   zero nor a NaN, or @p a is finite and @p b is an infinity, @p{__divtf3()}
 *   shall return a zero (-0 if exactly one of @p a and @p b has its sign bit
 *   set, else +0) and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_05,
 *     LLRQ_LIBM_F128___DIVTF3_07}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_07}: If @p a is an infinity and @p b is
 *   finite, @p{__divtf3()} shall return an infinity (-infinity if exactly one
 *   of @p a and @p b has its sign bit set, else +infinity) and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_04}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_08}: If @p a is finite and not 0 and @p b is
 *   a zero, @p{__divtf3()} shall return an infinity (-infinity if exactly one
 *   of @p a and @p b has its sign bit set, else +infinity) and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_06}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_09}: If @p a and @p b are zeros, or @p a and
 *   @p b are infinities, @p{__divtf3()} shall return the default NaN (positive
 *   and quiet, the other bits of its fraction 0) and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_03}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_10}: If @p a or @p b is a NaN and neither is
 *   a signaling NaN, @p{__divtf3()} shall return the NaN, that of @p a if both
 *   are NaNs, and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_02}
 * - @hlrid{HLRQ_LIBM_F128___DIVTF3_11}: If @p a or @p b is a signaling NaN,
 *   @p{__divtf3()} shall return that NaN, that of @p a if both are signaling
 *   NaNs, made quiet (the upper bit of its fraction set), and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_F128___DIVTF3_01, LLRQ_LIBM_F128___DIVTF3_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_01}: @p{__divtf3()} shall take from the bits
 *   of @p a its upper and lower 64 bits, @p uiA64 and @p uiA0, its sign
 *   @p signA, its biased exponent @p expA and its fraction @p sigA, take
 *   @p uiB64, @p uiB0, @p signB, @p expB and @p sigB in the same way from @p b,
 *   and set @p signZ to true if @p signA and @p signB differ, and to false if
 *   they do not.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05, HLRQ_LIBM_F128___DIVTF3_06,
 *     HLRQ_LIBM_F128___DIVTF3_07, HLRQ_LIBM_F128___DIVTF3_08,
 *     HLRQ_LIBM_F128___DIVTF3_09, HLRQ_LIBM_F128___DIVTF3_10,
 *     HLRQ_LIBM_F128___DIVTF3_11}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_02}: If @p expA is 0x7FFF and @p sigA is not
 *   0, or @p expA is 0x7FFF, @p expB is 0x7FFF and @p sigB is not 0, or @p expA
 *   is not 0x7FFF, @p expB is 0x7FFF and @p sigB is not 0, @p{__divtf3()} shall
 *   call @p{__sf_propagateNaNF128UI()} once with @p uiA64, @p uiA0, @p uiB64
 *   and @p uiB0, and return the number whose bits are its result.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_10, HLRQ_LIBM_F128___DIVTF3_11}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_03}: If @p expA and @p expB are 0x7FFF and
 *   @p sigA and @p sigB are 0, or @p expA, @p sigA, @p expB and @p sigB are 0,
 *   @p{__divtf3()} shall call @p feraiseexcept() once with @p{FE_INVALID} and
 *   return the number whose bits are @p{defaultNaNF128UI64} and
 *   @p{defaultNaNF128UI0}.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_09}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_04}: If @p expA is 0x7FFF, @p sigA is 0 and
 *   @p expB is not 0x7FFF, @p{__divtf3()} shall return the infinity with the
 *   sign @p signZ.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_07}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_05}: If @p expA is not 0x7FFF, @p expB is
 *   0x7FFF and @p sigB is 0, or @p expA and @p sigA are 0, @p expB is not
 *   0x7FFF and @p expB or @p sigB is not 0, @p{__divtf3()} shall return the
 *   zero with the sign @p signZ.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_06}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_06}: If @p expA is not 0x7FFF, @p expB and
 *   @p sigB are 0 and @p{expA | sigA.v64 | sigA.v0} is not 0, @p{__divtf3()}
 *   shall call @p feraiseexcept() once with @p{FE_DIVBYZERO} and return the
 *   infinity with the sign @p signZ.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_08}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_07}: If neither @p expA nor @p expB is
 *   0x7FFF, @p expB is 0 and @p sigB is not 0, @p{__divtf3()} shall call
 *   @p{__sf_normSubnormalF128Sig()} once with @p sigB.v64 and @p sigB.v0, and
 *   take @p expB and @p sigB from its result.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05, HLRQ_LIBM_F128___DIVTF3_06}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_08}: If @p a and @p b are finite and neither
 *   is a zero, and @p expA is 0, @p{__divtf3()} shall call
 *   @p{__sf_normSubnormalF128Sig()} once with @p sigA.v64 and @p sigA.v0, and
 *   take @p expA and @p sigA from its result.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_09}: If @p a and @p b are finite and neither
 *   is a zero, @p{__divtf3()} shall set @p expZ to @p{expA - expB + 0x3FFE},
 *   set bit 48 of @p sigA.v64 and of @p sigB.v64, and set @p rem to @p sigA.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_10}: If @p a and @p b are finite and neither
 *   is a zero, and @p{__sf_lt128()}, called once, tells that @p sigA is less
 *   than @p sigB, @p{__divtf3()} shall decrement @p expZ and set @p rem to
 *   twice @p sigA, computed with @p{__sf_add128()}.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_11}: If @p a and @p b are finite and neither
 *   is a zero, @p{__divtf3()} shall set @p recip32 to
 *   @p{softfloat_approxRecip32_1( sigB.v64 >> 17 )} and compute, for @p ix 2, 1
 *   and 0 in this order, 29 bits of the quotient: @p q, the product of bits 19
 *   to 50 of @p rem.v64 and @p recip32, divided by 2 raised to the power 32 and
 *   rounded to the nearest integer; @p rem, shifted left by 29 bits, less the
 *   product of @p sigB and @p q; and @p{qs[ix]}, set to @p q.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_12}: If @p a and @p b are finite and neither
 *   is a zero, and bit 63 of @p rem.v64 is set after the subtraction for @p ix
 *   (the remainder is negative), @p{__divtf3()} shall decrement @p q before it
 *   stores it in @p{qs[ix]} and add @p sigB to @p rem with @p{__sf_add128()}.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_13}: If @p a and @p b are finite and neither
 *   is a zero, @p{__divtf3()} shall, after the pass for @p ix 0, set @p q once
 *   more to the product of bits 19 to 50 of @p rem.v64 and @p recip32, divided
 *   by 2 raised to the power 32 and rounded to the nearest integer, without
 *   another pass.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_14}: If @p a and @p b are finite and neither
 *   is a zero, and the last @p q is such that @p{(q + 1) & 7} is less than 2
 *   (the bits below the rounding position may be wrong), @p{__divtf3()} shall
 *   set @p rem to @p rem, shifted left by 29 bits, less the product of @p sigB
 *   and @p q.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_15}: If @p a and @p b are finite and neither
 *   is a zero, @p{(q + 1) & 7} is less than 2 and bit 63 of the new @p rem.v64
 *   is set, @p{__divtf3()} shall decrement @p q and add @p sigB to @p rem.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_16}: If @p a and @p b are finite and neither
 *   is a zero, @p{(q + 1) & 7} is less than 2, bit 63 of the new @p rem.v64 is
 *   0 and @p{__sf_le128()}, called once, tells that @p sigB is less than or
 *   equal to @p rem, @p{__divtf3()} shall increment @p q and subtract @p sigB
 *   from @p rem with @p{__sf_sub128()}.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_17}: If @p a and @p b are finite and neither
 *   is a zero, @p{(q + 1) & 7} was less than 2 and the corrected @p rem is not
 *   0, @p{__divtf3()} shall set bit 0 of @p q.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 * - @llrid{LLRQ_LIBM_F128___DIVTF3_18}: If @p a and @p b are finite and neither
 *   is a zero, @p{__divtf3()} shall set @p sigZExtra to the lowest 4 bits of
 *   @p q as its upper bits, set @p sigZ to the sum of @p{qs[2]} shifted left by
 *   83 bits, @p{qs[1]} shifted left by 54 bits, @p{qs[0]} shifted left by 25
 *   bits and @p q shifted right by 4 bits, call @p{__sf_roundPackToF128()} once
 *   with @p signZ, @p expZ, @p sigZ.v64, @p sigZ.v0 and @p sigZExtra, and
 *   return its result.
 *   @traced_from{HLRQ_LIBM_F128___DIVTF3_01, HLRQ_LIBM_F128___DIVTF3_02,
 *     HLRQ_LIBM_F128___DIVTF3_03, HLRQ_LIBM_F128___DIVTF3_04,
 *     HLRQ_LIBM_F128___DIVTF3_05}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 4. Set @p signA to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 5. Set @p expA to @p{expF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 6. Set @p sigA.v64 to @p{fracF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 7. Set @p sigA.v0 to @p uiA0. @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 8. Set @p uB.f to @p b. @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 9. Set @p uiB64 to @p uB.ui.v64. @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 10. Set @p uiB0 to @p uB.ui.v0. @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 11. Set @p signB to @p{signF128UI64( uiB64 )}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 12. Set @p expB to @p{expF128UI64( uiB64 )}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 13. Set @p sigB.v64 to @p{fracF128UI64( uiB64 )}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 14. Set @p sigB.v0 to @p uiB0. @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 15. Set @p signZ to @p{signA ^ signB}. @llrref{LLRQ_LIBM_F128___DIVTF3_01}
 * 16. If @p expA is equal to @p{0x7FFF}: @llrref{LLRQ_LIBM_F128___DIVTF3_02},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_03}, @llrref{LLRQ_LIBM_F128___DIVTF3_04}
 *     1. If @p{sigA.v64 | sigA.v0} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_02}
 *        1. Go to the label @p{propagateNaN}.
 *     2. If @p expB is equal to @p{0x7FFF}:
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_02},
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_03}
 *        1. If @p{sigB.v64 | sigB.v0} is not equal to @p 0:
 *           @llrref{LLRQ_LIBM_F128___DIVTF3_02}
 *           1. Go to the label @p{propagateNaN}.
 *        2. Go to the label @p{invalid}. @llrref{LLRQ_LIBM_F128___DIVTF3_03}
 *     3. Go to the label @p{infinity}. @llrref{LLRQ_LIBM_F128___DIVTF3_04}
 * 17. If @p expB is equal to @p{0x7FFF}: @llrref{LLRQ_LIBM_F128___DIVTF3_02},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_05}
 *     1. If @p{sigB.v64 | sigB.v0} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_02}
 *        1. Go to the label @p{propagateNaN}.
 *     2. Go to the label @p{zero}. @llrref{LLRQ_LIBM_F128___DIVTF3_05}
 * 18. If @p expB is equal to @p 0: @llrref{LLRQ_LIBM_F128___DIVTF3_03},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_06}, @llrref{LLRQ_LIBM_F128___DIVTF3_07}
 *     1. If @p{sigB.v64 | sigB.v0} is equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_03},
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 *        1. If @p{expA | sigA.v64 | sigA.v0} is equal to @p 0:
 *           @llrref{LLRQ_LIBM_F128___DIVTF3_03}
 *           1. Go to the label @p{invalid}.
 *        2. Call @p feraiseexcept() with the argument @p{FE_DIVBYZERO}.
 *           @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 *        3. Go to the label @p{infinity}. @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 *     2. Call @p{__sf_normSubnormalF128Sig()} with the arguments @p sigB.v64
 *        and @p sigB.v0, and store the result in @p normExpSig.
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_07}
 *     3. Set @p expB to @p normExpSig.exp. @llrref{LLRQ_LIBM_F128___DIVTF3_07}
 *     4. Set @p sigB to @p normExpSig.sig. @llrref{LLRQ_LIBM_F128___DIVTF3_07}
 * 19. If @p expA is equal to @p 0: @llrref{LLRQ_LIBM_F128___DIVTF3_05},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_08}
 *     1. If @p{sigA.v64 | sigA.v0} is equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_05}
 *        1. Go to the label @p{zero}.
 *     2. Call @p{__sf_normSubnormalF128Sig()} with the arguments @p sigA.v64
 *        and @p sigA.v0, and store the result in @p normExpSig.
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_08}
 *     3. Set @p expA to @p normExpSig.exp. @llrref{LLRQ_LIBM_F128___DIVTF3_08}
 *     4. Set @p sigA to @p normExpSig.sig. @llrref{LLRQ_LIBM_F128___DIVTF3_08}
 * 20. Set @p expZ to @p{expA - expB + 0x3FFE}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_09}
 * 21. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sigA.v64.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_09}
 * 22. Set the bits @p{UINT64_C( 0x0001000000000000 )} in @p sigB.v64.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_09}
 * 23. Set @p rem to @p sigA. @llrref{LLRQ_LIBM_F128___DIVTF3_09}
 * 24. If the result of @p{__sf_lt128()}, called with the arguments @p sigA.v64,
 *     @p sigA.v0, @p sigB.v64 and @p sigB.v0, is true:
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_10}
 *     1. Decrement @p expZ.
 *     2. Call @p{__sf_add128()} with the arguments @p sigA.v64, @p sigA.v0,
 *        @p sigA.v64 and @p sigA.v0, and store the result in @p rem.
 * 25. Set @p recip32 to @p{softfloat_approxRecip32_1( sigB.v64 >> 17 )}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_11}
 * 26. Set @p ix to @p 3. @llrref{LLRQ_LIBM_F128___DIVTF3_11}
 * 27. Repeat forever: @llrref{LLRQ_LIBM_F128___DIVTF3_11},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_12}, @llrref{LLRQ_LIBM_F128___DIVTF3_13}
 *     1. Set @p q64 to @p{(uint_fast64_t) (uint32_t) (rem.v64 >> 19) *
 *        recip32}. @llrref{LLRQ_LIBM_F128___DIVTF3_11},
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_13}
 *     2. Set @p q to @p{(q64 + 0x80000000) >> 32}.
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_11},
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_13}
 *     3. Decrement @p ix. @llrref{LLRQ_LIBM_F128___DIVTF3_11},
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_13}
 *     4. If @p ix is less than @p 0: @llrref{LLRQ_LIBM_F128___DIVTF3_13}
 *        1. Leave the loop.
 *     5. Call @p{__sf_shortShiftLeft128()} with the arguments @p rem.v64,
 *        @p rem.v0 and @p 29, and store the result in @p rem.
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_11}
 *     6. Call @p{__sf_mul128By32()} with the arguments @p sigB.v64, @p sigB.v0
 *        and @p q, and store the result in @p term.
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_11}
 *     7. Call @p{__sf_sub128()} with the arguments @p rem.v64, @p rem.v0,
 *        @p term.v64 and @p term.v0, and store the result in @p rem.
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_11}
 *     8. If @p{rem.v64 & UINT64_C( 0x8000000000000000 )} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_12}
 *        1. Decrement @p q.
 *        2. Call @p{__sf_add128()} with the arguments @p rem.v64, @p rem.v0,
 *           @p sigB.v64 and @p sigB.v0, and store the result in @p rem.
 *     9. Set @p{qs[ix]} to @p q. @llrref{LLRQ_LIBM_F128___DIVTF3_11},
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_12}
 * 28. If @p{(q + 1) & 7} is less than @p 2:
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_14}, @llrref{LLRQ_LIBM_F128___DIVTF3_15},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_16}, @llrref{LLRQ_LIBM_F128___DIVTF3_17}
 *     1. Call @p{__sf_shortShiftLeft128()} with the arguments @p rem.v64,
 *        @p rem.v0 and @p 29, and store the result in @p rem.
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_14}
 *     2. Call @p{__sf_mul128By32()} with the arguments @p sigB.v64, @p sigB.v0
 *        and @p q, and store the result in @p term.
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_14}
 *     3. Call @p{__sf_sub128()} with the arguments @p rem.v64, @p rem.v0,
 *        @p term.v64 and @p term.v0, and store the result in @p rem.
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_14}
 *     4. If @p{rem.v64 & UINT64_C( 0x8000000000000000 )} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_15}
 *        1. Decrement @p q.
 *        2. Call @p{__sf_add128()} with the arguments @p rem.v64, @p rem.v0,
 *           @p sigB.v64 and @p sigB.v0, and store the result in @p rem.
 *     5. Otherwise, if the result of @p{__sf_le128()}, called with the
 *        arguments @p sigB.v64, @p sigB.v0, @p rem.v64 and @p rem.v0, is true:
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_16}
 *        1. Increment @p q.
 *        2. Call @p{__sf_sub128()} with the arguments @p rem.v64, @p rem.v0,
 *           @p sigB.v64 and @p sigB.v0, and store the result in @p rem.
 *     6. If @p{rem.v64 | rem.v0} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_F128___DIVTF3_17}
 *        1. Set the bits @p 1 in @p q.
 * 29. Set @p sigZExtra to @p{(uint64_t) ((uint_fast64_t) q << 60)}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_18}
 * 30. Call @p{__sf_shortShiftLeft128()} with the arguments @p 0, @p{qs[1]} and
 *     @p 54, and store the result in @p term.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_18}
 * 31. Call @p{__sf_add128()} with the arguments @p{(uint_fast64_t) qs[2] <<
 *     19}, @p{((uint_fast64_t) qs[0] << 25) + (q >> 4)}, @p term.v64 and
 *     @p term.v0, and store the result in @p sigZ.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_18}
 * 32. Call @p{__sf_roundPackToF128()} with the arguments @p signZ, @p expZ,
 *     @p sigZ.v64, @p sigZ.v0 and @p sigZExtra, and return its result.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_18}
 * 33. Label @p{propagateNaN}: @llrref{LLRQ_LIBM_F128___DIVTF3_02}
 * 34. Call @p{__sf_propagateNaNF128UI()} with the arguments @p uiA64, @p uiA0,
 *     @p uiB64 and @p uiB0, and store the result in @p uiZ.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_02}
 * 35. Go to the label @p uiZ. @llrref{LLRQ_LIBM_F128___DIVTF3_02}
 * 36. Label @p{invalid}: @llrref{LLRQ_LIBM_F128___DIVTF3_03}
 * 37. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_03}
 * 38. Set @p uiZ.v64 to @p{defaultNaNF128UI64}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_03}
 * 39. Set @p uiZ.v0 to @p{defaultNaNF128UI0}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_03}
 * 40. Go to the label @p uiZ. @llrref{LLRQ_LIBM_F128___DIVTF3_03}
 * 41. Label @p{infinity}: @llrref{LLRQ_LIBM_F128___DIVTF3_04},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 * 42. Set @p uiZ.v64 to @p{packToF128UI64( signZ, 0x7FFF, 0 )}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_04}, @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 * 43. Go to the label @p{uiZ0}. @llrref{LLRQ_LIBM_F128___DIVTF3_04},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 * 44. Label @p{zero}: @llrref{LLRQ_LIBM_F128___DIVTF3_05}
 * 45. Set @p uiZ.v64 to @p{packToF128UI64( signZ, 0, 0 )}.
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_05}
 * 46. Label @p{uiZ0}: @llrref{LLRQ_LIBM_F128___DIVTF3_04},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_05}, @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 * 47. Set @p uiZ.v0 to @p 0. @llrref{LLRQ_LIBM_F128___DIVTF3_04},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_05}, @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 * 48. Label @p{uiZ}: @llrref{LLRQ_LIBM_F128___DIVTF3_02},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_03}, @llrref{LLRQ_LIBM_F128___DIVTF3_04},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_05}, @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 * 49. Set @p uZ.ui to @p uiZ. @llrref{LLRQ_LIBM_F128___DIVTF3_02},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_03}, @llrref{LLRQ_LIBM_F128___DIVTF3_04},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_05}, @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 * 50. Return @p uZ.f. @llrref{LLRQ_LIBM_F128___DIVTF3_02},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_03}, @llrref{LLRQ_LIBM_F128___DIVTF3_04},
 *     @llrref{LLRQ_LIBM_F128___DIVTF3_05}, @llrref{LLRQ_LIBM_F128___DIVTF3_06}
 *
 * @calls
 * - `__sf_normSubnormalF128Sig()`
 * - `__sf_lt128()`
 * - `__sf_add128()`
 * - `__sf_shortShiftLeft128()`
 * - `__sf_mul128By32()`
 * - `__sf_sub128()`
 * - `__sf_le128()`
 * - `__sf_roundPackToF128()`
 * - `__sf_propagateNaNF128UI()`
 * - feraiseexcept()
 */
float128_t __divtf3( float128_t a, float128_t b )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    bool signA;
    int_fast32_t expA;
    sf_uint128_t sigA;
    sf_ui128_f128_t uB;
    uint_fast64_t uiB64, uiB0;
    bool signB;
    int_fast32_t expB;
    sf_uint128_t sigB;
    bool signZ;
    sf_exp32_sig128_t normExpSig;
    int_fast32_t expZ;
    sf_uint128_t rem;
    uint_fast32_t recip32;
    int ix;
    uint_fast64_t q64;
    uint_fast32_t q;
    sf_uint128_t term;
    uint_fast32_t qs[3];
    uint_fast64_t sigZExtra;
    sf_uint128_t sigZ, uiZ;
    sf_ui128_f128_t uZ;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    signA = signF128UI64( uiA64 );
    expA = expF128UI64( uiA64 );
    sigA.v64 = fracF128UI64( uiA64 );
    sigA.v0 = uiA0;
    uB.f = b;
    uiB64 = uB.ui.v64;
    uiB0 = uB.ui.v0;
    signB = signF128UI64( uiB64 );
    expB = expF128UI64( uiB64 );
    sigB.v64 = fracF128UI64( uiB64 );
    sigB.v0 = uiB0;
    signZ = signA ^ signB;
    if ( expA == 0x7FFF ) {
        if ( sigA.v64 | sigA.v0 ) {
            goto propagateNaN;
        }
        if ( expB == 0x7FFF ) {
            if ( sigB.v64 | sigB.v0 ) {
                goto propagateNaN;
            }
            goto invalid;
        }
        goto infinity;
    }
    if ( expB == 0x7FFF ) {
        if ( sigB.v64 | sigB.v0 ) {
            goto propagateNaN;
        }
        goto zero;
    }
    if ( ! expB ) {
        if ( ! (sigB.v64 | sigB.v0) ) {
            if ( ! (expA | sigA.v64 | sigA.v0) ) {
                goto invalid;
            }
            (void) feraiseexcept( FE_DIVBYZERO );
            goto infinity;
        }
        normExpSig = __sf_normSubnormalF128Sig( sigB.v64, sigB.v0 );
        expB = normExpSig.exp;
        sigB = normExpSig.sig;
    }
    if ( ! expA ) {
        if ( ! (sigA.v64 | sigA.v0) ) {
            goto zero;
        }
        normExpSig = __sf_normSubnormalF128Sig( sigA.v64, sigA.v0 );
        expA = normExpSig.exp;
        sigA = normExpSig.sig;
    }
    expZ = expA - expB + 0x3FFE;
    sigA.v64 |= UINT64_C( 0x0001000000000000 );
    sigB.v64 |= UINT64_C( 0x0001000000000000 );
    rem = sigA;
    if ( __sf_lt128( sigA.v64, sigA.v0, sigB.v64, sigB.v0 ) ) {
        --expZ;
        rem = __sf_add128( sigA.v64, sigA.v0, sigA.v64, sigA.v0 );
    }
    recip32 = softfloat_approxRecip32_1( sigB.v64 >> 17 );
    ix = 3;
    for (;;) {
        q64 = (uint_fast64_t) (uint32_t) (rem.v64 >> 19) * recip32;
        q = (q64 + 0x80000000) >> 32;
        --ix;
        if ( ix < 0 ) {
            break;
        }
        rem = __sf_shortShiftLeft128( rem.v64, rem.v0, 29 );
        term = __sf_mul128By32( sigB.v64, sigB.v0, q );
        rem = __sf_sub128( rem.v64, rem.v0, term.v64, term.v0 );
        if ( rem.v64 & UINT64_C( 0x8000000000000000 ) ) {
            --q;
            rem = __sf_add128( rem.v64, rem.v0, sigB.v64, sigB.v0 );
        }
        qs[ix] = q;
    }
    if ( ((q + 1) & 7) < 2 ) {
        rem = __sf_shortShiftLeft128( rem.v64, rem.v0, 29 );
        term = __sf_mul128By32( sigB.v64, sigB.v0, q );
        rem = __sf_sub128( rem.v64, rem.v0, term.v64, term.v0 );
        if ( rem.v64 & UINT64_C( 0x8000000000000000 ) ) {
            --q;
            rem = __sf_add128( rem.v64, rem.v0, sigB.v64, sigB.v0 );
        } else if ( __sf_le128( sigB.v64, sigB.v0, rem.v64, rem.v0 ) ) {
            ++q;
            rem = __sf_sub128( rem.v64, rem.v0, sigB.v64, sigB.v0 );
        }
        if ( rem.v64 | rem.v0 ) {
            q |= 1;
        }
    }
    sigZExtra = (uint64_t) ((uint_fast64_t) q << 60);
    term = __sf_shortShiftLeft128( 0, qs[1], 54 );
    sigZ =
        __sf_add128(
            (uint_fast64_t) qs[2] << 19, ((uint_fast64_t) qs[0] << 25) +
            (q >> 4), term.v64, term.v0 );
    return
        __sf_roundPackToF128( signZ, expZ, sigZ.v64, sigZ.v0, sigZExtra );
 propagateNaN:
    uiZ = __sf_propagateNaNF128UI( uiA64, uiA0, uiB64, uiB0 );
    goto uiZ;
 invalid:
    (void) feraiseexcept( FE_INVALID );
    uiZ.v64 = defaultNaNF128UI64;
    uiZ.v0 = defaultNaNF128UI0;
    goto uiZ;
 infinity:
    uiZ.v64 = packToF128UI64( signZ, 0x7FFF, 0 );
    goto uiZ0;
 zero:
    uiZ.v64 = packToF128UI64( signZ, 0, 0 );
 uiZ0:
    uiZ.v0 = 0;
 uiZ:
    uZ.ui = uiZ;
    return uZ.f;

}

/**
 * @funcname __sf_f128_eq
 *
 * @description
 * Tells whether two binary128 numbers are equal, for @p{__eqtf2()},
 * @p{__netf2()} and @p{__unordtf2()} (SoftFloat's f128_eq()): a quiet
 * comparison, for which only a signaling NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return True if @p a is equal to @p b (zeros are equal whatever their signs),
 * false if it is not or if one of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{uB, sf_ui128_f128_t, @p b and its bits}
 * @row{uiB64, uint_fast64_t, The upper 64 bits of @p{b}}
 * @row{uiB0, uint_fast64_t, The lower 64 bits of @p{b}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_EQ_01}: If neither @p a nor @p b is a NaN
 *   and @p a is equal to @p b, @p{__sf_f128_eq()} shall return true and raise
 *   no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_EQ_01, LLRQ_LIBM_F128___SF_F128_EQ_04,
 *     LLRQ_LIBM_F128___SF_F128_EQ_05}
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_EQ_02}: If neither @p a nor @p b is a NaN
 *   and @p a is not equal to @p b, @p{__sf_f128_eq()} shall return false and
 *   raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_EQ_01, LLRQ_LIBM_F128___SF_F128_EQ_06,
 *     LLRQ_LIBM_F128___SF_F128_EQ_07}
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_EQ_03}: If @p a or @p b is a NaN and
 *   neither is a signaling NaN, @p{__sf_f128_eq()} shall return false and raise
 *   no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_EQ_01, LLRQ_LIBM_F128___SF_F128_EQ_03}
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_EQ_04}: If @p a or @p b is a signaling NaN,
 *   @p{__sf_f128_eq()} shall return false and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_EQ_01, LLRQ_LIBM_F128___SF_F128_EQ_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_F128___SF_F128_EQ_01}: @p{__sf_f128_eq()} shall take from
 *   the bits of @p a its upper and lower 64 bits, @p uiA64 and @p uiA0, and
 *   from those of @p b, in the same way, @p uiB64 and @p uiB0.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_EQ_01,
 *     HLRQ_LIBM_F128___SF_F128_EQ_02, HLRQ_LIBM_F128___SF_F128_EQ_03,
 *     HLRQ_LIBM_F128___SF_F128_EQ_04}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_EQ_02}: If @p a or @p b is a signaling NaN,
 *   @p{__sf_f128_eq()} shall call @p feraiseexcept() once with @p{FE_INVALID}
 *   and return false.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_EQ_04}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_EQ_03}: If @p a or @p b is a NaN and
 *   neither is a signaling NaN, @p{__sf_f128_eq()} shall return false without
 *   calling @p feraiseexcept().
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_EQ_03}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_EQ_04}: If neither @p a nor @p b is a NaN,
 *   @p uiA0 is equal to @p uiB0 and @p uiA64 is equal to @p uiB64,
 *   @p{__sf_f128_eq()} shall return true.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_EQ_01}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_EQ_05}: If neither @p a nor @p b is a NaN,
 *   @p uiA0 and @p uiB0 are 0, and @p uiA64 and @p uiB64 differ and have no bit
 *   set but bit 63 (zeros of opposite signs), @p{__sf_f128_eq()} shall return
 *   true.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_EQ_01}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_EQ_06}: If neither @p a nor @p b is a NaN
 *   and @p uiA0 is not equal to @p uiB0, @p{__sf_f128_eq()} shall return false.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_EQ_02}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_EQ_07}: If neither @p a nor @p b is a NaN,
 *   @p uiA0 is equal to @p uiB0, @p uiA64 is not equal to @p uiB64, and @p uiA0
 *   is not 0 or a bit other than bit 63 is set in @p uiA64 or @p uiB64,
 *   @p{__sf_f128_eq()} shall return false.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_EQ_02}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_F128___SF_F128_EQ_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_F128___SF_F128_EQ_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_F128___SF_F128_EQ_01}
 * 4. Set @p uB.f to @p b. @llrref{LLRQ_LIBM_F128___SF_F128_EQ_01}
 * 5. Set @p uiB64 to @p uB.ui.v64. @llrref{LLRQ_LIBM_F128___SF_F128_EQ_01}
 * 6. Set @p uiB0 to @p uB.ui.v0. @llrref{LLRQ_LIBM_F128___SF_F128_EQ_01}
 * 7. If @p a or @p b is a NaN (@p isNaNF128UI() of its bits):
 *    @llrref{LLRQ_LIBM_F128___SF_F128_EQ_02},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_EQ_03}
 *    1. If @p a or @p b is a signaling NaN (@p softfloat_isSigNaNF128UI() of
 *       its bits): @llrref{LLRQ_LIBM_F128___SF_F128_EQ_02}
 *       1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *    2. Return false.
 * 8. Return true if @p uiA0 is equal to @p uiB0, and either @p uiA64 is equal
 *    to @p uiB64, or @p uiA0 is 0 and
 *    @p{(uiA64 | uiB64) & UINT64_C( 0x7FFFFFFFFFFFFFFF )} is 0; otherwise
 *    false. @llrref{LLRQ_LIBM_F128___SF_F128_EQ_04},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_EQ_05},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_EQ_06},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_EQ_07}
 *
 * @calls
 * - feraiseexcept()
 */
bool __sf_f128_eq( float128_t a, float128_t b )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    sf_ui128_f128_t uB;
    uint_fast64_t uiB64, uiB0;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    uB.f = b;
    uiB64 = uB.ui.v64;
    uiB0 = uB.ui.v0;
    if ( isNaNF128UI( uiA64, uiA0 ) || isNaNF128UI( uiB64, uiB0 ) ) {
        if (
               softfloat_isSigNaNF128UI( uiA64, uiA0 )
            || softfloat_isSigNaNF128UI( uiB64, uiB0 )
        ) {
            (void) feraiseexcept( FE_INVALID );
        }
        return false;
    }
    return
           (uiA0 == uiB0)
        && (   (uiA64 == uiB64)
            || (! uiA0 && ! ((uiA64 | uiB64) & UINT64_C( 0x7FFFFFFFFFFFFFFF )))
           );

}

/**
 * @funcname __sf_f128_lt
 *
 * @description
 * Tells whether a binary128 number, @p a, is less than another, @p b, for
 * @p{__lttf2()} and @p{__gttf2()} (SoftFloat's f128_lt()): a signaling
 * comparison, for which any NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return True if @p a is less than @p b (zeros are equal whatever their
 * signs), false if it is not or if one of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{uB, sf_ui128_f128_t, @p b and its bits}
 * @row{uiB64, uint_fast64_t, The upper 64 bits of @p{b}}
 * @row{uiB0, uint_fast64_t, The lower 64 bits of @p{b}}
 * @row{signA, bool, The sign of @p{a}: true if it is negative}
 * @row{signB, bool, The sign of @p{b}: true if it is negative}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_LT_01}: If neither @p a nor @p b is a NaN
 *   and @p a is less than @p b, @p{__sf_f128_lt()} shall return true and raise
 *   no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_LT_01, LLRQ_LIBM_F128___SF_F128_LT_03,
 *     LLRQ_LIBM_F128___SF_F128_LT_06}
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_LT_02}: If neither @p a nor @p b is a NaN
 *   and @p a is greater than or equal to @p b, @p{__sf_f128_lt()} shall return
 *   false and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_LT_01, LLRQ_LIBM_F128___SF_F128_LT_04,
 *     LLRQ_LIBM_F128___SF_F128_LT_05, LLRQ_LIBM_F128___SF_F128_LT_06}
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_LT_03}: If @p a or @p b is a NaN, quiet or
 *   signaling, @p{__sf_f128_lt()} shall return false and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_LT_01, LLRQ_LIBM_F128___SF_F128_LT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LT_01}: @p{__sf_f128_lt()} shall take from
 *   the bits of @p a its upper and lower 64 bits, @p uiA64 and @p uiA0, and
 *   from those of @p b, in the same way, @p uiB64 and @p uiB0.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LT_01,
 *     HLRQ_LIBM_F128___SF_F128_LT_02, HLRQ_LIBM_F128___SF_F128_LT_03}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LT_02}: If @p a or @p b is a NaN, quiet or
 *   signaling, @p{__sf_f128_lt()} shall call @p feraiseexcept() once with
 *   @p{FE_INVALID} and return false.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LT_03}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LT_03}: If neither @p a nor @p b is a NaN,
 *   their signs differ, @p a is negative and a bit other than the signs is set
 *   in one of the two numbers, @p{__sf_f128_lt()} shall return true.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LT_01}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LT_04}: If neither @p a nor @p b is a NaN,
 *   their signs differ, and @p a is positive or no bit is set in the two
 *   numbers but their signs (both are zeros), @p{__sf_f128_lt()} shall return
 *   false.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LT_02}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LT_05}: If neither @p a nor @p b is a NaN,
 *   their signs are the same and their bits are equal, @p{__sf_f128_lt()} shall
 *   return false without calling @p{__sf_lt128()}.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LT_02}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LT_06}: If neither @p a nor @p b is a NaN,
 *   their signs are the same and their bits differ, @p{__sf_f128_lt()} shall
 *   call @p{__sf_lt128()} once with @p uiA64, @p uiA0, @p uiB64 and @p uiB0,
 *   and return its result if @p a is positive, and the opposite of its result
 *   if @p a is negative.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LT_01,
 *     HLRQ_LIBM_F128___SF_F128_LT_02}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_F128___SF_F128_LT_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_F128___SF_F128_LT_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_F128___SF_F128_LT_01}
 * 4. Set @p uB.f to @p b. @llrref{LLRQ_LIBM_F128___SF_F128_LT_01}
 * 5. Set @p uiB64 to @p uB.ui.v64. @llrref{LLRQ_LIBM_F128___SF_F128_LT_01}
 * 6. Set @p uiB0 to @p uB.ui.v0. @llrref{LLRQ_LIBM_F128___SF_F128_LT_01}
 * 7. If @p a or @p b is a NaN (@p isNaNF128UI() of its bits):
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LT_02}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *    2. Return false.
 * 8. Set @p signA to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LT_03},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LT_04},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LT_05},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LT_06}
 * 9. Set @p signB to @p{signF128UI64( uiB64 )}.
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LT_03},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LT_04},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LT_05},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LT_06}
 * 10. If @p signA is not equal to @p{signB}:
 *     @llrref{LLRQ_LIBM_F128___SF_F128_LT_03},
 *     @llrref{LLRQ_LIBM_F128___SF_F128_LT_04}
 *     1. Return true if @p signA is true and @p{((uiA64 | uiB64) & UINT64_C(
 *        0x7FFFFFFFFFFFFFFF )) | uiA0 | uiB0} is not 0, otherwise false.
 * 11. Otherwise: @llrref{LLRQ_LIBM_F128___SF_F128_LT_05},
 *     @llrref{LLRQ_LIBM_F128___SF_F128_LT_06}
 *     1. Return false if @p uiA64 is equal to @p uiB64 and @p uiA0 is equal to
 *        @p uiB0; otherwise call @p{__sf_lt128()} with the arguments @p uiA64,
 *        @p uiA0, @p uiB64 and @p uiB0, and return the exclusive or of @p signA
 *        and its result.
 *
 * @calls
 * - feraiseexcept()
 * - `__sf_lt128()`
 */
bool __sf_f128_lt( float128_t a, float128_t b )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    sf_ui128_f128_t uB;
    uint_fast64_t uiB64, uiB0;
    bool signA, signB;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    uB.f = b;
    uiB64 = uB.ui.v64;
    uiB0 = uB.ui.v0;
    if ( isNaNF128UI( uiA64, uiA0 ) || isNaNF128UI( uiB64, uiB0 ) ) {
        (void) feraiseexcept( FE_INVALID );
        return false;
    }
    signA = signF128UI64( uiA64 );
    signB = signF128UI64( uiB64 );
    if ( signA != signB ) {
        return signA && (((uiA64 | uiB64) & UINT64_C( 0x7FFFFFFFFFFFFFFF ))
                       | uiA0 | uiB0);
    } else {
        return ((uiA64 != uiB64) || (uiA0 != uiB0))
                   && (signA ^ __sf_lt128( uiA64, uiA0, uiB64, uiB0 ));
    }

}

/**
 * @funcname __sf_f128_le
 *
 * @description
 * Tells whether a binary128 number, @p a, is less than or equal to another,
 * @p b, for @p{__letf2()} and @p{__getf2()} (SoftFloat's f128_le()): a
 * signaling comparison, for which any NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return True if @p a is less than or equal to @p b (zeros are equal whatever
 * their signs), false if it is not or if one of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uA, sf_ui128_f128_t, @p a and its bits}
 * @row{uiA64, uint_fast64_t, The upper 64 bits of @p{a}}
 * @row{uiA0, uint_fast64_t, The lower 64 bits of @p{a}}
 * @row{uB, sf_ui128_f128_t, @p b and its bits}
 * @row{uiB64, uint_fast64_t, The upper 64 bits of @p{b}}
 * @row{uiB0, uint_fast64_t, The lower 64 bits of @p{b}}
 * @row{signA, bool, The sign of @p{a}: true if it is negative}
 * @row{signB, bool, The sign of @p{b}: true if it is negative}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_LE_01}: If neither @p a nor @p b is a NaN
 *   and @p a is less than or equal to @p b, @p{__sf_f128_le()} shall return
 *   true and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_LE_01, LLRQ_LIBM_F128___SF_F128_LE_03,
 *     LLRQ_LIBM_F128___SF_F128_LE_05, LLRQ_LIBM_F128___SF_F128_LE_06}
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_LE_02}: If neither @p a nor @p b is a NaN
 *   and @p a is greater than @p b, @p{__sf_f128_le()} shall return false and
 *   raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_LE_01, LLRQ_LIBM_F128___SF_F128_LE_04,
 *     LLRQ_LIBM_F128___SF_F128_LE_06}
 * - @hlrid{HLRQ_LIBM_F128___SF_F128_LE_03}: If @p a or @p b is a NaN, quiet or
 *   signaling, @p{__sf_f128_le()} shall return false and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_F128___SF_F128_LE_01, LLRQ_LIBM_F128___SF_F128_LE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LE_01}: @p{__sf_f128_le()} shall take from
 *   the bits of @p a its upper and lower 64 bits, @p uiA64 and @p uiA0, and
 *   from those of @p b, in the same way, @p uiB64 and @p uiB0.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LE_01,
 *     HLRQ_LIBM_F128___SF_F128_LE_02, HLRQ_LIBM_F128___SF_F128_LE_03}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LE_02}: If @p a or @p b is a NaN, quiet or
 *   signaling, @p{__sf_f128_le()} shall call @p feraiseexcept() once with
 *   @p{FE_INVALID} and return false.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LE_03}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LE_03}: If neither @p a nor @p b is a NaN,
 *   their signs differ, and @p a is negative or no bit is set in the two
 *   numbers but their signs (both are zeros), @p{__sf_f128_le()} shall return
 *   true.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LE_01}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LE_04}: If neither @p a nor @p b is a NaN,
 *   their signs differ, @p a is positive and a bit other than the signs is set
 *   in one of the two numbers, @p{__sf_f128_le()} shall return false.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LE_02}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LE_05}: If neither @p a nor @p b is a NaN,
 *   their signs are the same and their bits are equal, @p{__sf_f128_le()} shall
 *   return true without calling @p{__sf_lt128()}.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LE_01}
 * - @llrid{LLRQ_LIBM_F128___SF_F128_LE_06}: If neither @p a nor @p b is a NaN,
 *   their signs are the same and their bits differ, @p{__sf_f128_le()} shall
 *   call @p{__sf_lt128()} once with @p uiA64, @p uiA0, @p uiB64 and @p uiB0,
 *   and return its result if @p a is positive, and the opposite of its result
 *   if @p a is negative.
 *   @traced_from{HLRQ_LIBM_F128___SF_F128_LE_01,
 *     HLRQ_LIBM_F128___SF_F128_LE_02}
 *
 * @design
 * 1. Set @p uA.f to @p a. @llrref{LLRQ_LIBM_F128___SF_F128_LE_01}
 * 2. Set @p uiA64 to @p uA.ui.v64. @llrref{LLRQ_LIBM_F128___SF_F128_LE_01}
 * 3. Set @p uiA0 to @p uA.ui.v0. @llrref{LLRQ_LIBM_F128___SF_F128_LE_01}
 * 4. Set @p uB.f to @p b. @llrref{LLRQ_LIBM_F128___SF_F128_LE_01}
 * 5. Set @p uiB64 to @p uB.ui.v64. @llrref{LLRQ_LIBM_F128___SF_F128_LE_01}
 * 6. Set @p uiB0 to @p uB.ui.v0. @llrref{LLRQ_LIBM_F128___SF_F128_LE_01}
 * 7. If @p a or @p b is a NaN (@p isNaNF128UI() of its bits):
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LE_02}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *    2. Return false.
 * 8. Set @p signA to @p{signF128UI64( uiA64 )}.
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LE_03},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LE_04},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LE_05},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LE_06}
 * 9. Set @p signB to @p{signF128UI64( uiB64 )}.
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LE_03},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LE_04},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LE_05},
 *    @llrref{LLRQ_LIBM_F128___SF_F128_LE_06}
 * 10. If @p signA is not equal to @p{signB}:
 *     @llrref{LLRQ_LIBM_F128___SF_F128_LE_03},
 *     @llrref{LLRQ_LIBM_F128___SF_F128_LE_04}
 *     1. Return true if @p signA is true or @p{((uiA64 | uiB64) & UINT64_C(
 *        0x7FFFFFFFFFFFFFFF )) | uiA0 | uiB0} is 0, otherwise false.
 * 11. Otherwise: @llrref{LLRQ_LIBM_F128___SF_F128_LE_05},
 *     @llrref{LLRQ_LIBM_F128___SF_F128_LE_06}
 *     1. Return true if @p uiA64 is equal to @p uiB64 and @p uiA0 is equal to
 *        @p uiB0; otherwise call @p{__sf_lt128()} with the arguments @p uiA64,
 *        @p uiA0, @p uiB64 and @p uiB0, and return the exclusive or of @p signA
 *        and its result.
 *
 * @calls
 * - feraiseexcept()
 * - `__sf_lt128()`
 */
bool __sf_f128_le( float128_t a, float128_t b )
{
    sf_ui128_f128_t uA;
    uint_fast64_t uiA64, uiA0;
    sf_ui128_f128_t uB;
    uint_fast64_t uiB64, uiB0;
    bool signA, signB;

    uA.f = a;
    uiA64 = uA.ui.v64;
    uiA0 = uA.ui.v0;
    uB.f = b;
    uiB64 = uB.ui.v64;
    uiB0 = uB.ui.v0;
    if ( isNaNF128UI( uiA64, uiA0 ) || isNaNF128UI( uiB64, uiB0 ) ) {
        (void) feraiseexcept( FE_INVALID );
        return false;
    }
    signA = signF128UI64( uiA64 );
    signB = signF128UI64( uiB64 );
    if ( signA != signB ) {
        return signA || ! (((uiA64 | uiB64) & UINT64_C( 0x7FFFFFFFFFFFFFFF ))
                       | uiA0 | uiB0);
    } else {
        return ((uiA64 == uiB64) && (uiA0 == uiB0))
                   || (signA ^ __sf_lt128( uiA64, uiA0, uiB64, uiB0 ));
    }

}
