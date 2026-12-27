/*
 * from: FreeBSD: head/lib/msun/ld80/s_expl.c 251343
 * 2013-06-03 19:51:32Z kargl
 */

/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2009-2013 Steven G. Kargl
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice unmodified, this list of conditions, and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Optimized by Bruce D. Evans.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/ld80/k_expl.h (main, 2813ca7d2514) to libpok's mathematical library,
 * as k_hexpl.c: k_hexpl() and hexpl(), static inline functions of ld80/k_expl.h
 * and ld128/k_expl.h, the same in both, are __k_hexpl() and __hexpl() of this
 * file, shared by the long double formats and declared in math_private.h, for
 * sinhl(), coshl() and tanhl() (__k_expl() of each format is in
 * libpok/libm/ld80/expl.c and ld128/expl.c); BIAS is LDBL_EXP_BIAS of
 * math_private.h; fixed in __k_hexpl(): k - 1 is shifted as a uint32_t, which
 * gives the bits of the float 2 raised to the power k - 1 for every k, where
 * FreeBSD shifted a negative int for k up to 0 (an argument below about 0.69),
 * which C leaves undefined; the comment of ld128/k_expl.h on scalbnl() for
 * these functions is left out; the first line of the file, past 80 columns, is
 * on two lines; the file and the functions have Doxygen headers, with their
 * requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__k_hexpl()} and @p{__hexpl()} of libm (FreeBSD msun):
 * half the exponential, for the long double hyperbolic functions.
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

/**
 * @funcname __k_hexpl
 *
 * @description
 * Computes half the exponential of x as the sum hi + lo, for sinhl(), coshl()
 * and tanhl() at moderate arguments (up to 80): the result of __k_expl() times
 * 2 raised to the power k - 1, a float built from its bits.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{hip, long double *, [out] Where the upper part of the result goes.}
 * @row{lop, long double *, [out] Where the rest of the result goes.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{twopkm1, float, 2 raised to the power k - 1}
 * @row{k, int, The power of 2 of the result of @p{__k_expl()}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_HEXPL___K_HEXPL_01}: If @p x is in [0.5, 80],
 *   @p{__k_hexpl()} shall store at @p hip and @p lop two long doubles whose sum
 *   is half the exponential of @p x, within 1 ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004, SRQ_LIBM_HYP_005, SRQ_LIBM_HYP_006,
 *     SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_HEXPL___K_HEXPL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_HEXPL___K_HEXPL_01}: @p{__k_hexpl()} shall call
 *   @p{__k_expl()} once with @p x, @p hip, @p lop and @p{&k}, set @p twopkm1
 *   with @p{SET_FLOAT_WORD()} to the float whose bits are @p{0x3f800000 +
 *   ((uint32_t)(k - 1) << 23)} (2 raised to the power @p{k - 1}), and multiply
 *   the long doubles at @p hip and @p lop by @p twopkm1.
 *   @traced_from{HLRQ_LIBM_K_HEXPL___K_HEXPL_01}
 *
 * @design
 * 1. Call @p{__k_expl()} with the arguments @p x, @p hip, @p lop and @p{&k}.
 *    @llrref{LLRQ_LIBM_K_HEXPL___K_HEXPL_01}
 * 2. Use the macro @p SET_FLOAT_WORD() with the arguments @p twopkm1 and
 *    @p{0x3f800000 + ((uint32_t)(k - 1) << 23)}.
 *    @llrref{LLRQ_LIBM_K_HEXPL___K_HEXPL_01}
 * 3. Set @p{*hip} to @p{*hip * twopkm1}.
 *    @llrref{LLRQ_LIBM_K_HEXPL___K_HEXPL_01}
 * 4. Set @p{*lop} to @p{*lop * twopkm1}.
 *    @llrref{LLRQ_LIBM_K_HEXPL___K_HEXPL_01}
 *
 * @calls
 * - `__k_expl()`
 */
void
__k_hexpl(long double x, long double *hip, long double *lop)
{
	float twopkm1;
	int k;

	__k_expl(x, hip, lop, &k);
	SET_FLOAT_WORD(twopkm1, 0x3f800000 + ((uint32_t)(k - 1) << 23));
	*hip *= twopkm1;
	*lop *= twopkm1;
}


/**
 * @funcname __hexpl
 *
 * @description
 * Computes half the exponential of x, for sinhl() and coshl() at large
 * arguments (from 64 to o_threshold): the result of __k_expl() times 2 raised
 * to the power k - 1, as twice the power k - 2, a long double built from its
 * bits, so that the product overflows only when the result does.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return Half the exponential of x, or +infinity on overflow.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{hi, long double, The upper part of the result of @p{__k_expl()}}
 * @row{lo, long double, The rest of the result of @p{__k_expl()}}
 * @row{twopkm2, long double, 2 raised to the power k - 2}
 * @row{k, int, The power of 2 of the result of @p{__k_expl()}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_HEXPL___HEXPL_01}: If @p x is in [64, 11357.216796875]
 *   and half the exponential of @p x is not greater than the largest finite
 *   long double, @p{__hexpl()} shall return half the exponential of @p x,
 *   within 1 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004, SRQ_LIBM_HYP_005, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_HEXPL___HEXPL_01}
 * - @hlrid{HLRQ_LIBM_K_HEXPL___HEXPL_02}: If @p x is in [64, 11357.216796875]
 *   and half the exponential of @p x is greater than the largest finite long
 *   double, @p{__hexpl()} shall return +infinity and raise @p{FE_OVERFLOW},
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004, SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_K_HEXPL___HEXPL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_HEXPL___HEXPL_01}: @p{__hexpl()} shall set @p twopkm2 to
 *   1, call @p{__k_expl()} once with @p x, @p{&hi}, @p{&lo} and @p{&k}, set the
 *   bits of the sign and the exponent of @p twopkm2 to @p{LDBL_EXP_BIAS + k -
 *   2} with @p{SET_LDBL_EXPSIGN()}, and return @p{(lo + hi) * 2 * twopkm2}.
 *   @traced_from{HLRQ_LIBM_K_HEXPL___HEXPL_01, HLRQ_LIBM_K_HEXPL___HEXPL_02}
 *
 * @design
 * 1. Set @p twopkm2 to @p 1. @llrref{LLRQ_LIBM_K_HEXPL___HEXPL_01}
 * 2. Call @p{__k_expl()} with the arguments @p x, @p{&hi}, @p{&lo} and @p{&k}.
 *    @llrref{LLRQ_LIBM_K_HEXPL___HEXPL_01}
 * 3. Use the macro @p SET_LDBL_EXPSIGN() with the arguments @p twopkm2 and
 *    @p{LDBL_EXP_BIAS + k - 2}. @llrref{LLRQ_LIBM_K_HEXPL___HEXPL_01}
 * 4. Return @p{(lo + hi) * 2 * twopkm2}. @llrref{LLRQ_LIBM_K_HEXPL___HEXPL_01}
 *
 * @calls
 * - `__k_expl()`
 */
long double
__hexpl(long double x)
{
	long double hi, lo, twopkm2;
	int k;

	twopkm2 = 1;
	__k_expl(x, &hi, &lo, &k);
	SET_LDBL_EXPSIGN(twopkm2, LDBL_EXP_BIAS + k - 2);
	return (lo + hi) * 2 * twopkm2;
}

