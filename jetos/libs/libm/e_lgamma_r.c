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
 * Modified by Kirill Brazhnikov, 2026-12-18: __ieee754_lgamma_r() stores -1 at
 * signgamp for -0, the sign of the gamma function there, as FreeBSD's
 * lib/msun/src/e_lgamma_r.c (main, 2813ca7d2514) does; high and low level
 * requirements of sin_pi() and __ieee754_lgamma_r().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)er_lgamma.c 5.1 93/09/24 */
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
 * sin_pi() and @p{__ieee754_lgamma_r()} of libm (fdlibm, from
 * Sun Microsystems).
 */
/* __ieee754_lgamma_r(x, signgamp)
 * Reentrant version of the logarithm of the Gamma function
 * with user provide pointer for the sign of Gamma(x).
 *
 * Method:
 *   1. Argument Reduction for 0 < x <= 8
 * 	Since gamma(1+s)=s*gamma(s), for x in [0,8], we may
 * 	reduce x to a number in [1.5,2.5] by
 * 		lgamma(1+s) = log(s) + lgamma(s)
 *	for example,
 *		lgamma(7.3) = log(6.3) + lgamma(6.3)
 *			    = log(6.3*5.3) + lgamma(5.3)
 *			    = log(6.3*5.3*4.3*3.3*2.3) + lgamma(2.3)
 *   2. Polynomial approximation of lgamma around its
 *	minimun ymin=1.461632144968362245 to maintain monotonicity.
 *	On [ymin-0.23, ymin+0.27] (i.e., [1.23164,1.73163]), use
 *		Let z = x-ymin;
 *		lgamma(x) = -1.214862905358496078218 + z^2*poly(z)
 *	where
 *		poly(z) is a 14 degree polynomial.
 *   2. Rational approximation in the primary interval [2,3]
 *	We use the following approximation:
 *		s = x-2.0;
 *		lgamma(x) = 0.5*s + s*P(s)/Q(s)
 *	with accuracy
 *		|P/Q - (lgamma(x)-0.5s)| < 2**-61.71
 *	Our algorithms are based on the following observation
 *
 *                             zeta(2)-1    2    zeta(3)-1    3
 * lgamma(2+s) = s*(1-Euler) + --------- * s  -  --------- * s  + ...
 *                                 2                 3
 *
 *	where Euler = 0.5771... is the Euler constant, which is very
 *	close to 0.5.
 *
 *   3. For x>=8, we have
 *	lgamma(x)~(x-0.5)log(x)-x+0.5*log(2pi)+1/(12x)-1/(360x**3)+....
 *	(better formula:
 *	   lgamma(x)~(x-0.5)*(log(x)-1)-.5*(log(2pi)-1) + ...)
 *	Let z = 1/x, then we approximation
 *		f(z) = lgamma(x) - (x-0.5)(log(x)-1)
 *	by
 *	  			    3       5             11
 *		w = w0 + w1*z + w2*z  + w3*z  + ... + w6*z
 *	where
 *		|w - f(z)| < 2**-58.74
 *
 *   4. For negative x, since (G is gamma function)
 *		-x*G(-x)*G(x) = pi/sin(pi*x),
 * 	we have
 * 		G(x) = pi/(sin(pi*x)*(-x)*G(-x))
 *	since G(-x) is positive, sign(G(x)) = sign(sin(pi*x)) for x<0
 *	Hence, for x<0, signgam = sign(sin(pi*x)) and
 *		lgamma(x) = log(|Gamma(x)|)
 *			  = log(pi/(|x*sin(pi*x)|)) - lgamma(-x);
 *	Note: one should avoid compute pi*(-x) directly in the
 *	      computation of sin(pi*(-x)).
 *
 *   5. Special Cases
 *		lgamma(2+s) ~ s*(1-Euler) for tiny s
 *		lgamma(1)=lgamma(2)=0
 *		lgamma(x) ~ -log(x) for tiny x
 *		lgamma(0) = lgamma(inf) = inf
 *	 	lgamma(-integer) = +-inf
 *
 */

#include <math.h>
#include "math_private.h"

