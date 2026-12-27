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
 * Created by julien on Sat Jan 31 20:12:07 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-09: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: Doxygen comments for its macros.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>; the
 * code is no longer under POK_NEEDS_LIBMATH, which is always defined (the
 * library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-16: high and low level requirements of
 * __kernel_tan().
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)k_tan.c 5.1 93/09/24 */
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
 * @p{__kernel_tan()} of libm (fdlibm, from Sun Microsystems).
 */

/* __kernel_tan( x, y, k )
 * kernel tan function on [-pi/4, pi/4], pi/4 ~ 0.7854
 * Input x is assumed to be bounded by ~pi/4 in magnitude.
 * Input y is the tail of x.
 * Input k indicates whether tan (if k=1) or
 * -1/tan (if k= -1) is returned.
 *
 * Algorithm
 *	1. Since tan(-x) = -tan(x), we need only to consider positive x.
 *	2. if x < 2^-28 (hx<0x3e300000 0), return x with inexact if x!=0.
 *	3. tan(x) is approximated by a odd polynomial of degree 27 on
 *	   [0,0.67434]
 *		  	         3             27
 *	   	tan(x) ~ x + T1*x + ... + T13*x
 *	   where
 *
 * 	        |tan(x)         2     4            26   |     -59.2
 * 	        |----- - (1+T1*x +T2*x +.... +T13*x    )| <= 2
 * 	        |  x 					|
 *
 *	   Note: tan(x+y) = tan(x) + tan'(x)*y
 *		          ~ tan(x) + (1+x*x)*y
 *	   Therefore, for better accuracy in computing tan(x+y), let
 *		     3      2      2       2       2
 *		r = x *(T2+x *(T3+x *(...+x *(T12+x *T13))))
 *	   then
 *		 		    3    2
 *		tan(x+y) = x + (T1*x + (x *(r+y)+y))
 *
 *      4. For x in [0.67434,pi/4],  let y = pi/4 - x, then
 *		tan(x) = tan(pi/4-y) = (1-tan(y))/(1+tan(y))
 *		       = 1 - 2*(tan(y) - (tan(y)^2)/(1+tan(y)))
 */

#include <math.h>
#include "math_private.h"

static const double xxx[] = {
		 3.33333333333334091986e-01,	/* 3FD55555, 55555563 */
		 1.33333333333201242699e-01,	/* 3FC11111, 1110FE7A */
		 5.39682539762260521377e-02,	/* 3FABA1BA, 1BB341FE */
		 2.18694882948595424599e-02,	/* 3F9664F4, 8406D637 */
		 8.86323982359930005737e-03,	/* 3F8226E3, E96E8493 */
		 3.59207910759131235356e-03,	/* 3F6D6D22, C9560328 */
		 1.45620945432529025516e-03,	/* 3F57DBC8, FEE08315 */
		 5.88041240820264096874e-04,	/* 3F4344D8, F2F26501 */
		 2.46463134818469906812e-04,	/* 3F3026F7, 1A8D1068 */
		 7.81794442939557092300e-05,	/* 3F147E88, A03792A6 */
		 7.14072491382608190305e-05,	/* 3F12B80F, 32F0A7E9 */
		-1.85586374855275456654e-05,	/* BEF375CB, DB605373 */
		 2.59073051863633712884e-05,	/* 3EFB2A70, 74BF7AD4 */
/* one */	 1.00000000000000000000e+00,	/* 3FF00000, 00000000 */
/* pio4 */	 7.85398163397448278999e-01,	/* 3FE921FB, 54442D18 */
/* pio4lo */	 3.06161699786838301793e-17	/* 3C81A626, 33145C07 */
};
/**
 * @name Constants of __kernel_tan()
 * The elements of the array xxx of k_tan.c: the coefficients of the polynomial
 * and three constants.
 * @{
 */

/**
 * @macroname one
 *
 * @description
 * 1.0 (xxx[13]).
 */
#define	one	xxx[13]

/**
 * @macroname pio4
 *
 * @description
 * pi/4 (xxx[14]).
 */
#define	pio4	xxx[14]

/**
 * @macroname pio4lo
 *
 * @description
 * The low part of pi/4 (xxx[15]).
 */
