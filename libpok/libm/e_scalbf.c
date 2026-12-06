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

/* e_scalbf.c -- float version of e_scalb.c.
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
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
 * @p{__ieee754_scalbf()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */

#include <math.h>
#include "math_private.h"

#ifdef _SCALB_INT
float
__ieee754_scalbf(float x, int fn)
#else
/**
 * @funcname __ieee754_scalbf
 *
 * @description
 * Computes x times 2 raised to the power fn, in float: the IEEE 754 core of
 * scalbf().
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{fn, float, [in] The power of 2.}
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
 * 1. If @p{isnanf(x)||isnanf(fn)} holds:
 *    1. Return @p{x*fn}.
 * 2. If @p{finitef(fn)} is false:
 *    1. If @p fn is greater than @p{(float)0.0}:
 *       1. Return @p{x*fn}.
 *    2. Otherwise:
 *       1. Return @p{x/(-fn)}.
 * 3. If @p{rintf(fn)} is not equal to @p{fn}:
 *    1. Return @p{(fn-fn)/(fn-fn)}.
 * 4. If @p fn is greater than @p{(float)65000.0}:
 *    1. Call @p scalbnf() with the arguments @p x and @p 65000, and return its
 *       result.
 * 5. If @p{-fn} is greater than @p{(float)65000.0}:
 *    1. Call @p scalbnf() with the arguments @p x and @p -65000, and return its
 *       result.
 * 6. Call @p scalbnf() with the arguments @p x and @p{(int)fn}, and return its
 *    result.
 *
 * @calls
 * - isnanf()
 * - finitef()
 * - rintf()
 * - scalbnf()
 */
float
__ieee754_scalbf(float x, float fn)
#endif
{
#ifdef _SCALB_INT
	return scalbnf(x,fn);
#else
	if (isnanf(x)||isnanf(fn)) return x*fn;
	if (!finitef(fn)) {
	    if(fn>(float)0.0) return x*fn;
	    else       return x/(-fn);
	}
	if (rintf(fn)!=fn) return (fn-fn)/(fn-fn);
	if ( fn > (float)65000.0) return scalbnf(x, 65000);
	if (-fn > (float)65000.0) return scalbnf(x,-65000);
	return scalbnf(x,(int)fn);
#endif
}
