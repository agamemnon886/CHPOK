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
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_pow() shifts the
 * exponent n as an unsigned number, (int32_t)((uint32_t)n<<20): it may be
 * negative, and a left shift of a negative number is undefined behaviour (the
 * sanitizer stopped there).
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_pow.c 5.1 93/09/24 */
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
 * @p{__ieee754_pow()} of libpok's math library (fdlibm, from Sun Microsystems).
 */
/* __ieee754_pow(x,y) return x**y
 *
 *		      n
 * Method:  Let x =  2   * (1+f)
 *	1. Compute and return log2(x) in two pieces:
 *		log2(x) = w1 + w2,
 *	   where w1 has 53-24 = 29 bit trailing zeros.
 *	2. Perform y*log2(x) = n+y' by simulating multi-precision
 *	   arithmetic, where |y'|<=0.5.
 *	3. Return x**y = 2**n*exp(y'*log2)
 *
 * Special cases:
 *	1.  (anything) ** 0  is 1
 *	2.  (anything) ** 1  is itself
 *	3.  (anything) ** NAN is NAN
 *	4.  NAN ** (anything except 0) is NAN
 *	5.  +-(|x| > 1) **  +INF is +INF
 *	6.  +-(|x| > 1) **  -INF is +0
 *	7.  +-(|x| < 1) **  +INF is +0
 *	8.  +-(|x| < 1) **  -INF is +INF
 *	9.  +-1         ** +-INF is NAN
 *	10. +0 ** (+anything except 0, NAN)               is +0
 *	11. -0 ** (+anything except 0, NAN, odd integer)  is +0
 *	12. +0 ** (-anything except 0, NAN)               is +INF
 *	13. -0 ** (-anything except 0, NAN, odd integer)  is +INF
 *	14. -0 ** (odd integer) = -( +0 ** (odd integer) )
 *	15. +INF ** (+anything except 0,NAN) is +INF
 *	16. +INF ** (-anything except 0,NAN) is +0
 *	17. -INF ** (anything)  = -0 ** (-anything)
 *	18. (-anything) ** (integer) is (-1)**(integer)*(+anything**integer)
 *	19. (-anything except 0 and inf) ** (non-integer) is NAN
 *
 * Accuracy:
 *	pow(x,y) returns x**y nearly rounded. In particular
 *			pow(integer,integer)
 *	always returns the correct integer provided it is
 *	representable.
 *
 * Constants :
 * The hexadecimal values are the intended ones for the following
 * constants. The decimal values may be used, provided that the
 * compiler will convert from decimal to binary accurately enough
 * to produce the hexadecimal values shown.
 */

#include <math.h>
#include "math_private.h"

static const double
bp[] = {1.0, 1.5,},
dp_h[] = { 0.0, 5.84962487220764160156e-01,}, /* 0x3FE2B803, 0x40000000 */
dp_l[] = { 0.0, 1.35003920212974897128e-08,}, /* 0x3E4CFDEB, 0x43CFD006 */
zero    =  0.0,
one	=  1.0,
two	=  2.0,
two53	=  9007199254740992.0,	/* 0x43400000, 0x00000000 */
huge	=  1.0e300,
tiny    =  1.0e-300,
	/* poly coefs for (3/2)*(log(x)-2s-2/3*s**3 */
