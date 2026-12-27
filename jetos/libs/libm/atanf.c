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
 * atanf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_atanf.c -- float version of s_atan.c.
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */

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
 * atanf() of libm (fdlibm, from Sun Microsystems).
 */

#include <types.h>
#include <math.h>
#include "math_private.h"

static const float atanhi[] = {
  4.6364760399e-01, /* atan(0.5)hi 0x3eed6338 */
  7.8539812565e-01, /* atan(1.0)hi 0x3f490fda */
  9.8279368877e-01, /* atan(1.5)hi 0x3f7b985e */
  1.5707962513e+00, /* atan(inf)hi 0x3fc90fda */
};

static const float atanlo[] = {
  5.0121582440e-09, /* atan(0.5)lo 0x31ac3769 */
  3.7748947079e-08, /* atan(1.0)lo 0x33222168 */
  3.4473217170e-08, /* atan(1.5)lo 0x33140fb4 */
  7.5497894159e-08, /* atan(inf)lo 0x33a22168 */
};

static const float aT[] = {
  3.3333334327e-01, /* 0x3eaaaaaa */
 -2.0000000298e-01, /* 0xbe4ccccd */
  1.4285714924e-01, /* 0x3e124925 */
 -1.1111110449e-01, /* 0xbde38e38 */
  9.0908870101e-02, /* 0x3dba2e6e */
 -7.6918758452e-02, /* 0xbd9d8795 */
  6.6610731184e-02, /* 0x3d886b35 */
 -5.8335702866e-02, /* 0xbd6ef16b */
  4.9768779427e-02, /* 0x3d4bda59 */
 -3.6531571299e-02, /* 0xbd15a221 */
  1.6285819933e-02, /* 0x3c8569d7 */
};

static const float
one = 1.0,
huge = 1.0e30;

