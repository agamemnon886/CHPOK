
/* FreeBSD: head/lib/msun/src/e_asin.c 176451 2008-02-22 02:30:36Z das */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice 
 * is preserved.
 * ====================================================
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/e_asinl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as asinl.c: the union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h;
 * BIAS is LDBL_EXP_BIAS of math_private.h, the thresholds of the header of the
 * format (ASIN_LINEAR) are LDBL_ASIN_LINEAR of libpok/libm/<arch>/_fpmath.h,
 * THRESH is INVTRIGL_THRESH of math_private.h, pio2_hi, pio2_lo and pio4_hi are
 * INVTRIGL_PIO2_HI, INVTRIGL_PIO2_LO and INVTRIGL_PIO4_HI of math_private.h;
 * the header of the format is not included; the polynomials P() and Q() are
 * _ItL_P() and _ItL_Q() of libpok/libm/ld80/invtrig.c and ld128/invtrig.c,
 * declared in math_private.h; the comment that pointed to the double version is
 * in the Doxygen header; the test of x = +-1 is on two lines (80 columns); the
 * alias of the binary128 name (__weak_reference), which libpok doesn't have, is
 * left out; the file and the function have Doxygen headers, with their
 * requirements.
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
 * asinl() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double
one = 1.00000000000000000000e+00,
huge = 1.000e+300;

