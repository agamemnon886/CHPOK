/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-23: ported from FreeBSD
 * lib/msun/ld80/e_lgammal_r.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld80/lgammal_r.c: the code for the long double of x86_64 (the
 * 80-bit extended format, whose leading bit is explicit), built for that
 * architecture only, the code for the other format being in
 * libpok/libm/ld128/lgammal_r.c; sin_pil() takes the lower bits of the
 * significand of vz with GET_LDBL_MANL() of math_private.h where FreeBSD took
 * all its words with EXTRACT_LDBL80_WORDS(), whose other words it doesn't use
 * (-Wunused-but-set-variable); lgammal_r(), which libpok doesn't have (it is
 * not in <math.h>), is __ieee754_lgammal_r(), declared in math_private.h for
 * lgammal() (libpok/libm/lgammal.c), as __ieee754_lgamma_r() is for lgamma();
 * ENTERI() and RETURNI(), which do nothing on x86_64 but return, are left out
 * (a plain return) and so is <ieeefp.h>, for i386; the constants of LD80C() and
 * their macros are long doubles initialised with the decimal values, which is
 * what LD80C() gives on x86_64; the space at the end of a line is removed; the
 * file and the functions have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * See e_lgamma_r.c for complete comments.
 *
 * Converted to long double by Steven G. Kargl.
 */

/**
 * @file
 * @p{__ieee754_lgammal_r()} of libm for the long double of x86_64 (FreeBSD
 * msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const volatile double vzero = 0;

static const double
zero = 0,
half = 0.5,
one = 1;

static const long double
pi = 3.14159265358979323851e+00L;
/*
 * Domain y in [0x1p-70, 0.27], range ~[-4.5264e-22, 4.5264e-22]:
 * |(lgamma(2 - y) + y / 2) / y - a(y)| < 2**-70.9
 */
static const long double
a0 = 7.72156649015328606028e-02L,
a1 = 3.22467033424113218889e-01L,
a2 = 6.73523010531979398946e-02L,
a3 = 2.05808084277991211934e-02L,
a4 = 7.38555102796070454026e-03L,
a5 = 2.89051035162703932972e-03L,
a6 = 1.19275351624639999297e-03L,
a7 = 5.09674593842117925320e-04L,
a8 = 2.23109648015769155122e-04L,
a9 = 9.97387167479808509830e-05L,
a10 = 4.37071076331030136818e-05L,
a11 = 2.40813493372040143061e-05L,
a12 = 2.79495621083634031729e-06L,
a13 = 1.10931287015513924136e-05L;
/*
 * Domain x in [tc-0.24, tc+0.28], range ~[-6.1205e-22, 6.1205e-22]:
 * |(lgamma(x) - tf) -  t(x - tc)| < 2**-70.5
 */
static const long double
tc = 1.46163214496836234128e+00L,
tf = -1.21486290535849608093e-01L,
tt = -2.81152980996018785880e-21L,
t0 = 3.40728634996055147231e-21L,
t1 = -1.05833162742737073665e-20L,
t2 = 4.83836122723810583532e-01L,
t3 = -1.47587722994530691476e-01L,
t4 = 6.46249402389135358063e-02L,
t5 = -3.27885410884846056084e-02L,
t6 = 1.79706751150707171293e-02L,
t7 = -1.03142230361450732547e-02L,
t8 = 6.10053603296546099193e-03L,
t9 = -3.68456964904901200152e-03L,
t10 = 2.25976420273774583089e-03L,
t11 = -1.40224943666225639823e-03L,
t12 = 8.78250640744776944887e-04L,
t13 = -5.54255012657716808811e-04L,
t14 = 3.51614951536825927370e-04L,
t15 = -2.23591563824520112236e-04L,
t16 = 1.46562869351659194136e-04L,
t17 = -1.02889866046435680588e-04L,
t18 = 5.39540265505221957652e-05L;
/*
 * Domain y in [-0.1, 0.232], range ~[-8.1938e-22, 8.3815e-22]:
 * |(lgamma(1 + y) + 0.5 * y) / y - u(y) / v(y)| < 2**-71.2
 */
static const long double
u0 = -7.72156649015328606095e-02L,
u1 = 5.94361239198682739769e-01L,
u2 = 1.77492629495841234275e+00L,
u3 = 1.66119622514818078064e+00L,
u4 = 6.47122051417476492989e-01L,
u5 = 9.83903751718671509455e-02L,
u6 = 3.89691687802305743450e-03L,
v1 = 2.95413883330948556544e+00L,
v2 = 3.29039286955665403176e+00L,
v3 = 1.70876276441416471410e+00L,
v4 = 4.12009126299534668571e-01L,
v5 = 3.91822868305682491442e-02L,
v6 = 8.68998648222144351114e-04L;
/*
 * Domain x in (2, 3], range ~[-3.3648e-22, 3.4416e-22]:
 * |(lgamma(y+2) - 0.5 * y) / y - s(y)/r(y)| < 2**-72.3
 * with y = x - 2.
 */
static const long double
s0 = -7.72156649015328606095e-02L,
s1 = 2.07027640921219389860e-01L,
s2 = 3.49085881391362090549e-01L,
s3 = 1.76389518704213357954e-01L,
s4 = 3.77401710862930008071e-02L,
s5 = 3.33566791452943399399e-03L,
s6 = 8.98728786745638844395e-05L,
r1 = 1.49502555796294337722e+00L,
r2 = 8.50323236984473285866e-01L,
r3 = 2.29216312078225806131e-01L,
r4 = 2.96130326586640089145e-02L,
r5 = 1.61334161411590662495e-03L,
r6 = 2.40232770710953450636e-05L,
r7 = -5.34997929289167573510e-08L;
/*
 * Domain z in [8, 0x1p70], range ~[-3.0235e-22, 3.0563e-22]:
 * |lgamma(x) - (x - 0.5) * (log(x) - 1) - w(1/x)| < 2**-71.7
 */
