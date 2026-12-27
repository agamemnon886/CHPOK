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
 * fabs().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_fabs.c 5.1 93/09/24 */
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
 * fabs() of libm (fdlibm, from Sun Microsystems).
 */
/*
 * fabs(x) returns the absolute value of x.
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname fabs
 *
 * @description
 * Computes the absolute value of x (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{high, uint32_t, The high word of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FABS_FABS_01}: If @p x is finite and not zero, @p fabs()
 *   shall return the magnitude of @p x, positive.
 *   @traced_from{SRQ_LIBM_POW_002}
 *   @traces_to{LLRQ_LIBM_FABS_FABS_01}
 * - @hlrid{HLRQ_LIBM_FABS_FABS_02}: If @p x is +0 or -0, @p fabs() shall return
 *   +0.
 *   @traced_from{SRQ_LIBM_POW_002}
 *   @traces_to{LLRQ_LIBM_FABS_FABS_01}
 * - @hlrid{HLRQ_LIBM_FABS_FABS_03}: If @p x is an infinity, @p fabs() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_POW_002}
 *   @traces_to{LLRQ_LIBM_FABS_FABS_01}
 * - @hlrid{HLRQ_LIBM_FABS_FABS_04}: If @p x is a NaN, @p fabs() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_POW_002}
 *   @traces_to{LLRQ_LIBM_FABS_FABS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FABS_FABS_01}: @p fabs() shall clear the sign bit of @p x,
 *   the bit @p{0x80000000} of the high word of @p x, and return @p x.
 *   @traced_from{HLRQ_LIBM_FABS_FABS_01, HLRQ_LIBM_FABS_FABS_02,
 *     HLRQ_LIBM_FABS_FABS_03, HLRQ_LIBM_FABS_FABS_04}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p high and @p x.
 *    @llrref{LLRQ_LIBM_FABS_FABS_01}
 * 2. Use the macro @p SET_HIGH_WORD() with the arguments @p x and
 *    @p{high & 0x7fffffff}. @llrref{LLRQ_LIBM_FABS_FABS_01}
 * 3. Return @p x. @llrref{LLRQ_LIBM_FABS_FABS_01}
 *
 * @calls
 * None.
 */
double
fabs(double x)
{
	uint32_t high;
	GET_HIGH_WORD(high,x);
	SET_HIGH_WORD(x,high & 0x7fffffff);
        return x;
}