#define	pio4lo	xxx[15]

/**
 * @macroname T
 *
 * @description
 * The coefficients of the polynomial (xxx, T[0] to T[12]).
 */
#define	T	xxx

/** @} */

/**
 * @funcname __kernel_tan
 *
 * @description
 * The kernel tangent of x + y on [-pi/4, pi/4] (y is the tail of x), or -1/tan
 * if iy is -1.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, double, [in] The tail of x.}
 * @row{iy, int, [in] 1 for the tangent, -1 for -1/tangent (or 0 if y is 0).}
 * @endtable
 *
 * @return The tangent, or -1/tangent.
 *
 * @globals
 * @table
 * @row{xxx, const double[16], A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{a, double, A temporary of the computation}
 * @row{hx, int32_t, The high word of x}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{low, uint32_t, The low word of x}
 * @row{r, double, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{t, double, A temporary of the computation}
 * @row{v, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_TAN___KERNEL_TAN_01}: If @p y is 0 or less in magnitude
 *   than half an ulp of @p x, and the magnitude of @p x is not greater than
 *   0x1.921fcp-1 (just above pi/4), and @p iy is 1, @p{__kernel_tan()} shall
 *   return the tangent of @p x + @p y within 1 ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_TAN___KERNEL_TAN_02,
 *     LLRQ_LIBM_K_TAN___KERNEL_TAN_04, LLRQ_LIBM_K_TAN___KERNEL_TAN_05,
 *     LLRQ_LIBM_K_TAN___KERNEL_TAN_06}
 * - @hlrid{HLRQ_LIBM_K_TAN___KERNEL_TAN_02}: If @p y is 0 or less in magnitude
 *   than half an ulp of @p x, and the magnitude of @p x is not greater than
 *   0x1.921fcp-1 (just above pi/4), @p x is not 0 and @p iy is -1,
 *   @p{__kernel_tan()} shall return -1 divided by the tangent of @p x + @p y
 *   within 1 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_TAN___KERNEL_TAN_03,
 *     LLRQ_LIBM_K_TAN___KERNEL_TAN_04, LLRQ_LIBM_K_TAN___KERNEL_TAN_05,
 *     LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * - @hlrid{HLRQ_LIBM_K_TAN___KERNEL_TAN_03}: If @p x is +0 or -0 and @p iy is
 *   1, @p{__kernel_tan()} shall return @p x.
 *   @traced_from{SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_K_TAN___KERNEL_TAN_02}
 * - @hlrid{HLRQ_LIBM_K_TAN___KERNEL_TAN_04}: If @p x is +0 or -0, @p y is 0 and
 *   @p iy is -1, @p{__kernel_tan()} shall return +infinity and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_K_TAN___KERNEL_TAN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_TAN___KERNEL_TAN_01}: If @p ix, the high word of @p x
 *   without its sign bit, is less than @p{0x3e300000} (@p x converted to an int
 *   is then 0), @p{((ix | low) | (iy + 1))} is 0 (@p x is +0 or -0 and @p iy is
 *   -1), @p{__kernel_tan()} shall call @p fabs() once with @p x and return
 *   @p one divided by the result.
 *   @traced_from{HLRQ_LIBM_K_TAN___KERNEL_TAN_04}
 * - @llrid{LLRQ_LIBM_K_TAN___KERNEL_TAN_02}: If @p ix is less than
 *   @p{0x3e300000}, @p{((ix | low) | (iy + 1))} is not 0 and @p iy is 1,
 *   @p{__kernel_tan()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_K_TAN___KERNEL_TAN_01,
 *     HLRQ_LIBM_K_TAN___KERNEL_TAN_03}
 * - @llrid{LLRQ_LIBM_K_TAN___KERNEL_TAN_03}: If @p ix is less than
 *   @p{0x3e300000}, @p{((ix | low) | (iy + 1))} is not 0 and @p iy is not 1,
 *   @p{__kernel_tan()} shall return @p{t + a * (s + t * v)}, with @p w @p{x +
 *   y}, @p z @p w with its low word set to 0, @p v @p{y - (z - x)}, @p a
 *   @p{-one / w}, @p t @p a with its low word set to 0 and @p s @p{one + t *
 *   z}.
 *   @traced_from{HLRQ_LIBM_K_TAN___KERNEL_TAN_02}
 * - @llrid{LLRQ_LIBM_K_TAN___KERNEL_TAN_04}: If and only if @p ix is at least
 *   @p{0x3FE59428}, @p{__kernel_tan()} shall negate @p x and @p y if @p hx is
 *   less than 0, and set @p x to @p{(pio4 - x) + (pio4lo - y)} and @p y to 0.
 *   @traced_from{HLRQ_LIBM_K_TAN___KERNEL_TAN_01,
 *     HLRQ_LIBM_K_TAN___KERNEL_TAN_02}
 * - @llrid{LLRQ_LIBM_K_TAN___KERNEL_TAN_05}: If @p ix is at least
 *   @p{0x3FE59428}, @p{__kernel_tan()} shall return @p{(double) (1 - ((hx >>
 *   30) & 2)) * (v - 2.0 * (x - (w * w / (w + v) - r)))}, with @p v @p iy, @p z
 *   the square of @p x, @p r @p{y + z * (s * (r + v) + y) + T[0] * s} of the
 *   polynomials @p r and @p v of @p{T[1]} to @p{T[12]} in @p z, @p s @p{z * x}
 *   and @p w @p{x + r}.
 *   @traced_from{HLRQ_LIBM_K_TAN___KERNEL_TAN_01,
 *     HLRQ_LIBM_K_TAN___KERNEL_TAN_02}
 * - @llrid{LLRQ_LIBM_K_TAN___KERNEL_TAN_06}: If @p ix is at least
 *   @p{0x3e300000} and less than @p{0x3FE59428} and @p iy is 1,
 *   @p{__kernel_tan()} shall return @p w, @p{x + r}, with @p r as above.
 *   @traced_from{HLRQ_LIBM_K_TAN___KERNEL_TAN_01}
 * - @llrid{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}: If @p ix is at least
 *   @p{0x3e300000} and less than @p{0x3FE59428} and @p iy is not 1,
 *   @p{__kernel_tan()} shall return @p{t + a * (s + t * v)}, with @p w @p{x +
 *   r} and @p r as above, @p z @p w with its low word set to 0, @p v @p{r -
 *   (z - x)}, @p a @p{-1.0 / w}, @p t @p a with its low word set to 0 and @p s
 *   @p{1.0 + t * z}.
 *   @traced_from{HLRQ_LIBM_K_TAN___KERNEL_TAN_02}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_01},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_02},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_03},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_04},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_01},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_02},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_03},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_04},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 3. If @p ix is less than @p{0x3e300000}:
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_01},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_02},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_03}
 *    1. If @p{(int) x} is equal to @p 0:
 *       1. Use the macro @p GET_LOW_WORD() with the arguments @p low and @p x.
 *       2. If @p{((ix | low) | (iy + 1))} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_01}
 *          1. Return @p{one / fabs(x)}.
 *       3. Otherwise:
 *          1. If @p iy is equal to @p 1:
 *             @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_02}
 *             1. Return @p x.
 *          2. Otherwise: @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_03}
 *             1. Set @p z to @p{w = x + y}.
 *             2. Use the macro @p SET_LOW_WORD() with the arguments @p z and
 *                @p 0.
 *             3. Set @p v to @p{y - (z - x)}.
 *             4. Set @p t to @p{a = -one / w}.
 *             5. Use the macro @p SET_LOW_WORD() with the arguments @p t and
 *                @p 0.
 *             6. Set @p s to @p{one + t * z}.
 *             7. Return @p{t + a * (s + t * v)}.
 * 4. If @p ix is greater than or equal to @p{0x3FE59428}:
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_04}
 *    1. If @p hx is less than @p 0:
 *       1. Set @p x to @p{-x}.
 *       2. Set @p y to @p{-y}.
 *    2. Set @p z to @p{pio4 - x}.
 *    3. Set @p w to @p{pio4lo - y}.
 *    4. Set @p x to @p{z + w}.
 *    5. Set @p y to @p{0.0}.
 * 5. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 6. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 7. Set @p r to @p{T[1] + w * (T[3] + w * (T[5] + w * (T[7] + w * (T[9] + w *
 *    T[11]))))}. @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 8. Set @p v to @p{z * (T[2] + w * (T[4] + w * (T[6] + w * (T[8] + w *
 *    (T[10] + w * T[12])))))}. @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 9. Set @p s to @p{z * x}. @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *    @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 10. Set @p r to @p{y + z * (s * (r + v) + y)}.
 *     @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *     @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *     @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 11. Add @p{T[0] * s} to @p r. @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *     @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *     @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 12. Set @p w to @p{x + r}. @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05},
 *     @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06},
 *     @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 * 13. If @p ix is greater than or equal to @p{0x3FE59428}:
 *     @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_05}
 *     1. Set @p v to @p{(double) iy}.
 *     2. Return @p{(double) (1 - ((hx >> 30) & 2)) * (v - 2.0 * (x - (w * w /
 *        (w + v) - r)))}.
 * 14. If @p iy is equal to @p 1: @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_06}
 *     1. Return @p w.
 * 15. Otherwise: @llrref{LLRQ_LIBM_K_TAN___KERNEL_TAN_07}
 *     1. Set @p z to @p w.
 *     2. Use the macro @p SET_LOW_WORD() with the arguments @p z and @p 0.
 *     3. Set @p v to @p{r - (z - x)}.
 *     4. Set @p t to @p{a = -1.0 / w}.
 *     5. Use the macro @p SET_LOW_WORD() with the arguments @p t and @p 0.
 *     6. Set @p s to @p{1.0 + t * z}.
 *     7. Return @p{t + a * (s + t * v)}.
 *
 * @calls
 * - fabs()
 */
