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

/* @(#)s_asinh.c 5.1 93/09/24 */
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
 * asinh() of libpok's math library (fdlibm, from Sun Microsystems).
 */
/* asinh(x)
 * Method :
 *	Based on
 *		asinh(x) = sign(x) * log [ |x| + sqrt(x*x+1) ]
 *	we have
 *	asinh(x) := x  if  1+x*x=1,
 *		 := sign(x)*(log(x)+ln2)) for large |x|, else
 *		 := sign(x)*log(2|x|+1/(|x|+sqrt(x*x+1))) if|x|>2, else
 *		 := sign(x)*log1p(|x| + x^2/(1 + sqrt(1+x^2)))
 */

#include <types.h>
#include <math.h>
#include "math_private.h"

static const double
one =  1.00000000000000000000e+00, /* 0x3FF00000, 0x00000000 */
ln2 =  6.93147180559945286227e-01, /* 0x3FE62E42, 0xFEFA39EF */
huge=  1.00000000000000000000e+300;

/**
 * @funcname asinh
 *
 * @description
 * Computes the inverse hyperbolic sine of x (C standard).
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
 * @row{huge, const double, A constant of the algorithm}
 * @row{ln2, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{t, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 * 2. Set @p ix to @p{hx&0x7fffffff}.
 * 3. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    1. Return @p{x+x}.
 * 4. If @p ix is less than @p{0x3e300000}:
 *    1. If @p{huge+x} is greater than @p{one}:
 *       1. Return @p x.
 * 5. If @p ix is greater than @p{0x41b00000}:
 *    1. Set @p w to @p{__ieee754_log(fabs(x))+ln2}.
 * 6. Otherwise, if @p ix is greater than @p{0x40000000}:
 *    1. Call @p fabs() with the argument @p x, and store the result in @p t.
 *    2. Call @p{__ieee754_log()} with the argument
 *       @p{2.0*t+one/(__ieee754_sqrt(x*x+one)+t)}, and store the result in
 *       @p w.
 * 7. Otherwise:
 *    1. Set @p t to @p{x*x}.
 *    2. Call @p log1p() with the argument
 *       @p{fabs(x)+t/(one+__ieee754_sqrt(one+t))}, and store the result in
 *       @p w.
 * 8. If @p hx is greater than @p 0:
 *    1. Return @p w.
 * 9. Otherwise:
 *    1. Return @p{-w}.
 *
 * @calls
 * - @p{__ieee754_log()}
 * - fabs()
 * - @p{__ieee754_sqrt()}
 * - log1p()
 */
double
asinh(double x)
{
	double t,w;
	int32_t hx,ix;
	GET_HIGH_WORD(hx,x);
	ix = hx&0x7fffffff;
	if(ix>=0x7ff00000) return x+x;	/* x is inf or NaN */
	if(ix< 0x3e300000) {	/* |x|<2**-28 */
	    if(huge+x>one) return x;	/* return x inexact except 0 */
	}
	if(ix>0x41b00000) {	/* |x| > 2**28 */
	    w = __ieee754_log(fabs(x))+ln2;
	} else if (ix>0x40000000) {	/* 2**28 > |x| > 2.0 */
	    t = fabs(x);
	    w = __ieee754_log(2.0*t+one/(__ieee754_sqrt(x*x+one)+t));
	} else {		/* 2.0 > |x| > 2**-28 */
	    t = x*x;
	    w =log1p(fabs(x)+t/(one+__ieee754_sqrt(one+t)));
	}
	if(hx>0) return w; else return -w;
}
