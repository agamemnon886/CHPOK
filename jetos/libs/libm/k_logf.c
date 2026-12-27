/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-17: ported from FreeBSD
 * lib/msun/src/k_logf.h (main, 2813ca7d2514): k_log1pf(), a static inline
 * function of that header, is __kernel_log1pf() of its own C file, declared in
 * math_private.h, for __ieee754_log10f(); the file and the function have
 * Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * Float version of __kernel_log1p() (k_log.c), see it for the method:
 * returns log(1+f) - f + f*f/2 for 1+f in ~[sqrt(2)/2, sqrt(2)].
 */

/**
 * @file
 * @p{__kernel_log1pf()} of libm (FreeBSD msun, from fdlibm of Sun
 * Microsystems).
 */

#include "math_private.h"

static const float
/* |(log(1+s)-log(1-s))/s - Lg(s)| < 2**-34.24 (~[-4.95e-11, 4.97e-11]). */
Lg1 = 0xaaaaaa.0p-24,	/* 0.66666662693 */
Lg2 = 0xccce13.0p-25,	/* 0.40000972152 */
Lg3 = 0x91e9ee.0p-25,	/* 0.28498786688 */
Lg4 = 0xf89e26.0p-26;	/* 0.24279078841 */

/**
 * @funcname __kernel_log1pf
 *
 * @description
 * The natural logarithm of 1 plus @p f, minus @p f, plus half the square of
 * @p f, for 1 plus @p f in [sqrt(2)/2, sqrt(2)], computed as @p{s * (hfsq +
 * R)}, with @p s @p{f / (2 + f)}, @p hfsq @p{f * f / 2} and @p R a polynomial
 * of degree 8 in @p s; @p{__ieee754_log10f()} adds @p f minus @p hfsq to it, in
 * extra precision.
 *
 * @params
 * @table
 * @row{f, float, [in] The argument.}
 * @endtable
 *
 * @return The natural logarithm of 1 plus @p f, minus @p f, plus half the
 * square of @p f.
 *
 * @globals
 * @table
 * @row{Lg1, const float, A coefficient of the polynomial}
 * @row{Lg2, const float, A coefficient of the polynomial}
 * @row{Lg3, const float, A coefficient of the polynomial}
 * @row{Lg4, const float, A coefficient of the polynomial}
 * @endtable
 *
 * @locals
 * @table
 * @row{R, float, The polynomial in s}
 * @row{hfsq, float, Half the square of f}
 * @row{s, float, f/(2+f)}
 * @row{t1, float, The terms of R of even degree in z}
 * @row{t2, float, The terms of R of odd degree in z}
 * @row{w, float, The square of z}
 * @row{z, float, The square of s}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}: If 1 plus @p f is in
 *   [sqrt(2)/2, sqrt(2)], @p{__kernel_log1pf()} shall return the natural
 *   logarithm of 1 plus @p f, minus @p f, plus half the square of @p f, with an
 *   error of at most 0.25 ulp of @p f when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_EXP_008, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}: @p{__kernel_log1pf()} shall
 *   return @p{s * (hfsq + R)}, with @p s @p{f / ((float)2.0 + f)}, @p z @p{s *
 *   s}, @p w @p{z * z}, @p t1 @p{w * (Lg2 + w * Lg4)}, @p t2 @p{z * (Lg1 + w *
 *   Lg3)}, @p R @p{t2 + t1} and @p hfsq @p{(float)0.5 * f * f}.
 *   @traced_from{HLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 *
 * @design
 * 1. Set @p s to @p{f / ((float)2.0 + f)}.
 *    @llrref{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 * 2. Set @p z to @p{s * s}. @llrref{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 * 3. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 * 4. Set @p t1 to @p{w * (Lg2 + w * Lg4)}.
 *    @llrref{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 * 5. Set @p t2 to @p{z * (Lg1 + w * Lg3)}.
 *    @llrref{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 * 6. Set @p R to @p{t2 + t1}. @llrref{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 * 7. Set @p hfsq to @p{(float)0.5 * f * f}.
 *    @llrref{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 * 8. Return @p{s * (hfsq + R)}. @llrref{LLRQ_LIBM_K_LOGF___KERNEL_LOG1PF_01}
 *
 * @calls
 * None.
 */
float
__kernel_log1pf(float f)
{
	float hfsq,s,z,R,w,t1,t2;

 	s = f / ((float)2.0 + f);
	z = s * s;
	w = z * z;
	t1 = w * (Lg2 + w * Lg4);
	t2 = z * (Lg1 + w * Lg3);
	R = t2 + t1;
	hfsq = (float)0.5 * f * f;
	return s * (hfsq + R);
}
