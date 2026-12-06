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

/* @(#)e_log.c 5.1 93/09/24 */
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
 * @p{__ieee754_log()} of libpok's math library (fdlibm, from Sun Microsystems).
 */
/* __ieee754_log(x)
 * Return the logrithm of x
 *
 * Method :
 *   1. Argument Reduction: find k and f such that
 *			x = 2^k * (1+f),
 *	   where  sqrt(2)/2 < 1+f < sqrt(2) .
 *
 *   2. Approximation of log(1+f).
 *	Let s = f/(2+f) ; based on log(1+f) = log(1+s) - log(1-s)
 *		 = 2s + 2/3 s**3 + 2/5 s**5 + .....,
 *	     	 = 2s + s*R
 *      We use a special Reme algorithm on [0,0.1716] to generate
 * 	a polynomial of degree 14 to approximate R The maximum error
 *	of this polynomial approximation is bounded by 2**-58.45. In
 *	other words,
 *		        2      4      6      8      10      12      14
 *	    R(z) ~ Lg1*s +Lg2*s +Lg3*s +Lg4*s +Lg5*s  +Lg6*s  +Lg7*s
 *  	(the values of Lg1 to Lg7 are listed in the program)
 *	and
 *	    |      2          14          |     -58.45
 *	    | Lg1*s +...+Lg7*s    -  R(z) | <= 2
 *	    |                             |
 *	Note that 2s = f - s*f = f - hfsq + s*hfsq, where hfsq = f*f/2.
 *	In order to guarantee error in log below 1ulp, we compute log
 *	by
 *		log(1+f) = f - s*(f - R)	(if f is not too large)
 *		log(1+f) = f - (hfsq - s*(hfsq+R)).	(better accuracy)
 *
 *	3. Finally,  log(x) = k*ln2 + log(1+f).
 *			    = k*ln2_hi+(f-(hfsq-(s*(hfsq+R)+k*ln2_lo)))
 *	   Here ln2 is split into two floating point number:
 *			ln2_hi + ln2_lo,
 *	   where n*ln2_hi is always exact for |n| < 2000.
 *
 * Special cases:
 *	log(x) is NaN with signal if x < 0 (including -INF) ;
 *	log(+INF) is +INF; log(0) is -INF with signal;
 *	log(NaN) is that NaN with no signal.
 *
 * Accuracy:
 *	according to an error analysis, the error is always less than
 *	1 ulp (unit in the last place).
 *
 * Constants:
 * The hexadecimal values are the intended ones for the following
 * constants. The decimal values may be used, provided that the
 * compiler will convert from decimal to binary accurately enough
 * to produce the hexadecimal values shown.
 */

#include "math_private.h"

static const double
ln2_hi  =  6.93147180369123816490e-01,	/* 3fe62e42 fee00000 */
ln2_lo  =  1.90821492927058770002e-10,	/* 3dea39ef 35793c76 */
two54   =  1.80143985094819840000e+16,  /* 43500000 00000000 */
Lg1 = 6.666666666666735130e-01,  /* 3FE55555 55555593 */
Lg2 = 3.999999999940941908e-01,  /* 3FD99999 9997FA04 */
Lg3 = 2.857142874366239149e-01,  /* 3FD24924 94229359 */
Lg4 = 2.222219843214978396e-01,  /* 3FCC71C5 1D8E78AF */
Lg5 = 1.818357216161805012e-01,  /* 3FC74664 96CB03DE */
Lg6 = 1.531383769920937332e-01,  /* 3FC39A09 D078C69F */
Lg7 = 1.479819860511658591e-01;  /* 3FC2F112 DF3E5244 */

static const double zero   =  0.0;