L1  =  5.99999999999994648725e-01, /* 0x3FE33333, 0x33333303 */
L2  =  4.28571428578550184252e-01, /* 0x3FDB6DB6, 0xDB6FABFF */
L3  =  3.33333329818377432918e-01, /* 0x3FD55555, 0x518F264D */
L4  =  2.72728123808534006489e-01, /* 0x3FD17460, 0xA91D4101 */
L5  =  2.30660745775561754067e-01, /* 0x3FCD864A, 0x93C9DB65 */
L6  =  2.06975017800338417784e-01, /* 0x3FCA7E28, 0x4A454EEF */
P1   =  1.66666666666666019037e-01, /* 0x3FC55555, 0x5555553E */
P2   = -2.77777777770155933842e-03, /* 0xBF66C16C, 0x16BEBD93 */
P3   =  6.61375632143793436117e-05, /* 0x3F11566A, 0xAF25DE2C */
P4   = -1.65339022054652515390e-06, /* 0xBEBBBD41, 0xC5D26BF1 */
P5   =  4.13813679705723846039e-08, /* 0x3E663769, 0x72BEA4D0 */
lg2  =  6.93147180559945286227e-01, /* 0x3FE62E42, 0xFEFA39EF */
lg2_h  =  6.93147182464599609375e-01, /* 0x3FE62E43, 0x00000000 */
lg2_l  = -1.90465429995776804525e-09, /* 0xBE205C61, 0x0CA86C39 */
ovt =  8.0085662595372944372e-0017, /* -(1024-log2(ovfl+.5ulp)) */
cp    =  9.61796693925975554329e-01, /* 0x3FEEC709, 0xDC3A03FD =2/(3ln2) */
cp_h  =  9.61796700954437255859e-01, /* 0x3FEEC709, 0xE0000000 =(float)cp */
cp_l  = -7.02846165095275826516e-09, /* 0xBE3E2FE0, 0x145B01F5 =tail of cp_h*/
ivln2    =  1.44269504088896338700e+00, /* 0x3FF71547, 0x652B82FE =1/ln2 */
ivln2_h  =  1.44269502162933349609e+00, /* 0x3FF71547, 0x60000000 =24b 1/ln2*/
ivln2_l  =  1.92596299112661746887e-08; /* 0x3E54AE0B, 0xF85DDF44 =1/ln2 tail*/

