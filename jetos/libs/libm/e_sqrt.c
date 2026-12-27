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
 * Created by julien on Fri Jan 30 13:44:27 2009 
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
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_sqrt() adds the exponent
 * m to the result as (int32_t)((uint32_t)m << 20): m is negative for a result
 * below 1, and a left shift of a negative number is undefined behaviour (the
 * sanitizer stopped there). The bits of the low word are moved into the high
 * word of a subnormal x only when it is shifted (i is not 0): a shift by 32 is
 * undefined behaviour; high and low level requirements of __ieee754_sqrt().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_sqrt.c 5.1 93/09/24 */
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
 * @p{__ieee754_sqrt()} of libm (fdlibm, from Sun Microsystems).
 */
/* __ieee754_sqrt(x)
 * Return correctly rounded sqrt.
 *           ------------------------------------------
 *	     |  Use the hardware sqrt if you have one |
 *           ------------------------------------------
 * Method:
 *   Bit by bit method using integer arithmetic. (Slow, but portable)
 *   1. Normalization
 *	Scale x to y in [1,4) with even powers of 2:
 *	find an integer k such that  1 <= (y=x*2^(2k)) < 4, then
 *		sqrt(x) = 2^k * sqrt(y)
 *   2. Bit by bit computation
 *	Let q  = sqrt(y) truncated to i bit after binary point (q = 1),
 *	     i							 0
 *                                     i+1         2
 *	    s  = 2*q , and	y  =  2   * ( y - q  ).		(1)
 *	     i      i            i                 i
 *
 *	To compute q    from q , one checks whether
 *		    i+1       i
 *
 *			      -(i+1) 2
 *			(q + 2      ) <= y.			(2)
 *     			  i
 *							      -(i+1)
 *	If (2) is false, then q   = q ; otherwise q   = q  + 2      .
 *		 	       i+1   i             i+1   i
 *
 *	With some algebric manipulation, it is not difficult to see
 *	that (2) is equivalent to
 *                             -(i+1)
 *			s  +  2       <= y			(3)
 *			 i                i
 *
 *	The advantage of (3) is that s  and y  can be computed by
 *				      i      i
 *	the following recurrence formula:
 *	    if (3) is false
 *
 *	    s     =  s  ,	y    = y   ;			(4)
 *	     i+1      i		 i+1    i
 *
 *	    otherwise,
 *                         -i                     -(i+1)
 *	    s	  =  s  + 2  ,  y    = y  -  s  - 2  		(5)
 *           i+1      i          i+1    i     i
 *
 *	One may easily use induction to prove (4) and (5).
 *	Note. Since the left hand side of (3) contain only i+2 bits,
 *	      it does not necessary to do a full (53-bit) comparison
 *	      in (3).
 *   3. Final rounding
 *	After generating the 53 bits result, we compute one more bit.
 *	Together with the remainder, we can decide whether the
 *	result is exact, bigger than 1/2ulp, or less than 1/2ulp
 *	(it will never equal to 1/2ulp).
 *	The rounding mode can be detected by checking whether
 *	huge + tiny is equal to huge, and whether huge - tiny is
 *	equal to huge for some floating point number "huge" and "tiny".
 *
 * Special cases:
 *	sqrt(+-0) = +-0 	... exact
 *	sqrt(inf) = inf
 *	sqrt(-ve) = NaN		... with invalid signal
 *	sqrt(NaN) = NaN		... with invalid signal for signaling NaN
 *
 * Other methods : see the appended file at the end of the program below.
 *---------------
 */

#include <types.h>
#include "math_private.h"

static	const double	one = 1.0, tiny = 1.0e-300;

