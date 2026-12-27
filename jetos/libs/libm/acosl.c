
/* FreeBSD: head/lib/msun/src/e_acos.c 176451 2008-02-22 02:30:36Z das */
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
 * lib/msun/src/e_acosl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as acosl.c: the union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h;
 * BIAS is LDBL_EXP_BIAS of math_private.h, the thresholds of the header of the
 * format (ACOS_CONST) are LDBL_ACOS_CONST of libpok/libm/<arch>/_fpmath.h,
 * pio2_hi, pio2_lo and pio4_hi are INVTRIGL_PIO2_HI, INVTRIGL_PIO2_LO and
 * INVTRIGL_PIO4_HI of math_private.h; the header of the format is not included;
 * the polynomials P() and Q() are _ItL_P() and _ItL_Q() of
 * libpok/libm/ld80/invtrig.c and ld128/invtrig.c, declared in math_private.h;
 * the comment that pointed to the double version is in the Doxygen header; the
 * switch for i386, whose compiler truncated long double constants, is left out
 * (pi is the long double constant); the test of x = +-1 is on two lines and the
 * comment of the tiny case on a line of its own (80 columns); the alias of the
 * binary128 name (__weak_reference), which libpok doesn't have, is left out;
 * the file and the function have Doxygen headers, with their requirements.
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
 * acosl() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double
one = 1.00000000000000000000e+00;

static const long double
pi = 3.14159265358979323846264338327950280e+00L;

