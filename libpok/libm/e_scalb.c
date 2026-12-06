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
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_scalb.c 5.1 93/09/24 */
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
 * @p{__ieee754_scalb()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */
/*
 * __ieee754_scalb(x, fn) is provide for
 * passing various standard test suite. One
 * should use scalbn() instead.
 */

#include <math.h>
#include "math_private.h"

#ifdef _SCALB_INT
double
__ieee754_scalb(double x, int fn)
#else
/**
 * @funcname __ieee754_scalb
 *
 * @description
 * Computes x times 2 raised to the power fn: the IEEE 754 core of scalb().
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{fn, double, [in] The power of 2.}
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
 *
 * @llr
 *
 * @design
 * 1. If @p{isnan(x)||isnan(fn)} holds:
 *    1. Return @p{x*fn}.
 * 2. If @p{finite(fn)} is false:
 *    1. If @p fn is greater than @p{0.0}:
 *       1. Return @p{x*fn}.
 *    2. Otherwise:
 *       1. Return @p{x/(-fn)}.
 * 3. If @p{rint(fn)} is not equal to @p{fn}:
 *    1. Return @p{(fn-fn)/(fn-fn)}.
 * 4. If @p fn is greater than @p{65000.0}:
 *    1. Call @p scalbn() with the arguments @p x and @p 65000, and return its
 *       result.
 * 5. If @p{-fn} is greater than @p{65000.0}:
 *    1. Call @p scalbn() with the arguments @p x and @p -65000, and return its
 *       result.
 * 6. Call @p scalbn() with the arguments @p x and @p{(int)fn}, and return its
 *    result.
 *
 * @calls
 * - isnan()
 * - finite()
 * - rint()
 * - scalbn()
 */
double
__ieee754_scalb(double x, double fn)
#endif
{
#ifdef _SCALB_INT
	return scalbn(x,fn);
#else
	if (isnan(x)||isnan(fn)) return x*fn;
	if (!finite(fn)) {
	    if(fn>0.0) return x*fn;
	    else       return x/(-fn);
	}
	if (rint(fn)!=fn) return (fn-fn)/(fn-fn);
	if ( fn > 65000.0) return scalbn(x, 65000);
	if (-fn > 65000.0) return scalbn(x,-65000);
	return scalbn(x,(int)fn);
#endif
}
