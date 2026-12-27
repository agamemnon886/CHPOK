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
 * llroundl() of libm: x rounded to the nearest integral value
 * (a value halfway between two integral values rounded away from zero), as a
 * long long.
 */

/**
 * @file
 * llroundl() of libm.
 */

/*
 * MISRA C:2025 Rule 21.12 deviation: llroundl() raises the invalid exception
 * for a value that it can't convert, which only the functions of <fenv.h> can
 * do, as the C standard and POSIX.1-2024 ask.
 */
#include <math.h>
#include <fenv.h>
#include <limits.h>
#include "math_private.h"

/**
 * @funcname llroundl
 *
 * @description
 * Computes x rounded to the nearest integral value (a value halfway between two
 * integral values rounded away from zero), as a long long (C standard), or
 * @p{LLONG_MIN} with the invalid exception if that value is a NaN, an infinity
 * or outside the 64-bit range: it rounds with roundl() and converts the value
 * if it is in range.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return x rounded to an integral value, or @p{LLONG_MIN}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{r, long double, The rounded value}
 * @row{result, long long, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LLROUNDL_LLROUNDL_01}: If @p x is an integral value at
 *   least -2 raised to the power 63 and less than 2 raised to the power 63,
 *   @p llroundl() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_009}
 *   @traces_to{LLRQ_LIBM_LLROUNDL_LLROUNDL_01, LLRQ_LIBM_LLROUNDL_LLROUNDL_02}
 * - @hlrid{HLRQ_LIBM_LLROUNDL_LLROUNDL_02}: If @p x is finite and not an
 *   integral value and the integral value nearest to @p x (a value halfway
 *   between two integral values rounded away from zero) is at least -2 raised
 *   to the power 63 and less than 2 raised to the power 63, @p llroundl() shall
 *   return that integral value.
 *   @traced_from{SRQ_LIBM_NEAR_009}
 *   @traces_to{LLRQ_LIBM_LLROUNDL_LLROUNDL_01, LLRQ_LIBM_LLROUNDL_LLROUNDL_02}
 * - @hlrid{HLRQ_LIBM_LLROUNDL_LLROUNDL_03}: If @p x is a NaN or an infinity, or
 *   the integral value nearest to @p x (a value halfway between two integral
 *   values rounded away from zero) is less than -2 raised to the power 63 or at
 *   least 2 raised to the power 63, @p llroundl() shall return @p{LLONG_MIN}
 *   and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_009}
 *   @traces_to{LLRQ_LIBM_LLROUNDL_LLROUNDL_01, LLRQ_LIBM_LLROUNDL_LLROUNDL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LLROUNDL_LLROUNDL_01}: @p llroundl() shall call
 *   @p roundl() once with @p x and set @p r to its result.
 *   @traced_from{HLRQ_LIBM_LLROUNDL_LLROUNDL_01,
 *     HLRQ_LIBM_LLROUNDL_LLROUNDL_02, HLRQ_LIBM_LLROUNDL_LLROUNDL_03}
 * - @llrid{LLRQ_LIBM_LLROUNDL_LLROUNDL_02}: If @p r is at least
 *   @p{-LIBM_INT64_LIMIT} and less than @p{LIBM_INT64_LIMIT}, @p llroundl()
 *   shall return @p r converted to @p{long long}.
 *   @traced_from{HLRQ_LIBM_LLROUNDL_LLROUNDL_01,
 *     HLRQ_LIBM_LLROUNDL_LLROUNDL_02}
 * - @llrid{LLRQ_LIBM_LLROUNDL_LLROUNDL_03}: If @p r is less than
 *   @p{-LIBM_INT64_LIMIT}, at least @p{LIBM_INT64_LIMIT} or a NaN,
 *   @p llroundl() shall call @p feraiseexcept() once with @p{FE_INVALID} and
 *   return @p{LLONG_MIN}.
 *   @traced_from{HLRQ_LIBM_LLROUNDL_LLROUNDL_03}
 *
 * @design
 * 1. Call @p roundl() with the argument @p x, and store the result in @p r.
 *    @llrref{LLRQ_LIBM_LLROUNDL_LLROUNDL_01}
 * 2. Set @p result to @p{LLONG_MIN}. @llrref{LLRQ_LIBM_LLROUNDL_LLROUNDL_03}
 * 3. If @p r is greater than or equal to @p{-LIBM_INT64_LIMIT} and @p r is less
 *    than @p{LIBM_INT64_LIMIT}: @llrref{LLRQ_LIBM_LLROUNDL_LLROUNDL_02}
 *    1. Set @p result to @p{(long long) r}.
 * 4. Otherwise: @llrref{LLRQ_LIBM_LLROUNDL_LLROUNDL_03}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INVALID}, and discard
 *       the result.
 * 5. Return @p result. @llrref{LLRQ_LIBM_LLROUNDL_LLROUNDL_02},
 *    @llrref{LLRQ_LIBM_LLROUNDL_LLROUNDL_03}
 *
 * @calls
 * - roundl()
 * - feraiseexcept()
 */
long long llroundl(long double x)
{
    const long double r = roundl(x);
    long long result = LLONG_MIN;

    if ((r >= -LIBM_INT64_LIMIT) && (r < LIBM_INT64_LIMIT)) {
        result = (long long) r;
    } else {
        (void) feraiseexcept(FE_INVALID);
    }
    return result;
}
