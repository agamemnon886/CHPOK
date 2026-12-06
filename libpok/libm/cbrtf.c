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

/* s_cbrtf.c -- float version of s_cbrt.c.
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
 * cbrtf() of libpok's math library (fdlibm, from Sun Microsystems).
 */

#include <types.h>
#include <math.h>
#include "math_private.h"

/* cbrtf(x)
 * Return cube root of x
 */
static const unsigned
	B1 = 709958130, /* B1 = (84+2/3-0.03306235651)*2**23 */
	B2 = 642849266; /* B2 = (76+2/3-0.03306235651)*2**23 */

static const float
C =  5.4285717010e-01, /* 19/35     = 0x3f0af8b0 */
D = -7.0530611277e-01, /* -864/1225 = 0xbf348ef1 */
E =  1.4142856598e+00, /* 99/70     = 0x3fb50750 */
F =  1.6071428061e+00, /* 45/28     = 0x3fcdb6db */
G =  3.5714286566e-01; /* 5/14      = 0x3eb6db6e */

/**
 * @funcname cbrtf
 *
 * @description
 * Computes the cube root of x, in float (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{B1, const unsigned int, A constant of the algorithm}
 * @row{B2, const unsigned int, A constant of the algorithm}
 * @row{C, const float, A constant of the algorithm}
 * @row{D, const float, A constant of the algorithm}
 * @row{E, const float, A constant of the algorithm}
 * @row{F, const float, A constant of the algorithm}
 * @row{G, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{high, uint32_t, The bits of t}
 * @row{hx, int32_t, The bits of x}
 * @row{r, float, A temporary of the computation}
 * @row{s, float, A temporary of the computation}
 * @row{sign, uint32_t, A temporary of the computation}
 * @row{t, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 2. Set @p sign to @p{hx&0x80000000}.
 * 3. Toggle the bits @p sign in @p hx.
 * 4. If @p hx is greater than or equal to @p{0x7f800000}:
 *    1. Return @p{(x+x)}.
 * 5. If @p hx is equal to @p 0:
 *    1. Return @p{(x)}.
 * 6. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and @p hx.
 * 7. If @p hx is less than @p{0x00800000}:
 *    1. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *       @p{0x4b800000}.
 *    2. Multiply @p t by @p x.
 *    3. Use the macro @p GET_FLOAT_WORD() with the arguments @p high and @p t.
 *    4. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *       @p{high/3+B2}.
 * 8. Otherwise:
 *    1. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *       @p{hx/3+B1}.
 * 9. Set @p r to @p{t*t/x}.
 * 10. Set @p s to @p{C+r*t}.
 * 11. Multiply @p t by @p{G+F/(s+E+D/s)}.
 * 12. Use the macro @p GET_FLOAT_WORD() with the arguments @p high and @p t.
 * 13. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *     @p{high|sign}.
 * 14. Return @p{(t)}.
 *
 * @calls
 * None.
 */
float
cbrtf(float x)
{
	float r,s,t;
	int32_t hx;
	uint32_t sign;
	uint32_t high;

	GET_FLOAT_WORD(hx,x);
	sign=hx&0x80000000; 		/* sign= sign(x) */
	hx  ^=sign;
	if(hx>=0x7f800000) return(x+x); /* cbrt(NaN,INF) is itself */
	if(hx==0)
	    return(x);		/* cbrt(0) is itself */

	SET_FLOAT_WORD(x,hx);	/* x <- |x| */
    /* rough cbrt to 5 bits */
	if(hx<0x00800000) 		/* subnormal number */
	  {SET_FLOAT_WORD(t,0x4b800000); /* set t= 2**24 */
	   t*=x; GET_FLOAT_WORD(high,t); SET_FLOAT_WORD(t,high/3+B2);
	  }
	else
	  SET_FLOAT_WORD(t,hx/3+B1);


    /* new cbrt to 23 bits */
	r=t*t/x;
	s=C+r*t;
	t*=G+F/(s+E+D/s);

    /* retore the sign bit */
	GET_FLOAT_WORD(high,t);
	SET_FLOAT_WORD(t,high|sign);
	return(t);
}