/**
 * @funcname acosl
 *
 * @description
 * Computes the arc cosine of x, in radians, in [0, pi] (C standard), for a long
 * double, as the double acos() does: below 0.5 in magnitude, acos(x) = pi/2 -
 * (x + x*P(x*x)/Q(x*x)), with the polynomials _ItL_P() and _ItL_Q() of the
 * format (pi/2 when x is tiny); from 0.5 on, with z = (1 - |x|)/2 and s its
 * square root, acos(x) = pi - 2*(s + s*P(z)/Q(z)) for a negative x, and 2*(s +
 * s*P(z)/Q(z)) for a positive x, s being split into its upper bits and the rest
 * for accuracy. 1 gives +0, -1 pi, the numbers greater than 1 in magnitude, the
 * infinities and the NaNs give a NaN.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The arc cosine of x, in radians, or a NaN.
 *
 * @globals
 * @table
 * @row{one, const long double, 1.0}
 * @row{pi, const long double, pi, rounded}
 * @row{_ItL_atanhi, const long double[], The arc tangents of 1/2, 1, 3/2 and
 *   infinity: their upper parts (pi/2 through @p{INVTRIGL_PIO2_HI})}
 * @row{_ItL_atanlo, const long double[], The rest of the arc tangents (pi/2
 *   through @p{INVTRIGL_PIO2_LO})}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields, then @p s with its lower bits
 *   cleared}
 * @row{z, long double, The square of @p x, or (1 - |x|)/2}
 * @row{p, long double, The value of @p{_ItL_P()}}
 * @row{q, long double, The value of @p{_ItL_Q()}}
 * @row{r, long double, The quotient of the polynomials}
 * @row{w, long double, A correction}
 * @row{s, long double, The square root of @p z}
 * @row{c, long double, The correction of the square root for its lower bits}
 * @row{df, long double, The upper bits of @p s}
 * @row{expsign, int16_t, The bits of the sign and the exponent of @p x}
 * @row{expt, int16_t, The bits of the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ACOSL_ACOSL_01}: If @p x is in [-1, 1], @p acosl() shall
 *   return the arc cosine of @p x, in radians, within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ACOSL_ACOSL_01, LLRQ_LIBM_ACOSL_ACOSL_03,
 *     LLRQ_LIBM_ACOSL_ACOSL_05, LLRQ_LIBM_ACOSL_ACOSL_06,
 *     LLRQ_LIBM_ACOSL_ACOSL_07, LLRQ_LIBM_ACOSL_ACOSL_08}
 * - @hlrid{HLRQ_LIBM_ACOSL_ACOSL_02}: If @p x is 1, @p acosl() shall return +0.
 *   @traced_from{SRQ_LIBM_TRIG_001}
 *   @traces_to{LLRQ_LIBM_ACOSL_ACOSL_01, LLRQ_LIBM_ACOSL_ACOSL_02,
 *     LLRQ_LIBM_ACOSL_ACOSL_08}
 * - @hlrid{HLRQ_LIBM_ACOSL_ACOSL_03}: If @p x is a number of magnitude greater
 *   than 1 or an infinity, @p acosl() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_001}
 *   @traces_to{LLRQ_LIBM_ACOSL_ACOSL_01, LLRQ_LIBM_ACOSL_ACOSL_04}
 * - @hlrid{HLRQ_LIBM_ACOSL_ACOSL_04}: If @p x is a NaN, @p acosl() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_001}
 *   @traces_to{LLRQ_LIBM_ACOSL_ACOSL_01, LLRQ_LIBM_ACOSL_ACOSL_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ACOSL_ACOSL_01}: @p acosl() shall set @p{u.e} to @p x,
 *   @p expsign to @p{u.xbits.expsign} and @p expt to @p{expsign & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_ACOSL_ACOSL_01, HLRQ_LIBM_ACOSL_ACOSL_02,
 *     HLRQ_LIBM_ACOSL_ACOSL_03, HLRQ_LIBM_ACOSL_ACOSL_04}
 * - @llrid{LLRQ_LIBM_ACOSL_ACOSL_02}: If @p expt is at least @p{LDBL_EXP_BIAS},
 *   @p expt is @p{LDBL_EXP_BIAS} and @p{((u.bits.manh & ~LDBL_NBIT) |
 *   u.bits.manl)} is 0 and @p expsign is greater than 0 (@p x is 1), @p acosl()
 *   shall return 0.0.
 *   @traced_from{HLRQ_LIBM_ACOSL_ACOSL_02}
 * - @llrid{LLRQ_LIBM_ACOSL_ACOSL_03}: If @p expt is at least @p{LDBL_EXP_BIAS},
 *   @p expt is @p{LDBL_EXP_BIAS} and @p{((u.bits.manh & ~LDBL_NBIT) |
 *   u.bits.manl)} is 0 and @p expsign is not greater than 0 (@p x is -1),
 *   @p acosl() shall return @p{pi + 2.0 * INVTRIGL_PIO2_LO}.
 *   @traced_from{HLRQ_LIBM_ACOSL_ACOSL_01}
 * - @llrid{LLRQ_LIBM_ACOSL_ACOSL_04}: If @p expt is at least @p{LDBL_EXP_BIAS}
 *   and either @p expt is not @p{LDBL_EXP_BIAS} or
 *   @p{((u.bits.manh & ~LDBL_NBIT) | u.bits.manl)} is not 0 (@p x is greater
 *   than 1 in magnitude, an infinity or a NaN), @p acosl() shall return @p{(x -
 *   x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_ACOSL_ACOSL_03, HLRQ_LIBM_ACOSL_ACOSL_04}
 * - @llrid{LLRQ_LIBM_ACOSL_ACOSL_05}: If @p expt is less than
 *   @p{LDBL_EXP_BIAS - 1} and @p expt is less than @p{LDBL_ACOS_CONST},
 *   @p acosl() shall return @p{INVTRIGL_PIO2_HI + INVTRIGL_PIO2_LO}.
 *   @traced_from{HLRQ_LIBM_ACOSL_ACOSL_01}
 * - @llrid{LLRQ_LIBM_ACOSL_ACOSL_06}: If @p expt is less than
 *   @p{LDBL_EXP_BIAS - 1} and @p expt is not less than @p{LDBL_ACOS_CONST},
 *   @p acosl() shall set @p z to @p{x * x}, @p p to the result of @p{_ItL_P()}
 *   called once with @p z, @p q to that of @p{_ItL_Q()} called once with @p z
 *   and @p r to @p{p / q}, and return @p{INVTRIGL_PIO2_HI - (x -
 *   (INVTRIGL_PIO2_LO - x * r))}.
 *   @traced_from{HLRQ_LIBM_ACOSL_ACOSL_01}
 * - @llrid{LLRQ_LIBM_ACOSL_ACOSL_07}: If @p expt is at least
 *   @p{LDBL_EXP_BIAS - 1} and less than @p{LDBL_EXP_BIAS} and @p expsign is
 *   less than 0 (@p x is in (-1, -0.5]), @p acosl() shall set @p z to @p{(one +
 *   x) * 0.5}, @p p to the result of @p{_ItL_P()} called once with @p z, @p q
 *   to that of @p{_ItL_Q()} called once with @p z, @p s to that of @p sqrtl()
 *   called once with @p z, @p r to @p{p / q} and @p w to @p{r * s -
 *   INVTRIGL_PIO2_LO}, and return @p{pi - 2.0 * (s + w)}.
 *   @traced_from{HLRQ_LIBM_ACOSL_ACOSL_01}
 * - @llrid{LLRQ_LIBM_ACOSL_ACOSL_08}: If @p expt is at least
 *   @p{LDBL_EXP_BIAS - 1} and less than @p{LDBL_EXP_BIAS} and @p expsign is not
 *   less than 0 (@p x is in [0.5, 1)), @p acosl() shall set @p z to
 *   @p{(one - x) * 0.5}, @p s to the result of @p sqrtl() called once with
 *   @p z, @p{u.e} to @p s, @p{u.bits.manl} to 0, @p df to @p{u.e}, @p c to
 *   @p{(z - df * df) / (s + df)}, @p p to the result of @p{_ItL_P()} called
 *   once with @p z, @p q to that of @p{_ItL_Q()} called once with @p z, @p r to
 *   @p{p / q} and @p w to @p{r * s + c}, and return @p{2.0 * (df + w)}.
 *   @traced_from{HLRQ_LIBM_ACOSL_ACOSL_01, HLRQ_LIBM_ACOSL_ACOSL_02}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_ACOSL_ACOSL_01}
 * 2. Set @p expsign to @p{u.xbits.expsign}. @llrref{LLRQ_LIBM_ACOSL_ACOSL_01}
 * 3. Set @p expt to @p{expsign & 0x7fff}. @llrref{LLRQ_LIBM_ACOSL_ACOSL_01}
 * 4. If @p expt is greater than or equal to @p{LDBL_EXP_BIAS}:
 *    @llrref{LLRQ_LIBM_ACOSL_ACOSL_02}, @llrref{LLRQ_LIBM_ACOSL_ACOSL_03},
 *    @llrref{LLRQ_LIBM_ACOSL_ACOSL_04}
 *    1. If @p expt is equal to @p{LDBL_EXP_BIAS} and
 *       @p{((u.bits.manh & ~LDBL_NBIT) | u.bits.manl)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_ACOSL_ACOSL_02}, @llrref{LLRQ_LIBM_ACOSL_ACOSL_03}
 *       1. If @p expsign is greater than @p 0:
 *          @llrref{LLRQ_LIBM_ACOSL_ACOSL_02}
 *          1. Return @p{0.0}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_ACOSL_ACOSL_03}
 *          1. Return @p{pi + 2.0 * INVTRIGL_PIO2_LO}.
 *    2. Return @p{(x - x) / (x - x)}. @llrref{LLRQ_LIBM_ACOSL_ACOSL_04}
 * 5. If @p expt is less than @p{LDBL_EXP_BIAS - 1}:
 *    @llrref{LLRQ_LIBM_ACOSL_ACOSL_05}, @llrref{LLRQ_LIBM_ACOSL_ACOSL_06}
 *    1. If @p expt is less than @p{LDBL_ACOS_CONST}:
 *       @llrref{LLRQ_LIBM_ACOSL_ACOSL_05}
 *       1. Return @p{INVTRIGL_PIO2_HI + INVTRIGL_PIO2_LO}.
 *    2. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_ACOSL_ACOSL_06}
 *    3. Call @p{_ItL_P()} with the argument @p z, and store the result in @p p.
 *       @llrref{LLRQ_LIBM_ACOSL_ACOSL_06}
 *    4. Call @p{_ItL_Q()} with the argument @p z, and store the result in @p q.
 *       @llrref{LLRQ_LIBM_ACOSL_ACOSL_06}
 *    5. Set @p r to @p{p / q}. @llrref{LLRQ_LIBM_ACOSL_ACOSL_06}
 *    6. Return @p{INVTRIGL_PIO2_HI - (x - (INVTRIGL_PIO2_LO - x * r))}.
 *       @llrref{LLRQ_LIBM_ACOSL_ACOSL_06}
 * 6. Otherwise, if @p expsign is less than @p 0:
 *    @llrref{LLRQ_LIBM_ACOSL_ACOSL_07}
 *    1. Set @p z to @p{(one + x) * 0.5}.
 *    2. Call @p{_ItL_P()} with the argument @p z, and store the result in @p p.
 *    3. Call @p{_ItL_Q()} with the argument @p z, and store the result in @p q.
 *    4. Call @p sqrtl() with the argument @p z, and store the result in @p s.
 *    5. Set @p r to @p{p / q}.
 *    6. Set @p w to @p{r * s - INVTRIGL_PIO2_LO}.
 *    7. Return @p{pi - 2.0 * (s + w)}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_ACOSL_ACOSL_08}
 *    1. Set @p z to @p{(one - x) * 0.5}.
 *    2. Call @p sqrtl() with the argument @p z, and store the result in @p s.
 *    3. Set @p{u.e} to @p s.
 *    4. Set @p{u.bits.manl} to @p 0.
 *    5. Set @p df to @p{u.e}.
 *    6. Set @p c to @p{(z - df * df) / (s + df)}.
 *    7. Call @p{_ItL_P()} with the argument @p z, and store the result in @p p.
 *    8. Call @p{_ItL_Q()} with the argument @p z, and store the result in @p q.
 *    9. Set @p r to @p{p / q}.
 *    10. Set @p w to @p{r * s + c}.
 *    11. Return @p{2.0 * (df + w)}.
 *
 * @calls
 * - `_ItL_P()`
 * - `_ItL_Q()`
 * - sqrtl()
 */