/**
 * @funcname __ieee754_log
 *
 * @description
 * Computes the natural logarithm of x: the IEEE 754 core of log().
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
 * @row{Lg1, const double, A constant of the algorithm}
 * @row{Lg2, const double, A constant of the algorithm}
 * @row{Lg3, const double, A constant of the algorithm}
 * @row{Lg4, const double, A constant of the algorithm}
 * @row{Lg5, const double, A constant of the algorithm}
 * @row{Lg6, const double, A constant of the algorithm}
 * @row{Lg7, const double, A constant of the algorithm}
 * @row{ln2_hi, const double, A constant of the algorithm}
 * @row{ln2_lo, const double, A constant of the algorithm}
 * @row{two54, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{R, double, A temporary of the computation}
 * @row{dk, double, A temporary of the computation}
 * @row{f, double, A temporary of the computation}
 * @row{hfsq, double, A temporary of the computation}
 * @row{hx, int32_t, The high word of x}
 * @row{i, int32_t, A temporary of the computation}
 * @row{j, int32_t, A temporary of the computation}
 * @row{k, int32_t, A temporary of the computation}
 * @row{lx, uint32_t, The low word of x}
 * @row{s, double, A temporary of the computation}
 * @row{t1, double, A temporary of the computation}
 * @row{t2, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 * 2. Set @p k to @p 0.
 * 3. If @p hx is less than @p{0x00100000}:
 *    1. If @p{((hx&0x7fffffff)|lx)} is equal to @p 0:
 *       1. Return @p{-two54/zero}.
 *    2. If @p hx is less than @p 0:
 *       1. Return @p{(x-x)/zero}.
 *    3. Subtract @p 54 from @p k.
 *    4. Multiply @p x by @p two54.
 *    5. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 * 4. If @p hx is greater than or equal to @p{0x7ff00000}:
 *    1. Return @p{x+x}.
 * 5. Add @p{(hx>>20)-1023} to @p k.
 * 6. Keep only the bits @p{0x000fffff} of @p hx.
 * 7. Set @p i to @p{(hx+0x95f64)&0x100000}.
 * 8. Use the macro @p SET_HIGH_WORD() with the arguments @p x and
 *    @p{hx|(i^0x3ff00000)}.
 * 9. Add @p{(i>>20)} to @p k.
 * 10. Set @p f to @p{x-1.0}.
 * 11. If @p{(0x000fffff&(2+hx))} is less than @p 3:
 *     1. If @p f is equal to @p{zero}:
 *        1. If @p k is equal to @p 0:
 *           1. Return @p zero.
 *        2. Otherwise:
 *           1. Set @p dk to @p{(double)k}.
 *           2. Return @p{dk*ln2_hi+dk*ln2_lo}.
 *     2. Set @p R to @p{f*f*(0.5-0.33333333333333333*f)}.
 *     3. If @p k is equal to @p 0:
 *        1. Return @p{f-R}.
 *     4. Otherwise:
 *        1. Set @p dk to @p{(double)k}.
 *        2. Return @p{dk*ln2_hi-((R-dk*ln2_lo)-f)}.
 * 12. Set @p s to @p{f/(2.0+f)}.
 * 13. Set @p dk to @p{(double)k}.
 * 14. Set @p z to @p{s*s}.
 * 15. Set @p i to @p{hx-0x6147a}.
 * 16. Set @p w to @p{z*z}.
 * 17. Set @p j to @p{0x6b851-hx}.
 * 18. Set @p t1 to @p{w*(Lg2+w*(Lg4+w*Lg6))}.
 * 19. Set @p t2 to @p{z*(Lg1+w*(Lg3+w*(Lg5+w*Lg7)))}.
 * 20. Set the bits @p j in @p i.
 * 21. Set @p R to @p{t2+t1}.
 * 22. If @p i is greater than @p 0:
 *     1. Set @p hfsq to @p{0.5*f*f}.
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
double
__ieee754_log(double x)
{
	double hfsq,f,s,z,R,w,t1,t2,dk;
	int32_t k,hx,i,j;
	uint32_t lx;

	EXTRACT_WORDS(hx,lx,x);

	k=0;
	if (hx < 0x00100000) {			/* x < 2**-1022  */
	    if (((hx&0x7fffffff)|lx)==0)
		return -two54/zero;		/* log(+-0)=-inf */
	    if (hx<0) return (x-x)/zero;	/* log(-#) = NaN */
	    k -= 54; x *= two54; /* subnormal number, scale up x */
	    GET_HIGH_WORD(hx,x);
	}
	if (hx >= 0x7ff00000) return x+x;
	k += (hx>>20)-1023;
	hx &= 0x000fffff;
	i = (hx+0x95f64)&0x100000;
	SET_HIGH_WORD(x,hx|(i^0x3ff00000));	/* normalize x or x/2 */
	k += (i>>20);
	f = x-1.0;
	if((0x000fffff&(2+hx))<3) {	/* |f| < 2**-20 */
	    if(f==zero) { if(k==0) return zero;  else {dk=(double)k;
				   return dk*ln2_hi+dk*ln2_lo;}
	    }
	    R = f*f*(0.5-0.33333333333333333*f);
	    if(k==0) return f-R; else {dk=(double)k;
	    	     return dk*ln2_hi-((R-dk*ln2_lo)-f);}
	}
 	s = f/(2.0+f);
	dk = (double)k;
	z = s*s;
	i = hx-0x6147a;
	w = z*z;
	j = 0x6b851-hx;
	t1= w*(Lg2+w*(Lg4+w*Lg6));
	t2= z*(Lg1+w*(Lg3+w*(Lg5+w*Lg7)));
	i |= j;
	R = t2+t1;
	if(i>0) {
	    hfsq=0.5*f*f;
	    if(k==0) return f-(hfsq-s*(hfsq+R)); else
		     return dk*ln2_hi-((hfsq-(s*(hfsq+R)+dk*ln2_lo))-f);
	} else {
	    if(k==0) return f-s*(f-R); else
		     return dk*ln2_hi-((s*(f-R)-dk*ln2_lo)-f);
	}
}
