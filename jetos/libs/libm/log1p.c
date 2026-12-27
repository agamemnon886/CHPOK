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
 * Modified by Kirill Brazhnikov, 2026-12-17: high and low level requirements of
 * log1p().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_log1p.c 5.1 93/09/24 */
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
 * log1p() of libm (fdlibm, from Sun Microsystems).
 */
/* double log1p(double x)
 *
 * Method :
 *   1. Argument Reduction: find k and f such that
 *			1+x = 2^k * (1+f),
 *	   where  sqrt(2)/2 < 1+f < sqrt(2) .
 *
 *      Note. If k=0, then f=x is exact. However, if k!=0, then f
 *	may not be representable exactly. In that case, a correction
 *	term is need. Let u=1+x rounded. Let c = (1+x)-u, then
 *	log(1+x) - log(u) ~ c/u. Thus, we proceed to compute log(u),
 *	and add back the correction term c/u.
 *	(Note: when x > 2**53, one can simply return log(x))
 *
 *   2. Approximation of log1p(f).
 *	Let s = f/(2+f) ; based on log(1+f) = log(1+s) - log(1-s)
 *		 = 2s + 2/3 s**3 + 2/5 s**5 + .....,
 *	     	 = 2s + s*R
 *      We use a special Reme algorithm on [0,0.1716] to generate
 * 	a polynomial of degree 14 to approximate R The maximum error
 *	of this polynomial approximation is bounded by 2**-58.45. In
 *	other words,
 *		        2      4      6      8      10      12      14
 *	    R(z) ~ Lp1*s +Lp2*s +Lp3*s +Lp4*s +Lp5*s  +Lp6*s  +Lp7*s
 *  	(the values of Lp1 to Lp7 are listed in the program)
 *	and
 *	    |      2          14          |     -58.45
 *	    | Lp1*s +...+Lp7*s    -  R(z) | <= 2
 *	    |                             |
 *	Note that 2s = f - s*f = f - hfsq + s*hfsq, where hfsq = f*f/2.
 *	In order to guarantee error in log below 1ulp, we compute log
 *	by
 *		log1p(f) = f - (hfsq - s*(hfsq+R)).
 *
 *	3. Finally, log1p(x) = k*ln2 + log1p(f).
 *		 	     = k*ln2_hi+(f-(hfsq-(s*(hfsq+R)+k*ln2_lo)))
 *	   Here ln2 is split into two floating point number:
 *			ln2_hi + ln2_lo,
 *	   where n*ln2_hi is always exact for |n| < 2000.
 *
 * Special cases:
 *	log1p(x) is NaN with signal if x < -1 (including -INF) ;
 *	log1p(+INF) is +INF; log1p(-1) is -INF with signal;
 *	log1p(NaN) is that NaN with no signal.
 *
 * Accuracy:
 *	according to an error analysis, the error is always less than
 *	1 ulp (unit in the last place).
 *
 * Constants:
 * The hexadecimal values are the intended ones for the following
 * constants. The decimal values may be used, provided that the
 * compiler will convert from decimal to binary accurately enough
 * to produce the hexadecimal values shown.
 *
 * Note: Assuming log() return accurate answer, the following
 * 	 algorithm can be used to compute log1p(x) to within a few ULP:
 *
 *		u = 1+x;
 *		if(u==1.0) return x ; else
 *			   return log(u)*(x/(u-1.0));
 *
 *	 See HP-15C Advanced Functions Handbook, p.193.
 */

#include <types.h>
#include "math_private.h"

static const double
ln2_hi = 6.93147180369123816490e-01,	/* 3fe62e42 fee00000 */
ln2_lo = 1.90821492927058770002e-10,	/* 3dea39ef 35793c76 */
two54 = 1.80143985094819840000e+16,  /* 43500000 00000000 */
Lp1 = 6.666666666666735130e-01,  /* 3FE55555 55555593 */
Lp2 = 3.999999999940941908e-01,  /* 3FD99999 9997FA04 */
Lp3 = 2.857142874366239149e-01,  /* 3FD24924 94229359 */
Lp4 = 2.222219843214978396e-01,  /* 3FCC71C5 1D8E78AF */
Lp5 = 1.818357216161805012e-01,  /* 3FC74664 96CB03DE */
Lp6 = 1.531383769920937332e-01,  /* 3FC39A09 D078C69F */
Lp7 = 1.479819860511658591e-01;  /* 3FC2F112 DF3E5244 */

