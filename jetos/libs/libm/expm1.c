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
 * Modified by Kirill Brazhnikov, 2026-12-17: expm1() shifts the exponent k as
 * an unsigned number, (int32_t)((uint32_t)k<<20): it may be negative, and a
 * left shift of a negative number is undefined behaviour (the sanitizer stopped
 * there). High and low level requirements of expm1().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_expm1.c 5.1 93/09/24 */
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
 * expm1() of libm (fdlibm, from Sun Microsystems).
 */
/* expm1(x)
 * Returns exp(x)-1, the exponential of x minus 1.
 *
 * Method
 *   1. Argument reduction:
 *	Given x, find r and integer k such that
 *
 *               x = k*ln2 + r,  |r| <= 0.5*ln2 ~ 0.34658
 *
 *      Here a correction term c will be computed to compensate
 *	the error in r when rounded to a floating-point number.
 *
 *   2. Approximating expm1(r) by a special rational function on
 *	the interval [0,0.34658]:
 *	Since
 *	    r*(exp(r)+1)/(exp(r)-1) = 2+ r^2/6 - r^4/360 + ...
 *	we define R1(r*r) by
 *	    r*(exp(r)+1)/(exp(r)-1) = 2+ r^2/6 * R1(r*r)
 *	That is,
 *	    R1(r**2) = 6/r *((exp(r)+1)/(exp(r)-1) - 2/r)
 *		     = 6/r * ( 1 + 2.0*(1/(exp(r)-1) - 1/r))
 *		     = 1 - r^2/60 + r^4/2520 - r^6/100800 + ...
 *      We use a special Reme algorithm on [0,0.347] to generate
 * 	a polynomial of degree 5 in r*r to approximate R1. The
 *	maximum error of this polynomial approximation is bounded
 *	by 2**-61. In other words,
 *	    R1(z) ~ 1.0 + Q1*z + Q2*z**2 + Q3*z**3 + Q4*z**4 + Q5*z**5
 *	where 	Q1  =  -1.6666666666666567384E-2,
 * 		Q2  =   3.9682539681370365873E-4,
 * 		Q3  =  -9.9206344733435987357E-6,
 * 		Q4  =   2.5051361420808517002E-7,
 * 		Q5  =  -6.2843505682382617102E-9;
 *  	(where z=r*r, and the values of Q1 to Q5 are listed below)
 *	with error bounded by
 *	    |                  5           |     -61
 *	    | 1.0+Q1*z+...+Q5*z   -  R1(z) | <= 2
 *	    |                              |
 *
 *	expm1(r) = exp(r)-1 is then computed by the following
 * 	specific way which minimize the accumulation rounding error:
 *			       2     3
 *			      r     r    [ 3 - (R1 + R1*r/2)  ]
 *	      expm1(r) = r + --- + --- * [--------------------]
 *		              2     2    [ 6 - r*(3 - R1*r/2) ]
 *
 *	To compensate the error in the argument reduction, we use
 *		expm1(r+c) = expm1(r) + c + expm1(r)*c
 *			   ~ expm1(r) + c + r*c
 *	Thus c+r*c will be added in as the correction terms for
 *	expm1(r+c). Now rearrange the term to avoid optimization
 * 	screw up:
 *		        (      2                                    2 )
 *		        ({  ( r    [ R1 -  (3 - R1*r/2) ]  )  }    r  )
 *	 expm1(r+c)~r - ({r*(--- * [--------------------]-c)-c} - --- )
 *	                ({  ( 2    [ 6 - r*(3 - R1*r/2) ]  )  }    2  )
 *                      (                                             )
 *
 *		   = r - E
 *   3. Scale back to obtain expm1(x):
 *	From step 1, we have
 *	   expm1(x) = either 2^k*[expm1(r)+1] - 1
 *		    = or     2^k*[expm1(r) + (1-2^-k)]
 *   4. Implementation notes:
 *	(A). To save one multiplication, we scale the coefficient Qi
 *	     to Qi*2^i, and replace z by (x^2)/2.
 *	(B). To achieve maximum accuracy, we compute expm1(x) by
 *	  (i)   if x < -56*ln2, return -1.0, (raise inexact if x!=inf)
 *	  (ii)  if k=0, return r-E
 *	  (iii) if k=-1, return 0.5*(r-E)-0.5
 *        (iv)	if k=1 if r < -0.25, return 2*((r+0.5)- E)
 *	       	       else	     return  1.0+2.0*(r-E);
 *	  (v)   if (k<-2||k>56) return 2^k(1-(E-r)) - 1 (or exp(x)-1)
 *	  (vi)  if k <= 20, return 2^k((1-2^-k)-(E-r)), else
 *	  (vii) return 2^k(1-((E+2^-k)-r))
 *
 * Special cases:
 *	expm1(INF) is INF, expm1(NaN) is NaN;
 *	expm1(-INF) is -1, and
 *	for finite argument, only expm1(0)=0 is exact.
 *
 * Accuracy:
 *	according to an error analysis, the error is always less than
 *	1 ulp (unit in the last place).
 *
 * Misc. info.
 *	For IEEE double
 *	    if x >  7.09782712893383973096e+02 then expm1(x) overflow
 *
 * Constants:
 * The hexadecimal values are the intended ones for the following
 * constants. The decimal values may be used, provided that the
 * compiler will convert from decimal to binary accurately enough
 * to produce the hexadecimal values shown.
 */

