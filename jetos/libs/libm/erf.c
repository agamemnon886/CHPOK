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
 * Modified by Kirill Brazhnikov, 2026-12-18: high and low level requirements of
 * erf() and erfc().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_erf.c 5.1 93/09/24 */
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
 * erf() and erfc() of libm (fdlibm, from Sun Microsystems).
 */
/* double erf(double x)
 * double erfc(double x)
 *			     x
 *		      2      |\
 *     erf(x)  =  ---------  | exp(-t*t)dt
 *	 	   sqrt(pi) \|
 *			     0
 *
 *     erfc(x) =  1-erf(x)
 *  Note that
 *		erf(-x) = -erf(x)
 *		erfc(-x) = 2 - erfc(x)
 *
 * Method:
 *	1. For |x| in [0, 0.84375]
 *	    erf(x)  = x + x*R(x^2)
 *          erfc(x) = 1 - erf(x)           if x in [-.84375,0.25]
 *                  = 0.5 + ((0.5-x)-x*R)  if x in [0.25,0.84375]
 *	   where R = P/Q where P is an odd poly of degree 8 and
 *	   Q is an odd poly of degree 10.
 *						 -57.90
 *			| R - (erf(x)-x)/x | <= 2
 *
 *
 *	   Remark. The formula is derived by noting
 *          erf(x) = (2/sqrt(pi))*(x - x^3/3 + x^5/10 - x^7/42 + ....)
 *	   and that
 *          2/sqrt(pi) = 1.128379167095512573896158903121545171688
 *	   is close to one. The interval is chosen because the fix
 *	   point of erf(x) is near 0.6174 (i.e., erf(x)=x when x is
 *	   near 0.6174), and by some experiment, 0.84375 is chosen to
 * 	   guarantee the error is less than one ulp for erf.
 *
 *      2. For |x| in [0.84375,1.25], let s = |x| - 1, and
 *         c = 0.84506291151 rounded to single (24 bits)
 *         	erf(x)  = sign(x) * (c  + P1(s)/Q1(s))
 *         	erfc(x) = (1-c)  - P1(s)/Q1(s) if x > 0
 *			  1+(c+P1(s)/Q1(s))    if x < 0
 *         	|P1/Q1 - (erf(|x|)-c)| <= 2**-59.06
 *	   Remark: here we use the taylor series expansion at x=1.
 *		erf(1+s) = erf(1) + s*Poly(s)
 *			 = 0.845.. + P1(s)/Q1(s)
 *	   That is, we use rational approximation to approximate
 *			erf(1+s) - (c = (single)0.84506291151)
 *	   Note that |P1/Q1|< 0.078 for x in [0.84375,1.25]
 *	   where
 *		P1(s) = degree 6 poly in s
 *		Q1(s) = degree 6 poly in s
 *
 *      3. For x in [1.25,1/0.35(~2.857143)],
 *         	erfc(x) = (1/x)*exp(-x*x-0.5625+R1/S1)
 *         	erf(x)  = 1 - erfc(x)
 *	   where
 *		R1(z) = degree 7 poly in z, (z=1/x^2)
 *		S1(z) = degree 8 poly in z
 *
 *      4. For x in [1/0.35,28]
 *         	erfc(x) = (1/x)*exp(-x*x-0.5625+R2/S2) if x > 0
 *			= 2.0 - (1/x)*exp(-x*x-0.5625+R2/S2) if -6<x<0
 *			= 2.0 - tiny		(if x <= -6)
 *         	erf(x)  = sign(x)*(1.0 - erfc(x)) if x < 6, else
 *         	erf(x)  = sign(x)*(1.0 - tiny)
 *	   where
 *		R2(z) = degree 6 poly in z, (z=1/x^2)
 *		S2(z) = degree 7 poly in z
 *
 *      Note1:
 *	   To compute exp(-x*x-0.5625+R/S), let s be a single
 *	   precision number and s := x; then
 *		-x*x = -s*s + (s-x)*(s+x)
 *	        exp(-x*x-0.5626+R/S) =
 *			exp(-s*s-0.5625)*exp((s-x)*(s+x)+R/S);
 *      Note2:
 *	   Here 4 and 5 make use of the asymptotic series
 *			  exp(-x*x)
 *		erfc(x) ~ ---------- * ( 1 + Poly(1/x^2) )
 *			  x*sqrt(pi)
 *	   We use rational approximation to approximate
 *      	g(s)=f(1/x^2) = log(erfc(x)*x) - x*x + 0.5625
 *	   Here is the error bound for R1/S1 and R2/S2
 *      	|R1/S1 - f(x)|  < 2**(-62.57)
 *      	|R2/S2 - f(x)|  < 2**(-61.52)
 *
 *      5. For inf > x >= 28
 *         	erf(x)  = sign(x) *(1 - tiny)  (raise inexact)
 *         	erfc(x) = tiny*tiny (raise underflow) if x > 0
 *			= 2 - tiny if x<0
 *
 *      7. Special case:
 *         	erf(0)  = 0, erf(inf)  = 1, erf(-inf) = -1,
 *         	erfc(0) = 1, erfc(inf) = 0, erfc(-inf) = 2,
 *	   	erfc/erf(NaN) is NaN
 */

#include <math.h>
#include "math_private.h"

static const double
tiny = 1e-300,
half = 5.00000000000000000000e-01, /* 0x3FE00000, 0x00000000 */
one = 1.00000000000000000000e+00, /* 0x3FF00000, 0x00000000 */
two = 2.00000000000000000000e+00, /* 0x40000000, 0x00000000 */
	/* c = (float)0.84506291151 */
erx = 8.45062911510467529297e-01, /* 0x3FEB0AC1, 0x60000000 */
/*
 * Coefficients for approximation to  erf on [0,0.84375]
 */