static const long double
w0 = 4.18938533204672741776e-01L,
w1 = 8.33333333333333332678e-02L,
w2 = -2.77777777777760927870e-03L,
w3 = 7.93650793490637233668e-04L,
w4 = -5.95238023926039051268e-04L,
w5 = 8.41733700408000822962e-04L,
w6 = -1.91515849570245136604e-03L,
w7 = 6.22046743903262649294e-03L,
w8 = -2.11370706734662081843e-02L;

/**
 * @funcname sin_pil
 *
 * @description
 * Computes the sine of pi times x, for a negative x of magnitude less than 2
 * raised to the power 63, for the long double of x86_64 (the 80-bit extended
 * format, whose leading bit is explicit): with y = -x, @p{y + 0x1p63} minus
 * @p{0x1p63} is y rounded to an integer, equal to y when y is one; @p{y +
 * 0x1p61} rounds y to a multiple of 1/4, whose lower bits give the octant n of
 * y modulo 2, and y modulo 2 minus n/4 is exact; the sine or the cosine of pi
 * times the rest comes from the kernels. @p{__ieee754_lgammal_r()} calls it for
 * a negative argument.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The sine of pi times x, +0 for an integer x.
 *
 * @globals
 * @table
 * @row{one, const double, 1.0}
 * @row{pi, const long double, pi, rounded to the long double}
 * @row{zero, const double, 0.0}
 * @endtable
 *
 * @locals
 * @table
 * @row{vz, volatile long double, The sum of @p y and a power of 2 that rounds
 *   it}
 * @row{y, long double, The magnitude of @p x, then @p y modulo 2 minus a
 *   multiple of 1/4, then the sine}
 * @row{z, long double, @p y rounded to an integer, then to a multiple of 1/4}
 * @row{n, uint64_t, The lower bits of the significand of @p vz, then the octant
 *   of @p y modulo 2}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}: If @p x is negative, finite,
 *   not an integer and of magnitude less than 2 raised to the power 63,
 *   @p sin_pil() shall return the sine of pi times @p x within 2 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_03,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_04,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_05,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_06,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_07,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_08,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_09,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_10,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_11}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_02}: If @p x is a negative
 *   integer of magnitude less than 2 raised to the power 63, @p sin_pil() shall
 *   return +0.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}: @p sin_pil() shall set @p y
 *   to @p{-x}, @p vz to @p{y + 0x1p63} and @p z to @p{vz - 0x1p63}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_02}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_02}: If @p z is equal to @p y
 *   (@p x is an integer), @p sin_pil() shall return @p zero.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_02}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_03}: If the first @p z is not
 *   equal to @p y, @p sin_pil() shall set @p vz to @p{y + 0x1p61}, @p n to the
 *   lower bits of the significand of @p vz (@p{GET_LDBL_MANL()}) and @p z to
 *   @p{vz - 0x1p61}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_04}: If and only if the first
 *   @p z is not equal to @p y and the second @p z is greater than @p y,
 *   @p sin_pil() shall subtract @p{0.25} from @p z and 1 from @p n.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_05}: If the first @p z is not
 *   equal to @p y, @p sin_pil() shall then set @p n to @p{n & 7} and @p y to
 *   @p{y - z + n * 0.25}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_06}: If the first @p z is not
 *   equal to @p y and @p n is 0, @p sin_pil() shall call @p{__kernel_sinl()}
 *   once with @p{pi * y}, @p zero and 0, and set @p y to its result.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_07}: If the first @p z is not
 *   equal to @p y and @p n is 1 or 2, @p sin_pil() shall call
 *   @p{__kernel_cosl()} once with @p{pi * (0.5 - y)} and @p zero, and set @p y
 *   to its result.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_08}: If the first @p z is not
 *   equal to @p y and @p n is 3 or 4, @p sin_pil() shall call
 *   @p{__kernel_sinl()} once with @p{pi * (one - y)}, @p zero and 0, and set
 *   @p y to its result.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_09}: If the first @p z is not
 *   equal to @p y and @p n is 5 or 6, @p sin_pil() shall call
 *   @p{__kernel_cosl()} once with @p{pi * (y - 1.5)} and @p zero, and set @p y
 *   to its result negated.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_10}: If the first @p z is not
 *   equal to @p y and @p n is 7, @p sin_pil() shall call @p{__kernel_sinl()}
 *   once with @p{pi * (y - 2.0)}, @p zero and 0, and set @p y to its result.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_11}: If the first @p z is not
 *   equal to @p y, @p sin_pil() shall return @p{-y}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 *
 * @design
 * 1. Set @p y to @p{-x}. @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * 2. Set @p vz to @p{y + 0x1p63}.
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * 3. Set @p z to @p{vz - 0x1p63}.
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_01}
 * 4. If @p z is equal to @p{y}: @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_02}
 *    1. Return @p zero.
 * 5. Set @p vz to @p{y + 0x1p61}.
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_03}
 * 6. Use the macro @p{GET_LDBL_MANL()} with the arguments @p n and @p vz.
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_03}
 * 7. Set @p z to @p{vz - 0x1p61}.
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_03}
 * 8. If @p z is greater than @p{y}:
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_04}
 *    1. Subtract @p{0.25} from @p z.
 *    2. Decrement @p n.
 * 9. Keep only the bits @p 7 of @p n.
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_05}
 * 10. Set @p y to @p{y - z + n * 0.25}.
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_05}
 * 11. Depending on @p{n}: @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_06},
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_07},
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_08},
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_09},
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_10}
 *     1. Case @p 0: @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_06}
 *        1. Call @p{__kernel_sinl()} with the arguments @p{pi * y}, @p zero and
 *           @p 0, and store the result in @p y.
 *        2. Leave the switch.
 *     2. Case @p 1 or @p 2: @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_07}
 *        1. Call @p{__kernel_cosl()} with the arguments @p{pi * (0.5 - y)} and
 *           @p zero, and store the result in @p y.
 *        2. Leave the switch.
 *     3. Case @p 3 or @p 4: @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_08}
 *        1. Call @p{__kernel_sinl()} with the arguments @p{pi * (one - y)},
 *           @p zero and @p 0, and store the result in @p y.
 *        2. Leave the switch.
 *     4. Case @p 5 or @p 6: @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_09}
 *        1. Set @p y to @p{-__kernel_cosl(pi * (y - 1.5),zero)}.
 *        2. Leave the switch.
 *     5. Otherwise (default): @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_10}
 *        1. Call @p{__kernel_sinl()} with the arguments @p{pi * (y - 2.0)},
 *           @p zero and @p 0, and store the result in @p y.
 *        2. Leave the switch.
 * 12. Return @p{-y}. @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64_SIN_PIL_11}
 *
 * @calls
 * - `__kernel_sinl()`
 * - `__kernel_cosl()`
 */