static const double zero = 0.0;

/**
 * @funcname log1p
 *
 * @description
 * Computes log(1 + x), accurate near 0 (C standard).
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
 * @row{Lp1, const double, A constant of the algorithm}
 * @row{Lp2, const double, A constant of the algorithm}
 * @row{Lp3, const double, A constant of the algorithm}
 * @row{Lp4, const double, A constant of the algorithm}
 * @row{Lp5, const double, A constant of the algorithm}
 * @row{Lp6, const double, A constant of the algorithm}
 * @row{Lp7, const double, A constant of the algorithm}
 * @row{ln2_hi, const double, A constant of the algorithm}
 * @row{ln2_lo, const double, A constant of the algorithm}
 * @row{two54, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{R, double, A temporary of the computation}
 * @row{ax, int32_t, The high word of x without the sign bit}
 * @row{c, double, A temporary of the computation}
 * @row{f, double, A temporary of the computation}
 * @row{hfsq, double, A temporary of the computation}
 * @row{hu, int32_t, The high word of u}
 * @row{hx, int32_t, The high word of x}
 * @row{k, int32_t, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{u, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LOG1P_LOG1P_01}: If @p x is finite and greater than -1,
 *   @p log1p() shall return the natural logarithm of 1 plus @p x within 2 ulp
 *   of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_009, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_LOG1P_LOG1P_03, LLRQ_LIBM_LOG1P_LOG1P_04,
 *     LLRQ_LIBM_LOG1P_LOG1P_05, LLRQ_LIBM_LOG1P_LOG1P_07,
 *     LLRQ_LIBM_LOG1P_LOG1P_08, LLRQ_LIBM_LOG1P_LOG1P_09,
 *     LLRQ_LIBM_LOG1P_LOG1P_10, LLRQ_LIBM_LOG1P_LOG1P_11,
 *     LLRQ_LIBM_LOG1P_LOG1P_12, LLRQ_LIBM_LOG1P_LOG1P_13,
 *     LLRQ_LIBM_LOG1P_LOG1P_14, LLRQ_LIBM_LOG1P_LOG1P_15,
 *     LLRQ_LIBM_LOG1P_LOG1P_16, LLRQ_LIBM_LOG1P_LOG1P_17,
 *     LLRQ_LIBM_LOG1P_LOG1P_18}
 * - @hlrid{HLRQ_LIBM_LOG1P_LOG1P_02}: If @p x is +0 or -0, @p log1p() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_EXP_009}
 *   @traces_to{LLRQ_LIBM_LOG1P_LOG1P_03}
 * - @hlrid{HLRQ_LIBM_LOG1P_LOG1P_03}: If @p x is -1, @p log1p() shall return
 *   @p{-HUGE_VAL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_EXP_009}
 *   @traces_to{LLRQ_LIBM_LOG1P_LOG1P_01}
 * - @hlrid{HLRQ_LIBM_LOG1P_LOG1P_04}: If @p x is less than -1, -infinity
 *   included, @p log1p() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_009}
 *   @traces_to{LLRQ_LIBM_LOG1P_LOG1P_02}
 * - @hlrid{HLRQ_LIBM_LOG1P_LOG1P_05}: If @p x is +infinity, @p log1p() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_009}
 *   @traces_to{LLRQ_LIBM_LOG1P_LOG1P_06}
 * - @hlrid{HLRQ_LIBM_LOG1P_LOG1P_06}: If @p x is a NaN, @p log1p() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_EXP_009}
 *   @traces_to{LLRQ_LIBM_LOG1P_LOG1P_02, LLRQ_LIBM_LOG1P_LOG1P_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_01}: If @p hx, the high word of @p x, is less
 *   than @p{0x3FDA827A}, @p ax, the high word of @p x without its sign bit, is
 *   at least @p{0x3ff00000} and @p x is -1, @p log1p() shall return
 *   @p{-two54 / zero}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_03}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_02}: If @p hx, the high word of @p x, is less
 *   than @p{0x3FDA827A}, @p ax, the high word of @p x without its sign bit, is
 *   at least @p{0x3ff00000} and @p x is not -1 (@p x is less than -1, -infinity
 *   or a NaN with its sign bit set), @p log1p() shall return @p{(x - x) / (x -
 *   x)}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_04, HLRQ_LIBM_LOG1P_LOG1P_06}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_03}: If @p ax, the high word of @p x without
 *   its sign bit, is less than @p{0x3c900000} (@p{two54 + x} is then greater
 *   than @p zero), @p log1p() shall return @p x.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01, HLRQ_LIBM_LOG1P_LOG1P_02}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_04}: If @p ax, the high word of @p x without
 *   its sign bit, is at least @p{0x3c900000} and less than @p{0x3e200000},
 *   @p log1p() shall return @p{x - x * x * 0.5}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_05}: If @p ax, the high word of @p x without
 *   its sign bit, is at least @p{0x3e200000} and either @p hx, the high word of
 *   @p x, is greater than 0 and less than @p{0x3FDA827A} or @p hx is negative
 *   and not greater than @p{((int32_t)0xbfd2bec3)} (@p x is greater than
 *   -0.2929 and less than 0.41422), @p log1p() shall set @p k to 0, @p f to
 *   @p x and @p hu to 1.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_06}: If @p hx, the high word of @p x, is at
 *   least @p{0x7ff00000} (@p x is +infinity or a NaN without its sign bit),
 *   @p log1p() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_05, HLRQ_LIBM_LOG1P_LOG1P_06}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_07}: If @p x is greater than -1 and either
 *   @p hx, the high word of @p x, is at least @p{0x3FDA827A} and less than
 *   @p{0x43400000} or @p hx is negative and greater than
 *   @p{((int32_t)0xbfd2bec3)}, @p log1p() shall set @p u to @p{1.0 + x}, @p hu
 *   to the high word of @p u, @p k to @p{(hu >> 20) - 1023} and @p c to the
 *   correction term divided by @p u.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_08}: If @p hx, the high word of @p x, is at
 *   least @p{0x43400000} and less than @p{0x7ff00000}, @p log1p() shall set
 *   @p u to @p x, @p hu to the high word of @p u, @p k to @p{(hu >> 20) - 1023}
 *   and @p c to 0.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_09}: If @p x is finite and greater than -1,
 *   either @p hx, the high word of @p x, is at least @p{0x3FDA827A} or @p hx is
 *   negative and greater than @p{((int32_t)0xbfd2bec3)}, and @p hu masked with
 *   @p{0x000fffff} is less than @p{0x6a09e}, @p log1p() shall keep only the
 *   bits @p{0x000fffff} of @p hu, set the high word of @p u to
 *   @p{hu | 0x3ff00000} and @p f to @p{u - 1.0}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_10}: If @p x is finite and greater than -1,
 *   either @p hx, the high word of @p x, is at least @p{0x3FDA827A} or @p hx is
 *   negative and greater than @p{((int32_t)0xbfd2bec3)}, and @p hu masked with
 *   @p{0x000fffff} is at least @p{0x6a09e}, @p log1p() shall keep only the bits
 *   @p{0x000fffff} of @p hu, add 1 to @p k, set the high word of @p u to
 *   @p{hu | 0x3fe00000}, @p hu to @p{(0x00100000 - hu) >> 2} and @p f to @p{u -
 *   1.0}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_11}: If @p x is finite and greater than -1,
 *   @p ax is at least @p{0x3e200000}, @p hu is 0, @p f is 0 and @p k is 0,
 *   @p log1p() shall return @p zero.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_12}: If @p x is finite and greater than -1,
 *   @p ax is at least @p{0x3e200000}, @p hu is 0, @p f is 0 and @p k is not 0,
 *   @p log1p() shall add @p{k * ln2_lo} to @p c and return @p{k * ln2_hi + c}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_13}: If @p x is finite and greater than -1,
 *   @p ax is at least @p{0x3e200000}, @p hu is 0, @p f is not 0 and @p k is 0,
 *   @p log1p() shall return @p{f - R}, with @p R
 *   @p{hfsq * (1.0 - 0.66666666666666666 * f)} and @p hfsq @p{0.5 * f * f}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_14}: If @p x is finite and greater than -1,
 *   @p ax is at least @p{0x3e200000}, @p hu is 0, @p f is not 0 and @p k is not
 *   0, @p log1p() shall return @p{k * ln2_hi - ((R - (k * ln2_lo + c)) - f)},
 *   with @p R @p{hfsq * (1.0 - 0.66666666666666666 * f)} and @p hfsq @p{0.5 *
 *   f * f}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_15}: If @p x is finite and greater than -1,
 *   @p ax is at least @p{0x3e200000}, @p hu is not 0 and @p k is 0, @p log1p()
 *   shall return @p{f - (hfsq - s * (hfsq + R))}, with @p hfsq @p{0.5 * f * f},
 *   @p s @p{f / (2.0 + f)}, @p z @p{s * s} and @p R @p{z * (Lp1 + z * (Lp2 +
 *   z * (Lp3 + z * (Lp4 + z * (Lp5 + z * (Lp6 + z * Lp7))))))}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_16}: If @p x is finite and greater than -1,
 *   @p ax is at least @p{0x3e200000}, @p hu is not 0 and @p k is not 0,
 *   @p log1p() shall return @p{k * ln2_hi - ((hfsq - (s * (hfsq + R) + (k *
 *   ln2_lo + c))) - f)}, with @p hfsq @p{0.5 * f * f}, @p s @p{f / (2.0 + f)},
 *   @p z @p{s * s} and @p R @p{z * (Lp1 + z * (Lp2 + z * (Lp3 + z * (Lp4 + z *
 *   (Lp5 + z * (Lp6 + z * Lp7))))))}.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_17}: If @p k is greater than 0, @p log1p()
 *   shall take @p{1.0 - (u - x)} as the correction term.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 * - @llrid{LLRQ_LIBM_LOG1P_LOG1P_18}: If @p k is not greater than 0, @p log1p()
 *   shall take @p{x - (u - 1.0)} as the correction term.
 *   @traced_from{HLRQ_LIBM_LOG1P_LOG1P_01}
 *
 * @design
 * 1. Set @p f to @p{c = 0}. @llrref{LLRQ_LIBM_LOG1P_LOG1P_01},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_02}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_03},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_04}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_05},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_06}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_07},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_08}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_09},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_10}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_11},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_12}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_13},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_14}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_15},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 * 2. Set @p hu to @p 0. @llrref{LLRQ_LIBM_LOG1P_LOG1P_01},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_02}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_03},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_04}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_05},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_06}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_07},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_08}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_09},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_10}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_11},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_12}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_13},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_14}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_15},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 * 3. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_01}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_02},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_03}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_04},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_05}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_06},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_07}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_08},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_09}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_10},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_11}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_12},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_13}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_14},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_15}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 * 4. Set @p ax to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_LOG1P_LOG1P_01},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_02}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_03},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_04}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_05},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_06}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_07},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_08}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_09},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_10}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_11},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_12}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_13},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_14}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_15},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 * 5. Set @p k to @p 1. @llrref{LLRQ_LIBM_LOG1P_LOG1P_01},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_02}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_03},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_04}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_05},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_06}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_07},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_08}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_09},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_10}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_11},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_12}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_13},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_14}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_15},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 * 6. If @p hx is less than @p{0x3FDA827A}: @llrref{LLRQ_LIBM_LOG1P_LOG1P_01},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_02}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_03},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_04}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_05}
 *    1. If @p ax is greater than or equal to @p{0x3ff00000}:
 *       @llrref{LLRQ_LIBM_LOG1P_LOG1P_01}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_02}
 *       1. If @p x is equal to @p{-1.0}: @llrref{LLRQ_LIBM_LOG1P_LOG1P_01}
 *          1. Return @p{-two54 / zero}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_LOG1P_LOG1P_02}
 *          1. Return @p{(x - x) / (x - x)}.
 *    2. If @p ax is less than @p{0x3e200000}:
 *       @llrref{LLRQ_LIBM_LOG1P_LOG1P_03}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_04}
 *       1. If @p{two54 + x} is greater than @p zero and @p ax is less than
 *          @p{0x3c900000}: @llrref{LLRQ_LIBM_LOG1P_LOG1P_03}
 *          1. Return @p x.
 *       2. Otherwise: @llrref{LLRQ_LIBM_LOG1P_LOG1P_04}
 *          1. Return @p{x - x * x * 0.5}.
 *    3. If @p hx is greater than @p 0 or @p hx is less than or equal to
 *       @p{((int32_t)0xbfd2bec3)}: @llrref{LLRQ_LIBM_LOG1P_LOG1P_05}
 *       1. Set @p k to @p 0.
 *       2. Set @p f to @p x.
 *       3. Set @p hu to @p 1.
 * 7. If @p hx is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_06}
 *    1. Return @p{x + x}.
 * 8. If @p k is not equal to @p 0: @llrref{LLRQ_LIBM_LOG1P_LOG1P_07},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_08}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_09},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_10}
 *    1. If @p hx is less than @p{0x43400000}: @llrref{LLRQ_LIBM_LOG1P_LOG1P_07}
 *       1. Set @p u to @p{1.0 + x}.
 *       2. Use the macro @p GET_HIGH_WORD() with the arguments @p hu and @p u.
 *       3. Set @p k to @p{(hu >> 20) - 1023}.
 *       4. If @p k is greater than @p 0: @llrref{LLRQ_LIBM_LOG1P_LOG1P_07},
 *          @llrref{LLRQ_LIBM_LOG1P_LOG1P_17}
 *          1. Set @p c to @p{1.0 - (u - x)}.
 *       5. Otherwise: @llrref{LLRQ_LIBM_LOG1P_LOG1P_07},
 *          @llrref{LLRQ_LIBM_LOG1P_LOG1P_18}
 *          1. Set @p c to @p{x - (u - 1.0)}.
 *       6. Divide @p c by @p u.
 *    2. Otherwise: @llrref{LLRQ_LIBM_LOG1P_LOG1P_08}
 *       1. Set @p u to @p x.
 *       2. Use the macro @p GET_HIGH_WORD() with the arguments @p hu and @p u.
 *       3. Set @p k to @p{(hu >> 20) - 1023}.
 *       4. Set @p c to @p 0.
 *    3. Keep only the bits @p{0x000fffff} of @p hu.
 *       @llrref{LLRQ_LIBM_LOG1P_LOG1P_09}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_10}
 *    4. If @p hu is less than @p{0x6a09e}: @llrref{LLRQ_LIBM_LOG1P_LOG1P_09}
 *       1. Use the macro @p SET_HIGH_WORD() with the arguments @p u and
 *          @p{hu | 0x3ff00000}.
 *    5. Otherwise: @llrref{LLRQ_LIBM_LOG1P_LOG1P_10}
 *       1. Add @p 1 to @p k.
 *       2. Use the macro @p SET_HIGH_WORD() with the arguments @p u and
 *          @p{hu | 0x3fe00000}.
 *       3. Set @p hu to @p{(0x00100000 - hu) >> 2}.
 *    6. Set @p f to @p{u - 1.0}. @llrref{LLRQ_LIBM_LOG1P_LOG1P_09},
 *       @llrref{LLRQ_LIBM_LOG1P_LOG1P_10}
 * 9. Set @p hfsq to @p{0.5 * f * f}. @llrref{LLRQ_LIBM_LOG1P_LOG1P_11},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_12}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_13},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_14}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_15},
 *    @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 * 10. If @p hu is equal to @p 0: @llrref{LLRQ_LIBM_LOG1P_LOG1P_11},
 *     @llrref{LLRQ_LIBM_LOG1P_LOG1P_12}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_13},
 *     @llrref{LLRQ_LIBM_LOG1P_LOG1P_14}
 *     1. If @p f is equal to @p{zero}: @llrref{LLRQ_LIBM_LOG1P_LOG1P_11},
 *        @llrref{LLRQ_LIBM_LOG1P_LOG1P_12}
 *        1. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_LOG1P_LOG1P_11}
 *           1. Return @p zero.
 *        2. Otherwise: @llrref{LLRQ_LIBM_LOG1P_LOG1P_12}
 *           1. Add @p{k * ln2_lo} to @p c.
 *           2. Return @p{k * ln2_hi + c}.
 *     2. Set @p R to @p{hfsq * (1.0 - 0.66666666666666666 * f)}.
 *        @llrref{LLRQ_LIBM_LOG1P_LOG1P_13}, @llrref{LLRQ_LIBM_LOG1P_LOG1P_14}
 *     3. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_LOG1P_LOG1P_13}
 *        1. Return @p{f - R}.
 *     4. Otherwise: @llrref{LLRQ_LIBM_LOG1P_LOG1P_14}
 *        1. Return @p{k * ln2_hi - ((R - (k * ln2_lo + c)) - f)}.
 * 11. Set @p s to @p{f / (2.0 + f)}. @llrref{LLRQ_LIBM_LOG1P_LOG1P_15},
 *     @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 * 12. Set @p z to @p{s * s}. @llrref{LLRQ_LIBM_LOG1P_LOG1P_15},
 *     @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 * 13. Set @p R to @p{z * (Lp1 + z * (Lp2 + z * (Lp3 + z * (Lp4 + z * (Lp5 + z *
 *     (Lp6 + z * Lp7))))))}. @llrref{LLRQ_LIBM_LOG1P_LOG1P_15},
 *     @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 * 14. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_LOG1P_LOG1P_15}
 *     1. Return @p{f - (hfsq - s * (hfsq + R))}.
 * 15. Otherwise: @llrref{LLRQ_LIBM_LOG1P_LOG1P_16}
 *     1. Return @p{k * ln2_hi - ((hfsq - (s * (hfsq + R) + (k * ln2_lo + c))) -
 *        f)}.
 *
 * @calls
 * None.
 */
