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
 * Modified by Kirill Brazhnikov, 2026-12-17: scalbn() tests n against 50000 and
 * -50000 before it adds it to the exponent k, which overflowed for n near
 * INT_MAX (undefined behaviour); the tests of the old code that this makes
 * redundant are removed; high and low level requirements of scalbn().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_scalbn.c 5.1 93/09/24 */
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
 * scalbn() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * scalbn (double x, int n)
 * scalbn(x,n) returns x* 2**n  computed by  exponent
 * manipulation rather than by actually performing an
 * exponentiation or a multiplication.
 */

#include <math.h>
#include "math_private.h"

static const double
two54 = 1.80143985094819840000e+16, /* 0x43500000, 0x00000000 */
twom54 = 5.55111512312578270212e-17, /* 0x3C900000, 0x00000000 */
huge = 1.0e+300,
tiny = 1.0e-300;

/**
 * @funcname scalbn
 *
 * @description
 * Computes x times 2 raised to the power n (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{n, int, [in] The power of 2.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{huge, const double, A constant of the algorithm}
 * @row{tiny, const double, A constant of the algorithm}
 * @row{two54, const double, A constant of the algorithm}
 * @row{twom54, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{k, int32_t, A temporary of the computation}
 * @row{lx, int32_t, The low word of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SCALBN_SCALBN_01}: If @p x is finite and not zero and the
 *   magnitude of @p x multiplied by 2 raised to the power @p n is not greater
 *   than the largest finite double, @p scalbn() shall return @p x multiplied by
 *   2 raised to the power @p n, rounded to a double in the current rounding
 *   direction.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBN_SCALBN_02, LLRQ_LIBM_SCALBN_SCALBN_05,
 *     LLRQ_LIBM_SCALBN_SCALBN_07, LLRQ_LIBM_SCALBN_SCALBN_08,
 *     LLRQ_LIBM_SCALBN_SCALBN_09}
 * - @hlrid{HLRQ_LIBM_SCALBN_SCALBN_02}: If @p x is +0 or -0, @p scalbn() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBN_SCALBN_01}
 * - @hlrid{HLRQ_LIBM_SCALBN_SCALBN_03}: If @p x is an infinity, @p scalbn()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBN_SCALBN_03}
 * - @hlrid{HLRQ_LIBM_SCALBN_SCALBN_04}: If @p x is a NaN, @p scalbn() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBN_SCALBN_03}
 * - @hlrid{HLRQ_LIBM_SCALBN_SCALBN_05}: If @p x is finite and not zero and the
 *   magnitude of @p x multiplied by 2 raised to the power @p n is greater than
 *   the largest finite double, @p scalbn() shall return @p{HUGE_VAL} with the
 *   sign of @p x and raise @p{FE_OVERFLOW}, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBN_SCALBN_02, LLRQ_LIBM_SCALBN_SCALBN_04,
 *     LLRQ_LIBM_SCALBN_SCALBN_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SCALBN_SCALBN_01}: If @p k, the exponent field of @p x,
 *   @p{((uint32_t)hx & 0x7ff00000) >> 20} with @p hx its high word, is 0 and
 *   @p{(lx | (hx & 0x7fffffff))}, with @p lx the low word of @p x, is 0 (@p x
 *   is +0 or -0), @p scalbn() shall return @p x.
 *   @traced_from{HLRQ_LIBM_SCALBN_SCALBN_02}
 * - @llrid{LLRQ_LIBM_SCALBN_SCALBN_02}: If @p k, the exponent field of @p x,
 *   @p{((uint32_t)hx & 0x7ff00000) >> 20} with @p hx its high word, is 0 and
 *   @p{(lx | (hx & 0x7fffffff))}, with @p lx the low word of @p x, is not 0 (@p
 *   x is subnormal), @p scalbn() shall multiply @p x by @p two54, set @p hx to
 *   the high word of the product and @p k to its exponent field minus 54.
 *   @traced_from{HLRQ_LIBM_SCALBN_SCALBN_01, HLRQ_LIBM_SCALBN_SCALBN_05}
 * - @llrid{LLRQ_LIBM_SCALBN_SCALBN_03}: If @p k, the exponent field of @p x,
 *   @p{((uint32_t)hx & 0x7ff00000) >> 20} with @p hx its high word, is
 *   @p{0x7ff} (@p x is an infinity or a NaN), @p scalbn() shall return @p{x +
 *   x}.
 *   @traced_from{HLRQ_LIBM_SCALBN_SCALBN_03, HLRQ_LIBM_SCALBN_SCALBN_04}
 * - @llrid{LLRQ_LIBM_SCALBN_SCALBN_04}: If @p x is finite and not zero and @p n
 *   is greater than 50000, @p scalbn() shall call @p copysign() once with
 *   @p huge and @p x, and return @p huge times the result.
 *   @traced_from{HLRQ_LIBM_SCALBN_SCALBN_05}
 * - @llrid{LLRQ_LIBM_SCALBN_SCALBN_05}: If @p x is finite and not zero and @p n
 *   is less than -50000, @p scalbn() shall call @p copysign() once with @p tiny
 *   and @p x, and return @p tiny times the result.
 *   @traced_from{HLRQ_LIBM_SCALBN_SCALBN_01}
 * - @llrid{LLRQ_LIBM_SCALBN_SCALBN_06}: If @p x is finite and not zero and @p n
 *   is at least -50000 and not greater than 50000, and @p k plus @p n, with
 *   @p k the exponent field of @p x (of @p x multiplied by 2 raised to the
 *   power 54, minus 54, for a subnormal @p x), is greater than @p{0x7fe},
 *   @p scalbn() shall call @p copysign() once with @p huge and @p x, and return
 *   @p huge times the result.
 *   @traced_from{HLRQ_LIBM_SCALBN_SCALBN_05}
 * - @llrid{LLRQ_LIBM_SCALBN_SCALBN_07}: If @p x is finite and not zero and @p n
 *   is at least -50000 and not greater than 50000, and @p k plus @p n, with
 *   @p k the exponent field of @p x (of @p x multiplied by 2 raised to the
 *   power 54, minus 54, for a subnormal @p x), is greater than 0 and not
 *   greater than @p{0x7fe}, @p scalbn() shall set the high word of @p x to
 *   @p{(hx & 0x800fffff) | (k << 20)}, with @p k that sum, and return @p x.
 *   @traced_from{HLRQ_LIBM_SCALBN_SCALBN_01}
 * - @llrid{LLRQ_LIBM_SCALBN_SCALBN_08}: If @p x is finite and not zero and @p n
 *   is at least -50000 and not greater than 50000, and @p k plus @p n, with
 *   @p k the exponent field of @p x (of @p x multiplied by 2 raised to the
 *   power 54, minus 54, for a subnormal @p x), is not greater than -54,
 *   @p scalbn() shall call @p copysign() once with @p tiny and @p x, and return
 *   @p tiny times the result.
 *   @traced_from{HLRQ_LIBM_SCALBN_SCALBN_01}
 * - @llrid{LLRQ_LIBM_SCALBN_SCALBN_09}: If @p x is finite and not zero and @p n
 *   is at least -50000 and not greater than 50000, and @p k plus @p n, with
 *   @p k the exponent field of @p x (of @p x multiplied by 2 raised to the
 *   power 54, minus 54, for a subnormal @p x), is greater than -54 and not
 *   greater than 0, @p scalbn() shall set the high word of @p x to
 *   @p{(hx & 0x800fffff) | (k << 20)}, with @p k that sum plus 54, and return
 *   @p x multiplied by @p twom54.
 *   @traced_from{HLRQ_LIBM_SCALBN_SCALBN_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_01}, @llrref{LLRQ_LIBM_SCALBN_SCALBN_02},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_03}, @llrref{LLRQ_LIBM_SCALBN_SCALBN_04},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_05}, @llrref{LLRQ_LIBM_SCALBN_SCALBN_06},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_07}, @llrref{LLRQ_LIBM_SCALBN_SCALBN_08},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_09}
 * 2. Set @p k to @p{((uint32_t)hx & 0x7ff00000) >> 20}.
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_01}, @llrref{LLRQ_LIBM_SCALBN_SCALBN_02},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_03}, @llrref{LLRQ_LIBM_SCALBN_SCALBN_04},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_05}, @llrref{LLRQ_LIBM_SCALBN_SCALBN_06},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_07}, @llrref{LLRQ_LIBM_SCALBN_SCALBN_08},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_09}
 * 3. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_SCALBN_SCALBN_01},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_02}
 *    1. If @p{(lx | (hx & 0x7fffffff))} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_SCALBN_SCALBN_01}
 *       1. Return @p x.
 *    2. Multiply @p x by @p two54. @llrref{LLRQ_LIBM_SCALBN_SCALBN_02}
 *    3. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *       @llrref{LLRQ_LIBM_SCALBN_SCALBN_02}
 *    4. Set @p k to @p{(((uint32_t)hx & 0x7ff00000) >> 20) - 54}.
 *       @llrref{LLRQ_LIBM_SCALBN_SCALBN_02}
 * 4. If @p k is equal to @p{0x7ff}: @llrref{LLRQ_LIBM_SCALBN_SCALBN_03}
 *    1. Return @p{x + x}.
 * 5. If @p n is greater than @p 50000: @llrref{LLRQ_LIBM_SCALBN_SCALBN_04}
 *    1. Return @p{huge * copysign(huge,x)}.
 * 6. If @p n is less than @p -50000: @llrref{LLRQ_LIBM_SCALBN_SCALBN_05}
 *    1. Return @p{tiny * copysign(tiny,x)}.
 * 7. Set @p k to @p{k + n}. @llrref{LLRQ_LIBM_SCALBN_SCALBN_06},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_07}, @llrref{LLRQ_LIBM_SCALBN_SCALBN_08},
 *    @llrref{LLRQ_LIBM_SCALBN_SCALBN_09}
 * 8. If @p k is greater than @p{0x7fe}: @llrref{LLRQ_LIBM_SCALBN_SCALBN_06}
 *    1. Return @p{huge * copysign(huge,x)}.
 * 9. If @p k is greater than @p 0: @llrref{LLRQ_LIBM_SCALBN_SCALBN_07}
 *    1. Use the macro @p SET_HIGH_WORD() with the arguments @p x and
 *       @p{(hx & 0x800fffff) | (k << 20)}.
 *    2. Return @p x.
 * 10. If @p k is less than or equal to @p -54:
 *     @llrref{LLRQ_LIBM_SCALBN_SCALBN_08}
 *     1. Return @p{tiny * copysign(tiny,x)}.
 * 11. Add @p 54 to @p k. @llrref{LLRQ_LIBM_SCALBN_SCALBN_09}
 * 12. Use the macro @p SET_HIGH_WORD() with the arguments @p x and
 *     @p{(hx & 0x800fffff) | (k << 20)}. @llrref{LLRQ_LIBM_SCALBN_SCALBN_09}
 * 13. Return @p{x * twom54}. @llrref{LLRQ_LIBM_SCALBN_SCALBN_09}
 *
 * @calls
 * - copysign()
 */