static const double
two52 = 4.50359962737049600000e+15, /* 0x43300000, 0x00000000 */
half = 5.00000000000000000000e-01, /* 0x3FE00000, 0x00000000 */
one = 1.00000000000000000000e+00, /* 0x3FF00000, 0x00000000 */
pi = 3.14159265358979311600e+00, /* 0x400921FB, 0x54442D18 */
a0 = 7.72156649015328655494e-02, /* 0x3FB3C467, 0xE37DB0C8 */
a1 = 3.22467033424113591611e-01, /* 0x3FD4A34C, 0xC4A60FAD */
a2 = 6.73523010531292681824e-02, /* 0x3FB13E00, 0x1A5562A7 */
a3 = 2.05808084325167332806e-02, /* 0x3F951322, 0xAC92547B */
a4 = 7.38555086081402883957e-03, /* 0x3F7E404F, 0xB68FEFE8 */
a5 = 2.89051383673415629091e-03, /* 0x3F67ADD8, 0xCCB7926B */
a6 = 1.19270763183362067845e-03, /* 0x3F538A94, 0x116F3F5D */
a7 = 5.10069792153511336608e-04, /* 0x3F40B6C6, 0x89B99C00 */
a8 = 2.20862790713908385557e-04, /* 0x3F2CF2EC, 0xED10E54D */
a9 = 1.08011567247583939954e-04, /* 0x3F1C5088, 0x987DFB07 */
a10 = 2.52144565451257326939e-05, /* 0x3EFA7074, 0x428CFA52 */
a11 = 4.48640949618915160150e-05, /* 0x3F07858E, 0x90A45837 */
tc = 1.46163214496836224576e+00, /* 0x3FF762D8, 0x6356BE3F */
tf = -1.21486290535849611461e-01, /* 0xBFBF19B9, 0xBCC38A42 */
/* tt = -(tail of tf) */
tt = -3.63867699703950536541e-18, /* 0xBC50C7CA, 0xA48A971F */
t0 = 4.83836122723810047042e-01, /* 0x3FDEF72B, 0xC8EE38A2 */
t1 = -1.47587722994593911752e-01, /* 0xBFC2E427, 0x8DC6C509 */
t2 = 6.46249402391333854778e-02, /* 0x3FB08B42, 0x94D5419B */
t3 = -3.27885410759859649565e-02, /* 0xBFA0C9A8, 0xDF35B713 */
t4 = 1.79706750811820387126e-02, /* 0x3F9266E7, 0x970AF9EC */
t5 = -1.03142241298341437450e-02, /* 0xBF851F9F, 0xBA91EC6A */
t6 = 6.10053870246291332635e-03, /* 0x3F78FCE0, 0xE370E344 */
t7 = -3.68452016781138256760e-03, /* 0xBF6E2EFF, 0xB3E914D7 */
t8 = 2.25964780900612472250e-03, /* 0x3F6282D3, 0x2E15C915 */
t9 = -1.40346469989232843813e-03, /* 0xBF56FE8E, 0xBF2D1AF1 */
t10 = 8.81081882437654011382e-04, /* 0x3F4CDF0C, 0xEF61A8E9 */
t11 = -5.38595305356740546715e-04, /* 0xBF41A610, 0x9C73E0EC */
t12 = 3.15632070903625950361e-04, /* 0x3F34AF6D, 0x6C0EBBF7 */
t13 = -3.12754168375120860518e-04, /* 0xBF347F24, 0xECC38C38 */
t14 = 3.35529192635519073543e-04, /* 0x3F35FD3E, 0xE8C2D3F4 */
u0 = -7.72156649015328655494e-02, /* 0xBFB3C467, 0xE37DB0C8 */
u1 = 6.32827064025093366517e-01, /* 0x3FE4401E, 0x8B005DFF */
u2 = 1.45492250137234768737e+00, /* 0x3FF7475C, 0xD119BD6F */
u3 = 9.77717527963372745603e-01, /* 0x3FEF4976, 0x44EA8450 */
u4 = 2.28963728064692451092e-01, /* 0x3FCD4EAE, 0xF6010924 */
u5 = 1.33810918536787660377e-02, /* 0x3F8B678B, 0xBF2BAB09 */
v1 = 2.45597793713041134822e+00, /* 0x4003A5D7, 0xC2BD619C */
v2 = 2.12848976379893395361e+00, /* 0x40010725, 0xA42B18F5 */
v3 = 7.69285150456672783825e-01, /* 0x3FE89DFB, 0xE45050AF */
v4 = 1.04222645593369134254e-01, /* 0x3FBAAE55, 0xD6537C88 */
v5 = 3.21709242282423911810e-03, /* 0x3F6A5ABB, 0x57D0CF61 */
s0 = -7.72156649015328655494e-02, /* 0xBFB3C467, 0xE37DB0C8 */
s1 = 2.14982415960608852501e-01, /* 0x3FCB848B, 0x36E20878 */
s2 = 3.25778796408930981787e-01, /* 0x3FD4D98F, 0x4F139F59 */
s3 = 1.46350472652464452805e-01, /* 0x3FC2BB9C, 0xBEE5F2F7 */
s4 = 2.66422703033638609560e-02, /* 0x3F9B481C, 0x7E939961 */
s5 = 1.84028451407337715652e-03, /* 0x3F5E26B6, 0x7368F239 */
s6 = 3.19475326584100867617e-05, /* 0x3F00BFEC, 0xDD17E945 */
r1 = 1.39200533467621045958e+00, /* 0x3FF645A7, 0x62C4AB74 */
r2 = 7.21935547567138069525e-01, /* 0x3FE71A18, 0x93D3DCDC */
r3 = 1.71933865632803078993e-01, /* 0x3FC601ED, 0xCCFBDF27 */
r4 = 1.86459191715652901344e-02, /* 0x3F9317EA, 0x742ED475 */
r5 = 7.77942496381893596434e-04, /* 0x3F497DDA, 0xCA41A95B */
r6 = 7.32668430744625636189e-06, /* 0x3EDEBAF7, 0xA5B38140 */
w0 = 4.18938533204672725052e-01, /* 0x3FDACFE3, 0x90C97D69 */
w1 = 8.33333333333329678849e-02, /* 0x3FB55555, 0x5555553B */
w2 = -2.77777777728775536470e-03, /* 0xBF66C16C, 0x16B02E5C */
w3 = 7.93650558643019558500e-04, /* 0x3F4A019F, 0x98CF38B6 */
w4 = -5.95187557450339963135e-04, /* 0xBF4380CB, 0x8C0FE741 */
w5 = 8.36339918996282139126e-04, /* 0x3F4B67BA, 0x4CDAD5D1 */
w6 = -1.63092934096575273989e-03; /* 0xBF5AB89D, 0x0B9E43E4 */

static const double zero = 0.00000000000000000000e+00;

