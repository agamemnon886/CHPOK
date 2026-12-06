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

/* e_fmodf.c -- float version of e_fmod.c.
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
 * @p{__ieee754_fmodf()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */
/*
 * __ieee754_fmodf(x,y)
 * Return x mod y in exact arithmetic
 * Method: shift and subtract
 */

#include "math_private.h"

static const float one = 1.0, Zero[] = {0.0, -0.0,};

/**
 * @funcname __ieee754_fmodf
 *
 * @description
 * Computes the remainder of x/y with the sign of x, in float: the IEEE 754 core
 * of fmodf().
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{y, float, [in] The second argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{Zero, const float[2], A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{hy, int32_t, The bits of y}
 * @row{hz, int32_t, A temporary of the computation}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix, int32_t, A temporary of the computation}
 * @row{iy, int32_t, A temporary of the computation}
 * @row{n, int32_t, A temporary of the computation}
 * @row{sx, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p hy and @p y.
 * 3. Set @p sx to @p{hx&0x80000000}.
 * 4. Toggle the bits @p sx in @p hx.
 * 5. Keep only the bits @p{0x7fffffff} of @p hy.
 * 6. If @p hy is equal to @p 0 or @p hx is greater than or equal to
 *    @p{0x7f800000} or @p hy is greater than @p{0x7f800000}:
 *    1. Return @p{(x*y)/(x*y)}.
 * 7. If @p hx is less than @p{hy}:
 *    1. Return @p x.
 * 8. If @p hx is equal to @p{hy}:
 *    1. Return @p{Zero[(uint32_t)sx>>31]}.
 * 9. If @p hx is less than @p{0x00800000}:
 *    1. Set @p ix to @p -126. Set @p i to @p{(hx<<8)}; then while @p i is
 *       greater than @p 0, repeat (after each pass: shift @p i left by @p 1
 *       bits):
 *       1. Subtract @p 1 from @p ix.
 * 10. Otherwise:
 *     1. Set @p ix to @p{(hx>>23)-127}.
 * 11. If @p hy is less than @p{0x00800000}:
 *     1. Set @p iy to @p -126. Set @p i to @p{(hy<<8)}; then while @p i is
 *        greater than or equal to @p 0, repeat (after each pass: shift @p i
 *        left by @p 1 bits):
 *        1. Subtract @p 1 from @p iy.
 * 12. Otherwise:
 *     1. Set @p iy to @p{(hy>>23)-127}.
 * 13. If @p ix is greater than or equal to @p -126:
 *     1. Set @p hx to @p{0x00800000|(0x007fffff&hx)}.
 * 14. Otherwise:
 *     1. Set @p n to @p{-126-ix}.
 *     2. Set @p hx to @p{hx<<n}.
 * 15. If @p iy is greater than or equal to @p -126:
 *     1. Set @p hy to @p{0x00800000|(0x007fffff&hy)}.
 * 16. Otherwise:
 *     1. Set @p n to @p{-126-iy}.
 *     2. Set @p hy to @p{hy<<n}.
 * 17. Set @p n to @p{ix - iy}.
 * 18. While @p{n--} is true:
 *     1. Set @p hz to @p{hx-hy}.
 *     2. If @p hz is less than @p 0:
 *        1. Set @p hx to @p{hx+hx}.
 *     3. Otherwise:
 *        1. If @p hz is equal to @p 0:
 *           1. Return @p{Zero[(uint32_t)sx>>31]}.
 *        2. Set @p hx to @p{hz+hz}.
 * 19. Set @p hz to @p{hx-hy}.
 * 20. If @p hz is greater than or equal to @p 0:
 *     1. Set @p hx to @p hz.
 * 21. If @p hx is equal to @p 0:
 *     1. Return @p{Zero[(uint32_t)sx>>31]}.
 * 22. While @p hx is less than @p{0x00800000}:
 *     1. Set @p hx to @p{hx+hx}.
 *     2. Subtract @p 1 from @p iy.
 * 23. If @p iy is greater than or equal to @p -126:
 *     1. Set @p hx to @p{((hx-0x00800000)|((iy+127)<<23))}.
 *     2. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *        @p{hx|sx}.
 * 24. Otherwise:
 *     1. Set @p n to @p{-126 - iy}.
 *     2. Shift @p hx right by @p n bits.
 *     3. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *        @p{hx|sx}.
 *     4. Multiply @p x by @p{one}.
 * 25. Return @p x.
 *
 * @calls
 * None.
 */
float
__ieee754_fmodf(float x, float y)
{
	int32_t n,hx,hy,hz,ix,iy,sx,i;

	GET_FLOAT_WORD(hx,x);
	GET_FLOAT_WORD(hy,y);
	sx = hx&0x80000000;		/* sign of x */
	hx ^=sx;		/* |x| */
	hy &= 0x7fffffff;	/* |y| */

    /* purge off exception values */
	if(hy==0||(hx>=0x7f800000)||		/* y=0,or x not finite */
	   (hy>0x7f800000))			/* or y is NaN */
	    return (x*y)/(x*y);
	if(hx<hy) return x;			/* |x|<|y| return x */
	if(hx==hy)
	    return Zero[(uint32_t)sx>>31];	/* |x|=|y| return x*0*/

    /* determine ix = ilogb(x) */
	if(hx<0x00800000) {	/* subnormal x */
	    for (ix = -126,i=(hx<<8); i>0; i<<=1) ix -=1;
	} else ix = (hx>>23)-127;

    /* determine iy = ilogb(y) */
	if(hy<0x00800000) {	/* subnormal y */
	    for (iy = -126,i=(hy<<8); i>=0; i<<=1) iy -=1;
	} else iy = (hy>>23)-127;

    /* set up {hx,lx}, {hy,ly} and align y to x */
	if(ix >= -126)
	    hx = 0x00800000|(0x007fffff&hx);
	else {		/* subnormal x, shift x to normal */
	    n = -126-ix;
	    hx = hx<<n;
	}
	if(iy >= -126)
	    hy = 0x00800000|(0x007fffff&hy);
	else {		/* subnormal y, shift y to normal */
	    n = -126-iy;
	    hy = hy<<n;
	}

    /* fix point fmod */
	n = ix - iy;
	while(n--) {
	    hz=hx-hy;
	    if(hz<0){hx = hx+hx;}
	    else {
	    	if(hz==0) 		/* return sign(x)*0 */
		    return Zero[(uint32_t)sx>>31];
	    	hx = hz+hz;
	    }
	}
	hz=hx-hy;
	if(hz>=0) {hx=hz;}

    /* convert back to floating value and restore the sign */
	if(hx==0) 			/* return sign(x)*0 */
	    return Zero[(uint32_t)sx>>31];
	while(hx<0x00800000) {		/* normalize x */
	    hx = hx+hx;
	    iy -= 1;
	}
	if(iy>= -126) {		/* normalize output */
	    hx = ((hx-0x00800000)|((iy+127)<<23));
	    SET_FLOAT_WORD(x,hx|sx);
	} else {		/* subnormal output */
	    n = -126 - iy;
	    hx >>= n;
	    SET_FLOAT_WORD(x,hx|sx);
	    x *= one;		/* create necessary signal */
	}
	return x;		/* exact output */
}
