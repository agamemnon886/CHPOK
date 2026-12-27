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
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_exp() shifts the
 * exponent k as an unsigned number, (int32_t)((uint32_t)k<<20): it may be
 * negative, and a left shift of a negative number is undefined behaviour (the
 * sanitizer stopped there). The exponent k+1000 of a subnormal result is
 * shifted as an unsigned number too, as it is negative; high and low level
 * requirements of __ieee754_exp().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_exp.c 5.1 93/09/24 */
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
 * @p{__ieee754_exp()} of libm (fdlibm, from Sun Microsystems).
 */
/* __ieee754_exp(x)
 * Returns the exponential of x.
 *
 * Method
 *   1. Argument reduction:
 *      Reduce x to an r so that |r| <= 0.5*ln2 ~ 0.34658.
 *	Given x, find r and integer k such that
 *
 *               x = k*ln2 + r,  |r| <= 0.5*ln2.
 *
 *      Here r will be represented as r = hi-lo for better
 *	accuracy.
 *
 *   2. Approximation of exp(r) by a special rational function on
 *	the interval [0,0.34658]:
 *	Write
 *	    R(r**2) = r*(exp(r)+1)/(exp(r)-1) = 2 + r*r/6 - r**4/360 + ...
 *      We use a special Reme algorithm on [0,0.34658] to generate
 * 	a polynomial of degree 5 to approximate R. The maximum error
 *	of this polynomial approximation is bounded by 2**-59. In
 *	other words,
 *	    R(z) ~ 2.0 + P1*z + P2*z**2 + P3*z**3 + P4*z**4 + P5*z**5
 *  	(where z=r*r, and the values of P1 to P5 are listed below)
 *	and
 *	    |                  5          |     -59
 *	    | 2.0+P1*z+...+P5*z   -  R(z) | <= 2
 *	    |                             |
 *	The computation of exp(r) thus becomes
 *                             2*r
 *		exp(r) = 1 + -------
 *		              R - r
 *                                 r*R1(r)
 *		       = 1 + r + ----------- (for better accuracy)
 *		                  2 - R1(r)
 *	where
 *			         2       4             10
 *		R1(r) = r - (P1*r  + P2*r  + ... + P5*r   ).
 *
 *   3. Scale back to obtain exp(x):
 *	From step 1, we have
 *	   exp(x) = 2^k * exp(r)
 *
 * Special cases:
 *	exp(INF) is INF, exp(NaN) is NaN;
 *	exp(-INF) is 0, and
 *	for finite argument, only exp(0)=1 is exact.
 *
 * Accuracy:
 *	according to an error analysis, the error is always less than
 *	1 ulp (unit in the last place).
 *
 * Misc. info.
 *	For IEEE double
 *	    if x >  7.09782712893383973096e+02 then exp(x) overflow
 *	    if x < -7.45133219101941108420e+02 then exp(x) underflow
 *
 * Constants:
 * The hexadecimal values are the intended ones for the following
 * constants. The decimal values may be used, provided that the
 * compiler will convert from decimal to binary accurately enough
 * to produce the hexadecimal values shown.
 */

#include "math_private.h"

static const double
one = 1.0,
halF[2] = {0.5,-0.5,},
huge = 1.0e+300,
twom1000 = 9.33263618503218878990e-302,     /* 2**-1000=0x01700000,0*/
o_threshold = 7.09782712893383973096e+02,  /* 0x40862E42, 0xFEFA39EF */
u_threshold = -7.45133219101941108420e+02,  /* 0xc0874910, 0xD52D3051 */
ln2HI[2] = { 6.93147180369123816490e-01,  /* 0x3fe62e42, 0xfee00000 */
	     -6.93147180369123816490e-01,},/* 0xbfe62e42, 0xfee00000 */
ln2LO[2] = { 1.90821492927058770002e-10,  /* 0x3dea39ef, 0x35793c76 */
	     -1.90821492927058770002e-10,},/* 0xbdea39ef, 0x35793c76 */
invln2 = 1.44269504088896338700e+00, /* 0x3ff71547, 0x652b82fe */
P1 = 1.66666666666666019037e-01, /* 0x3FC55555, 0x5555553E */
P2 = -2.77777777770155933842e-03, /* 0xBF66C16C, 0x16BEBD93 */
P3 = 6.61375632143793436117e-05, /* 0x3F11566A, 0xAF25DE2C */
P4 = -1.65339022054652515390e-06, /* 0xBEBBBD41, 0xC5D26BF1 */
P5 = 4.13813679705723846039e-08; /* 0x3E663769, 0x72BEA4D0 */


