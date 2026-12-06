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

/* @(#)s_cbrt.c 5.1 93/09/24 */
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
 * cbrt() of libpok's math library (fdlibm, from Sun Microsystems).
 */

#include <types.h>
#include <math.h>
#include "math_private.h"

/* cbrt(x)
 * Return cube root of x
 */
static const uint32_t
	B1 = 715094163, /* B1 = (682-0.03306235651)*2**20 */
	B2 = 696219795; /* B2 = (664-0.03306235651)*2**20 */

static const double
C =  5.42857142857142815906e-01, /* 19/35     = 0x3FE15F15, 0xF15F15F1 */
D = -7.05306122448979611050e-01, /* -864/1225 = 0xBFE691DE, 0x2532C834 */
E =  1.41428571428571436819e+00, /* 99/70     = 0x3FF6A0EA, 0x0EA0EA0F */
F =  1.60714285714285720630e+00, /* 45/28     = 0x3FF9B6DB, 0x6DB6DB6E */
G =  3.57142857142857150787e-01; /* 5/14      = 0x3FD6DB6D, 0xB6DB6DB7 */

/**
 * @funcname cbrt
 *
 * @description
 * Computes the cube root of x (C standard).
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
 * @row{B1, const uint32_t, A constant of the algorithm}
 * @row{B2, const uint32_t, A constant of the algorithm}
 * @row{C, const double, A constant of the algorithm}
 * @row{D, const double, A constant of the algorithm}
 * @row{E, const double, A constant of the algorithm}
 * @row{F, const double, A constant of the algorithm}
 * @row{G, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{high, uint32_t, The high word of t}
 * @row{hx, int32_t, The high word of x}
 * @row{low, uint32_t, The low word of x}
 * @row{r, double, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{sign, uint32_t, A temporary of the computation}
 * @row{t, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p t to @p{0.0}.
 * 2. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 * 3. Set @p sign to @p{hx&0x80000000}.
 * 4. Toggle the bits @p sign in @p hx.
 * 5. If @p hx is greater than or equal to @p{0x7ff00000}:
 *    1. Return @p{(x+x)}.
 * 6. Use the macro @p GET_LOW_WORD() with the arguments @p low and @p x.
 * 7. If @p{(hx|low)} is equal to @p 0:
 *    1. Return @p{(x)}.
 * 8. Use the macro @p SET_HIGH_WORD() with the arguments @p x and @p hx.
 * 9. If @p hx is less than @p{0x00100000}:
 *    1. Use the macro @p SET_HIGH_WORD() with the arguments @p t and
 *       @p{0x43500000}.
 *    2. Multiply @p t by @p x.
 *    3. Use the macro @p GET_HIGH_WORD() with the arguments @p high and @p t.
 *    4. Use the macro @p SET_HIGH_WORD() with the arguments @p t and
 *       @p{high/3+B2}.
 * 10. Otherwise:
 *     1. Use the macro @p SET_HIGH_WORD() with the arguments @p t and
 *        @p{hx/3+B1}.
 * 11. Set @p r to @p{t*t/x}.
 * 12. Set @p s to @p{C+r*t}.
 * 13. Multiply @p t by @p{G+F/(s+E+D/s)}.
 * 14. Use the macro @p GET_HIGH_WORD() with the arguments @p high and @p t.
 * 15. Use the macro @p INSERT_WORDS() with the arguments @p t,
 *     @p{high+0x00000001} and @p 0.
 * 16. Set @p s to @p{t*t}.
 * 17. Set @p r to @p{x/s}.
 * 18. Set @p w to @p{t+t}.
 * 19. Set @p r to @p{(r-t)/(w+r)}.
 * 20. Set @p t to @p{t+t*r}.
 * 21. Use the macro @p GET_HIGH_WORD() with the arguments @p high and @p t.
 * 22. Use the macro @p SET_HIGH_WORD() with the arguments @p t and
 *     @p{high|sign}.
 * 23. Return @p{(t)}.
 *
 * @calls
 * None.
 */
double
cbrt(double x)
{
	int32_t	hx;
	double r,s,t=0.0,w;
	uint32_t sign;
	uint32_t high,low;

	GET_HIGH_WORD(hx,x);
	sign=hx&0x80000000; 		/* sign= sign(x) */
	hx  ^=sign;
	if(hx>=0x7ff00000) return(x+x); /* cbrt(NaN,INF) is itself */
	GET_LOW_WORD(low,x);
	if((hx|low)==0)
	    return(x);		/* cbrt(0) is itself */

	SET_HIGH_WORD(x,hx);	/* x <- |x| */
    /* rough cbrt to 5 bits */
	if(hx<0x00100000) 		/* subnormal number */
	  {SET_HIGH_WORD(t,0x43500000);	/* set t= 2**54 */
	   t*=x; GET_HIGH_WORD(high,t); SET_HIGH_WORD(t,high/3+B2);
	  }
	else
	  SET_HIGH_WORD(t,hx/3+B1);


    /* new cbrt to 23 bits, may be implemented in single precision */
	r=t*t/x;
	s=C+r*t;
	t*=G+F/(s+E+D/s);

    /* chopped to 20 bits and make it larger than cbrt(x) */
	GET_HIGH_WORD(high,t);
	INSERT_WORDS(t,high+0x00000001,0);


    /* one step newton iteration to 53 bits with error less than 0.667 ulps */
	s=t*t;		/* t*t is exact */
	r=x/s;
	w=t+t;
	r=(r-t)/(w+r);	/* r-s is exact */
	t=t+t*r;

    /* retore the sign bit */
	GET_HIGH_WORD(high,t);
	SET_HIGH_WORD(t,high|sign);
	return(t);
}
