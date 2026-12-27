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
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * fmaxl() of libm: the greater of x and y, a NaN counting as
 * missing data.
 */

/**
 * @file
 * fmaxl() of libm.
 */

#include <math.h>

/**
 * @funcname fmaxl
 *
 * @description
 * Computes the greater of x and y (C standard), a NaN counting as missing data:
 * if one of them is a NaN, the other is returned, without an exception (the
 * test for a NaN is quiet); of two zeros of different signs, +0 is returned, as
 * Annex F of the C standard recommends.
 *
 * @params
 * @table
 * @row{x, long double, [in] The first argument.}
 * @row{y, long double, [in] The second argument.}
 * @endtable
 *
 * @return The greater of x and y, the other one if one of them is a NaN, or a
 * NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, long double, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FMAXL_FMAXL_01}: If @p x and @p y are not NaNs and @p x is
 *   greater than @p y, @p fmaxl() shall return @p x.
 *   @traced_from{SRQ_LIBM_MAXMIN_002}
 *   @traces_to{LLRQ_LIBM_FMAXL_FMAXL_03}
 * - @hlrid{HLRQ_LIBM_FMAXL_FMAXL_02}: If @p x and @p y are not NaNs and @p x is
 *   less than @p y, @p fmaxl() shall return @p y.
 *   @traced_from{SRQ_LIBM_MAXMIN_002}
 *   @traces_to{LLRQ_LIBM_FMAXL_FMAXL_04}
 * - @hlrid{HLRQ_LIBM_FMAXL_FMAXL_03}: If @p x is equal to @p y and they are not
 *   zeros of different signs, @p fmaxl() shall return @p x.
 *   @traced_from{SRQ_LIBM_MAXMIN_002}
 *   @traces_to{LLRQ_LIBM_FMAXL_FMAXL_05, LLRQ_LIBM_FMAXL_FMAXL_06}
 * - @hlrid{HLRQ_LIBM_FMAXL_FMAXL_04}: If @p x and @p y are zeros of different
 *   signs, @p fmaxl() shall return +0.
 *   @traced_from{SRQ_LIBM_MAXMIN_002}
 *   @traces_to{LLRQ_LIBM_FMAXL_FMAXL_05, LLRQ_LIBM_FMAXL_FMAXL_06}
 * - @hlrid{HLRQ_LIBM_FMAXL_FMAXL_05}: If @p x is a NaN and @p y is not,
 *   @p fmaxl() shall return @p y without raising an exception.
 *   @traced_from{SRQ_LIBM_MAXMIN_002}
 *   @traces_to{LLRQ_LIBM_FMAXL_FMAXL_01}
 * - @hlrid{HLRQ_LIBM_FMAXL_FMAXL_06}: If @p y is a NaN and @p x is not,
 *   @p fmaxl() shall return @p x without raising an exception.
 *   @traced_from{SRQ_LIBM_MAXMIN_002}
 *   @traces_to{LLRQ_LIBM_FMAXL_FMAXL_02}
 * - @hlrid{HLRQ_LIBM_FMAXL_FMAXL_07}: If @p x and @p y are NaNs, @p fmaxl()
 *   shall return a NaN without raising an exception.
 *   @traced_from{SRQ_LIBM_MAXMIN_002}
 *   @traces_to{LLRQ_LIBM_FMAXL_FMAXL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FMAXL_FMAXL_01}: If @p x is a NaN, @p fmaxl() shall return
 *   @p y.
 *   @traced_from{HLRQ_LIBM_FMAXL_FMAXL_05, HLRQ_LIBM_FMAXL_FMAXL_07}
 * - @llrid{LLRQ_LIBM_FMAXL_FMAXL_02}: If @p x is not a NaN and @p y is a NaN,
 *   @p fmaxl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_FMAXL_FMAXL_06}
 * - @llrid{LLRQ_LIBM_FMAXL_FMAXL_03}: If @p x and @p y are not NaNs and @p x is
 *   greater than @p y, @p fmaxl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_FMAXL_FMAXL_01}
 * - @llrid{LLRQ_LIBM_FMAXL_FMAXL_04}: If @p x and @p y are not NaNs and @p x is
 *   less than @p y, @p fmaxl() shall return @p y.
 *   @traced_from{HLRQ_LIBM_FMAXL_FMAXL_02}
 * - @llrid{LLRQ_LIBM_FMAXL_FMAXL_05}: If @p x and @p y are not NaNs, @p x is
 *   equal to @p y and the sign bit of @p x is set, @p fmaxl() shall return
 *   @p y.
 *   @traced_from{HLRQ_LIBM_FMAXL_FMAXL_03, HLRQ_LIBM_FMAXL_FMAXL_04}
 * - @llrid{LLRQ_LIBM_FMAXL_FMAXL_06}: If @p x and @p y are not NaNs, @p x is
 *   equal to @p y and the sign bit of @p x is clear, @p fmaxl() shall return
 *   @p x.
 *   @traced_from{HLRQ_LIBM_FMAXL_FMAXL_03, HLRQ_LIBM_FMAXL_FMAXL_04}
 *
 * @design
 * 1. If @p{isnan(x)} is not equal to @p 0: @llrref{LLRQ_LIBM_FMAXL_FMAXL_01}
 *    1. Set @p result to @p y.
 * 2. Otherwise, if @p{isnan(y)} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_FMAXL_FMAXL_02}
 *    1. Set @p result to @p x.
 * 3. Otherwise, if @p x is greater than @p y: @llrref{LLRQ_LIBM_FMAXL_FMAXL_03}
 *    1. Set @p result to @p x.
 * 4. Otherwise, if @p x is less than @p y: @llrref{LLRQ_LIBM_FMAXL_FMAXL_04}
 *    1. Set @p result to @p y.
 * 5. Otherwise, if @p{signbit(x)} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_FMAXL_FMAXL_05}
 *    1. Set @p result to @p y.
 * 6. Otherwise: @llrref{LLRQ_LIBM_FMAXL_FMAXL_06}
 *    1. Set @p result to @p x.
 * 7. Return @p result. @llrref{LLRQ_LIBM_FMAXL_FMAXL_01},
 *    @llrref{LLRQ_LIBM_FMAXL_FMAXL_02}, @llrref{LLRQ_LIBM_FMAXL_FMAXL_03},
 *    @llrref{LLRQ_LIBM_FMAXL_FMAXL_04}, @llrref{LLRQ_LIBM_FMAXL_FMAXL_05},
 *    @llrref{LLRQ_LIBM_FMAXL_FMAXL_06}
 *
 * @calls
 * - `__isnanl()`
 * - `__signbitl()`
 */
long double fmaxl(long double x, long double y)
{
    long double result;

    if (isnan(x) != 0) {
        result = y;
    } else if (isnan(y) != 0) {
        result = x;
    } else if (x > y) {
        result = x;
    } else if (x < y) {
        result = y;
    } else if (signbit(x) != 0) {
        result = y;
    } else {
        result = x;
    }
    return result;
}