static long double
sin_pil(long double x)
{
	volatile long double vz;
	long double y,z;
	uint64_t n;

	y = -x;

	vz = y + 0x1p63;
	z = vz - 0x1p63;
	if (z == y) {
	    return zero;
	}

	vz = y + 0x1p61;
	GET_LDBL_MANL(n,vz);
	z = vz - 0x1p61;
	if (z > y) {
	    z -= 0.25;			/* adjust to round down */
	    n--;
	}
	n &= 7;				/* octant of y mod 2 */
	y = y - z + n * 0.25;		/* y mod 2 */

	switch (n) {
	    case 0:   y = __kernel_sinl(pi * y,zero,0); break;
	    case 1:
	    case 2:   y = __kernel_cosl(pi * (0.5 - y),zero); break;
	    case 3:
	    case 4:   y = __kernel_sinl(pi * (one - y),zero,0); break;
	    case 5:
	    case 6:   y = -__kernel_cosl(pi * (y - 1.5),zero); break;
	    default:  y = __kernel_sinl(pi * (y - 2.0),zero,0); break;
	    }
	return -y;
}


/**
 * @funcname __ieee754_lgammal_r
 *
 * @description
 * Computes the natural logarithm of the magnitude of the gamma function of x
 * and stores the sign of the gamma function at signgamp, for the long double of
 * x86_64 (the 80-bit extended format, whose leading bit is explicit), as the
 * double @p{__ieee754_lgamma_r()} does (FreeBSD's lgammal_r()): -log|x| for a
 * tiny x; for a negative x, the reflection formula, log(pi/|x*sin(pi*x)|) minus
 * the logarithm for -x (the negative integers and the magnitudes from 2 raised
 * to the power 63 on, all integers, give +infinity, dividing by zero); below 2,
 * the polynomial or rational approximations around 1 (the logarithm of x
 * subtracted below 0.9), the minimum tc and 2; below 8, the approximation on
 * [2, 3) and the logarithm of the product (y+2)...(y+i-1); from 8 on, (x -
 * 0.5)*(log(x) - 1) + w(1/x); far above, x*(log(x) - 1). The infinities give
 * +infinity and the NaNs a NaN, with a sign of 1.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{signgamp, int *, [out] Where the sign of the gamma function goes: 1 or
 *   -1.}
 * @endtable
 *
 * @return The natural logarithm of the magnitude of the gamma function of x,
 * +infinity or a NaN.
 *
 * @globals
 * @table
 * @row{a0, const long double, The coefficient of degree 0 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a1, const long double, The coefficient of degree 1 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a10, const long double, The coefficient of degree 10 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a11, const long double, The coefficient of degree 11 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a12, const long double, The coefficient of degree 12 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a13, const long double, The coefficient of degree 13 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a2, const long double, The coefficient of degree 2 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a3, const long double, The coefficient of degree 3 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a4, const long double, The coefficient of degree 4 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a5, const long double, The coefficient of degree 5 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a6, const long double, The coefficient of degree 6 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a7, const long double, The coefficient of degree 7 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a8, const long double, The coefficient of degree 8 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{a9, const long double, The coefficient of degree 9 of the polynomial
 *   approximation of (lgamma(2 - y) + y/2)/y}
 * @row{half, const double, 0.5}
 * @row{one, const double, 1.0}
 * @row{pi, const long double, pi, rounded to the long double}
 * @row{r1, const long double, The coefficient of degree 1 of the denominator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{r2, const long double, The coefficient of degree 2 of the denominator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{r3, const long double, The coefficient of degree 3 of the denominator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{r4, const long double, The coefficient of degree 4 of the denominator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{r5, const long double, The coefficient of degree 5 of the denominator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{r6, const long double, The coefficient of degree 6 of the denominator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{r7, const long double, The coefficient of degree 7 of the denominator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{s0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{s1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{s2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{s3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{s4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{s5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{s6, const long double, The coefficient of degree 6 of the numerator of
 *   the rational approximation of (lgamma(y + 2) - y/2)/y on (0, 1]}
 * @row{t0, const long double, The coefficient of degree 0 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t1, const long double, The coefficient of degree 1 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t10, const long double, The coefficient of degree 10 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t11, const long double, The coefficient of degree 11 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t12, const long double, The coefficient of degree 12 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t13, const long double, The coefficient of degree 13 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t14, const long double, The coefficient of degree 14 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t15, const long double, The coefficient of degree 15 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t16, const long double, The coefficient of degree 16 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t17, const long double, The coefficient of degree 17 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t18, const long double, The coefficient of degree 18 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t2, const long double, The coefficient of degree 2 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t3, const long double, The coefficient of degree 3 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t4, const long double, The coefficient of degree 4 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t5, const long double, The coefficient of degree 5 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t6, const long double, The coefficient of degree 6 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t7, const long double, The coefficient of degree 7 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t8, const long double, The coefficient of degree 8 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{t9, const long double, The coefficient of degree 9 of the polynomial
 *   approximation of lgamma(x) - tf in x - tc}
 * @row{tc, const long double, The point where the gamma function has its
 *   minimum, about 1.4616, rounded}
 * @row{tf, const long double, The logarithm of the gamma function at @p tc,
 *   rounded}
 * @row{tt, const long double, A correction of the constant term of the
 *   approximation around @p tc}
 * @row{u0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{u1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{u2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{u3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{u4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{u5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{u6, const long double, The coefficient of degree 6 of the numerator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{v1, const long double, The coefficient of degree 1 of the denominator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{v2, const long double, The coefficient of degree 2 of the denominator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{v3, const long double, The coefficient of degree 3 of the denominator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{v4, const long double, The coefficient of degree 4 of the denominator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{v5, const long double, The coefficient of degree 5 of the denominator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{v6, const long double, The coefficient of degree 6 of the denominator of
 *   the rational approximation of (lgamma(1 + y) + y/2)/y on [-0.1, 0.232]}
 * @row{vzero, const volatile double, 0, volatile so that @p{one / vzero} is
 *   computed when the function runs, raising the divide-by-zero exception}
 * @row{w0, const long double, The coefficient of degree 0 of the approximation
 *   in 1/x of lgamma(x) - (x - 0.5)*(log(x) - 1) from 8 on}
 * @row{w1, const long double, The coefficient of degree 1 of the approximation
 *   in 1/x of lgamma(x) - (x - 0.5)*(log(x) - 1) from 8 on}
 * @row{w2, const long double, The coefficient of degree 2 of the approximation
 *   in 1/x of lgamma(x) - (x - 0.5)*(log(x) - 1) from 8 on}
 * @row{w3, const long double, The coefficient of degree 3 of the approximation
 *   in 1/x of lgamma(x) - (x - 0.5)*(log(x) - 1) from 8 on}
 * @row{w4, const long double, The coefficient of degree 4 of the approximation
 *   in 1/x of lgamma(x) - (x - 0.5)*(log(x) - 1) from 8 on}
 * @row{w5, const long double, The coefficient of degree 5 of the approximation
 *   in 1/x of lgamma(x) - (x - 0.5)*(log(x) - 1) from 8 on}
 * @row{w6, const long double, The coefficient of degree 6 of the approximation
 *   in 1/x of lgamma(x) - (x - 0.5)*(log(x) - 1) from 8 on}
 * @row{w7, const long double, The coefficient of degree 7 of the approximation
 *   in 1/x of lgamma(x) - (x - 0.5)*(log(x) - 1) from 8 on}
 * @row{w8, const long double, The coefficient of degree 8 of the approximation
 *   in 1/x of lgamma(x) - (x - 0.5)*(log(x) - 1) from 8 on}
 * @row{zero, const double, 0.0}
 * @endtable
 *
 * @locals
 * @table
 * @row{nadj, long double, The logarithm of pi/|t*x|, for a negative @p x}
 * @row{p, long double, A value of an approximation}
 * @row{p1, long double, A part of an approximation}
 * @row{p2, long double, A part of an approximation}
 * @row{q, long double, The denominator of the approximation on [2, 3)}
 * @row{r, long double, The result}
 * @row{t, long double, The sine of pi times @p x, or the logarithm of @p x}
 * @row{w, long double, The approximation from 8 on}
 * @row{y, long double, The reduced argument}
 * @row{z, long double, The square of @p y, a product of factors, or @p{1 / x}}
 * @row{lx, uint64_t, The significand of @p x}
 * @row{i, int, The case of the approximation below 2, or the integer part of
 *   @p x below 8}
 * @row{hx, uint16_t, The bits of the sign and the exponent of @p x}
 * @row{ix, uint16_t, The bits of the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01}: If @p x is
 *   positive and finite, and the natural logarithm of the magnitude of the
 *   gamma function of @p x is not greater than the largest finite long double,
 *   @p{__ieee754_lgammal_r()} shall return that logarithm within 3 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_05,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_13,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_14,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_15,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_16,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_17,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_18,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_19,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_20,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_21,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_22,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_23,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_26,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_27,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_28,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_30}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_02}: If @p x is 1 or
 *   2, @p{__ieee754_lgammal_r()} shall return +0.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_12,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_30}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03}: If @p x is +0,
 *   -0 or a negative integer, @p{__ieee754_lgammal_r()} shall return
 *   @p{HUGE_VALL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_04,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_07,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_04}: If @p x is an
 *   infinity, @p{__ieee754_lgammal_r()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_02}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_05}: If @p x is a
 *   NaN, @p{__ieee754_lgammal_r()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_02}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_06}: If @p x is
 *   finite and the natural logarithm of the magnitude of the gamma function of
 *   @p x is greater than the largest finite long double,
 *   @p{__ieee754_lgammal_r()} shall return @p{HUGE_VALL} and raise
 *   @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_28,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_30}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_07}: If @p x is +0,
 *   positive, an infinity, a NaN, a negative integer, or negative with a
 *   positive gamma function, @p{__ieee754_lgammal_r()} shall store 1 in the
 *   object that @p signgamp points to.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_06}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08}: If @p x is -0,
 *   or negative, not an integer and with a negative gamma function,
 *   @p{__ieee754_lgammal_r()} shall store -1 in the object that @p signgamp
 *   points to.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_11}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}: If @p x is
 *   negative, finite and not an integer, @p{__ieee754_lgammal_r()} shall return
 *   the natural logarithm of the magnitude of the gamma function of @p x with
 *   an error not greater than 4 ulp of the largest of 1, the magnitude of that
 *   logarithm and the magnitude of the natural logarithm of the magnitude of
 *   the gamma function of @p{-x}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_05,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_10,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_13,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_14,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_15,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_16,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_17,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_18,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_19,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_20,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_21,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_22,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_23,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_26,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_27,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_29,
 *     LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_30}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01}:
 *   @p{__ieee754_lgammal_r()} shall set @p hx and @p lx to the words of @p x
 *   (@p{EXTRACT_LDBL80_WORDS()}), store 1 in the object that @p signgamp points
 *   to and set @p ix to @p{hx & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_04,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_05,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_07}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_02}: If @p ix is
 *   @p{0x7fff} (@p x is an infinity or a NaN), @p{__ieee754_lgammal_r()} shall
 *   return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_04,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_05}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03}: If @p ix is not
 *   @p{0x7fff}, @p{__ieee754_lgammal_r()} shall store @p{1 - 2 * (hx >> 15)} in
 *   the object that @p signgamp points to: 1 if the sign bit of @p x is clear,
 *   -1 if it is set.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_07,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_04}: If @p ix is less
 *   than @p{0x3fff - 67} and @p{(ix | lx)} is 0 (@p x is +0 or -0),
 *   @p{__ieee754_lgammal_r()} shall return @p{one / vzero}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_05}: If @p ix is less
 *   than @p{0x3fff - 67} and @p{(ix | lx)} is not 0, @p{__ieee754_lgammal_r()}
 *   shall return the negation of the result of @p logl() called once with the
 *   result of @p fabsl() called once with @p x.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_06}: If @p ix is at
 *   least @p{0x3fff - 67} and the sign bit of @p x is set (@p{hx & 0x8000} is
 *   not 0), @p{__ieee754_lgammal_r()} shall store 1 in the object that
 *   @p signgamp points to.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_07}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_07}: If @p ix is at
 *   least @p{0x3fff + 63} and less than @p{0x7fff} and the sign bit of @p x is
 *   set (@p{hx & 0x8000} is not 0), @p{__ieee754_lgammal_r()} shall return
 *   @p{one / vzero}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08}: If @p ix is at
 *   least @p{0x3fff - 67} and less than @p{0x3fff + 63} and the sign bit of
 *   @p x is set (@p{hx & 0x8000} is not 0), @p{__ieee754_lgammal_r()} shall
 *   call @p sin_pil() once with @p x and set @p t to its result.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}: If @p ix is at
 *   least @p{0x3fff - 67} and less than @p{0x3fff + 63}, the sign bit of @p x
 *   is set (@p{hx & 0x8000} is not 0) and @p t is zero,
 *   @p{__ieee754_lgammal_r()} shall return @p{one / vzero}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_10}: If @p ix is at
 *   least @p{0x3fff - 67}, the sign bit of @p x is set (@p{hx & 0x8000} is
 *   not 0) and @p t is not zero, @p{__ieee754_lgammal_r()} shall call
 *   @p fabsl() once with @p{t * x}, set @p nadj to the result of @p logl()
 *   called once with @p pi divided by that result, and set @p x to @p{-x}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_11}: If and only if
 *   @p ix is at least @p{0x3fff - 67}, the sign bit of @p x is set (@p{hx &
 *   0x8000} is not 0) and @p t is less than zero, @p{__ieee754_lgammal_r()}
 *   shall store -1 in the object that @p signgamp points to.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_12}: If @p ix is at
 *   least @p{0x3fff - 67}, either the sign bit of @p x is clear or @p t is not
 *   zero, @p ix is @p{0x3fff} or @p{0x4000} and @p lx is
 *   @p{0x8000000000000000ULL} (the magnitude of @p x is 1 or 2),
 *   @p{__ieee754_lgammal_r()} shall set @p r to 0.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_02}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_13}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p x,
 *   made positive, is less than @p{8.9999961853027344e-01},
 *   @p{__ieee754_lgammal_r()} shall set @p r to the negation of the result of
 *   @p logl() called once with @p x.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_14}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p x,
 *   made positive, is at least @p{7.3159980773925781e-01} and less than
 *   @p{8.9999961853027344e-01}, @p{__ieee754_lgammal_r()} shall set @p y to
 *   @p{1 - x} and @p i to 0.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_15}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p x,
 *   made positive, is at least @p{2.3163998126983643e-01} and less than
 *   @p{7.3159980773925781e-01}, @p{__ieee754_lgammal_r()} shall set @p y to
 *   @p{x - (tc - 1)} and @p i to 1.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_16}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p x,
 *   made positive, is less than @p{2.3163998126983643e-01},
 *   @p{__ieee754_lgammal_r()} shall set @p y to @p x and @p i to 2.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_17}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p x,
 *   made positive, is at least @p{8.9999961853027344e-01},
 *   @p{__ieee754_lgammal_r()} shall set @p r to 0.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_18}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p x,
 *   made positive, is at least @p{1.7316312789916992e+00},
 *   @p{__ieee754_lgammal_r()} shall set @p y to @p{2 - x} and @p i to 0.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_19}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p x,
 *   made positive, is at least @p{1.2316322326660156e+00} and less than
 *   @p{1.7316312789916992e+00}, @p{__ieee754_lgammal_r()} shall set @p y to
 *   @p{x - tc} and @p i to 1.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_20}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p x,
 *   made positive, is at least @p{8.9999961853027344e-01} and less than
 *   @p{1.2316322326660156e+00}, @p{__ieee754_lgammal_r()} shall set @p y to
 *   @p{x - 1} and @p i to 2.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_21}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p i is
 *   0, @p{__ieee754_lgammal_r()} shall set @p z to @p{y * y}, @p p1 to @p{a0 +
 *   z * (a2 + z * (a4 + z * (a6 + z * (a8 + z * (a10 + z * a12)))))}, @p p2 to
 *   @p{z * (a1 + z * (a3 + z * (a5 + z * (a7 + z * (a9 + z * (a11 + z *
 *   a13))))))} and @p p to @p{y * p1 + p2}, and add @p{p - y / 2} to @p r.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_22}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p i is
 *   1, @p{__ieee754_lgammal_r()} shall set @p p to @p{t0 + y * t1 + tt + y *
 *   y * (t2 + y * (t3 + y * (t4 + y * (t5 + y * (t6 + y * (t7 + y * (t8 + y *
 *   (t9 + y * (t10 + y * (t11 + y * (t12 + y * (t13 + y * (t14 + y * (t15 + y *
 *   (t16 + y * (t17 + y * t18))))))))))))))))} and add @p{tf + p} to @p r.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_23}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is less than @p{0x4000}, either the sign bit
 *   of @p x is clear or @p t is not zero and the magnitude of @p x is not 1 (@p
 *   ix is not @p{0x3fff} or @p lx is not @p{0x8000000000000000ULL}) and @p i is
 *   2, @p{__ieee754_lgammal_r()} shall set @p p1 to @p{y * (u0 + y * (u1 + y *
 *   (u2 + y * (u3 + y * (u4 + y * (u5 + y * u6))))))} and @p p2 to @p{1 + y *
 *   (v1 + y * (v2 + y * (v3 + y * (v4 + y * (v5 + y * v6)))))}, and add @p{p1 /
 *   p2 - y / 2} to @p r.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is at least @p{0x4000} and less than
 *   @p{0x4002}, either the sign bit of @p x is clear or @p t is not zero and
 *   the magnitude of @p x is not 2, @p{__ieee754_lgammal_r()} shall set @p i to
 *   @p x converted to an integer, @p y to @p{x - i}, @p p to @p{y * (s0 + y *
 *   (s1 + y * (s2 + y * (s3 + y * (s4 + y * (s5 + y * s6))))))}, @p q to @p{1 +
 *   y * (r1 + y * (r2 + y * (r3 + y * (r4 + y * (r5 + y * (r6 + y * r7))))))},
 *   @p r to @p{y / 2 + p / q} and @p z to 1.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is at least @p{0x4000} and less than
 *   @p{0x4002}, either the sign bit of @p x is clear or @p t is not zero, the
 *   magnitude of @p x is not 2 and @p i is at least 3 and not greater than 7,
 *   @p{__ieee754_lgammal_r()} shall multiply @p z by @p{(y + k)} for each @p k
 *   from @p{i - 1} down to 2 and add the result of @p logl() called once with
 *   @p z to @p r.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_26}: If @p ix is at
 *   least @p{0x3fff - 67}, @p ix is at least @p{0x4000} and less than
 *   @p{0x4002}, either the sign bit of @p x is clear or @p t is not zero, the
 *   magnitude of @p x is not 2 and @p i is 2, @p{__ieee754_lgammal_r()} shall
 *   leave @p r as it is.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_27}: If @p ix is at
 *   least @p{0x4002} and less than @p{0x3fff + 67} and either the sign bit of
 *   @p x is clear or @p t is not zero, @p{__ieee754_lgammal_r()} shall set @p t
 *   to the result of @p logl() called once with @p x, @p z to @p{one / x}, @p y
 *   to @p{z * z}, @p w to @p{w0 + z * (w1 + y * (w2 + y * (w3 + y * (w4 + y *
 *   (w5 + y * (w6 + y * (w7 + y * w8)))))))} and @p r to @p{(x - half) * (t -
 *   one) + w}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_28}: If @p ix is at
 *   least @p{0x3fff + 67} and less than @p{0x7fff} and the sign bit of @p x is
 *   clear, @p{__ieee754_lgammal_r()} shall set @p r to @p{x * (logl(x) - 1)},
 *   calling @p logl() once.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_06}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_29}: If and only if
 *   @p ix is at least @p{0x3fff - 67}, the sign bit of @p x is set (@p{hx &
 *   0x8000} is not 0) and @p t is not zero, @p{__ieee754_lgammal_r()} shall set
 *   @p r to @p{nadj - r}.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 * - @llrid{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_30}: If @p ix is at
 *   least @p{0x3fff - 67} and less than @p{0x7fff}, and either the sign bit of
 *   @p x is clear or @p t is not zero, @p{__ieee754_lgammal_r()} shall return
 *   @p r.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_02,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_06,
 *     HLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 *
 * @design
 * 1. Use the macro @p{EXTRACT_LDBL80_WORDS()} with the arguments @p hx, @p lx
 *    and @p x. @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_02},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_04},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_05},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_06},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_07},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_10},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_11},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_12},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_13},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_14},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_15},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_16},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_17},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_18},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_19},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_20},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_21},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_22},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_23},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_26},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_27},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_28},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_29},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_30}
 * 2. Store @p 1 in the object that @p signgamp points to.
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01}
 * 3. Set @p ix to @p{hx & 0x7fff}.
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_01}
 * 4. If @p ix is equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_02}
 *    1. Return @p{x * x}.
 * 5. Store @p{1 - 2 * (hx >> 15)} in the object that @p signgamp points to.
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_03}
 * 6. If @p ix is less than @p{0x3fff - 67}:
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_04},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_05}
 *    1. If @p{(ix | lx)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_04}
 *       1. Return @p{one / vzero}.
 *    2. Call @p fabsl() with the argument @p x, call @p logl() with the result,
 *       and return the negation of its result.
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_05}
 * 7. If @p{hx & 0x8000} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_06},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_07},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_10},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_11}
 *    1. Store @p 1 in the object that @p signgamp points to.
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_06}
 *    2. If @p ix is greater than or equal to @p{0x3fff + 63}:
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_07}
 *       1. Return @p{one / vzero}.
 *    3. Call @p sin_pil() with the argument @p x, and store the result in @p t.
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_08}
 *    4. If @p t is equal to @p{zero}:
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_09}
 *       1. Return @p{one / vzero}.
 *    5. Call @p fabsl() with the argument @p{t * x}, call @p logl() with the
 *       argument @p pi divided by the result, and store the result of @p logl()
 *       in @p nadj. @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_10}
 *    6. If @p t is less than @p{zero}:
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_11}
 *       1. Store @p{-1} in the object that @p signgamp points to.
 *    7. Set @p x to @p{-x}.
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_10}
 * 8. If @p ix is equal to @p{0x3fff} or @p{0x4000}, and @p lx is
 *    @p{0x8000000000000000ULL}:
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_12}
 *    1. Set @p r to @p 0.
 * 9. Otherwise, if @p ix is less than @p{0x4000}:
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_13},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_14},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_15},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_16},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_17},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_18},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_19},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_20},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_21},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_22},
 *    @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_23}
 *    1. If @p x is less than @p{8.9999961853027344e-01}:
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_13},
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_14},
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_15},
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_16}
 *       1. Call @p logl() with the argument @p x, and store the negation of the
 *          result in @p r.
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_13}
 *       2. If @p x is greater than or equal to @p{7.3159980773925781e-01}:
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_14}
 *          1. Set @p y to @p{1 - x}.
 *          2. Set @p i to @p 0.
 *       3. Otherwise, if @p x is greater than or equal to
 *          @p{2.3163998126983643e-01}:
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_15}
 *          1. Set @p y to @p{x - (tc - 1)}.
 *          2. Set @p i to @p 1.
 *       4. Otherwise:
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_16}
 *          1. Set @p y to @p x.
 *          2. Set @p i to @p 2.
 *    2. Otherwise: @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_17},
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_18},
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_19},
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_20}
 *       1. Set @p r to @p 0.
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_17}
 *       2. If @p x is greater than or equal to @p{1.7316312789916992e+00}:
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_18}
 *          1. Set @p y to @p{2 - x}.
 *          2. Set @p i to @p 0.
 *       3. Otherwise, if @p x is greater than or equal to
 *          @p{1.2316322326660156e+00}:
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_19}
 *          1. Set @p y to @p{x - tc}.
 *          2. Set @p i to @p 1.
 *       4. Otherwise:
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_20}
 *          1. Set @p y to @p{x - 1}.
 *          2. Set @p i to @p 2.
 *    3. Depending on @p{i}:
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_21},
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_22},
 *       @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_23}
 *       1. Case @p 0:
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_21}
 *          1. Set @p z to @p{y * y}.
 *          2. Set @p p1 to @p{a0 + z * (a2 + z * (a4 + z * (a6 + z * (a8 + z *
 *             (a10 + z * a12)))))}.
 *          3. Set @p p2 to @p{z * (a1 + z * (a3 + z * (a5 + z * (a7 + z * (a9 +
 *             z * (a11 + z * a13))))))}.
 *          4. Set @p p to @p{y * p1 + p2}.
 *          5. Add @p{p - y / 2} to @p r.
 *          6. Leave the switch.
 *       2. Case @p 1:
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_22}
 *          1. Set @p p to @p{t0 + y * t1 + tt + y * y * (t2 + y * (t3 + y *
 *             (t4 + y * (t5 + y * (t6 + y * (t7 + y * (t8 + y * (t9 + y *
 *             (t10 + y * (t11 + y * (t12 + y * (t13 + y * (t14 + y * (t15 + y *
 *             (t16 + y * (t17 + y * t18))))))))))))))))}.
 *          2. Add @p{tf + p} to @p r.
 *          3. Leave the switch.
 *       3. Case @p 2:
 *          @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_23}
 *          1. Set @p p1 to @p{y * (u0 + y * (u1 + y * (u2 + y * (u3 + y * (u4 +
 *             y * (u5 + y * u6))))))}.
 *          2. Set @p p2 to @p{1 + y * (v1 + y * (v2 + y * (v3 + y * (v4 + y *
 *             (v5 + y * v6)))))}.
 *          3. Add @p{p1 / p2 - y / 2} to @p r.
 * 10. Otherwise, if @p ix is less than @p{0x4002}:
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24},
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25},
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_26}
 *     1. Set @p i to @p x converted to an integer.
 *        @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24}
 *     2. Set @p y to @p{x - i}.
 *        @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24}
 *     3. Set @p p to @p{y * (s0 + y * (s1 + y * (s2 + y * (s3 + y * (s4 + y *
 *        (s5 + y * s6))))))}.
 *        @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24}
 *     4. Set @p q to @p{1 + y * (r1 + y * (r2 + y * (r3 + y * (r4 + y * (r5 +
 *        y * (r6 + y * r7))))))}.
 *        @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24}
 *     5. Set @p r to @p{y / 2 + p / q}.
 *        @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24}
 *     6. Set @p z to @p 1.
 *        @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_24}
 *     7. Depending on @p{i}:
 *        @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25},
 *        @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_26}
 *        1. Case @p 7:
 *           @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25}
 *           1. Multiply @p z by @p{(y + 6)}.
 *        2. Case @p 6:
 *           @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25}
 *           1. Multiply @p z by @p{(y + 5)}.
 *        3. Case @p 5:
 *           @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25}
 *           1. Multiply @p z by @p{(y + 4)}.
 *        4. Case @p 4:
 *           @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25}
 *           1. Multiply @p z by @p{(y + 3)}.
 *        5. Case @p 3:
 *           @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_25}
 *           1. Multiply @p z by @p{(y + 2)}.
 *           2. Call @p logl() with the argument @p z, and add the result to
 *              @p r.
 *           3. Leave the switch.
 * 11. Otherwise, if @p ix is less than @p{0x3fff + 67}:
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_27}
 *     1. Call @p logl() with the argument @p x, and store the result in @p t.
 *     2. Set @p z to @p{one / x}.
 *     3. Set @p y to @p{z * z}.
 *     4. Set @p w to @p{w0 + z * (w1 + y * (w2 + y * (w3 + y * (w4 + y * (w5 +
 *        y * (w6 + y * (w7 + y * w8)))))))}.
 *     5. Set @p r to @p{(x - half) * (t - one) + w}.
 * 12. Otherwise: @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_28}
 *     1. Call @p logl() with the argument @p x, and set @p r to @p x times the
 *        result minus 1.
 * 13. If @p{hx & 0x8000} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_29}
 *     1. Set @p r to @p{nadj - r}.
 * 14. Return @p r. @llrref{LLRQ_LIBM_LGAMMAL_R_X86_64___IEEE754_LGAMMAL_R_30}
 *
 * @calls
 * - fabsl()
 * - logl()
 * - sin_pil()
 */
