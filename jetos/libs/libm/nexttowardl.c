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
 * nexttowardl() of libm: the next long double after x in the
 * direction of y.
 */

/**
 * @file
 * nexttowardl() of libm.
 */

#include <math.h>

/**
 * @funcname nexttowardl
 *
 * @description
 * Computes the next long double after x in the direction of y (C standard). For
 * long double, the type of the direction of nexttoward() is the type of the
 * result, so it is nextafterl(): it calls it.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{y, long double, [in] The direction.}
 * @endtable
 *
 * @return The next long double after x in the direction of y, y if x is equal
 * to it, or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_01}: If @p x and @p y are not NaNs
 *   and not equal, and the next long double after @p x in the direction of @p y
 *   is finite and normal, @p nexttowardl() shall return that long double.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_01}
 * - @hlrid{HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_02}: If @p x is equal to @p y,
 *   @p nexttowardl() shall return @p y.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_01}
 * - @hlrid{HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_03}: If @p x or @p y is a NaN,
 *   @p nexttowardl() shall return a NaN.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_01}
 * - @hlrid{HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_04}: If @p x is finite and the
 *   next long double after @p x in the direction of @p y is an infinity,
 *   @p nexttowardl() shall return @p{HUGE_VALL} with the sign of @p x and raise
 *   @p{FE_OVERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_01}
 * - @hlrid{HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_05}: If @p x and @p y are not
 *   equal and the next long double after @p x in the direction of @p y is
 *   subnormal or zero, @p nexttowardl() shall return that long double and raise
 *   @p{FE_UNDERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_01}: @p nexttowardl() shall call
 *   @p nextafterl() once with @p x and @p y and return its result.
 *   @traced_from{HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_01,
 *     HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_02,
 *     HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_03,
 *     HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_04,
 *     HLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_05}
 *
 * @design
 * 1. Call @p nextafterl() with the arguments @p x and @p y, and return its
 *    result. @llrref{LLRQ_LIBM_NEXTTOWARDL_NEXTTOWARDL_01}
 *
 * @calls
 * - nextafterl()
 */
long double nexttowardl(long double x, long double y)
{
    return nextafterl(x, y);
}
