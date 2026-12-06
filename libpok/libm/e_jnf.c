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

/* e_jnf.c -- float version of e_jn.c.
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
 * @p{__ieee754_jnf()} and @p{__ieee754_ynf()} of libpok's math library (fdlibm,
 * from Sun Microsystems).
 */

#include "math_private.h"
#include <math.h>

static const float
#if 0
invsqrtpi=  5.6418961287e-01, /* 0x3f106ebb */
#endif
two   =  2.0000000000e+00, /* 0x40000000 */
one   =  1.0000000000e+00; /* 0x3F800000 */

static const float zero  =  0.0000000000e+00;

/**
 * @funcname __ieee754_jnf
 *
 * @description
 * Computes the Bessel function of the first kind of order n of x, in float: the
 * IEEE 754 core of jnf().
 *
 * @params
 * @table
 * @row{n, int, [in] The order.}
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{one, const float, A constant of the algorithm}
 * @row{two, const float, A constant of the algorithm}
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{a, float, A temporary of the computation}
 * @row{b, float, A temporary of the computation}
 * @row{di, float, A temporary of the computation}
 * @row{h, float, A temporary of the computation}
 * @row{hx, int32_t, The bits of x}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix, int32_t, A temporary of the computation}
 * @row{k, int32_t, A temporary of the computation}
 * @row{m, int32_t, A temporary of the computation}
 * @row{q0, float, A temporary of the computation}
 * @row{q1, float, A temporary of the computation}
 * @row{sgn, int32_t, A temporary of the computation}
 * @row{t, float, A temporary of the computation}
 * @row{temp, float, A temporary of the computation}
 * @row{tmp, float, A temporary of the computation}
 * @row{v, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 2. Set @p ix to @p{0x7fffffff&hx}.
 * 3. If @p ix is greater than @p{0x7f800000}:
 *    1. Return @p{x+x}.
 * 4. If @p n is less than @p 0:
 *    1. Set @p n to @p{-n}.
 *    2. Set @p x to @p{-x}.
 *    3. Toggle the bits @p{0x80000000} in @p hx.
 * 5. If @p n is equal to @p 0:
 *    1. Return @p{(__ieee754_j0f(x))}.
 * 6. If @p n is equal to @p 1:
 *    1. Return @p{(__ieee754_j1f(x))}.
 * 7. Set @p sgn to @p{(n&1)&(hx>>31)}.
 * 8. Call @p fabsf() with the argument @p x, and store the result in @p x.
 * 9. If @p ix is equal to @p 0 or @p ix is greater than or equal to
 *    @p{0x7f800000}:
 *    1. Set @p b to @p zero.
 * 10. Otherwise, if @p{(float)n} is less than or equal to @p{x}:
 *     1. Call @p{__ieee754_j0f()} with the argument @p x, and store the result
 *        in @p a.
 *     2. Call @p{__ieee754_j1f()} with the argument @p x, and store the result
 *        in @p b.
 *     3. Set @p i to @p 1; then while @p i is less than @p n, repeat (after
 *        each pass: increment @p i):
 *        1. Set @p temp to @p b.
 *        2. Set @p b to @p{b*((float)(i+i)/x) - a}.
 *        3. Set @p a to @p temp.
 * 11. Otherwise:
 *     1. If @p ix is less than @p{0x30800000}:
 *        1. If @p n is greater than @p 33:
 *           1. Set @p b to @p zero.
 *        2. Otherwise:
 *           1. Set @p temp to @p{x*(float)0.5}.
 *           2. Set @p b to @p temp.
 *           3. Set @p a to @p{one}. Set @p i to @p 2; then while @p i is less
 *              than or equal to @p n, repeat (after each pass: increment @p i):
 *              1. Multiply @p a by @p{(float)i}.
 *              2. Multiply @p b by @p temp.
 *           4. Set @p b to @p{b/a}.
 *     2. Otherwise:
 *        1. Set @p w to @p{(n+n)/(float)x}.
 *        2. Set @p h to @p{(float)2.0/(float)x}.
 *        3. Set @p q0 to @p w.
 *        4. Set @p z to @p{w+h}.
 *        5. Set @p q1 to @p{w*z - (float)1.0}.
 *        6. Set @p k to @p 1.
 *        7. While @p q1 is less than @p{(float)1.0e9}:
 *           1. Add @p 1 to @p k.
 *           2. Add @p h to @p z.
 *           3. Set @p tmp to @p{z*q1 - q0}.
 *           4. Set @p q0 to @p q1.
 *           5. Set @p q1 to @p tmp.
 *        8. Set @p m to @p{n+n}.
 *        9. Set @p t to @p zero. Set @p i to @p{2*(n+k)}; then while @p i is
 *           greater than or equal to @p m, repeat (after each pass: subtract
 *           @p 2 from @p i):
 *           1. Set @p t to @p{one/(i/x-t)}.
 *        10. Set @p a to @p t.
 *        11. Set @p b to @p{one}.
 *        12. Set @p tmp to @p n.
 *        13. Set @p v to @p{two/x}.
 *        14. Set @p tmp to @p{tmp*__ieee754_logf(fabsf(v*tmp))}.
 *        15. If @p tmp is less than @p{(float)8.8721679688e+01}:
 *            1. Set @p i to @p{n-1}. Set @p di to @p{(float)(i+i)}; then while
 *               @p i is greater than @p 0, repeat (after each pass: decrement
 *               @p i):
 *               1. Set @p temp to @p b.
 *               2. Multiply @p b by @p di.
 *               3. Set @p b to @p{b/x - a}.
 *               4. Set @p a to @p temp.
 *               5. Subtract @p two from @p di.
 *        16. Otherwise:
 *            1. Set @p i to @p{n-1}. Set @p di to @p{(float)(i+i)}; then while
 *               @p i is greater than @p 0, repeat (after each pass: decrement
 *               @p i):
 *               1. Set @p temp to @p b.
 *               2. Multiply @p b by @p di.
 *               3. Set @p b to @p{b/x - a}.
 *               4. Set @p a to @p temp.
 *               5. Subtract @p two from @p di.
 *               6. If @p b is greater than @p{(float)1e10}:
 *                  1. Divide @p a by @p b.
 *                  2. Divide @p t by @p b.
 *                  3. Set @p b to @p{one}.
 *        17. Set @p b to @p{(t*__ieee754_j0f(x)/b)}.
 * 12. If @p sgn is equal to @p 1:
 *     1. Return @p{-b}.
 * 13. Otherwise:
 *     1. Return @p b.
 *
 * @calls
 * - @p{__ieee754_j0f()}
 * - @p{__ieee754_j1f()}
 * - fabsf()
 * - @p{__ieee754_logf()}
 */
