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
 * lib/msun/src/k_cosf.c (main, 2813ca7d2514): __kernel_cosdf() replaces
 * __kernel_cosf() and computes in double; the INLINE_KERNEL_COSDF switch is
 * dropped; its Doxygen header and its high and low level requirements are
 * written anew.
 * Modified by Kirill Brazhnikov, 2026-12-18: the description no longer names
 * sin_pif() of lgammaf(), which is removed.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* k_cosf.c -- float version of k_cos.c
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Debugged and optimized by Bruce D. Evans.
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
 * @p{__kernel_cosdf()} of libm (FreeBSD msun, from fdlibm of
 * Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

/* |cos(x) - c(x)| < 2**-34.1 (~[-5.37e-11, 5.295e-11]). */
static const double
one = 1.0,
C0 = -0x1ffffffd0c5e81.0p-54,	/* -0.499999997251031003120 */
C1 = 0x155553e1053a42.0p-57,	/*  0.0416666233237390631894 */
C2 = -0x16c087e80f1e27.0p-62,	/* -0.00138867637746099294692 */
C3 = 0x199342e0ee5069.0p-68;	/*  0.0000243904487962774090654 */

/**
 * @funcname __kernel_cosdf
 *
 * @description
 * The cosine of @p x, for a magnitude up to about pi/4, computed in double by a
 * polynomial of degree 8 and rounded to a float; @p sinf() and @p cosf() call
 * it.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The cosine of @p x, rounded to a float.
 *
 * @globals
 * @table
 * @row{C0, const double, A constant of the polynomial}
 * @row{C1, const double, A constant of the polynomial}
 * @row{C2, const double, A constant of the polynomial}
 * @row{C3, const double, A constant of the polynomial}
 * @row{one, const double, A constant of the polynomial}
 * @endtable
 *
 * @locals
 * @table
 * @row{r, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_COSF___KERNEL_COSDF_01}: If the magnitude of @p x is not
 *   greater than 0x1.921fcp-1 (just above pi/4), @p{__kernel_cosdf()} shall
 *   return the cosine of @p x, rounded to a float, within 1 ulp of the exact
 *   value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_COSF___KERNEL_COSDF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_COSF___KERNEL_COSDF_01}: @p{__kernel_cosdf()} shall
 *   return @p{((one + z * C0) + w * C1) + (w * z) * r}, rounded to a float,
 *   with @p z the square of @p x, @p w the square of @p z and @p r @p{C2 + z *
 *   C3}.
 *   @traced_from{HLRQ_LIBM_K_COSF___KERNEL_COSDF_01}
 *
 * @design
 * 1. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_COSF___KERNEL_COSDF_01}
 * 2. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_K_COSF___KERNEL_COSDF_01}
 * 3. Set @p r to @p{C2 + z * C3}. @llrref{LLRQ_LIBM_K_COSF___KERNEL_COSDF_01}
 * 4. Return @p{((one + z * C0) + w * C1) + (w * z) * r}, converted to a float.
 *    @llrref{LLRQ_LIBM_K_COSF___KERNEL_COSDF_01}
 *
 * @calls
 * None.
 */
float
__kernel_cosdf(double x)
{
	double r, w, z;

	/* Try to optimize for parallel evaluation as in k_tanf.c. */
	z = x * x;
	w = z * z;
	r = C2 + z * C3;
	return ((one + z * C0) + w * C1) + (w * z) * r;
}
