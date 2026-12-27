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
 * Modified by Kirill Brazhnikov, 2026-12-18: a zero result gets the sign of x,
 * as in FreeBSD's lib/msun/src/e_remainder.c (main, 2813ca7d2514) (in the
 * downward rounding direction x-p gave -0, whose sign the sign of x then
 * inverted); high and low level requirements of __ieee754_remainder().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_remainder.c 5.1 93/09/24 */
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
 * @p{__ieee754_remainder()} of libm (fdlibm, from Sun Microsystems).
 */

/* __ieee754_remainder(x,p)
 * Return :
 * 	returns  x REM p  =  x - [x/p]*p as if in infinite
 * 	precise arithmetic, where [x/p] is the (infinite bit)
 *	integer nearest x/p (in half way case choose the even one).
 * Method :
 *	Based on fmod() return x-[x/p]chopped*p exactlp.
 */

#include <math.h>
#include "math_private.h"

static const double zero = 0.0;


/**
 * @funcname __ieee754_remainder
 *
 * @description
 * Computes the IEEE remainder of x/y: the IEEE 754 core of remainder().
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{p, double, [in] The divisor.}
 * @endtable
 *
 * @return The remainder of x divided by p, the quotient rounded to the nearest
 * integral value.
 *
 * @globals
 * @table
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hp, int32_t, The high word of p}
 * @row{hx, int32_t, The high word of x}
 * @row{lp, uint32_t, The low word of p}
 * @row{lx, uint32_t, The low word of x}
 * @row{p_half, double, A temporary of the computation}
 * @row{sx, uint32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01}: If @p x is finite and
 *   not zero and @p p is finite and not zero, @p{__ieee754_remainder()} shall
 *   return @p x minus @p n times @p p, exactly, with @p n the integral value
 *   nearest to the quotient of @p x by @p p, the even one if two are as near.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_06,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_07,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_08,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_09,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_10,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 * - @hlrid{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02}: If @p x is +0 or -0
 *   and @p p is neither zero nor a NaN, @p{__ieee754_remainder()} shall return
 *   @p x.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 * - @hlrid{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03}: If @p x is finite and
 *   @p p is an infinity, @p{__ieee754_remainder()} shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_08,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 * - @hlrid{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04}: If @p x is an
 *   infinity or @p p is +0 or -0, and neither is a NaN,
 *   @p{__ieee754_remainder()} shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02}
 * - @hlrid{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05}: If @p x or @p p is a
 *   NaN, @p{__ieee754_remainder()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01,
 *     LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01}: If @p hp and @p lp,
 *   the high word of @p p without its sign bit and its low word, are 0 (@p p is
 *   zero), @p{__ieee754_remainder()} shall return @p{(x * p) / (x * p)}.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04,
 *     HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02}: If @p p is not zero
 *   and either @p hx, the high word of @p x without its sign bit, is at least
 *   @p{0x7ff00000} (@p x is an infinity or a NaN) or @p hp is at least
 *   @p{0x7ff00000} and @p{((hp - 0x7ff00000) | lp)} is not 0 (@p p is a NaN),
 *   @p{__ieee754_remainder()} shall return @p{(x * p) / (x * p)}.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04,
 *     HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03}: If and only if @p x
 *   is finite, @p p is neither zero nor a NaN and @p hp is not greater than
 *   @p{0x7fdfffff}, @p{__ieee754_remainder()} shall call @p{__ieee754_fmod()}
 *   once with @p x and @p{p + p} and set @p x to its result.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01,
 *     HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02,
 *     HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04}: If @p x is finite and
 *   @p p is neither zero nor a NaN and @p{((hx - hp) | (lx - lp))} is 0 (the
 *   magnitudes of @p x and @p p are equal), @p{__ieee754_remainder()} shall
 *   return @p{zero * x}.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05}: If @p x is finite and
 *   @p p is neither zero nor a NaN and @p{((hx - hp) | (lx - lp))} is not 0,
 *   @p{__ieee754_remainder()} shall call @p fabs() once with @p x and once with
 *   @p p, and set @p x and @p p to their results.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01,
 *     HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02,
 *     HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_06}: If and only if @p x
 *   is finite, @p p is neither zero nor a NaN, @p{((hx - hp) | (lx - lp))} is
 *   not 0, @p hp is less than @p{0x00200000} and @p{x + x} is greater than
 *   @p p, @p{__ieee754_remainder()} shall subtract @p p from @p x.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_07}: If and only if @p x
 *   is finite, @p p is neither zero nor a NaN, @p{((hx - hp) | (lx - lp))} is
 *   not 0, @p hp is less than @p{0x00200000}, @p{x + x} is greater than @p p
 *   and then the new @p{x + x} is at least @p p, @p{__ieee754_remainder()}
 *   shall subtract @p p from @p x a second time.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_08}: If @p x is finite and
 *   @p p is neither zero nor a NaN, @p{((hx - hp) | (lx - lp))} is not 0 and
 *   @p hp is at least @p{0x00200000}, @p{__ieee754_remainder()} shall set
 *   @p p_half to @p{0.5 * p}.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01,
 *     HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_09}: If and only if @p x
 *   is finite, @p p is neither zero nor a NaN, @p{((hx - hp) | (lx - lp))} is
 *   not 0, @p hp is at least @p{0x00200000} and @p x is greater than @p p_half,
 *   @p{__ieee754_remainder()} shall subtract @p p from @p x.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_10}: If and only if @p x
 *   is finite, @p p is neither zero nor a NaN, @p{((hx - hp) | (lx - lp))} is
 *   not 0, @p hp is at least @p{0x00200000}, @p x is greater than @p p_half and
 *   then the new @p x is at least @p p_half, @p{__ieee754_remainder()} shall
 *   subtract @p p from @p x a second time.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11}: If and only if @p x
 *   is finite, @p p is neither zero nor a NaN, @p{((hx - hp) | (lx - lp))} is
 *   not 0 and the new @p x is zero, @p{__ieee754_remainder()} shall set @p hx,
 *   the high word of @p x, to 0.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01}
 * - @llrid{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}: If @p x is finite and
 *   @p p is neither zero nor a NaN and @p{((hx - hp) | (lx - lp))} is not 0,
 *   @p{__ieee754_remainder()} shall set the high word of @p x to @p hx with its
 *   sign bit toggled by @p sx, the sign bit of the high word of the argument
 *   @p x, and return @p x.
 *   @traced_from{HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01,
 *     HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02,
 *     HLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_06},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_07},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_08},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_09},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_10},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p hp, @p lp and @p p.
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_06},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_07},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_08},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_09},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_10},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 * 3. Set @p sx to @p{hx & 0x80000000}.
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11}
 * 4. Keep only the bits @p{0x7fffffff} of @p hp.
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_06},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_07},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_08},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_09},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_10},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 * 5. Keep only the bits @p{0x7fffffff} of @p hx.
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_06},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_07},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_08},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_09},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_10},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11},
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 * 6. If @p{(hp | lp)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_01}
 *    1. Return @p{(x * p) / (x * p)}.
 * 7. If @p hx is greater than or equal to @p{0x7ff00000} or (@p hp is greater
 *    than or equal to @p{0x7ff00000} and @p{((hp - 0x7ff00000) | lp)} is not
 *    equal to @p 0): @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_02}
 *    1. Return @p{(x * p) / (x * p)}.
 * 8. If @p hp is less than or equal to @p{0x7fdfffff}:
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_03}
 *    1. Call @p{__ieee754_fmod()} with the arguments @p x and @p{p + p}, and
 *       store the result in @p x.
 * 9. If @p{((hx - hp) | (lx - lp))} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_04}
 *    1. Return @p{zero * x}.
 * 10. Call @p fabs() with the argument @p x, and store the result in @p x.
 *     @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05}
 * 11. Call @p fabs() with the argument @p p, and store the result in @p p.
 *     @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_05}
 * 12. If @p hp is less than @p{0x00200000}:
 *     @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_06},
 *     @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_07}
 *     1. If @p{x + x} is greater than @p{p}:
 *        @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_06},
 *        @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_07}
 *        1. Subtract @p p from @p x.
 *           @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_06}
 *        2. If @p{x + x} is greater than or equal to @p{p}:
 *           @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_07}
 *           1. Subtract @p p from @p x.
 * 13. Otherwise: @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_08},
 *     @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_09},
 *     @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_10}
 *     1. Set @p p_half to @p{0.5 * p}.
 *        @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_08}
 *     2. If @p x is greater than @p{p_half}:
 *        @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_09},
 *        @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_10}
 *        1. Subtract @p p from @p x.
 *           @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_09}
 *        2. If @p x is greater than or equal to @p{p_half}:
 *           @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_10}
 *           1. Subtract @p p from @p x.
 * 14. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and
 *     @p x. @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11},
 *     @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 * 15. If @p{((hx & 0x7fffffff) | lx)} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11}
 *     1. Set @p hx to @p 0.
 *        @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_11}
 * 16. Use the macro @p SET_HIGH_WORD() with the arguments @p x and @p{hx ^ sx}.
 *     @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 * 17. Return @p x. @llrref{LLRQ_LIBM_E_REMAINDER___IEEE754_REMAINDER_12}
 *
 * @calls
 * - `__ieee754_fmod()`
 * - fabs()
 */