#include <math.h>
#include "math_private.h"

static const double
one = 1.0,
huge = 1.0e+300,
tiny = 1.0e-300,
o_threshold = 7.09782712893383973096e+02,/* 0x40862E42, 0xFEFA39EF */
ln2_hi = 6.93147180369123816490e-01,/* 0x3fe62e42, 0xfee00000 */
ln2_lo = 1.90821492927058770002e-10,/* 0x3dea39ef, 0x35793c76 */
invln2 = 1.44269504088896338700e+00,/* 0x3ff71547, 0x652b82fe */
	/* scaled coefficients related to expm1 */
Q1 = -3.33333333333331316428e-02, /* BFA11111 111110F4 */
Q2 = 1.58730158725481460165e-03, /* 3F5A01A0 19FE5585 */
Q3 = -7.93650757867487942473e-05, /* BF14CE19 9EAADBB7 */
Q4 = 4.00821782732936239552e-06, /* 3ED0CFCA 86E65239 */
Q5 = -2.01099218183624371326e-07; /* BE8AFDB7 6E09C32D */

/**
 * @funcname expm1
 *
 * @description
 * Computes exp(x) - 1, accurate near 0 (C standard).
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
 * @row{Q1, const double, A constant of the algorithm}
 * @row{Q2, const double, A constant of the algorithm}
 * @row{Q3, const double, A constant of the algorithm}
 * @row{Q4, const double, A constant of the algorithm}
 * @row{Q5, const double, A constant of the algorithm}
 * @row{huge, const double, A constant of the algorithm}
 * @row{invln2, const double, A constant of the algorithm}
 * @row{ln2_hi, const double, A constant of the algorithm}
 * @row{ln2_lo, const double, A constant of the algorithm}
 * @row{o_threshold, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{tiny, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, double, A temporary of the computation}
 * @row{e, double, A temporary of the computation}
 * @row{hfx, double, A temporary of the computation}
 * @row{hi, double, A temporary of the computation}
 * @row{high, uint32_t, The high word of y}
 * @row{hx, uint32_t, The high word of x}
 * @row{hxs, double, A temporary of the computation}
 * @row{k, int32_t, A temporary of the computation}
 * @row{lo, double, A temporary of the computation}
 * @row{low, uint32_t, The low word of x}
 * @row{r1, double, A temporary of the computation}
 * @row{t, double, A temporary of the computation}
 * @row{xsb, int32_t, A temporary of the computation}
 * @row{y, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_EXPM1_EXPM1_01}: If @p x is finite and e raised to the
 *   power @p x minus 1 is not greater than the largest finite double,
 *   @p expm1() shall return e raised to the power @p x, minus 1, within 2 ulp
 *   of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_EXPM1_EXPM1_05, LLRQ_LIBM_EXPM1_EXPM1_06,
 *     LLRQ_LIBM_EXPM1_EXPM1_07, LLRQ_LIBM_EXPM1_EXPM1_08,
 *     LLRQ_LIBM_EXPM1_EXPM1_09, LLRQ_LIBM_EXPM1_EXPM1_10,
 *     LLRQ_LIBM_EXPM1_EXPM1_11, LLRQ_LIBM_EXPM1_EXPM1_12,
 *     LLRQ_LIBM_EXPM1_EXPM1_13, LLRQ_LIBM_EXPM1_EXPM1_14,
 *     LLRQ_LIBM_EXPM1_EXPM1_15, LLRQ_LIBM_EXPM1_EXPM1_16,
 *     LLRQ_LIBM_EXPM1_EXPM1_17, LLRQ_LIBM_EXPM1_EXPM1_18,
 *     LLRQ_LIBM_EXPM1_EXPM1_19, LLRQ_LIBM_EXPM1_EXPM1_20}
 * - @hlrid{HLRQ_LIBM_EXPM1_EXPM1_02}: If @p x is +0 or -0, @p expm1() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPM1_EXPM1_09}
 * - @hlrid{HLRQ_LIBM_EXPM1_EXPM1_03}: If @p x is +infinity, @p expm1() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPM1_EXPM1_02}
 * - @hlrid{HLRQ_LIBM_EXPM1_EXPM1_04}: If @p x is -infinity, @p expm1() shall
 *   return -1.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPM1_EXPM1_03}
 * - @hlrid{HLRQ_LIBM_EXPM1_EXPM1_05}: If @p x is a NaN, @p expm1() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPM1_EXPM1_01}
 * - @hlrid{HLRQ_LIBM_EXPM1_EXPM1_06}: If @p x is finite and e raised to the
 *   power @p x is greater than the largest finite double, @p expm1() shall
 *   return @p{HUGE_VAL} and raise @p{FE_OVERFLOW}, when the rounding direction
 *   is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPM1_EXPM1_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_01}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x7ff00000} and @p{((hx & 0xfffff) | low)},
 *   with @p low the low word of @p x, is not 0 (@p x is a NaN), @p expm1()
 *   shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_05}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_02}: If @p hx is at least @p{0x7ff00000},
 *   @p{((hx & 0xfffff) | low)} is 0 and @p xsb, the sign bit of @p x, is 0 (@p
 *   x is +infinity), @p expm1() shall return @p x.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_03}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_03}: If @p hx is at least @p{0x7ff00000},
 *   @p{((hx & 0xfffff) | low)} is 0 and @p xsb, the sign bit of @p x, is not 0
 *   (@p x is -infinity), @p expm1() shall return @p{-1.0}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_04}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_04}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x40862E42}, @p x is finite and @p x is
 *   greater than @p{o_threshold}, @p expm1() shall return @p{huge * huge}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_06}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_05}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x4043687A}, @p x is finite and @p xsb, the
 *   sign bit of @p x, is not 0 (@p{x + tiny} is then less than 0), @p expm1()
 *   shall return @p{tiny - one}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_06}: If @p hx, the high word of @p x without
 *   its sign bit, is greater than @p{0x3fd62e42} and less than @p{0x3FF0A2B2}
 *   and @p xsb, the sign bit of @p x, is 0, @p expm1() shall set @p hi to
 *   @p{x - ln2_hi}, @p lo to @p ln2_lo, @p k to 1, @p x to @p{hi - lo} and @p c
 *   to @p{(hi - x) - lo}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_07}: If @p hx, the high word of @p x without
 *   its sign bit, is greater than @p{0x3fd62e42} and less than @p{0x3FF0A2B2}
 *   and @p xsb, the sign bit of @p x, is not 0, @p expm1() shall set @p hi to
 *   @p{x + ln2_hi}, @p lo to @p{-ln2_lo}, @p k to -1, @p x to @p{hi - lo} and
 *   @p c to @p{(hi - x) - lo}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_08}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3FF0A2B2}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A}, @p expm1() shall set @p k to @p{invln2 * x} plus
 *   the rounding term, converted to an integer, @p hi to @p{x - t * ln2_hi},
 *   @p lo to @p{t * ln2_lo}, @p x to @p{hi - lo} and @p c to @p{(hi - x) - lo},
 *   with @p t @p k converted to a double.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_09}: If @p hx, the high word of @p x without
 *   its sign bit, is less than @p{0x3c900000}, @p expm1() shall return @p{x -
 *   (t - (huge + x))}, with @p t @p{huge + x}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01, HLRQ_LIBM_EXPM1_EXPM1_02}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_10}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A}, @p expm1() shall set @p hfx to @p{0.5 * x},
 *   @p hxs to @p{x * hfx}, @p r1 to @p{one + hxs * (Q1 + hxs * (Q2 + hxs *
 *   (Q3 + hxs * (Q4 + hxs * Q5))))}, @p t to @p{3.0 - r1 * hfx} and @p e to
 *   @p{hxs * ((r1 - t) / (6.0 - x * t))}, of @p x reduced if @p hx is greater
 *   than @p{0x3fd62e42}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_11}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A}, and @p hx is not greater than @p{0x3fd62e42}
 *   (@p k is 0), @p expm1() shall return @p{x - (x * e - hxs)}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_12}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A}, and @p k is not 0, @p expm1() shall set @p e to
 *   @p{(x * (e - c) - c)} minus @p hxs.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_13}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A}, and @p k is -1, @p expm1() shall return
 *   @p{0.5 * (x - e) - 0.5}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_14}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A},, @p k is 1 and the reduced @p x is less than
 *   @p{-0.25}, @p expm1() shall return @p{-2.0 * (e - (x + 0.5))}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_15}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A},, @p k is 1 and the reduced @p x is not less than
 *   @p{-0.25}, @p expm1() shall return @p{one + 2.0 * (x - e)}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_16}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A}, and @p k is not greater than -2 or greater than
 *   56, @p expm1() shall set @p y to @p{one - (e - x)}, add
 *   @p{(int32_t)((uint32_t)k << 20)} to the high word of @p y and return
 *   @p{y - one}.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_17}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A}, and @p k is at least 2 and less than 20,
 *   @p expm1() shall set the high word of @p t to @p{0x3ff00000 -
 *   (0x200000 >> k)} and its low word to 0, set @p y to @p{t - (e - x)}, add
 *   @p{(int32_t)((uint32_t)k << 20)} to the high word of @p y and return @p y.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_18}: If @p hx, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000}, @p x is finite and not greater
 *   than @p{o_threshold}, and @p xsb, the sign bit of @p x, is 0 or @p hx is
 *   less than @p{0x4043687A}, and @p k is at least 20 and not greater than 56,
 *   @p expm1() shall set the high word of @p t to @p{((0x3ff - k) << 20)}, with
 *   @p t 1 before, set @p y to @p{x - (e + t)} plus @p one, add
 *   @p{(int32_t)((uint32_t)k << 20)} to the high word of @p y and return @p y.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_19}: If @p xsb is 0, @p expm1() shall take 0.5
 *   as the rounding term of @p k.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 * - @llrid{LLRQ_LIBM_EXPM1_EXPM1_20}: If @p xsb is not 0, @p expm1() shall take
 *   -0.5 as the rounding term of @p k.
 *   @traced_from{HLRQ_LIBM_EXPM1_EXPM1_01}
 *
 * @design
 * 1. Set @p c to @p 0. @llrref{LLRQ_LIBM_EXPM1_EXPM1_01},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_02}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_03},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_04}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_05},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_06}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_07},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_08}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_09},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_10}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_11},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_12}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_13},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_14}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_15},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_16}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_17},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 * 2. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_01}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_02},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_03}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_04},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_05}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_06},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_07}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_08},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_09}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_10},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_11}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_12},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_13}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_14},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_15}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_16},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_17}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 * 3. Set @p xsb to @p{hx & 0x80000000}. @llrref{LLRQ_LIBM_EXPM1_EXPM1_01},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_02}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_03},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_04}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_05},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_06}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_07},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_08}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_09},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_10}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_11},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_12}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_13},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_14}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_15},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_16}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_17},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 * 4. If @p xsb is equal to @p 0: @llrref{LLRQ_LIBM_EXPM1_EXPM1_01},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_02}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_03},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_04}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_05},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_06}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_07},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_08}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_09},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_10}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_11},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_12}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_13},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_14}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_15},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_16}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_17},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 *    1. Set @p y to @p x.
 * 5. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_01},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_02}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_03},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_04}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_05},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_06}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_07},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_08}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_09},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_10}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_11},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_12}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_13},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_14}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_15},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_16}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_17},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 *    1. Set @p y to @p{-x}.
 * 6. Keep only the bits @p{0x7fffffff} of @p hx.
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_01}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_02},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_03}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_04},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_05}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_06},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_07}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_08},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_09}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_10},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_11}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_12},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_13}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_14},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_15}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_16},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_17}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 * 7. If @p hx is greater than or equal to @p{0x4043687A}:
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_01}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_02},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_03}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_04},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_05}
 *    1. If @p hx is greater than or equal to @p{0x40862E42}:
 *       @llrref{LLRQ_LIBM_EXPM1_EXPM1_01}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_02},
 *       @llrref{LLRQ_LIBM_EXPM1_EXPM1_03}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_04}
 *       1. If @p hx is greater than or equal to @p{0x7ff00000}:
 *          @llrref{LLRQ_LIBM_EXPM1_EXPM1_01},
 *          @llrref{LLRQ_LIBM_EXPM1_EXPM1_02}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_03}
 *          1. Use the macro @p GET_LOW_WORD() with the arguments @p low and
 *             @p x.
 *          2. If @p{((hx & 0xfffff) | low)} is not equal to @p 0:
 *             @llrref{LLRQ_LIBM_EXPM1_EXPM1_01}
 *             1. Return @p{x + x}.
 *          3. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_02},
 *             @llrref{LLRQ_LIBM_EXPM1_EXPM1_03}
 *             1. If @p xsb is equal to @p 0: @llrref{LLRQ_LIBM_EXPM1_EXPM1_02}
 *                1. Return @p x.
 *             2. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_03}
 *                1. Return @p{-1.0}.
 *       2. If @p x is greater than @p{o_threshold}:
 *          @llrref{LLRQ_LIBM_EXPM1_EXPM1_04}
 *          1. Return @p{huge * huge}.
 *    2. If @p xsb is not equal to @p 0: @llrref{LLRQ_LIBM_EXPM1_EXPM1_05}
 *       1. If @p{x + tiny} is less than @p{0.0}:
 *          1. Return @p{tiny - one}.
 * 8. If @p hx is greater than @p{0x3fd62e42}:
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_06}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_07},
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_08}
 *    1. If @p hx is less than @p{0x3FF0A2B2}:
 *       @llrref{LLRQ_LIBM_EXPM1_EXPM1_06}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_07}
 *       1. If @p xsb is equal to @p 0: @llrref{LLRQ_LIBM_EXPM1_EXPM1_06}
 *          1. Set @p hi to @p{x - ln2_hi}.
 *          2. Set @p lo to @p ln2_lo.
 *          3. Set @p k to @p 1.
 *       2. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_07}
 *          1. Set @p hi to @p{x + ln2_hi}.
 *          2. Set @p lo to @p{-ln2_lo}.
 *          3. Set @p k to @p -1.
 *    2. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_08}
 *       1. If @p xsb is equal to @p 0: @llrref{LLRQ_LIBM_EXPM1_EXPM1_08},
 *          @llrref{LLRQ_LIBM_EXPM1_EXPM1_19}
 *          1. Set @p k to @p{invln2 * x + 0.5}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_08},
 *          @llrref{LLRQ_LIBM_EXPM1_EXPM1_20}
 *          1. Set @p k to @p{invln2 * x - 0.5}.
 *       3. Set @p t to @p k.
 *       4. Set @p hi to @p{x - t * ln2_hi}.
 *       5. Set @p lo to @p{t * ln2_lo}.
 *    3. Set @p x to @p{hi - lo}.
 *    4. Set @p c to @p{(hi - x) - lo}.
 * 9. Otherwise, if @p hx is less than @p{0x3c900000}:
 *    @llrref{LLRQ_LIBM_EXPM1_EXPM1_09}
 *    1. Set @p t to @p{huge + x}.
 *    2. Return @p{x - (t - (huge + x))}.
 * 10. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_10},
 *     @llrref{LLRQ_LIBM_EXPM1_EXPM1_11}
 *     1. Set @p k to @p 0.
 * 11. Set @p hfx to @p{0.5 * x}. @llrref{LLRQ_LIBM_EXPM1_EXPM1_10}
 * 12. Set @p hxs to @p{x * hfx}. @llrref{LLRQ_LIBM_EXPM1_EXPM1_10}
 * 13. Set @p r1 to @p{one + hxs * (Q1 + hxs * (Q2 + hxs * (Q3 + hxs * (Q4 +
 *     hxs * Q5))))}. @llrref{LLRQ_LIBM_EXPM1_EXPM1_10}
 * 14. Set @p t to @p{3.0 - r1 * hfx}. @llrref{LLRQ_LIBM_EXPM1_EXPM1_10}
 * 15. Set @p e to @p{hxs * ((r1 - t) / (6.0 - x * t))}.
 *     @llrref{LLRQ_LIBM_EXPM1_EXPM1_10}
 * 16. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_EXPM1_EXPM1_11}
 *     1. Return @p{x - (x * e - hxs)}.
 * 17. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_12},
 *     @llrref{LLRQ_LIBM_EXPM1_EXPM1_13}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_14},
 *     @llrref{LLRQ_LIBM_EXPM1_EXPM1_15}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_16},
 *     @llrref{LLRQ_LIBM_EXPM1_EXPM1_17}, @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 *     1. Set @p e to @p{(x * (e - c) - c)}. @llrref{LLRQ_LIBM_EXPM1_EXPM1_12}
 *     2. Subtract @p hxs from @p e. @llrref{LLRQ_LIBM_EXPM1_EXPM1_12}
 *     3. If @p k is equal to @p -1: @llrref{LLRQ_LIBM_EXPM1_EXPM1_13}
 *        1. Return @p{0.5 * (x - e) - 0.5}.
 *     4. If @p k is equal to @p 1: @llrref{LLRQ_LIBM_EXPM1_EXPM1_14},
 *        @llrref{LLRQ_LIBM_EXPM1_EXPM1_15}
 *        1. If @p x is less than @p{-0.25}: @llrref{LLRQ_LIBM_EXPM1_EXPM1_14}
 *           1. Return @p{-2.0 * (e - (x + 0.5))}.
 *        2. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_15}
 *           1. Return @p{one + 2.0 * (x - e)}.
 *     5. If @p k is less than or equal to @p -2 or @p k is greater than @p 56:
 *        @llrref{LLRQ_LIBM_EXPM1_EXPM1_16}
 *        1. Set @p y to @p{one - (e - x)}.
 *        2. Use the macro @p GET_HIGH_WORD() with the arguments @p high and
 *           @p y.
 *        3. Use the macro @p SET_HIGH_WORD() with the arguments @p y and
 *           @p{high + ((int32_t)((uint32_t)k << 20))}.
 *        4. Return @p{y - one}.
 *     6. Set @p t to @p{one}. @llrref{LLRQ_LIBM_EXPM1_EXPM1_17},
 *        @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 *     7. If @p k is less than @p 20: @llrref{LLRQ_LIBM_EXPM1_EXPM1_17}
 *        1. Use the macro @p SET_HIGH_WORD() with the arguments @p t and
 *           @p{0x3ff00000 - (0x200000 >> k)}.
 *        2. Set @p y to @p{t - (e - x)}.
 *        3. Use the macro @p GET_HIGH_WORD() with the arguments @p high and
 *           @p y.
 *        4. Use the macro @p SET_HIGH_WORD() with the arguments @p y and
 *           @p{high + ((int32_t)((uint32_t)k << 20))}.
 *     8. Otherwise: @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 *        1. Use the macro @p SET_HIGH_WORD() with the arguments @p t and
 *           @p{((0x3ff - k) << 20)}.
 *        2. Set @p y to @p{x - (e + t)}.
 *        3. Add @p{one} to @p y.
 *        4. Use the macro @p GET_HIGH_WORD() with the arguments @p high and
 *           @p y.
 *        5. Use the macro @p SET_HIGH_WORD() with the arguments @p y and
 *           @p{high + ((int32_t)((uint32_t)k << 20))}.
 * 18. Return @p y. @llrref{LLRQ_LIBM_EXPM1_EXPM1_17},
 *     @llrref{LLRQ_LIBM_EXPM1_EXPM1_18}
 *
 * @calls
 * None.
 */
