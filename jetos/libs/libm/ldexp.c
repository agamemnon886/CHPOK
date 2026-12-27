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
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>; the
 * code is no longer under POK_NEEDS_LIBMATH, which is always defined (the
 * library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-13: the macro isfinite() of
 * <math.h> replaces finite(), which POSIX doesn't have.
 * Modified by Kirill Brazhnikov, 2026-12-17: high and low level requirements of
 * ldexp().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_ldexp0.c 5.1 93/09/24 */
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
 * ldexp() of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"
#include <errno.h>

/**
 * @funcname ldexp
 *
 * @description
 * Returns value times 2 raised to the power exp0.
 *
 * @params
 * @table
 * @row{value, double, [in] The value.}
 * @row{exp0, int, [in] The power of 2.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LDEXP_LDEXP_01}: If @p value is finite and not zero and
 *   the magnitude of @p value multiplied by 2 raised to the power @p exp0 is
 *   not greater than the largest finite double, @p ldexp() shall return
 *   @p value multiplied by 2 raised to the power @p exp0, rounded to a double
 *   in the current rounding direction.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXP_LDEXP_02}
 * - @hlrid{HLRQ_LIBM_LDEXP_LDEXP_02}: If @p value is +0 or -0, @p ldexp() shall
 *   return @p value.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXP_LDEXP_01}
 * - @hlrid{HLRQ_LIBM_LDEXP_LDEXP_03}: If @p value is an infinity, @p ldexp()
 *   shall return @p value.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXP_LDEXP_01}
 * - @hlrid{HLRQ_LIBM_LDEXP_LDEXP_04}: If @p value is a NaN, @p ldexp() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXP_LDEXP_01}
 * - @hlrid{HLRQ_LIBM_LDEXP_LDEXP_05}: If @p value is finite and not zero and
 *   the magnitude of @p value multiplied by 2 raised to the power @p exp0 is
 *   greater than the largest finite double, @p ldexp() shall return
 *   @p{HUGE_VAL} with the sign of @p value and raise @p{FE_OVERFLOW}, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXP_LDEXP_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LDEXP_LDEXP_01}: If @p value is not finite or is 0
 *   (@p{__isfinite()} returns 0 for it, or it is equal to 0), @p ldexp() shall
 *   return @p value.
 *   @traced_from{HLRQ_LIBM_LDEXP_LDEXP_02, HLRQ_LIBM_LDEXP_LDEXP_03,
 *     HLRQ_LIBM_LDEXP_LDEXP_04}
 * - @llrid{LLRQ_LIBM_LDEXP_LDEXP_02}: If @p value is finite and not 0,
 *   @p ldexp() shall call @p scalbn() once with @p value and @p exp0, and
 *   return its result.
 *   @traced_from{HLRQ_LIBM_LDEXP_LDEXP_01, HLRQ_LIBM_LDEXP_LDEXP_05}
 *
 * @design
 * 1. If not (@p{isfinite(value)} holds) or @p value is equal to @p{0.0}:
 *    @llrref{LLRQ_LIBM_LDEXP_LDEXP_01}, @llrref{LLRQ_LIBM_LDEXP_LDEXP_02}
 *    1. Return @p value. @llrref{LLRQ_LIBM_LDEXP_LDEXP_01}
 * 2. Call @p scalbn() with the arguments @p value and @p exp0, and store the
 *    result in @p value. @llrref{LLRQ_LIBM_LDEXP_LDEXP_02}
 * 3. Return @p value. @llrref{LLRQ_LIBM_LDEXP_LDEXP_02}
 *
 * @calls
 * - `__isfinite()`
 * - scalbn()
 */
double
ldexp(double value, int exp0)
{
	if(!isfinite(value) || value == 0.0) {
	    return value;
	}
	value = scalbn(value,exp0);
	/*if(!finite(value)||value==0.0) errno = POK_ERRNO_ERANGE;*/
	return value;
}
