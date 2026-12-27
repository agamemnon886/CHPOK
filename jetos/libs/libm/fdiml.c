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
 * fdiml() of libm: the positive difference of x and y.
 */

/**
 * @file
 * fdiml() of libm.
 */

#include <math.h>

/**
 * @funcname fdiml
 *
 * @description
 * Computes the positive difference of x and y (C standard): x minus y if x is
 * greater than y, +0 if it is not, and a NaN if x or y is a NaN.
 *
 * @params
 * @table
 * @row{x, long double, [in] The first argument.}
 * @row{y, long double, [in] The second argument.}
 * @endtable
 *
 * @return The positive difference of x and y, or a NaN.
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
 * - @hlrid{HLRQ_LIBM_FDIML_FDIML_01}: If @p x and @p y are not NaNs, @p x is
 *   greater than @p y and @p x minus @p y is an infinity or its magnitude is
 *   not greater than the largest finite long double, @p fdiml() shall return
 *   @p x minus @p y, rounded to a long double in the current rounding
 *   direction.
 *   @traced_from{SRQ_LIBM_MAXMIN_001}
 *   @traces_to{LLRQ_LIBM_FDIML_FDIML_02}
 * - @hlrid{HLRQ_LIBM_FDIML_FDIML_02}: If @p x and @p y are not NaNs and @p x is
 *   not greater than @p y, @p fdiml() shall return +0.
 *   @traced_from{SRQ_LIBM_MAXMIN_001}
 *   @traces_to{LLRQ_LIBM_FDIML_FDIML_03}
 * - @hlrid{HLRQ_LIBM_FDIML_FDIML_03}: If @p x or @p y is a NaN, @p fdiml()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_MAXMIN_001}
 *   @traces_to{LLRQ_LIBM_FDIML_FDIML_01}
 * - @hlrid{HLRQ_LIBM_FDIML_FDIML_04}: If @p x and @p y are finite, @p x is
 *   greater than @p y and the magnitude of @p x minus @p y is greater than the
 *   largest finite long double, @p fdiml() shall return @p{HUGE_VALL} and raise
 *   @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_MAXMIN_001}
 *   @traces_to{LLRQ_LIBM_FDIML_FDIML_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FDIML_FDIML_01}: If @p x or @p y is a NaN, @p fdiml()
 *   shall return @p{x + y}.
 *   @traced_from{HLRQ_LIBM_FDIML_FDIML_03}
 * - @llrid{LLRQ_LIBM_FDIML_FDIML_02}: If @p x and @p y are not NaNs and @p x is
 *   greater than @p y, @p fdiml() shall return @p{x - y}.
 *   @traced_from{HLRQ_LIBM_FDIML_FDIML_01, HLRQ_LIBM_FDIML_FDIML_04}
 * - @llrid{LLRQ_LIBM_FDIML_FDIML_03}: If @p x and @p y are not NaNs and @p x is
 *   not greater than @p y, @p fdiml() shall return @p{0.0L}.
 *   @traced_from{HLRQ_LIBM_FDIML_FDIML_02}
 *
 * @design
 * 1. If @p{isunordered(x, y)} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_FDIML_FDIML_01}
 *    1. Set @p result to @p{x + y}.
 * 2. Otherwise, if @p x is greater than @p y: @llrref{LLRQ_LIBM_FDIML_FDIML_02}
 *    1. Set @p result to @p{x - y}.
 * 3. Otherwise: @llrref{LLRQ_LIBM_FDIML_FDIML_03}
 *    1. Set @p result to @p{0.0L}.
 * 4. Return @p result. @llrref{LLRQ_LIBM_FDIML_FDIML_01},
 *    @llrref{LLRQ_LIBM_FDIML_FDIML_02}, @llrref{LLRQ_LIBM_FDIML_FDIML_03}
 *
 * @calls
 * None.
 */
long double fdiml(long double x, long double y)
{
    long double result;

    if (isunordered(x, y) != 0) {
        result = x + y;
    } else if (x > y) {
        result = x - y;
    } else {
        result = 0.0L;
    }
    return result;
}