/**
 * @funcname __ieee754_exp
 *
 * @description
 * Computes e raised to the power x: the IEEE 754 core of exp().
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
 * @row{P1, const double, A constant of the algorithm}
 * @row{P2, const double, A constant of the algorithm}
 * @row{P3, const double, A constant of the algorithm}
 * @row{P4, const double, A constant of the algorithm}
 * @row{P5, const double, A constant of the algorithm}
 * @row{halF, const double[2], A constant of the algorithm}
 * @row{huge, const double, A constant of the algorithm}
 * @row{invln2, const double, A constant of the algorithm}
 * @row{ln2HI, const double[2], A constant of the algorithm}
 * @row{ln2LO, const double[2], A constant of the algorithm}
 * @row{o_threshold, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{twom1000, const double, A constant of the algorithm}
 * @row{u_threshold, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, double, A temporary of the computation}
 * @row{hi, double, A temporary of the computation}
 * @row{hx, uint32_t, The high word of x}
 * @row{hy, uint32_t, The high word of y}
 * @row{k, int32_t, A temporary of the computation}
 * @row{lo, double, A temporary of the computation}
 * @row{lx, uint32_t, The low word of x}
 * @row{t, double, A temporary of the computation}
 * @row{xsb, int32_t, A temporary of the computation}
 * @row{y, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_EXP___IEEE754_EXP_01}: If @p x is finite and e raised to
 *   the power @p x is not greater than the largest finite double,
 *   @p{__ieee754_exp()} shall return e raised to the power @p x within 2 ulp of
 *   the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_EXP___IEEE754_EXP_05,
 *     LLRQ_LIBM_E_EXP___IEEE754_EXP_06, LLRQ_LIBM_E_EXP___IEEE754_EXP_07,
 *     LLRQ_LIBM_E_EXP___IEEE754_EXP_08, LLRQ_LIBM_E_EXP___IEEE754_EXP_09,
 *     LLRQ_LIBM_E_EXP___IEEE754_EXP_10, LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 * - @hlrid{HLRQ_LIBM_E_EXP___IEEE754_EXP_02}: If @p x is +0 or -0,
 *   @p{__ieee754_exp()} shall return 1.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_E_EXP___IEEE754_EXP_06}
 * - @hlrid{HLRQ_LIBM_E_EXP___IEEE754_EXP_03}: If @p x is +infinity,
 *   @p{__ieee754_exp()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_E_EXP___IEEE754_EXP_02}
 * - @hlrid{HLRQ_LIBM_E_EXP___IEEE754_EXP_04}: If @p x is -infinity,
 *   @p{__ieee754_exp()} shall return +0.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_E_EXP___IEEE754_EXP_03}
 * - @hlrid{HLRQ_LIBM_E_EXP___IEEE754_EXP_05}: If @p x is a NaN,
 *   @p{__ieee754_exp()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_E_EXP___IEEE754_EXP_01}
 * - @hlrid{HLRQ_LIBM_E_EXP___IEEE754_EXP_06}: If @p x is finite and e raised to
 *   the power @p x is greater than the largest finite double,
 *   @p{__ieee754_exp()} shall return @p{HUGE_VAL} and raise @p{FE_OVERFLOW},
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_E_EXP___IEEE754_EXP_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_01}: If @p hx, the high word of @p x
 *   without its sign bit, is at least @p{0x7ff00000} and @p{((hx & 0xfffff) |
 *   lx)}, with @p lx the low word of @p x, is not 0 (@p x is a NaN),
 *   @p{__ieee754_exp()} shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_05}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_02}: If @p hx is at least
 *   @p{0x7ff00000}, @p{((hx & 0xfffff) | lx)} is 0 and @p xsb, the sign bit of
 *   @p x, is 0 (@p x is +infinity), @p{__ieee754_exp()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_03}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_03}: If @p hx is at least
 *   @p{0x7ff00000}, @p{((hx & 0xfffff) | lx)} is 0 and @p xsb, the sign bit of
 *   @p x, is 1 (@p x is -infinity), @p{__ieee754_exp()} shall return @p{0.0}.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_04}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_04}: If @p hx, the high word of @p x
 *   without its sign bit, is at least @p{0x40862E42}, @p x is finite and @p x
 *   is greater than @p{o_threshold}, @p{__ieee754_exp()} shall return
 *   @p{huge * huge}.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_06}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_05}: If @p hx, the high word of @p x
 *   without its sign bit, is at least @p{0x40862E42}, @p x is finite and @p x
 *   is less than @p{u_threshold}, @p{__ieee754_exp()} shall return
 *   @p{twom1000 * twom1000}.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_01}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_06}: If @p hx, the high word of @p x
 *   without its sign bit, is less than @p{0x3e300000} and @p{huge + x} is
 *   greater than @p{one}, @p{__ieee754_exp()} shall return @p{one + x}.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_01,
 *     HLRQ_LIBM_E_EXP___IEEE754_EXP_02}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_07}: If @p hx, the high word of @p x
 *   without its sign bit, is at least @p{0x3e300000} and not greater than
 *   @p{0x3fd62e42}, @p{__ieee754_exp()} shall return @p{one - ((x * c) / (c -
 *   2.0) - x)}, with @p t @p{x * x} and @p c @p{x - t * (P1 + t * (P2 + t *
 *   (P3 + t * (P4 + t * P5))))}.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_01}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_08}: If @p hx, the high word of @p x
 *   without its sign bit, is greater than @p{0x3fd62e42} and less than
 *   @p{0x3FF0A2B2}, @p{__ieee754_exp()} shall set @p hi to @p{x - ln2HI[xsb]},
 *   @p lo to @p{ln2LO[xsb]}, @p k to @p{1 - xsb - xsb} and @p x to @p{hi - lo},
 *   with @p xsb the sign bit of @p x.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_01}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_09}: If @p hx, the high word of @p x
 *   without its sign bit, is at least @p{0x3FF0A2B2} and @p x is finite, not
 *   greater than @p{o_threshold} and not less than @p{u_threshold},
 *   @p{__ieee754_exp()} shall set @p k to @p{invln2 * x + halF[xsb]} converted
 *   to an integer, @p hi to @p{x - t * ln2HI[0]}, @p lo to @p{t * ln2LO[0]} and
 *   @p x to @p{hi - lo}, with @p t @p k converted to a double and @p xsb the
 *   sign bit of @p x.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_01}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_10}: If @p hx, the high word of @p x
 *   without its sign bit, is greater than @p{0x3fd62e42}, @p x is finite, not
 *   greater than @p{o_threshold} and not less than @p{u_threshold}, and @p k is
 *   at least @p -1021, @p{__ieee754_exp()} shall set @p y to
 *   @p{one - ((lo - (x * c) / (2.0 - c)) - hi)}, with @p t @p{x * x} and @p c
 *   @p{x - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))))} of the reduced
 *   @p x, add @p{(int32_t)((uint32_t)k << 20)} to the high word of @p y and
 *   return @p y.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_01}
 * - @llrid{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}: If @p hx, the high word of @p x
 *   without its sign bit, is greater than @p{0x3fd62e42}, @p x is finite, not
 *   greater than @p{o_threshold} and not less than @p{u_threshold}, and @p k is
 *   less than @p -1021, @p{__ieee754_exp()} shall set @p y to
 *   @p{one - ((lo - (x * c) / (2.0 - c)) - hi)}, with @p t @p{x * x} and @p c
 *   @p{x - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))))} of the reduced
 *   @p x, add @p{(int32_t)((uint32_t)(k + 1000) << 20)} to the high word of
 *   @p y and return @p{y * twom1000}.
 *   @traced_from{HLRQ_LIBM_E_EXP___IEEE754_EXP_01}
 *
 * @design
 * 1. Set @p hi to @p{lo = 0}. @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_01},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_02},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_03},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_04},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_05},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_06},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_07},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_08},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_09},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_10},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 * 2. Set @p k to @p 0. @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_01},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_02},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_03},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_04},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_05},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_06},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_07},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_08},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_09},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_10},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 * 3. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_01},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_02},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_03},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_04},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_05},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_06},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_07},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_08},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_09},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_10},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 * 4. Set @p xsb to @p{(hx >> 31) & 1}.
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_01},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_02},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_03},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_04},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_05},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_06},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_07},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_08},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_09},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_10},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 * 5. Keep only the bits @p{0x7fffffff} of @p hx.
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_01},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_02},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_03},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_04},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_05},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_06},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_07},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_08},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_09},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_10},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 * 6. If @p hx is greater than or equal to @p{0x40862E42}:
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_01},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_02},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_03},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_04},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_05}
 *    1. If @p hx is greater than or equal to @p{0x7ff00000}:
 *       @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_01},
 *       @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_02},
 *       @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_03}
 *       1. Use the macro @p GET_LOW_WORD() with the arguments @p lx and @p x.
 *       2. If @p{((hx & 0xfffff) | lx)} is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_01}
 *          1. Return @p{x + x}.
 *       3. Otherwise: @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_02},
 *          @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_03}
 *          1. If @p xsb is equal to @p 0:
 *             @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_02}
 *             1. Return @p x.
 *          2. Otherwise: @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_03}
 *             1. Return @p{0.0}.
 *    2. If @p x is greater than @p{o_threshold}:
 *       @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_04}
 *       1. Return @p{huge * huge}.
 *    3. If @p x is less than @p{u_threshold}:
 *       @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_05}
 *       1. Return @p{twom1000 * twom1000}.
 * 7. If @p hx is greater than @p{0x3fd62e42}:
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_08},
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_09}
 *    1. If @p hx is less than @p{0x3FF0A2B2}:
 *       @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_08}
 *       1. Set @p hi to @p{x - ln2HI[xsb]}.
 *       2. Set @p lo to @p{ln2LO[xsb]}.
 *       3. Set @p k to @p{1 - xsb - xsb}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_09}
 *       1. Set @p k to @p{invln2 * x + halF[xsb]}.
 *       2. Set @p t to @p k.
 *       3. Set @p hi to @p{x - t * ln2HI[0]}.
 *       4. Set @p lo to @p{t * ln2LO[0]}.
 *    3. Set @p x to @p{hi - lo}. @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_08},
 *       @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_09}
 * 8. Otherwise, if @p hx is less than @p{0x3e300000}:
 *    @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_06}
 *    1. If @p{huge + x} is greater than @p{one}:
 *       1. Return @p{one + x}.
 * 9. Otherwise: @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_07}
 *    1. Set @p k to @p 0.
 * 10. Set @p t to @p{x * x}. @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_07},
 *     @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_10},
 *     @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 * 11. Set @p c to @p{x - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))))}.
 *     @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_07},
 *     @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_10},
 *     @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 * 12. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_07}
 *     1. Return @p{one - ((x * c) / (c - 2.0) - x)}.
 * 13. Otherwise: @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_10},
 *     @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 *     1. Set @p y to @p{one - ((lo - (x * c) / (2.0 - c)) - hi)}.
 * 14. If @p k is greater than or equal to @p -1021:
 *     @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_10}
 *     1. Use the macro @p GET_HIGH_WORD() with the arguments @p hy and @p y.
 *     2. Use the macro @p SET_HIGH_WORD() with the arguments @p y and
 *        @p{hy + ((int32_t)((uint32_t)k << 20))}.
 *     3. Return @p y.
 * 15. Otherwise: @llrref{LLRQ_LIBM_E_EXP___IEEE754_EXP_11}
 *     1. Use the macro @p GET_HIGH_WORD() with the arguments @p hy and @p y.
 *     2. Use the macro @p SET_HIGH_WORD() with the arguments @p y and
 *        @p{hy + ((int32_t)((uint32_t)(k + 1000) << 20))}.
 *     3. Return @p{y * twom1000}.
 *
 * @calls
 * None.
 */
