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
 * lib/msun/ld80/k_sinl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as ld80/k_sinl.c: the code for the long double of x86_64 (the 80-bit extended
 * format, whose leading bit is explicit), built for that architecture only, the
 * code for the other format being in libpok/libm/ld128/k_sinl.c; the switch for
 * amd64 and i386 is resolved to its branch for x86_64, whose constants are sums
 * of two volatile doubles: the macros that stood for the sums (S1) are written
 * out where they are used; the first comment, which pointed to k_sin.c, is left
 * out; the file and the function have Doxygen headers, with their requirements.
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
 * @p{__kernel_sinl()} of libm for the long double of x86_64
 * (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <math.h>

#include "math_private.h"

static const double
half = 0.5;

/*
 * Domain [-0.7854, 0.7854], range ~[-1.89e-22, 1.915e-22]
 * |sin(x)/x - s(x)| < 2**-72.1
 *
 * See ../ld80/k_cosl.c for more details about the polynomial.
 */
/* Long double constants are slow on these arches, and broken on i386. */
static const volatile double
S1hi = -0.16666666666666666,		/* -0x15555555555555.0p-55 */
S1lo = -9.2563760475949941e-18;		/* -0x15580000000000.0p-109 */

static const double
S2 = 0.0083333333333333332,		/*  0x11111111111111.0p-59 */
S3 = -0.00019841269841269427,		/* -0x1a01a01a019f81.0p-65 */
S4 = 0.0000027557319223597490,		/*  0x171de3a55560f7.0p-71 */
S5 = -0.000000025052108218074604,	/* -0x1ae64564f16cad.0p-78 */
S6 = 1.6059006598854211e-10,		/*  0x161242b90243b5.0p-85 */
S7 = -7.6429779983024564e-13,		/* -0x1ae42ebd1b2e00.0p-93 */
S8 = 2.6174587166648325e-15;		/*  0x179372ea0b3f64.0p-101 */

/**
 * @funcname __kernel_sinl
 *
 * @description
 * Computes the sine of x + y, with y a tail below half an ulp of x, for a
 * magnitude up to about pi/4 (the kernel of sinl() and cosl()), for the long
 * double of x86_64 (the 80-bit extended format, whose significand holds its
 * leading bit): sin(x)/x is approximated by a polynomial in x*x of degree 8 (an
 * error below 2 raised to the power -72.1 on [-0.7854, 0.7854], FreeBSD notes),
 * x + x*x*x*(S1 + x*x*r), and when iy is not 0 the tail adds y times the cosine
 * of x, its first terms y - x*x*y/2.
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
 * @row{S1hi, const volatile double, The coefficient of x raised to the power 3,
 *   -1/6, as the sum of @p S1hi and @p S1lo: its leading part}
 * @row{S1lo, const volatile double, The tail of the coefficient of x raised to
 *   the power 3}
 * @row{S2, const double, The coefficient of x raised to the power 5}
 * @row{S3, const double, The coefficient of x raised to the power 7}
 * @row{S4, const double, The coefficient of x raised to the power 9}
 * @row{S5, const double, The coefficient of x raised to the power 11}
 * @row{S6, const double, The coefficient of x raised to the power 13}
 * @row{S7, const double, The coefficient of x raised to the power 15}
 * @row{S8, const double, The coefficient of x raised to the power 17}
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
 * - @hlrid{HLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_01}: If @p y is 0 or less in
 *   magnitude than half an ulp of @p x, and the magnitude of @p x is not
 *   greater than 0.7854 (just above pi/4) and @p y is 0 if @p iy is 0,
 *   @p{__kernel_sinl()} shall return the sine of @p x + @p y within 1 ulp of
 *   the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_01,
 *     LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_02,
 *     LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_01}: @p{__kernel_sinl()} shall
 *   set @p z to @p{x * x}, @p v to @p{z * x} and @p r to
 *   @p{S2 + z * (S3 + z * (S4 + z * (S5 + z * (S6 + z * (S7 + z * S8)))))}.
 *   @traced_from{HLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_01}
 * - @llrid{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_02}: If @p iy is 0,
 *   @p{__kernel_sinl()} shall return @p{x + v * (((long double)S1hi + S1lo) +
 *   z * r)}.
 *   @traced_from{HLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_01}
 * - @llrid{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_03}: If @p iy is not 0,
 *   @p{__kernel_sinl()} shall return @p{x - ((z * (half * y - v * r) - y) - v *
 *   ((long double)S1hi + S1lo))}.
 *   @traced_from{HLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_01}
 *
 * @design
 * 1. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_01},
 *    @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_02},
 *    @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_03}
 * 2. Set @p v to @p{z * x}. @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_01},
 *    @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_02},
 *    @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_03}
 * 3. Set @p r to @p{S2 + z * (S3 + z * (S4 + z * (S5 + z * (S6 + z * (S7 + z *
 *    S8)))))}. @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_01},
 *    @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_02},
 *    @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_03}
 * 4. If @p iy is equal to @p 0:
 *    @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_02}
 *    1. Return @p{x + v * (((long double)S1hi + S1lo) + z * r)}.
 * 5. Otherwise: @llrref{LLRQ_LIBM_K_SINL_X86_64___KERNEL_SINL_03}
 *    1. Return @p{x - ((z * (half * y - v * r) - y) - v * ((long double)S1hi +
 *       S1lo))}.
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
	r = S2 + z * (S3 + z * (S4 + z * (S5 + z * (S6 + z * (S7 + z * S8)))));
	if(iy == 0) {
	    return x + v * (((long double)S1hi + S1lo) + z * r);
	} else {
	    return x - ((z * (half * y - v * r) - y) -
		v * ((long double)S1hi + S1lo));
	}
}