/**
 * @funcname sin_pi
 *
 * @description
 * Computes the sine of pi times @p x, for a negative @p x of magnitude less
 * than 2 raised to the power 52: it reduces @p x modulo 2 first, exactly, and
 * computes the sine or the cosine of pi times the remainder with the kernels;
 * @p{__ieee754_lgamma_r()} calls it for a negative argument.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The sine of pi times x, -0 for an integer x.
 *
 * @globals
 * @table
 * @row{one, const double, A constant of the algorithm}
 * @row{pi, const double, A constant of the algorithm}
 * @row{two52, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int, The high word of x}
 * @row{n, int, The low word of z}
 * @row{y, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_01}: If @p x is negative, finite and not
 *   an integer, @p sin_pi() shall return the sine of pi times @p x within 2 ulp
 *   of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_01, LLRQ_LIBM_E_LGAMMA_R_SIN_PI_02,
 *     LLRQ_LIBM_E_LGAMMA_R_SIN_PI_06, LLRQ_LIBM_E_LGAMMA_R_SIN_PI_07,
 *     LLRQ_LIBM_E_LGAMMA_R_SIN_PI_08, LLRQ_LIBM_E_LGAMMA_R_SIN_PI_09,
 *     LLRQ_LIBM_E_LGAMMA_R_SIN_PI_10, LLRQ_LIBM_E_LGAMMA_R_SIN_PI_11}
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_02}: If @p x is a negative integer,
 *   @p sin_pi() shall return -0.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_03, LLRQ_LIBM_E_LGAMMA_R_SIN_PI_04,
 *     LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05, LLRQ_LIBM_E_LGAMMA_R_SIN_PI_06,
 *     LLRQ_LIBM_E_LGAMMA_R_SIN_PI_08, LLRQ_LIBM_E_LGAMMA_R_SIN_PI_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_01}: If @p ix, the high word of @p x
 *   without its sign bit, is less than @p{0x3fd00000}, @p sin_pi() shall call
 *   @p{__kernel_sin()} once with @p{pi * x}, @p zero and 0, and return its
 *   result.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_01}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_02}: If @p ix is at least @p{0x3fd00000}
 *   and @p floor() returns a value other than @p{-x} when called with @p{-x},
 *   @p sin_pi() shall call @p floor() a second time, with @p h equal to
 *   @p{-x * 0.5}, set @p y to @p{2.0 * (h - f)}, with @p f the result, and @p n
 *   to @p{(int) (y * 4.0)}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_01}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_03}: If @p ix is at least
 *   @p{0x3fd00000}, @p floor() returns @p{-x} when called with @p{-x} and @p ix
 *   is at least @p{0x43400000}, @p sin_pi() shall set @p y to @p zero and @p n
 *   to 0.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_02}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_04}: If and only if @p ix is at least
 *   @p{0x3fd00000} and less than @p{0x43300000} and @p floor() returns @p{-x}
 *   when called with @p{-x}, @p sin_pi() shall set @p z to @p{-x + two52}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_02}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05}: If @p ix is at least @p{0x3fd00000}
 *   and less than @p{0x43400000} and @p floor() returns @p{-x} when called with
 *   @p{-x}, @p sin_pi() shall set @p y to bit 0 of the low word of @p z, @p z
 *   being @p{-x} if @p ix is at least @p{0x43300000}, and @p n to that bit
 *   shifted left by 2.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_02}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_06}: If @p ix is at least @p{0x3fd00000}
 *   and @p n is 0, @p sin_pi() shall call @p{__kernel_sin()} once with
 *   @p{pi * y}, @p zero and 0, and set @p y to its result.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_01,
 *     HLRQ_LIBM_E_LGAMMA_R_SIN_PI_02}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_07}: If @p ix is at least @p{0x3fd00000}
 *   and @p n is 1 or 2, @p sin_pi() shall call @p{__kernel_cos()} once with
 *   @p{pi * (0.5 - y)} and @p zero, and set @p y to its result.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_01}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_08}: If @p ix is at least @p{0x3fd00000}
 *   and @p n is 3 or 4, @p sin_pi() shall call @p{__kernel_sin()} once with
 *   @p{pi * (one - y)}, @p zero and 0, and set @p y to its result.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_01,
 *     HLRQ_LIBM_E_LGAMMA_R_SIN_PI_02}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_09}: If @p ix is at least @p{0x3fd00000}
 *   and @p n is 5 or 6, @p sin_pi() shall call @p{__kernel_cos()} once with
 *   @p{pi * (y - 1.5)} and @p zero, and set @p y to its result negated.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_01}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_10}: If @p ix is at least @p{0x3fd00000}
 *   and @p n is not one of 0 to 6, @p sin_pi() shall call @p{__kernel_sin()}
 *   once with @p{pi * (y - 2.0)}, @p zero and 0, and set @p y to its result.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_01}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_11}: If @p ix is at least
 *   @p{0x3fd00000}, @p sin_pi() shall return @p{-y}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R_SIN_PI_01,
 *     HLRQ_LIBM_E_LGAMMA_R_SIN_PI_02}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_01},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_02},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_03},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_04},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_06},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_07},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_08},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_09},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_10},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_11}
 * 2. Keep only the bits @p{0x7fffffff} of @p ix.
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_01},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_02},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_03},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_04},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_06},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_07},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_08},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_09},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_10},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_11}
 * 3. If @p ix is less than @p{0x3fd00000}:
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_01}
 *    1. Call @p{__kernel_sin()} with the arguments @p{pi * x}, @p zero and
 *       @p 0, and return its result.
 * 4. Set @p y to @p{-x}. @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_02},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_03},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_04},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_06},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_07},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_08},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_09},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_10},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_11}
 * 5. Call @p floor() with the argument @p y, and store the result in @p z.
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_02},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_03},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_04},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_06},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_07},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_08},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_09},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_10},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_11}
 * 6. If @p z is not equal to @p{y}: @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_02}
 *    1. Multiply @p y by @p{0.5}.
 *    2. Set @p y to @p{2.0 * (y - floor(y))}.
 *    3. Set @p n to @p{(int) (y * 4.0)}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_03},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_04},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05}
 *    1. If @p ix is greater than or equal to @p{0x43400000}:
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_03}
 *       1. Set @p y to @p zero.
 *       2. Set @p n to @p 0.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_04},
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05}
 *       1. If @p ix is less than @p{0x43300000}:
 *          @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_04}
 *          1. Set @p z to @p{y + two52}.
 *       2. Use the macro @p GET_LOW_WORD() with the arguments @p n and @p z.
 *          @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05}
 *       3. Keep only the bits @p 1 of @p n.
 *          @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05}
 *       4. Set @p y to @p n. @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05}
 *       5. Shift @p n left by @p 2 bits.
 *          @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_05}
 * 8. Depending on @p{n}: @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_06},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_07},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_08},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_09},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_10}
 *    1. Case @p 0: @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_06}
 *       1. Call @p{__kernel_sin()} with the arguments @p{pi * y}, @p zero and
 *          @p 0, and store the result in @p y.
 *       2. Leave the switch.
 *    2. Case @p 1 or @p 2: @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_07}
 *       1. Call @p{__kernel_cos()} with the arguments @p{pi * (0.5 - y)} and
 *          @p zero, and store the result in @p y.
 *       2. Leave the switch.
 *    3. Case @p 3 or @p 4: @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_08}
 *       1. Call @p{__kernel_sin()} with the arguments @p{pi * (one - y)},
 *          @p zero and @p 0, and store the result in @p y.
 *       2. Leave the switch.
 *    4. Case @p 5 or @p 6: @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_09}
 *       1. Set @p y to @p{-__kernel_cos(pi * (y - 1.5),zero)}.
 *       2. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_10}
 *       1. Call @p{__kernel_sin()} with the arguments @p{pi * (y - 2.0)},
 *          @p zero and @p 0, and store the result in @p y.
 *       2. Leave the switch.
 * 9. Return @p{-y}. @llrref{LLRQ_LIBM_E_LGAMMA_R_SIN_PI_11}
 *
 * @calls
 * - `__kernel_sin()`
 * - floor()
 * - `__kernel_cos()`
 */