long double
acosl(long double x)
{
	ieee_l2bits_t u;
	long double z,p,q,r,w,s,c,df;
	int16_t expsign, expt;
	u.e = x;
	expsign = u.xbits.expsign;
	expt = expsign & 0x7fff;
	if(expt >= LDBL_EXP_BIAS) {	/* |x| >= 1 */
	    if(expt == LDBL_EXP_BIAS &&
	       ((u.bits.manh & ~LDBL_NBIT) | u.bits.manl) == 0) {
		if (expsign > 0) {
		    return 0.0;	/* acos(1) = 0  */
		} else {
		    return pi + 2.0 * INVTRIGL_PIO2_LO;	/* acos(-1)= pi */
		}
	    }
	    return (x - x) / (x - x);		/* acos(|x|>1) is NaN */
	}
	if(expt < LDBL_EXP_BIAS - 1) {	/* |x| < 0.5 */
	    /* x tiny: acosl=pi/2 */
	    if(expt < LDBL_ACOS_CONST) {
		return INVTRIGL_PIO2_HI + INVTRIGL_PIO2_LO;
	    }
	    z = x * x;
	    p = _ItL_P(z);
	    q = _ItL_Q(z);
	    r = p / q;
	    return INVTRIGL_PIO2_HI - (x - (INVTRIGL_PIO2_LO - x * r));
	} else  if (expsign < 0) {	/* x < -0.5 */
	    z = (one + x) * 0.5;
	    p = _ItL_P(z);
	    q = _ItL_Q(z);
	    s = sqrtl(z);
	    r = p / q;
	    w = r * s - INVTRIGL_PIO2_LO;
	    return pi - 2.0 * (s + w);
	} else {			/* x > 0.5 */
	    z = (one - x) * 0.5;
	    s = sqrtl(z);
	    u.e = s;
	    u.bits.manl = 0;
	    df = u.e;
	    c = (z - df * df) / (s + df);
	    p = _ItL_P(z);
	    q = _ItL_Q(z);
	    r = p / q;
	    w = r * s + c;
	    return 2.0 * (df + w);
	}
}