/**
 * @funcname atanf
 *
 * @description
 * Computes the arc tangent of x, in float (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{aT, const float[11], A constant of the algorithm}
 * @row{atanhi, const float[4], A constant of the algorithm}
 * @row{atanlo, const float[4], A constant of the algorithm}
 * @row{huge, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{id, int32_t, A temporary of the computation}
 * @row{ix, int32_t, The bits of x without the sign bit}
 * @row{s1, float, A temporary of the computation}
 * @row{s2, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ATANF_ATANF_01}: If @p x is finite, @p atanf() shall
 *   return the arc tangent of @p x, in radians, within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ATANF_ATANF_02, LLRQ_LIBM_ATANF_ATANF_03,
 *     LLRQ_LIBM_ATANF_ATANF_04, LLRQ_LIBM_ATANF_ATANF_05,
 *     LLRQ_LIBM_ATANF_ATANF_06, LLRQ_LIBM_ATANF_ATANF_07,
 *     LLRQ_LIBM_ATANF_ATANF_08}
 * - @hlrid{HLRQ_LIBM_ATANF_ATANF_02}: If @p x is +0 or -0, @p atanf() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_TRIG_003}
 *   @traces_to{LLRQ_LIBM_ATANF_ATANF_04}
 * - @hlrid{HLRQ_LIBM_ATANF_ATANF_03}: If @p x is an infinity, @p atanf() shall
 *   return pi/2 rounded to a float, with the sign of @p x, when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_003}
 *   @traces_to{LLRQ_LIBM_ATANF_ATANF_02, LLRQ_LIBM_ATANF_ATANF_03}
 * - @hlrid{HLRQ_LIBM_ATANF_ATANF_04}: If @p x is a NaN, @p atanf() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_003}
 *   @traces_to{LLRQ_LIBM_ATANF_ATANF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ATANF_ATANF_01}: If @p ix is at least @p{0x50800000} and
 *   @p ix is greater than @p{0x7f800000} (@p x is a NaN), @p atanf() shall
 *   return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_ATANF_ATANF_04}
 * - @llrid{LLRQ_LIBM_ATANF_ATANF_02}: If @p ix is at least @p{0x50800000}, @p x
 *   is not a NaN and @p hx is greater than 0, @p atanf() shall return
 *   @p{atanhi[3] + atanlo[3]}.
 *   @traced_from{HLRQ_LIBM_ATANF_ATANF_01, HLRQ_LIBM_ATANF_ATANF_03}
 * - @llrid{LLRQ_LIBM_ATANF_ATANF_03}: If @p ix is at least @p{0x50800000}, @p x
 *   is not a NaN and @p hx is not greater than 0, @p atanf() shall return
 *   @p{-atanhi[3] - atanlo[3]}.
 *   @traced_from{HLRQ_LIBM_ATANF_ATANF_01, HLRQ_LIBM_ATANF_ATANF_03}
 * - @llrid{LLRQ_LIBM_ATANF_ATANF_04}: If @p ix is less than @p{0x31000000}
 *   (@p{huge + x} is then greater than @p one), @p atanf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_ATANF_ATANF_01, HLRQ_LIBM_ATANF_ATANF_02}
 * - @llrid{LLRQ_LIBM_ATANF_ATANF_05}: If @p ix is at least @p{0x31000000} and
 *   less than @p{0x3ee00000}, @p atanf() shall return @p{x - x * (s1 + s2)},
 *   with @p s1 and @p s2 the odd and even terms of the polynomial of @p{aT[0]}
 *   to @p{aT[10]} in @p z, the square of @p x.
 *   @traced_from{HLRQ_LIBM_ATANF_ATANF_01}
 * - @llrid{LLRQ_LIBM_ATANF_ATANF_06}: If @p ix is at least @p{0x3ee00000} and
 *   less than @p{0x50800000}, @p atanf() shall call @p fabsf() once with @p x
 *   and, with @p a the result, set @p id and @p x to 0 and @p{(2 * a - 1) /
 *   (2 + a)} if @p ix is less than @p{0x3f300000}, to 1 and @p{(a - 1) / (a +
 *   1)} if it is at least @p{0x3f300000} and less than @p{0x3f980000}, to 2 and
 *   @p{(a - 1.5) / (1 + 1.5 * a)} if it is at least @p{0x3f980000} and less
 *   than @p{0x401c0000}, and to 3 and @p{-1 / a} if it is at least
 *   @p{0x401c0000}.
 *   @traced_from{HLRQ_LIBM_ATANF_ATANF_01}
 * - @llrid{LLRQ_LIBM_ATANF_ATANF_07}: If @p ix is at least @p{0x3ee00000} and
 *   less than @p{0x50800000}, and @p hx is less than 0, @p atanf() shall return
 *   @p{-z}, with @p z @p{atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x)} and
 *   @p s1 and @p s2 the terms of the polynomial in the square of the reduced
 *   @p x.
 *   @traced_from{HLRQ_LIBM_ATANF_ATANF_01}
 * - @llrid{LLRQ_LIBM_ATANF_ATANF_08}: If @p ix is at least @p{0x3ee00000} and
 *   less than @p{0x50800000}, and @p hx is not less than 0, @p atanf() shall
 *   return @p z, with @p z @p{atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x)}
 *   and @p s1 and @p s2 the terms of the polynomial in the square of the
 *   reduced @p x.
 *   @traced_from{HLRQ_LIBM_ATANF_ATANF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_01}, @llrref{LLRQ_LIBM_ATANF_ATANF_02},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_03}, @llrref{LLRQ_LIBM_ATANF_ATANF_04},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_05}, @llrref{LLRQ_LIBM_ATANF_ATANF_06},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_07}, @llrref{LLRQ_LIBM_ATANF_ATANF_08}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_ATANF_ATANF_01},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_02}, @llrref{LLRQ_LIBM_ATANF_ATANF_03},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_04}, @llrref{LLRQ_LIBM_ATANF_ATANF_05},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_06}, @llrref{LLRQ_LIBM_ATANF_ATANF_07},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_08}
 * 3. If @p ix is greater than or equal to @p{0x50800000}:
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_01}, @llrref{LLRQ_LIBM_ATANF_ATANF_02},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_03}
 *    1. If @p ix is greater than @p{0x7f800000}:
 *       @llrref{LLRQ_LIBM_ATANF_ATANF_01}
 *       1. Return @p{x + x}.
 *    2. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_ATANF_ATANF_02}
 *       1. Return @p{atanhi[3] + atanlo[3]}.
 *    3. Otherwise: @llrref{LLRQ_LIBM_ATANF_ATANF_03}
 *       1. Return @p{-atanhi[3] - atanlo[3]}.
 * 4. If @p ix is less than @p{0x3ee00000}: @llrref{LLRQ_LIBM_ATANF_ATANF_04},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_05}
 *    1. If @p ix is less than @p{0x31000000}: @llrref{LLRQ_LIBM_ATANF_ATANF_04}
 *       1. If @p{huge + x} is greater than @p{one}:
 *          1. Return @p x.
 *    2. Set @p id to @p -1. @llrref{LLRQ_LIBM_ATANF_ATANF_05}
 * 5. Otherwise: @llrref{LLRQ_LIBM_ATANF_ATANF_06},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_07}, @llrref{LLRQ_LIBM_ATANF_ATANF_08}
 *    1. Call @p fabsf() with the argument @p x, and store the result in @p x.
 *    2. If @p ix is less than @p{0x3f980000}:
 *       1. If @p ix is less than @p{0x3f300000}:
 *          1. Set @p id to @p 0.
 *          2. Set @p x to @p{((float)2.0 * x - one) / ((float)2.0 + x)}.
 *       2. Otherwise:
 *          1. Set @p id to @p 1.
 *          2. Set @p x to @p{(x - one) / (x + one)}.
 *    3. Otherwise:
 *       1. If @p ix is less than @p{0x401c0000}:
 *          1. Set @p id to @p 2.
 *          2. Set @p x to @p{(x - (float)1.5) / (one + (float)1.5 * x)}.
 *       2. Otherwise:
 *          1. Set @p id to @p 3.
 *          2. Set @p x to @p{-(float)1.0 / x}.
 * 6. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_ATANF_ATANF_05},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_07}, @llrref{LLRQ_LIBM_ATANF_ATANF_08}
 * 7. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_ATANF_ATANF_05},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_07}, @llrref{LLRQ_LIBM_ATANF_ATANF_08}
 * 8. Set @p s1 to @p{z * (aT[0] + w * (aT[2] + w * (aT[4] + w * (aT[6] + w *
 *    (aT[8] + w * aT[10])))))}. @llrref{LLRQ_LIBM_ATANF_ATANF_05},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_07}, @llrref{LLRQ_LIBM_ATANF_ATANF_08}
 * 9. Set @p s2 to @p{w * (aT[1] + w * (aT[3] + w * (aT[5] + w * (aT[7] + w *
 *    aT[9]))))}. @llrref{LLRQ_LIBM_ATANF_ATANF_05},
 *    @llrref{LLRQ_LIBM_ATANF_ATANF_07}, @llrref{LLRQ_LIBM_ATANF_ATANF_08}
 * 10. If @p id is less than @p 0: @llrref{LLRQ_LIBM_ATANF_ATANF_05}
 *     1. Return @p{x - x * (s1 + s2)}.
 * 11. Otherwise: @llrref{LLRQ_LIBM_ATANF_ATANF_07},
 *     @llrref{LLRQ_LIBM_ATANF_ATANF_08}
 *     1. Set @p z to @p{atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x)}.
 *     2. If @p hx is less than 0: @llrref{LLRQ_LIBM_ATANF_ATANF_07}
 *        1. Return @p{-z}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_ATANF_ATANF_08}
 *        1. Return @p z.
 *
 * @calls
 * - fabsf()
 */