efx = 1.28379167095512586316e-01, /* 0x3FC06EBA, 0x8214DB69 */
efx8 = 1.02703333676410069053e+00, /* 0x3FF06EBA, 0x8214DB69 */
pp0 = 1.28379167095512558561e-01, /* 0x3FC06EBA, 0x8214DB68 */
pp1 = -3.25042107247001499370e-01, /* 0xBFD4CD7D, 0x691CB913 */
pp2 = -2.84817495755985104766e-02, /* 0xBF9D2A51, 0xDBD7194F */
pp3 = -5.77027029648944159157e-03, /* 0xBF77A291, 0x236668E4 */
pp4 = -2.37630166566501626084e-05, /* 0xBEF8EAD6, 0x120016AC */
qq1 = 3.97917223959155352819e-01, /* 0x3FD97779, 0xCDDADC09 */
qq2 = 6.50222499887672944485e-02, /* 0x3FB0A54C, 0x5536CEBA */
qq3 = 5.08130628187576562776e-03, /* 0x3F74D022, 0xC4D36B0F */
qq4 = 1.32494738004321644526e-04, /* 0x3F215DC9, 0x221C1A10 */
qq5 = -3.96022827877536812320e-06, /* 0xBED09C43, 0x42A26120 */
/*
 * Coefficients for approximation to  erf  in [0.84375,1.25]
 */
pa0 = -2.36211856075265944077e-03, /* 0xBF6359B8, 0xBEF77538 */
pa1 = 4.14856118683748331666e-01, /* 0x3FDA8D00, 0xAD92B34D */
pa2 = -3.72207876035701323847e-01, /* 0xBFD7D240, 0xFBB8C3F1 */
pa3 = 3.18346619901161753674e-01, /* 0x3FD45FCA, 0x805120E4 */
pa4 = -1.10894694282396677476e-01, /* 0xBFBC6398, 0x3D3E28EC */
pa5 = 3.54783043256182359371e-02, /* 0x3FA22A36, 0x599795EB */
pa6 = -2.16637559486879084300e-03, /* 0xBF61BF38, 0x0A96073F */
qa1 = 1.06420880400844228286e-01, /* 0x3FBB3E66, 0x18EEE323 */
qa2 = 5.40397917702171048937e-01, /* 0x3FE14AF0, 0x92EB6F33 */
qa3 = 7.18286544141962662868e-02, /* 0x3FB2635C, 0xD99FE9A7 */
qa4 = 1.26171219808761642112e-01, /* 0x3FC02660, 0xE763351F */
qa5 = 1.36370839120290507362e-02, /* 0x3F8BEDC2, 0x6B51DD1C */
qa6 = 1.19844998467991074170e-02, /* 0x3F888B54, 0x5735151D */
/*
 * Coefficients for approximation to  erfc in [1.25,1/0.35]
 */
ra0 = -9.86494403484714822705e-03, /* 0xBF843412, 0x600D6435 */
ra1 = -6.93858572707181764372e-01, /* 0xBFE63416, 0xE4BA7360 */
ra2 = -1.05586262253232909814e+01, /* 0xC0251E04, 0x41B0E726 */
ra3 = -6.23753324503260060396e+01, /* 0xC04F300A, 0xE4CBA38D */
ra4 = -1.62396669462573470355e+02, /* 0xC0644CB1, 0x84282266 */
ra5 = -1.84605092906711035994e+02, /* 0xC067135C, 0xEBCCABB2 */
ra6 = -8.12874355063065934246e+01, /* 0xC0545265, 0x57E4D2F2 */
ra7 = -9.81432934416914548592e+00, /* 0xC023A0EF, 0xC69AC25C */
sa1 = 1.96512716674392571292e+01, /* 0x4033A6B9, 0xBD707687 */
sa2 = 1.37657754143519042600e+02, /* 0x4061350C, 0x526AE721 */
sa3 = 4.34565877475229228821e+02, /* 0x407B290D, 0xD58A1A71 */
sa4 = 6.45387271733267880336e+02, /* 0x40842B19, 0x21EC2868 */
sa5 = 4.29008140027567833386e+02, /* 0x407AD021, 0x57700314 */
sa6 = 1.08635005541779435134e+02, /* 0x405B28A3, 0xEE48AE2C */
sa7 = 6.57024977031928170135e+00, /* 0x401A47EF, 0x8E484A93 */
sa8 = -6.04244152148580987438e-02, /* 0xBFAEEFF2, 0xEE749A62 */
/*
 * Coefficients for approximation to  erfc in [1/.35,28]
 */
rb0 = -9.86494292470009928597e-03, /* 0xBF843412, 0x39E86F4A */
rb1 = -7.99283237680523006574e-01, /* 0xBFE993BA, 0x70C285DE */
rb2 = -1.77579549177547519889e+01, /* 0xC031C209, 0x555F995A */
rb3 = -1.60636384855821916062e+02, /* 0xC064145D, 0x43C5ED98 */
rb4 = -6.37566443368389627722e+02, /* 0xC083EC88, 0x1375F228 */
rb5 = -1.02509513161107724954e+03, /* 0xC0900461, 0x6A2E5992 */
rb6 = -4.83519191608651397019e+02, /* 0xC07E384E, 0x9BDC383F */
sb1 = 3.03380607434824582924e+01, /* 0x403E568B, 0x261D5190 */
sb2 = 3.25792512996573918826e+02, /* 0x40745CAE, 0x221B9F0A */
sb3 = 1.53672958608443695994e+03, /* 0x409802EB, 0x189D5118 */
sb4 = 3.19985821950859553908e+03, /* 0x40A8FFB7, 0x688C246A */
sb5 = 2.55305040643316442583e+03, /* 0x40A3F219, 0xCEDF3BE6 */
sb6 = 4.74528541206955367215e+02, /* 0x407DA874, 0xE79FE763 */
sb7 = -2.24409524465858183362e+01; /* 0xC03670E2, 0x42712D62 */