/**
 * @funcname __ieee754_pow
 *
 * @description
 * Computes x raised to the power y: the IEEE 754 core of pow().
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
 * @row{L1, const double, A constant of the algorithm}
 * @row{L2, const double, A constant of the algorithm}
 * @row{L3, const double, A constant of the algorithm}
 * @row{L4, const double, A constant of the algorithm}
 * @row{L5, const double, A constant of the algorithm}
 * @row{L6, const double, A constant of the algorithm}
 * @row{P1, const double, A constant of the algorithm}
 * @row{P2, const double, A constant of the algorithm}
 * @row{P3, const double, A constant of the algorithm}
 * @row{P4, const double, A constant of the algorithm}
 * @row{P5, const double, A constant of the algorithm}
 * @row{bp, const double[2], A constant of the algorithm}
 * @row{cp, const double, A constant of the algorithm}
 * @row{cp_h, const double, A constant of the algorithm}
 * @row{cp_l, const double, A constant of the algorithm}
 * @row{dp_h, const double[2], A constant of the algorithm}
 * @row{dp_l, const double[2], A constant of the algorithm}
 * @row{huge, const double, A constant of the algorithm}
 * @row{ivln2, const double, A constant of the algorithm}
 * @row{ivln2_h, const double, A constant of the algorithm}
 * @row{ivln2_l, const double, A constant of the algorithm}
 * @row{lg2, const double, A constant of the algorithm}
 * @row{lg2_h, const double, A constant of the algorithm}
 * @row{lg2_l, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{ovt, const double, A constant of the algorithm}
 * @row{tiny, const double, A constant of the algorithm}
 * @row{two, const double, A constant of the algorithm}
 * @row{two53, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ax, double, A temporary of the computation}
 * @row{hx, int32_t, The high word of x}
 * @row{hy, int32_t, The high word of y}
 * @row{i, int32_t, The low word of z}
 * @row{ix, int32_t, The high word of ax}
 * @row{iy, int32_t, The high word of y without the sign bit}
 * @row{j, int32_t, The high word of z}
 * @row{k, int32_t, A temporary of the computation}
 * @row{lx, uint32_t, The low word of x}
 * @row{ly, uint32_t, The low word of y}
 * @row{n, int32_t, A temporary of the computation}
 * @row{p_h, double, A temporary of the computation}
 * @row{p_l, double, A temporary of the computation}
 * @row{r, double, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{s2, double, A temporary of the computation}
 * @row{s_h, double, A temporary of the computation}
 * @row{s_l, double, A temporary of the computation}
 * @row{ss, double, A temporary of the computation}
 * @row{t, double, A temporary of the computation}
 * @row{t1, double, A temporary of the computation}
 * @row{t2, double, A temporary of the computation}
 * @row{t_h, double, A temporary of the computation}
 * @row{t_l, double, A temporary of the computation}
 * @row{u, double, A temporary of the computation}
 * @row{v, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{yisint, int32_t, A temporary of the computation}
 * @row{yy1, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @row{z_h, double, A temporary of the computation}
 * @row{z_l, double, A temporary of the computation}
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
 * 5. If @p{(iy|ly)} is equal to @p 0:
 *    1. Return @p{one}.
 * 6. If @p ix is greater than @p{0x7ff00000} or (@p ix is equal to
 *    @p{0x7ff00000} and @p lx is not equal to @p 0) or @p iy is greater than
 *    @p{0x7ff00000} or (@p iy is equal to @p{0x7ff00000} and @p ly is not equal
 *    to @p 0):
 *    1. Return @p{x+y}.
 * 7. Set @p yisint to @p 0.
 * 8. If @p hx is less than @p 0:
 *    1. If @p iy is greater than or equal to @p{0x43400000}:
 *       1. Set @p yisint to @p 2.
 *    2. Otherwise, if @p iy is greater than or equal to @p{0x3ff00000}:
 *       1. Set @p k to @p{(iy>>20)-0x3ff}.
 *       2. If @p k is greater than @p 20:
 *          1. Set @p j to @p{ly>>(52-k)}.
 *          2. If @p{(uint32_t)(j<<(52-k))} is equal to @p{ly}:
 *             1. Set @p yisint to @p{2-(j&1)}.
 *       3. Otherwise, if @p ly is equal to @p 0:
 *          1. Set @p j to @p{iy>>(20-k)}.
 *          2. If @p{(j<<(20-k))} is equal to @p{iy}:
 *             1. Set @p yisint to @p{2-(j&1)}.
 * 9. If @p ly is equal to @p 0:
 *    1. If @p iy is equal to @p{0x7ff00000}:
 *       1. If @p{((ix-0x3ff00000)|lx)} is equal to @p 0:
 *          1. Return @p{y - y}.
 *       2. Otherwise, if @p ix is greater than or equal to @p{0x3ff00000}:
 *          1. Return @p y if @p hy is greater than or equal to @p 0, otherwise
 *             @p zero.
 *       3. Otherwise:
 *          1. Return @p{-y} if @p hy is less than @p 0, otherwise @p zero.
 *    2. If @p iy is equal to @p{0x3ff00000}:
 *       1. If @p hy is less than @p 0:
 *          1. Return @p{one/x}.
 *       2. Otherwise:
 *          1. Return @p x.
 *    3. If @p hy is equal to @p{0x40000000}:
 *       1. Return @p{x*x}.
 *    4. If @p hy is equal to @p{0x3fe00000}:
 *       1. If @p hx is greater than or equal to @p 0:
 *          1. Call @p{__ieee754_sqrt()} with the argument @p x, and return its
 *             result.
 * 10. Call @p fabs() with the argument @p x, and store the result in @p ax.
 * 11. If @p lx is equal to @p 0:
 *     1. If @p ix is equal to @p{0x7ff00000} or @p ix is equal to @p 0 or @p ix
 *        is equal to @p{0x3ff00000}:
 *        1. Set @p z to @p ax.
 *        2. If @p hy is less than @p 0:
 *           1. Set @p z to @p{one/z}.
 *        3. If @p hx is less than @p 0:
 *           1. If @p{((ix-0x3ff00000)|yisint)} is equal to @p 0:
 *              1. Set @p z to @p{(z-z)/(z-z)}.
 *           2. Otherwise, if @p yisint is equal to @p 1:
 *              1. Set @p z to @p{-z}.
 *        4. Return @p z.
 * 12. Set @p n to @p{(hx>>31)+1}.
 * 13. If @p{(n|yisint)} is equal to @p 0:
 *     1. Return @p{(x-x)/(x-x)}.
 * 14. Set @p s to @p{one}.
 * 15. If @p{(n|(yisint-1))} is equal to @p 0:
 *     1. Set @p s to @p{-one}.
 * 16. If @p iy is greater than @p{0x41e00000}:
 *     1. If @p iy is greater than @p{0x43f00000}:
 *        1. If @p ix is less than or equal to @p{0x3fefffff}:
 *           1. Return @p{huge*huge} if @p hy is less than @p 0, otherwise
 *              @p{tiny*tiny}.
 *        2. If @p ix is greater than or equal to @p{0x3ff00000}:
 *           1. Return @p{huge*huge} if @p hy is greater than @p 0, otherwise
 *              @p{tiny*tiny}.
 *     2. If @p ix is less than @p{0x3fefffff}:
 *        1. Return @p{s*huge*huge} if @p hy is less than @p 0, otherwise
 *           @p{s*tiny*tiny}.
 *     3. If @p ix is greater than @p{0x3ff00000}:
 *        1. Return @p{s*huge*huge} if @p hy is greater than @p 0, otherwise
 *           @p{s*tiny*tiny}.
 *     4. Set @p t to @p{ax-one}.
 *     5. Set @p w to @p{(t*t)*(0.5-t*(0.3333333333333333333333-t*0.25))}.
 *     6. Set @p u to @p{ivln2_h*t}.
 *     7. Set @p v to @p{t*ivln2_l-w*ivln2}.
 *     8. Set @p t1 to @p{u+v}.
 *     9. Use the macro @p SET_LOW_WORD() with the arguments @p t1 and @p 0.
 *     10. Set @p t2 to @p{v-(t1-u)}.
 * 17. Otherwise:
 *     1. Set @p n to @p 0.
 *     2. If @p ix is less than @p{0x00100000}:
 *        1. Multiply @p ax by @p two53.
 *        2. Subtract @p 53 from @p n.
 *        3. Use the macro @p GET_HIGH_WORD() with the arguments @p ix and
 *           @p ax.
 *     3. Add @p{((ix)>>20)-0x3ff} to @p n.
 *     4. Set @p j to @p{ix&0x000fffff}.
 *     5. Set @p ix to @p{j|0x3ff00000}.
 *     6. If @p j is less than or equal to @p{0x3988E}:
 *        1. Set @p k to @p 0.
 *     7. Otherwise, if @p j is less than @p{0xBB67A}:
 *        1. Set @p k to @p 1.
 *     8. Otherwise:
 *        1. Set @p k to @p 0.
 *        2. Add @p 1 to @p n.
 *        3. Subtract @p{0x00100000} from @p ix.
 *     9. Use the macro @p SET_HIGH_WORD() with the arguments @p ax and @p ix.
 *     10. Set @p u to @p{ax-bp[k]}.
 *     11. Set @p v to @p{one/(ax+bp[k])}.
 *     12. Set @p ss to @p{u*v}.
 *     13. Set @p s_h to @p ss.
 *     14. Use the macro @p SET_LOW_WORD() with the arguments @p s_h and @p 0.
 *     15. Set @p t_h to @p zero.
 *     16. Use the macro @p SET_HIGH_WORD() with the arguments @p t_h and
 *         @p{((ix>>1)|0x20000000)+0x00080000+(k<<18)}.
 *     17. Set @p t_l to @p{ax - (t_h-bp[k])}.
 *     18. Set @p s_l to @p{v*((u-s_h*t_h)-s_h*t_l)}.
 *     19. Set @p s2 to @p{ss*ss}.
 *     20. Set @p r to @p{s2*s2*(L1+s2*(L2+s2*(L3+s2*(L4+s2*(L5+s2*L6)))))}.
 *     21. Add @p{s_l*(s_h+ss)} to @p r.
 *     22. Set @p s2 to @p{s_h*s_h}.
 *     23. Set @p t_h to @p{3.0+s2+r}.
 *     24. Use the macro @p SET_LOW_WORD() with the arguments @p t_h and @p 0.
 *     25. Set @p t_l to @p{r-((t_h-3.0)-s2)}.
 *     26. Set @p u to @p{s_h*t_h}.
 *     27. Set @p v to @p{s_l*t_h+t_l*ss}.
 *     28. Set @p p_h to @p{u+v}.
 *     29. Use the macro @p SET_LOW_WORD() with the arguments @p p_h and @p 0.
 *     30. Set @p p_l to @p{v-(p_h-u)}.
 *     31. Set @p z_h to @p{cp_h*p_h}.
 *     32. Set @p z_l to @p{cp_l*p_h+p_l*cp+dp_l[k]}.
 *     33. Set @p t to @p{(double)n}.
 *     34. Set @p t1 to @p{(((z_h+z_l)+dp_h[k])+t)}.
 *     35. Use the macro @p SET_LOW_WORD() with the arguments @p t1 and @p 0.
 *     36. Set @p t2 to @p{z_l-(((t1-t)-dp_h[k])-z_h)}.
 * 18. Set @p yy1 to @p y.
 * 19. Use the macro @p SET_LOW_WORD() with the arguments @p yy1 and @p 0.
 * 20. Set @p p_l to @p{(y-yy1)*t1+y*t2}.
 * 21. Set @p p_h to @p{yy1*t1}.
 * 22. Set @p z to @p{p_l+p_h}.
 * 23. Use the macro @p EXTRACT_WORDS() with the arguments @p j, @p i and @p z.
 * 24. If @p j is greater than or equal to @p{0x40900000}:
 *     1. If @p{((j-0x40900000)|i)} is not equal to @p 0:
 *        1. Return @p{s*huge*huge}.
 *     2. Otherwise:
 *        1. If @p{p_l+ovt} is greater than @p{z-p_h}:
 *           1. Return @p{s*huge*huge}.
 * 25. Otherwise, if @p{(j&0x7fffffff)} is greater than or equal to
 *     @p{0x4090cc00}:
 *     1. If @p{((j-0xc090cc00)|i)} is not equal to @p 0:
 *        1. Return @p{s*tiny*tiny}.
 *     2. Otherwise:
 *        1. If @p p_l is less than or equal to @p{z-p_h}:
 *           1. Return @p{s*tiny*tiny}.
 * 26. Set @p i to @p{j&0x7fffffff}.
 * 27. Set @p k to @p{(i>>20)-0x3ff}.
 * 28. Set @p n to @p 0.
 * 29. If @p i is greater than @p{0x3fe00000}:
 *     1. Set @p n to @p{j+(0x00100000>>(k+1))}.
 *     2. Set @p k to @p{((n&0x7fffffff)>>20)-0x3ff}.
 *     3. Set @p t to @p zero.
 *     4. Use the macro @p SET_HIGH_WORD() with the arguments @p t and
 *        @p{n&~(0x000fffff>>k)}.
 *     5. Set @p n to @p{((n&0x000fffff)|0x00100000)>>(20-k)}.
 *     6. If @p j is less than @p 0:
 *        1. Set @p n to @p{-n}.
 *     7. Subtract @p t from @p p_h.
 * 30. Set @p t to @p{p_l+p_h}.
 * 31. Use the macro @p SET_LOW_WORD() with the arguments @p t and @p 0.
 * 32. Set @p u to @p{t*lg2_h}.
 * 33. Set @p v to @p{(p_l-(t-p_h))*lg2+t*lg2_l}.
 * 34. Set @p z to @p{u+v}.
 * 35. Set @p w to @p{v-(z-u)}.
 * 36. Set @p t to @p{z*z}.
 * 37. Set @p t1 to @p{z - t*(P1+t*(P2+t*(P3+t*(P4+t*P5))))}.
 * 38. Set @p r to @p{(z*t1)/(t1-two)-(w+z*w)}.
 * 39. Set @p z to @p{one-(r-z)}.
 * 40. Use the macro @p GET_HIGH_WORD() with the arguments @p j and @p z.
 * 41. Add @p{((int32_t)((uint32_t)n<<20))} to @p j.
 * 42. If @p{(j>>20)} is less than or equal to @p 0:
 *     1. Call @p scalbn() with the arguments @p z and @p n, and store the
 *        result in @p z.
 * 43. Otherwise:
 *     1. Use the macro @p SET_HIGH_WORD() with the arguments @p z and @p j.
 * 44. Return @p{s*z}.
 *
 * @calls
 * - @p{__ieee754_sqrt()}
 * - fabs()
 * - scalbn()
 */
