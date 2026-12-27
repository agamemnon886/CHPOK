/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2007 Steven G. Kargl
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
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_sinl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as sinl.c: the union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h;
 * the header of the argument reduction of the format (../ld80/e_rem_pio2l.h or
 * ../ld128/e_rem_pio2l.h) is not included: __ieee754_rem_pio2l() is a function
 * of libpok/libm/ld80/e_rem_pio2l.c and libpok/libm/ld128/e_rem_pio2l.c,
 * declared in math_private.h; ENTERI() and RETURNI(), which do nothing on
 * x86_64 and arm64, are left out (a plain return) and so is <ieeefp.h>, for
 * i386; the alias of the binary128 name (__weak_reference), which libpok
 * doesn't have, is left out; the file and the function have Doxygen headers,
 * with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces; if and else instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * sinl() of libm (FreeBSD msun).
 */

#include <float.h>
#include <math.h>

#include "fpmath.h"
#include "math_private.h"

/**
 * @funcname sinl
 *
 * @description
 * Computes the sine of x, an angle in radians (C standard), for a long double:
 * x is returned for zeros and subnormal numbers and a NaN for infinities and
 * NaNs; a magnitude below pi/4 is evaluated by __kernel_sinl() directly, with
 * the sign of x, and any other x is reduced by __ieee754_rem_pio2l() to a
 * remainder r of magnitude about pi/4 at most, a sum of two long doubles, and a
 * quadrant n: the sine of x is that of r, the cosine of r, or their negations,
 * for the last two bits of n.
 *
 * @params
 * @table
 * @row{x, long double, [in] The angle, in radians.}
 * @endtable
 *
 * @return The sine of x, x for zeros and subnormal numbers, or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{z, ieee_l2bits_t, @p x, then its magnitude, and their fields}
 * @row{e0, int, The quadrant of @p x: the result of @p{__ieee754_rem_pio2l()}}
 * @row{s, int, The sign bit of @p x}
 * @row{y, long double[2], The remainder of @p x divided by pi/2, the sum of
 *   @p{y[0]} and @p{y[1]}}
 * @row{hi, long double, @p{y[0]}, then the result}
 * @row{lo, long double, @p{y[1]}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SINL_SINL_01}: If @p x is finite, @p sinl() shall return
 *   the sine of @p x, an angle in radians, within 2 ulp of the exact value when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_SINL_SINL_01, LLRQ_LIBM_SINL_SINL_02,
 *     LLRQ_LIBM_SINL_SINL_04, LLRQ_LIBM_SINL_SINL_05, LLRQ_LIBM_SINL_SINL_06}
 * - @hlrid{HLRQ_LIBM_SINL_SINL_02}: If @p x is +0 or -0, @p sinl() shall return
 *   @p x.
 *   @traced_from{SRQ_LIBM_TRIG_006}
 *   @traces_to{LLRQ_LIBM_SINL_SINL_01, LLRQ_LIBM_SINL_SINL_02}
 * - @hlrid{HLRQ_LIBM_SINL_SINL_03}: If @p x is an infinity, @p sinl() shall
 *   return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_006}
 *   @traces_to{LLRQ_LIBM_SINL_SINL_01, LLRQ_LIBM_SINL_SINL_03}
 * - @hlrid{HLRQ_LIBM_SINL_SINL_04}: If @p x is a NaN, @p sinl() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_TRIG_006}
 *   @traces_to{LLRQ_LIBM_SINL_SINL_01, LLRQ_LIBM_SINL_SINL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SINL_SINL_01}: @p sinl() shall set @p{z.e} to @p x, @p s
 *   to @p{z.bits.sign} and @p{z.bits.sign} to 0.
 *   @traced_from{HLRQ_LIBM_SINL_SINL_01, HLRQ_LIBM_SINL_SINL_02,
 *     HLRQ_LIBM_SINL_SINL_03, HLRQ_LIBM_SINL_SINL_04}
 * - @llrid{LLRQ_LIBM_SINL_SINL_02}: If @p{z.bits.exp} is 0 (@p x is +0, -0 or
 *   subnormal), @p sinl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_SINL_SINL_01, HLRQ_LIBM_SINL_SINL_02}
 * - @llrid{LLRQ_LIBM_SINL_SINL_03}: If @p{z.bits.exp} is 32767 (@p x is an
 *   infinity or a NaN), @p sinl() shall return @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_SINL_SINL_03, HLRQ_LIBM_SINL_SINL_04}
 * - @llrid{LLRQ_LIBM_SINL_SINL_04}: If @p{z.bits.exp} is neither 0 nor 32767
 *   and @p{z.e} is less than @p{M_PI_4} and @p s is 0, @p sinl() shall call
 *   @p{__kernel_sinl()} once with @p{z.e}, 0 and 0 and return its result.
 *   @traced_from{HLRQ_LIBM_SINL_SINL_01}
 * - @llrid{LLRQ_LIBM_SINL_SINL_05}: If @p{z.bits.exp} is neither 0 nor 32767
 *   and @p{z.e} is less than @p{M_PI_4} and @p s is not 0, @p sinl() shall call
 *   @p{__kernel_sinl()} once with @p{z.e}, 0 and 0 and return its result
 *   negated.
 *   @traced_from{HLRQ_LIBM_SINL_SINL_01}
 * - @llrid{LLRQ_LIBM_SINL_SINL_06}: If @p{z.bits.exp} is neither 0 nor 32767
 *   and @p{z.e} is not less than @p{M_PI_4}, @p sinl() shall call
 *   @p{__ieee754_rem_pio2l()} once with @p x and @p y, set @p e0 to its result,
 *   @p hi to @p{y[0]} and @p lo to @p{y[1]}, set @p hi to the result of
 *   @p{__kernel_sinl()} called once with @p hi, @p lo and 1 if @p{e0 & 3} is 0,
 *   to that of @p{__kernel_cosl()} called once with @p hi and @p lo if it is 1,
 *   to the negated result of @p{__kernel_sinl()} if it is 2, and to the negated
 *   result of @p{__kernel_cosl()} if it is 3, and return @p hi.
 *   @traced_from{HLRQ_LIBM_SINL_SINL_01}
 *
 * @design
 * 1. Set @p{z.e} to @p x. @llrref{LLRQ_LIBM_SINL_SINL_01},
 *    @llrref{LLRQ_LIBM_SINL_SINL_02}, @llrref{LLRQ_LIBM_SINL_SINL_03},
 *    @llrref{LLRQ_LIBM_SINL_SINL_04}, @llrref{LLRQ_LIBM_SINL_SINL_05},
 *    @llrref{LLRQ_LIBM_SINL_SINL_06}
 * 2. Set @p s to @p{z.bits.sign}. @llrref{LLRQ_LIBM_SINL_SINL_01},
 *    @llrref{LLRQ_LIBM_SINL_SINL_02}, @llrref{LLRQ_LIBM_SINL_SINL_03},
 *    @llrref{LLRQ_LIBM_SINL_SINL_04}, @llrref{LLRQ_LIBM_SINL_SINL_05},
 *    @llrref{LLRQ_LIBM_SINL_SINL_06}
 * 3. Set @p{z.bits.sign} to @p 0. @llrref{LLRQ_LIBM_SINL_SINL_01},
 *    @llrref{LLRQ_LIBM_SINL_SINL_02}, @llrref{LLRQ_LIBM_SINL_SINL_03},
 *    @llrref{LLRQ_LIBM_SINL_SINL_04}, @llrref{LLRQ_LIBM_SINL_SINL_05},
 *    @llrref{LLRQ_LIBM_SINL_SINL_06}
 * 4. If @p{z.bits.exp} is equal to @p 0: @llrref{LLRQ_LIBM_SINL_SINL_02}
 *    1. Return @p{(x)}.
 * 5. If @p{z.bits.exp} is equal to @p 32767: @llrref{LLRQ_LIBM_SINL_SINL_03}
 *    1. Return @p{((x - x) / (x - x))}.
 * 6. If @p{z.e} is less than @p{M_PI_4}: @llrref{LLRQ_LIBM_SINL_SINL_04},
 *    @llrref{LLRQ_LIBM_SINL_SINL_05}
 *    1. Call @p{__kernel_sinl()} with the arguments @p{z.e}, @p 0 and @p 0, and
 *       store the result in @p hi.
 *    2. If @p s is not equal to @p 0: @llrref{LLRQ_LIBM_SINL_SINL_05}
 *       1. Return @p{-hi}.
 *    3. Otherwise: @llrref{LLRQ_LIBM_SINL_SINL_04}
 *       1. Return @p hi.
 * 7. Call @p{__ieee754_rem_pio2l()} with the arguments @p x and @p y, and store
 *    the result in @p e0. @llrref{LLRQ_LIBM_SINL_SINL_06}
 * 8. Set @p hi to @p{y[0]}. @llrref{LLRQ_LIBM_SINL_SINL_06}
 * 9. Set @p lo to @p{y[1]}. @llrref{LLRQ_LIBM_SINL_SINL_06}
 * 10. Depending on @p{e0 & 3}: @llrref{LLRQ_LIBM_SINL_SINL_06}
 *     1. Case @p 0:
 *        1. Call @p{__kernel_sinl()} with the arguments @p hi, @p lo and @p 1,
 *           and store the result in @p hi.
 *        2. Leave the switch.
 *     2. Case @p 1:
 *        1. Call @p{__kernel_cosl()} with the arguments @p hi and @p lo, and
 *           store the result in @p hi.
 *        2. Leave the switch.
 *     3. Case @p 2:
 *        1. Set @p hi to @p{- __kernel_sinl(hi, lo, 1)}.
 *        2. Leave the switch.
 *     4. Case @p 3:
 *        1. Set @p hi to @p{- __kernel_cosl(hi, lo)}.
 *        2. Leave the switch.
 * 11. Return @p{(hi)}. @llrref{LLRQ_LIBM_SINL_SINL_06}
 *
 * @calls
 * - `__kernel_sinl()`
 * - `__ieee754_rem_pio2l()`
 * - `__kernel_cosl()`
 */
long double
sinl(long double x)
{
	ieee_l2bits_t z;
	int e0, s;
	long double y[2];
	long double hi, lo;

	z.e = x;
	s = z.bits.sign;
	z.bits.sign = 0;

	/* If x = +-0 or x is a subnormal number, then sin(x) = x */
	if (z.bits.exp == 0) {
		return (x);
	}

	/* If x = NaN or Inf, then sin(x) = NaN. */
	if (z.bits.exp == 32767) {
		return ((x - x) / (x - x));
	}

	/* Optimize the case where x is already within range. */
	if (z.e < M_PI_4) {
		hi = __kernel_sinl(z.e, 0, 0);
		if (s != 0) {
			return -hi;
		} else {
			return hi;
		}
	}

	e0 = __ieee754_rem_pio2l(x, y);
	hi = y[0];
	lo = y[1];

	switch (e0 & 3) {
	case 0:
	    hi = __kernel_sinl(hi, lo, 1);
	    break;
	case 1:
	    hi = __kernel_cosl(hi, lo);
	    break;
	case 2:
	    hi = - __kernel_sinl(hi, lo, 1);
	    break;
	case 3:
	    hi = - __kernel_cosl(hi, lo);
	    break;
	}

	return (hi);
}