static
double sin_pi(double x)
{
	double y,z;
	int n,ix;

	GET_HIGH_WORD(ix,x);
	ix &= 0x7fffffff;

	if(ix < 0x3fd00000) {
	    return __kernel_sin(pi * x,zero,0);
	}
	y = -x;		/* x is assume negative */

    /*
     * argument reduction, make sure inexact flag not raised if input
     * is an integer
     */
	z = floor(y);
	if(z != y) {				/* inexact anyway */
	    y *= 0.5;
	    y = 2.0 * (y - floor(y));		/* y = |x| mod 2.0 */
	    n = (int) (y * 4.0);
	} else {
            if(ix >= 0x43400000) {
                y = zero; n = 0;                 /* y must be even */
            } else {
                if(ix < 0x43300000) {
                    z = y + two52;	/* exact */
                }
		GET_LOW_WORD(n,z);
		n &= 1;
                y = n;
                n <<= 2;
            }
        }
	switch (n) {
	    case 0:   y = __kernel_sin(pi * y,zero,0); break;
	    case 1:
	    case 2:   y = __kernel_cos(pi * (0.5 - y),zero); break;
	    case 3:
	    case 4:   y = __kernel_sin(pi * (one - y),zero,0); break;
	    case 5:
	    case 6:   y = -__kernel_cos(pi * (y - 1.5),zero); break;
	    default:  y = __kernel_sin(pi * (y - 2.0),zero,0); break;
	    }
	return -y;
}