double
__ieee754_pow(double x, double y)
{
	double z,ax,z_h,z_l,p_h,p_l;
	double yy1,t1,t2,r,s,t,u,v,w;
	int32_t i,j,k,yisint,n;
	int32_t hx,hy,ix,iy;
	uint32_t lx,ly;

	EXTRACT_WORDS(hx,lx,x);
	EXTRACT_WORDS(hy,ly,y);
	ix = hx&0x7fffffff;  iy = hy&0x7fffffff;

    /* y==zero: x**0 = 1 */
	if((iy|ly)==0) return one;

    /* +-NaN return x+y */
	if(ix > 0x7ff00000 || ((ix==0x7ff00000)&&(lx!=0)) ||
	   iy > 0x7ff00000 || ((iy==0x7ff00000)&&(ly!=0)))
		return x+y;

    /* determine if y is an odd int when x < 0
     * yisint = 0	... y is not an integer
     * yisint = 1	... y is an odd int
     * yisint = 2	... y is an even int
     */
	yisint  = 0;
	if(hx<0) {
	    if(iy>=0x43400000) yisint = 2; /* even integer y */
	    else if(iy>=0x3ff00000) {
		k = (iy>>20)-0x3ff;	   /* exponent */
		if(k>20) {
		    j = ly>>(52-k);
		    if((uint32_t)(j<<(52-k))==ly) yisint = 2-(j&1);
		} else if(ly==0) {
		    j = iy>>(20-k);
		    if((j<<(20-k))==iy) yisint = 2-(j&1);
		}
	    }
	}

    /* special value of y */
	if(ly==0) {
	    if (iy==0x7ff00000) {	/* y is +-inf */
	        if(((ix-0x3ff00000)|lx)==0)
		    return  y - y;	/* inf**+-1 is NaN */
	        else if (ix >= 0x3ff00000)/* (|x|>1)**+-inf = inf,0 */
		    return (hy>=0)? y: zero;
	        else			/* (|x|<1)**-,+inf = inf,0 */
		    return (hy<0)?-y: zero;
	    }
	    if(iy==0x3ff00000) {	/* y is  +-1 */
		if(hy<0) return one/x; else return x;
	    }
	    if(hy==0x40000000) return x*x; /* y is  2 */
	    if(hy==0x3fe00000) {	/* y is  0.5 */
		if(hx>=0)	/* x >= +0 */
		return __ieee754_sqrt(x);
	    }
	}

	ax   = fabs(x);
    /* special value of x */
	if(lx==0) {
	    if(ix==0x7ff00000||ix==0||ix==0x3ff00000){
		z = ax;			/*x is +-0,+-inf,+-1*/
		if(hy<0) z = one/z;	/* z = (1/|x|) */
		if(hx<0) {
		    if(((ix-0x3ff00000)|yisint)==0) {
			z = (z-z)/(z-z); /* (-1)**non-int is NaN */
		    } else if(yisint==1)
			z = -z;		/* (x<0)**odd = -(|x|**odd) */
		}
		return z;
	    }
	}

	n = (hx>>31)+1;

    /* (x<0)**(non-int) is NaN */
	if((n|yisint)==0) return (x-x)/(x-x);

	s = one; /* s (sign of result -ve**odd) = -1 else = 1 */
	if((n|(yisint-1))==0) s = -one;/* (-ve)**(odd int) */

    /* |y| is huge */
	if(iy>0x41e00000) { /* if |y| > 2**31 */
	    if(iy>0x43f00000){	/* if |y| > 2**64, must o/uflow */
		if(ix<=0x3fefffff) return (hy<0)? huge*huge:tiny*tiny;
		if(ix>=0x3ff00000) return (hy>0)? huge*huge:tiny*tiny;
	    }
	/* over/underflow if x is not close to one */
	    if(ix<0x3fefffff) return (hy<0)? s*huge*huge:s*tiny*tiny;
	    if(ix>0x3ff00000) return (hy>0)? s*huge*huge:s*tiny*tiny;
	/* now |1-x| is tiny <= 2**-20, suffice to compute
	   log(x) by x-x^2/2+x^3/3-x^4/4 */
	    t = ax-one;		/* t has 20 trailing zeros */
	    w = (t*t)*(0.5-t*(0.3333333333333333333333-t*0.25));
	    u = ivln2_h*t;	/* ivln2_h has 21 sig. bits */
	    v = t*ivln2_l-w*ivln2;
	    t1 = u+v;
	    SET_LOW_WORD(t1,0);
	    t2 = v-(t1-u);
	} else {
	    double ss,s2,s_h,s_l,t_h,t_l;
	    n = 0;
	/* take care subnormal number */
	    if(ix<0x00100000)
		{ax *= two53; n -= 53; GET_HIGH_WORD(ix,ax); }
	    n  += ((ix)>>20)-0x3ff;
	    j  = ix&0x000fffff;
	/* determine interval */
	    ix = j|0x3ff00000;		/* normalize ix */
	    if(j<=0x3988E) k=0;		/* |x|<sqrt(3/2) */
	    else if(j<0xBB67A) k=1;	/* |x|<sqrt(3)   */
	    else {k=0;n+=1;ix -= 0x00100000;}
	    SET_HIGH_WORD(ax,ix);

	/* compute ss = s_h+s_l = (x-1)/(x+1) or (x-1.5)/(x+1.5) */
	    u = ax-bp[k];		/* bp[0]=1.0, bp[1]=1.5 */
	    v = one/(ax+bp[k]);
	    ss = u*v;
	    s_h = ss;
	    SET_LOW_WORD(s_h,0);
	/* t_h=ax+bp[k] High */
	    t_h = zero;
	    SET_HIGH_WORD(t_h,((ix>>1)|0x20000000)+0x00080000+(k<<18));
	    t_l = ax - (t_h-bp[k]);
	    s_l = v*((u-s_h*t_h)-s_h*t_l);
	/* compute log(ax) */
	    s2 = ss*ss;
	    r = s2*s2*(L1+s2*(L2+s2*(L3+s2*(L4+s2*(L5+s2*L6)))));
	    r += s_l*(s_h+ss);
	    s2  = s_h*s_h;
	    t_h = 3.0+s2+r;
	    SET_LOW_WORD(t_h,0);
	    t_l = r-((t_h-3.0)-s2);
	/* u+v = ss*(1+...) */
	    u = s_h*t_h;
	    v = s_l*t_h+t_l*ss;
	/* 2/(3log2)*(ss+...) */
	    p_h = u+v;
	    SET_LOW_WORD(p_h,0);
	    p_l = v-(p_h-u);
	    z_h = cp_h*p_h;		/* cp_h+cp_l = 2/(3*log2) */
	    z_l = cp_l*p_h+p_l*cp+dp_l[k];
	/* log2(ax) = (ss+..)*2/(3*log2) = n + dp_h + z_h + z_l */
	    t = (double)n;
	    t1 = (((z_h+z_l)+dp_h[k])+t);
	    SET_LOW_WORD(t1,0);
	    t2 = z_l-(((t1-t)-dp_h[k])-z_h);
	}

    /* split up y into yy1+y2 and compute (yy1+y2)*(t1+t2) */
	yy1  = y;
	SET_LOW_WORD(yy1,0);
	p_l = (y-yy1)*t1+y*t2;
	p_h = yy1*t1;
	z = p_l+p_h;
	EXTRACT_WORDS(j,i,z);
	if (j>=0x40900000) {				/* z >= 1024 */
	    if(((j-0x40900000)|i)!=0)			/* if z > 1024 */
		return s*huge*huge;			/* overflow */
	    else {
		if(p_l+ovt>z-p_h) return s*huge*huge;	/* overflow */
	    }
	} else if((j&0x7fffffff)>=0x4090cc00 ) {	/* z <= -1075 */
	    if(((j-0xc090cc00)|i)!=0) 		/* z < -1075 */
		return s*tiny*tiny;		/* underflow */
	    else {
		if(p_l<=z-p_h) return s*tiny*tiny;	/* underflow */
	    }
	}
    /*
     * compute 2**(p_h+p_l)
     */
	i = j&0x7fffffff;
	k = (i>>20)-0x3ff;
	n = 0;
	if(i>0x3fe00000) {		/* if |z| > 0.5, set n = [z+0.5] */
	    n = j+(0x00100000>>(k+1));
	    k = ((n&0x7fffffff)>>20)-0x3ff;	/* new k for n */
	    t = zero;
	    SET_HIGH_WORD(t,n&~(0x000fffff>>k));
	    n = ((n&0x000fffff)|0x00100000)>>(20-k);
	    if(j<0) n = -n;
	    p_h -= t;
	}
	t = p_l+p_h;
	SET_LOW_WORD(t,0);
	u = t*lg2_h;
	v = (p_l-(t-p_h))*lg2+t*lg2_l;
	z = u+v;
	w = v-(z-u);
	t  = z*z;
	t1  = z - t*(P1+t*(P2+t*(P3+t*(P4+t*P5))));
	r  = (z*t1)/(t1-two)-(w+z*w);
	z  = one-(r-z);
	GET_HIGH_WORD(j,z);
	j += ((int32_t)((uint32_t)n<<20));
	if((j>>20)<=0) z = scalbn(z,n);	/* subnormal output */
	else SET_HIGH_WORD(z,j);
	return s*z;
}