double
__kernel_tan(double x, double y, int iy)
{
	double z, r, v, w, s;
	int32_t ix, hx;

	GET_HIGH_WORD(hx, x);	/* high word of x */
	ix = hx & 0x7fffffff;			/* high word of |x| */
	if (ix < 0x3e300000) {			/* x < 2**-28 */
		if ((int) x == 0) {		/* generate inexact */
			uint32_t low;
			GET_LOW_WORD(low, x);
			if(((ix | low) | (iy + 1)) == 0) {
				return one / fabs(x);
			} else {
				if (iy == 1) {
					return x;
				} else { /* compute -1 / (x+y) carefully */
					double a, t;

					z = w = x + y;
					SET_LOW_WORD(z, 0);
					v = y - (z - x);
					t = a = -one / w;
					SET_LOW_WORD(t, 0);
					s = one + t * z;
					return t + a * (s + t * v);
				}
			}
		}
	}
	if (ix >= 0x3FE59428) {	/* |x| >= 0.6744 */
		if (hx < 0) {
			x = -x;
			y = -y;
		}
		z = pio4 - x;
		w = pio4lo - y;
		x = z + w;
		y = 0.0;
	}
	z = x * x;
	w = z * z;
	/*
	 * Break x^5*(T[1]+x^2*T[2]+...) into
	 * x^5(T[1]+x^4*T[3]+...+x^20*T[11]) +
	 * x^5(x^2*(T[2]+x^4*T[4]+...+x^22*[T12]))
	 */
	r = T[1] + w * (T[3] + w * (T[5] + w * (T[7] + w * (T[9] +
		w * T[11]))));
	v = z * (T[2] + w * (T[4] + w * (T[6] + w * (T[8] + w * (T[10] +
		w * T[12])))));
	s = z * x;
	r = y + z * (s * (r + v) + y);
	r += T[0] * s;
	w = x + r;
	if (ix >= 0x3FE59428) {
		v = (double) iy;
		return (double) (1 - ((hx >> 30) & 2)) *
			(v - 2.0 * (x - (w * w / (w + v) - r)));
	}
	if (iy == 1) {
		return w;
	} else {
		/*
		 * if allow error up to 2 ulp, simply return
		 * -1.0 / (x+r) here
		 */
		/* compute -1.0 / (x+r) accurately */
		double a, t;
		z = w;
		SET_LOW_WORD(z, 0);
		v = r - (z - x);	/* z+v = r+x */
		t = a = -1.0 / w;	/* a = -1.0/w */
		SET_LOW_WORD(t, 0);
		s = 1.0 + t * z;
		return t + a * (s + t * v);
	}
}
