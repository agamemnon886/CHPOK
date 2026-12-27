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
 * Modified by Kirill Brazhnikov, 2026-12-17: ported from FreeBSD's
 * lib/msun/src/s_cbrtf.c (main, 2813ca7d2514): cbrtf() refines its first
 * approximation with two Halley iterations in double (the old code was up to
 * 2.3 ulp wrong); its Doxygen header and its high and low level requirements
 * are written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_cbrtf.c -- float version of s_cbrt.c.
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
 * cbrtf() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <types.h>
#include <math.h>
#include "math_private.h"

/* cbrtf(x)
 * Return cube root of x
 */
static const unsigned
	B1 = 709958130, /* B1 = (127-127.0/3-0.03306235651)*2**23 */
	B2 = 642849266; /* B2 = (127-127.0/3-24/3-0.03306235651)*2**23 */

/**
 * @funcname cbrtf
 *
 * @description
 * Computes the cube root of x, in float (C standard).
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
 * @row{B1, const unsigned, The bias that gives the cube root of a normal x to 5
 *   bits}
 * @row{B2, const unsigned, The bias that gives the cube root of a subnormal x,
 *   scaled by 2 raised to the power 24, to 5 bits}
 * @endtable
 *
 * @locals
 * @table
 * @row{T, double, The cube root, computed in double}
 * @row{high, uint32_t, The bits of x times 2 raised to the power 24}
 * @row{hx, int32_t, The bits of x, then without the sign bit}
 * @row{r, double, The cube of T}
 * @row{sign, uint32_t, The sign bit of x}
 * @row{t, float, The first approximation of the cube root}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CBRTF_CBRTF_01}: If @p x is finite, @p cbrtf() shall
 *   return the real cube root of @p x within 2 ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_CBRTF_CBRTF_03, LLRQ_LIBM_CBRTF_CBRTF_04,
 *     LLRQ_LIBM_CBRTF_CBRTF_05}
 * - @hlrid{HLRQ_LIBM_CBRTF_CBRTF_02}: If @p x is +0 or -0, @p cbrtf() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_POW_001}
 *   @traces_to{LLRQ_LIBM_CBRTF_CBRTF_02}
 * - @hlrid{HLRQ_LIBM_CBRTF_CBRTF_03}: If @p x is an infinity, @p cbrtf() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_POW_001}
 *   @traces_to{LLRQ_LIBM_CBRTF_CBRTF_01}
 * - @hlrid{HLRQ_LIBM_CBRTF_CBRTF_04}: If @p x is a NaN, @p cbrtf() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_POW_001}
 *   @traces_to{LLRQ_LIBM_CBRTF_CBRTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CBRTF_CBRTF_01}: If @p hx, the bits of @p x without its
 *   sign bit, is at least @p{0x7f800000} (@p x is an infinity or a NaN),
 *   @p cbrtf() shall return @p{(x + x)}.
 *   @traced_from{HLRQ_LIBM_CBRTF_CBRTF_03, HLRQ_LIBM_CBRTF_CBRTF_04}
 * - @llrid{LLRQ_LIBM_CBRTF_CBRTF_02}: If @p hx, the bits of @p x without its
 *   sign bit, is 0 (@p x is +0 or -0), @p cbrtf() shall return @p{(x)}.
 *   @traced_from{HLRQ_LIBM_CBRTF_CBRTF_02}
 * - @llrid{LLRQ_LIBM_CBRTF_CBRTF_03}: If @p hx, the bits of @p x without its
 *   sign bit, is not 0 and less than @p{0x00800000} (@p x is subnormal),
 *   @p cbrtf() shall set @p t to the float of bits
 *   @p{sign | ((high & 0x7fffffff) / 3 + B2)}, with @p sign the sign bit of
 *   @p x and @p high the bits of @p x times 2 raised to the power 24.
 *   @traced_from{HLRQ_LIBM_CBRTF_CBRTF_01}
 * - @llrid{LLRQ_LIBM_CBRTF_CBRTF_04}: If @p hx, the bits of @p x without its
 *   sign bit, is at least @p{0x00800000} and less than @p{0x7f800000},
 *   @p cbrtf() shall set @p t to the float of bits @p{sign | (hx / 3 + B1)},
 *   with @p sign the sign bit of @p x.
 *   @traced_from{HLRQ_LIBM_CBRTF_CBRTF_01}
 * - @llrid{LLRQ_LIBM_CBRTF_CBRTF_05}: If @p x is finite and not zero,
 *   @p cbrtf() shall set @p T to @p t converted to a double, then twice @p r to
 *   @p{T * T * T} and @p T to @p{T * ((double)x + x + r) / (x + r + r)}, and
 *   return @p T converted to a float.
 *   @traced_from{HLRQ_LIBM_CBRTF_CBRTF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_01}, @llrref{LLRQ_LIBM_CBRTF_CBRTF_02},
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_03}, @llrref{LLRQ_LIBM_CBRTF_CBRTF_04},
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_05}
 * 2. Set @p sign to @p{hx & 0x80000000}. @llrref{LLRQ_LIBM_CBRTF_CBRTF_01},
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_02}, @llrref{LLRQ_LIBM_CBRTF_CBRTF_03},
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_04}, @llrref{LLRQ_LIBM_CBRTF_CBRTF_05}
 * 3. Toggle the bits @p sign in @p hx. @llrref{LLRQ_LIBM_CBRTF_CBRTF_01},
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_02}, @llrref{LLRQ_LIBM_CBRTF_CBRTF_03},
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_04}, @llrref{LLRQ_LIBM_CBRTF_CBRTF_05}
 * 4. If @p hx is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_01}
 *    1. Return @p{(x + x)}.
 * 5. If @p hx is less than @p{0x00800000}: @llrref{LLRQ_LIBM_CBRTF_CBRTF_02},
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_03}
 *    1. If @p hx is equal to @p 0: @llrref{LLRQ_LIBM_CBRTF_CBRTF_02}
 *       1. Return @p{(x)}.
 *    2. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *       @p{0x4b800000}. @llrref{LLRQ_LIBM_CBRTF_CBRTF_03}
 *    3. Multiply @p t by @p x. @llrref{LLRQ_LIBM_CBRTF_CBRTF_03}
 *    4. Use the macro @p GET_FLOAT_WORD() with the arguments @p high and @p t.
 *       @llrref{LLRQ_LIBM_CBRTF_CBRTF_03}
 *    5. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *       @p{sign | ((high & 0x7fffffff) / 3 + B2)}.
 *       @llrref{LLRQ_LIBM_CBRTF_CBRTF_03}
 * 6. Otherwise: @llrref{LLRQ_LIBM_CBRTF_CBRTF_04}
 *    1. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *       @p{sign | (hx / 3 + B1)}.
 * 7. Set @p T to @p t. @llrref{LLRQ_LIBM_CBRTF_CBRTF_05}
 * 8. Set @p r to @p{T * T * T}. @llrref{LLRQ_LIBM_CBRTF_CBRTF_05}
 * 9. Set @p T to @p{T * ((double)x + x + r) / (x + r + r)}.
 *    @llrref{LLRQ_LIBM_CBRTF_CBRTF_05}
 * 10. Set @p r to @p{T * T * T}. @llrref{LLRQ_LIBM_CBRTF_CBRTF_05}
 * 11. Set @p T to @p{T * ((double)x + x + r) / (x + r + r)}.
 *     @llrref{LLRQ_LIBM_CBRTF_CBRTF_05}
 * 12. Return @p{(T)}. @llrref{LLRQ_LIBM_CBRTF_CBRTF_05}
 *
 * @calls
 * None.
 */