/**
 * @funcname erf
 *
 * @description
 * Computes the error function of x, in float (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The error function of x.
 *
 * @globals
 * @table
 * @row{efx, const double, A constant of the algorithm}
 * @row{efx8, const double, A constant of the algorithm}
 * @row{erx, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{pa0, const double, A constant of the algorithm}
 * @row{pa1, const double, A constant of the algorithm}
 * @row{pa2, const double, A constant of the algorithm}
 * @row{pa3, const double, A constant of the algorithm}
 * @row{pa4, const double, A constant of the algorithm}
 * @row{pa5, const double, A constant of the algorithm}
 * @row{pa6, const double, A constant of the algorithm}
 * @row{pp0, const double, A constant of the algorithm}
 * @row{pp1, const double, A constant of the algorithm}
 * @row{pp2, const double, A constant of the algorithm}
 * @row{pp3, const double, A constant of the algorithm}
 * @row{pp4, const double, A constant of the algorithm}
 * @row{qa1, const double, A constant of the algorithm}
 * @row{qa2, const double, A constant of the algorithm}
 * @row{qa3, const double, A constant of the algorithm}
 * @row{qa4, const double, A constant of the algorithm}
 * @row{qa5, const double, A constant of the algorithm}
 * @row{qa6, const double, A constant of the algorithm}
 * @row{qq1, const double, A constant of the algorithm}
 * @row{qq2, const double, A constant of the algorithm}
 * @row{qq3, const double, A constant of the algorithm}
 * @row{qq4, const double, A constant of the algorithm}
 * @row{qq5, const double, A constant of the algorithm}
 * @row{ra0, const double, A constant of the algorithm}
 * @row{ra1, const double, A constant of the algorithm}
 * @row{ra2, const double, A constant of the algorithm}
 * @row{ra3, const double, A constant of the algorithm}
 * @row{ra4, const double, A constant of the algorithm}
 * @row{ra5, const double, A constant of the algorithm}
 * @row{ra6, const double, A constant of the algorithm}
 * @row{ra7, const double, A constant of the algorithm}
 * @row{rb0, const double, A constant of the algorithm}
 * @row{rb1, const double, A constant of the algorithm}
 * @row{rb2, const double, A constant of the algorithm}
 * @row{rb3, const double, A constant of the algorithm}
 * @row{rb4, const double, A constant of the algorithm}
 * @row{rb5, const double, A constant of the algorithm}
 * @row{rb6, const double, A constant of the algorithm}
 * @row{sa1, const double, A constant of the algorithm}
 * @row{sa2, const double, A constant of the algorithm}
 * @row{sa3, const double, A constant of the algorithm}
 * @row{sa4, const double, A constant of the algorithm}
 * @row{sa5, const double, A constant of the algorithm}
 * @row{sa6, const double, A constant of the algorithm}
 * @row{sa7, const double, A constant of the algorithm}
 * @row{sa8, const double, A constant of the algorithm}
 * @row{sb1, const double, A constant of the algorithm}
 * @row{sb2, const double, A constant of the algorithm}
 * @row{sb3, const double, A constant of the algorithm}
 * @row{sb4, const double, A constant of the algorithm}
 * @row{sb5, const double, A constant of the algorithm}
 * @row{sb6, const double, A constant of the algorithm}
 * @row{sb7, const double, A constant of the algorithm}
 * @row{tiny, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{P, double, A temporary of the computation}
 * @row{Q, double, A temporary of the computation}
 * @row{R, double, A temporary of the computation}
 * @row{S, double, A temporary of the computation}
 * @row{hx, int32_t, The high word of x}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{r, double, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{y, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ERF_ERF_01}: If @p x is finite and not zero, @p erf()
 *   shall return the error function of @p x within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ERF_ERF_02, LLRQ_LIBM_ERF_ERF_03,
 *     LLRQ_LIBM_ERF_ERF_04, LLRQ_LIBM_ERF_ERF_05, LLRQ_LIBM_ERF_ERF_06,
 *     LLRQ_LIBM_ERF_ERF_07, LLRQ_LIBM_ERF_ERF_08, LLRQ_LIBM_ERF_ERF_09,
 *     LLRQ_LIBM_ERF_ERF_10, LLRQ_LIBM_ERF_ERF_11, LLRQ_LIBM_ERF_ERF_12,
 *     LLRQ_LIBM_ERF_ERF_13, LLRQ_LIBM_ERF_ERF_14, LLRQ_LIBM_ERF_ERF_15}
 * - @hlrid{HLRQ_LIBM_ERF_ERF_02}: If @p x is +0 or -0, @p erf() shall return
 *   @p x.
 *   @traced_from{SRQ_LIBM_ERF_001}
 *   @traces_to{LLRQ_LIBM_ERF_ERF_02}
 * - @hlrid{HLRQ_LIBM_ERF_ERF_03}: If @p x is an infinity, @p erf() shall return
 *   1 with the sign of @p x.
 *   @traced_from{SRQ_LIBM_ERF_001}
 *   @traces_to{LLRQ_LIBM_ERF_ERF_01}
 * - @hlrid{HLRQ_LIBM_ERF_ERF_04}: If @p x is a NaN, @p erf() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_ERF_001}
 *   @traces_to{LLRQ_LIBM_ERF_ERF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ERF_ERF_01}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x7ff00000} (@p x is an infinity or a NaN),
 *   @p erf() shall return @p{(double)(1 - i) + one / x}, with @p i 2 if the
 *   sign bit of @p x is set and 0 if it is not.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_03, HLRQ_LIBM_ERF_ERF_04}
 * - @llrid{LLRQ_LIBM_ERF_ERF_02}: If @p ix is less than @p{0x00800000},
 *   @p erf() shall return @p{0.125 * (8.0 * x + efx8 * x)}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01, HLRQ_LIBM_ERF_ERF_02}
 * - @llrid{LLRQ_LIBM_ERF_ERF_03}: If @p ix is at least @p{0x00800000} and less
 *   than @p{0x3e300000}, @p erf() shall return @p{x + efx * x}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_04}: If @p ix is at least @p{0x3e300000} and less
 *   than @p{0x3feb0000}, @p erf() shall set @p z to @p{x * x}, @p r to
 *   @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)))}, @p s to
 *   @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))))} and @p y
 *   to @p{r / s}, and return @p{x + x * y}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_05}: If @p ix is at least @p{0x3feb0000} and less
 *   than @p{0x3ff40000}, @p erf() shall call @p fabs() once with @p x and set
 *   @p s to its result minus @p one, @p P to
 *   @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 + s *
 *   pa6)))))} and @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 +
 *   s * (qa5 + s * qa6)))))}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_06}: If @p ix is at least @p{0x3feb0000} and less
 *   than @p{0x3ff40000} and @p hx, the high word of @p x, is not less than 0,
 *   @p erf() shall return @p{erx + P / Q}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_07}: If @p ix is at least @p{0x3feb0000} and less
 *   than @p{0x3ff40000} and @p hx is less than 0, @p erf() shall return
 *   @p{-erx - P / Q}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_08}: If @p ix is at least @p{0x40180000} and less
 *   than @p{0x7ff00000} and @p hx is not less than 0, @p erf() shall return
 *   @p{one - tiny}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_09}: If @p ix is at least @p{0x40180000} and less
 *   than @p{0x7ff00000} and @p hx is less than 0, @p erf() shall return
 *   @p{tiny - one}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_10}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x40180000}, @p erf() shall call @p fabs() once with @p x, store
 *   its result in @p x and set @p s to @p{one / (x * x)}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_11}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x4006DB6E}, @p erf() shall set @p R to
 *   @p{ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 + s * (ra6 +
 *   s * ra7))))))} and @p S to @p{one + s * (sa1 + s * (sa2 + s * (sa3 + s *
 *   (sa4 + s * (sa5 + s * (sa6 + s * (sa7 + s * sa8)))))))}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_12}: If @p ix is at least @p{0x4006DB6E} and less
 *   than @p{0x40180000}, @p erf() shall set @p R to
 *   @p{rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (rb5 + s *
 *   rb6)))))} and @p S to @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 +
 *   s * (sb5 + s * (sb6 + s * sb7))))))}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_13}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x40180000}, @p erf() shall set @p z to @p x with its low word 0
 *   and @p r to the product of the results of @p{__ieee754_exp()} called once
 *   with @p{-z * z - 0.5625} and once with @p{(z - x) * (z + x) + R / S}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_14}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x40180000} and @p hx is not less than 0, @p erf() shall return
 *   @p{one - r / x}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 * - @llrid{LLRQ_LIBM_ERF_ERF_15}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x40180000} and @p hx is less than 0, @p erf() shall return
 *   @p{r / x - one}.
 *   @traced_from{HLRQ_LIBM_ERF_ERF_01}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ERF_ERF_01}, @llrref{LLRQ_LIBM_ERF_ERF_02},
 *    @llrref{LLRQ_LIBM_ERF_ERF_03}, @llrref{LLRQ_LIBM_ERF_ERF_04},
 *    @llrref{LLRQ_LIBM_ERF_ERF_05}, @llrref{LLRQ_LIBM_ERF_ERF_06},
 *    @llrref{LLRQ_LIBM_ERF_ERF_07}, @llrref{LLRQ_LIBM_ERF_ERF_08},
 *    @llrref{LLRQ_LIBM_ERF_ERF_09}, @llrref{LLRQ_LIBM_ERF_ERF_10},
 *    @llrref{LLRQ_LIBM_ERF_ERF_11}, @llrref{LLRQ_LIBM_ERF_ERF_12},
 *    @llrref{LLRQ_LIBM_ERF_ERF_13}, @llrref{LLRQ_LIBM_ERF_ERF_14},
 *    @llrref{LLRQ_LIBM_ERF_ERF_15}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_ERF_ERF_01},
 *    @llrref{LLRQ_LIBM_ERF_ERF_02}, @llrref{LLRQ_LIBM_ERF_ERF_03},
 *    @llrref{LLRQ_LIBM_ERF_ERF_04}, @llrref{LLRQ_LIBM_ERF_ERF_05},
 *    @llrref{LLRQ_LIBM_ERF_ERF_06}, @llrref{LLRQ_LIBM_ERF_ERF_07},
 *    @llrref{LLRQ_LIBM_ERF_ERF_08}, @llrref{LLRQ_LIBM_ERF_ERF_09},
 *    @llrref{LLRQ_LIBM_ERF_ERF_10}, @llrref{LLRQ_LIBM_ERF_ERF_11},
 *    @llrref{LLRQ_LIBM_ERF_ERF_12}, @llrref{LLRQ_LIBM_ERF_ERF_13},
 *    @llrref{LLRQ_LIBM_ERF_ERF_14}, @llrref{LLRQ_LIBM_ERF_ERF_15}
 * 3. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_ERF_ERF_01}
 *    1. Set @p i to @p{((uint32_t)hx >> 31) << 1}.
 *    2. Return @p{(double)(1 - i) + one / x}.
 * 4. If @p ix is less than @p{0x3feb0000}: @llrref{LLRQ_LIBM_ERF_ERF_02},
 *    @llrref{LLRQ_LIBM_ERF_ERF_03}, @llrref{LLRQ_LIBM_ERF_ERF_04}
 *    1. If @p ix is less than @p{0x3e300000}: @llrref{LLRQ_LIBM_ERF_ERF_02},
 *       @llrref{LLRQ_LIBM_ERF_ERF_03}
 *       1. If @p ix is less than @p{0x00800000}: @llrref{LLRQ_LIBM_ERF_ERF_02}
 *          1. Return @p{0.125 * (8.0 * x + efx8 * x)}.
 *       2. Return @p{x + efx * x}. @llrref{LLRQ_LIBM_ERF_ERF_03}
 *    2. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_ERF_ERF_04}
 *    3. Set @p r to @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)))}.
 *       @llrref{LLRQ_LIBM_ERF_ERF_04}
 *    4. Set @p s to @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z *
 *       qq5))))}. @llrref{LLRQ_LIBM_ERF_ERF_04}
 *    5. Set @p y to @p{r / s}. @llrref{LLRQ_LIBM_ERF_ERF_04}
 *    6. Return @p{x + x * y}. @llrref{LLRQ_LIBM_ERF_ERF_04}
 * 5. If @p ix is less than @p{0x3ff40000}: @llrref{LLRQ_LIBM_ERF_ERF_05},
 *    @llrref{LLRQ_LIBM_ERF_ERF_06}, @llrref{LLRQ_LIBM_ERF_ERF_07}
 *    1. Set @p s to @p{fabs(x) - one}. @llrref{LLRQ_LIBM_ERF_ERF_05}
 *    2. Set @p P to @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s *
 *       (pa5 + s * pa6)))))}. @llrref{LLRQ_LIBM_ERF_ERF_05}
 *    3. Set @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s *
 *       (qa5 + s * qa6)))))}. @llrref{LLRQ_LIBM_ERF_ERF_05}
 *    4. If @p hx is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_ERF_ERF_06}
 *       1. Return @p{erx + P / Q}.
 *    5. Otherwise: @llrref{LLRQ_LIBM_ERF_ERF_07}
 *       1. Return @p{-erx - P / Q}.
 * 6. If @p ix is greater than or equal to @p{0x40180000}:
 *    @llrref{LLRQ_LIBM_ERF_ERF_08}, @llrref{LLRQ_LIBM_ERF_ERF_09}
 *    1. If @p hx is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_ERF_ERF_08}
 *       1. Return @p{one - tiny}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_ERF_ERF_09}
 *       1. Return @p{tiny - one}.
 * 7. Call @p fabs() with the argument @p x, and store the result in @p x.
 *    @llrref{LLRQ_LIBM_ERF_ERF_10}
 * 8. Set @p s to @p{one / (x * x)}. @llrref{LLRQ_LIBM_ERF_ERF_10}
 * 9. If @p ix is less than @p{0x4006DB6E}: @llrref{LLRQ_LIBM_ERF_ERF_11}
 *    1. Set @p R to
 *       @p{ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 + s *
 *       (ra6 + s * ra7))))))}.
 *    2. Set @p S to
 *       @p{one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s * (sa5 + s *
 *       (sa6 + s * (sa7 + s * sa8)))))))}.
 * 10. Otherwise: @llrref{LLRQ_LIBM_ERF_ERF_12}
 *     1. Set @p R to @p{rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s *
 *        (rb5 + s * rb6)))))}.
 *     2. Set @p S to
 *        @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (sb5 + s *
 *        (sb6 + s * sb7))))))}.
 * 11. Set @p z to @p x. @llrref{LLRQ_LIBM_ERF_ERF_13}
 * 12. Use the macro @p SET_LOW_WORD() with the arguments @p z and @p 0.
 *     @llrref{LLRQ_LIBM_ERF_ERF_13}
 * 13. Set @p r to
 *     @p{__ieee754_exp(-z * z - 0.5625) * __ieee754_exp((z - x) * (z + x) + R /
 *     S)}. @llrref{LLRQ_LIBM_ERF_ERF_13}
 * 14. If @p hx is greater than or equal to @p 0: @llrref{LLRQ_LIBM_ERF_ERF_14}
 *     1. Return @p{one - r / x}.
 * 15. Otherwise: @llrref{LLRQ_LIBM_ERF_ERF_15}
 *     1. Return @p{r / x - one}.
 *
 * @calls
 * - fabs()
 * - `__ieee754_exp()`
 */
