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
 * Modified by Kirill Brazhnikov, 2026-12-17: high and low level requirements of
 * frexp().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_frexp.c 5.1 93/09/24 */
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
 * frexp() of libm (fdlibm, from Sun Microsystems).
 */
/*
 * for non-zero x
 *	x = frexp(arg,&exp);
 * return a double fp quantity x such that 0.5 <= |x| <1.0
 * and the corresponding binary exponent "exp". That is
 *	arg = x*2^exp.
 * If arg is inf, 0.0, or NaN, then frexp(arg,&exp) returns arg
 * with *exp=0.
 */

#include <math.h>
#include "math_private.h"

static const double
two54 = 1.80143985094819840000e+16; /* 0x43500000, 0x00000000 */

/**
 * @funcname frexp
 *
 * @description
 * Splits x into a mantissa in [0.5, 1) and a power of 2.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{eptr, int *, [out] Where the power of 2 is stored.}
 * @endtable
 *
 * @return The mantissa.
 *
 * @globals
 * @table
 * @row{two54, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{lx, int32_t, The low word of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FREXP_FREXP_01}: If @p x is finite and not zero,
 *   @p frexp() shall return the double of magnitude in [0.5, 1) and with the
 *   sign of @p x that, multiplied by 2 raised to the power of an integer, is
 *   @p x, and store that integer at @p eptr.
 *   @traced_from{SRQ_LIBM_EXP_004}
 *   @traces_to{LLRQ_LIBM_FREXP_FREXP_02, LLRQ_LIBM_FREXP_FREXP_03}
 * - @hlrid{HLRQ_LIBM_FREXP_FREXP_02}: If @p x is +0 or -0, @p frexp() shall
 *   return @p x and store 0 at @p eptr.
 *   @traced_from{SRQ_LIBM_EXP_004}
 *   @traces_to{LLRQ_LIBM_FREXP_FREXP_01}
 * - @hlrid{HLRQ_LIBM_FREXP_FREXP_03}: If @p x is an infinity, @p frexp() shall
 *   return @p x and store 0 at @p eptr.
 *   @traced_from{SRQ_LIBM_EXP_004}
 *   @traces_to{LLRQ_LIBM_FREXP_FREXP_01}
 * - @hlrid{HLRQ_LIBM_FREXP_FREXP_04}: If @p x is a NaN, @p frexp() shall return
 *   a NaN and store 0 at @p eptr.
 *   @traced_from{SRQ_LIBM_EXP_004}
 *   @traces_to{LLRQ_LIBM_FREXP_FREXP_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FREXP_FREXP_01}: If @p ix, the high word of @p x without
 *   its sign bit, is at least @p{0x7ff00000} or @p{(ix | lx)}, with @p lx the
 *   low word of @p x, is 0 (@p x is +0, -0, an infinity or a NaN), @p frexp()
 *   shall store 0 at @p eptr and return @p x.
 *   @traced_from{HLRQ_LIBM_FREXP_FREXP_02, HLRQ_LIBM_FREXP_FREXP_03,
 *     HLRQ_LIBM_FREXP_FREXP_04}
 * - @llrid{LLRQ_LIBM_FREXP_FREXP_02}: If @p ix, the high word of @p x without
 *   its sign bit, is less than @p{0x00100000} and @p{(ix | lx)} is not 0 (@p x
 *   is subnormal), @p frexp() shall multiply @p x by @p{two54}, set @p hx to
 *   the high word of the product and @p ix to @p{hx & 0x7fffffff}, and store
 *   -54 at @p eptr.
 *   @traced_from{HLRQ_LIBM_FREXP_FREXP_01}
 * - @llrid{LLRQ_LIBM_FREXP_FREXP_03}: If @p x is finite and not zero,
 *   @p frexp() shall add @p{((uint32_t)ix >> 20) - 1022} to the value at
 *   @p eptr, 0 before for a normal @p x, set the high word of @p x to @p{(hx &
 *   0x800fffff) | 0x3fe00000} and return @p x.
 *   @traced_from{HLRQ_LIBM_FREXP_FREXP_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_FREXP_FREXP_01}, @llrref{LLRQ_LIBM_FREXP_FREXP_02},
 *    @llrref{LLRQ_LIBM_FREXP_FREXP_03}
 * 2. Set @p ix to @p{0x7fffffff & hx}. @llrref{LLRQ_LIBM_FREXP_FREXP_01},
 *    @llrref{LLRQ_LIBM_FREXP_FREXP_02}, @llrref{LLRQ_LIBM_FREXP_FREXP_03}
 * 3. Set @p{*eptr} to @p 0. @llrref{LLRQ_LIBM_FREXP_FREXP_01},
 *    @llrref{LLRQ_LIBM_FREXP_FREXP_02}, @llrref{LLRQ_LIBM_FREXP_FREXP_03}
 * 4. If @p ix is greater than or equal to @p{0x7ff00000} or @p{(ix | lx)} is
 *    equal to @p 0: @llrref{LLRQ_LIBM_FREXP_FREXP_01}
 *    1. Return @p x.
 * 5. If @p ix is less than @p{0x00100000}: @llrref{LLRQ_LIBM_FREXP_FREXP_02}
 *    1. Multiply @p x by @p two54.
 *    2. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    3. Set @p ix to @p{hx & 0x7fffffff}.
 *    4. Set @p{*eptr} to @p -54.
 * 6. Add @p{((uint32_t)ix >> 20) - 1022} to @p{*eptr}.
 *    @llrref{LLRQ_LIBM_FREXP_FREXP_03}
 * 7. Set @p hx to @p{(hx & 0x800fffff) | 0x3fe00000}.
 *    @llrref{LLRQ_LIBM_FREXP_FREXP_03}
 * 8. Use the macro @p SET_HIGH_WORD() with the arguments @p x and @p hx.
 *    @llrref{LLRQ_LIBM_FREXP_FREXP_03}
 * 9. Return @p x. @llrref{LLRQ_LIBM_FREXP_FREXP_03}
 *
 * @calls
 * None.
 */
double
frexp(double x, int *eptr)
{
	int32_t hx, ix, lx;
	EXTRACT_WORDS(hx,lx,x);
	ix = 0x7fffffff & hx;
	*eptr = 0;
	if(ix >= 0x7ff00000 || ((ix | lx) == 0)) {
	    return x;	/* 0,inf,nan */
	}
	if (ix < 0x00100000) {		/* subnormal */
	    x *= two54;
	    GET_HIGH_WORD(hx,x);
	    ix = hx & 0x7fffffff;
	    *eptr = -54;
	}
	*eptr += ((uint32_t)ix >> 20) - 1022;
	hx = (hx & 0x800fffff) | 0x3fe00000;
	SET_HIGH_WORD(x,hx);
	return x;
}