double
__ieee754_remainder(double x, double p)
{
	int32_t hx,hp;
	uint32_t sx,lx,lp;
	double p_half;

	EXTRACT_WORDS(hx,lx,x);
	EXTRACT_WORDS(hp,lp,p);
	sx = hx & 0x80000000;
	hp &= 0x7fffffff;
	hx &= 0x7fffffff;

    /* purge off exception values */
	if((hp | lp) == 0) {
	    return (x * p) / (x * p); 	/* p = 0 */
	}
	if((hx >= 0x7ff00000) || /* x not finite */
	  ((hp >= 0x7ff00000) && /* p is NaN */
	  (((hp - 0x7ff00000) | lp) != 0))) {
	    return (x * p) / (x * p);
	}


	if (hp <= 0x7fdfffff) {
	    x = __ieee754_fmod(x,p + p);	/* now x < 2p */
	}
	if (((hx - hp) | (lx - lp)) == 0) {
	    return zero * x;
	}
	x = fabs(x);
	p = fabs(p);
	if (hp < 0x00200000) {
	    if(x + x > p) {
		x -= p;
		if(x + x >= p) {
		    x -= p;
		}
	    }
	} else {
	    p_half = 0.5 * p;
	    if(x > p_half) {
		x -= p;
		if(x >= p_half) {
		    x -= p;
		}
	    }
	}
	EXTRACT_WORDS(hx,lx,x);
	if (((hx & 0x7fffffff) | lx) == 0) {
	    hx = 0;
	}
	SET_HIGH_WORD(x,hx ^ sx);
	return x;
}