float
__ieee754_jnf(int n, float x)
{
	int32_t i,hx,ix, sgn;
	float a, b, temp, di;
	float z, w;

    /* J(-n,x) = (-1)^n * J(n, x), J(n, -x) = (-1)^n * J(n, x)
     * Thus, J(-n,x) = J(n,-x)
     */
	GET_FLOAT_WORD(hx,x);
	ix = 0x7fffffff&hx;
    /* if J(n,NaN) is NaN */
	if(ix>0x7f800000) return x+x;
	if(n<0){
		n = -n;
		x = -x;
		hx ^= 0x80000000;
	}
	if(n==0) return(__ieee754_j0f(x));
	if(n==1) return(__ieee754_j1f(x));
	sgn = (n&1)&(hx>>31);	/* even n -- 0, odd n -- sign(x) */
	x = fabsf(x);
	if(ix==0||ix>=0x7f800000) 	/* if x is 0 or inf */
	    b = zero;
	else if((float)n<=x) {
		/* Safe to use J(n+1,x)=2n/x *J(n,x)-J(n-1,x) */
	    a = __ieee754_j0f(x);
	    b = __ieee754_j1f(x);
	    for(i=1;i<n;i++){
		temp = b;
		b = b*((float)(i+i)/x) - a; /* avoid underflow */
		a = temp;
	    }
	} else {
	    if(ix<0x30800000) {	/* x < 2**-29 */
    /* x is tiny, return the first Taylor expansion of J(n,x)
     * J(n,x) = 1/n!*(x/2)^n  - ...
     */
		if(n>33)	/* underflow */
		    b = zero;
		else {
		    temp = x*(float)0.5; b = temp;
		    for (a=one,i=2;i<=n;i++) {
			a *= (float)i;		/* a = n! */
			b *= temp;		/* b = (x/2)^n */
		    }
		    b = b/a;
		}
	    } else {
		/* use backward recurrence */
		/* 			x      x^2      x^2
		 *  J(n,x)/J(n-1,x) =  ----   ------   ------   .....
		 *			2n  - 2(n+1) - 2(n+2)
		 *
		 * 			1      1        1
		 *  (for large x)   =  ----  ------   ------   .....
		 *			2n   2(n+1)   2(n+2)
		 *			-- - ------ - ------ -
		 *			 x     x         x
		 *
		 * Let w = 2n/x and h=2/x, then the above quotient
		 * is equal to the continued fraction:
		 *		    1
		 *	= -----------------------
		 *		       1
		 *	   w - -----------------
		 *			  1
		 * 	        w+h - ---------
		 *		       w+2h - ...
		 *
		 * To determine how many terms needed, let
		 * Q(0) = w, Q(1) = w(w+h) - 1,
		 * Q(k) = (w+k*h)*Q(k-1) - Q(k-2),
		 * When Q(k) > 1e4	good for single
		 * When Q(k) > 1e9	good for double
		 * When Q(k) > 1e17	good for quadruple
		 */
	    /* determine k */
		float t,v;
		float q0,q1,h,tmp; int32_t k,m;
		w  = (n+n)/(float)x; h = (float)2.0/(float)x;
		q0 = w;  z = w+h; q1 = w*z - (float)1.0; k=1;
		while(q1<(float)1.0e9) {
			k += 1; z += h;
			tmp = z*q1 - q0;
			q0 = q1;
			q1 = tmp;
		}
		m = n+n;
		for(t=zero, i = 2*(n+k); i>=m; i -= 2) t = one/(i/x-t);
		a = t;
		b = one;
		/*  estimate log((2/x)^n*n!) = n*log(2/x)+n*ln(n)
		 *  Hence, if n*(log(2n/x)) > ...
		 *  single 8.8722839355e+01
		 *  double 7.09782712893383973096e+02
		 *  long double 1.1356523406294143949491931077970765006170e+04
		 *  then recurrent value may overflow and the result is
		 *  likely underflow to zero
		 */
		tmp = n;
		v = two/x;
		tmp = tmp*__ieee754_logf(fabsf(v*tmp));
		if(tmp<(float)8.8721679688e+01) {
	    	    for(i=n-1,di=(float)(i+i);i>0;i--){
		        temp = b;
			b *= di;
			b  = b/x - a;
		        a = temp;
			di -= two;
	     	    }
		} else {
	    	    for(i=n-1,di=(float)(i+i);i>0;i--){
		        temp = b;
			b *= di;
			b  = b/x - a;
		        a = temp;
			di -= two;
		    /* scale b to avoid spurious overflow */
			if(b>(float)1e10) {
			    a /= b;
			    t /= b;
			    b  = one;
			}
	     	    }
		}
	    	b = (t*__ieee754_j0f(x)/b);
	    }
	}
	if(sgn==1) return -b; else return b;
}