float
cbrtf(float x)
{
	double r,T;
	float t;
	int32_t hx;
	uint32_t sign;
	uint32_t high;

	GET_FLOAT_WORD(hx,x);
	sign = hx & 0x80000000; 		/* sign= sign(x) */
	hx ^= sign;
	if(hx >= 0x7f800000) {
	    return(x + x); /* cbrt(NaN,INF) is itself */
	}

    /* rough cbrt to 5 bits */
	if(hx < 0x00800000) { 		/* zero or subnormal? */
	    if(hx == 0) {
		return(x);		/* cbrt(+-0) is itself */
	    }
	    SET_FLOAT_WORD(t,0x4b800000); /* set t= 2**24 */
	    t *= x;
	    GET_FLOAT_WORD(high,t);
	    SET_FLOAT_WORD(t,sign | ((high & 0x7fffffff) / 3 + B2));
	} else {
	    SET_FLOAT_WORD(t,sign | (hx / 3 + B1));
	}

    /*
     * First step Halley iteration (solving t*t-x/t == 0) to 16 bits.  In
     * double precision so that its terms can be arranged for efficiency
     * without causing overflow or underflow.
     */
	T = t;
	r = T * T * T;
	T = T * ((double)x + x + r) / (x + r + r);

    /*
     * Second step Halley iteration to 47 bits.  In double precision for
     * efficiency and accuracy.
     */
	r = T * T * T;
	T = T * ((double)x + x + r) / (x + r + r);

    /* rounding to 24 bits is perfect in round-to-nearest mode */
	return(T);
}
