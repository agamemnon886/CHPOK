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
 * Modified by Kirill Brazhnikov, 2026-12-18: high and low level requirements of
 * copysign().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_copysign.c 5.1 93/09/24 */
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
 * copysign() of libm (fdlibm, from Sun Microsystems).
 */
/*
 * copysign(double x, double y)
 * copysign(x,y) returns a value with the magnitude of x and
 * with the sign bit of y.
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname copysign
 *
 * @description
 * Computes x with the sign of y (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, double, [in] The second argument.}
 * @endtable
 *
 * @return The magnitude of x with the sign of y.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{hx, uint32_t, The high word of x}
 * @row{hy, uint32_t, The high word of y}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_COPYSIGN_COPYSIGN_01}: @p copysign() shall return the
 *   value with the magnitude of @p x and the sign of @p y, a NaN if @p x is a
 *   NaN.
 *   @traced_from{SRQ_LIBM_MANIP_001}
 *   @traces_to{LLRQ_LIBM_COPYSIGN_COPYSIGN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COPYSIGN_COPYSIGN_01}: @p copysign() shall set the sign
 *   bit of the high word of @p x to that of the high word of @p y, keeping its
 *   other bits, and return @p x.
 *   @traced_from{HLRQ_LIBM_COPYSIGN_COPYSIGN_01}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_COPYSIGN_COPYSIGN_01}
 * 2. Use the macro @p GET_HIGH_WORD() with the arguments @p hy and @p y.
 *    @llrref{LLRQ_LIBM_COPYSIGN_COPYSIGN_01}
 * 3. Use the macro @p SET_HIGH_WORD() with the arguments @p x and
 *    @p{(hx & 0x7fffffff) | (hy & 0x80000000)}.
 *    @llrref{LLRQ_LIBM_COPYSIGN_COPYSIGN_01}
 * 4. Return @p x. @llrref{LLRQ_LIBM_COPYSIGN_COPYSIGN_01}
 *
 * @calls
 * None.
 */
double
copysign(double x, double y)
{
	uint32_t hx,hy;
	GET_HIGH_WORD(hx,x);
	GET_HIGH_WORD(hy,y);
	SET_HIGH_WORD(x,(hx & 0x7fffffff) | (hy & 0x80000000));
        return x;
}
