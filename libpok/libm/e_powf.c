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
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_powf() shifts the
 * exponent n as an unsigned number, (int32_t)((uint32_t)n<<23): it may be
 * negative, and a left shift of a negative number is undefined behaviour (the
 * sanitizer stopped there).
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_powf.c -- float version of e_pow.c.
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
 * @p{__ieee754_powf()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float huge = 1.0e+30, tiny = 1.0e-30;

static const float
bp[] = {1.0, 1.5,},
dp_h[] = { 0.0, 5.84960938e-01,}, /* 0x3f15c000 */
dp_l[] = { 0.0, 1.56322085e-06,}, /* 0x35d1cfdc */
zero    =  0.0,
one	=  1.0,
two	=  2.0,
two24	=  16777216.0,	/* 0x4b800000 */
	/* poly coefs for (3/2)*(log(x)-2s-2/3*s**3 */
L1  =  6.0000002384e-01, /* 0x3f19999a */
L2  =  4.2857143283e-01, /* 0x3edb6db7 */
L3  =  3.3333334327e-01, /* 0x3eaaaaab */
L4  =  2.7272811532e-01, /* 0x3e8ba305 */
L5  =  2.3066075146e-01, /* 0x3e6c3255 */
L6  =  2.0697501302e-01, /* 0x3e53f142 */
P1   =  1.6666667163e-01, /* 0x3e2aaaab */
P2   = -2.7777778450e-03, /* 0xbb360b61 */
P3   =  6.6137559770e-05, /* 0x388ab355 */
P4   = -1.6533901999e-06, /* 0xb5ddea0e */
P5   =  4.1381369442e-08, /* 0x3331bb4c */
lg2  =  6.9314718246e-01, /* 0x3f317218 */
lg2_h  =  6.93145752e-01, /* 0x3f317200 */
lg2_l  =  1.42860654e-06, /* 0x35bfbe8c */
ovt =  4.2995665694e-08, /* -(128-log2(ovfl+.5ulp)) */
cp    =  9.6179670095e-01, /* 0x3f76384f =2/(3ln2) */
cp_h  =  9.6179199219e-01, /* 0x3f763800 =head of cp */
cp_l  =  4.7017383622e-06, /* 0x369dc3a0 =tail of cp_h */
ivln2    =  1.4426950216e+00, /* 0x3fb8aa3b =1/ln2 */
ivln2_h  =  1.4426879883e+00, /* 0x3fb8aa00 =16b 1/ln2*/
ivln2_l  =  7.0526075433e-06; /* 0x36eca570 =1/ln2 tail*/

/**
 * @funcname __ieee754_powf
 *
 * @description
 * Computes x raised to the power y, in float: the IEEE 754 core of powf().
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
 * @row{L1, const float, A constant of the algorithm}
 * @row{L2, const float, A constant of the algorithm}
 * @row{L3, const float, A constant of the algorithm}
 * @row{L4, const float, A constant of the algorithm}
 * @row{L5, const float, A constant of the algorithm}
 * @row{L6, const float, A constant of the algorithm}
 * @row{P1, const float, A constant of the algorithm}
 * @row{P2, const float, A constant of the algorithm}
 * @row{P3, const float, A constant of the algorithm}
 * @row{P4, const float, A constant of the algorithm}
 * @row{P5, const float, A constant of the algorithm}
 * @row{bp, const float[2], A constant of the algorithm}
 * @row{cp, const float, A constant of the algorithm}
 * @row{cp_h, const float, A constant of the algorithm}
 * @row{cp_l, const float, A constant of the algorithm}
 * @row{dp_h, const float[2], A constant of the algorithm}
 * @row{dp_l, const float[2], A constant of the algorithm}
 * @row{huge, const float, A constant of the algorithm}
 * @row{ivln2, const float, A constant of the algorithm}
 * @row{ivln2_h, const float, A constant of the algorithm}
 * @row{ivln2_l, const float, A constant of the algorithm}
 * @row{lg2, const float, A constant of the algorithm}
 * @row{lg2_h, const float, A constant of the algorithm}
 * @row{lg2_l, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @row{ovt, const float, A constant of the algorithm}
 * @row{tiny, const float, A constant of the algorithm}
 * @row{two, const float, A constant of the algorithm}
 * @row{two24, const float, A constant of the algorithm}
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ax, float, A temporary of the computation}
 * @row{hx, int32_t, The bits of x}
 * @row{hy, int32_t, The bits of y}
 * @row{i, int32_t, The bits of z without the sign bit}
 * @row{is, int32_t, The bits of t1}
 * @row{ix, int32_t, The bits of ax}
 * @row{iy, int32_t, The bits of y without the sign bit}
 * @row{j, int32_t, The bits of z}
 * @row{k, int32_t, A temporary of the computation}
 * @row{n, int32_t, A temporary of the computation}
 * @row{p_h, float, A temporary of the computation}
 * @row{p_l, float, A temporary of the computation}
 * @row{r, float, A temporary of the computation}
 * @row{s, float, A temporary of the computation}
 * @row{s2, float, A temporary of the computation}
 * @row{s_h, float, A temporary of the computation}
 * @row{s_l, float, A temporary of the computation}
 * @row{t, float, A temporary of the computation}
 * @row{t1, float, A temporary of the computation}
 * @row{t2, float, A temporary of the computation}
 * @row{t_h, float, A temporary of the computation}
 * @row{t_l, float, A temporary of the computation}
 * @row{u, float, A temporary of the computation}
 * @row{v, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @row{yisint, int32_t, A temporary of the computation}
 * @row{yy1, float, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @row{z_h, float, A temporary of the computation}
 * @row{z_l, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p hy and @p y.
 * 3. Set @p ix to @p{hx&0x7fffffff}.
 * 4. Set @p iy to @p{hy&0x7fffffff}.
 * 5. If @p iy is equal to @p 0:
 *    1. Return @p{one}.
 * 6. If @p ix is greater than @p{0x7f800000} or @p iy is greater than
 *    @p{0x7f800000}:
 *    1. Return @p{x+y}.
 * 7. Set @p yisint to @p 0.
 * 8. If @p hx is less than @p 0:
 *    1. If @p iy is greater than or equal to @p{0x4b800000}:
 *       1. Set @p yisint to @p 2.
 *    2. Otherwise, if @p iy is greater than or equal to @p{0x3f800000}:
 *       1. Set @p k to @p{(iy>>23)-0x7f}.
 *       2. Set @p j to @p{iy>>(23-k)}.
 *       3. If @p{(j<<(23-k))} is equal to @p{iy}:
 *          1. Set @p yisint to @p{2-(j&1)}.
 * 9. If @p iy is equal to @p{0x7f800000}:
 *    1. If @p ix is equal to @p{0x3f800000}:
 *       1. Return @p{y - y}.
 *    2. Otherwise, if @p ix is greater than @p{0x3f800000}:
 *       1. Return @p y if @p hy is greater than or equal to @p 0, otherwise
 *          @p zero.
 *    3. Otherwise:
 *       1. Return @p{-y} if @p hy is less than @p 0, otherwise @p zero.
 * 10. If @p iy is equal to @p{0x3f800000}:
 *     1. If @p hy is less than @p 0:
 *        1. Return @p{one/x}.
 *     2. Otherwise:
 *        1. Return @p x.
 * 11. If @p hy is equal to @p{0x40000000}:
 *     1. Return @p{x*x}.
 * 12. If @p hy is equal to @p{0x3f000000}:
 *     1. If @p hx is greater than or equal to @p 0:
 *        1. Call @p{__ieee754_sqrtf()} with the argument @p x, and return its
 *           result.
 * 13. Call @p fabsf() with the argument @p x, and store the result in @p ax.
 * 14. If @p ix is equal to @p{0x7f800000} or @p ix is equal to @p 0 or @p ix is
 *     equal to @p{0x3f800000}:
 *     1. Set @p z to @p ax.
 *     2. If @p hy is less than @p 0:
 *        1. Set @p z to @p{one/z}.
 *     3. If @p hx is less than @p 0:
 *        1. If @p{((ix-0x3f800000)|yisint)} is equal to @p 0:
 *           1. Set @p z to @p{(z-z)/(z-z)}.
 *        2. Otherwise, if @p yisint is equal to @p 1:
 *           1. Set @p z to @p{-z}.
 *     4. Return @p z.
 * 15. If @p{((((uint32_t)hx>>31)-1)|yisint)} is equal to @p 0:
 *     1. Return @p{(x-x)/(x-x)}.
 * 16. If @p iy is greater than @p{0x4d000000}:
 *     1. If @p ix is less than @p{0x3f7ffff8}:
 *        1. Return @p{huge*huge} if @p hy is less than @p 0, otherwise
 *           @p{tiny*tiny}.
 *     2. If @p ix is greater than @p{0x3f800007}:
 *        1. Return @p{huge*huge} if @p hy is greater than @p 0, otherwise
 *           @p{tiny*tiny}.
 *     3. Set @p t to @p{ax-one}.
 *     4. Set @p w to
 *        @p{(t*t)*((float)0.5-t*((float)0.333333333333-t*(float)0.25))}.
 *     5. Set @p u to @p{ivln2_h*t}.
 *     6. Set @p v to @p{t*ivln2_l-w*ivln2}.
 *     7. Set @p t1 to @p{u+v}.
 *     8. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and @p t1.
 *     9. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *        @p{is&0xfffff000}.
 *     10. Set @p t2 to @p{v-(t1-u)}.
 * 17. Otherwise:
 *     1. Set @p n to @p 0.
 *     2. If @p ix is less than @p{0x00800000}:
 *        1. Multiply @p ax by @p two24.
 *        2. Subtract @p 24 from @p n.
 *        3. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and
 *           @p ax.
 *     3. Add @p{((ix)>>23)-0x7f} to @p n.
 *     4. Set @p j to @p{ix&0x007fffff}.
 *     5. Set @p ix to @p{j|0x3f800000}.
 *     6. If @p j is less than or equal to @p{0x1cc471}:
 *        1. Set @p k to @p 0.
 *     7. Otherwise, if @p j is less than @p{0x5db3d7}:
 *        1. Set @p k to @p 1.
 *     8. Otherwise:
 *        1. Set @p k to @p 0.
 *        2. Add @p 1 to @p n.
 *        3. Subtract @p{0x00800000} from @p ix.
 *     9. Use the macro @p SET_FLOAT_WORD() with the arguments @p ax and @p ix.
 *     10. Set @p u to @p{ax-bp[k]}.
 *     11. Set @p v to @p{one/(ax+bp[k])}.
 *     12. Set @p s to @p{u*v}.
 *     13. Set @p s_h to @p s.
 *     14. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and
 *         @p s_h.
 *     15. Use the macro @p SET_FLOAT_WORD() with the arguments @p s_h and
 *         @p{is&0xfffff000}.
 *     16. Use the macro @p SET_FLOAT_WORD() with the arguments @p t_h and
 *         @p{((ix>>1)|0x20000000)+0x0040000+(k<<21)}.
 *     17. Set @p t_l to @p{ax - (t_h-bp[k])}.
 *     18. Set @p s_l to @p{v*((u-s_h*t_h)-s_h*t_l)}.
 *     19. Set @p s2 to @p{s*s}.
 *     20. Set @p r to @p{s2*s2*(L1+s2*(L2+s2*(L3+s2*(L4+s2*(L5+s2*L6)))))}.
 *     21. Add @p{s_l*(s_h+s)} to @p r.
 *     22. Set @p s2 to @p{s_h*s_h}.
 *     23. Set @p t_h to @p{(float)3.0+s2+r}.
 *     24. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and
 *         @p t_h.
 *     25. Use the macro @p SET_FLOAT_WORD() with the arguments @p t_h and
 *         @p{is&0xfffff000}.
 *     26. Set @p t_l to @p{r-((t_h-(float)3.0)-s2)}.
 *     27. Set @p u to @p{s_h*t_h}.
 *     28. Set @p v to @p{s_l*t_h+t_l*s}.
 *     29. Set @p p_h to @p{u+v}.
 *     30. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and
 *         @p p_h.
 *     31. Use the macro @p SET_FLOAT_WORD() with the arguments @p p_h and
 *         @p{is&0xfffff000}.
 *     32. Set @p p_l to @p{v-(p_h-u)}.
 *     33. Set @p z_h to @p{cp_h*p_h}.
 *     34. Set @p z_l to @p{cp_l*p_h+p_l*cp+dp_l[k]}.
 *     35. Set @p t to @p{(float)n}.
 *     36. Set @p t1 to @p{(((z_h+z_l)+dp_h[k])+t)}.
 *     37. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and @p t1.
 *     38. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *         @p{is&0xfffff000}.
 *     39. Set @p t2 to @p{z_l-(((t1-t)-dp_h[k])-z_h)}.
 * 18. Set @p s to @p{one}.
 * 19. If @p{((((uint32_t)hx>>31)-1)|(yisint-1))} is equal to @p 0:
 *     1. Set @p s to @p{-one}.
 * 20. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and @p y.
 * 21. Use the macro @p SET_FLOAT_WORD() with the arguments @p yy1 and
 *     @p{is&0xfffff000}.
 * 22. Set @p p_l to @p{(y-yy1)*t1+y*t2}.
 * 23. Set @p p_h to @p{yy1*t1}.
 * 24. Set @p z to @p{p_l+p_h}.
 * 25. Use the macro @p GET_FLOAT_WORD() with the arguments @p j and @p z.
 * 26. If @p j is greater than @p{0x43000000}:
 *     1. Return @p{s*huge*huge}.
 * 27. Otherwise, if @p j is equal to @p{0x43000000}:
 *     1. If @p{p_l+ovt} is greater than @p{z-p_h}:
 *        1. Return @p{s*huge*huge}.
 * 28. Otherwise, if @p{(uint32_t)j} is equal to @p{0xc3160000}:
 *     1. If @p p_l is less than or equal to @p{z-p_h}:
 *        1. Return @p{s*tiny*tiny}.
 * 29. Otherwise, if @p{(j&0x7fffffff)} is greater than @p{0x43160000}:
 *     1. Return @p{s*tiny*tiny}.
 * 30. Set @p i to @p{j&0x7fffffff}.
 * 31. Set @p k to @p{(i>>23)-0x7f}.
 * 32. Set @p n to @p 0.
 * 33. If @p i is greater than @p{0x3f000000}:
 *     1. Set @p n to @p{j+(0x00800000>>(k+1))}.
 *     2. Set @p k to @p{((n&0x7fffffff)>>23)-0x7f}.
 *     3. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *        @p{n&~(0x007fffff>>k)}.
 *     4. Set @p n to @p{((n&0x007fffff)|0x00800000)>>(23-k)}.
 *     5. If @p j is less than @p 0:
 *        1. Set @p n to @p{-n}.
 *     6. Subtract @p t from @p p_h.
 * 34. Set @p t to @p{p_l+p_h}.
 * 35. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and @p t.
 * 36. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *     @p{is&0xfffff000}.
 * 37. Set @p u to @p{t*lg2_h}.
 * 38. Set @p v to @p{(p_l-(t-p_h))*lg2+t*lg2_l}.
 * 39. Set @p z to @p{u+v}.
 * 40. Set @p w to @p{v-(z-u)}.
 * 41. Set @p t to @p{z*z}.
 * 42. Set @p t1 to @p{z - t*(P1+t*(P2+t*(P3+t*(P4+t*P5))))}.
 * 43. Set @p r to @p{(z*t1)/(t1-two)-(w+z*w)}.
 * 44. Set @p z to @p{one-(r-z)}.
 * 45. Use the macro @p GET_FLOAT_WORD() with the arguments @p j and @p z.
 * 46. Add @p{((int32_t)((uint32_t)n<<23))} to @p j.
 * 47. If @p{(j>>23)} is less than or equal to @p 0:
 *     1. Call @p scalbnf() with the arguments @p z and @p n, and store the
 *        result in @p z.
 * 48. Otherwise:
 *     1. Use the macro @p SET_FLOAT_WORD() with the arguments @p z and @p j.
 * 49. Return @p{s*z}.
 *
 * @calls
 * - @p{__ieee754_sqrtf()}
 * - fabsf()
 * - scalbnf()
 */
float
__ieee754_powf(float x, float y)
{
	float z,ax,z_h,z_l,p_h,p_l;
	float yy1,t1,t2,r,s,t,u,v,w;
	int32_t i,j,k,yisint,n;
	int32_t hx,hy,ix,iy,is;

	GET_FLOAT_WORD(hx,x);
	GET_FLOAT_WORD(hy,y);
	ix = hx&0x7fffffff;  iy = hy&0x7fffffff;

    /* y==zero: x**0 = 1 */
	if(iy==0) return one;

    /* +-NaN return x+y */
	if(ix > 0x7f800000 ||
	   iy > 0x7f800000)
		return x+y;

    /* determine if y is an odd int when x < 0
     * yisint = 0	... y is not an integer
     * yisint = 1	... y is an odd int
     * yisint = 2	... y is an even int
     */
	yisint  = 0;
	if(hx<0) {
	    if(iy>=0x4b800000) yisint = 2; /* even integer y */
	    else if(iy>=0x3f800000) {
		k = (iy>>23)-0x7f;	   /* exponent */
		j = iy>>(23-k);
		if((j<<(23-k))==iy) yisint = 2-(j&1);
	    }
	}

    /* special value of y */
	if (iy==0x7f800000) {	/* y is +-inf */
	    if (ix==0x3f800000)
	        return  y - y;	/* inf**+-1 is NaN */
	    else if (ix > 0x3f800000)/* (|x|>1)**+-inf = inf,0 */
	        return (hy>=0)? y: zero;
	    else			/* (|x|<1)**-,+inf = inf,0 */
	        return (hy<0)?-y: zero;
	}
	if(iy==0x3f800000) {	/* y is  +-1 */
	    if(hy<0) return one/x; else return x;
	}
	if(hy==0x40000000) return x*x; /* y is  2 */
	if(hy==0x3f000000) {	/* y is  0.5 */
	    if(hx>=0)	/* x >= +0 */
	    return __ieee754_sqrtf(x);
	}

	ax   = fabsf(x);
    /* special value of x */
	if(ix==0x7f800000||ix==0||ix==0x3f800000){
	    z = ax;			/*x is +-0,+-inf,+-1*/
	    if(hy<0) z = one/z;	/* z = (1/|x|) */
	    if(hx<0) {
		if(((ix-0x3f800000)|yisint)==0) {
		    z = (z-z)/(z-z); /* (-1)**non-int is NaN */
		} else if(yisint==1)
		    z = -z;		/* (x<0)**odd = -(|x|**odd) */
	    }
	    return z;
	}

    /* (x<0)**(non-int) is NaN */
	if(((((uint32_t)hx>>31)-1)|yisint)==0) return (x-x)/(x-x);

    /* |y| is huge */
	if(iy>0x4d000000) { /* if |y| > 2**27 */
	/* over/underflow if x is not close to one */
	    if(ix<0x3f7ffff8) return (hy<0)? huge*huge:tiny*tiny;
	    if(ix>0x3f800007) return (hy>0)? huge*huge:tiny*tiny;
	/* now |1-x| is tiny <= 2**-20, suffice to compute
	   log(x) by x-x^2/2+x^3/3-x^4/4 */
	    t = ax-one;		/* t has 20 trailing zeros */
	    w = (t*t)*((float)0.5-t*((float)0.333333333333-t*(float)0.25));
	    u = ivln2_h*t;	/* ivln2_h has 16 sig. bits */
	    v = t*ivln2_l-w*ivln2;
	    t1 = u+v;
	    GET_FLOAT_WORD(is,t1);
	    SET_FLOAT_WORD(t1,is&0xfffff000);
	    t2 = v-(t1-u);
	} else {
	    float s2,s_h,s_l,t_h,t_l;
	    n = 0;
	/* take care subnormal number */
	    if(ix<0x00800000)
		{ax *= two24; n -= 24; GET_FLOAT_WORD(ix,ax); }
	    n  += ((ix)>>23)-0x7f;
	    j  = ix&0x007fffff;
	/* determine interval */
	    ix = j|0x3f800000;		/* normalize ix */
	    if(j<=0x1cc471) k=0;	/* |x|<sqrt(3/2) */
	    else if(j<0x5db3d7) k=1;	/* |x|<sqrt(3)   */
	    else {k=0;n+=1;ix -= 0x00800000;}
	    SET_FLOAT_WORD(ax,ix);

	/* compute s = s_h+s_l = (x-1)/(x+1) or (x-1.5)/(x+1.5) */
	    u = ax-bp[k];		/* bp[0]=1.0, bp[1]=1.5 */
	    v = one/(ax+bp[k]);
	    s = u*v;
	    s_h = s;
	    GET_FLOAT_WORD(is,s_h);
	    SET_FLOAT_WORD(s_h,is&0xfffff000);
	/* t_h=ax+bp[k] High */
	    SET_FLOAT_WORD(t_h,((ix>>1)|0x20000000)+0x0040000+(k<<21));
	    t_l = ax - (t_h-bp[k]);
	    s_l = v*((u-s_h*t_h)-s_h*t_l);
	/* compute log(ax) */
	    s2 = s*s;
	    r = s2*s2*(L1+s2*(L2+s2*(L3+s2*(L4+s2*(L5+s2*L6)))));
	    r += s_l*(s_h+s);
	    s2  = s_h*s_h;
	    t_h = (float)3.0+s2+r;
	    GET_FLOAT_WORD(is,t_h);
	    SET_FLOAT_WORD(t_h,is&0xfffff000);
	    t_l = r-((t_h-(float)3.0)-s2);
	/* u+v = s*(1+...) */
	    u = s_h*t_h;
	    v = s_l*t_h+t_l*s;
	/* 2/(3log2)*(s+...) */
	    p_h = u+v;
	    GET_FLOAT_WORD(is,p_h);
	    SET_FLOAT_WORD(p_h,is&0xfffff000);
	    p_l = v-(p_h-u);
	    z_h = cp_h*p_h;		/* cp_h+cp_l = 2/(3*log2) */
	    z_l = cp_l*p_h+p_l*cp+dp_l[k];
	/* log2(ax) = (s+..)*2/(3*log2) = n + dp_h + z_h + z_l */
	    t = (float)n;
	    t1 = (((z_h+z_l)+dp_h[k])+t);
	    GET_FLOAT_WORD(is,t1);
	    SET_FLOAT_WORD(t1,is&0xfffff000);
	    t2 = z_l-(((t1-t)-dp_h[k])-z_h);
	}

	s = one; /* s (sign of result -ve**odd) = -1 else = 1 */
	if(((((uint32_t)hx>>31)-1)|(yisint-1))==0)
	    s = -one;	/* (-ve)**(odd int) */

    /* split up y into yy1+y2 and compute (yy1+y2)*(t1+t2) */
	GET_FLOAT_WORD(is,y);
	SET_FLOAT_WORD(yy1,is&0xfffff000);
	p_l = (y-yy1)*t1+y*t2;
	p_h = yy1*t1;
	z = p_l+p_h;
	GET_FLOAT_WORD(j,z);
	if (j>0x43000000)				/* if z > 128 */
	    return s*huge*huge;				/* overflow */
	else if (j==0x43000000) {			/* if z == 128 */
	    if(p_l+ovt>z-p_h) return s*huge*huge;	/* overflow */
	}
	else if ((uint32_t)j==0xc3160000){		/* z == -150 */
	    if(p_l<=z-p_h) return s*tiny*tiny;		/* underflow */
	}
	else if ((j&0x7fffffff)>0x43160000)		/* z <= -150 */
	    return s*tiny*tiny;				/* underflow */
    /*
     * compute 2**(p_h+p_l)
     */
	i = j&0x7fffffff;
	k = (i>>23)-0x7f;
	n = 0;
	if(i>0x3f000000) {		/* if |z| > 0.5, set n = [z+0.5] */
	    n = j+(0x00800000>>(k+1));
	    k = ((n&0x7fffffff)>>23)-0x7f;	/* new k for n */
	    SET_FLOAT_WORD(t,n&~(0x007fffff>>k));
	    n = ((n&0x007fffff)|0x00800000)>>(23-k);
	    if(j<0) n = -n;
	    p_h -= t;
	}
	t = p_l+p_h;
	GET_FLOAT_WORD(is,t);
	SET_FLOAT_WORD(t,is&0xfffff000);
	u = t*lg2_h;
	v = (p_l-(t-p_h))*lg2+t*lg2_l;
	z = u+v;
	w = v-(z-u);
	t  = z*z;
	t1  = z - t*(P1+t*(P2+t*(P3+t*(P4+t*P5))));
	r  = (z*t1)/(t1-two)-(w+z*w);
	z  = one-(r-z);
	GET_FLOAT_WORD(j,z);
	j += ((int32_t)((uint32_t)n<<23));
	if((j>>23)<=0) z = scalbnf(z,n);	/* subnormal output */
	else SET_FLOAT_WORD(z,j);
	return s*z;
}
