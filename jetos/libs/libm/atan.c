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
 * Modified by Kirill Brazhnikov, 2026-12-16: high and low level requirements of
 * atan().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_atan.c 5.1 93/09/24 */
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
 * atan() of libm (fdlibm, from Sun Microsystems).
 */
/* atan(x)
 * Method
 *   1. Reduce x to positive by atan(x) = -atan(-x).
 *   2. According to the integer k=4t+0.25 chopped, t=x, the argument
 *      is further reduced to one of the following intervals and the
 *      arctangent of t is evaluated by the corresponding formula:
 *
 *      [0,7/16]      atan(x) = t-t^3*(a1+t^2*(a2+...(a10+t^2*a11)...)
 *      [7/16,11/16]  atan(x) = atan(1/2) + atan( (t-0.5)/(1+t/2) )
 *      [11/16.19/16] atan(x) = atan( 1 ) + atan( (t-1)/(1+t) )
 *      [19/16,39/16] atan(x) = atan(3/2) + atan( (t-1.5)/(1+1.5t) )
 *      [39/16,INF]   atan(x) = atan(INF) + atan( -1/t )
 *
 * Constants:
 * The hexadecimal values are the intended ones for the following
 * constants. The decimal values may be used, provided that the
 * compiler will convert from decimal to binary accurately enough
 * to produce the hexadecimal values shown.
 */

#include <types.h>
#include <math.h>
#include "math_private.h"

static const double atanhi[] = {
  4.63647609000806093515e-01, /* atan(0.5)hi 0x3FDDAC67, 0x0561BB4F */
  7.85398163397448278999e-01, /* atan(1.0)hi 0x3FE921FB, 0x54442D18 */
  9.82793723247329054082e-01, /* atan(1.5)hi 0x3FEF730B, 0xD281F69B */
  1.57079632679489655800e+00, /* atan(inf)hi 0x3FF921FB, 0x54442D18 */
};

static const double atanlo[] = {
  2.26987774529616870924e-17, /* atan(0.5)lo 0x3C7A2B7F, 0x222F65E2 */
  3.06161699786838301793e-17, /* atan(1.0)lo 0x3C81A626, 0x33145C07 */
  1.39033110312309984516e-17, /* atan(1.5)lo 0x3C700788, 0x7AF0CBBD */
  6.12323399573676603587e-17, /* atan(inf)lo 0x3C91A626, 0x33145C07 */
};

static const double aT[] = {
  3.33333333333329318027e-01, /* 0x3FD55555, 0x5555550D */
 -1.99999999998764832476e-01, /* 0xBFC99999, 0x9998EBC4 */
  1.42857142725034663711e-01, /* 0x3FC24924, 0x920083FF */
 -1.11111104054623557880e-01, /* 0xBFBC71C6, 0xFE231671 */
  9.09088713343650656196e-02, /* 0x3FB745CD, 0xC54C206E */
 -7.69187620504482999495e-02, /* 0xBFB3B0F2, 0xAF749A6D */
  6.66107313738753120669e-02, /* 0x3FB10D66, 0xA0D03D51 */
 -5.83357013379057348645e-02, /* 0xBFADDE2D, 0x52DEFD9A */
  4.97687799461593236017e-02, /* 0x3FA97B4B, 0x24760DEB */
 -3.65315727442169155270e-02, /* 0xBFA2B444, 0x2C6A6C2F */
  1.62858201153657823623e-02, /* 0x3F90AD3A, 0xE322DA11 */
};

	static const double
one = 1.0,
huge = 1.0e300;

