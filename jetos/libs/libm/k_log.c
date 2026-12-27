/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-17: ported from FreeBSD
 * lib/msun/src/k_log.h (main, 2813ca7d2514): k_log1p(), a static inline
 * function of that header, is __kernel_log1p() of its own C file, declared in
 * math_private.h, for __ieee754_log10() and __ieee754_log2(); the file and the
 * function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * __kernel_log1p(f):
 * Return log(1+f) - f + f*f/2 for 1+f in ~[sqrt(2)/2, sqrt(2)].
 *
 * The caller reduces the argument, x = 2^k * (1+f) with
 * sqrt(2)/2 < 1+f < sqrt(2), and adds f - f*f/2 and k*log(2) in its base.
 *
 *	Let s = f/(2+f) ; based on log(1+f) = log(1+s) - log(1-s)
 *		 = 2s + 2/3 s**3 + 2/5 s**5 + .....,
 *	     	 = 2s + s*R
 *	A special Remez polynomial of degree 14 on [0,0.1716] approximates
 *	R, within 2**-58.45:
 *		        2      4      6      8      10      12      14
 *	    R(z) ~ Lg1*s +Lg2*s +Lg3*s +Lg4*s +Lg5*s  +Lg6*s  +Lg7*s
 *	Since 2s = f - s*f = f - hfsq + s*hfsq, where hfsq = f*f/2,
 *	log(1+f) = f - hfsq + s*(hfsq+R), and the function returns
 *	s*(hfsq+R).
 */

/**
 * @file
 * @p{__kernel_log1p()} of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include "math_private.h"

static const double
Lg1 = 6.666666666666735130e-01,  /* 3FE55555 55555593 */
Lg2 = 3.999999999940941908e-01,  /* 3FD99999 9997FA04 */
Lg3 = 2.857142874366239149e-01,  /* 3FD24924 94229359 */
Lg4 = 2.222219843214978396e-01,  /* 3FCC71C5 1D8E78AF */
Lg5 = 1.818357216161805012e-01,  /* 3FC74664 96CB03DE */
Lg6 = 1.531383769920937332e-01,  /* 3FC39A09 D078C69F */
Lg7 = 1.479819860511658591e-01;  /* 3FC2F112 DF3E5244 */

/**
 * @funcname __kernel_log1p
 *
 * @description
 * The natural logarithm of 1 plus @p f, minus @p f, plus half the square of
 * @p f, for 1 plus @p f in [sqrt(2)/2, sqrt(2)], computed as @p{s * (hfsq +
 * R)}, with @p s @p{f / (2 + f)}, @p hfsq @p{f * f / 2} and @p R a polynomial
 * of degree 14 in @p s; @p{__ieee754_log10()} and @p{__ieee754_log2()} add @p f
 * minus @p hfsq to it, in extra precision.
 *
 * @params
 * @table
 * @row{f, double, [in] The argument.}
 * @endtable
 *
 * @return The natural logarithm of 1 plus @p f, minus @p f, plus half the
 * square of @p f.
 *
 * @globals
 * @table
 * @row{Lg1, const double, A coefficient of the polynomial}
 * @row{Lg2, const double, A coefficient of the polynomial}
 * @row{Lg3, const double, A coefficient of the polynomial}
 * @row{Lg4, const double, A coefficient of the polynomial}
 * @row{Lg5, const double, A coefficient of the polynomial}
 * @row{Lg6, const double, A coefficient of the polynomial}
 * @row{Lg7, const double, A coefficient of the polynomial}
 * @endtable
 *
 * @locals
 * @table
 * @row{R, double, The polynomial in s}
 * @row{hfsq, double, Half the square of f}
 * @row{s, double, f/(2+f)}
 * @row{t1, double, The terms of R of even degree in z}
 * @row{t2, double, The terms of R of odd degree in z}
 * @row{w, double, The square of z}
 * @row{z, double, The square of s}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}: If 1 plus @p f is in [sqrt(2)/2,
 *   sqrt(2)], @p{__kernel_log1p()} shall return the natural logarithm of 1 plus
 *   @p f, minus @p f, plus half the square of @p f, with an error of at most
 *   0.25 ulp of @p f when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_008, SRQ_LIBM_EXP_010, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}: @p{__kernel_log1p()} shall
 *   return @p{s * (hfsq + R)}, with @p s @p{f / (2.0 + f)}, @p z @p{s * s},
 *   @p w @p{z * z}, @p t1 @p{w * (Lg2 + w * (Lg4 + w * Lg6))}, @p t2 @p{z *
 *   (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)))}, @p R @p{t2 + t1} and @p hfsq
 *   @p{0.5 * f * f}.
 *   @traced_from{HLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 *
 * @design
 * 1. Set @p s to @p{f / (2.0 + f)}. @llrref{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 * 2. Set @p z to @p{s * s}. @llrref{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 * 3. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 * 4. Set @p t1 to @p{w * (Lg2 + w * (Lg4 + w * Lg6))}.
 *    @llrref{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 * 5. Set @p t2 to @p{z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)))}.
 *    @llrref{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 * 6. Set @p R to @p{t2 + t1}. @llrref{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 * 7. Set @p hfsq to @p{0.5 * f * f}. @llrref{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 * 8. Return @p{s * (hfsq + R)}. @llrref{LLRQ_LIBM_K_LOG___KERNEL_LOG1P_01}
 *
 * @calls
 * None.
 */
double
__kernel_log1p(double f)
{
	double hfsq,s,z,R,w,t1,t2;

 	s = f / (2.0 + f);
	z = s * s;
	w = z * z;
	t1 = w * (Lg2 + w * (Lg4 + w * Lg6));
	t2 = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)));
	R = t2 + t1;
	hfsq = 0.5 * f * f;
	return s * (hfsq + R);
}