/**
 * @funcname __ieee754_sqrt
 *
 * @description
 * Computes the square root of x: the IEEE 754 core of sqrt().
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
 * @row{one, const double, A constant of the algorithm}
 * @row{tiny, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix0, int32_t, The high word of x}
 * @row{ix1, uint32_t, The low word of x}
 * @row{m, int32_t, A temporary of the computation}
 * @row{q, int32_t, A temporary of the computation}
 * @row{q1, uint32_t, A temporary of the computation}
 * @row{r, uint32_t, A temporary of the computation}
 * @row{s0, int32_t, A temporary of the computation}
 * @row{s1, uint32_t, A temporary of the computation}
 * @row{sign, int32_t, A temporary of the computation}
 * @row{t, int32_t, A temporary of the computation}
 * @row{t1, uint32_t, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}: If @p x is positive and finite,
 *   @p{__ieee754_sqrt()} shall return the square root of @p x, rounded to a
 *   double in the current rounding direction.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_04,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_05, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_06,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_07, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_08,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_09, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_12,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_15, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_16,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_17, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_18,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_19, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_20,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_21, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25, LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 * - @hlrid{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_02}: If @p x is +0 or -0,
 *   @p{__ieee754_sqrt()} shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_02}
 * - @hlrid{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_03}: If @p x is +infinity,
 *   @p{__ieee754_sqrt()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @hlrid{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_04}: If @p x is negative, -infinity
 *   included, @p{__ieee754_sqrt()} shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_01,
 *     LLRQ_LIBM_E_SQRT___IEEE754_SQRT_03}
 * - @hlrid{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_05}: If @p x is a NaN,
 *   @p{__ieee754_sqrt()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}: If the exponent bits of @p ix0,
 *   the high word of @p x, @p{(ix0 & 0x7ff00000)}, are @p{0x7ff00000} (@p x is
 *   an infinity or a NaN), @p{__ieee754_sqrt()} shall return @p{x * x + x}.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_03,
 *     HLRQ_LIBM_E_SQRT___IEEE754_SQRT_04, HLRQ_LIBM_E_SQRT___IEEE754_SQRT_05}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_02}: If @p ix0, the high word of
 *   @p x, is not greater than 0 and @p{((ix0 & (~sign)) | ix1)}, with @p ix1
 *   the low word of @p x, is 0 (@p x is +0 or -0), @p{__ieee754_sqrt()} shall
 *   return @p x.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_02}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_03}: If @p ix0, the high word of
 *   @p x, is less than 0 and @p{((ix0 & (~sign)) | ix1)} is not 0 (@p x is
 *   negative and finite), @p{__ieee754_sqrt()} shall return @p{(x - x) / (x -
 *   x)}.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_04}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_04}: If @p x is positive and finite,
 *   and @p m, its exponent field @p{(ix0 >> 20)}, is 0 (@p x is subnormal),
 *   @p{__ieee754_sqrt()} shall subtract 21 from @p m, set the bits
 *   @p{(ix1 >> 11)} in @p ix0 and shift @p ix1 left by 21 bits while @p ix0 is
 *   0, then shift @p ix0 left by 1 bit, counting the shifts in @p i, until its
 *   bit @p{0x00100000} is set, and subtract @p{i - 1} from @p m.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_05}: If @p x is positive and finite,
 *   @p x is subnormal and @p i is not 0, @p{__ieee754_sqrt()} shall set the
 *   bits @p{(ix1 >> (32 - i))} in @p ix0 and shift @p ix1 left by @p i bits.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_06}: If @p x is positive and finite,
 *   @p x is subnormal and @p i is 0, @p{__ieee754_sqrt()} shall leave @p ix0
 *   and @p ix1 as they are.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_07}: If @p x is positive and finite,
 *   @p{__ieee754_sqrt()} shall subtract 1023 from @p m and set @p ix0 to
 *   @p{(ix0 & 0x000fffff) | 0x00100000}.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_08}: If @p x is positive and finite,
 *   and @p m is odd, @p{__ieee754_sqrt()} shall add @p{ix0 + ((ix1 & sign) >>
 *   31)} to @p ix0 and @p ix1 to @p ix1 (double the fraction).
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_09}: If @p x is positive and finite,
 *   and @p m is even, @p{__ieee754_sqrt()} shall leave @p ix0 and @p ix1 as
 *   they are.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}: If @p x is positive and finite,
 *   @p{__ieee754_sqrt()} shall shift @p m right by 1 bit, add @p{ix0 +
 *   ((ix1 & sign) >> 31)} to @p ix0 and @p ix1 to @p ix1, set @p q, @p q1,
 *   @p s0 and @p s1 to 0 and @p r to @p{0x00200000}, and, while @p r is not 0,
 *   set @p t to @p{s0 + r}, then add @p{ix0 + ((ix1 & sign) >> 31)} to @p ix0
 *   and @p ix1 to @p ix1 and shift @p r right by 1 bit.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11}: If @p x is positive and finite,
 *   and @p t is not greater than @p ix0 in the first loop, @p{__ieee754_sqrt()}
 *   shall set @p s0 to @p{t + r}, subtract @p t from @p ix0 and add @p r to
 *   @p q.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_12}: If @p x is positive and finite,
 *   and @p t is greater than @p ix0 in the first loop, @p{__ieee754_sqrt()}
 *   shall leave @p s0, @p ix0 and @p q as they are.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13}: If @p x is positive and finite,
 *   @p{__ieee754_sqrt()} shall set @p r to @p sign and, while @p r is not 0,
 *   set @p t1 to @p{s1 + r} and @p t to @p s0, then add @p{ix0 +
 *   ((ix1 & sign) >> 31)} to @p ix0 and @p ix1 to @p ix1 and shift @p r right
 *   by 1 bit.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14}: If @p x is positive and finite,
 *   and, in the second loop, @p t is less than @p ix0, or equal to @p ix0 with
 *   @p t1 not greater than @p ix1, @p{__ieee754_sqrt()} shall set @p s1 to
 *   @p{t1 + r}, subtract @p t from @p ix0 and @p t1 from @p ix1, and add @p r
 *   to @p q1.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_15}: If @p x is positive and finite,
 *   and, in the second loop, @p t is greater than @p ix0, or equal to @p ix0
 *   with @p t1 greater than @p ix1, @p{__ieee754_sqrt()} shall leave @p s1,
 *   @p ix0, @p ix1 and @p q1 as they are.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_16}: If @p x is positive and finite,
 *   @p s1 is set, the bit @p sign of @p t1 is set and that of @p s1 is not (a
 *   carry), @p{__ieee754_sqrt()} shall add 1 to @p s0.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_17}: If @p x is positive and finite,
 *   @p s1 is set and the bit @p sign of @p t1 is not set or that of @p s1 is
 *   set, @p{__ieee754_sqrt()} shall leave @p s0 as it is.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_18}: If @p x is positive and finite,
 *   @p s1 is set and @p ix1 is less than @p t1 before the subtraction (a
 *   borrow), @p{__ieee754_sqrt()} shall subtract 1 from @p ix0.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_19}: If @p x is positive and finite,
 *   @p s1 is set and @p ix1 is not less than @p t1, @p{__ieee754_sqrt()} shall
 *   leave @p ix0 as it is after subtracting @p t.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_20}: If @p x is positive and finite,
 *   and @p{(ix0 | ix1)} is 0 after the loops (the root is exact),
 *   @p{__ieee754_sqrt()} shall leave @p q and @p q1 as they are.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_21}: If @p x is positive and finite,
 *   @p{(ix0 | ix1)} is not 0 and @p{one - tiny} is less than @p one (the
 *   rounding direction is downward or toward zero), @p{__ieee754_sqrt()} shall
 *   leave @p q and @p q1 as they are.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22}: If @p x is positive and finite,
 *   @p{(ix0 | ix1)} is not 0, @p{one - tiny} is not less than @p one and @p q1
 *   is @p{(uint32_t)0xffffffff}, @p{__ieee754_sqrt()} shall set @p q1 to 0 and
 *   add 1 to @p q.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23}: If @p x is positive and finite,
 *   @p{(ix0 | ix1)} is not 0, @p{one - tiny} is not less than @p one, @p q1 is
 *   not @p{(uint32_t)0xffffffff}, @p{one + tiny} is greater than @p one (the
 *   rounding direction is upward) and @p q1 is @p{(uint32_t)0xfffffffe},
 *   @p{__ieee754_sqrt()} shall add 1 to @p q and 2 to @p q1.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24}: If @p x is positive and finite,
 *   @p{(ix0 | ix1)} is not 0, @p{one - tiny} is not less than @p one, @p q1 is
 *   not @p{(uint32_t)0xffffffff}, @p{one + tiny} is greater than @p one and
 *   @p q1 is not @p{(uint32_t)0xfffffffe}, @p{__ieee754_sqrt()} shall add 2 to
 *   @p q1.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25}: If @p x is positive and finite,
 *   @p{(ix0 | ix1)} is not 0, @p{one - tiny} is not less than @p one, @p q1 is
 *   not @p{(uint32_t)0xffffffff} and @p{one + tiny} is not greater than @p one
 *   (the rounding direction is to nearest), @p{__ieee754_sqrt()} shall add
 *   @p{(q1 & 1)} to @p q1.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 * - @llrid{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}: If @p x is positive and finite,
 *   @p{__ieee754_sqrt()} shall return the double whose high word is
 *   @p{(q >> 1) + 0x3fe00000} plus @p{(int32_t)((uint32_t)m << 20)} and whose
 *   low word is @p{q1 >> 1}, with its bit @p sign set if @p{(q & 1)} is 1 and
 *   clear if it is not.
 *   @traced_from{HLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 *
 * @design
 * 1. Set @p sign to @p{(int)0x80000000}.
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_01},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_02},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_03},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_04},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_05},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_06},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_07},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_08},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_09},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_12},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_15},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_16},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_17},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_18},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_19},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_20},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_21},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p ix0, @p ix1 and
 *    @p x. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_01},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_02},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_03},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_04},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_05},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_06},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_07},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_08},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_09},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_12},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_15},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_16},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_17},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_18},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_19},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_20},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_21},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 * 3. If @p{(ix0 & 0x7ff00000)} is equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_01}
 *    1. Return @p{x * x + x}.
 * 4. If @p ix0 is less than or equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_02},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_03}
 *    1. If @p{((ix0 & (~sign)) | ix1)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_02}
 *       1. Return @p x.
 *    2. Otherwise, if @p ix0 is less than @p 0:
 *       @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_03}
 *       1. Return @p{(x - x) / (x - x)}.
 * 5. Set @p m to @p{(ix0 >> 20)}. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_04},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_05},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_06},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_07},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_08},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_09},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_12},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_15},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_16},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_17},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_18},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_19},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_20},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_21},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 * 6. If @p m is equal to @p 0: @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_04},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_05},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_06}
 *    1. While @p ix0 is equal to @p 0:
 *       @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_04}
 *       1. Subtract @p 21 from @p m.
 *       2. Set the bits @p{(ix1 >> 11)} in @p ix0.
 *       3. Shift @p ix1 left by @p 21 bits.
 *    2. Set @p i to @p 0; then while @p{(ix0 & 0x00100000)} is equal to @p 0,
 *       repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_04}
 *       1. Shift @p ix0 left by @p 1 bits.
 *    3. Subtract @p{i - 1} from @p m.
 *       @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_04}
 *    4. If @p i is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_05},
 *       @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_06}
 *       1. Set the bits @p{(ix1 >> (32 - i))} in @p ix0.
 *          @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_05}
 *       2. Shift @p ix1 left by @p i bits.
 *          @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_05}
 * 7. Subtract @p 1023 from @p m. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_07}
 * 8. Set @p ix0 to @p{(ix0 & 0x000fffff) | 0x00100000}.
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_07}
 * 9. If @p{m & 1} is true: @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_08},
 *    @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_09}
 *    1. Add @p{ix0 + ((ix1 & sign) >> 31)} to @p ix0.
 *       @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_08}
 *    2. Add @p ix1 to @p ix1. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_08}
 * 10. Shift @p m right by @p 1 bits.
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}
 * 11. Add @p{ix0 + ((ix1 & sign) >> 31)} to @p ix0.
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}
 * 12. Add @p ix1 to @p ix1. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}
 * 13. Set @p q to @p{q1 = s0 = s1 = 0}.
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}
 * 14. Set @p r to @p{0x00200000}. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}
 * 15. While @p r is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10},
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11},
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_12}
 *     1. Set @p t to @p{s0 + r}. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}
 *     2. If @p t is less than or equal to @p{ix0}:
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_12}
 *        1. Set @p s0 to @p{t + r}. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11}
 *        2. Subtract @p t from @p ix0.
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11}
 *        3. Add @p r to @p q. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_11}
 *     3. Add @p{ix0 + ((ix1 & sign) >> 31)} to @p ix0.
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}
 *     4. Add @p ix1 to @p ix1. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}
 *     5. Shift @p r right by @p 1 bits.
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_10}
 * 16. Set @p r to @p sign. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13}
 * 17. While @p r is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13},
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14},
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_15}
 *     1. Set @p t1 to @p{s1 + r}. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13}
 *     2. Set @p t to @p s0. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13}
 *     3. If @p t is less than @p ix0 or (@p t is equal to @p ix0 and @p t1 is
 *        less than or equal to @p ix1):
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_15}
 *        1. Set @p s1 to @p{t1 + r}.
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14}
 *        2. If @p{(t1 & sign)} is equal to @p{(uint32_t)sign} and @p{(s1 &
 *           sign)} is equal to @p 0:
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_16},
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_17}
 *           1. Add @p 1 to @p s0.
 *        3. Subtract @p t from @p ix0.
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14}
 *        4. If @p ix1 is less than @p{t1}:
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_18},
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_19}
 *           1. Subtract @p 1 from @p ix0.
 *        5. Subtract @p t1 from @p ix1.
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14}
 *        6. Add @p r to @p q1. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_14}
 *     4. Add @p{ix0 + ((ix1 & sign) >> 31)} to @p ix0.
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13}
 *     5. Add @p ix1 to @p ix1. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13}
 *     6. Shift @p r right by @p 1 bits.
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_13}
 * 18. If @p{(ix0 | ix1)} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_20},
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_21},
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22},
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23},
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24},
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25}
 *     1. Set @p z to @p{one - tiny}.
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_21},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25}
 *     2. If @p z is greater than or equal to @p{one}:
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_21},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24},
 *        @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25}
 *        1. Set @p z to @p{one + tiny}.
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22},
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23},
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24},
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25}
 *        2. If @p q1 is equal to @p{(uint32_t)0xffffffff}:
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_22}
 *           1. Set @p q1 to @p 0.
 *           2. Add @p 1 to @p q.
 *        3. Otherwise, if @p z is greater than @p{one}:
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23},
 *           @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24}
 *           1. If @p q1 is equal to @p{(uint32_t)0xfffffffe}:
 *              @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23}
 *              1. Add @p 1 to @p q.
 *           2. Add @p 2 to @p q1. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_23},
 *              @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_24}
 *        4. Otherwise: @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_25}
 *           1. Add @p{(q1 & 1)} to @p q1.
 * 19. Set @p ix0 to @p{(q >> 1) + 0x3fe00000}.
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 * 20. Set @p ix1 to @p{q1 >> 1}. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 * 21. If @p{(q & 1)} is equal to @p 1:
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 *     1. Set the bits @p sign in @p ix1.
 * 22. Add @p{(int32_t)((uint32_t)m << 20)} to @p ix0.
 *     @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 * 23. Use the macro @p INSERT_WORDS() with the arguments @p z, @p ix0 and
 *     @p ix1. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 * 24. Return @p z. @llrref{LLRQ_LIBM_E_SQRT___IEEE754_SQRT_26}
 *
 * @calls
 * None.
 */