double
log1p(double x)
{
	double hfsq,f,c,s,z,R,u;
	int32_t k,hx,hu,ax;

	f = c = 0;
	hu = 0;
	GET_HIGH_WORD(hx,x);
	ax = hx & 0x7fffffff;

	k = 1;
	if (hx < 0x3FDA827A) {			/* x < 0.41422  */
	    if(ax >= 0x3ff00000) {		/* x <= -1.0 */
		if(x == -1.0) {
		    return -two54 / zero; /* log1p(-1)=+inf */
		} else {
		    return (x - x) / (x - x);	/* log1p(x<-1)=NaN */
		}
	    }
	    if(ax < 0x3e200000) {			/* |x| < 2**-29 */
		if(two54 + x > zero			/* raise inexact */
	            && ax < 0x3c900000) { 		/* |x| < 2**-54 */
		    return x;
		} else {
		    return x - x * x * 0.5;
		}
	    }
	    if(hx > 0 || hx <= ((int32_t)0xbfd2bec3)) {
		k = 0;f = x;hu = 1;}	/* -0.2929<x<0.41422 */
	}
	if (hx >= 0x7ff00000) {
	    return x + x;
	}
	if(k != 0) {
	    if(hx < 0x43400000) {
		u = 1.0 + x;
		GET_HIGH_WORD(hu,u);
	        k = (hu >> 20) - 1023;
	        /* correction term */
		if (k > 0) {
		    c = 1.0 - (u - x);
		} else {
		    c = x - (u - 1.0);
		}
		c /= u;
	    } else {
		u = x;
		GET_HIGH_WORD(hu,u);
	        k = (hu >> 20) - 1023;
		c = 0;
	    }
	    hu &= 0x000fffff;
	    if(hu < 0x6a09e) {
	        SET_HIGH_WORD(u,hu | 0x3ff00000);	/* normalize u */
	    } else {
	        k += 1;
		SET_HIGH_WORD(u,hu | 0x3fe00000);	/* normalize u/2 */
	        hu = (0x00100000 - hu) >> 2;
	    }
	    f = u - 1.0;
	}
	hfsq = 0.5 * f * f;
	if(hu == 0) {	/* |f| < 2**-20 */
	    if(f == zero) {
		if(k == 0) {
		    return zero;
		} else {
		    c += k * ln2_lo;
		    return k * ln2_hi + c;
		}
	    }
	    R = hfsq * (1.0 - 0.66666666666666666 * f);
	    if(k == 0) {
		return f - R;
	    } else {
		return k * ln2_hi - ((R - (k * ln2_lo + c)) - f);
	    }
	}
 	s = f / (2.0 + f);
	z = s * s;
	R = z * (Lp1 + z * (Lp2 + z * (Lp3 + z * (Lp4 + z * (Lp5 + z * (Lp6 +
	    z * Lp7))))));
	if(k == 0) {
	    return f - (hfsq - s * (hfsq + R));
	} else {
	    return k * ln2_hi - ((hfsq - (s * (hfsq + R) + (k * ln2_lo + c))) -
		f);
	}
}
