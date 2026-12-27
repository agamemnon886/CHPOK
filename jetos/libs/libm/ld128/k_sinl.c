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
 * lib/msun/ld128/k_sinl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld128/k_sinl.c: the code for the long double of arm64 (binary128,
 * whose leading bit is implicit), built for that architecture only, the code
 * for the other format being in libpok/libm/ld80/k_sinl.c; the first comment,
 * which pointed to k_sin.c, is left out; the file and the function have Doxygen
 * headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__kernel_sinl()} of libm for the long double of arm64 (FreeBSD msun, from
 * fdlibm of Sun Microsystems).
 */

#include <math.h>

#include "math_private.h"

static const double
half = 0.5;

/*
 * Domain [-0.7854, 0.7854], range ~[-1.53e-37, 1.659e-37]
 * |sin(x)/x - s(x)| < 2**-122.1
 *
 * See ../ld80/k_cosl.c for more details about the polynomial.
 */
static const long double
S1 = -0.16666666666666666666666666666666666606732416116558L,
S2 = 0.0083333333333333333333333333333331135404851288270047L,
S3 = -0.00019841269841269841269841269839935785325638310428717L,
S4 = 0.27557319223985890652557316053039946268333231205686e-5L,
S5 = -0.25052108385441718775048214826384312253862930064745e-7L,
S6 = 0.16059043836821614596571832194524392581082444805729e-9L,
S7 = -0.76471637318198151807063387954939213287488216303768e-12L,
S8 = 0.28114572543451292625024967174638477283187397621303e-14L;

static const double
S9 = -0.82206352458348947812512122163446202498005154296863e-17,
S10 = 0.19572940011906109418080609928334380560135358385256e-19,
S11 = -0.38680813379701966970673724299207480965452616911420e-22,
S12 = 0.64038150078671872796678569586315881020659912139412e-25;

/**
 * @funcname __kernel_sinl
 *
 * @description
 * Computes the sine of x + y, with y a tail below half an ulp of x, for a
 * magnitude up to about pi/4 (the kernel of sinl() and cosl()), for the long
 * double of arm64 (binary128, whose leading bit is implicit): sin(x)/x is
 * approximated by a polynomial in x*x of degree 12 (an error below 2 raised to
 * the power -122.1 on [-0.7854, 0.7854], FreeBSD notes), x + x*x*x*(S1 +
 * x*x*r), and when iy is not 0 the tail adds y times the cosine of x, its first
 * terms y - x*x*y/2.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, reduced: its magnitude is at most
 *   about pi/4.}
 * @row{y, long double, [in] The tail of the argument, below half an ulp of
 *   @p x.}
 * @row{iy, int, [in] 0 if @p y is 0 (it is then left out), 1 if it is not.}
 * @endtable
 *
 * @return The sine of x + y.
 *
 * @globals
 * @table
 * @row{half, const double, 0.5}
 * @row{S1, const long double, The coefficient of x raised to the power 3}
 * @row{S2, const long double, The coefficient of x raised to the power 5}
 * @row{S3, const long double, The coefficient of x raised to the power 7}
 * @row{S4, const long double, The coefficient of x raised to the power 9}
 * @row{S5, const long double, The coefficient of x raised to the power 11}
 * @row{S6, const long double, The coefficient of x raised to the power 13}
 * @row{S7, const long double, The coefficient of x raised to the power 15}
 * @row{S8, const long double, The coefficient of x raised to the power 17}
 * @row{S9, const double, The coefficient of x raised to the power 19}
 * @row{S10, const double, The coefficient of x raised to the power 21}
 * @row{S11, const double, The coefficient of x raised to the power 23}
 * @row{S12, const double, The coefficient of x raised to the power 25}
 * @endtable
 *
 * @locals
 * @table
 * @row{z, long double, The square of @p x}
 * @row{r, long double, The terms of the polynomial from x raised to the power
 *   5, divided by that power}
 * @row{v, long double, The cube of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_01}: If @p y is 0 or less in
 *   magnitude than half an ulp of @p x, and the magnitude of @p x is not
 *   greater than 0.7854 (just above pi/4) and @p y is 0 if @p iy is 0,
 *   @p{__kernel_sinl()} shall return the sine of @p x + @p y within 1 ulp of
 *   the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_01,
 *     LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_02,
 *     LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_01}: @p{__kernel_sinl()} shall
 *   set @p z to @p{x * x}, @p v to @p{z * x} and @p r to
 *   @p{S2 + z * (S3 + z * (S4 + z * (S5 + z * (S6 + z * (S7 + z * (S8 +
 *   z * (S9 + z * (S10 + z * (S11 + z * S12)))))))))}.
 *   @traced_from{HLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_01}
 * - @llrid{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_02}: If @p iy is 0,
 *   @p{__kernel_sinl()} shall return @p{x + v * (S1 + z * r)}.
 *   @traced_from{HLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_01}
 * - @llrid{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_03}: If @p iy is not 0,
 *   @p{__kernel_sinl()} shall return @p{x - ((z * (half * y - v * r) - y) - v *
 *   S1)}.
 *   @traced_from{HLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_01}
 *
 * @design
 * 1. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_01},
 *    @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_02},
 *    @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_03}
 * 2. Set @p v to @p{z * x}. @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_01},
 *    @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_02},
 *    @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_03}
 * 3. Set @p r to @p{S2 + z * (S3 + z * (S4 + z * (S5 + z * (S6 + z * (S7 + z *
 *    (S8 + z * (S9 + z * (S10 + z * (S11 + z * S12)))))))))}.
 *    @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_01},
 *    @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_02},
 *    @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_03}
 * 4. If @p iy is equal to @p 0:
 *    @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_02}
 *    1. Return @p{x + v * (S1 + z * r)}.
 * 5. Otherwise: @llrref{LLRQ_LIBM_K_SINL_ARM64___KERNEL_SINL_03}
 *    1. Return @p{x - ((z * (half * y - v * r) - y) - v * S1)}.
 *
 * @calls
 * None.
 */
long double
__kernel_sinl(long double x, long double y, int iy)
{
	long double z,r,v;

	z = x * x;
	v = z * x;
	r = S2 + z * (S3 + z * (S4 + z * (S5 + z * (S6 + z * (S7 + z * (S8 +
	    z * (S9 + z * (S10 + z * (S11 + z * S12)))))))));
	if(iy == 0) {
	    return x + v * (S1 + z * r);
	} else {
	    return x - ((z * (half * y - v * r) - y) - v * S1);
	}
}
