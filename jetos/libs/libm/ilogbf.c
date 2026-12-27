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
 * Modified by Kirill Brazhnikov, 2026-12-17: ilogbf() raises the invalid
 * exception for 0, an infinity and a NaN, and returns FP_ILOGB0, INT_MAX and
 * FP_ILOGBNAN; the exponent of a subnormal x is counted on an unsigned copy of
 * its bits, as in FreeBSD's lib/msun/src/s_ilogbf.c (main, 2813ca7d2514) (the
 * old loop shifted a signed number into its sign bit, which is undefined
 * behaviour); high and low level requirements of ilogbf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_ilogbf.c -- float version of s_ilogb.c.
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
 * ilogbf() of libm (fdlibm, from Sun Microsystems).
 */

#include <fenv.h>
#include <limits.h>
#include <math.h>
#include "math_private.h"

/**
 * @funcname ilogbf
 *
 * @description
 * Returns the binary exponent of x, as an int.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The exponent of @p x (@p{FP_ILOGB0} for 0, @p{INT_MAX} for an
 * infinity, @p{FP_ILOGBNAN} for a NaN).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{i, uint32_t, The bits of a subnormal x, shifted left until its leading 1
 *   is the top bit}
 * @row{ix, int32_t, The exponent of a subnormal x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ILOGBF_ILOGBF_01}: If @p x is finite and not zero,
 *   @p ilogbf() shall return the exponent of @p x, the largest integer not
 *   greater than the base-2 logarithm of the magnitude of @p x, a subnormal
 *   @p x taken as if it were normalised.
 *   @traced_from{SRQ_LIBM_EXP_005}
 *   @traces_to{LLRQ_LIBM_ILOGBF_ILOGBF_02, LLRQ_LIBM_ILOGBF_ILOGBF_03}
 * - @hlrid{HLRQ_LIBM_ILOGBF_ILOGBF_02}: If @p x is +0 or -0, @p ilogbf() shall
 *   return @p{FP_ILOGB0} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_005}
 *   @traces_to{LLRQ_LIBM_ILOGBF_ILOGBF_01}
 * - @hlrid{HLRQ_LIBM_ILOGBF_ILOGBF_03}: If @p x is an infinity, @p ilogbf()
 *   shall return @p{INT_MAX} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_005}
 *   @traces_to{LLRQ_LIBM_ILOGBF_ILOGBF_05}
 * - @hlrid{HLRQ_LIBM_ILOGBF_ILOGBF_04}: If @p x is a NaN, @p ilogbf() shall
 *   return @p{FP_ILOGBNAN} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_005}
 *   @traces_to{LLRQ_LIBM_ILOGBF_ILOGBF_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ILOGBF_ILOGBF_01}: If @p hx, the bits of @p x without its
 *   sign bit, is 0 (@p x is +0 or -0), @p ilogbf() shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return @p{FP_ILOGB0}.
 *   @traced_from{HLRQ_LIBM_ILOGBF_ILOGBF_02}
 * - @llrid{LLRQ_LIBM_ILOGBF_ILOGBF_02}: If @p hx, the bits of @p x without its
 *   sign bit, is not 0 and is less than @p{0x00800000}, @p ilogbf() shall set
 *   @p ix to -126 and @p i to @p{(uint32_t)hx << 8}, subtract 1 from @p ix and
 *   shift @p i left by 1 bit while @p i is less than @p{0x7fffffff}, and return
 *   @p ix.
 *   @traced_from{HLRQ_LIBM_ILOGBF_ILOGBF_01}
 * - @llrid{LLRQ_LIBM_ILOGBF_ILOGBF_03}: If @p hx, the bits of @p x without its
 *   sign bit, is at least @p{0x00800000} and less than @p{0x7f800000},
 *   @p ilogbf() shall return @p{(hx >> 23) - 127}.
 *   @traced_from{HLRQ_LIBM_ILOGBF_ILOGBF_01}
 * - @llrid{LLRQ_LIBM_ILOGBF_ILOGBF_04}: If @p hx, the bits of @p x without its
 *   sign bit, is greater than @p{0x7f800000} (@p x is a NaN), @p ilogbf() shall
 *   call @p feraiseexcept() once with @p{FE_INVALID} and return
 *   @p{FP_ILOGBNAN}.
 *   @traced_from{HLRQ_LIBM_ILOGBF_ILOGBF_04}
 * - @llrid{LLRQ_LIBM_ILOGBF_ILOGBF_05}: If @p hx, the bits of @p x without its
 *   sign bit, is @p{0x7f800000} (@p x is an infinity), @p ilogbf() shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return @p{INT_MAX}.
 *   @traced_from{HLRQ_LIBM_ILOGBF_ILOGBF_03}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_01}, @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_02},
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_03}, @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_04},
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_05}
 * 2. Keep only the bits @p{0x7fffffff} of @p hx.
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_01}, @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_02},
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_03}, @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_04},
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_05}
 * 3. If @p hx is less than @p{0x00800000}: @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_01},
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_02}
 *    1. If @p hx is equal to @p 0: @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_01}
 *       1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *       2. Return @p{FP_ILOGB0}.
 *    2. Set @p i to @p{(uint32_t)hx << 8}. @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_02}
 *    3. Set @p ix to @p -126; then while @p i is less than @p{0x7fffffff},
 *       repeat (after each pass: shift @p i left by @p 1 bits):
 *       @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_02}
 *       1. Subtract @p 1 from @p ix.
 *    4. Return @p ix. @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_02}
 * 4. Otherwise, if @p hx is less than @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_03}
 *    1. Return @p{(hx >> 23) - 127}.
 * 5. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_04}, @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_05}
 * 6. If @p hx is greater than @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_04}
 *    1. Return @p{FP_ILOGBNAN}.
 * 7. Return @p{INT_MAX}. @llrref{LLRQ_LIBM_ILOGBF_ILOGBF_05}
 *
 * @calls
 * - feraiseexcept()
 */
int
ilogbf(float x)
{
	int32_t hx,ix;
	uint32_t i;

	GET_FLOAT_WORD(hx,x);
	hx &= 0x7fffffff;
	if(hx < 0x00800000) {
	    if(hx == 0) {
		feraiseexcept(FE_INVALID);
		return FP_ILOGB0;
	    }
	    /* subnormal x */
	    i = (uint32_t)hx << 8;
	    for (ix = -126; i < 0x7fffffff; i <<= 1) {
		ix -= 1;
	    }
	    return ix;
	}
	else if (hx < 0x7f800000) {
	    return (hx >> 23) - 127;
	}
	feraiseexcept(FE_INVALID);
	if (hx > 0x7f800000) {
	    return FP_ILOGBNAN;
	}
	return INT_MAX;
}
