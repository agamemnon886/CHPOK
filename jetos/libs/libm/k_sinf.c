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
 * lib/msun/src/k_sinf.c (main, 2813ca7d2514): __kernel_sindf() replaces
 * __kernel_sinf() and computes in double; the INLINE_KERNEL_SINDF switch is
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

/* k_sinf.c -- float version of k_sin.c
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Optimized by Bruce D. Evans.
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
 * @p{__kernel_sindf()} of libm (FreeBSD msun, from fdlibm of
 * Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

/* |sin(x)/x - s(x)| < 2**-37.5 (~[-4.89e-12, 4.824e-12]). */
static const double
S1 = -0x15555554cbac77.0p-55,	/* -0.166666666416265235595 */
S2 = 0x111110896efbb2.0p-59,	/*  0.0083333293858894631756 */
S3 = -0x1a00f9e2cae774.0p-65,	/* -0.000198393348360966317347 */
S4 = 0x16cd878c3b46a7.0p-71;	/*  0.0000027183114939898219064 */

/**
 * @funcname __kernel_sindf
 *
 * @description
 * The sine of @p x, for a magnitude up to about pi/4, computed in double by a
 * polynomial of degree 9 and rounded to a float; @p sinf() and @p cosf() call
 * it.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The sine of @p x, rounded to a float.
 *
 * @globals
 * @table
 * @row{S1, const double, A coefficient of the polynomial}
 * @row{S2, const double, A coefficient of the polynomial}
 * @row{S3, const double, A coefficient of the polynomial}
 * @row{S4, const double, A coefficient of the polynomial}
 * @endtable
 *
 * @locals
 * @table
 * @row{r, double, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_SINF___KERNEL_SINDF_01}: If the magnitude of @p x is not
 *   greater than 0x1.921fcp-1 (just above pi/4), @p{__kernel_sindf()} shall
 *   return the sine of @p x, rounded to a float, within 1 ulp of the exact
 *   value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_SINF___KERNEL_SINDF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_SINF___KERNEL_SINDF_01}: @p{__kernel_sindf()} shall
 *   return @p{(x + s * (S1 + z * S2)) + s * w * r}, rounded to a float, with
 *   @p z the square of @p x, @p w the square of @p z, @p r @p{S3 + z * S4} and
 *   @p s @p{z * x}.
 *   @traced_from{HLRQ_LIBM_K_SINF___KERNEL_SINDF_01}
 *
 * @design
 * 1. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_SINF___KERNEL_SINDF_01}
 * 2. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_K_SINF___KERNEL_SINDF_01}
 * 3. Set @p r to @p{S3 + z * S4}. @llrref{LLRQ_LIBM_K_SINF___KERNEL_SINDF_01}
 * 4. Set @p s to @p{z * x}. @llrref{LLRQ_LIBM_K_SINF___KERNEL_SINDF_01}
 * 5. Return @p{(x + s * (S1 + z * S2)) + s * w * r}, converted to a float.
 *    @llrref{LLRQ_LIBM_K_SINF___KERNEL_SINDF_01}
 *
 * @calls
 * None.
 */
float
__kernel_sindf(double x)
{
	double r, s, w, z;

	/* Try to optimize for parallel evaluation as in k_tanf.c. */
	z = x * x;
	w = z * z;
	r = S3 + z * S4;
	s = z * x;
	return (x + s * (S1 + z * S2)) + s * w * r;
}