/**
 * @funcname __ieee754_ynf
 *
 * @description
 * Computes the Bessel function of the second kind of order n of x, in float:
 * the IEEE 754 core of ynf().
 *
 * @params
 * @table
 * @row{n, int, [in] The order.}
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{one, const float, A constant of the algorithm}
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{a, float, A temporary of the computation}
 * @row{b, float, A temporary of the computation}
 * @row{hx, int32_t, The bits of x}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ib, int32_t, The bits of b}
 * @row{ix, int32_t, A temporary of the computation}
 * @row{sign, int32_t, A temporary of the computation}
 * @row{temp, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 2. Set @p ix to @p{0x7fffffff&hx}.
 * 3. If @p ix is greater than @p{0x7f800000}:
 *    1. Return @p{x+x}.
 * 4. If @p ix is equal to @p 0:
 *    1. Return @p{-one/zero}.
 * 5. If @p hx is less than @p 0:
 *    1. Return @p{zero/zero}.
 * 6. Set @p sign to @p 1.
 * 7. If @p n is less than @p 0:
 *    1. Set @p n to @p{-n}.
 *    2. Set @p sign to @p{1 - ((n&1)<<1)}.
 * 8. If @p n is equal to @p 0:
 *    1. Return @p{(__ieee754_y0f(x))}.
 * 9. If @p n is equal to @p 1:
 *    1. Return @p{(sign*__ieee754_y1f(x))}.
 * 10. If @p ix is equal to @p{0x7f800000}:
 *     1. Return @p zero.
 * 11. Call @p{__ieee754_y0f()} with the argument @p x, and store the result in
 *     @p a.
 * 12. Call @p{__ieee754_y1f()} with the argument @p x, and store the result in
 *     @p b.
 * 13. Use the macro @p GET_FLOAT_WORD() with the arguments @p ib and @p b.
 * 14. Set @p i to @p 1; then while @p i is less than @p n and @p{(uint32_t)ib}
 *     is not equal to @p{0xff800000}, repeat (after each pass: increment @p i):
 *     1. Set @p temp to @p b.
 *     2. Set @p b to @p{((float)(i+i)/x)*b - a}.
 *     3. Use the macro @p GET_FLOAT_WORD() with the arguments @p ib and @p b.
 *     4. Set @p a to @p temp.
 * 15. If @p sign is greater than @p 0:
 *     1. Return @p b.
 * 16. Otherwise:
 *     1. Return @p{-b}.
 *
 * @calls
 * - @p{__ieee754_y0f()}
 * - @p{__ieee754_y1f()}
 */
float
__ieee754_ynf(int n, float x)
{
	int32_t i,hx,ix,ib;
	int32_t sign;
	float a, b, temp;

	GET_FLOAT_WORD(hx,x);
	ix = 0x7fffffff&hx;
    /* if Y(n,NaN) is NaN */
	if(ix>0x7f800000) return x+x;
	if(ix==0) return -one/zero;
	if(hx<0) return zero/zero;
	sign = 1;
	if(n<0){
		n = -n;
		sign = 1 - ((n&1)<<1);
	}
	if(n==0) return(__ieee754_y0f(x));
	if(n==1) return(sign*__ieee754_y1f(x));
	if(ix==0x7f800000) return zero;

	a = __ieee754_y0f(x);
	b = __ieee754_y1f(x);
	/* quit if b is -inf */
	GET_FLOAT_WORD(ib,b);
	for(i=1;i<n&&(uint32_t)ib!=0xff800000;i++){
	    temp = b;
	    b = ((float)(i+i)/x)*b - a;
	    GET_FLOAT_WORD(ib,b);
	    a = temp;
	}
	if(sign>0) return b; else return -b;
}
