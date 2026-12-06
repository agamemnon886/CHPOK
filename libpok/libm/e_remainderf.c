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

/* e_remainderf.c -- float version of e_remainder.c.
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
 * @p{__ieee754_remainderf()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float zero = 0.0;


/**
 * @funcname __ieee754_remainderf
 *
 * @description
 * Computes the IEEE remainder of x/y, in float: the IEEE 754 core of
 * remainderf().
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{p, float, [in] The divisor.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hp, int32_t, The bits of p}
 * @row{hx, int32_t, The bits of x}
 * @row{p_half, float, A temporary of the computation}
 * @row{sx, uint32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p hp and @p p.
 * 3. Set @p sx to @p{hx&0x80000000}.
 * 4. Keep only the bits @p{0x7fffffff} of @p hp.
 * 5. Keep only the bits @p{0x7fffffff} of @p hx.
 * 6. If @p hp is equal to @p 0:
 *    1. Return @p{(x*p)/(x*p)}.
 * 7. If @p hx is greater than or equal to @p{0x7f800000} or @p hp is greater
 *    than @p{0x7f800000}:
 *    1. Return @p{(x*p)/(x*p)}.
 * 8. If @p hp is less than or equal to @p{0x7effffff}:
 *    1. Call @p{__ieee754_fmodf()} with the arguments @p x and @p{p+p}, and
 *       store the result in @p x.
 * 9. If @p{(hx-hp)} is equal to @p 0:
 *    1. Return @p{zero*x}.
 * 10. Call @p fabsf() with the argument @p x, and store the result in @p x.
 * 11. Call @p fabsf() with the argument @p p, and store the result in @p p.
 * 12. If @p hp is less than @p{0x01000000}:
 *     1. If @p{x+x} is greater than @p{p}:
 *        1. Subtract @p p from @p x.
 *        2. If @p{x+x} is greater than or equal to @p{p}:
 *           1. Subtract @p p from @p x.
 * 13. Otherwise:
 *     1. Set @p p_half to @p{(float)0.5*p}.
 *     2. If @p x is greater than @p{p_half}:
 *        1. Subtract @p p from @p x.
 *        2. If @p x is greater than or equal to @p{p_half}:
 *           1. Subtract @p p from @p x.
 * 14. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 15. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and @p{hx^sx}.
 * 16. Return @p x.
 *
 * @calls
 * - @p{__ieee754_fmodf()}
 * - fabsf()
 */
float
__ieee754_remainderf(float x, float p)
{
	int32_t hx,hp;
	uint32_t sx;
	float p_half;

	GET_FLOAT_WORD(hx,x);
	GET_FLOAT_WORD(hp,p);
	sx = hx&0x80000000;
	hp &= 0x7fffffff;
	hx &= 0x7fffffff;

    /* purge off exception values */
	if(hp==0) return (x*p)/(x*p);	 	/* p = 0 */
	if((hx>=0x7f800000)||			/* x not finite */
	  ((hp>0x7f800000)))			/* p is NaN */
	    return (x*p)/(x*p);


	if (hp<=0x7effffff) x = __ieee754_fmodf(x,p+p);	/* now x < 2p */
	if ((hx-hp)==0) return zero*x;
	x  = fabsf(x);
	p  = fabsf(p);
	if (hp<0x01000000) {
	    if(x+x>p) {
		x-=p;
		if(x+x>=p) x -= p;
	    }
	} else {
	    p_half = (float)0.5*p;
	    if(x>p_half) {
		x-=p;
		if(x>=p_half) x -= p;
	    }
	}
	GET_FLOAT_WORD(hx,x);
	SET_FLOAT_WORD(x,hx^sx);
	return x;
}