double
__ieee754_sqrt(double x)
{
	double z;
	int32_t sign = (int)0x80000000;
	int32_t ix0,s0,q,m,t,i;
	uint32_t r,t1,s1,ix1,q1;

	EXTRACT_WORDS(ix0,ix1,x);

    /* take care of Inf and NaN */
	if((ix0 & 0x7ff00000) == 0x7ff00000) {
	    return x * x + x;		/* sqrt(NaN)=NaN, sqrt(+inf)=+inf
					   sqrt(-inf)=sNaN */
	}
    /* take care of zero */
	if(ix0 <= 0) {
	    if(((ix0 & (~sign)) | ix1) == 0) {
		return x;/* sqrt(+-0) = +-0 */
	    } else if(ix0 < 0) {
		return (x - x) / (x - x);		/* sqrt(-ve) = sNaN */
	    }
	}
    /* normalize x */
	m = (ix0 >> 20);
	if(m == 0) {				/* subnormal x */
	    while(ix0 == 0) {
		m -= 21;
		ix0 |= (ix1 >> 11); ix1 <<= 21;
	    }
	    for(i = 0;(ix0 & 0x00100000) == 0;i++) {
		ix0 <<= 1;
	    }
	    m -= i - 1;
	    if (i != 0) {	/* a shift by 32 is undefined */
		ix0 |= (ix1 >> (32 - i));
		ix1 <<= i;
	    }
	}
	m -= 1023;	/* unbias exponent */
	ix0 = (ix0 & 0x000fffff) | 0x00100000;
	if(m & 1){	/* odd m, double x to make it even */
	    ix0 += ix0 + ((ix1 & sign) >> 31);
	    ix1 += ix1;
	}
	m >>= 1;	/* m = [m/2] */

    /* generate sqrt(x) bit by bit */
	ix0 += ix0 + ((ix1 & sign) >> 31);
	ix1 += ix1;
	q = q1 = s0 = s1 = 0;	/* [q,q1] = sqrt(x) */
	r = 0x00200000;		/* r = moving bit from right to left */

	while(r != 0) {
	    t = s0 + r;
	    if(t <= ix0) {
		s0 = t + r;
		ix0 -= t;
		q += r;
	    }
	    ix0 += ix0 + ((ix1 & sign) >> 31);
	    ix1 += ix1;
	    r >>= 1;
	}

	r = sign;
	while(r != 0) {
	    t1 = s1 + r;
	    t = s0;
	    if((t < ix0) || ((t == ix0) && (t1 <= ix1))) {
		s1 = t1 + r;
		if(((t1 & sign) == (uint32_t)sign) && (s1 & sign) == 0) {
		    s0 += 1;
		}
		ix0 -= t;
		if (ix1 < t1) {
		    ix0 -= 1;
		}
		ix1 -= t1;
		q1 += r;
	    }
	    ix0 += ix0 + ((ix1 & sign) >> 31);
	    ix1 += ix1;
	    r >>= 1;
	}

    /* use floating add to find out rounding direction */
	if((ix0 | ix1) != 0) {
	    z = one - tiny; /* trigger inexact flag */
	    if (z >= one) {
	        z = one + tiny;
	        if (q1 == (uint32_t)0xffffffff) { q1 = 0; q += 1;}
		else if (z > one) {
		    if (q1 == (uint32_t)0xfffffffe) {
			q += 1;
		    }
		    q1 += 2;
		} else {
	            q1 += (q1 & 1);
		}
	    }
	}
	ix0 = (q >> 1) + 0x3fe00000;
	ix1 = q1 >> 1;
	if ((q & 1) == 1) {
	    ix1 |= sign;
	}
	ix0 += (int32_t)((uint32_t)m << 20);
	INSERT_WORDS(z,ix0,ix1);
	return z;
}

