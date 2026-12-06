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

/* e_logf.c -- float version of e_log.c.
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
 * @p{__ieee754_logf()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */

#include "math_private.h"

static const float
ln2_hi =   6.9313812256e-01,	/* 0x3f317180 */
ln2_lo =   9.0580006145e-06,	/* 0x3717f7d1 */
two25 =    3.355443200e+07,	/* 0x4c000000 */
Lg1 = 6.6666668653e-01,	/* 3F2AAAAB */
Lg2 = 4.0000000596e-01,	/* 3ECCCCCD */
Lg3 = 2.8571429849e-01, /* 3E924925 */
Lg4 = 2.2222198546e-01, /* 3E638E29 */
Lg5 = 1.8183572590e-01, /* 3E3A3325 */
Lg6 = 1.5313838422e-01, /* 3E1CD04F */
Lg7 = 1.4798198640e-01; /* 3E178897 */

static const float zero   =  0.0;

/**
 * @funcname __ieee754_logf
 *
 * @description
 * Computes the natural logarithm of x, in float: the IEEE 754 core of logf().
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
 * @row{Lg1, const float, A constant of the algorithm}
 * @row{Lg2, const float, A constant of the algorithm}
 * @row{Lg3, const float, A constant of the algorithm}
 * @row{Lg4, const float, A constant of the algorithm}
 * @row{Lg5, const float, A constant of the algorithm}
 * @row{Lg6, const float, A constant of the algorithm}
 * @row{Lg7, const float, A constant of the algorithm}
 * @row{ln2_hi, const float, A constant of the algorithm}
 * @row{ln2_lo, const float, A constant of the algorithm}
 * @row{two25, const float, A constant of the algorithm}
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{R, float, A temporary of the computation}
 * @row{dk, float, A temporary of the computation}
 * @row{f, float, A temporary of the computation}
 * @row{hfsq, float, A temporary of the computation}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix, int32_t, The bits of x}
 * @row{j, int32_t, A temporary of the computation}
 * @row{k, int32_t, A temporary of the computation}
 * @row{s, float, A temporary of the computation}
 * @row{t1, float, A temporary of the computation}
 * @row{t2, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 * 2. Set @p k to @p 0.
 * 3. If @p ix is less than @p{0x00800000}:
 *    1. If @p{(ix&0x7fffffff)} is equal to @p 0:
 *       1. Return @p{-two25/zero}.
 *    2. If @p ix is less than @p 0:
 *       1. Return @p{(x-x)/zero}.
 *    3. Subtract @p 25 from @p k.
 *    4. Multiply @p x by @p two25.
 *    5. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 * 4. If @p ix is greater than or equal to @p{0x7f800000}:
 *    1. Return @p{x+x}.
 * 5. Add @p{(ix>>23)-127} to @p k.
 * 6. Keep only the bits @p{0x007fffff} of @p ix.
 * 7. Set @p i to @p{(ix+(0x95f64<<3))&0x800000}.
 * 8. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *    @p{ix|(i^0x3f800000)}.
 * 9. Add @p{(i>>23)} to @p k.
 * 10. Set @p f to @p{x-(float)1.0}.
 * 11. If @p{(0x007fffff&(15+ix))} is less than @p 16:
 *     1. If @p f is equal to @p{zero}:
 *        1. If @p k is equal to @p 0:
 *           1. Return @p zero.
 *        2. Otherwise:
 *           1. Set @p dk to @p{(float)k}.
 *           2. Return @p{dk*ln2_hi+dk*ln2_lo}.
 *     2. Set @p R to @p{f*f*((float)0.5-(float)0.33333333333333333*f)}.
 *     3. If @p k is equal to @p 0:
 *        1. Return @p{f-R}.
 *     4. Otherwise:
 *        1. Set @p dk to @p{(float)k}.
 *        2. Return @p{dk*ln2_hi-((R-dk*ln2_lo)-f)}.
 * 12. Set @p s to @p{f/((float)2.0+f)}.
 * 13. Set @p dk to @p{(float)k}.
 * 14. Set @p z to @p{s*s}.
 * 15. Set @p i to @p{ix-(0x6147a<<3)}.
 * 16. Set @p w to @p{z*z}.
 * 17. Set @p j to @p{(0x6b851<<3)-ix}.
 * 18. Set @p t1 to @p{w*(Lg2+w*(Lg4+w*Lg6))}.
 * 19. Set @p t2 to @p{z*(Lg1+w*(Lg3+w*(Lg5+w*Lg7)))}.
 * 20. Set the bits @p j in @p i.
 * 21. Set @p R to @p{t2+t1}.
 * 22. If @p i is greater than @p 0:
 *     1. Set @p hfsq to @p{(float)0.5*f*f}.
 *     2. If @p k is equal to @p 0:
 *        1. Return @p{f-(hfsq-s*(hfsq+R))}.
 *     3. Otherwise:
 *        1. Return @p{dk*ln2_hi-((hfsq-(s*(hfsq+R)+dk*ln2_lo))-f)}.
 * 23. Otherwise:
 *     1. If @p k is equal to @p 0:
 *        1. Return @p{f-s*(f-R)}.
 *     2. Otherwise:
 *        1. Return @p{dk*ln2_hi-((s*(f-R)-dk*ln2_lo)-f)}.
 *
 * @calls
 * None.
 */
float
__ieee754_logf(float x)
{
	float hfsq,f,s,z,R,w,t1,t2,dk;
	int32_t k,ix,i,j;

	GET_FLOAT_WORD(ix,x);

	k=0;
	if (ix < 0x00800000) {			/* x < 2**-126  */
	    if ((ix&0x7fffffff)==0)
		return -two25/zero;		/* log(+-0)=-inf */
	    if (ix<0) return (x-x)/zero;	/* log(-#) = NaN */
	    k -= 25; x *= two25; /* subnormal number, scale up x */
	    GET_FLOAT_WORD(ix,x);
	}
	if (ix >= 0x7f800000) return x+x;
	k += (ix>>23)-127;
	ix &= 0x007fffff;
	i = (ix+(0x95f64<<3))&0x800000;
	SET_FLOAT_WORD(x,ix|(i^0x3f800000));	/* normalize x or x/2 */
	k += (i>>23);
	f = x-(float)1.0;
	if((0x007fffff&(15+ix))<16) {	/* |f| < 2**-20 */
	    if(f==zero) { if(k==0) return zero;  else {dk=(float)k;
				   return dk*ln2_hi+dk*ln2_lo;}
	    }
	    R = f*f*((float)0.5-(float)0.33333333333333333*f);
	    if(k==0) return f-R; else {dk=(float)k;
	    	     return dk*ln2_hi-((R-dk*ln2_lo)-f);}
	}
 	s = f/((float)2.0+f);
	dk = (float)k;
	z = s*s;
	i = ix-(0x6147a<<3);
	w = z*z;
	j = (0x6b851<<3)-ix;
	t1= w*(Lg2+w*(Lg4+w*Lg6));
	t2= z*(Lg1+w*(Lg3+w*(Lg5+w*Lg7)));
	i |= j;
	R = t2+t1;
	if(i>0) {
	    hfsq=(float)0.5*f*f;
	    if(k==0) return f-(hfsq-s*(hfsq+R)); else
		     return dk*ln2_hi-((hfsq-(s*(hfsq+R)+dk*ln2_lo))-f);
	} else {
	    if(k==0) return f-s*(f-R); else
		     return dk*ln2_hi-((s*(f-R)-dk*ln2_lo)-f);
	}
}