double
scalbn(double x, int n)
{
	int32_t k,hx,lx;
	EXTRACT_WORDS(hx,lx,x);
        k = ((uint32_t)hx & 0x7ff00000) >> 20;		/* extract exponent */
        if (k == 0) {				/* 0 or subnormal x */
            if ((lx | (hx & 0x7fffffff)) == 0) {
                return x; /* +-0 */
            }
	    x *= two54;
	    GET_HIGH_WORD(hx,x);
	    k = (((uint32_t)hx & 0x7ff00000) >> 20) - 54;
	    }
        if (k == 0x7ff) {
            return x + x;		/* NaN or Inf */
        }
        if (n > 50000) { 	/* k+n would overflow an int */
	    return huge * copysign(huge,x);	/*overflow*/
        }
        if (n < -50000) {
	    return tiny * copysign(tiny,x);	/*underflow*/
        }
        k = k + n;
        if (k > 0x7fe) {
            return huge * copysign(huge,x); /* overflow  */
        }
        if (k > 0) 				/* normal result */
	    {SET_HIGH_WORD(x,(hx & 0x800fffff) | (k << 20)); return x;}
        if (k <= -54) {
	    return tiny * copysign(tiny,x);	/*underflow*/
        }
        k += 54;				/* subnormal result */
	SET_HIGH_WORD(x,(hx & 0x800fffff) | (k << 20));
        return x * twom54;
}