double
erf(double x)
{
	int32_t hx,ix,i;
	double R,S,P,Q,s,y,z,r;
	GET_HIGH_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix >= 0x7ff00000) {		/* erf(nan)=nan */
	    i = ((uint32_t)hx >> 31) << 1;
	    return (double)(1 - i) + one / x;	/* erf(+-inf)=+-1 */
	}

	if(ix < 0x3feb0000) {		/* |x|<0.84375 */
	    if(ix < 0x3e300000) { 	/* |x|<2**-28 */
	        if (ix < 0x00800000) {
		    return 0.125 * (8.0 * x + efx8 * x);  /*avoid underflow */
		}
		return x + efx * x;
	    }
	    z = x * x;
	    r = pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)));
	    s = one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))));
	    y = r / s;
	    return x + x * y;
	}
	if(ix < 0x3ff40000) {		/* 0.84375 <= |x| < 1.25 */
	    s = fabs(x) - one;
	    P = pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 +
		s * pa6)))));
	    Q = one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s * (qa5 +
		s * qa6)))));
	    if(hx >= 0) {
		return erx + P / Q;
	    } else {
		return -erx - P / Q;
	    }
	}
	if (ix >= 0x40180000) {		/* inf>|x|>=6 */
	    if(hx >= 0) {
		return one - tiny;
	    } else {
		return tiny - one;
	    }
	}
	x = fabs(x);
 	s = one / (x * x);
	if(ix < 0x4006DB6E) {	/* |x| < 1/0.35 */
	    R = ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (
				ra5 + s * (ra6 + s * ra7))))));
	    S = one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s * (
				sa5 + s * (sa6 + s * (sa7 + s * sa8)))))));
	} else {	/* |x| >= 1/0.35 */
	    R = rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (
				rb5 + s * rb6)))));
	    S = one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (
				sb5 + s * (sb6 + s * sb7))))));
	}
	z = x;
	SET_LOW_WORD(z,0);
	r = __ieee754_exp(-z * z - 0.5625) *
	    __ieee754_exp((z - x) * (z + x) + R / S);
	if(hx >= 0) {
	    return one - r / x;
	} else {
	    return  r / x - one;
	}
}