/**
 * @funcname atan
 *
 * @description
 * Computes the arc tangent of x (C standard).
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
 * @row{aT, const double[11], A constant of the algorithm}
 * @row{atanhi, const double[4], A constant of the algorithm}
 * @row{atanlo, const double[4], A constant of the algorithm}
 * @row{huge, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{id, int32_t, A temporary of the computation}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{low, uint32_t, The low word of x}
 * @row{s1, double, A temporary of the computation}
 * @row{s2, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ATAN_ATAN_01}: If @p x is finite, @p atan() shall return
 *   the arc tangent of @p x, in radians, within 2 ulp of the exact value when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ATAN_ATAN_02, LLRQ_LIBM_ATAN_ATAN_03,
 *     LLRQ_LIBM_ATAN_ATAN_04, LLRQ_LIBM_ATAN_ATAN_05, LLRQ_LIBM_ATAN_ATAN_06,
 *     LLRQ_LIBM_ATAN_ATAN_07, LLRQ_LIBM_ATAN_ATAN_08}
 * - @hlrid{HLRQ_LIBM_ATAN_ATAN_02}: If @p x is +0 or -0, @p atan() shall return
 *   @p x.
 *   @traced_from{SRQ_LIBM_TRIG_003}
 *   @traces_to{LLRQ_LIBM_ATAN_ATAN_04}
 * - @hlrid{HLRQ_LIBM_ATAN_ATAN_03}: If @p x is an infinity, @p atan() shall
 *   return pi/2 rounded to a double, with the sign of @p x, when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_003}
 *   @traces_to{LLRQ_LIBM_ATAN_ATAN_02, LLRQ_LIBM_ATAN_ATAN_03}
 * - @hlrid{HLRQ_LIBM_ATAN_ATAN_04}: If @p x is a NaN, @p atan() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_TRIG_003}
 *   @traces_to{LLRQ_LIBM_ATAN_ATAN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ATAN_ATAN_01}: If @p ix is at least @p{0x44100000} and
 *   @p ix is greater than @p{0x7ff00000}, or is @p{0x7ff00000} and @p low, the
 *   low word of @p x, is not 0 (@p x is a NaN), @p atan() shall return @p{x +
 *   x}.
 *   @traced_from{HLRQ_LIBM_ATAN_ATAN_04}
 * - @llrid{LLRQ_LIBM_ATAN_ATAN_02}: If @p ix is at least @p{0x44100000}, @p x
 *   is not a NaN and @p hx is greater than 0, @p atan() shall return
 *   @p{atanhi[3] + atanlo[3]}.
 *   @traced_from{HLRQ_LIBM_ATAN_ATAN_01, HLRQ_LIBM_ATAN_ATAN_03}
 * - @llrid{LLRQ_LIBM_ATAN_ATAN_03}: If @p ix is at least @p{0x44100000}, @p x
 *   is not a NaN and @p hx is not greater than 0, @p atan() shall return
 *   @p{-atanhi[3] - atanlo[3]}.
 *   @traced_from{HLRQ_LIBM_ATAN_ATAN_01, HLRQ_LIBM_ATAN_ATAN_03}
 * - @llrid{LLRQ_LIBM_ATAN_ATAN_04}: If @p ix is less than @p{0x3e200000}
 *   (@p{huge + x} is then greater than @p one), @p atan() shall return @p x.
 *   @traced_from{HLRQ_LIBM_ATAN_ATAN_01, HLRQ_LIBM_ATAN_ATAN_02}
 * - @llrid{LLRQ_LIBM_ATAN_ATAN_05}: If @p ix is at least @p{0x3e200000} and
 *   less than @p{0x3fdc0000}, @p atan() shall return @p{x - x * (s1 + s2)},
 *   with @p s1 and @p s2 the odd and even terms of the polynomial of @p{aT[0]}
 *   to @p{aT[10]} in @p z, the square of @p x.
 *   @traced_from{HLRQ_LIBM_ATAN_ATAN_01}
 * - @llrid{LLRQ_LIBM_ATAN_ATAN_06}: If @p ix is at least @p{0x3fdc0000} and
 *   less than @p{0x44100000}, @p atan() shall call @p fabs() once with @p x
 *   and, with @p a the result, set @p id and @p x to 0 and @p{(2 * a - 1) /
 *   (2 + a)} if @p ix is less than @p{0x3fe60000}, to 1 and @p{(a - 1) / (a +
 *   1)} if it is at least @p{0x3fe60000} and less than @p{0x3ff30000}, to 2 and
 *   @p{(a - 1.5) / (1 + 1.5 * a)} if it is at least @p{0x3ff30000} and less
 *   than @p{0x40038000}, and to 3 and @p{-1 / a} if it is at least
 *   @p{0x40038000}.
 *   @traced_from{HLRQ_LIBM_ATAN_ATAN_01}
 * - @llrid{LLRQ_LIBM_ATAN_ATAN_07}: If @p ix is at least @p{0x3fdc0000} and
 *   less than @p{0x44100000}, and @p hx is less than 0, @p atan() shall return
 *   @p{-z}, with @p z @p{atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x)} and
 *   @p s1 and @p s2 the terms of the polynomial in the square of the reduced
 *   @p x.
 *   @traced_from{HLRQ_LIBM_ATAN_ATAN_01}
 * - @llrid{LLRQ_LIBM_ATAN_ATAN_08}: If @p ix is at least @p{0x3fdc0000} and
 *   less than @p{0x44100000}, and @p hx is not less than 0, @p atan() shall
 *   return @p z, with @p z @p{atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x)}
 *   and @p s1 and @p s2 the terms of the polynomial in the square of the
 *   reduced @p x.
 *   @traced_from{HLRQ_LIBM_ATAN_ATAN_01}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_01}, @llrref{LLRQ_LIBM_ATAN_ATAN_02},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_03}, @llrref{LLRQ_LIBM_ATAN_ATAN_04},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_05}, @llrref{LLRQ_LIBM_ATAN_ATAN_06},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_07}, @llrref{LLRQ_LIBM_ATAN_ATAN_08}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_ATAN_ATAN_01},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_02}, @llrref{LLRQ_LIBM_ATAN_ATAN_03},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_04}, @llrref{LLRQ_LIBM_ATAN_ATAN_05},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_06}, @llrref{LLRQ_LIBM_ATAN_ATAN_07},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_08}
 * 3. If @p ix is greater than or equal to @p{0x44100000}:
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_01}, @llrref{LLRQ_LIBM_ATAN_ATAN_02},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_03}
 *    1. Use the macro @p GET_LOW_WORD() with the arguments @p low and @p x.
 *    2. If @p ix is greater than @p{0x7ff00000} or (@p ix is equal to
 *       @p{0x7ff00000} and @p low is not equal to @p 0):
 *       @llrref{LLRQ_LIBM_ATAN_ATAN_01}
 *       1. Return @p{x + x}.
 *    3. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_ATAN_ATAN_02}
 *       1. Return @p{atanhi[3] + atanlo[3]}.
 *    4. Otherwise: @llrref{LLRQ_LIBM_ATAN_ATAN_03}
 *       1. Return @p{-atanhi[3] - atanlo[3]}.
 * 4. If @p ix is less than @p{0x3fdc0000}: @llrref{LLRQ_LIBM_ATAN_ATAN_04},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_05}
 *    1. If @p ix is less than @p{0x3e200000}: @llrref{LLRQ_LIBM_ATAN_ATAN_04}
 *       1. If @p{huge + x} is greater than @p{one}:
 *          1. Return @p x.
 *    2. Set @p id to @p -1. @llrref{LLRQ_LIBM_ATAN_ATAN_05}
 * 5. Otherwise: @llrref{LLRQ_LIBM_ATAN_ATAN_06},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_07}, @llrref{LLRQ_LIBM_ATAN_ATAN_08}
 *    1. Call @p fabs() with the argument @p x, and store the result in @p x.
 *    2. If @p ix is less than @p{0x3ff30000}:
 *       1. If @p ix is less than @p{0x3fe60000}:
 *          1. Set @p id to @p 0.
 *          2. Set @p x to @p{(2.0 * x - one) / (2.0 + x)}.
 *       2. Otherwise:
 *          1. Set @p id to @p 1.
 *          2. Set @p x to @p{(x - one) / (x + one)}.
 *    3. Otherwise:
 *       1. If @p ix is less than @p{0x40038000}:
 *          1. Set @p id to @p 2.
 *          2. Set @p x to @p{(x - 1.5) / (one + 1.5 * x)}.
 *       2. Otherwise:
 *          1. Set @p id to @p 3.
 *          2. Set @p x to @p{-1.0 / x}.
 * 6. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_ATAN_ATAN_05},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_07}, @llrref{LLRQ_LIBM_ATAN_ATAN_08}
 * 7. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_ATAN_ATAN_05},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_07}, @llrref{LLRQ_LIBM_ATAN_ATAN_08}
 * 8. Set @p s1 to @p{z * (aT[0] + w * (aT[2] + w * (aT[4] + w * (aT[6] + w *
 *    (aT[8] + w * aT[10])))))}. @llrref{LLRQ_LIBM_ATAN_ATAN_05},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_07}, @llrref{LLRQ_LIBM_ATAN_ATAN_08}
 * 9. Set @p s2 to @p{w * (aT[1] + w * (aT[3] + w * (aT[5] + w * (aT[7] + w *
 *    aT[9]))))}. @llrref{LLRQ_LIBM_ATAN_ATAN_05},
 *    @llrref{LLRQ_LIBM_ATAN_ATAN_07}, @llrref{LLRQ_LIBM_ATAN_ATAN_08}
 * 10. If @p id is less than @p 0: @llrref{LLRQ_LIBM_ATAN_ATAN_05}
 *     1. Return @p{x - x * (s1 + s2)}.
 * 11. Otherwise: @llrref{LLRQ_LIBM_ATAN_ATAN_07},
 *     @llrref{LLRQ_LIBM_ATAN_ATAN_08}
 *     1. Set @p z to @p{atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x)}.
 *     2. If @p hx is less than 0: @llrref{LLRQ_LIBM_ATAN_ATAN_07}
 *        1. Return @p{-z}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_ATAN_ATAN_08}
 *        1. Return @p z.
 *
 * @calls
 * - fabs()
 */
