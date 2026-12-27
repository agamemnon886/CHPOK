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
 * Modified by Kirill Brazhnikov, 2026-12-18: an infinity or a NaN is returned
 * as x+x, as in FreeBSD's lib/msun/src/s_roundf.c (main, 2813ca7d2514), so that
 * a signaling NaN raises the invalid exception; high and low level requirements
 * of roundf().
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/*-
 * Copyright (c) 2003, Steven G. Kargl
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice unmodified, this list of conditions, and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * @file
 * roundf() of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>

/**
 * @funcname roundf
 *
 * @description
 * Computes x rounded to the nearest integer, halfway cases away from 0, in
 * float (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return x rounded to the nearest integral value, halfway cases away from
 * zero.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, int, A temporary of the computation}
 * @row{t, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ROUNDF_ROUNDF_01}: If @p x is finite and not an integral
 *   value, @p roundf() shall return the integral value nearest to @p x, a value
 *   halfway between two integral values rounded away from zero, with the sign
 *   of @p x.
 *   @traced_from{SRQ_LIBM_NEAR_007}
 *   @traces_to{LLRQ_LIBM_ROUNDF_ROUNDF_02, LLRQ_LIBM_ROUNDF_ROUNDF_03,
 *     LLRQ_LIBM_ROUNDF_ROUNDF_04, LLRQ_LIBM_ROUNDF_ROUNDF_05,
 *     LLRQ_LIBM_ROUNDF_ROUNDF_06, LLRQ_LIBM_ROUNDF_ROUNDF_07}
 * - @hlrid{HLRQ_LIBM_ROUNDF_ROUNDF_02}: If @p x is an integral value, +0, -0 or
 *   an infinity, @p roundf() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_007}
 *   @traces_to{LLRQ_LIBM_ROUNDF_ROUNDF_01, LLRQ_LIBM_ROUNDF_ROUNDF_02,
 *     LLRQ_LIBM_ROUNDF_ROUNDF_04, LLRQ_LIBM_ROUNDF_ROUNDF_05,
 *     LLRQ_LIBM_ROUNDF_ROUNDF_07}
 * - @hlrid{HLRQ_LIBM_ROUNDF_ROUNDF_03}: If @p x is a quiet NaN, @p roundf()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_007}
 *   @traces_to{LLRQ_LIBM_ROUNDF_ROUNDF_01}
 * - @hlrid{HLRQ_LIBM_ROUNDF_ROUNDF_04}: If @p x is a signaling NaN, @p roundf()
 *   shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_007}
 *   @traces_to{LLRQ_LIBM_ROUNDF_ROUNDF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ROUNDF_ROUNDF_01}: If @p{fpclassify(x)} is @p{FP_INFINITE}
 *   or @p{FP_NAN} (@p x is an infinity or a NaN), @p roundf() shall return
 *   @p{x + x}.
 *   @traced_from{HLRQ_LIBM_ROUNDF_ROUNDF_02, HLRQ_LIBM_ROUNDF_ROUNDF_03,
 *     HLRQ_LIBM_ROUNDF_ROUNDF_04}
 * - @llrid{LLRQ_LIBM_ROUNDF_ROUNDF_02}: If @p x is not an infinity or a NaN and
 *   is not less than 0, @p roundf() shall call @p floorf() once with @p x and
 *   set @p t to its result.
 *   @traced_from{HLRQ_LIBM_ROUNDF_ROUNDF_01, HLRQ_LIBM_ROUNDF_ROUNDF_02}
 * - @llrid{LLRQ_LIBM_ROUNDF_ROUNDF_03}: If and only if @p x is not an infinity
 *   or a NaN, @p x is not less than 0 and @p{x - t} is at least 0.5,
 *   @p roundf() shall add 1 to @p t.
 *   @traced_from{HLRQ_LIBM_ROUNDF_ROUNDF_01}
 * - @llrid{LLRQ_LIBM_ROUNDF_ROUNDF_04}: If @p x is not an infinity or a NaN and
 *   is not less than 0, @p roundf() shall return @p t.
 *   @traced_from{HLRQ_LIBM_ROUNDF_ROUNDF_01, HLRQ_LIBM_ROUNDF_ROUNDF_02}
 * - @llrid{LLRQ_LIBM_ROUNDF_ROUNDF_05}: If @p x is not an infinity or a NaN and
 *   is less than 0, @p roundf() shall set @p x to @p{-x}, call @p floorf() once
 *   with that value and set @p t to its result.
 *   @traced_from{HLRQ_LIBM_ROUNDF_ROUNDF_01, HLRQ_LIBM_ROUNDF_ROUNDF_02}
 * - @llrid{LLRQ_LIBM_ROUNDF_ROUNDF_06}: If and only if @p x is not an infinity
 *   or a NaN, @p x is less than 0 and @p{x - t}, with @p x negated, is at least
 *   0.5, @p roundf() shall add 1 to @p t.
 *   @traced_from{HLRQ_LIBM_ROUNDF_ROUNDF_01}
 * - @llrid{LLRQ_LIBM_ROUNDF_ROUNDF_07}: If @p x is not an infinity or a NaN and
 *   is less than 0, @p roundf() shall return @p{-t}.
 *   @traced_from{HLRQ_LIBM_ROUNDF_ROUNDF_01, HLRQ_LIBM_ROUNDF_ROUNDF_02}
 *
 * @design
 * 1. Set @p i to @p{fpclassify(x)}. @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_01},
 *    @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_02}, @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_03},
 *    @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_04}, @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_05},
 *    @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_06}, @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_07}
 * 2. If @p i is equal to @p{FP_INFINITE} or @p i is equal to @p{FP_NAN}:
 *    @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_01}
 *    1. Return @p{(x + x)}.
 * 3. If @p x is greater than or equal to @p{0.0}:
 *    @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_02}, @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_03},
 *    @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_04}
 *    1. Call @p floorf() with the argument @p x, and store the result in @p t.
 *       @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_02}
 *    2. If @p{x - t} is greater than or equal to @p{0.5}:
 *       @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_03}
 *       1. Add @p{1.0} to @p t.
 *    3. Return @p{(t)}. @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_04}
 * 4. Otherwise: @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_05},
 *    @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_06}, @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_07}
 *    1. Set @p x to @p{-x}. @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_05}
 *    2. Call @p floorf() with the argument @p x, and store the result in @p t.
 *       @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_05}
 *    3. If @p{x - t} is greater than or equal to @p{0.5}:
 *       @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_06}
 *       1. Add @p{1.0} to @p t.
 *    4. Return @p{-t}. @llrref{LLRQ_LIBM_ROUNDF_ROUNDF_07}
 *
 * @calls
 * - `__fpclassifyf()`
 * - `__fpclassifyd()`
 * - floorf()
 */
float
roundf(float x)
{
	float t;
	int i;

	i = fpclassify(x);
	if (i == FP_INFINITE || i == FP_NAN) {
		return (x + x);
	}

	if (x >= 0.0) {
		t = floorf(x);
		if (x - t >= 0.5) {
			t += 1.0;
		}
		return (t);
	} else {
		x = -x;
		t = floorf(x);
		if (x - t >= 0.5) {
			t += 1.0;
		}
		return (-t);
	}
}