long double
__ieee754_lgammal_r(long double x, int *signgamp)
{
	long double nadj,p,p1,p2,q,r,t,w,y,z;
	uint64_t lx;
	int i;
	uint16_t hx,ix;

	EXTRACT_LDBL80_WORDS(hx,lx,x);

    /* purge +-Inf and NaNs */
	*signgamp = 1;
	ix = hx & 0x7fff;
	if(ix == 0x7fff) {
	    return x * x;
	}

    /* purge +-0 and tiny arguments */
	*signgamp = 1 - 2 * (hx >> 15);
	if(ix < 0x3fff - 67) {		/* |x|<2**-(p+3), return -log(|x|) */
	    if((ix | lx) == 0) {
		return (one / vzero);
	    }
	    return (-logl(fabsl(x)));
	}

    /* purge negative integers and start evaluation for other x < 0 */
	if(hx & 0x8000) {
	    *signgamp = 1;
	    if(ix >= 0x3fff + 63) { /* |x|>=2**(p-1), must be -integer */
		return (one / vzero);
	    }
	    t = sin_pil(x);
	    if(t == zero) {
		return (one / vzero); /* -integer */
	    }
	    nadj = logl(pi / fabsl(t * x));
	    if(t < zero) {
		*signgamp = -1;
	    }
	    x = -x;
	}

    /* purge 1 and 2 */
	if((ix == 0x3fff || ix == 0x4000) && lx == 0x8000000000000000ULL) {
	    r = 0;
	}
    /* for x < 2.0 */
	else if(ix < 0x4000) {
    /*
     * XXX Supposedly, one can use the following information to replace the
     * XXX FP rational expressions.  A similar approach is appropriate
     * XXX for ld128, but one (may need?) needs to consider llx, too.
     *
     * 8.9999961853027344e-01 3ffe e666600000000000
     * 7.3159980773925781e-01 3ffe bb4a200000000000
     * 2.3163998126983643e-01 3ffc ed33080000000000
     * 1.7316312789916992e+00 3fff dda6180000000000
     * 1.2316322326660156e+00 3fff 9da6200000000000
     */
	    if(x < 8.9999961853027344e-01) {
		r = -logl(x);
		if(x >= 7.3159980773925781e-01) {y = 1 - x; i = 0;}
		else if(x >= 2.3163998126983643e-01) {y = x - (tc - 1); i = 1;}
		else {y = x; i = 2;}
	    } else {
		r = 0;
		if(x >= 1.7316312789916992e+00) {y = 2 - x;i = 0;}
		else if(x >= 1.2316322326660156e+00) {y = x - tc;i = 1;}
		else {y = x - 1;i = 2;}
	    }
	    switch(i) {
	      case 0:
		z = y * y;
		p1 = a0 + z * (a2 + z * (a4 + z * (a6 + z * (a8 + z * (a10 +
		    z * a12)))));
		p2 = z * (a1 + z * (a3 + z * (a5 + z * (a7 + z * (a9 +
		    z * (a11 + z * a13))))));
		p = y * p1 + p2;
		r += p - y / 2; break;
	      case 1:
		p = t0 + y * t1 + tt + y * y * (t2 + y * (t3 + y * (t4 +
		    y * (t5 + y * (t6 + y * (t7 + y * (t8 + y * (t9 + y * (t10 +
		    y * (t11 + y * (t12 + y * (t13 + y * (t14 + y * (t15 +
		    y * (t16 + y * (t17 + y * t18))))))))))))))));
		r += tf + p; break;
	      case 2:
		p1 = y * (u0 + y * (u1 + y * (u2 + y * (u3 + y * (u4 + y * (u5 +
		    y * u6))))));
		p2 = 1 + y * (v1 + y * (v2 + y * (v3 + y * (v4 + y * (v5 +
		    y * v6)))));
		r += p1 / p2 - y / 2;
	    }
	}
    /* x < 8.0 */
	else if(ix < 0x4002) {
	    i = x;
	    y = x - i;
	    p = y * (s0 + y * (s1 + y * (s2 + y * (s3 + y * (s4 + y * (s5 +
		y * s6))))));
	    q = 1 + y * (r1 + y * (r2 + y * (r3 + y * (r4 + y * (r5 + y * (r6 +
		y * r7))))));
	    r = y / 2 + p / q;
	    z = 1;	/* lgamma(1+s) = log(s) + lgamma(s) */
	    switch(i) {
	    case 7: z *= (y + 6);		/* FALLTHRU */
	    case 6: z *= (y + 5);		/* FALLTHRU */
	    case 5: z *= (y + 4);		/* FALLTHRU */
	    case 4: z *= (y + 3);		/* FALLTHRU */
	    case 3: z *= (y + 2);		/* FALLTHRU */
		    r += logl(z); break;
	    }
    /* 8.0 <= x < 2**(p+3) */
	} else if (ix < 0x3fff + 67) {
	    t = logl(x);
	    z = one / x;
	    y = z * z;
	    w = w0 + z * (w1 + y * (w2 + y * (w3 + y * (w4 + y * (w5 + y * (w6 +
		y * (w7 + y * w8)))))));
	    r = (x - half) * (t - one) + w;
    /* 2**(p+3) <= x <= inf */
	} else {
	    r = x * (logl(x) - 1);
	}
	if(hx & 0x8000) {
	    r = nadj - r;
	}
	return (r);
}