/**
 * @funcname __ieee754_lgamma_r
 *
 * @description
 * Computes the natural logarithm of the magnitude of the gamma function of x
 * and stores the sign of the gamma function at @p signgamp: the core of
 * lgamma() and, through a conversion, of lgammaf(). A negative x is reflected:
 * the logarithm is that of pi divided by the magnitude of x times the sine of
 * pi times x, minus the logarithm for @p{-x}.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{signgamp, int *, [out] Where the sign of the gamma function of x is
 *   stored: 1 or -1.}
 * @endtable
 *
 * @return The natural logarithm of the magnitude of the gamma function of x.
 *
 * @globals
 * @table
 * @row{a0, const double, A constant of the algorithm}
 * @row{a1, const double, A constant of the algorithm}
 * @row{a10, const double, A constant of the algorithm}
 * @row{a11, const double, A constant of the algorithm}
 * @row{a2, const double, A constant of the algorithm}
 * @row{a3, const double, A constant of the algorithm}
 * @row{a4, const double, A constant of the algorithm}
 * @row{a5, const double, A constant of the algorithm}
 * @row{a6, const double, A constant of the algorithm}
 * @row{a7, const double, A constant of the algorithm}
 * @row{a8, const double, A constant of the algorithm}
 * @row{a9, const double, A constant of the algorithm}
 * @row{half, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{pi, const double, A constant of the algorithm}
 * @row{r1, const double, A constant of the algorithm}
 * @row{r2, const double, A constant of the algorithm}
 * @row{r3, const double, A constant of the algorithm}
 * @row{r4, const double, A constant of the algorithm}
 * @row{r5, const double, A constant of the algorithm}
 * @row{r6, const double, A constant of the algorithm}
 * @row{s0, const double, A constant of the algorithm}
 * @row{s1, const double, A constant of the algorithm}
 * @row{s2, const double, A constant of the algorithm}
 * @row{s3, const double, A constant of the algorithm}
 * @row{s4, const double, A constant of the algorithm}
 * @row{s5, const double, A constant of the algorithm}
 * @row{s6, const double, A constant of the algorithm}
 * @row{t0, const double, A constant of the algorithm}
 * @row{t1, const double, A constant of the algorithm}
 * @row{t10, const double, A constant of the algorithm}
 * @row{t11, const double, A constant of the algorithm}
 * @row{t12, const double, A constant of the algorithm}
 * @row{t13, const double, A constant of the algorithm}
 * @row{t14, const double, A constant of the algorithm}
 * @row{t2, const double, A constant of the algorithm}
 * @row{t3, const double, A constant of the algorithm}
 * @row{t4, const double, A constant of the algorithm}
 * @row{t5, const double, A constant of the algorithm}
 * @row{t6, const double, A constant of the algorithm}
 * @row{t7, const double, A constant of the algorithm}
 * @row{t8, const double, A constant of the algorithm}
 * @row{t9, const double, A constant of the algorithm}
 * @row{tc, const double, A constant of the algorithm}
 * @row{tf, const double, A constant of the algorithm}
 * @row{tt, const double, A constant of the algorithm}
 * @row{u0, const double, A constant of the algorithm}
 * @row{u1, const double, A constant of the algorithm}
 * @row{u2, const double, A constant of the algorithm}
 * @row{u3, const double, A constant of the algorithm}
 * @row{u4, const double, A constant of the algorithm}
 * @row{u5, const double, A constant of the algorithm}
 * @row{v1, const double, A constant of the algorithm}
 * @row{v2, const double, A constant of the algorithm}
 * @row{v3, const double, A constant of the algorithm}
 * @row{v4, const double, A constant of the algorithm}
 * @row{v5, const double, A constant of the algorithm}
 * @row{w0, const double, A constant of the algorithm}
 * @row{w1, const double, A constant of the algorithm}
 * @row{w2, const double, A constant of the algorithm}
 * @row{w3, const double, A constant of the algorithm}
 * @row{w4, const double, A constant of the algorithm}
 * @row{w5, const double, A constant of the algorithm}
 * @row{w6, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int, The high word of x}
 * @row{i, int, A temporary of the computation}
 * @row{ix, int, The high word of x without the sign bit}
 * @row{lx, int, The low word of x}
 * @row{nadj, double, A temporary of the computation}
 * @row{p, double, A temporary of the computation}
 * @row{p1, double, A temporary of the computation}
 * @row{p2, double, A temporary of the computation}
 * @row{p3, double, A temporary of the computation}
 * @row{q, double, A temporary of the computation}
 * @row{r, double, A temporary of the computation}
 * @row{t, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{y, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01}: If @p x is positive and
 *   finite, and the natural logarithm of the magnitude of the gamma function of
 *   @p x is not greater than the largest finite double,
 *   @p{__ieee754_lgamma_r()} shall return that logarithm within 3 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_13,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_14,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_15,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_16,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_17,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_18,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_19,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_20,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_21,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_22,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_23,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_24,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_25,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_26,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_27,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_28,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_30}
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_02}: If @p x is 1 or 2,
 *   @p{__ieee754_lgamma_r()} shall return +0.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_12,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_30}
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03}: If @p x is +0, -0 or a
 *   negative integer, @p{__ieee754_lgamma_r()} shall return @p{HUGE_VAL} and
 *   raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_04,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_07,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_04}: If @p x is an infinity,
 *   @p{__ieee754_lgamma_r()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_02}
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_05}: If @p x is a NaN,
 *   @p{__ieee754_lgamma_r()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_02}
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06}: If @p x is finite and
 *   the natural logarithm of the magnitude of the gamma function of @p x is
 *   greater than the largest finite double, @p{__ieee754_lgamma_r()} shall
 *   return @p{HUGE_VAL} and raise @p{FE_OVERFLOW}, when the rounding direction
 *   is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_27,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_28,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_30}
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_07}: If @p x is +0,
 *   positive, an infinity, a NaN, a negative integer, or negative with a
 *   positive gamma function, @p{__ieee754_lgamma_r()} shall store 1 in the
 *   object that @p signgamp points to.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01}
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08}: If @p x is -0, or
 *   negative, not an integer and with a negative gamma function,
 *   @p{__ieee754_lgamma_r()} shall store -1 in the object that @p signgamp
 *   points to.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_05,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_11}
 * - @hlrid{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}: If @p x is negative,
 *   finite and not an integer, @p{__ieee754_lgamma_r()} shall return the
 *   natural logarithm of the magnitude of the gamma function of @p x with an
 *   error not greater than 4 ulp of the largest of 1, the magnitude of that
 *   logarithm and the magnitude of the natural logarithm of the magnitude of
 *   the gamma function of @p{-x}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_05,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_10,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_13,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_14,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_15,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_16,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_17,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_18,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_19,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_20,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_21,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_22,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_23,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_24,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_25,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_26,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_27,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_29,
 *     LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_30}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01}:
 *   @p{__ieee754_lgamma_r()} shall store 1 in the object that @p signgamp
 *   points to before it computes the result.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_07}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_02}: If @p ix, the high word
 *   of @p x without its sign bit, is at least @p{0x7ff00000} (@p x is an
 *   infinity or a NaN), @p{__ieee754_lgamma_r()} shall return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_04,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_05}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03}: If and only if @p ix
 *   and @p lx, the low word of @p x, are 0 and @p hx, the high word of @p x, is
 *   less than 0 (@p x is -0), @p{__ieee754_lgamma_r()} shall store -1 in the
 *   object that @p signgamp points to.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_04}: If @p ix and @p lx are
 *   0 (@p x is +0 or -0), @p{__ieee754_lgamma_r()} shall return @p{one / zero}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_05}: If @p ix is less than
 *   @p{0x3b900000}, @p ix or @p lx is not 0 and @p hx is less than 0,
 *   @p{__ieee754_lgamma_r()} shall store -1 in the object that @p signgamp
 *   points to and return the negation of the result of @p{__ieee754_log()}
 *   called once with @p{-x}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06}: If @p ix is less than
 *   @p{0x3b900000}, @p ix or @p lx is not 0 and @p hx is not less than 0,
 *   @p{__ieee754_lgamma_r()} shall return the negation of the result of
 *   @p{__ieee754_log()} called once with @p x.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_07}: If @p ix is at least
 *   @p{0x3b900000} and @p hx is less than 0 and @p ix is at least
 *   @p{0x43300000}, @p{__ieee754_lgamma_r()} shall return @p{one / zero}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08}: If @p ix is at least
 *   @p{0x3b900000} and less than @p{0x43300000} and @p hx is less than 0,
 *   @p{__ieee754_lgamma_r()} shall call @p sin_pi() once with @p x and set @p t
 *   to its result.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}: If @p ix is at least
 *   @p{0x3b900000} and less than @p{0x43300000}, @p hx is less than 0 and @p t
 *   is zero, @p{__ieee754_lgamma_r()} shall return @p{one / zero}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_10}: If @p ix is at least
 *   @p{0x3b900000}, @p hx is less than 0 and @p t is not zero,
 *   @p{__ieee754_lgamma_r()} shall call @p fabs() once with @p{t * x}, set
 *   @p nadj to the result of @p{__ieee754_log()} called once with @p pi divided
 *   by that result, and set @p x to @p{-x}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_11}: If and only if @p ix is
 *   at least @p{0x3b900000}, @p hx is less than 0 and @p t is less than zero,
 *   @p{__ieee754_lgamma_r()} shall store -1 in the object that @p signgamp
 *   points to.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_12}: If @p ix is at least
 *   @p{0x3b900000}, either @p hx is not less than 0 or @p t is not zero, and
 *   the magnitude of @p x is 1 or 2, @p{__ieee754_lgamma_r()} shall set @p r
 *   to 0.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_02}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_13}: If @p ix is at least
 *   @p{0x3b900000} and not greater than @p{0x3feccccc}, either @p hx is not
 *   less than 0 or @p t is not zero, @p{__ieee754_lgamma_r()} shall set @p r to
 *   the negation of the result of @p{__ieee754_log()} called once with @p x.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_14}: If @p ix is at least
 *   @p{0x3FE76944} and not greater than @p{0x3feccccc}, either @p hx is not
 *   less than 0 or @p t is not zero, @p{__ieee754_lgamma_r()} shall set @p y to
 *   @p{one - x} and @p i to 0.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_15}: If @p ix is at least
 *   @p{0x3FCDA661} and less than @p{0x3FE76944}, either @p hx is not less than
 *   0 or @p t is not zero, @p{__ieee754_lgamma_r()} shall set @p y to
 *   @p{x - (tc - one)} and @p i to 1.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_16}: If @p ix is at least
 *   @p{0x3b900000} and less than @p{0x3FCDA661}, either @p hx is not less than
 *   0 or @p t is not zero, @p{__ieee754_lgamma_r()} shall set @p y to @p x and
 *   @p i to 2.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_17}: If @p ix is greater
 *   than @p{0x3feccccc} and less than @p{0x40000000}, either @p hx is not less
 *   than 0 or @p t is not zero, and the magnitude of @p x is not 1,
 *   @p{__ieee754_lgamma_r()} shall set @p r to @p zero.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_18}: If @p ix is at least
 *   @p{0x3FFBB4C3} and less than @p{0x40000000}, either @p hx is not less than
 *   0 or @p t is not zero, @p{__ieee754_lgamma_r()} shall set @p y to @p{2.0 -
 *   x} and @p i to 0.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_19}: If @p ix is at least
 *   @p{0x3FF3B4C4} and less than @p{0x3FFBB4C3}, either @p hx is not less than
 *   0 or @p t is not zero, @p{__ieee754_lgamma_r()} shall set @p y to @p{x -
 *   tc} and @p i to 1.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_20}: If @p ix is greater
 *   than @p{0x3feccccc} and less than @p{0x3FF3B4C4}, either @p hx is not less
 *   than 0 or @p t is not zero, and the magnitude of @p x is not 1,
 *   @p{__ieee754_lgamma_r()} shall set @p y to @p{x - one} and @p i to 2.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_21}: If @p ix is at least
 *   @p{0x3b900000} and less than @p{0x40000000}, either @p hx is not less than
 *   0 or @p t is not zero, the magnitude of @p x is not 1 and @p i is 0,
 *   @p{__ieee754_lgamma_r()} shall set @p z to @p{y * y}, @p p1 to
 *   @p{a0 + z * (a2 + z * (a4 + z * (a6 + z * (a8 + z * a10))))}, @p p2 to
 *   @p{z * (a1 + z * (a3 + z * (a5 + z * (a7 + z * (a9 + z * a11)))))} and @p p
 *   to @p{y * p1 + p2}, and add @p{(p - 0.5 * y)} to @p r.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_22}: If @p ix is at least
 *   @p{0x3b900000} and less than @p{0x40000000}, either @p hx is not less than
 *   0 or @p t is not zero, the magnitude of @p x is not 1 and @p i is 1,
 *   @p{__ieee754_lgamma_r()} shall set @p z to @p{y * y}, @p w to @p{z * y},
 *   @p p1 to @p{t0 + w * (t3 + w * (t6 + w * (t9 + w * t12)))}, @p p2 to
 *   @p{t1 + w * (t4 + w * (t7 + w * (t10 + w * t13)))}, @p p3 to @p{t2 + w *
 *   (t5 + w * (t8 + w * (t11 + w * t14)))} and @p p to @p{z * p1 - (tt - w *
 *   (p2 + y * p3))}, and add @p{(tf + p)} to @p r.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_23}: If @p ix is at least
 *   @p{0x3b900000} and less than @p{0x40000000}, either @p hx is not less than
 *   0 or @p t is not zero, the magnitude of @p x is not 1 and @p i is 2,
 *   @p{__ieee754_lgamma_r()} shall set @p p1 to
 *   @p{y * (u0 + y * (u1 + y * (u2 + y * (u3 + y * (u4 + y * u5)))))} and @p p2
 *   to @p{one + y * (v1 + y * (v2 + y * (v3 + y * (v4 + y * v5))))}, and add
 *   @p{(-0.5 * y + p1 / p2)} to @p r.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_24}: If @p ix is at least
 *   @p{0x40000000} and less than @p{0x40200000}, either @p hx is not less than
 *   0 or @p t is not zero, and the magnitude of @p x is not 2,
 *   @p{__ieee754_lgamma_r()} shall set @p i to @p x converted to an integer,
 *   @p t to @p zero, @p y to @p{x - (double)i}, @p p to
 *   @p{y * (s0 + y * (s1 + y * (s2 + y * (s3 + y * (s4 + y * (s5 + y *
 *   s6))))))}, @p q to @p{one + y * (r1 + y * (r2 + y * (r3 + y * (r4 + y *
 *   (r5 + y * r6)))))}, @p r to @p{half * y + p / q} and @p z to @p one.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_25}: If @p ix is at least
 *   @p{0x40000000} and less than @p{0x40200000}, either @p hx is not less than
 *   0 or @p t is not zero, and the magnitude of @p x is not 2, and @p i is at
 *   least 3 and not greater than 7, @p{__ieee754_lgamma_r()} shall multiply
 *   @p z by @p{(y + k)} for each @p k from 2 to @p{i - 1} and add the result of
 *   @p{__ieee754_log()} called once with @p z to @p r.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_26}: If @p ix is at least
 *   @p{0x40000000} and less than @p{0x40200000}, either @p hx is not less than
 *   0 or @p t is not zero, and the magnitude of @p x is not 2, and @p i is 2,
 *   @p{__ieee754_lgamma_r()} shall leave @p r as it is.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_27}: If @p ix is at least
 *   @p{0x40200000} and less than @p{0x43900000}, either @p hx is not less than
 *   0 or @p t is not zero, @p{__ieee754_lgamma_r()} shall set @p t to the
 *   result of @p{__ieee754_log()} called once with @p x, @p z to @p{one / x},
 *   @p y to @p{z * z}, @p w to @p{w0 + z * (w1 + y * (w2 + y * (w3 + y * (w4 +
 *   y * (w5 + y * w6)))))} and @p r to @p{(x - half) * (t - one) + w}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_28}: If @p ix is at least
 *   @p{0x43900000} and less than @p{0x7ff00000} and @p hx is not less than 0,
 *   @p{__ieee754_lgamma_r()} shall set @p r to @p{x * (__ieee754_log(x) -
 *   one)}, calling @p{__ieee754_log()} once.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_29}: If and only if @p ix is
 *   at least @p{0x3b900000}, @p hx is less than 0 and @p t is not zero,
 *   @p{__ieee754_lgamma_r()} shall set @p r to @p{nadj - r}.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 * - @llrid{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_30}: If @p ix is at least
 *   @p{0x3b900000} and less than @p{0x7ff00000}, either @p hx is not less than
 *   0 or @p t is not zero, @p{__ieee754_lgamma_r()} shall return @p r.
 *   @traced_from{HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_02,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06,
 *     HLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 *
 * @design
 * 1. Set @p nadj to @p 0. @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_10},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_29}
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_02},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_04},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_05},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_07},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_10},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_11},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_12},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_13},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_14},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_15},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_16},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_17},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_18},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_19},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_20},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_21},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_22},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_23},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_24},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_25},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_26},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_27},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_28},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_29},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_30}
 * 3. Set @p{*signgamp} to @p 1.
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01}
 * 4. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_01},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_02},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_04},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_05},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_07},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_10},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_11},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_12},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_13},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_14},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_15},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_16},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_17},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_18},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_19},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_20},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_21},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_22},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_23},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_24},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_25},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_26},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_27},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_28},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_29},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_30}
 * 5. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_02}
 *    1. Return @p{x * x}.
 * 6. If @p{(ix | lx)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_04}
 *    1. If @p hx is less than @p 0:
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_03}
 *       1. Set @p{*signgamp} to @p -1.
 *    2. Return @p{one / zero}.
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_04}
 * 7. If @p ix is less than @p{0x3b900000}:
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_05},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06}
 *    1. If @p hx is less than @p 0:
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_05}
 *       1. Set @p{*signgamp} to @p -1.
 *       2. Return @p{-__ieee754_log(-x)}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_06}
 *       1. Return @p{-__ieee754_log(x)}.
 * 8. If @p hx is less than @p 0:
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_07},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_10},
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_11}
 *    1. If @p ix is greater than or equal to @p{0x43300000}:
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_07}
 *       1. Return @p{one / zero}.
 *    2. Call @p sin_pi() with the argument @p x, and store the result in @p t.
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_08}
 *    3. If @p t is equal to @p{zero}:
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_09}
 *       1. Return @p{one / zero}.
 *    4. Call @p{__ieee754_log()} with the argument @p{pi / fabs(t * x)}, and
 *       store the result in @p nadj.
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_10}
 *    5. If @p t is less than @p{zero}:
 *       @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_11}
 *       1. Set @p{*signgamp} to @p -1.
 *    6. Set @p x to @p{-x}. @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_10}
 * 9. If @p{((ix - 0x3ff00000) | lx)} is equal to @p 0 or @p{((ix -
 *    0x40000000) | lx)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_12}
 *    1. Set @p r to @p 0.
 * 10. Otherwise, if @p ix is less than @p{0x40000000}:
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_13},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_14},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_15},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_16},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_17},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_18},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_19},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_20},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_21},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_22},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_23}
 *     1. If @p ix is less than or equal to @p{0x3feccccc}:
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_13},
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_14},
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_15},
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_16}
 *        1. Set @p r to @p{-__ieee754_log(x)}.
 *           @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_13}
 *        2. If @p ix is greater than or equal to @p{0x3FE76944}:
 *           @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_14}
 *           1. Set @p y to @p{one - x}.
 *           2. Set @p i to @p 0.
 *        3. Otherwise, if @p ix is greater than or equal to @p{0x3FCDA661}:
 *           @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_15}
 *           1. Set @p y to @p{x - (tc - one)}.
 *           2. Set @p i to @p 1.
 *        4. Otherwise: @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_16}
 *           1. Set @p y to @p x.
 *           2. Set @p i to @p 2.
 *     2. Otherwise: @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_17},
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_18},
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_19},
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_20}
 *        1. Set @p r to @p zero.
 *           @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_17}
 *        2. If @p ix is greater than or equal to @p{0x3FFBB4C3}:
 *           @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_18}
 *           1. Set @p y to @p{2.0 - x}.
 *           2. Set @p i to @p 0.
 *        3. Otherwise, if @p ix is greater than or equal to @p{0x3FF3B4C4}:
 *           @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_19}
 *           1. Set @p y to @p{x - tc}.
 *           2. Set @p i to @p 1.
 *        4. Otherwise: @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_20}
 *           1. Set @p y to @p{x - one}.
 *           2. Set @p i to @p 2.
 *     3. Depending on @p{i}:
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_21},
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_22},
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_23}
 *        1. Case @p 0: @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_21}
 *           1. Set @p z to @p{y * y}.
 *           2. Set @p p1 to @p{a0 + z * (a2 + z * (a4 + z * (a6 + z * (a8 + z *
 *              a10))))}.
 *           3. Set @p p2 to @p{z * (a1 + z * (a3 + z * (a5 + z * (a7 + z *
 *              (a9 + z * a11)))))}.
 *           4. Set @p p to @p{y * p1 + p2}.
 *           5. Add @p{(p - 0.5 * y)} to @p r.
 *           6. Leave the switch.
 *        2. Case @p 1: @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_22}
 *           1. Set @p z to @p{y * y}.
 *           2. Set @p w to @p{z * y}.
 *           3. Set @p p1 to @p{t0 + w * (t3 + w * (t6 + w * (t9 + w * t12)))}.
 *           4. Set @p p2 to @p{t1 + w * (t4 + w * (t7 + w * (t10 + w * t13)))}.
 *           5. Set @p p3 to @p{t2 + w * (t5 + w * (t8 + w * (t11 + w * t14)))}.
 *           6. Set @p p to @p{z * p1 - (tt - w * (p2 + y * p3))}.
 *           7. Add @p{(tf + p)} to @p r.
 *           8. Leave the switch.
 *        3. Case @p 2: @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_23}
 *           1. Set @p p1 to @p{y * (u0 + y * (u1 + y * (u2 + y * (u3 + y *
 *              (u4 + y * u5)))))}.
 *           2. Set @p p2 to @p{one + y * (v1 + y * (v2 + y * (v3 + y * (v4 +
 *              y * v5))))}.
 *           3. Add @p{(-0.5 * y + p1 / p2)} to @p r.
 * 11. Otherwise, if @p ix is less than @p{0x40200000}:
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_24},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_25},
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_26}
 *     1. Set @p i to @p{(int)x}.
 *     2. Set @p t to @p zero.
 *     3. Set @p y to @p{x - (double)i}.
 *     4. Set @p p to @p{y * (s0 + y * (s1 + y * (s2 + y * (s3 + y * (s4 + y *
 *        (s5 + y * s6))))))}.
 *     5. Set @p q to @p{one + y * (r1 + y * (r2 + y * (r3 + y * (r4 + y * (r5 +
 *        y * r6)))))}.
 *     6. Set @p r to @p{half * y + p / q}.
 *     7. Set @p z to @p{one}.
 *     8. Depending on @p{i}:
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_25},
 *        @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_26}
 *        1. Case @p 7:
 *           1. Multiply @p z by @p{(y + 6.0)}.
 *        2. Case @p 6:
 *           1. Multiply @p z by @p{(y + 5.0)}.
 *        3. Case @p 5:
 *           1. Multiply @p z by @p{(y + 4.0)}.
 *        4. Case @p 4:
 *           1. Multiply @p z by @p{(y + 3.0)}.
 *        5. Case @p 3:
 *           1. Multiply @p z by @p{(y + 2.0)}.
 *           2. Add @p{__ieee754_log(z)} to @p r.
 *           3. Leave the switch.
 * 12. Otherwise, if @p ix is less than @p{0x43900000}:
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_27}
 *     1. Call @p{__ieee754_log()} with the argument @p x, and store the result
 *        in @p t.
 *     2. Set @p z to @p{one / x}.
 *     3. Set @p y to @p{z * z}.
 *     4. Set @p w to @p{w0 + z * (w1 + y * (w2 + y * (w3 + y * (w4 + y * (w5 +
 *        y * w6)))))}.
 *     5. Set @p r to @p{(x - half) * (t - one) + w}.
 * 13. Otherwise: @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_28}
 *     1. Set @p r to @p{x * (__ieee754_log(x) - one)}.
 * 14. If @p hx is less than @p 0:
 *     @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_29}
 *     1. Set @p r to @p{nadj - r}.
 * 15. Return @p r. @llrref{LLRQ_LIBM_E_LGAMMA_R___IEEE754_LGAMMA_R_30}
 *
 * @calls
 * - `__ieee754_log()`
 * - sin_pi()
 * - fabs()
 */
