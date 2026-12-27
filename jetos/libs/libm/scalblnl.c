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
 * scalblnl() of libm: x multiplied by 2 raised to the power n,
 * for an exponent of type long.
 */

/**
 * @file
 * scalblnl() of libm.
 */

#include <math.h>
#include <stdint.h>

/**
 * @funcname scalblnl
 *
 * @description
 * Computes x multiplied by 2 raised to the power n (C standard), for an
 * exponent @p n of type @p{long}: it limits @p n to the range of @p{int32_t},
 * whose limits are beyond those that give an infinity or zero for any x, and
 * calls scalbnl().
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{n, long, [in] The power of 2.}
 * @endtable
 *
 * @return x multiplied by 2 raised to the power n.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k, int32_t, @p n limited to the range of @p{int32_t}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SCALBLNL_SCALBLNL_01}: If @p x is finite and not zero and
 *   the magnitude of @p x multiplied by 2 raised to the power @p n is not
 *   greater than the largest finite long double, @p scalblnl() shall return
 *   @p x multiplied by 2 raised to the power @p n, rounded to a long double in
 *   the current rounding direction.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBLNL_SCALBLNL_01, LLRQ_LIBM_SCALBLNL_SCALBLNL_02,
 *     LLRQ_LIBM_SCALBLNL_SCALBLNL_03}
 * - @hlrid{HLRQ_LIBM_SCALBLNL_SCALBLNL_02}: If @p x is +0 or -0, @p scalblnl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBLNL_SCALBLNL_01, LLRQ_LIBM_SCALBLNL_SCALBLNL_02,
 *     LLRQ_LIBM_SCALBLNL_SCALBLNL_03}
 * - @hlrid{HLRQ_LIBM_SCALBLNL_SCALBLNL_03}: If @p x is an infinity,
 *   @p scalblnl() shall return @p x.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBLNL_SCALBLNL_01, LLRQ_LIBM_SCALBLNL_SCALBLNL_02,
 *     LLRQ_LIBM_SCALBLNL_SCALBLNL_03}
 * - @hlrid{HLRQ_LIBM_SCALBLNL_SCALBLNL_04}: If @p x is a NaN, @p scalblnl()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBLNL_SCALBLNL_01, LLRQ_LIBM_SCALBLNL_SCALBLNL_02,
 *     LLRQ_LIBM_SCALBLNL_SCALBLNL_03}
 * - @hlrid{HLRQ_LIBM_SCALBLNL_SCALBLNL_05}: If @p x is finite and not zero and
 *   the magnitude of @p x multiplied by 2 raised to the power @p n is greater
 *   than the largest finite long double, @p scalblnl() shall return
 *   @p{HUGE_VALL} with the sign of @p x and raise @p{FE_OVERFLOW}, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBLNL_SCALBLNL_01, LLRQ_LIBM_SCALBLNL_SCALBLNL_02,
 *     LLRQ_LIBM_SCALBLNL_SCALBLNL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SCALBLNL_SCALBLNL_01}: If @p n is greater than
 *   @p{INT32_MAX}, @p scalblnl() shall call @p scalbnl() once with @p x and
 *   @p{INT32_MAX} and return its result.
 *   @traced_from{HLRQ_LIBM_SCALBLNL_SCALBLNL_01,
 *     HLRQ_LIBM_SCALBLNL_SCALBLNL_02, HLRQ_LIBM_SCALBLNL_SCALBLNL_03,
 *     HLRQ_LIBM_SCALBLNL_SCALBLNL_04, HLRQ_LIBM_SCALBLNL_SCALBLNL_05}
 * - @llrid{LLRQ_LIBM_SCALBLNL_SCALBLNL_02}: If @p n is less than @p{INT32_MIN},
 *   @p scalblnl() shall call @p scalbnl() once with @p x and @p{INT32_MIN} and
 *   return its result.
 *   @traced_from{HLRQ_LIBM_SCALBLNL_SCALBLNL_01,
 *     HLRQ_LIBM_SCALBLNL_SCALBLNL_02, HLRQ_LIBM_SCALBLNL_SCALBLNL_03,
 *     HLRQ_LIBM_SCALBLNL_SCALBLNL_04, HLRQ_LIBM_SCALBLNL_SCALBLNL_05}
 * - @llrid{LLRQ_LIBM_SCALBLNL_SCALBLNL_03}: If @p n is at least @p{INT32_MIN}
 *   and not greater than @p{INT32_MAX}, @p scalblnl() shall call @p scalbnl()
 *   once with @p x and @p n converted to @p{int32_t} and return its result.
 *   @traced_from{HLRQ_LIBM_SCALBLNL_SCALBLNL_01,
 *     HLRQ_LIBM_SCALBLNL_SCALBLNL_02, HLRQ_LIBM_SCALBLNL_SCALBLNL_03,
 *     HLRQ_LIBM_SCALBLNL_SCALBLNL_04, HLRQ_LIBM_SCALBLNL_SCALBLNL_05}
 *
 * @design
 * 1. If @p n is greater than @p{INT32_MAX}:
 *    @llrref{LLRQ_LIBM_SCALBLNL_SCALBLNL_01}
 *    1. Set @p k to @p{INT32_MAX}.
 * 2. Otherwise, if @p n is less than @p{INT32_MIN}:
 *    @llrref{LLRQ_LIBM_SCALBLNL_SCALBLNL_02}
 *    1. Set @p k to @p{INT32_MIN}.
 * 3. Otherwise: @llrref{LLRQ_LIBM_SCALBLNL_SCALBLNL_03}
 *    1. Set @p k to @p{(int32_t) n}.
 * 4. Call @p scalbnl() with the arguments @p x and @p k, and return its result.
 *    @llrref{LLRQ_LIBM_SCALBLNL_SCALBLNL_01},
 *    @llrref{LLRQ_LIBM_SCALBLNL_SCALBLNL_02},
 *    @llrref{LLRQ_LIBM_SCALBLNL_SCALBLNL_03}
 *
 * @calls
 * - scalbnl()
 */
long double scalblnl(long double x, long n)
{
    int32_t k;

    if (n > INT32_MAX) {
        k = INT32_MAX;
    } else if (n < INT32_MIN) {
        k = INT32_MIN;
    } else {
        k = (int32_t) n;
    }
    return scalbnl(x, k);
}
