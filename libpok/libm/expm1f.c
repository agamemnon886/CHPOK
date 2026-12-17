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
 * Modified by Kirill Brazhnikov, 2026-12-17: expm1f() shifts the exponent k as
 * an unsigned number, (int32_t)((uint32_t)k<<23): it may be negative, and a
 * left shift of a negative number is undefined behaviour (the sanitizer stopped
 * there).
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_expm1f.c -- float version of s_expm1.c.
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
 * expm1f() of libpok's math library (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float huge = 1.0e+30, tiny = 1.0e-30;

static const float
one		= 1.0,
o_threshold	= 8.8721679688e+01,/* 0x42b17180 */
ln2_hi		= 6.9313812256e-01,/* 0x3f317180 */
ln2_lo		= 9.0580006145e-06,/* 0x3717f7d1 */
invln2		= 1.4426950216e+00,/* 0x3fb8aa3b */
	/* scaled coefficients related to expm1 */
Q1  =  -3.3333335072e-02, /* 0xbd088889 */
Q2  =   1.5873016091e-03, /* 0x3ad00d01 */
Q3  =  -7.9365076090e-05, /* 0xb8a670cd */
Q4  =   4.0082177293e-06, /* 0x36867e54 */
Q5  =  -2.0109921195e-07; /* 0xb457edbb */

/**
 * @funcname expm1f
 *
 * @description
 * Computes exp(x) - 1, accurate near 0, in float (C standard).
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
 * @row{Q1, const float, A constant of the algorithm}
 * @row{Q2, const float, A constant of the algorithm}
 * @row{Q3, const float, A constant of the algorithm}
 * @row{Q4, const float, A constant of the algorithm}
 * @row{Q5, const float, A constant of the algorithm}
 * @row{huge, const float, A constant of the algorithm}
 * @row{invln2, const float, A constant of the algorithm}
 * @row{ln2_hi, const float, A constant of the algorithm}
 * @row{ln2_lo, const float, A constant of the algorithm}
 * @row{o_threshold, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @row{tiny, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, float, A temporary of the computation}
 * @row{e, float, A temporary of the computation}
 * @row{hfx, float, A temporary of the computation}
 * @row{hi, float, A temporary of the computation}
 * @row{hx, uint32_t, The bits of x}
 * @row{hxs, float, A temporary of the computation}
 * @row{i, int32_t, The bits of y}
 * @row{k, int32_t, A temporary of the computation}
 * @row{lo, float, A temporary of the computation}
 * @row{r1, float, A temporary of the computation}
 * @row{t, float, A temporary of the computation}
 * @row{xsb, int32_t, A temporary of the computation}
 * @row{y, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p c to @p 0.
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 3. Set @p xsb to @p{hx&0x80000000}.
 * 4. If @p xsb is equal to @p 0:
 *    1. Set @p y to @p x.
 * 5. Otherwise:
 *    1. Set @p y to @p{-x}.
 * 6. Keep only the bits @p{0x7fffffff} of @p hx.
 * 7. If @p hx is greater than or equal to @p{0x4195b844}:
 *    1. If @p hx is greater than or equal to @p{0x42b17218}:
 *       1. If @p hx is greater than @p{0x7f800000}:
 *          1. Return @p{x+x}.
 *       2. If @p hx is equal to @p{0x7f800000}:
 *          1. Return @p x if @p xsb is equal to @p 0, otherwise @p{-1.0}.
 *       3. If @p x is greater than @p{o_threshold}:
 *          1. Return @p{huge*huge}.
 *    2. If @p xsb is not equal to @p 0:
 *       1. If @p{x+tiny} is less than @p{(float)0.0}:
 *          1. Return @p{tiny-one}.
 * 8. If @p hx is greater than @p{0x3eb17218}:
 *    1. If @p hx is less than @p{0x3F851592}:
 *       1. If @p xsb is equal to @p 0:
 *          1. Set @p hi to @p{x - ln2_hi}.
 *          2. Set @p lo to @p ln2_lo.
 *          3. Set @p k to @p 1.
 *       2. Otherwise:
 *          1. Set @p hi to @p{x + ln2_hi}.
 *          2. Set @p lo to @p{-ln2_lo}.
 *          3. Set @p k to @p -1.
 *    2. Otherwise:
 *       1. Set @p k to @p{invln2*x+((xsb==0)?(float)0.5:(float)-0.5)}.
 *       2. Set @p t to @p k.
 *       3. Set @p hi to @p{x - t*ln2_hi}.
 *       4. Set @p lo to @p{t*ln2_lo}.
 *    3. Set @p x to @p{hi - lo}.
 *    4. Set @p c to @p{(hi-x)-lo}.
 * 9. Otherwise, if @p hx is less than @p{0x33000000}:
 *    1. Set @p t to @p{huge+x}.
 *    2. Return @p{x - (t-(huge+x))}.
 * 10. Otherwise:
 *     1. Set @p k to @p 0.
 * 11. Set @p hfx to @p{(float)0.5*x}.
 * 12. Set @p hxs to @p{x*hfx}.
 * 13. Set @p r1 to @p{one+hxs*(Q1+hxs*(Q2+hxs*(Q3+hxs*(Q4+hxs*Q5))))}.
 * 14. Set @p t to @p{(float)3.0-r1*hfx}.
 * 15. Set @p e to @p{hxs*((r1-t)/((float)6.0 - x*t))}.
 * 16. If @p k is equal to @p 0:
 *     1. Return @p{x - (x*e-hxs)}.
 * 17. Otherwise:
 *     1. Set @p e to @p{(x*(e-c)-c)}.
 *     2. Subtract @p hxs from @p e.
 *     3. If @p k is equal to @p -1:
 *        1. Return @p{(float)0.5*(x-e)-(float)0.5}.
 *     4. If @p k is equal to @p 1:
 *        1. If @p x is less than @p{(float)-0.25}:
 *           1. Return @p{-(float)2.0*(e-(x+(float)0.5))}.
 *        2. Otherwise:
 *           1. Return @p{one+(float)2.0*(x-e)}.
 *     5. If @p k is less than or equal to @p -2 or @p k is greater than @p 56:
 *        1. Set @p y to @p{one-(e-x)}.
 *        2. Use the macro @p GET_FLOAT_WORD() with the arguments @p i and @p y.
 *        3. Use the macro @p SET_FLOAT_WORD() with the arguments @p y and
 *           @p{i+((int32_t)((uint32_t)k<<23))}.
 *        4. Return @p{y-one}.
 *     6. Set @p t to @p{one}.
 *     7. If @p k is less than @p 23:
 *        1. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *           @p{0x3f800000 - (0x1000000>>k)}.
 *        2. Set @p y to @p{t-(e-x)}.
 *        3. Use the macro @p GET_FLOAT_WORD() with the arguments @p i and @p y.
 *        4. Use the macro @p SET_FLOAT_WORD() with the arguments @p y and
 *           @p{i+((int32_t)((uint32_t)k<<23))}.
 *     8. Otherwise:
 *        1. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *           @p{((0x7f-k)<<23)}.
 *        2. Set @p y to @p{x-(e+t)}.
 *        3. Add @p{one} to @p y.
 *        4. Use the macro @p GET_FLOAT_WORD() with the arguments @p i and @p y.
 *        5. Use the macro @p SET_FLOAT_WORD() with the arguments @p y and
 *           @p{i+((int32_t)((uint32_t)k<<23))}.
 * 18. Return @p y.
 *
 * @calls
 * None.
 */