double
__ieee754_lgamma_r(double x, int *signgamp)
{
	double t,y,z,nadj,p,p1,p2,p3,q,r,w;
	int i,hx,lx,ix;

	nadj = 0;
	EXTRACT_WORDS(hx,lx,x);

    /* purge off +-inf, NaN, +-0, and negative arguments */
	*signgamp = 1;
	ix = hx & 0x7fffffff;
	if(ix >= 0x7ff00000) {
	    return x * x;
	}
	if((ix | lx) == 0) {
	    if(hx < 0) {
		*signgamp = -1;	/* gamma(-0) is -inf */
	    }
	    return one / zero;
	}
	if(ix < 0x3b900000) {	/* |x|<2**-70, return -log(|x|) */
	    if(hx < 0) {
	        *signgamp = -1;
	        return -__ieee754_log(-x);
	    } else {
		return -__ieee754_log(x);
	    }
	}
	if(hx < 0) {
	    if(ix >= 0x43300000) { 	/* |x|>=2**52, must be -integer */
		return one / zero;
	    }
	    t = sin_pi(x);
	    if(t == zero) {
		return one / zero; /* -integer */
	    }
	    nadj = __ieee754_log(pi / fabs(t * x));
	    if(t < zero) {
		*signgamp = -1;
	    }
	    x = -x;
	}

    /* purge off 1 and 2 */
	if((((ix - 0x3ff00000) | lx) == 0) || (((ix - 0x40000000) | lx) == 0)) {
	    r = 0;
	}
    /* for x < 2.0 */
	else if(ix < 0x40000000) {
	    if(ix <= 0x3feccccc) { 	/* lgamma(x) = lgamma(x+1)-log(x) */
		r = -__ieee754_log(x);
		if(ix >= 0x3FE76944) {y = one - x; i = 0;}
		else if(ix >= 0x3FCDA661) {y = x - (tc - one); i = 1;}
	  	else {y = x; i = 2;}
	    } else {
	  	r = zero;
	        if(ix >= 0x3FFBB4C3) {y = 2.0 - x;i = 0;} /* [1.7316,2] */
	        else if(ix >= 0x3FF3B4C4) {y = x - tc;i = 1;} /* [1.23,1.73] */
		else {y = x - one;i = 2;}
	    }
	    switch(i) {
	      case 0:
		z = y * y;
		p1 = a0 + z * (a2 + z * (a4 + z * (a6 + z * (a8 + z * a10))));
		p2 = z * (a1 + z * (a3 + z * (a5 + z * (a7 + z * (a9 +
		    z * a11)))));
		p = y * p1 + p2;
		r += (p - 0.5 * y); break;
	      case 1:
		z = y * y;
		w = z * y;
		/* parallel comp */
		p1 = t0 + w * (t3 + w * (t6 + w * (t9 + w * t12)));
		p2 = t1 + w * (t4 + w * (t7 + w * (t10 + w * t13)));
		p3 = t2 + w * (t5 + w * (t8 + w * (t11 + w * t14)));
		p = z * p1 - (tt - w * (p2 + y * p3));
		r += (tf + p); break;
	      case 2:
		p1 = y * (u0 + y * (u1 + y * (u2 + y * (u3 + y * (u4 +
		    y * u5)))));
		p2 = one + y * (v1 + y * (v2 + y * (v3 + y * (v4 + y * v5))));
		r += (-0.5 * y + p1 / p2);
	    }
	}
	else if(ix < 0x40200000) { 			/* x < 8.0 */
	    i = (int)x;
	    t = zero;
	    y = x - (double)i;
	    p = y * (s0 + y * (s1 + y * (s2 + y * (s3 + y * (s4 + y * (s5 +
		y * s6))))));
	    q = one + y * (r1 + y * (r2 + y * (r3 + y * (r4 + y * (r5 +
		y * r6)))));
	    r = half * y + p / q;
	    z = one;	/* lgamma(1+s) = log(s) + lgamma(s) */
	    switch(i) {
	    case 7: z *= (y + 6.0);	/* FALLTHRU */
	    case 6: z *= (y + 5.0);	/* FALLTHRU */
	    case 5: z *= (y + 4.0);	/* FALLTHRU */
	    case 4: z *= (y + 3.0);	/* FALLTHRU */
	    case 3: z *= (y + 2.0);	/* FALLTHRU */
		    r += __ieee754_log(z); break;
	    }
    /* 8.0 <= x < 2**58 */
	} else if (ix < 0x43900000) {
	    t = __ieee754_log(x);
	    z = one / x;
	    y = z * z;
	    w = w0 + z * (w1 + y * (w2 + y * (w3 + y * (w4 + y * (w5 +
		y * w6)))));
	    r = (x - half) * (t - one) + w;
	} else {
    /* 2**58 <= x <= inf */
	    r = x * (__ieee754_log(x) - one);
	}
	if(hx < 0) {
	    r = nadj - r;
	}
	return r;
}
