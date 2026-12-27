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
 * Modified by Kirill Brazhnikov, 2026-12-24: the header names the functions
 * that the macros isless() and isgreater() call for a long double.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * nexttoward() of libm: the next double after x in the direction of a long
 * double y.
 */

/**
 * @file
 * nexttoward() of libm.
 */

#include <math.h>

/**
 * @funcname nexttoward
 *
 * @description
 * Computes the next double after x in the direction of y, a long double (C
 * standard): it compares x with y in long double, without an exception for a
 * NaN, and calls nextafter() toward the infinity of the direction, which gives
 * the next double and its exceptions.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, long double, [in] The direction.}
 * @endtable
 *
 * @return The next double after x in the direction of y, y if x is equal to it,
 * or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{lx, long double, @p x converted to a long double}
 * @row{result, double, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01}: If @p x and @p y are not NaNs
 *   and not equal, and the next double after @p x in the direction of @p y is
 *   finite and normal, @p nexttoward() shall return that double.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01,
 *     LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_02}
 * - @hlrid{HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_02}: If @p x is equal to @p y,
 *   @p nexttoward() shall return @p y converted to a double.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_03}
 * - @hlrid{HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_03}: If @p x or @p y is a NaN,
 *   @p nexttoward() shall return a NaN.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_04}
 * - @hlrid{HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_04}: If @p x is finite and the next
 *   double after @p x in the direction of @p y is an infinity, @p nexttoward()
 *   shall return @p{HUGE_VAL} with the sign of @p x and raise @p{FE_OVERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01,
 *     LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_02}
 * - @hlrid{HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_05}: If @p x and @p y are not equal
 *   and the next double after @p x in the direction of @p y is subnormal or
 *   zero, @p nexttoward() shall return that double and raise @p{FE_UNDERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01,
 *     LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01}: If @p x converted to a long
 *   double is less than @p y, @p nexttoward() shall call @p nextafter() once
 *   with @p x and @p{HUGE_VAL} and return its result.
 *   @traced_from{HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01,
 *     HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_04, HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_05}
 * - @llrid{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_02}: If @p x converted to a long
 *   double is greater than @p y, @p nexttoward() shall call @p nextafter() once
 *   with @p x and @p{-HUGE_VAL} and return its result.
 *   @traced_from{HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01,
 *     HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_04, HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_05}
 * - @llrid{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_03}: If @p x converted to a long
 *   double is equal to @p y, @p nexttoward() shall return @p y converted to a
 *   double.
 *   @traced_from{HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_02}
 * - @llrid{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_04}: If @p x or @p y is a NaN,
 *   @p nexttoward() shall return the sum of @p x converted to a long double and
 *   @p y, converted to a double.
 *   @traced_from{HLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_03}
 *
 * @design
 * 1. Set @p lx to @p{(long double) x}.
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01},
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_02},
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_03},
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_04}
 * 2. If @p{isless(lx, y)} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01}
 *    1. Call @p nextafter() with the arguments @p x and @p{HUGE_VAL}, and store
 *       the result in @p result.
 * 3. Otherwise, if @p{isgreater(lx, y)} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_02}
 *    1. Call @p nextafter() with the arguments @p x and @p{-HUGE_VAL}, and
 *       store the result in @p result.
 * 4. Otherwise, if @p lx is equal to @p y:
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_03}
 *    1. Set @p result to @p{(double) y}.
 * 5. Otherwise: @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_04}
 *    1. Set @p result to @p{(double) (lx + y)}.
 * 6. Return @p result. @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_01},
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_02},
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_03},
 *    @llrref{LLRQ_LIBM_NEXTTOWARD_NEXTTOWARD_04}
 *
 * @calls
 * - `__islessl()`
 * - nextafter()
 * - `__isgreaterl()`
 */
double nexttoward(double x, long double y)
{
    const long double lx = (long double) x;
    double result;

    if (isless(lx, y) != 0) {
        result = nextafter(x, HUGE_VAL);
    } else if (isgreater(lx, y) != 0) {
        result = nextafter(x, -HUGE_VAL);
    } else if (lx == y) {
        result = (double) y;
    } else {
        result = (double) (lx + y);
    }
    return result;
}
