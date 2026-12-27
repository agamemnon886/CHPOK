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
 * Modified by Kirill Brazhnikov, 2026-12-17: scalbnf() tests n against 50000
 * and -50000 before it adds it to the exponent k, which overflowed for n near
 * INT_MAX (undefined behaviour); the tests of the old code that this makes
 * redundant are removed; high and low level requirements of scalbnf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_scalbnf.c -- float version of s_scalbn.c.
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
 * scalbnf() of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float
two25 = 3.355443200e+07,	/* 0x4c000000 */
twom25 = 2.9802322388e-08,	/* 0x33000000 */
huge = 1.0e+30,
tiny = 1.0e-30;

/**
 * @funcname scalbnf
 *
 * @description
 * Computes x times 2 raised to the power n, in float (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{n, int, [in] The power of 2.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{huge, const float, A constant of the algorithm}
 * @row{tiny, const float, A constant of the algorithm}
 * @row{two25, const float, A constant of the algorithm}
 * @row{twom25, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The bits of x}
 * @row{k, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SCALBNF_SCALBNF_01}: If @p x is finite and not zero and
 *   the magnitude of @p x multiplied by 2 raised to the power @p n is not
 *   greater than the largest finite float, @p scalbnf() shall return @p x
 *   multiplied by 2 raised to the power @p n, rounded to a float in the current
 *   rounding direction.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNF_SCALBNF_02, LLRQ_LIBM_SCALBNF_SCALBNF_05,
 *     LLRQ_LIBM_SCALBNF_SCALBNF_07, LLRQ_LIBM_SCALBNF_SCALBNF_08,
 *     LLRQ_LIBM_SCALBNF_SCALBNF_09}
 * - @hlrid{HLRQ_LIBM_SCALBNF_SCALBNF_02}: If @p x is +0 or -0, @p scalbnf()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNF_SCALBNF_01}
 * - @hlrid{HLRQ_LIBM_SCALBNF_SCALBNF_03}: If @p x is an infinity, @p scalbnf()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNF_SCALBNF_03}
 * - @hlrid{HLRQ_LIBM_SCALBNF_SCALBNF_04}: If @p x is a NaN, @p scalbnf() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNF_SCALBNF_03}
 * - @hlrid{HLRQ_LIBM_SCALBNF_SCALBNF_05}: If @p x is finite and not zero and
 *   the magnitude of @p x multiplied by 2 raised to the power @p n is greater
 *   than the largest finite float, @p scalbnf() shall return @p{HUGE_VALF} with
 *   the sign of @p x and raise @p{FE_OVERFLOW}, when the rounding direction is
 *   to nearest.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNF_SCALBNF_02, LLRQ_LIBM_SCALBNF_SCALBNF_04,
 *     LLRQ_LIBM_SCALBNF_SCALBNF_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SCALBNF_SCALBNF_01}: If @p k, the exponent field of @p x,
 *   @p{(ix & 0x7f800000) >> 23} with @p ix its bits, is 0 and @p{(ix &
 *   0x7fffffff)} is 0 (@p x is +0 or -0), @p scalbnf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_SCALBNF_SCALBNF_02}
 * - @llrid{LLRQ_LIBM_SCALBNF_SCALBNF_02}: If @p k, the exponent field of @p x,
 *   @p{(ix & 0x7f800000) >> 23} with @p ix its bits, is 0 and @p{(ix &
 *   0x7fffffff)} is not 0 (@p x is subnormal), @p scalbnf() shall multiply @p x
 *   by @p two25, set @p ix to the bits of the product and @p k to its exponent
 *   field minus 25.
 *   @traced_from{HLRQ_LIBM_SCALBNF_SCALBNF_01, HLRQ_LIBM_SCALBNF_SCALBNF_05}
 * - @llrid{LLRQ_LIBM_SCALBNF_SCALBNF_03}: If @p k, the exponent field of @p x,
 *   @p{(ix & 0x7f800000) >> 23} with @p ix its bits, is @p{0xff} (@p x is an
 *   infinity or a NaN), @p scalbnf() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_SCALBNF_SCALBNF_03, HLRQ_LIBM_SCALBNF_SCALBNF_04}
 * - @llrid{LLRQ_LIBM_SCALBNF_SCALBNF_04}: If @p x is finite and not zero and
 *   @p n is greater than 50000, @p scalbnf() shall call @p copysignf() once
 *   with @p huge and @p x, and return @p huge times the result.
 *   @traced_from{HLRQ_LIBM_SCALBNF_SCALBNF_05}
 * - @llrid{LLRQ_LIBM_SCALBNF_SCALBNF_05}: If @p x is finite and not zero and
 *   @p n is less than -50000, @p scalbnf() shall call @p copysignf() once with
 *   @p tiny and @p x, and return @p tiny times the result.
 *   @traced_from{HLRQ_LIBM_SCALBNF_SCALBNF_01}
 * - @llrid{LLRQ_LIBM_SCALBNF_SCALBNF_06}: If @p x is finite and not zero and
 *   @p n is at least -50000 and not greater than 50000, and @p k plus @p n,
 *   with @p k the exponent field of @p x (of @p x multiplied by 2 raised to the
 *   power 25, minus 25, for a subnormal @p x), is greater than @p{0xfe},
 *   @p scalbnf() shall call @p copysignf() once with @p huge and @p x, and
 *   return @p huge times the result.
 *   @traced_from{HLRQ_LIBM_SCALBNF_SCALBNF_05}
 * - @llrid{LLRQ_LIBM_SCALBNF_SCALBNF_07}: If @p x is finite and not zero and
 *   @p n is at least -50000 and not greater than 50000, and @p k plus @p n,
 *   with @p k the exponent field of @p x (of @p x multiplied by 2 raised to the
 *   power 25, minus 25, for a subnormal @p x), is greater than 0 and not
 *   greater than @p{0xfe}, @p scalbnf() shall set the bits of @p x to
 *   @p{(ix & 0x807fffff) | (k << 23)}, with @p k that sum, and return @p x.
 *   @traced_from{HLRQ_LIBM_SCALBNF_SCALBNF_01}
 * - @llrid{LLRQ_LIBM_SCALBNF_SCALBNF_08}: If @p x is finite and not zero and
 *   @p n is at least -50000 and not greater than 50000, and @p k plus @p n,
 *   with @p k the exponent field of @p x (of @p x multiplied by 2 raised to the
 *   power 25, minus 25, for a subnormal @p x), is not greater than -25,
 *   @p scalbnf() shall call @p copysignf() once with @p tiny and @p x, and
 *   return @p tiny times the result.
 *   @traced_from{HLRQ_LIBM_SCALBNF_SCALBNF_01}
 * - @llrid{LLRQ_LIBM_SCALBNF_SCALBNF_09}: If @p x is finite and not zero and
 *   @p n is at least -50000 and not greater than 50000, and @p k plus @p n,
 *   with @p k the exponent field of @p x (of @p x multiplied by 2 raised to the
 *   power 25, minus 25, for a subnormal @p x), is greater than -25 and not
 *   greater than 0, @p scalbnf() shall set the bits of @p x to
 *   @p{(ix & 0x807fffff) | (k << 23)}, with @p k that sum plus 25, and return
 *   @p x multiplied by @p twom25.
 *   @traced_from{HLRQ_LIBM_SCALBNF_SCALBNF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_01},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_02},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_03},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_04},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_05},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_06},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_07},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_08},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_09}
 * 2. Set @p k to @p{(ix & 0x7f800000) >> 23}.
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_01},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_02},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_03},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_04},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_05},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_06},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_07},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_08},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_09}
 * 3. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_01},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_02}
 *    1. If @p{(ix & 0x7fffffff)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_01}
 *       1. Return @p x.
 *    2. Multiply @p x by @p two25. @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_02}
 *    3. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *       @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_02}
 *    4. Set @p k to @p{((ix & 0x7f800000) >> 23) - 25}.
 *       @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_02}
 * 4. If @p k is equal to @p{0xff}: @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_03}
 *    1. Return @p{x + x}.
 * 5. If @p n is greater than @p 50000: @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_04}
 *    1. Return @p{huge * copysignf(huge,x)}.
 * 6. If @p n is less than @p -50000: @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_05}
 *    1. Return @p{tiny * copysignf(tiny,x)}.
 * 7. Set @p k to @p{k + n}. @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_06},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_07},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_08},
 *    @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_09}
 * 8. If @p k is greater than @p{0xfe}: @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_06}
 *    1. Return @p{huge * copysignf(huge,x)}.
 * 9. If @p k is greater than @p 0: @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_07}
 *    1. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *       @p{(ix & 0x807fffff) | (k << 23)}.
 *    2. Return @p x.
 * 10. If @p k is less than or equal to @p -25:
 *     @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_08}
 *     1. Return @p{tiny * copysignf(tiny,x)}.
 * 11. Add @p 25 to @p k. @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_09}
 * 12. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *     @p{(ix & 0x807fffff) | (k << 23)}. @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_09}
 * 13. Return @p{x * twom25}. @llrref{LLRQ_LIBM_SCALBNF_SCALBNF_09}
 *
 * @calls
 * - copysignf()
 */
