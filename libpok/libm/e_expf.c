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
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_expf() shifts the
 * exponent k as an unsigned number, (int32_t)((uint32_t)k<<23): it may be
 * negative, and a left shift of a negative number is undefined behaviour (the
 * sanitizer stopped there).
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_expf.c -- float version of e_exp.c.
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
 * @p{__ieee754_expf()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */

#include "math_private.h"

static const float huge = 1.0e+30;

static const float
one	= 1.0,
halF[2]	= {0.5,-0.5,},
twom100 = 7.8886090522e-31,      /* 2**-100=0x0d800000 */
o_threshold=  8.8721679688e+01,  /* 0x42b17180 */
u_threshold= -1.0397208405e+02,  /* 0xc2cff1b5 */
ln2HI[2]   ={ 6.9313812256e-01,		/* 0x3f317180 */
	     -6.9313812256e-01,},	/* 0xbf317180 */
ln2LO[2]   ={ 9.0580006145e-06,  	/* 0x3717f7d1 */
	     -9.0580006145e-06,},	/* 0xb717f7d1 */
invln2 =  1.4426950216e+00, 		/* 0x3fb8aa3b */
P1   =  1.6666667163e-01, /* 0x3e2aaaab */
P2   = -2.7777778450e-03, /* 0xbb360b61 */
P3   =  6.6137559770e-05, /* 0x388ab355 */
P4   = -1.6533901999e-06, /* 0xb5ddea0e */
P5   =  4.1381369442e-08; /* 0x3331bb4c */

/**
 * @funcname __ieee754_expf
 *
 * @description
 * Computes e raised to the power x, in float: the IEEE 754 core of expf().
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
 * @row{P1, const float, A constant of the algorithm}
 * @row{P2, const float, A constant of the algorithm}
 * @row{P3, const float, A constant of the algorithm}
 * @row{P4, const float, A constant of the algorithm}
 * @row{P5, const float, A constant of the algorithm}
 * @row{halF, const float[2], A constant of the algorithm}
 * @row{huge, const float, A constant of the algorithm}
 * @row{invln2, const float, A constant of the algorithm}
 * @row{ln2HI, const float[2], A constant of the algorithm}
 * @row{ln2LO, const float[2], A constant of the algorithm}
 * @row{o_threshold, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @row{twom100, const float, A constant of the algorithm}
 * @row{u_threshold, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, float, A temporary of the computation}
 * @row{hi, float, A temporary of the computation}
 * @row{hx, uint32_t, The bits of x}
 * @row{hy, uint32_t, The bits of y}
 * @row{k, int32_t, A temporary of the computation}
 * @row{lo, float, A temporary of the computation}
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
 * 1. Set @p hi to @p{lo = 0}.
 * 2. Set @p k to @p 0.
 * 3. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 4. Set @p xsb to @p{(hx>>31)&1}.
 * 5. Keep only the bits @p{0x7fffffff} of @p hx.
 * 6. If @p hx is greater than or equal to @p{0x42b17218}:
 *    1. If @p hx is greater than @p{0x7f800000}:
 *       1. Return @p{x+x}.
 *    2. If @p hx is equal to @p{0x7f800000}:
 *       1. Return @p x if @p xsb is equal to @p 0, otherwise @p{0.0}.
 *    3. If @p x is greater than @p{o_threshold}:
 *       1. Return @p{huge*huge}.
 *    4. If @p x is less than @p{u_threshold}:
 *       1. Return @p{twom100*twom100}.
 * 7. If @p hx is greater than @p{0x3eb17218}:
 *    1. If @p hx is less than @p{0x3F851592}:
 *       1. Set @p hi to @p{x-ln2HI[xsb]}.
 *       2. Set @p lo to @p{ln2LO[xsb]}.
 *       3. Set @p k to @p{1-xsb-xsb}.
 *    2. Otherwise:
 *       1. Set @p k to @p{invln2*x+halF[xsb]}.
 *       2. Set @p t to @p k.
 *       3. Set @p hi to @p{x - t*ln2HI[0]}.
 *       4. Set @p lo to @p{t*ln2LO[0]}.
 *    3. Set @p x to @p{hi - lo}.
 * 8. Otherwise, if @p hx is less than @p{0x31800000}:
 *    1. If @p{huge+x} is greater than @p{one}:
 *       1. Return @p{one+x}.
 * 9. Otherwise:
 *    1. Set @p k to @p 0.
 * 10. Set @p t to @p{x*x}.
 * 11. Set @p c to @p{x - t*(P1+t*(P2+t*(P3+t*(P4+t*P5))))}.
 * 12. If @p k is equal to @p 0:
 *     1. Return @p{one-((x*c)/(c-(float)2.0)-x)}.
 * 13. Otherwise:
 *     1. Set @p y to @p{one-((lo-(x*c)/((float)2.0-c))-hi)}.
 * 14. If @p k is greater than or equal to @p -125:
 *     1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hy and @p y.
 *     2. Use the macro @p SET_FLOAT_WORD() with the arguments @p y and
 *        @p{hy+((int32_t)((uint32_t)k<<23))}.
 *     3. Return @p y.
 * 15. Otherwise:
 *     1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hy and @p y.
 *     2. Use the macro @p SET_FLOAT_WORD() with the arguments @p y and
 *        @p{hy+((k+100)<<23)}.
 *     3. Return @p{y*twom100}.
 *
 * @calls
 * None.
 */
float
__ieee754_expf(float x)	/* default IEEE double exp */
{
	float y,hi,lo,c,t;
	int32_t k,xsb;
	uint32_t hx;

	hi = lo = 0;
	k = 0;
	GET_FLOAT_WORD(hx,x);
	xsb = (hx>>31)&1;		/* sign bit of x */
	hx &= 0x7fffffff;		/* high word of |x| */

    /* filter out non-finite argument */
	if(hx >= 0x42b17218) {			/* if |x|>=88.721... */
	    if(hx>0x7f800000)
		 return x+x;	 		/* NaN */
            if(hx==0x7f800000)
		return (xsb==0)? x:0.0;		/* exp(+-inf)={inf,0} */
	    if(x > o_threshold) return huge*huge; /* overflow */
	    if(x < u_threshold) return twom100*twom100; /* underflow */
	}

    /* argument reduction */
	if(hx > 0x3eb17218) {		/* if  |x| > 0.5 ln2 */
	    if(hx < 0x3F851592) {	/* and |x| < 1.5 ln2 */
		hi = x-ln2HI[xsb]; lo=ln2LO[xsb]; k = 1-xsb-xsb;
	    } else {
		k  = invln2*x+halF[xsb];
		t  = k;
		hi = x - t*ln2HI[0];	/* t*ln2HI is exact here */
		lo = t*ln2LO[0];
	    }
	    x  = hi - lo;
	}
	else if(hx < 0x31800000)  {	/* when |x|<2**-28 */
	    if(huge+x>one) return one+x;/* trigger inexact */
	}
	else k = 0;

    /* x is now in primary range */
	t  = x*x;
	c  = x - t*(P1+t*(P2+t*(P3+t*(P4+t*P5))));
	if(k==0) 	return one-((x*c)/(c-(float)2.0)-x);
	else 		y = one-((lo-(x*c)/((float)2.0-c))-hi);
	if(k >= -125) {
	    uint32_t hy;
	    GET_FLOAT_WORD(hy,y);
	    /* add k to y's exponent */
	    SET_FLOAT_WORD(y,hy+((int32_t)((uint32_t)k<<23)));
	    return y;
	} else {
	    uint32_t hy;
	    GET_FLOAT_WORD(hy,y);
	    SET_FLOAT_WORD(y,hy+((k+100)<<23));	/* add k to y's exponent */
	    return y*twom100;
	}
}