double
atan(double x)
{
	double w,s1,s2,z;
	int32_t ix,hx,id;

	GET_HIGH_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix >= 0x44100000) {	/* if |x| >= 2^66 */
	    uint32_t low;
	    GET_LOW_WORD(low,x);
	    if(ix > 0x7ff00000 ||
		(ix == 0x7ff00000 && (low != 0))) {
		return x + x;		/* NaN */
	    }
	    if(hx > 0) {
		return  atanhi[3] + atanlo[3];
	    } else {
		return -atanhi[3] - atanlo[3];
	    }
	} if (ix < 0x3fdc0000) {	/* |x| < 0.4375 */
	    if (ix < 0x3e200000) {	/* |x| < 2^-29 */
		if(huge + x > one) {
		    return x;	/* raise inexact */
		}
	    }
	    id = -1;
	} else {
	x = fabs(x);
	if (ix < 0x3ff30000) {		/* |x| < 1.1875 */
	    if (ix < 0x3fe60000) {	/* 7/16 <=|x|<11/16 */
		id = 0; x = (2.0 * x - one) / (2.0 + x);
	    } else {			/* 11/16<=|x|< 19/16 */
		id = 1; x = (x - one) / (x + one);
	    }
	} else {
	    if (ix < 0x40038000) {	/* |x| < 2.4375 */
		id = 2; x = (x - 1.5) / (one + 1.5 * x);
	    } else {			/* 2.4375 <= |x| < 2^66 */
		id = 3; x = -1.0 / x;
	    }
	}}
    /* end of argument reduction */
	z = x * x;
	w = z * z;
    /* break sum from i=0 to 10 aT[i]z**(i+1) into odd and even poly */
	s1 = z * (aT[0] + w * (aT[2] + w * (aT[4] + w * (aT[6] + w * (aT[8] +
	    w * aT[10])))));
	s2 = w * (aT[1] + w * (aT[3] + w * (aT[5] + w * (aT[7] + w * aT[9]))));
	if (id < 0) {
	    return x - x * (s1 + s2);
	} else {
	    z = atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x);
	    if (hx < 0) {
		return -z;
	    } else {
		return z;
	    }
	}
}
