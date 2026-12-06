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

/* @(#)s_nextafter.c 5.1 93/09/24 */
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
 * nextafter() of libpok's math library (fdlibm, from Sun Microsystems).
 */

/* IEEE functions
 *	nextafter(x,y)
 *	return the next machine floating-point number of x in the
 *	direction toward y.
 *   Special cases:
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname nextafter
 *
 * @description
 * Computes the next representable value after x in the direction of y (C
 * standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, double, [in] The second argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{hy, int32_t, The high word of y}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{iy, int32_t, The high word of y without the sign bit}
 * @row{lx, uint32_t, The low word of x}
 * @row{ly, uint32_t, The low word of y}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p hy, @p ly and @p y.
 * 3. Set @p ix to @p{hx&0x7fffffff}.
 * 4. Set @p iy to @p{hy&0x7fffffff}.
 * 5. If (@p ix is greater than or equal to @p{0x7ff00000} and
 *    @p{((ix-0x7ff00000)|lx)} is not equal to @p 0) or (@p iy is greater than
 *    or equal to @p{0x7ff00000} and @p{((iy-0x7ff00000)|ly)} is not equal to
 *    @p 0):
 *    1. Return @p{x+y}.
 * 6. If @p x is equal to @p{y}:
 *    1. Return @p x.
 * 7. If @p{(ix|lx)} is equal to @p 0:
 *    1. Use the macro @p INSERT_WORDS() with the arguments @p x,
 *       @p{hy&0x80000000} and @p 1.
 *    2. Set @p y to @p{x*x}.
 *    3. If @p y is equal to @p{x}:
 *       1. Return @p y.
 *    4. Otherwise:
 *       1. Return @p x.
 * 8. If @p hx is greater than or equal to @p 0:
 *    1. If @p hx is greater than @p hy or (@p hx is equal to @p hy and @p lx is
 *       greater than @p ly):
 *       1. If @p lx is equal to @p 0:
 *          1. Subtract @p 1 from @p hx.
 *       2. Subtract @p 1 from @p lx.
 *    2. Otherwise:
 *       1. Add @p 1 to @p lx.
 *       2. If @p lx is equal to @p 0:
 *          1. Add @p 1 to @p hx.
 * 9. Otherwise:
 *    1. If @p hy is greater than or equal to @p 0 or @p hx is greater than
 *       @p hy or (@p hx is equal to @p hy and @p lx is greater than @p ly):
 *       1. If @p lx is equal to @p 0:
 *          1. Subtract @p 1 from @p hx.
 *       2. Subtract @p 1 from @p lx.
 *    2. Otherwise:
 *       1. Add @p 1 to @p lx.
 *       2. If @p lx is equal to @p 0:
 *          1. Add @p 1 to @p hx.
 * 10. Set @p hy to @p{hx&0x7ff00000}.
 * 11. If @p hy is greater than or equal to @p{0x7ff00000}:
 *     1. Return @p{x+x}.
 * 12. If @p hy is less than @p{0x00100000}:
 *     1. Set @p y to @p{x*x}.
 *     2. If @p y is not equal to @p{x}:
 *        1. Use the macro @p INSERT_WORDS() with the arguments @p y, @p hx and
 *           @p lx.
 *        2. Return @p y.
 * 13. Use the macro @p INSERT_WORDS() with the arguments @p x, @p hx and @p lx.
 * 14. Return @p x.
 *
 * @calls
 * None.
 */
double
nextafter(double x, double y)
{
	int32_t hx,hy,ix,iy;
	uint32_t lx,ly;

	EXTRACT_WORDS(hx,lx,x);
	EXTRACT_WORDS(hy,ly,y);
	ix = hx&0x7fffffff;		/* |x| */
	iy = hy&0x7fffffff;		/* |y| */

	if(((ix>=0x7ff00000)&&((ix-0x7ff00000)|lx)!=0) ||   /* x is nan */
	   ((iy>=0x7ff00000)&&((iy-0x7ff00000)|ly)!=0))     /* y is nan */
	   return x+y;
	if(x==y) return x;		/* x=y, return x */
	if((ix|lx)==0) {			/* x == 0 */
	    INSERT_WORDS(x,hy&0x80000000,1);	/* return +-minsubnormal */
	    y = x*x;
	    if(y==x) return y; else return x;	/* raise underflow flag */
	}
	if(hx>=0) {				/* x > 0 */
	    if(hx>hy||((hx==hy)&&(lx>ly))) {	/* x > y, x -= ulp */
		if(lx==0) hx -= 1;
		lx -= 1;
	    } else {				/* x < y, x += ulp */
		lx += 1;
		if(lx==0) hx += 1;
	    }
	} else {				/* x < 0 */
	    if(hy>=0||hx>hy||((hx==hy)&&(lx>ly))){/* x < y, x -= ulp */
		if(lx==0) hx -= 1;
		lx -= 1;
	    } else {				/* x > y, x += ulp */
		lx += 1;
		if(lx==0) hx += 1;
	    }
	}
	hy = hx&0x7ff00000;
	if(hy>=0x7ff00000) return x+x;	/* overflow  */
	if(hy<0x00100000) {		/* underflow */
	    y = x*x;
	    if(y!=x) {		/* raise underflow flag */
	        INSERT_WORDS(y,hx,lx);
		return y;
	    }
	}
	INSERT_WORDS(x,hx,lx);
	return x;
}
