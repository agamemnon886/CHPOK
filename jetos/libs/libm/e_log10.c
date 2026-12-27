/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Fri Jan 30 14:41:34 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-09: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>; the
 * code is no longer under POK_NEEDS_LIBMATH, which is always defined (the
 * library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-17: ported from FreeBSD's
 * lib/msun/src/e_log10.c (main, 2813ca7d2514): __ieee754_log10() calls
 * __kernel_log1p() and adds its parts in extra precision, instead of
 * multiplying the natural logarithm by 1/ln(10) (the old code was up to 1.9 ulp
 * wrong); its Doxygen header and its high and low level requirements are
 * written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_log10.c 5.1 93/09/24 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

/**
 * @file
 * @p{__ieee754_log10()} of libm (FreeBSD msun, from fdlibm of Sun
 * Microsystems).
 */
/*
 * Return the base 10 logarithm of x.  See e_log.c and k_log.c for most
 * comments.
 *
 *    log10(x) = (f - 0.5*f*f + __kernel_log1p(f)) / ln10 + k * log10(2)
 * in not-quite-routine extra precision.
 */

#include "math_private.h"

static const double
two54 = 1.80143985094819840000e+16, /* 0x43500000, 0x00000000 */
ivln10hi = 4.34294481878168880939e-01, /* 0x3fdbcb7b, 0x15200000 */
ivln10lo = 2.50829467116452752298e-11, /* 0x3dbb9438, 0xca9aadd5 */
log10_2hi = 3.01029995663611771306e-01, /* 0x3FD34413, 0x509F6000 */
log10_2lo = 3.69423907715893078616e-13; /* 0x3D59FEF3, 0x11F12B36 */

static const double zero = 0.0;
static volatile double vzero = 0.0;

/**
 * @funcname __ieee754_log10
 *
 * @description
 * Computes the base 10 logarithm of x: the IEEE 754 core of log10().
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{two54, const double, 2 raised to the power 54, which makes a subnormal x
 *   normal}
 * @row{ivln10hi, const double, The high part of 1/ln(10)}
 * @row{ivln10lo, const double, The low part of 1/ln(10)}
 * @row{log10_2hi, const double, The high part of log10(2)}
 * @row{log10_2lo, const double, The low part of log10(2)}
 * @row{zero, const double, 0, for the NaN of a negative x}
 * @row{vzero, volatile double, 0, read at run time for the division by zero of
 *   log(0)}
 * @endtable
 *
 * @locals
 * @table
 * @row{f, double, x reduced to [sqrt(2)/2, sqrt(2)], minus 1}
 * @row{hfsq, double, Half the square of f}
 * @row{hi, double, The high part of f - hfsq}
 * @row{hx, int32_t, The high word of x}
 * @row{i, int32_t, The bit that tells whether x is halved}
 * @row{k, int32_t, The power of 2 taken out of x}
 * @row{lo, double, The low part of the logarithm of 1 + f}
 * @row{lx, uint32_t, The low word of x}
 * @row{r, double, The result of the kernel}
 * @row{val_hi, double, The high part of the result}
 * @row{val_lo, double, The low part of the result}
 * @row{w, double, The sum of the high parts}
 * @row{y, double, k as a double}
 * @row{y2, double, y times the high part of log10(2)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_01}: If @p x is positive and
 *   finite, @p{__ieee754_log10()} shall return the base-10 logarithm of @p x
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_008, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_03,
 *     LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * - @hlrid{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_02}: If @p x is 1,
 *   @p{__ieee754_log10()} shall return +0.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_05}
 * - @hlrid{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_03}: If @p x is +0 or -0,
 *   @p{__ieee754_log10()} shall return @p{-HUGE_VAL} and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_01}
 * - @hlrid{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_04}: If @p x is negative,
 *   -infinity included, @p{__ieee754_log10()} shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_02}
 * - @hlrid{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_05}: If @p x is +infinity,
 *   @p{__ieee754_log10()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_04}
 * - @hlrid{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}: If @p x is a NaN,
 *   @p{__ieee754_log10()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_02,
 *     LLRQ_LIBM_E_LOG10___IEEE754_LOG10_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_01}: If @p hx, the high word of
 *   @p x, is less than @p{0x00100000} and @p{((hx & 0x7fffffff) | lx)}, with
 *   @p lx the low word of @p x, is 0 (@p x is +0 or -0), @p{__ieee754_log10()}
 *   shall return @p{-two54 / vzero}.
 *   @traced_from{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_03}
 * - @llrid{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_02}: If @p hx, the high word of
 *   @p x, is less than 0 and @p{((hx & 0x7fffffff) | lx)} is not 0 (@p x is
 *   negative, -infinity or a NaN with its sign bit set), @p{__ieee754_log10()}
 *   shall return @p{(x - x) / zero}.
 *   @traced_from{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_04,
 *     HLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * - @llrid{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_03}: If @p hx, the high word of
 *   @p x, is at least 0 and less than @p{0x00100000} and
 *   @p{((hx & 0x7fffffff) | lx)} is not 0 (@p x is subnormal),
 *   @p{__ieee754_log10()} shall subtract 54 from @p k, multiply @p x by
 *   @p{two54} and set @p hx to the high word of the product.
 *   @traced_from{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_01}
 * - @llrid{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_04}: If @p hx, the high word of
 *   @p x,, after the scaling of a subnormal @p x, is at least @p{0x7ff00000}
 *   (@p x is +infinity or a NaN without its sign bit), @p{__ieee754_log10()}
 *   shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_05,
 *     HLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * - @llrid{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_05}: If @p hx is @p{0x3ff00000}
 *   and @p lx is 0 (@p x is 1), @p{__ieee754_log10()} shall return @p zero.
 *   @traced_from{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_02}
 * - @llrid{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}: If @p x is positive, finite
 *   and not 1, @p{__ieee754_log10()} shall add @p{(hx >> 20) - 1023} to @p k, 0
 *   before, keep only the bits @p{0x000fffff} of @p hx, set @p i to
 *   @p{(hx + 0x95f64) & 0x100000}, set the high word of @p x to
 *   @p{hx | (i ^ 0x3ff00000)}, add @p{(i >> 20)} to @p k, set @p y to @p k
 *   converted to a double, @p f to @p{x - 1.0} and @p hfsq to @p{0.5 * f * f},
 *   call @p{__kernel_log1p()} once with @p f, and set @p hi to @p{f - hfsq}
 *   with its low word 0 and @p lo to @p{(f - hi) - hfsq + r}, with @p r the
 *   result, set @p val_hi to @p{hi * ivln10hi}, @p y2 to @p{y * log10_2hi},
 *   @p val_lo to @p{y * log10_2lo + (lo + hi) * ivln10lo + lo * ivln10hi} and
 *   @p w to @p{y2 + val_hi}, add @p{(y2 - w) + val_hi} to @p val_lo, and return
 *   @p{val_lo + w}.
 *   @traced_from{HLRQ_LIBM_E_LOG10___IEEE754_LOG10_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_01},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_02},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_03},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_04},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_05},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 2. Set @p k to @p 0. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_01},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_02},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_03},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_04},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_05},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 3. If @p hx is less than @p{0x00100000}:
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_01},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_02},
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_03}
 *    1. If @p{((hx & 0x7fffffff) | lx)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_01}
 *       1. Return @p{-two54 / vzero}.
 *    2. If @p hx is less than @p 0:
 *       @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_02}
 *       1. Return @p{(x - x) / zero}.
 *    3. Subtract @p 54 from @p k. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_03}
 *    4. Multiply @p x by @p two54.
 *       @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_03}
 *    5. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *       @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_03}
 * 4. If @p hx is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_04}
 *    1. Return @p{x + x}.
 * 5. If @p hx is equal to @p{0x3ff00000} and @p lx is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_05}
 *    1. Return @p zero.
 * 6. Add @p{(hx >> 20) - 1023} to @p k.
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 7. Keep only the bits @p{0x000fffff} of @p hx.
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 8. Set @p i to @p{(hx + 0x95f64) & 0x100000}.
 *    @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 9. Use the macro @p SET_HIGH_WORD() with the arguments @p x and
 *    @p{hx | (i ^ 0x3ff00000)}. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 10. Add @p{(i >> 20)} to @p k. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 11. Set @p y to @p{(double)k}. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 12. Set @p f to @p{x - 1.0}. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 13. Set @p hfsq to @p{0.5 * f * f}.
 *     @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 14. Call @p{__kernel_log1p()} with the argument @p f, and store the result in
 *     @p r. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 15. Set @p hi to @p{f - hfsq}. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 16. Use the macro @p SET_LOW_WORD() with the arguments @p hi and @p 0.
 *     @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 17. Set @p lo to @p{(f - hi) - hfsq + r}.
 *     @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 18. Set @p val_hi to @p{hi * ivln10hi}.
 *     @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 19. Set @p y2 to @p{y * log10_2hi}.
 *     @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 20. Set @p val_lo to @p{y * log10_2lo + (lo + hi) * ivln10lo + lo *
 *     ivln10hi}. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 21. Set @p w to @p{y2 + val_hi}.
 *     @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 22. Add @p{(y2 - w) + val_hi} to @p val_lo.
 *     @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 23. Set @p val_hi to @p w. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 * 24. Return @p{val_lo + val_hi}. @llrref{LLRQ_LIBM_E_LOG10___IEEE754_LOG10_06}
 *
 * @calls
 * - `__kernel_log1p()`
 */
double
__ieee754_log10(double x)
{
	double f,hfsq,hi,lo,r,val_hi,val_lo,w,y,y2;
	int32_t i,k,hx;
	uint32_t lx;

	EXTRACT_WORDS(hx,lx,x);

	k = 0;
	if (hx < 0x00100000) {			/* x < 2**-1022  */
	    if (((hx & 0x7fffffff) | lx) == 0) {
		return -two54 / vzero;		/* log(+-0)=-inf */
	    }
	    if (hx < 0) {
		return (x - x) / zero;	/* log(-#) = NaN */
	    }
	    k -= 54; x *= two54; /* subnormal number, scale up x */
	    GET_HIGH_WORD(hx,x);
	}
	if (hx >= 0x7ff00000) {
	    return x + x;
	}
	if (hx == 0x3ff00000 && lx == 0) {
	    return zero;			/* log(1) = +0 */
	}
	k += (hx >> 20) - 1023;
	hx &= 0x000fffff;
	i = (hx + 0x95f64) & 0x100000;
	SET_HIGH_WORD(x,hx | (i ^ 0x3ff00000));	/* normalize x or x/2 */
	k += (i >> 20);
	y = (double)k;
	f = x - 1.0;
	hfsq = 0.5 * f * f;
	r = __kernel_log1p(f);

	/* See __ieee754_log2() for most details. */
	hi = f - hfsq;
	SET_LOW_WORD(hi,0);
	lo = (f - hi) - hfsq + r;
	val_hi = hi * ivln10hi;
	y2 = y * log10_2hi;
	val_lo = y * log10_2lo + (lo + hi) * ivln10lo + lo * ivln10hi;

	/*
	 * Extra precision in for adding y*log10_2hi is not strictly needed
	 * since there is no very large cancellation near x = sqrt(2) or
	 * x = 1/sqrt(2), but we do it anyway since it costs little on CPUs
	 * with some parallelism and it reduces the error for many args.
	 */
	w = y2 + val_hi;
	val_lo += (y2 - w) + val_hi;
	val_hi = w;

	return val_lo + val_hi;
}