float
atanf(float x)
{
	float w,s1,s2,z;
	int32_t ix,hx,id;

	GET_FLOAT_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix >= 0x50800000) {	/* if |x| >= 2^34 */
	    if(ix > 0x7f800000) {
		return x + x;		/* NaN */
	    }
	    if(hx > 0) {
		return  atanhi[3] + atanlo[3];
	    } else {
		return -atanhi[3] - atanlo[3];
	    }
	} if (ix < 0x3ee00000) {	/* |x| < 0.4375 */
	    if (ix < 0x31000000) {	/* |x| < 2^-29 */
		if(huge + x > one) {
		    return x;	/* raise inexact */
		}
	    }
	    id = -1;
	} else {
	x = fabsf(x);
	if (ix < 0x3f980000) {		/* |x| < 1.1875 */
	    if (ix < 0x3f300000) {	/* 7/16 <=|x|<11/16 */
		id = 0; x = ((float)2.0 * x - one) / ((float)2.0 + x);
	    } else {			/* 11/16<=|x|< 19/16 */
		id = 1; x = (x - one) / (x + one);
	    }
	} else {
	    if (ix < 0x401c0000) {	/* |x| < 2.4375 */
		id = 2; x = (x - (float)1.5) / (one + (float)1.5 * x);
	    } else {			/* 2.4375 <= |x| < 2^66 */
		id = 3; x = -(float)1.0 / x;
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