float
expm1f(float x)
{
	float y,hi,lo,c,t,e,hxs,hfx,r1;
	int32_t k,xsb;
	uint32_t hx;

	c = 0;
	GET_FLOAT_WORD(hx,x);
	xsb = hx&0x80000000;		/* sign bit of x */
	if(xsb==0) y=x; else y= -x;	/* y = |x| */
	hx &= 0x7fffffff;		/* high word of |x| */

    /* filter out huge and non-finite argument */
	if(hx >= 0x4195b844) {			/* if |x|>=27*ln2 */
	    if(hx >= 0x42b17218) {		/* if |x|>=88.721... */
                if(hx>0x7f800000)
		    return x+x; 	 /* NaN */
		if(hx==0x7f800000)
		    return (xsb==0)? x:-1.0;/* exp(+-inf)={inf,-1} */
	        if(x > o_threshold) return huge*huge; /* overflow */
	    }
	    if(xsb!=0) { /* x < -27*ln2, return -1.0 with inexact */
		if(x+tiny<(float)0.0)	/* raise inexact */
		return tiny-one;	/* return -1 */
	    }
	}

    /* argument reduction */
	if(hx > 0x3eb17218) {		/* if  |x| > 0.5 ln2 */
	    if(hx < 0x3F851592) {	/* and |x| < 1.5 ln2 */
		if(xsb==0)
		    {hi = x - ln2_hi; lo =  ln2_lo;  k =  1;}
		else
		    {hi = x + ln2_hi; lo = -ln2_lo;  k = -1;}
	    } else {
		k  = invln2*x+((xsb==0)?(float)0.5:(float)-0.5);
		t  = k;
		hi = x - t*ln2_hi;	/* t*ln2_hi is exact here */
		lo = t*ln2_lo;
	    }
	    x  = hi - lo;
	    c  = (hi-x)-lo;
	}
	else if(hx < 0x33000000) {  	/* when |x|<2**-25, return x */
	    t = huge+x;	/* return x with inexact flags when x!=0 */
	    return x - (t-(huge+x));
	}
	else k = 0;

    /* x is now in primary range */
	hfx = (float)0.5*x;
	hxs = x*hfx;
	r1 = one+hxs*(Q1+hxs*(Q2+hxs*(Q3+hxs*(Q4+hxs*Q5))));
	t  = (float)3.0-r1*hfx;
	e  = hxs*((r1-t)/((float)6.0 - x*t));
	if(k==0) return x - (x*e-hxs);		/* c is 0 */
	else {
	    e  = (x*(e-c)-c);
	    e -= hxs;
	    if(k== -1) return (float)0.5*(x-e)-(float)0.5;
	    if(k==1)  {
	       	if(x < (float)-0.25) return -(float)2.0*(e-(x+(float)0.5));
	       	else 	      return  one+(float)2.0*(x-e);
	    }
	    if (k <= -2 || k>56) {   /* suffice to return exp(x)-1 */
	        int32_t i;
	        y = one-(e-x);
		GET_FLOAT_WORD(i,y);
		/* add k to y's exponent */
		SET_FLOAT_WORD(y,i+((int32_t)((uint32_t)k<<23)));
	        return y-one;
	    }
	    t = one;
	    if(k<23) {
	        int32_t i;
	        SET_FLOAT_WORD(t,0x3f800000 - (0x1000000>>k)); /* t=1-2^-k */
	       	y = t-(e-x);
		GET_FLOAT_WORD(i,y);
		/* add k to y's exponent */
		SET_FLOAT_WORD(y,i+((int32_t)((uint32_t)k<<23)));
	   } else {
	        int32_t i;
		SET_FLOAT_WORD(t,((0x7f-k)<<23));	/* 2^-k */
	       	y = x-(e+t);
	       	y += one;
		GET_FLOAT_WORD(i,y);
		/* add k to y's exponent */
		SET_FLOAT_WORD(y,i+((int32_t)((uint32_t)k<<23)));
	    }
	}
	return y;
}