double
__ieee754_exp(double x)	/* default IEEE double exp */
{
	double y,hi,lo,c,t;
	int32_t k,xsb;
	uint32_t hx;

	hi = lo = 0;
	k = 0;
	GET_HIGH_WORD(hx,x);
	xsb = (hx >> 31) & 1;		/* sign bit of x */
	hx &= 0x7fffffff;		/* high word of |x| */

    /* filter out non-finite argument */
	if(hx >= 0x40862E42) {			/* if |x|>=709.78... */
            if(hx >= 0x7ff00000) {
	        uint32_t lx;
		GET_LOW_WORD(lx,x);
		if(((hx & 0xfffff) | lx) != 0) {
		    return x + x; 		/* NaN */
		} else {
		    if (xsb == 0) {	/* exp(+-inf)={inf,0} */
			return x;
		    } else {
			return 0.0;
		    }
		}
	    }
	    if(x > o_threshold) {
		return huge * huge; /* overflow */
	    }
	    if(x < u_threshold) {
		return twom1000 * twom1000; /* underflow */
	    }
	}

    /* argument reduction */
	if(hx > 0x3fd62e42) {		/* if  |x| > 0.5 ln2 */
	    if(hx < 0x3FF0A2B2) {	/* and |x| < 1.5 ln2 */
		hi = x - ln2HI[xsb]; lo = ln2LO[xsb]; k = 1 - xsb - xsb;
	    } else {
		k = invln2 * x + halF[xsb];
		t = k;
		hi = x - t * ln2HI[0];	/* t*ln2HI is exact here */
		lo = t * ln2LO[0];
	    }
	    x = hi - lo;
	}
	else if(hx < 0x3e300000)  {	/* when |x|<2**-28 */
	    if(huge + x > one) {
		return one + x;/* trigger inexact */
	    }
	}
	else {
	    k = 0;
	}

    /* x is now in primary range */
	t = x * x;
	c = x - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))));
	if(k == 0) {
	    return one - ((x * c) / (c - 2.0) - x);
	} else {
	    y = one - ((lo - (x * c) / (2.0 - c)) - hi);
	}
	if(k >= -1021) {
	    uint32_t hy;
	    GET_HIGH_WORD(hy,y);
	    /* add k to y's exponent */
	    SET_HIGH_WORD(y,hy + ((int32_t)((uint32_t)k << 20)));
	    return y;
	} else {
	    uint32_t hy;
	    GET_HIGH_WORD(hy,y);
	    /* add k to y's exponent */
	    SET_HIGH_WORD(y,hy + ((int32_t)((uint32_t)(k + 1000) << 20)));
	    return y * twom1000;
	}
}