/**
 * @funcname erfc
 *
 * @description
 * Computes the complementary error function of x (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The complementary error function of x.
 *
 * @globals
 * @table
 * @row{erx, const double, A constant of the algorithm}
 * @row{half, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{pa0, const double, A constant of the algorithm}
 * @row{pa1, const double, A constant of the algorithm}
 * @row{pa2, const double, A constant of the algorithm}
 * @row{pa3, const double, A constant of the algorithm}
 * @row{pa4, const double, A constant of the algorithm}
 * @row{pa5, const double, A constant of the algorithm}
 * @row{pa6, const double, A constant of the algorithm}
 * @row{pp0, const double, A constant of the algorithm}
 * @row{pp1, const double, A constant of the algorithm}
 * @row{pp2, const double, A constant of the algorithm}
 * @row{pp3, const double, A constant of the algorithm}
 * @row{pp4, const double, A constant of the algorithm}
 * @row{qa1, const double, A constant of the algorithm}
 * @row{qa2, const double, A constant of the algorithm}
 * @row{qa3, const double, A constant of the algorithm}
 * @row{qa4, const double, A constant of the algorithm}
 * @row{qa5, const double, A constant of the algorithm}
 * @row{qa6, const double, A constant of the algorithm}
 * @row{qq1, const double, A constant of the algorithm}
 * @row{qq2, const double, A constant of the algorithm}
 * @row{qq3, const double, A constant of the algorithm}
 * @row{qq4, const double, A constant of the algorithm}
 * @row{qq5, const double, A constant of the algorithm}
 * @row{ra0, const double, A constant of the algorithm}
 * @row{ra1, const double, A constant of the algorithm}
 * @row{ra2, const double, A constant of the algorithm}
 * @row{ra3, const double, A constant of the algorithm}
 * @row{ra4, const double, A constant of the algorithm}
 * @row{ra5, const double, A constant of the algorithm}
 * @row{ra6, const double, A constant of the algorithm}
 * @row{ra7, const double, A constant of the algorithm}
 * @row{rb0, const double, A constant of the algorithm}
 * @row{rb1, const double, A constant of the algorithm}
 * @row{rb2, const double, A constant of the algorithm}
 * @row{rb3, const double, A constant of the algorithm}
 * @row{rb4, const double, A constant of the algorithm}
 * @row{rb5, const double, A constant of the algorithm}
 * @row{rb6, const double, A constant of the algorithm}
 * @row{sa1, const double, A constant of the algorithm}
 * @row{sa2, const double, A constant of the algorithm}
 * @row{sa3, const double, A constant of the algorithm}
 * @row{sa4, const double, A constant of the algorithm}
 * @row{sa5, const double, A constant of the algorithm}
 * @row{sa6, const double, A constant of the algorithm}
 * @row{sa7, const double, A constant of the algorithm}
 * @row{sa8, const double, A constant of the algorithm}
 * @row{sb1, const double, A constant of the algorithm}
 * @row{sb2, const double, A constant of the algorithm}
 * @row{sb3, const double, A constant of the algorithm}
 * @row{sb4, const double, A constant of the algorithm}
 * @row{sb5, const double, A constant of the algorithm}
 * @row{sb6, const double, A constant of the algorithm}
 * @row{sb7, const double, A constant of the algorithm}
 * @row{tiny, const double, A constant of the algorithm}
 * @row{two, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{P, double, A temporary of the computation}
 * @row{Q, double, A temporary of the computation}
 * @row{R, double, A temporary of the computation}
 * @row{S, double, A temporary of the computation}
 * @row{hx, int32_t, The high word of x}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{r, double, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{y, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ERF_ERFC_01}: If @p x is finite and not zero, @p erfc()
 *   shall return the complementary error function of @p x within 3 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ERF_ERFC_02, LLRQ_LIBM_ERF_ERFC_03,
 *     LLRQ_LIBM_ERF_ERFC_04, LLRQ_LIBM_ERF_ERFC_05, LLRQ_LIBM_ERF_ERFC_06,
 *     LLRQ_LIBM_ERF_ERFC_07, LLRQ_LIBM_ERF_ERFC_08, LLRQ_LIBM_ERF_ERFC_09,
 *     LLRQ_LIBM_ERF_ERFC_10, LLRQ_LIBM_ERF_ERFC_11, LLRQ_LIBM_ERF_ERFC_12,
 *     LLRQ_LIBM_ERF_ERFC_13, LLRQ_LIBM_ERF_ERFC_14, LLRQ_LIBM_ERF_ERFC_15,
 *     LLRQ_LIBM_ERF_ERFC_16, LLRQ_LIBM_ERF_ERFC_17}
 * - @hlrid{HLRQ_LIBM_ERF_ERFC_02}: If @p x is +0 or -0, @p erfc() shall
 *   return 1.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERF_ERFC_02}
 * - @hlrid{HLRQ_LIBM_ERF_ERFC_03}: If @p x is +infinity, @p erfc() shall return
 *   +0.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERF_ERFC_01}
 * - @hlrid{HLRQ_LIBM_ERF_ERFC_04}: If @p x is -infinity, @p erfc() shall
 *   return 2.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERF_ERFC_01}
 * - @hlrid{HLRQ_LIBM_ERF_ERFC_05}: If @p x is a NaN, @p erfc() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERF_ERFC_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ERF_ERFC_01}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x7ff00000} (@p x is an infinity or a NaN),
 *   @p erfc() shall return @p{(double)(((uint32_t)hx >> 31) << 1) + one / x},
 *   with @p hx the high word of @p x.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_03, HLRQ_LIBM_ERF_ERFC_04,
 *     HLRQ_LIBM_ERF_ERFC_05}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_02}: If @p ix is less than @p{0x3c700000},
 *   @p erfc() shall return @p{one - x}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01, HLRQ_LIBM_ERF_ERFC_02}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_03}: If @p ix is at least @p{0x3c700000} and less
 *   than @p{0x3feb0000}, @p erfc() shall set @p z to @p{x * x}, @p r to
 *   @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)))}, @p s to
 *   @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))))} and @p y
 *   to @p{r / s}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_04}: If @p ix is at least @p{0x3c700000} and less
 *   than @p{0x3feb0000} and @p hx, the high word of @p x, is less than
 *   @p{0x3fd00000}, @p erfc() shall return @p{one - (x + x * y)}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_05}: If @p ix is at least @p{0x3c700000} and less
 *   than @p{0x3feb0000} and @p hx is at least @p{0x3fd00000}, @p erfc() shall
 *   set @p r to @p{x * y}, add @p{(x - half)} to @p r and return @p{half - r}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_06}: If @p ix is at least @p{0x3feb0000} and less
 *   than @p{0x3ff40000}, @p erfc() shall call @p fabs() once with @p x and set
 *   @p s to its result minus @p one, @p P to
 *   @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 + s *
 *   pa6)))))} and @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 +
 *   s * (qa5 + s * qa6)))))}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_07}: If @p ix is at least @p{0x3feb0000} and less
 *   than @p{0x3ff40000} and @p hx is not less than 0, @p erfc() shall set @p z
 *   to @p{one - erx} and return @p{z - P / Q}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_08}: If @p ix is at least @p{0x3feb0000} and less
 *   than @p{0x3ff40000} and @p hx is less than 0, @p erfc() shall set @p z to
 *   @p{erx + P / Q} and return @p{one + z}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_09}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x403c0000}, @p erfc() shall call @p fabs() once with @p x, store
 *   its result in @p x and set @p s to @p{one / (x * x)}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_10}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x4006DB6D}, @p erfc() shall set @p R to
 *   @p{ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 + s * (ra6 +
 *   s * ra7))))))} and @p S to @p{one + s * (sa1 + s * (sa2 + s * (sa3 + s *
 *   (sa4 + s * (sa5 + s * (sa6 + s * (sa7 + s * sa8)))))))}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_11}: If @p ix is at least @p{0x40180000} and less
 *   than @p{0x403c0000} and @p hx is less than 0, @p erfc() shall return
 *   @p{two - tiny}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_12}: If @p ix is at least @p{0x4006DB6D} and less
 *   than @p{0x403c0000}, and either @p hx is not less than 0 or @p ix is less
 *   than @p{0x40180000}, @p erfc() shall set @p R to
 *   @p{rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (rb5 + s *
 *   rb6)))))} and @p S to @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 +
 *   s * (sb5 + s * (sb6 + s * sb7))))))}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_13}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x403c0000}, and either @p hx is not less than 0 or @p ix is less
 *   than @p{0x40180000}, @p erfc() shall set @p z to @p x with its low word 0
 *   and @p r to the product of the results of @p{__ieee754_exp()} called once
 *   with @p{-z * z - 0.5625} and once with @p{(z - x) * (z + x) + R / S}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_14}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x403c0000} and @p hx is greater than 0, @p erfc() shall return
 *   @p{r / x}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_15}: If @p ix is at least @p{0x3ff40000} and less
 *   than @p{0x40180000} and @p hx is less than 0, @p erfc() shall return
 *   @p{two - r / x}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_16}: If @p ix is at least @p{0x403c0000} and less
 *   than @p{0x7ff00000} and @p hx is greater than 0, @p erfc() shall return
 *   @p{tiny * tiny}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 * - @llrid{LLRQ_LIBM_ERF_ERFC_17}: If @p ix is at least @p{0x403c0000} and less
 *   than @p{0x7ff00000} and @p hx is less than 0, @p erfc() shall return
 *   @p{two - tiny}.
 *   @traced_from{HLRQ_LIBM_ERF_ERFC_01}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ERF_ERFC_01}, @llrref{LLRQ_LIBM_ERF_ERFC_02},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_03}, @llrref{LLRQ_LIBM_ERF_ERFC_04},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_05}, @llrref{LLRQ_LIBM_ERF_ERFC_06},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_07}, @llrref{LLRQ_LIBM_ERF_ERFC_08},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_09}, @llrref{LLRQ_LIBM_ERF_ERFC_10},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_11}, @llrref{LLRQ_LIBM_ERF_ERFC_12},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_13}, @llrref{LLRQ_LIBM_ERF_ERFC_14},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_15}, @llrref{LLRQ_LIBM_ERF_ERFC_16},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_17}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_ERF_ERFC_01},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_02}, @llrref{LLRQ_LIBM_ERF_ERFC_03},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_04}, @llrref{LLRQ_LIBM_ERF_ERFC_05},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_06}, @llrref{LLRQ_LIBM_ERF_ERFC_07},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_08}, @llrref{LLRQ_LIBM_ERF_ERFC_09},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_10}, @llrref{LLRQ_LIBM_ERF_ERFC_11},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_12}, @llrref{LLRQ_LIBM_ERF_ERFC_13},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_14}, @llrref{LLRQ_LIBM_ERF_ERFC_15},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_16}, @llrref{LLRQ_LIBM_ERF_ERFC_17}
 * 3. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_ERF_ERFC_01}
 *    1. Return @p{(double)(((uint32_t)hx >> 31) << 1) + one / x}.
 * 4. If @p ix is less than @p{0x3feb0000}: @llrref{LLRQ_LIBM_ERF_ERFC_02},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_03}, @llrref{LLRQ_LIBM_ERF_ERFC_04},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_05}
 *    1. If @p ix is less than @p{0x3c700000}: @llrref{LLRQ_LIBM_ERF_ERFC_02}
 *       1. Return @p{one - x}.
 *    2. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_ERF_ERFC_03}
 *    3. Set @p r to @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)))}.
 *       @llrref{LLRQ_LIBM_ERF_ERFC_03}
 *    4. Set @p s to @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z *
 *       qq5))))}. @llrref{LLRQ_LIBM_ERF_ERFC_03}
 *    5. Set @p y to @p{r / s}. @llrref{LLRQ_LIBM_ERF_ERFC_03}
 *    6. If @p hx is less than @p{0x3fd00000}: @llrref{LLRQ_LIBM_ERF_ERFC_04}
 *       1. Return @p{one - (x + x * y)}.
 *    7. Otherwise: @llrref{LLRQ_LIBM_ERF_ERFC_05}
 *       1. Set @p r to @p{x * y}.
 *       2. Add @p{(x - half)} to @p r.
 *       3. Return @p{half - r}.
 * 5. If @p ix is less than @p{0x3ff40000}: @llrref{LLRQ_LIBM_ERF_ERFC_06},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_07}, @llrref{LLRQ_LIBM_ERF_ERFC_08}
 *    1. Set @p s to @p{fabs(x) - one}. @llrref{LLRQ_LIBM_ERF_ERFC_06}
 *    2. Set @p P to @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s *
 *       (pa5 + s * pa6)))))}. @llrref{LLRQ_LIBM_ERF_ERFC_06}
 *    3. Set @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s *
 *       (qa5 + s * qa6)))))}. @llrref{LLRQ_LIBM_ERF_ERFC_06}
 *    4. If @p hx is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_ERF_ERFC_07}
 *       1. Set @p z to @p{one - erx}.
 *       2. Return @p{z - P / Q}.
 *    5. Otherwise: @llrref{LLRQ_LIBM_ERF_ERFC_08}
 *       1. Set @p z to @p{erx + P / Q}.
 *       2. Return @p{one + z}.
 * 6. If @p ix is less than @p{0x403c0000}: @llrref{LLRQ_LIBM_ERF_ERFC_09},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_10}, @llrref{LLRQ_LIBM_ERF_ERFC_11},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_12}, @llrref{LLRQ_LIBM_ERF_ERFC_13},
 *    @llrref{LLRQ_LIBM_ERF_ERFC_14}, @llrref{LLRQ_LIBM_ERF_ERFC_15}
 *    1. Call @p fabs() with the argument @p x, and store the result in @p x.
 *       @llrref{LLRQ_LIBM_ERF_ERFC_09}
 *    2. Set @p s to @p{one / (x * x)}. @llrref{LLRQ_LIBM_ERF_ERFC_09}
 *    3. If @p ix is less than @p{0x4006DB6D}: @llrref{LLRQ_LIBM_ERF_ERFC_10}
 *       1. Set @p R to @p{ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s *
 *          ( ra5 + s * (ra6 + s * ra7))))))}.
 *       2. Set @p S to @p{one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s *
 *          ( sa5 + s * (sa6 + s * (sa7 + s * sa8)))))))}.
 *    4. Otherwise: @llrref{LLRQ_LIBM_ERF_ERFC_11},
 *       @llrref{LLRQ_LIBM_ERF_ERFC_12}
 *       1. If @p hx is less than @p 0 and @p ix is greater than or equal to
 *          @p{0x40180000}: @llrref{LLRQ_LIBM_ERF_ERFC_11}
 *          1. Return @p{two - tiny}.
 *       2. Set @p R to @p{rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s *
 *          ( rb5 + s * rb6)))))}. @llrref{LLRQ_LIBM_ERF_ERFC_12}
 *       3. Set @p S to @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s *
 *          ( sb5 + s * (sb6 + s * sb7))))))}. @llrref{LLRQ_LIBM_ERF_ERFC_12}
 *    5. Set @p z to @p x. @llrref{LLRQ_LIBM_ERF_ERFC_13}
 *    6. Use the macro @p SET_LOW_WORD() with the arguments @p z and @p 0.
 *       @llrref{LLRQ_LIBM_ERF_ERFC_13}
 *    7. Set @p r to
 *       @p{__ieee754_exp(-z * z - 0.5625) * __ieee754_exp((z - x) * (z + x) +
 *       R / S)}. @llrref{LLRQ_LIBM_ERF_ERFC_13}
 *    8. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_ERF_ERFC_14}
 *       1. Return @p{r / x}.
 *    9. Otherwise: @llrref{LLRQ_LIBM_ERF_ERFC_15}
 *       1. Return @p{two - r / x}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_ERF_ERFC_16}, @llrref{LLRQ_LIBM_ERF_ERFC_17}
 *    1. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_ERF_ERFC_16}
 *       1. Return @p{tiny * tiny}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_ERF_ERFC_17}
 *       1. Return @p{two - tiny}.
 *
 * @calls
 * - fabs()
 * - `__ieee754_exp()`
 */