/**
 * @funcname asinl
 *
 * @description
 * Computes the arc sine of x, in radians, in [-pi/2, pi/2] (C standard), for a
 * long double, as the double asin() does: below 0.5 in magnitude, asin(x) = x +
 * x*P(x*x)/Q(x*x), with the polynomials _ItL_P() and _ItL_Q() of the format (x
 * itself when x is tiny); from 0.5 on, with t = (1 - |x|)/2 and s its square
 * root, asin(x) = pi/2 - 2*(s + s*P(t)/Q(t)), computed close to 1 directly, and
 * below with s split into its upper bits and the rest, as pi/4 - (2*s*r -
 * (pio2_lo - 2*c) - (pi/4 - 2*w)), for accuracy; the sign of x is given back. 1
 * and -1 give pi/2 with the sign of x, the other numbers greater than 1 in
 * magnitude, the infinities and the NaNs give a NaN.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The arc sine of x, in radians, or a NaN.
 *
 * @globals
 * @table
 * @row{one, const long double, 1.0}
 * @row{huge, const long double, 1.0e300, whose sum with a tiny @p x raises the
 *   inexact exception}
 * @row{_ItL_atanhi, const long double[], The arc tangents of 1/2, 1, 3/2 and
 *   infinity: their upper parts (pi/2 and pi/4 through @p{INVTRIGL_PIO2_HI} and
 *   @p{INVTRIGL_PIO4_HI})}
 * @row{_ItL_atanlo, const long double[], The rest of the arc tangents (pi/2
 *   through @p{INVTRIGL_PIO2_LO})}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields, then @p s with its lower bits
 *   cleared}
 * @row{t, long double, The square of @p x, or (1 - |x|)/2, then the result}
 * @row{w, long double, A quotient of the polynomials, @p{1 - |x|}, or the upper
 *   bits of @p s}
 * @row{p, long double, The value of @p{_ItL_P()}, then a correction}
 * @row{q, long double, The value of @p{_ItL_Q()}, then pi/4 minus twice @p w}
 * @row{c, long double, The correction of the square root for its lower bits}
 * @row{r, long double, The quotient of the polynomials}
 * @row{s, long double, The square root of @p t}
 * @row{expsign, int16_t, The bits of the sign and the exponent of @p x}
 * @row{expt, int16_t, The bits of the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ASINL_ASINL_01}: If @p x is in [-1, 1], @p asinl() shall
 *   return the arc sine of @p x, in radians, within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ASINL_ASINL_01, LLRQ_LIBM_ASINL_ASINL_02,
 *     LLRQ_LIBM_ASINL_ASINL_04, LLRQ_LIBM_ASINL_ASINL_05,
 *     LLRQ_LIBM_ASINL_ASINL_06, LLRQ_LIBM_ASINL_ASINL_07,
 *     LLRQ_LIBM_ASINL_ASINL_08, LLRQ_LIBM_ASINL_ASINL_09,
 *     LLRQ_LIBM_ASINL_ASINL_10}
 * - @hlrid{HLRQ_LIBM_ASINL_ASINL_02}: If @p x is +0 or -0, @p asinl() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_ASINL_ASINL_01, LLRQ_LIBM_ASINL_ASINL_04}
 * - @hlrid{HLRQ_LIBM_ASINL_ASINL_03}: If @p x is a number of magnitude greater
 *   than 1 or an infinity, @p asinl() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_ASINL_ASINL_01, LLRQ_LIBM_ASINL_ASINL_03}
 * - @hlrid{HLRQ_LIBM_ASINL_ASINL_04}: If @p x is a NaN, @p asinl() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_ASINL_ASINL_01, LLRQ_LIBM_ASINL_ASINL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_01}: @p asinl() shall set @p t to 0.0, @p{u.e}
 *   to @p x, @p expsign to @p{u.xbits.expsign} and @p expt to @p{expsign &
 *   0x7fff}.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_01, HLRQ_LIBM_ASINL_ASINL_02,
 *     HLRQ_LIBM_ASINL_ASINL_03, HLRQ_LIBM_ASINL_ASINL_04}
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_02}: If @p expt is at least @p{LDBL_EXP_BIAS},
 *   @p expt is @p{LDBL_EXP_BIAS} and @p{((u.bits.manh & ~LDBL_NBIT) |
 *   u.bits.manl)} is 0 (@p x is 1 or -1), @p asinl() shall return @p{x *
 *   INVTRIGL_PIO2_HI + x * INVTRIGL_PIO2_LO}.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_01}
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_03}: If @p expt is at least @p{LDBL_EXP_BIAS}
 *   and either @p expt is not @p{LDBL_EXP_BIAS} or
 *   @p{((u.bits.manh & ~LDBL_NBIT) | u.bits.manl)} is not 0 (@p x is greater
 *   than 1 in magnitude, an infinity or a NaN), @p asinl() shall return @p{(x -
 *   x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_03, HLRQ_LIBM_ASINL_ASINL_04}
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_04}: If @p expt is less than
 *   @p{LDBL_EXP_BIAS - 1}, @p expt is less than @p{LDBL_ASIN_LINEAR} and
 *   @p{huge + x} is greater than @p one, @p asinl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_01, HLRQ_LIBM_ASINL_ASINL_02}
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_05}: If @p expt is less than
 *   @p{LDBL_EXP_BIAS - 1} and either @p expt is not less than
 *   @p{LDBL_ASIN_LINEAR} or @p{huge + x} is not greater than @p one, @p asinl()
 *   shall set @p t to @p{x * x}, @p p to the result of @p{_ItL_P()} called once
 *   with @p t, @p q to that of @p{_ItL_Q()} called once with @p t and @p w to
 *   @p{p / q}, and return @p{x + x * w}.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_01}
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_06}: If @p expt is at least
 *   @p{LDBL_EXP_BIAS - 1} and less than @p{LDBL_EXP_BIAS} (@p x is in [0.5, 1)
 *   in magnitude), @p asinl() shall set @p w to @p one minus the result of
 *   @p fabsl() called once with @p x, @p t to @p{w * 0.5}, @p p to the result
 *   of @p{_ItL_P()} called once with @p t, @p q to that of @p{_ItL_Q()} called
 *   once with @p t and @p s to that of @p sqrtl() called once with @p t.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_01}
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_07}: If @p expt is at least
 *   @p{LDBL_EXP_BIAS - 1} and less than @p{LDBL_EXP_BIAS} (@p x is in [0.5, 1)
 *   in magnitude) and @p{u.bits.manh} is at least @p{INVTRIGL_THRESH} (@p x is
 *   close to 1 in magnitude), @p asinl() shall then set @p w to @p{p / q} and
 *   @p t to @p{INVTRIGL_PIO2_HI - (2.0 * (s + s * w) - INVTRIGL_PIO2_LO)}.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_01}
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_08}: If @p expt is at least
 *   @p{LDBL_EXP_BIAS - 1} and less than @p{LDBL_EXP_BIAS} (@p x is in [0.5, 1)
 *   in magnitude) and @p{u.bits.manh} is less than @p{INVTRIGL_THRESH},
 *   @p asinl() shall then set @p{u.e} to @p s, @p{u.bits.manl} to 0, @p w to
 *   @p{u.e}, @p c to @p{(t - w * w) / (s + w)}, @p r to @p{p / q}, @p p to
 *   @p{2.0 * s * r - (INVTRIGL_PIO2_LO - 2.0 * c)}, @p q to
 *   @p{INVTRIGL_PIO4_HI - 2.0 * w} and @p t to @p{INVTRIGL_PIO4_HI - (p - q)}.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_01}
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_09}: If @p expt is at least
 *   @p{LDBL_EXP_BIAS - 1} and less than @p{LDBL_EXP_BIAS} (@p x is in [0.5, 1)
 *   in magnitude) and @p expsign is greater than 0, @p asinl() shall then
 *   return @p t.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_01}
 * - @llrid{LLRQ_LIBM_ASINL_ASINL_10}: If @p expt is at least
 *   @p{LDBL_EXP_BIAS - 1} and less than @p{LDBL_EXP_BIAS} (@p x is in [0.5, 1)
 *   in magnitude) and @p expsign is not greater than 0, @p asinl() shall then
 *   return @p{-t}.
 *   @traced_from{HLRQ_LIBM_ASINL_ASINL_01}
 *
 * @design
 * 1. Set @p t to @p{0.0}. @llrref{LLRQ_LIBM_ASINL_ASINL_01}
 * 2. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_ASINL_ASINL_01}
 * 3. Set @p expsign to @p{u.xbits.expsign}. @llrref{LLRQ_LIBM_ASINL_ASINL_01}
 * 4. Set @p expt to @p{expsign & 0x7fff}. @llrref{LLRQ_LIBM_ASINL_ASINL_01}
 * 5. If @p expt is greater than or equal to @p{LDBL_EXP_BIAS}:
 *    @llrref{LLRQ_LIBM_ASINL_ASINL_02}, @llrref{LLRQ_LIBM_ASINL_ASINL_03}
 *    1. If @p expt is equal to @p{LDBL_EXP_BIAS} and
 *       @p{((u.bits.manh & ~LDBL_NBIT) | u.bits.manl)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_ASINL_ASINL_02}
 *       1. Return @p{x * INVTRIGL_PIO2_HI + x * INVTRIGL_PIO2_LO}.
 *    2. Return @p{(x - x) / (x - x)}. @llrref{LLRQ_LIBM_ASINL_ASINL_03}
 * 6. Otherwise, if @p expt is less than @p{LDBL_EXP_BIAS - 1}:
 *    @llrref{LLRQ_LIBM_ASINL_ASINL_04}, @llrref{LLRQ_LIBM_ASINL_ASINL_05}
 *    1. If @p expt is less than @p{LDBL_ASIN_LINEAR}:
 *       @llrref{LLRQ_LIBM_ASINL_ASINL_04}, @llrref{LLRQ_LIBM_ASINL_ASINL_05}
 *       1. If @p{huge + x} is greater than @p one:
 *          @llrref{LLRQ_LIBM_ASINL_ASINL_04}
 *          1. Return @p x.
 *    2. Set @p t to @p{x * x}. @llrref{LLRQ_LIBM_ASINL_ASINL_05}
 *    3. Call @p{_ItL_P()} with the argument @p t, and store the result in @p p.
 *       @llrref{LLRQ_LIBM_ASINL_ASINL_05}
 *    4. Call @p{_ItL_Q()} with the argument @p t, and store the result in @p q.
 *       @llrref{LLRQ_LIBM_ASINL_ASINL_05}
 *    5. Set @p w to @p{p / q}. @llrref{LLRQ_LIBM_ASINL_ASINL_05}
 *    6. Return @p{x + x * w}. @llrref{LLRQ_LIBM_ASINL_ASINL_05}
 * 7. Call @p fabsl() with the argument @p x, and set @p w to @p one minus the
 *    result. @llrref{LLRQ_LIBM_ASINL_ASINL_06}
 * 8. Set @p t to @p{w * 0.5}. @llrref{LLRQ_LIBM_ASINL_ASINL_06}
 * 9. Call @p{_ItL_P()} with the argument @p t, and store the result in @p p.
 *    @llrref{LLRQ_LIBM_ASINL_ASINL_06}
 * 10. Call @p{_ItL_Q()} with the argument @p t, and store the result in @p q.
 *     @llrref{LLRQ_LIBM_ASINL_ASINL_06}
 * 11. Call @p sqrtl() with the argument @p t, and store the result in @p s.
 *     @llrref{LLRQ_LIBM_ASINL_ASINL_06}
 * 12. If @p{u.bits.manh} is greater than or equal to @p{INVTRIGL_THRESH}:
 *     @llrref{LLRQ_LIBM_ASINL_ASINL_07}
 *     1. Set @p w to @p{p / q}.
 *     2. Set @p t to @p{INVTRIGL_PIO2_HI - (2.0 * (s + s * w) -
 *        INVTRIGL_PIO2_LO)}.
 * 13. Otherwise: @llrref{LLRQ_LIBM_ASINL_ASINL_08}
 *     1. Set @p{u.e} to @p s.
 *     2. Set @p{u.bits.manl} to @p 0.
 *     3. Set @p w to @p{u.e}.
 *     4. Set @p c to @p{(t - w * w) / (s + w)}.
 *     5. Set @p r to @p{p / q}.
 *     6. Set @p p to @p{2.0 * s * r - (INVTRIGL_PIO2_LO - 2.0 * c)}.
 *     7. Set @p q to @p{INVTRIGL_PIO4_HI - 2.0 * w}.
 *     8. Set @p t to @p{INVTRIGL_PIO4_HI - (p - q)}.
 * 14. If @p expsign is greater than @p 0: @llrref{LLRQ_LIBM_ASINL_ASINL_09}
 *     1. Return @p t.
 * 15. Otherwise: @llrref{LLRQ_LIBM_ASINL_ASINL_10}
 *     1. Return @p{-t}.
 *
 * @calls
 * - `_ItL_P()`
 * - `_ItL_Q()`
 * - fabsl()
 * - sqrtl()
 */