/*
Other methods  (use floating-point arithmetic)
-------------
(This is a copy of a drafted paper by Prof W. Kahan
and K.C. Ng, written in May, 1986)

	Two algorithms are given here to implement sqrt(x)
	(IEEE double precision arithmetic) in software.
	Both supply sqrt(x) correctly rounded. The first algorithm (in
	Section A) uses newton iterations and involves four divisions.
	The second one uses reciproot iterations to avoid division, but
	requires more multiplications. Both algorithms need the ability
	to chop results of arithmetic operations instead of round them,
	and the INEXACT flag to indicate when an arithmetic operation
	is executed exactly with no roundoff error, all part of the
	standard (IEEE 754-1985). The ability to perform shift, add,
	subtract and logical AND operations upon 32-bit words is needed
	too, though not part of the standard.

A.  sqrt(x) by Newton Iteration

   (1)	Initial approximation

	Let x0 and x1 be the leading and the trailing 32-bit words of
	a floating point number x (in IEEE double format) respectively

	    1    11		     52				  ...widths
	   ------------------------------------------------------
	x: |s|	  e     |	      f				|
	   ------------------------------------------------------
	      msb    lsb  msb				      lsb ...order


	     ------------------------  	     ------------------------
	x0:  |s|   e    |    f1     |	 x1: |          f2           |
	     ------------------------  	     ------------------------

	By performing shifts and subtracts on x0 and x1 (both regarded
	as integers), we obtain an 8-bit approximation of sqrt(x) as
	follows.

		k  := (x0>>1) + 0x1ff80000;
		y0 := k - T1[31&(k>>15)].	... y ~ sqrt(x) to 8 bits
	Here k is a 32-bit integer and T1[] is an integer array containing
	correction terms. Now magically the floating value of y (y's
	leading 32-bit word is y0, the value of its trailing word is 0)
	approximates sqrt(x) to almost 8-bit.

	Value of T1:
	static int T1[32]= {
	0,	1024,	3062,	5746,	9193,	13348,	18162,	23592,
	29598,	36145,	43202,	50740,	58733,	67158,	75992,	85215,
	83599,	71378,	60428,	50647,	41945,	34246,	27478,	21581,
	16499,	12183,	8588,	5674,	3403,	1742,	661,	130,};

    (2)	Iterative refinement

	Apply Heron's rule three times to y, we have y approximates
	sqrt(x) to within 1 ulp (Unit in the Last Place):

		y := (y+x/y)/2		... almost 17 sig. bits
		y := (y+x/y)/2		... almost 35 sig. bits
		y := y-(y-x/y)/2	... within 1 ulp


	Remark 1.
	    Another way to improve y to within 1 ulp is:

		y := (y+x/y)		... almost 17 sig. bits to 2*sqrt(x)
		y := y - 0x00100006	... almost 18 sig. bits to sqrt(x)

				2
			    (x-y )*y
		y := y + 2* ----------	...within 1 ulp
			       2
			     3y  + x


	This formula has one division fewer than the one above; however,
	it requires more multiplications and additions. Also x must be
	scaled in advance to avoid spurious overflow in evaluating the
	expression 3y*y+x. Hence it is not recommended uless division
	is slow. If division is very slow, then one should use the
	reciproot algorithm given in section B.

    (3) Final adjustment

	By twiddling y's last bit it is possible to force y to be
	correctly rounded according to the prevailing rounding mode
	as follows. Let r and i be copies of the rounding mode and
	inexact flag before entering the square root program. Also we
	use the expression y+-ulp for the next representable floating
	numbers (up and down) of y. Note that y+-ulp = either fixed
	point y+-1, or multiply y by nextafter(1,+-inf) in chopped
	mode.

		I := FALSE;	... reset INEXACT flag I
		R := RZ;	... set rounding mode to round-toward-zero
		z := x/y;	... chopped quotient, possibly inexact
		If(not I) then {	... if the quotient is exact
		    if(z=y) {
		        I := i;	 ... restore inexact flag
		        R := r;  ... restore rounded mode
		        return sqrt(x):=y.
		    } else {
			z := z - ulp;	... special rounding
		    }
		}
		i := TRUE;		... sqrt(x) is inexact
		If (r=RN) then z=z+ulp	... rounded-to-nearest
		If (r=RP) then {	... round-toward-+inf
		    y = y+ulp; z=z+ulp;
		}
		y := y+z;		... chopped sum
		y0:=y0-0x00100000;	... y := y/2 is correctly rounded.
	        I := i;	 		... restore inexact flag
	        R := r;  		... restore rounded mode
	        return sqrt(x):=y.

    (4)	Special cases

	Square root of +inf, +-0, or NaN is itself;
	Square root of a negative number is NaN with invalid signal.


B.  sqrt(x) by Reciproot Iteration

   (1)	Initial approximation

	Let x0 and x1 be the leading and the trailing 32-bit words of
	a floating point number x (in IEEE double format) respectively
	(see section A). By performing shifs and subtracts on x0 and y0,
	we obtain a 7.8-bit approximation of 1/sqrt(x) as follows.

	    k := 0x5fe80000 - (x0>>1);
	    y0:= k - T2[63&(k>>14)].	... y ~ 1/sqrt(x) to 7.8 bits

	Here k is a 32-bit integer and T2[] is an integer array
	containing correction terms. Now magically the floating
	value of y (y's leading 32-bit word is y0, the value of
	its trailing word y1 is set to zero) approximates 1/sqrt(x)
	to almost 7.8-bit.

	Value of T2:
	static int T2[64]= {
	0x1500,	0x2ef8,	0x4d67,	0x6b02,	0x87be,	0xa395,	0xbe7a,	0xd866,
	0xf14a,	0x1091b,0x11fcd,0x13552,0x14999,0x15c98,0x16e34,0x17e5f,
	0x18d03,0x19a01,0x1a545,0x1ae8a,0x1b5c4,0x1bb01,0x1bfde,0x1c28d,
	0x1c2de,0x1c0db,0x1ba73,0x1b11c,0x1a4b5,0x1953d,0x18266,0x16be0,
	0x1683e,0x179d8,0x18a4d,0x19992,0x1a789,0x1b445,0x1bf61,0x1c989,
	0x1d16d,0x1d77b,0x1dddf,0x1e2ad,0x1e5bf,0x1e6e8,0x1e654,0x1e3cd,
	0x1df2a,0x1d635,0x1cb16,0x1be2c,0x1ae4e,0x19bde,0x1868e,0x16e2e,
	0x1527f,0x1334a,0x11051,0xe951,	0xbe01,	0x8e0d,	0x5924,	0x1edd,};

    (2)	Iterative refinement

	Apply Reciproot iteration three times to y and multiply the
	result by x to get an approximation z that matches sqrt(x)
	to about 1 ulp. To be exact, we will have
		-1ulp < sqrt(x)-z<1.0625ulp.

	... set rounding mode to Round-to-nearest
	   y := y*(1.5-0.5*x*y*y)	... almost 15 sig. bits to 1/sqrt(x)
	   y := y*((1.5-2^-30)+0.5*x*y*y)... about 29 sig. bits to 1/sqrt(x)
	... special arrangement for better accuracy
	   z := x*y			... 29 bits to sqrt(x), with z*y<1
	   z := z + 0.5*z*(1-z*y)	... about 1 ulp to sqrt(x)

	Remark 2. The constant 1.5-2^-30 is chosen to bias the error so that
	(a) the term z*y in the final iteration is always less than 1;
	(b) the error in the final result is biased upward so that
		-1 ulp < sqrt(x) - z < 1.0625 ulp
	    instead of |sqrt(x)-z|<1.03125ulp.

    (3)	Final adjustment

	By twiddling y's last bit it is possible to force y to be
	correctly rounded according to the prevailing rounding mode
	as follows. Let r and i be copies of the rounding mode and
	inexact flag before entering the square root program. Also we
	use the expression y+-ulp for the next representable floating
	numbers (up and down) of y. Note that y+-ulp = either fixed
	point y+-1, or multiply y by nextafter(1,+-inf) in chopped
	mode.

	R := RZ;		... set rounding mode to round-toward-zero
	switch(r) {
	    case RN:		... round-to-nearest
	       if(x<= z*(z-ulp)...chopped) z = z - ulp; else
	       if(x<= z*(z+ulp)...chopped) z = z; else z = z+ulp;
	       break;
	    case RZ:case RM:	... round-to-zero or round-to--inf
	       R:=RP;		... reset rounding mod to round-to-+inf
	       if(x<z*z ... rounded up) z = z - ulp; else
	       if(x>=(z+ulp)*(z+ulp) ...rounded up) z = z+ulp;
	       break;
	    case RP:		... round-to-+inf
	       if(x>(z+ulp)*(z+ulp)...chopped) z = z+2*ulp; else
	       if(x>z*z ...chopped) z = z+ulp;
	       break;
	}

	Remark 3. The above comparisons can be done in fixed point. For
	example, to compare x and w=z*z chopped, it suffices to compare
	x1 and w1 (the trailing parts of x and w), regarding them as
	two's complement integers.

	...Is z an exact square root?
	To determine whether z is an exact square root of x, let z1 be the
	trailing part of z, and also let x0 and x1 be the leading and
	trailing parts of x.

	If ((z1&0x03ffffff)!=0)	... not exact if trailing 26 bits of z!=0
	    I := 1;		... Raise Inexact flag: z is not exact
	else {
	    j := 1 - [(x0>>20)&1]	... j = logb(x) mod 2
	    k := z1 >> 26;		... get z's 25-th and 26-th
					    fraction bits
	    I := i or (k&j) or ((k&(j+j+1))!=(x1&3));
	}
	R:= r		... restore rounded mode
	return sqrt(x):=z.

	If multiplication is cheaper than the foregoing red tape, the
	Inexact flag can be evaluated by

	    I := i;
	    I := (z*z!=x) or I.

	Note that z*z can overwrite I; this value must be sensed if it is
	True.

	Remark 4. If z*z = x exactly, then bit 25 to bit 0 of z1 must be
	zero.

		    --------------------
		z1: |        f2        |
		    --------------------
		bit 31		   bit 0

	Further more, bit 27 and 26 of z1, bit 0 and 1 of x1, and the odd
	or even of logb(x) have the following relations:

	-------------------------------------------------
	bit 27,26 of z1		bit 1,0 of x1	logb(x)
	-------------------------------------------------
	00			00		odd and even
	01			01		even
	10			10		odd
	10			00		even
	11			01		even
	-------------------------------------------------

    (4)	Special cases (see (4) of Section A).

 */
