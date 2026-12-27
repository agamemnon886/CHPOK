/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Copyright (c) 2008 Steven G. Kargl, David Schultz, Bruce D. Evans.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice 
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/ld128/k_cosl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld128/k_cosl.c: the code for the long double of arm64 (binary128,
 * whose leading bit is implicit), built for that architecture only, the code
 * for the other format being in libpok/libm/ld80/k_cosl.c; the first comment,
 * which pointed to k_cos.c, is left out; the file and the function have Doxygen
 * headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__kernel_cosl()} of libm for the long double of arm64 (FreeBSD msun, from
 * fdlibm of Sun Microsystems).
 */

#include <math.h>

#include "math_private.h"

/*
 * Domain [-0.7854, 0.7854], range ~[-1.17e-39, 1.19e-39]:
 * |cos(x) - c(x))| < 2**-129.3
 *
 * 113-bit precision requires more care than 64-bit precision, since
 * simple methods give a minimax polynomial with coefficient for x^2
 * that is 1 ulp below 0.5, but we want it to be precisely 0.5.  See
 * ../ld80/k_cosl.c for more details.
 */
static const double
one = 1.0;
static const long double
C1 = 4.16666666666666666666666666666666667e-02L,
C2 = -1.38888888888888888888888888888888834e-03L,
C3 = 2.48015873015873015873015873015446795e-05L,
C4 = -2.75573192239858906525573190949988493e-07L,
C5 = 2.08767569878680989792098886701451072e-09L,
C6 = -1.14707455977297247136657111139971865e-11L,
C7 = 4.77947733238738518870113294139830239e-14L,
C8 = -1.56192069685858079920640872925306403e-16L,
C9 = 4.11031762320473354032038893429515732e-19L,
C10 = -8.89679121027589608738005163931958096e-22L,
C11 = 1.61171797801314301767074036661901531e-24L,
C12 = -2.46748624357670948912574279501044295e-27L;

/**
 * @funcname __kernel_cosl
 *
 * @description
 * Computes the cosine of x + y, with y a tail below half an ulp of x, for a
 * magnitude up to about pi/4 (the kernel of sinl() and cosl()), for the long
 * double of arm64 (binary128, whose leading bit is implicit): the cosine of x
 * is approximated by a polynomial in x*x of degree 13 whose coefficient of x*x
 * is exactly -1/2 (an error below 2 raised to the power -129.3 on [-0.7854,
 * 0.7854], FreeBSD notes), computed as w + (((1 - w) - x*x/2) + (x*x*r - x*y))
 * with w = 1 - x*x/2, so that the rounding error of w is kept, -x*y being the
 * first term of the tail.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, reduced: its magnitude is at most
 *   about pi/4.}
 * @row{y, long double, [in] The tail of the argument, below half an ulp of
 *   @p x.}
 * @endtable
 *
 * @return The cosine of x + y.
 *
 * @globals
 * @table
 * @row{one, const double, 1.0}
 * @row{C1, const long double, The coefficient of x raised to the power 4}
 * @row{C2, const long double, The coefficient of x raised to the power 6}
 * @row{C3, const long double, The coefficient of x raised to the power 8}
 * @row{C4, const long double, The coefficient of x raised to the power 10}
 * @row{C5, const long double, The coefficient of x raised to the power 12}
 * @row{C6, const long double, The coefficient of x raised to the power 14}
 * @row{C7, const long double, The coefficient of x raised to the power 16}
 * @row{C8, const long double, The coefficient of x raised to the power 18}
 * @row{C9, const long double, The coefficient of x raised to the power 20}
 * @row{C10, const long double, The coefficient of x raised to the power 22}
 * @row{C11, const long double, The coefficient of x raised to the power 24}
 * @row{C12, const long double, The coefficient of x raised to the power 26}
 * @endtable
 *
 * @locals
 * @table
 * @row{hz, long double, Half of @p z}
 * @row{z, long double, The square of @p x}
 * @row{r, long double, The terms of the polynomial from x raised to the power
 *   4, divided by x*x}
 * @row{w, long double, 1 - @p hz}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_COSL_ARM64___KERNEL_COSL_01}: If @p y is 0 or less in
 *   magnitude than half an ulp of @p x, and the magnitude of @p x is not
 *   greater than 0.7854 (just above pi/4), @p{__kernel_cosl()} shall return the
 *   cosine of @p x + @p y within 1 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_COSL_ARM64___KERNEL_COSL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_COSL_ARM64___KERNEL_COSL_01}: @p{__kernel_cosl()} shall
 *   set @p z to @p{x * x}, @p r to @p{z * (C1 + z * (C2 + z * (C3 + z * (C4 +
 *   z * (C5 + z * (C6 + z * (C7 + z * (C8 + z * (C9 + z * (C10 + z * (C11 + z *
 *   C12)))))))))))}, @p hz to @p{0.5 * z} and @p w to @p{one - hz}, and return
 *   @p{w + (((one - w) - hz) + (z * r - x * y))}.
 *   @traced_from{HLRQ_LIBM_K_COSL_ARM64___KERNEL_COSL_01}
 *
 * @design
 * 1. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_COSL_ARM64___KERNEL_COSL_01}
 * 2. Set @p r to @p{z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * (C6 +
 *    z * (C7 + z * (C8 + z * (C9 + z * (C10 + z * (C11 + z * C12)))))))))))}.
 *    @llrref{LLRQ_LIBM_K_COSL_ARM64___KERNEL_COSL_01}
 * 3. Set @p hz to @p{0.5 * z}. @llrref{LLRQ_LIBM_K_COSL_ARM64___KERNEL_COSL_01}
 * 4. Set @p w to @p{one - hz}. @llrref{LLRQ_LIBM_K_COSL_ARM64___KERNEL_COSL_01}
 * 5. Return @p{w + (((one - w) - hz) + (z * r - x * y))}.
 *    @llrref{LLRQ_LIBM_K_COSL_ARM64___KERNEL_COSL_01}
 *
 * @calls
 * None.
 */
long double
__kernel_cosl(long double x, long double y)
{
	long double hz,z,r,w;

	z = x * x;
	r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * (C6 +
	    z * (C7 + z * (C8 + z * (C9 + z * (C10 + z * (C11 +
	    z * C12)))))))))));
	hz = 0.5 * z;
	w = one - hz;
	return w + (((one - w) - hz) + (z * r - x * y));
}