long double
asinl(long double x)
{
	ieee_l2bits_t u;
	long double t = 0.0,w,p,q,c,r,s;
	int16_t expsign, expt;
	u.e = x;
	expsign = u.xbits.expsign;
	expt = expsign & 0x7fff;
	if(expt >= LDBL_EXP_BIAS) {		/* |x|>= 1 */
		if(expt == LDBL_EXP_BIAS &&
		   ((u.bits.manh & ~LDBL_NBIT) | u.bits.manl) == 0) {
		    /* asin(1)=+-pi/2 with inexact */
		    return x * INVTRIGL_PIO2_HI + x * INVTRIGL_PIO2_LO;
		}
	    return (x - x) / (x - x);		/* asin(|x|>1) is NaN */
	} else if (expt < LDBL_EXP_BIAS - 1) {	/* |x|<0.5 */
	    if(expt < LDBL_ASIN_LINEAR) { /* if |x| is small, asinl(x)=x */
		if(huge + x > one) {
		    return x;/* return x with inexact if x!=0*/
		}
	    }
	    t = x * x;
	    p = _ItL_P(t);
	    q = _ItL_Q(t);
	    w = p / q;
	    return x + x * w;
	}
	/* 1> |x|>= 0.5 */
	w = one - fabsl(x);
	t = w * 0.5;
	p = _ItL_P(t);
	q = _ItL_Q(t);
	s = sqrtl(t);
	if(u.bits.manh >= INVTRIGL_THRESH) { 	/* if |x| is close to 1 */
	    w = p / q;
	    t = INVTRIGL_PIO2_HI - (2.0 * (s + s * w) - INVTRIGL_PIO2_LO);
	} else {
	    u.e = s;
	    u.bits.manl = 0;
	    w = u.e;
	    c = (t - w * w) / (s + w);
	    r = p / q;
	    p = 2.0 * s * r - (INVTRIGL_PIO2_LO - 2.0 * c);
	    q = INVTRIGL_PIO4_HI - 2.0 * w;
	    t = INVTRIGL_PIO4_HI - (p - q);
	}
	if(expsign > 0) {
	    return t;
	} else {
	    return -t;
	}
}
