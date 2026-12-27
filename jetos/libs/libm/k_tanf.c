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
 * Created by julien on Sat Jan 31 20:12:07 2009 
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
 * Modified by Kirill Brazhnikov, 2026-12-16: ported from FreeBSD's
 * lib/msun/src/k_tanf.c (main, 2813ca7d2514): __kernel_tandf() replaces
 * __kernel_tanf() and computes in double; the INLINE_KERNEL_TANDF switch is
 * dropped; its Doxygen header and its high and low level requirements are
 * written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* k_tanf.c -- float version of k_tan.c
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Optimized by Bruce D. Evans.
 */

/*
 * ====================================================
 * Copyright 2004 Sun Microsystems, Inc.  All Rights Reserved.
 *
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

/**
 * @file
 * @p{__kernel_tandf()} of libm (FreeBSD msun, from fdlibm of
 * Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

/* |tan(x)/x - t(x)| < 2**-25.5 (~[-2e-08, 2e-08]). */
static const double
T[] = {
  0x15554d3418c99f.0p-54,	/* 0.333331395030791399758 */
  0x1112fd38999f72.0p-55,	/* 0.133392002712976742718 */
  0x1b54c91d865afe.0p-57,	/* 0.0533812378445670393523 */
  0x191df3908c33ce.0p-58,	/* 0.0245283181166547278873 */
  0x185dadfcecf44e.0p-61,	/* 0.00297435743359967304927 */
  0x1362b9bf971bcd.0p-59,	/* 0.00946564784943673166728 */
};

/**
 * @funcname __kernel_tandf
 *
 * @description
 * The tangent of @p x, or -1 divided by it, for a magnitude up to about pi/4,
 * computed in double by a polynomial and rounded to a float; @p tanf() calls
 * it.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{iy, int, [in] 1 for the tangent, -1 for -1 divided by the tangent.}
 * @endtable
 *
 * @return The tangent of @p x or -1 divided by it, rounded to a float.
 *
 * @globals
 * @table
 * @row{T, const double[6], The coefficients of the polynomial}
 * @endtable
 *
 * @locals
 * @table
 * @row{r, double, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{t, double, A temporary of the computation}
 * @row{u, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_TANF___KERNEL_TANDF_01}: If the magnitude of @p x is not
 *   greater than 0x1.921fcp-1 (just above pi/4) and @p iy is 1,
 *   @p{__kernel_tandf()} shall return the tangent of @p x, rounded to a float,
 *   within 1 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01}
 * - @hlrid{HLRQ_LIBM_K_TANF___KERNEL_TANDF_02}: If the magnitude of @p x is not
 *   greater than 0x1.921fcp-1, @p x is not 0 and @p iy is not 1,
 *   @p{__kernel_tandf()} shall return -1 divided by the tangent of @p x,
 *   rounded to a float, within 1 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01}: If @p iy is 1,
 *   @p{__kernel_tandf()} shall return @p r, @p{(x + s * u) + (s * w) * (t + w *
 *   r)}, rounded to a float, with @p z the square of @p x, @p w the square of
 *   @p z, @p s @p{z * x}, @p u @p{T[0] + z * T[1]}, @p t @p{T[2] + z * T[3]}
 *   and @p r first @p{T[4] + z * T[5]}.
 *   @traced_from{HLRQ_LIBM_K_TANF___KERNEL_TANDF_01}
 * - @llrid{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}: If @p iy is not 1,
 *   @p{__kernel_tandf()} shall return @p{-1.0 / r}, rounded to a float, with
 *   @p r as when @p iy is 1.
 *   @traced_from{HLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 *
 * @design
 * 1. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01},
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 * 2. Set @p r to @p{T[4] + z * T[5]}.
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01},
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 * 3. Set @p t to @p{T[2] + z * T[3]}.
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01},
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 * 4. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01},
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 * 5. Set @p s to @p{z * x}. @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01},
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 * 6. Set @p u to @p{T[0] + z * T[1]}.
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01},
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 * 7. Set @p r to @p{(x + s * u) + (s * w) * (t + w * r)}.
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01},
 *    @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 * 8. If @p iy is equal to @p 1: @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_01}
 *    1. Return @p r, converted to a float.
 * 9. Otherwise: @llrref{LLRQ_LIBM_K_TANF___KERNEL_TANDF_02}
 *    1. Return @p{-1.0 / r}, converted to a float.
 *
 * @calls
 * None.
 */
float
__kernel_tandf(double x, int iy)
{
	double z,r,w,s,t,u;

	z = x * x;
	/*
	 * Split up the polynomial into small independent terms to give
	 * opportunities for parallel evaluation.  The chosen splitting is
	 * micro-optimized for Athlons (XP, X64).  It costs 2 multiplications
	 * relative to Horner's method on sequential machines.
	 *
	 * We add the small terms from lowest degree up for efficiency on
	 * non-sequential machines (the lowest degree terms tend to be ready
	 * earlier).  Apart from this, we don't care about order of
	 * operations, and don't need to care since we have precision to
	 * spare.  However, the chosen splitting is good for accuracy too,
	 * and would give results as accurate as Horner's method if the
	 * small terms were added from highest degree down.
	 */
	r = T[4] + z * T[5];
	t = T[2] + z * T[3];
	w = z * z;
	s = z * x;
	u = T[0] + z * T[1];
	r = (x + s * u) + (s * w) * (t + w * r);
	if(iy == 1) {
	    return r;
	} else {
	    return -1.0 / r;
	}
}