double
erfc(double x)
{
	int32_t hx,ix;
	double R,S,P,Q,s,y,z,r;
	GET_HIGH_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix >= 0x7ff00000) {			/* erfc(nan)=nan */
						/* erfc(+-inf)=0,2 */
	    return (double)(((uint32_t)hx >> 31) << 1) + one / x;
	}

	if(ix < 0x3feb0000) {		/* |x|<0.84375 */
	    if(ix < 0x3c700000) {  	/* |x|<2**-56 */
		return one - x;
	    }
	    z = x * x;
	    r = pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)));
	    s = one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))));
	    y = r / s;
	    if(hx < 0x3fd00000) {  	/* x<1/4 */
		return one - (x + x * y);
	    } else {
		r = x * y;
		r += (x - half);
	        return half - r ;
	    }
	}
	if(ix < 0x3ff40000) {		/* 0.84375 <= |x| < 1.25 */
	    s = fabs(x) - one;
	    P = pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 +
		s * pa6)))));
	    Q = one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s * (qa5 +
		s * qa6)))));
	    if(hx >= 0) {
	        z = one - erx; return z - P / Q;
	    } else {
		z = erx + P / Q; return one + z;
	    }
	}
	if (ix < 0x403c0000) {		/* |x|<28 */
	    x = fabs(x);
 	    s = one / (x * x);
	    if(ix < 0x4006DB6D) {	/* |x| < 1/.35 ~ 2.857143*/
	        R = ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (
				ra5 + s * (ra6 + s * ra7))))));
	        S = one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s * (
				sa5 + s * (sa6 + s * (sa7 + s * sa8)))))));
	    } else {			/* |x| >= 1/.35 ~ 2.857143 */
		if(hx < 0 && ix >= 0x40180000) {
		    return two - tiny;/* x < -6 */
		}
	        R = rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (
				rb5 + s * rb6)))));
	        S = one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (
				sb5 + s * (sb6 + s * sb7))))));
	    }
	    z = x;
	    SET_LOW_WORD(z,0);
	r = __ieee754_exp(-z * z - 0.5625) *
	    __ieee754_exp((z - x) * (z + x) + R / S);
	    if(hx > 0) {
		return r / x;
	    } else {
		return two - r / x;
	    }
	} else {
	    if(hx > 0) {
		return tiny * tiny;
	    } else {
		return two - tiny;
	    }
	}
}
