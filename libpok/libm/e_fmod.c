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

/* @(#)e_fmod.c 5.1 93/09/24 */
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
 * @p{__ieee754_fmod()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */
/*
 * __ieee754_fmod(x,y)
 * Return x mod y in exact arithmetic
 * Method: shift and subtract
 */

#include "math_private.h"

static const double one = 1.0, Zero[] = {0.0, -0.0,};

/**
 * @funcname __ieee754_fmod
 *
 * @description
 * Computes the remainder of x/y with the sign of x: the IEEE 754 core of
 * fmod().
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
 * @table
 * @row{Zero, const double[2], A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{hy, int32_t, The high word of y}
 * @row{hz, int32_t, A temporary of the computation}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix, int32_t, A temporary of the computation}
 * @row{iy, int32_t, A temporary of the computation}
 * @row{lx, uint32_t, The low word of x}
 * @row{ly, uint32_t, The low word of y}
 * @row{lz, uint32_t, A temporary of the computation}
 * @row{n, int32_t, A temporary of the computation}
 * @row{sx, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p hy, @p ly and @p y.
 * 3. Set @p sx to @p{hx&0x80000000}.
 * 4. Toggle the bits @p sx in @p hx.
 * 5. Keep only the bits @p{0x7fffffff} of @p hy.
 * 6. If @p{(hy|ly)} is equal to @p 0 or @p hx is greater than or equal to
 *    @p{0x7ff00000} or @p{(hy|((ly|-ly)>>31))} is greater than @p{0x7ff00000}:
 *    1. Return @p{(x*y)/(x*y)}.
 * 7. If @p hx is less than or equal to @p{hy}:
 *    1. If @p hx is less than @p hy or @p lx is less than @p{ly}:
 *       1. Return @p x.
 *    2. If @p lx is equal to @p{ly}:
 *       1. Return @p{Zero[(uint32_t)sx>>31]}.
 * 8. If @p hx is less than @p{0x00100000}:
 *    1. If @p hx is equal to @p 0:
 *       1. Set @p ix to @p -1043. Set @p i to @p lx; then while @p i is greater
 *          than @p 0, repeat (after each pass: shift @p i left by @p 1 bits):
 *          1. Subtract @p 1 from @p ix.
 *    2. Otherwise:
 *       1. Set @p ix to @p -1022. Set @p i to @p{(hx<<11)}; then while @p i is
 *          greater than @p 0, repeat (after each pass: shift @p i left by @p 1
 *          bits):
 *          1. Subtract @p 1 from @p ix.
 * 9. Otherwise:
 *    1. Set @p ix to @p{(hx>>20)-1023}.
 * 10. If @p hy is less than @p{0x00100000}:
 *     1. If @p hy is equal to @p 0:
 *        1. Set @p iy to @p -1043. Set @p i to @p ly; then while @p i is
 *           greater than @p 0, repeat (after each pass: shift @p i left by @p 1
 *           bits):
 *           1. Subtract @p 1 from @p iy.
 *     2. Otherwise:
 *        1. Set @p iy to @p -1022. Set @p i to @p{(hy<<11)}; then while @p i is
 *           greater than @p 0, repeat (after each pass: shift @p i left by @p 1
 *           bits):
 *           1. Subtract @p 1 from @p iy.
 * 11. Otherwise:
 *     1. Set @p iy to @p{(hy>>20)-1023}.
 * 12. If @p ix is greater than or equal to @p -1022:
 *     1. Set @p hx to @p{0x00100000|(0x000fffff&hx)}.
 * 13. Otherwise:
 *     1. Set @p n to @p{-1022-ix}.
 *     2. If @p n is less than or equal to @p 31:
 *        1. Set @p hx to @p{(hx<<n)|(lx>>(32-n))}.
 *        2. Shift @p lx left by @p n bits.
 *     3. Otherwise:
 *        1. Set @p hx to @p{lx<<(n-32)}.
 *        2. Set @p lx to @p 0.
 * 14. If @p iy is greater than or equal to @p -1022:
 *     1. Set @p hy to @p{0x00100000|(0x000fffff&hy)}.
 * 15. Otherwise:
 *     1. Set @p n to @p{-1022-iy}.
 *     2. If @p n is less than or equal to @p 31:
 *        1. Set @p hy to @p{(hy<<n)|(ly>>(32-n))}.
 *        2. Shift @p ly left by @p n bits.
 *     3. Otherwise:
 *        1. Set @p hy to @p{ly<<(n-32)}.
 *        2. Set @p ly to @p 0.
 * 16. Set @p n to @p{ix - iy}.
 * 17. While @p{n--} is true:
 *     1. Set @p hz to @p{hx-hy}.
 *     2. Set @p lz to @p{lx-ly}.
 *     3. If @p lx is less than @p{ly}:
 *        1. Subtract @p 1 from @p hz.
 *     4. If @p hz is less than @p 0:
 *        1. Set @p hx to @p{hx+hx+(lx>>31)}.
 *        2. Set @p lx to @p{lx+lx}.
 *     5. Otherwise:
 *        1. If @p{(hz|lz)} is equal to @p 0:
 *           1. Return @p{Zero[(uint32_t)sx>>31]}.
 *        2. Set @p hx to @p{hz+hz+(lz>>31)}.
 *        3. Set @p lx to @p{lz+lz}.
 * 18. Set @p hz to @p{hx-hy}.
 * 19. Set @p lz to @p{lx-ly}.
 * 20. If @p lx is less than @p{ly}:
 *     1. Subtract @p 1 from @p hz.
 * 21. If @p hz is greater than or equal to @p 0:
 *     1. Set @p hx to @p hz.
 *     2. Set @p lx to @p lz.
 * 22. If @p{(hx|lx)} is equal to @p 0:
 *     1. Return @p{Zero[(uint32_t)sx>>31]}.
 * 23. While @p hx is less than @p{0x00100000}:
 *     1. Set @p hx to @p{hx+hx+(lx>>31)}.
 *     2. Set @p lx to @p{lx+lx}.
 *     3. Subtract @p 1 from @p iy.
 * 24. If @p iy is greater than or equal to @p -1022:
 *     1. Set @p hx to @p{((hx-0x00100000)|((iy+1023)<<20))}.
 *     2. Use the macro @p INSERT_WORDS() with the arguments @p x, @p{hx|sx} and
 *        @p lx.
 * 25. Otherwise:
 *     1. Set @p n to @p{-1022 - iy}.
 *     2. If @p n is less than or equal to @p 20:
 *        1. Set @p lx to @p{(lx>>n)|((uint32_t)hx<<(32-n))}.
 *        2. Shift @p hx right by @p n bits.
 *     3. Otherwise, if @p n is less than or equal to @p 31:
 *        1. Set @p lx to @p{(hx<<(32-n))|(lx>>n)}.
 *        2. Set @p hx to @p sx.
 *     4. Otherwise:
 *        1. Set @p lx to @p{hx>>(n-32)}.
 *        2. Set @p hx to @p sx.
 *     5. Use the macro @p INSERT_WORDS() with the arguments @p x, @p{hx|sx} and
 *        @p lx.
 *     6. Multiply @p x by @p{one}.
 * 26. Return @p x.
 *
 * @calls
 * None.
 */
double
__ieee754_fmod(double x, double y)
{
	int32_t n,hx,hy,hz,ix,iy,sx,i;
	uint32_t lx,ly,lz;

	EXTRACT_WORDS(hx,lx,x);
	EXTRACT_WORDS(hy,ly,y);
	sx = hx&0x80000000;		/* sign of x */
	hx ^=sx;		/* |x| */
	hy &= 0x7fffffff;	/* |y| */

    /* purge off exception values */
	if((hy|ly)==0||(hx>=0x7ff00000)||	/* y=0,or x not finite */
	  ((hy|((ly|-ly)>>31))>0x7ff00000))	/* or y is NaN */
	    return (x*y)/(x*y);
	if(hx<=hy) {
	    if((hx<hy)||(lx<ly)) return x;	/* |x|<|y| return x */
	    if(lx==ly)
		return Zero[(uint32_t)sx>>31];	/* |x|=|y| return x*0*/
	}

    /* determine ix = ilogb(x) */
	if(hx<0x00100000) {	/* subnormal x */
	    if(hx==0) {
		for (ix = -1043, i=lx; i>0; i<<=1) ix -=1;
	    } else {
		for (ix = -1022,i=(hx<<11); i>0; i<<=1) ix -=1;
	    }
	} else ix = (hx>>20)-1023;

    /* determine iy = ilogb(y) */
	if(hy<0x00100000) {	/* subnormal y */
	    if(hy==0) {
		for (iy = -1043, i=ly; i>0; i<<=1) iy -=1;
	    } else {
		for (iy = -1022,i=(hy<<11); i>0; i<<=1) iy -=1;
	    }
	} else iy = (hy>>20)-1023;

    /* set up {hx,lx}, {hy,ly} and align y to x */
	if(ix >= -1022)
	    hx = 0x00100000|(0x000fffff&hx);
	else {		/* subnormal x, shift x to normal */
	    n = -1022-ix;
	    if(n<=31) {
	        hx = (hx<<n)|(lx>>(32-n));
	        lx <<= n;
	    } else {
		hx = lx<<(n-32);
		lx = 0;
	    }
	}
	if(iy >= -1022)
	    hy = 0x00100000|(0x000fffff&hy);
	else {		/* subnormal y, shift y to normal */
	    n = -1022-iy;
	    if(n<=31) {
	        hy = (hy<<n)|(ly>>(32-n));
	        ly <<= n;
	    } else {
		hy = ly<<(n-32);
		ly = 0;
	    }
	}

    /* fix point fmod */
	n = ix - iy;
	while(n--) {
	    hz=hx-hy;lz=lx-ly; if(lx<ly) hz -= 1;
	    if(hz<0){hx = hx+hx+(lx>>31); lx = lx+lx;}
	    else {
	    	if((hz|lz)==0) 		/* return sign(x)*0 */
		    return Zero[(uint32_t)sx>>31];
	    	hx = hz+hz+(lz>>31); lx = lz+lz;
	    }
	}
	hz=hx-hy;lz=lx-ly; if(lx<ly) hz -= 1;
	if(hz>=0) {hx=hz;lx=lz;}

    /* convert back to floating value and restore the sign */
	if((hx|lx)==0) 			/* return sign(x)*0 */
	    return Zero[(uint32_t)sx>>31];
	while(hx<0x00100000) {		/* normalize x */
	    hx = hx+hx+(lx>>31); lx = lx+lx;
	    iy -= 1;
	}
	if(iy>= -1022) {	/* normalize output */
	    hx = ((hx-0x00100000)|((iy+1023)<<20));
	    INSERT_WORDS(x,hx|sx,lx);
	} else {		/* subnormal output */
	    n = -1022 - iy;
	    if(n<=20) {
		lx = (lx>>n)|((uint32_t)hx<<(32-n));
		hx >>= n;
	    } else if (n<=31) {
		lx = (hx<<(32-n))|(lx>>n); hx = sx;
	    } else {
		lx = hx>>(n-32); hx = sx;
	    }
	    INSERT_WORDS(x,hx|sx,lx);
	    x *= one;		/* create necessary signal */
	}
	return x;		/* exact output */
}
