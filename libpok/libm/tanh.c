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
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_tanh.c 5.1 93/09/24 */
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
 * tanh() of libpok's math library (fdlibm, from Sun Microsystems).
 */

/* Tanh(x)
 * Return the Hyperbolic Tangent of x
 *
 * Method :
 *				       x    -x
 *				      e  - e
 *	0. tanh(x) is defined to be -----------
 *				       x    -x
 *				      e  + e
 *	1. reduce x to non-negative by tanh(-x) = -tanh(x).
 *	2.  0      <= x <= 2**-55 : tanh(x) := x*(one+x)
 *					        -t
 *	    2**-55 <  x <=  1     : tanh(x) := -----; t = expm1(-2x)
 *					       t + 2
 *						     2
 *	    1      <= x <=  22.0  : tanh(x) := 1-  ----- ; t=expm1(2x)
 *						   t + 2
 *	    22.0   <  x <= INF    : tanh(x) := 1.
 *
 * Special cases:
 *	tanh(NaN) is NaN;
 *	only tanh(0)=0 is exact for finite argument.
 */

#include <math.h>
#include "math_private.h"

static const double one=1.0, two=2.0, tiny = 1.0e-300;

/**
 * @funcname tanh
 *
 * @description
 * Computes the hyperbolic tangent of x (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{one, const double, A constant of the algorithm}
 * @row{tiny, const double, A constant of the algorithm}
 * @row{two, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{jx, int32_t, The high word of x}
 * @row{t, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p jx and @p x.
 * 2. Set @p ix to @p{jx&0x7fffffff}.
 * 3. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    1. If @p jx is greater than or equal to @p 0:
 *       1. Return @p{one/x+one}.
 *    2. Otherwise:
 *       1. Return @p{one/x-one}.
 * 4. If @p ix is less than @p{0x40360000}:
 *    1. If @p ix is less than @p{0x3c800000}:
 *       1. Return @p{x*(one+x)}.
 *    2. If @p ix is greater than or equal to @p{0x3ff00000}:
 *       1. Call @p expm1() with the argument @p{two*fabs(x)}, and store the
 *          result in @p t.
 *       2. Set @p z to @p{one - two/(t+two)}.
 *    3. Otherwise:
 *       1. Call @p expm1() with the argument @p{-two*fabs(x)}, and store the
 *          result in @p t.
 *       2. Set @p z to @p{-t/(t+two)}.
 * 5. Otherwise:
 *    1. Set @p z to @p{one - tiny}.
 * 6. Return @p z if @p jx is greater than or equal to @p 0, otherwise @p{-z}.
 *
 * @calls
 * - expm1()
 * - fabs()
 */
double
tanh(double x)
{
	double t,z;
	int32_t jx,ix;

    /* High word of |x|. */
	GET_HIGH_WORD(jx,x);
	ix = jx&0x7fffffff;

    /* x is INF or NaN */
	if(ix>=0x7ff00000) {
	    if (jx>=0) return one/x+one;    /* tanh(+-inf)=+-1 */
	    else       return one/x-one;    /* tanh(NaN) = NaN */
	}

    /* |x| < 22 */
	if (ix < 0x40360000) {		/* |x|<22 */
	    if (ix<0x3c800000) 		/* |x|<2**-55 */
		return x*(one+x);    	/* tanh(small) = small */
	    if (ix>=0x3ff00000) {	/* |x|>=1  */
		t = expm1(two*fabs(x));
		z = one - two/(t+two);
	    } else {
	        t = expm1(-two*fabs(x));
	        z= -t/(t+two);
	    }
    /* |x| > 22, return +-1 */
	} else {
	    z = one - tiny;		/* raised inexact flag */
	}
	return (jx>=0)? z: -z;
}