double
expm1(double x)
{
	double y,hi,lo,c,t,e,hxs,hfx,r1;
	int32_t k,xsb;
	uint32_t hx;

	c = 0;
	GET_HIGH_WORD(hx,x);
	xsb = hx & 0x80000000;		/* sign bit of x */
	if(xsb == 0) {
	    y = x;
	} else {
	    y = -x;	/* y = |x| */
	}
	hx &= 0x7fffffff;		/* high word of |x| */

    /* filter out huge and non-finite argument */
	if(hx >= 0x4043687A) {			/* if |x|>=56*ln2 */
	    if(hx >= 0x40862E42) {		/* if |x|>=709.78... */
                if(hx >= 0x7ff00000) {
		    uint32_t low;
		    GET_LOW_WORD(low,x);
		    if(((hx & 0xfffff) | low) != 0) {
			return x + x; 	 /* NaN */
		    } else {
			if (xsb == 0) {	/* exp(+-inf)={inf,-1} */
			    return x;
			} else {
			    return -1.0;
			}
		    }
	        }
	        if(x > o_threshold) {
		    return huge * huge; /* overflow */
		}
	    }
	    if(xsb != 0) { /* x < -56*ln2, return -1.0 with inexact */
		if(x + tiny < 0.0) {		/* raise inexact */
		    return tiny - one;	/* return -1 */
		}
	    }
	}

    /* argument reduction */
	if(hx > 0x3fd62e42) {		/* if  |x| > 0.5 ln2 */
	    if(hx < 0x3FF0A2B2) {	/* and |x| < 1.5 ln2 */
		if(xsb == 0)
		    {hi = x - ln2_hi; lo = ln2_lo;  k = 1;}
		else
		    {hi = x + ln2_hi; lo = -ln2_lo;  k = -1;}
	    } else {
		if (xsb == 0) {
		    k = invln2 * x + 0.5;
		} else {
		    k = invln2 * x - 0.5;
		}
		t = k;
		hi = x - t * ln2_hi;	/* t*ln2_hi is exact here */
		lo = t * ln2_lo;
	    }
	    x = hi - lo;
	    c = (hi - x) - lo;
	}
	else if(hx < 0x3c900000) {  	/* when |x|<2**-54, return x */
	    t = huge + x;	/* return x with inexact flags when x!=0 */
	    return x - (t - (huge + x));
	}
	else {
	    k = 0;
	}

    /* x is now in primary range */
	hfx = 0.5 * x;
	hxs = x * hfx;
	r1 = one + hxs * (Q1 + hxs * (Q2 + hxs * (Q3 + hxs * (Q4 + hxs * Q5))));
	t = 3.0 - r1 * hfx;
	e = hxs * ((r1 - t) / (6.0 - x * t));
	if(k == 0) {
	    return x - (x * e - hxs);		/* c is 0 */
	} else {
	    e = (x * (e - c) - c);
	    e -= hxs;
	    if(k == -1) {
		return 0.5 * (x - e) - 0.5;
	    }
	    if(k == 1)  {
	       	if(x < -0.25) {
		    return -2.0 * (e - (x + 0.5));
		} else {
		    return  one + 2.0 * (x - e);
		}
	    }
	    if (k <= -2 || k > 56) {   /* suffice to return exp(x)-1 */
	        uint32_t high;
	        y = one - (e - x);
		GET_HIGH_WORD(high,y);
		/* add k to y's exponent */
		SET_HIGH_WORD(y,high + ((int32_t)((uint32_t)k << 20)));
	        return y - one;
	    }
	    t = one;
	    if(k < 20) {
	        uint32_t high;
	        SET_HIGH_WORD(t,0x3ff00000 - (0x200000 >> k));  /* t=1-2^-k */
	       	y = t - (e - x);
		GET_HIGH_WORD(high,y);
		/* add k to y's exponent */
		SET_HIGH_WORD(y,high + ((int32_t)((uint32_t)k << 20)));
	   } else {
	        uint32_t high;
		SET_HIGH_WORD(t,((0x3ff - k) << 20));	/* 2^-k */
	       	y = x - (e + t);
	       	y += one;
		GET_HIGH_WORD(high,y);
		/* add k to y's exponent */
		SET_HIGH_WORD(y,high + ((int32_t)((uint32_t)k << 20)));
	    }
	}
	return y;
}
