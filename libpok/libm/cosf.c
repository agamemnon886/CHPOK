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
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>;
 * namespace.h, which renamed cosf() to _cosf() for weak aliases that were
 * never defined, so that nothing could call cosf(), is no longer included,
 * and the dead __weak_alias blocks are removed; the code is no longer under
 * POK_NEEDS_LIBMATH, which is always defined (the library is always built).
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_cosf.c -- float version of s_cos.c.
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
 * cosf() of libpok's math library (fdlibm, from Sun Microsystems).
 */
#include <math.h>
#include "math_private.h"

#if 0
static const float one=1.0;
#endif

/**
 * @funcname cosf
 *
 * @description
 * Computes the cosine of x, in float (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ix, int32_t, The bits of x}
 * @row{n, int32_t, A temporary of the computation}
 * @row{y, float[2], A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p z to @p{0.0}.
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 * 3. Keep only the bits @p{0x7fffffff} of @p ix.
 * 4. If @p ix is less than or equal to @p{0x3f490fd8}:
 *    1. Call @p{__kernel_cosf()} with the arguments @p x and @p z, and return
 *       its result.
 * 5. Otherwise, if @p ix is greater than or equal to @p{0x7f800000}:
 *    1. Return @p{x-x}.
 * 6. Otherwise:
 *    1. Call @p{__ieee754_rem_pio2f()} with the arguments @p x and @p y, and
 *       store the result in @p n.
 *    2. Depending on @p{n&3}:
 *       1. Case @p 0:
 *          1. Call @p{__kernel_cosf()} with the arguments @p{y[0]} and
 *             @p{y[1]}, and return its result.
 *       2. Case @p 1:
 *          1. Return @p{-__kernel_sinf(y[0],y[1],1)}.
 *       3. Case @p 2:
 *          1. Return @p{-__kernel_cosf(y[0],y[1])}.
 *       4. Otherwise (default):
 *          1. Call @p{__kernel_sinf()} with the arguments @p{y[0]}, @p{y[1]}
 *             and @p 1, and return its result.
 *
 * @calls
 * - @p{__kernel_cosf()}
 * - @p{__ieee754_rem_pio2f()}
 * - @p{__kernel_sinf()}
 */
float
cosf(float x)
{
	float y[2],z=0.0;
	int32_t n,ix;

	GET_FLOAT_WORD(ix,x);

    /* |x| ~< pi/4 */
	ix &= 0x7fffffff;
	if(ix <= 0x3f490fd8) return __kernel_cosf(x,z);

    /* cos(Inf or NaN) is NaN */
	else if (ix>=0x7f800000) return x-x;

    /* argument reduction needed */
	else {
	    n = __ieee754_rem_pio2f(x,y);
	    switch(n&3) {
		case 0: return  __kernel_cosf(y[0],y[1]);
		case 1: return -__kernel_sinf(y[0],y[1],1);
		case 2: return -__kernel_cosf(y[0],y[1]);
		default:
		        return  __kernel_sinf(y[0],y[1],1);
	    }
	}
}
