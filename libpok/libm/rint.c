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

/* @(#)s_rint.c 5.1 93/09/24 */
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
 * rint() of libpok's math library (fdlibm, from Sun Microsystems).
 */

/*
 * rint(x)
 * Return x rounded to integral value according to the prevailing
 * rounding mode.
 * Method:
 *	Using floating addition.
 * Exception:
 *	Inexact flag raised if x not equal to rint(x).
 */

#include <math.h>
#include "math_private.h"

static const double
TWO52[2]={
  4.50359962737049600000e+15, /* 0x43300000, 0x00000000 */
 -4.50359962737049600000e+15, /* 0xC3300000, 0x00000000 */
};

/**
 * @funcname rint
 *
 * @description
 * Computes x rounded to an integer in the current rounding direction (C
 * standard).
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
 * @row{TWO52, const double[2], A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, A temporary of the computation}
 * @row{i0, int32_t, The high word of x}
 * @row{i1, uint32_t, The low word of x}
 * @row{jj0, int32_t, A temporary of the computation}
 * @row{sx, int32_t, A temporary of the computation}
 * @row{t, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p i0, @p i1 and @p x.
 * 2. Set @p sx to @p{(i0>>31)&1}.
 * 3. Set @p jj0 to @p{((i0>>20)&0x7ff)-0x3ff}.
 * 4. If @p jj0 is less than @p 20:
 *    1. If @p jj0 is less than @p 0:
 *       1. If @p{((i0&0x7fffffff)|i1)} is equal to @p 0:
 *          1. Return @p x.
 *       2. Set the bits @p{(i0&0x0fffff)} in @p i1.
 *       3. Keep only the bits @p{0xfffe0000} of @p i0.
 *       4. Set the bits @p{((i1|-i1)>>12)&0x80000} in @p i0.
 *       5. Use the macro @p SET_HIGH_WORD() with the arguments @p x and @p i0.
 *       6. Set @p w to @p{TWO52[sx]+x}.
 *       7. Set @p t to @p{w-TWO52[sx]}.
 *       8. Use the macro @p GET_HIGH_WORD() with the arguments @p i0 and @p t.
 *       9. Use the macro @p SET_HIGH_WORD() with the arguments @p t and
 *          @p{(i0&0x7fffffff)|(sx<<31)}.
 *       10. Return @p t.
 *    2. Otherwise:
 *       1. Set @p i to @p{(0x000fffff)>>jj0}.
 *       2. If @p{((i0&i)|i1)} is equal to @p 0:
 *          1. Return @p x.
 *       3. Shift @p i right by @p 1 bits.
 *       4. If @p{((i0&i)|i1)} is not equal to @p 0:
 *          1. If @p jj0 is equal to @p 19:
 *             1. Set @p i1 to @p{0x40000000}.
 *          2. Otherwise:
 *             1. Set @p i0 to @p{(i0&(~i))|((0x20000)>>jj0)}.
 * 5. Otherwise, if @p jj0 is greater than @p 51:
 *    1. If @p jj0 is equal to @p{0x400}:
 *       1. Return @p{x+x}.
 *    2. Otherwise:
 *       1. Return @p x.
 * 6. Otherwise:
 *    1. Set @p i to @p{((uint32_t)(0xffffffff))>>(jj0-20)}.
 *    2. If @p{(i1&i)} is equal to @p 0:
 *       1. Return @p x.
 *    3. Shift @p i right by @p 1 bits.
 *    4. If @p{(i1&i)} is not equal to @p 0:
 *       1. Set @p i1 to @p{(i1&(~i))|((0x40000000)>>(jj0-20))}.
 * 7. Use the macro @p INSERT_WORDS() with the arguments @p x, @p i0 and @p i1.
 * 8. Set @p w to @p{TWO52[sx]+x}.
 * 9. Return @p{w-TWO52[sx]}.
 *
 * @calls
 * None.
 */
double
rint(double x)
{
	int32_t i0,jj0,sx;
	uint32_t i,i1;
	double w,t;
	EXTRACT_WORDS(i0,i1,x);
	sx = (i0>>31)&1;
	jj0 = ((i0>>20)&0x7ff)-0x3ff;
	if(jj0<20) {
	    if(jj0<0) {
		if(((i0&0x7fffffff)|i1)==0) return x;
		i1 |= (i0&0x0fffff);
		i0 &= 0xfffe0000;
		i0 |= ((i1|-i1)>>12)&0x80000;
		SET_HIGH_WORD(x,i0);
	        w = TWO52[sx]+x;
	        t =  w-TWO52[sx];
		GET_HIGH_WORD(i0,t);
		SET_HIGH_WORD(t,(i0&0x7fffffff)|(sx<<31));
	        return t;
	    } else {
		i = (0x000fffff)>>jj0;
		if(((i0&i)|i1)==0) return x; /* x is integral */
		i>>=1;
		if(((i0&i)|i1)!=0) {
		    if(jj0==19) i1 = 0x40000000; else
		    i0 = (i0&(~i))|((0x20000)>>jj0);
		}
	    }
	} else if (jj0>51) {
	    if(jj0==0x400) return x+x;	/* inf or NaN */
	    else return x;		/* x is integral */
	} else {
	    i = ((uint32_t)(0xffffffff))>>(jj0-20);
	    if((i1&i)==0) return x;	/* x is integral */
	    i>>=1;
	    if((i1&i)!=0) i1 = (i1&(~i))|((0x40000000)>>(jj0-20));
	}
	INSERT_WORDS(x,i0,i1);
	w = TWO52[sx]+x;
	return w-TWO52[sx];
}