float
scalbnf(float x, int n)
{
	int32_t k,ix;
	GET_FLOAT_WORD(ix,x);
        k = (ix & 0x7f800000) >> 23;		/* extract exponent */
        if (k == 0) {				/* 0 or subnormal x */
            if ((ix & 0x7fffffff) == 0) {
                return x; /* +-0 */
            }
	    x *= two25;
	    GET_FLOAT_WORD(ix,x);
	    k = ((ix & 0x7f800000) >> 23) - 25;
	    }
        if (k == 0xff) {
            return x + x;		/* NaN or Inf */
        }
        if (n > 50000) { 	/* k+n would overflow an int */
	    return huge * copysignf(huge,x);	/*overflow*/
        }
        if (n < -50000) {
	    return tiny * copysignf(tiny,x);	/*underflow*/
        }
        k = k + n;
        if (k > 0xfe) {
            return huge * copysignf(huge,x); /* overflow  */
        }
        if (k > 0) 				/* normal result */
	    {SET_FLOAT_WORD(x,(ix & 0x807fffff) | (k << 23)); return x;}
        if (k <= -25) {
	    return tiny * copysignf(tiny,x);	/*underflow*/
        }
        k += 25;				/* subnormal result */
	SET_FLOAT_WORD(x,(ix & 0x807fffff) | (k << 23));
        return x * twom25;
}
