/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-23: ported from FreeBSD
 * lib/msun/ld80/s_erfl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as ld80/erfl.c: the code for the long double of x86_64 (the 80-bit extended
 * format, whose leading bit is explicit), built for that architecture only, the
 * code for the other format being in libpok/libm/ld128/erfl.c;
 * GET_LDBL_EXPSIGN() of math_private.h takes the sign and exponent of x where
 * FreeBSD took all its words with EXTRACT_LDBL80_WORDS(), whose other words the
 * functions don't use (-Wunused-but-set-variable); fixed in erfcl(): below 2
 * raised to the power -34 in magnitude, FreeBSD returned 1 - x, which is
 * erfc(x) only below about 2 raised to the power -66 (the next term of the
 * series, about 2x/sqrt(pi), is not negligible above it: errors up to 1.4e8
 * ulp); the threshold is LDBL_ERFC_TINY of libpok/libm/x86_64/_fpmath.h, 2
 * raised to the power -67, and that of erfl() LDBL_ERF_TINY, 2 raised to the
 * power -34 as in FreeBSD; ENTERI() and RETURNI(), which do nothing on x86_64
 * but return, are left out (a plain return) and so is <ieeefp.h>, for i386; the
 * constants of LD80C() and their macros are long doubles initialised with the
 * decimal values, which is what LD80C() gives on x86_64; the space at the end
 * of a line is removed; the file and the functions have Doxygen headers, with
 * their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * See s_erf.c for complete comments.
 *
 * Converted to long double by Steven G. Kargl.
 */

/**
 * @file
 * erfl() and erfcl() of libm for the long double of x86_64 (FreeBSD msun, from
 * fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

/* XXX Prevent compilers from erroneously constant folding: */
static const volatile long double tiny = 0x1p-10000L;

static const double
half = 0.5,
one = 1,
two = 2;
/*
 * In the domain [0, 2**-34], only the first term in the power series
 * expansion of erf(x) is used.  The magnitude of the first neglected
 * terms is less than 2**-102.
 */
static const long double
efx = 1.28379167095512573902e-1L,
efx8 = 1.02703333676410059122e+0L,
/*
 * Domain [0, 0.84375], range ~[-1.423e-22, 1.423e-22]:
 * |(erf(x) - x)/x - pp(x)/qq(x)| < 2**-72.573
 */
pp0 = 1.28379167095512573902e-1L,
pp1 = -3.21140201054840180596e-1L,
pp2 = -3.78893851760347812082e-2L,
pp3 = -7.83032847030604679616e-3L,
pp4 = -3.03765663857082048459e-4L,
pp5 = -1.89266527398167917502e-5L,
qq1 = 4.28310832832310510579e-1L,
qq2 = 8.07896272074540216658e-2L,
qq3 = 8.51579638189385354266e-3L,
qq4 = 5.15746855583604912827e-4L,
qq5 = 1.56492109706256700009e-5L,
qq6 = 1.14435527803073879724e-7L;
static const long double
erx = 8.42700779438018798828e-1L,
/*
 * Domain [0.84375, 1.25], range ~[-8.132e-22, 8.113e-22]:
 * |(erf(x) - erx) - pa(x)/qa(x)| < 2**-71.762
 */
pa0 = 1.35116960705131296711e-8L,
pa1 = 4.15107507167065612570e-1L,
pa2 = -1.15675565215949226989e-1L,
pa3 = 9.80589241379624665791e-2L,
pa4 = 3.71984145558422368847e-2L,
pa5 = -5.05718799340957673661e-3L,
pa6 = 4.08277919612202243721e-3L,
pa7 = 2.11476292145347530794e-4L,
qa1 = 7.21335860303380361298e-1L,
qa2 = 6.24227891731886593333e-1L,
qa3 = 3.06727455774491855801e-1L,
qa4 = 1.32912674218195890535e-1L,
qa5 = 4.55792134233613027584e-2L,
qa6 = 1.01783980070527682680e-2L,
qa7 = 2.19204436518951438183e-3L;
static const long double
/*
 * Domain [1.25,2.85715], range ~[-2.334e-22,2.334e-22]:
 * |log(x*erfc(x)) + x**2 + 0.5625 - ra(x)/sa(x)| < 2**-71.860
 */
ra0 = -9.86494298915814308249e-3L,
ra1 = -7.60510460864878271275e-1L,
ra2 = -1.51754798236892278250e+1L,
ra3 = -1.29237335516455333420e+2L,
ra4 = -5.40871625829510494776e+2L,
ra5 = -1.15194769466026108551e+3L,
ra6 = -1.21767039790249025544e+3L,
ra7 = -5.86618463370624636688e+2L,
ra8 = -1.06838132335777049840e+2L,
ra9 = -4.60303980944467334806e+0L,
sa1 = 2.64077014928547064865e+1L,
sa2 = 2.63217811300123973067e+2L,
sa3 = 1.27639775710344617587e+3L,
sa4 = 3.24251544209971162003e+3L,
sa5 = 4.33883591261332837874e+3L,
sa6 = 2.92697460344182158454e+3L,
sa7 = 8.96670799139389559818e+2L,
sa8 = 1.00084987800048510018e+2L,
sa9 = 2.29591004455459083843e+0L;
/*
 * Domain [2.85715,7], range ~[-8.323e-22,8.390e-22]:
 * |log(x*erfc(x)) + x**2 + 0.5625 - rb(x)/sb(x)| < 2**-70.326
 */
static const long double
rb0 = -9.86494292470284646962e-3L,
rb1 = -8.18804618389296662837e-1L,
rb2 = -1.92879967111618594779e+1L,
rb3 = -1.91940164551245394969e+2L,
rb4 = -8.87508080766577324539e+2L,
rb5 = -1.85271506669474503781e+3L,
rb6 = -1.49569795581333675349e+3L,
rb7 = -2.99641547972948019157e+2L,
sb1 = 3.23169247732868256569e+1L,
sb2 = 3.80593618534539961773e+2L,
sb3 = 2.05776827838541292848e+3L,
sb4 = 5.29031455540062116327e+3L,
sb5 = 6.04730608102312640462e+3L,
sb6 = 2.51260238030767176221e+3L,
sb7 = 2.14459898308561015684e+2L;
/*
 * Domain [7,108], range ~[-4.422e-22,4.422e-22]:
 * |log(x*erfc(x)) + x**2 + 0.5625 - rc(x)/sc(x)| < 2**-70.938
 */
static const long double
/* err = -4.422092275318925082e-22 -70.937689 */
rc0 = -9.86494292470008707260e-3L,
rc1 = -7.44045595049165939261e-1L,
rc2 = -1.36970155085888424425e+1L,
rc3 = -9.09816453742625888546e+1L,
rc4 = -2.15587750997584074147e+2L,
rc5 = -1.27161142938347796666e+2L,
sc1 = 2.47386727842204312937e+1L,
sc2 = 1.97941248254913378865e+2L,
sc3 = 6.01222441484087787522e+2L,
sc4 = 6.14970430845978077827e+2L,
sc5 = 1.24027318931184605891e+2L;

/**
 * @funcname erfl
 *
 * @description
 * Computes the error function of x (C standard), for the long double of x86_64
 * (the 80-bit extended format, whose leading bit is explicit), as the double
 * erf() does: below 2^-34 in magnitude (@p{LDBL_ERF_TINY}), x + efx*x, the
 * first term of the series; below 0.84375, x + x*P(x*x)/Q(x*x); below 1.25,
 * erx + P(s)/Q(s) with s = |x| - 1; below 7, 1 - exp(-z*z -
 * 0.5625)*exp((z - |x|)*(z + |x|) + R(1/(x*x))/S(1/(x*x)))/|x|, z being |x|
 * rounded to a float, so that z*z is exact; from 7 on, 1 rounded (1 - tiny);
 * the sign of x is given back. The infinities give 1 with their sign and the
 * NaNs a NaN.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The error function of x, 1 with the sign of an infinite x, or a NaN.
 *
 * @globals
 * @table
 * @row{efx, const long double, 2/sqrt(pi) - 1, the coefficient of the first
 *   term of the series of @p{erf(x) - x}}
 * @row{efx8, const long double, 8 times @p efx, for a subnormal argument}
 * @row{erx, const long double, erf(1) rounded to fewer bits, the constant term
 *   of the approximation on [0.84375, 1.25]}
 * @row{one, const double, 1.0}
 * @row{pa0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa6, const long double, The coefficient of degree 6 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa7, const long double, The coefficient of degree 7 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pp0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qa1, const long double, The coefficient of degree 1 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa2, const long double, The coefficient of degree 2 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa3, const long double, The coefficient of degree 3 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa4, const long double, The coefficient of degree 4 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa5, const long double, The coefficient of degree 5 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa6, const long double, The coefficient of degree 6 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa7, const long double, The coefficient of degree 7 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qq1, const long double, The coefficient of degree 1 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq2, const long double, The coefficient of degree 2 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq3, const long double, The coefficient of degree 3 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq4, const long double, The coefficient of degree 4 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq5, const long double, The coefficient of degree 5 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq6, const long double, The coefficient of degree 6 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{ra0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra6, const long double, The coefficient of degree 6 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra7, const long double, The coefficient of degree 7 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra8, const long double, The coefficient of degree 8 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra9, const long double, The coefficient of degree 9 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{rb0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb6, const long double, The coefficient of degree 6 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb7, const long double, The coefficient of degree 7 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{sa1, const long double, The coefficient of degree 1 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa2, const long double, The coefficient of degree 2 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa3, const long double, The coefficient of degree 3 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa4, const long double, The coefficient of degree 4 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa5, const long double, The coefficient of degree 5 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa6, const long double, The coefficient of degree 6 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa7, const long double, The coefficient of degree 7 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa8, const long double, The coefficient of degree 8 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa9, const long double, The coefficient of degree 9 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sb1, const long double, The coefficient of degree 1 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb2, const long double, The coefficient of degree 2 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb3, const long double, The coefficient of degree 3 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb4, const long double, The coefficient of degree 4 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb5, const long double, The coefficient of degree 5 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb6, const long double, The coefficient of degree 6 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb7, const long double, The coefficient of degree 7 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{tiny, const volatile long double, 2 raised to the power -10000, volatile
 *   so that the sums and the product with it are computed when the function
 *   runs, raising the inexact or the underflow exception}
 * @endtable
 *
 * @locals
 * @table
 * @row{ax, long double, The magnitude of @p x}
 * @row{R, long double, The numerator of the approximation from 1.25 on}
 * @row{S, long double, The denominator of the approximation from 1.25 on}
 * @row{P, long double, The numerator of the approximation on [0.84375, 1.25]}
 * @row{Q, long double, The denominator of the approximation on [0.84375, 1.25]}
 * @row{s, long double, The denominator of the approximation below 0.84375,
 *   @p{ax - 1} or @p{1 / (ax * ax)}}
 * @row{y, long double, The quotient of the approximation below 0.84375}
 * @row{z, long double, The square of @p x, @p ax rounded to a float, or a part
 *   of the result}
 * @row{r, long double, The numerator of the approximation below 0.84375, or
 *   @p{exp(-ax * ax - 0.5625 + R / S)}}
 * @row{i, int32_t, 2 if the sign bit of @p x is set, 0 if it is not}
 * @row{hx, uint16_t, The bits of the sign and the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ERFL_X86_64_ERFL_01}: If @p x is finite and not zero,
 *   @p erfl() shall return the error function of @p x within 2 ulp of the exact
 *   value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ERFL_X86_64_ERFL_02, LLRQ_LIBM_ERFL_X86_64_ERFL_03,
 *     LLRQ_LIBM_ERFL_X86_64_ERFL_04, LLRQ_LIBM_ERFL_X86_64_ERFL_05,
 *     LLRQ_LIBM_ERFL_X86_64_ERFL_06, LLRQ_LIBM_ERFL_X86_64_ERFL_07,
 *     LLRQ_LIBM_ERFL_X86_64_ERFL_08, LLRQ_LIBM_ERFL_X86_64_ERFL_09,
 *     LLRQ_LIBM_ERFL_X86_64_ERFL_10, LLRQ_LIBM_ERFL_X86_64_ERFL_11,
 *     LLRQ_LIBM_ERFL_X86_64_ERFL_12, LLRQ_LIBM_ERFL_X86_64_ERFL_13,
 *     LLRQ_LIBM_ERFL_X86_64_ERFL_14, LLRQ_LIBM_ERFL_X86_64_ERFL_15,
 *     LLRQ_LIBM_ERFL_X86_64_ERFL_16}
 * - @hlrid{HLRQ_LIBM_ERFL_X86_64_ERFL_02}: If @p x is +0 or -0, @p erfl() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_ERF_001}
 *   @traces_to{LLRQ_LIBM_ERFL_X86_64_ERFL_02, LLRQ_LIBM_ERFL_X86_64_ERFL_03}
 * - @hlrid{HLRQ_LIBM_ERFL_X86_64_ERFL_03}: If @p x is an infinity, @p erfl()
 *   shall return 1 with the sign of @p x.
 *   @traced_from{SRQ_LIBM_ERF_001}
 *   @traces_to{LLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @hlrid{HLRQ_LIBM_ERFL_X86_64_ERFL_04}: If @p x is a NaN, @p erfl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_001}
 *   @traces_to{LLRQ_LIBM_ERFL_X86_64_ERFL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_01}: If @p{(hx & 0x7fff)} is @p{0x7fff},
 *   @p hx being the bits of the sign and the exponent of @p x
 *   (@p{GET_LDBL_EXPSIGN()}; @p x is an infinity or a NaN), @p erfl() shall
 *   return @p{(1 - i) + one / x}, with @p i set to @p{(hx >> 15) << 1}, 2 if
 *   the sign bit of @p x is set and 0 if it is not.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_03, HLRQ_LIBM_ERFL_X86_64_ERFL_04}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_02}: If @p{(hx & 0x7fff)} is not
 *   @p{0x7fff}, @p erfl() shall call @p fabsl() once with @p x and set @p ax to
 *   its result.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01, HLRQ_LIBM_ERFL_X86_64_ERFL_02}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_03}: If @p ax is less than
 *   @p{0x1p-16373L}, @p erfl() shall return @p{(8 * x + efx8 * x) / 8}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01, HLRQ_LIBM_ERFL_X86_64_ERFL_02}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_04}: If @p ax is at least @p{0x1p-16373L}
 *   and less than @p{LDBL_ERF_TINY}, @p erfl() shall return @p{x + efx * x}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_05}: If @p ax is at least
 *   @p{LDBL_ERF_TINY} and less than @p{0.84375}, @p erfl() shall set @p z to
 *   @p{x * x}, @p r to @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * (pp4 + z *
 *   pp5))))}, @p s to @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z *
 *   (qq5 + z * qq6)))))} and @p y to @p{r / s}, and return @p{x + x * y}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_06}: If @p ax is at least @p{0.84375} and
 *   less than @p{1.25}, @p erfl() shall set @p s to @p{ax - one}, @p P to
 *   @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 + s * (pa6 +
 *   s * pa7))))))} and @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s *
 *   (qa4 + s * (qa5 + s * (qa6 + s * qa7))))))}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_07}: If @p ax is at least @p{0.84375} and
 *   less than @p{1.25} and @p x is not less than 0, @p erfl() shall return
 *   @p{erx + P / Q}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_08}: If @p ax is at least @p{0.84375} and
 *   less than @p{1.25} and @p x is less than 0, @p erfl() shall return
 *   @p{-erx - P / Q}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_09}: If @p ax is at least 7, @p{(hx &
 *   0x7fff)} is not @p{0x7fff} and @p x is not less than 0, @p erfl() shall
 *   return @p{one - tiny}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_10}: If @p ax is at least 7, @p{(hx &
 *   0x7fff)} is not @p{0x7fff} and @p x is less than 0, @p erfl() shall return
 *   @p{tiny - one}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_11}: If @p ax is at least @p{1.25} and
 *   less than 7, @p erfl() shall set @p s to @p{one / (ax * ax)}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_12}: If @p ax is at least @p{1.25} and
 *   less than @p{2.85715}, @p erfl() shall set @p R to @p{ra0 + s * (ra1 +
 *   s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 + s * (ra6 + s * (ra7 + s *
 *   (ra8 + s * ra9))))))))} and @p S to @p{one + s * (sa1 + s * (sa2 + s *
 *   (sa3 + s * (sa4 + s * (sa5 + s * (sa6 + s * (sa7 + s * (sa8 + s *
 *   sa9))))))))}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_13}: If @p ax is at least @p{2.85715} and
 *   less than 7, @p erfl() shall set @p R to @p{rb0 + s * (rb1 + s * (rb2 +
 *   s * (rb3 + s * (rb4 + s * (rb5 + s * (rb6 + s * rb7))))))} and @p S to
 *   @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (sb5 + s * (sb6 +
 *   s * sb7))))))}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_14}: If @p ax is at least @p{1.25} and
 *   less than 7, @p erfl() shall set @p z to @p ax rounded to a float and @p r
 *   to the product of the results of @p expl() called once with @p{-z * z -
 *   0.5625} and once with @p{(z - ax) * (z + ax) + R / S}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_15}: If @p ax is at least @p{1.25} and
 *   less than 7 and @p x is not less than 0, @p erfl() shall return
 *   @p{one - r / ax}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFL_16}: If @p ax is at least @p{1.25} and
 *   less than 7 and @p x is less than 0, @p erfl() shall return @p{r / ax -
 *   one}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFL_01}
 *
 * @design
 * 1. Use the macro @p{GET_LDBL_EXPSIGN()} with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_01},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_02},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_03},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_04},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_05},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_06},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_07},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_08},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_09},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_10},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_11},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_12},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_13},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_14},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_15},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_16}
 * 2. If @p{(hx & 0x7fff)} is equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_01}
 *    1. Set @p i to @p{(hx >> 15) << 1}.
 *    2. Return @p{(1 - i) + one / x}.
 * 3. Call @p fabsl() with the argument @p x, and store the result in @p ax.
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_02}
 * 4. If @p ax is less than @p{0.84375}: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_03},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_04},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_05}
 *    1. If @p ax is less than @p{LDBL_ERF_TINY}:
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_03},
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_04}
 *       1. If @p ax is less than @p{0x1p-16373L}:
 *          @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_03}
 *          1. Return @p{(8 * x + efx8 * x) / 8}.
 *       2. Return @p{x + efx * x}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_04}
 *    2. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_05}
 *    3. Set @p r to @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * (pp4 + z *
 *       pp5))))}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_05}
 *    4. Set @p s to @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z *
 *       (qq5 + z * qq6)))))}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_05}
 *    5. Set @p y to @p{r / s}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_05}
 *    6. Return @p{x + x * y}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_05}
 * 5. If @p ax is less than @p{1.25}: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_06},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_07},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_08}
 *    1. Set @p s to @p{ax - one}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_06}
 *    2. Set @p P to @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s *
 *       (pa5 + s * (pa6 + s * pa7))))))}.
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_06}
 *    3. Set @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s *
 *       (qa5 + s * (qa6 + s * qa7))))))}.
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_06}
 *    4. If @p x is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_07}
 *       1. Return @p{erx + P / Q}.
 *    5. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_08}
 *       1. Return @p{-erx - P / Q}.
 * 6. If @p ax is greater than or equal to @p 7:
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_09},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_10}
 *    1. If @p x is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_09}
 *       1. Return @p{one - tiny}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_10}
 *       1. Return @p{tiny - one}.
 * 7. Set @p s to @p{one / (ax * ax)}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_11}
 * 8. If @p ax is less than @p{2.85715}: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_12}
 *    1. Set @p R to @p{ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s *
 *       (ra5 + s * (ra6 + s * (ra7 + s * (ra8 + s * ra9))))))))}.
 *    2. Set @p S to @p{one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s *
 *       (sa5 + s * (sa6 + s * (sa7 + s * (sa8 + s * sa9))))))))}.
 * 9. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_13}
 *    1. Set @p R to @p{rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s *
 *       (rb5 + s * (rb6 + s * rb7))))))}.
 *    2. Set @p S to @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s *
 *       (sb5 + s * (sb6 + s * sb7))))))}.
 * 10. Set @p z to @p{(float)ax}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_14}
 * 11. Call @p expl() with the argument @p{-z * z - 0.5625}, call @p expl() with
 *     the argument @p{(z - ax) * (z + ax) + R / S}, and set @p r to the product
 *     of the results. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_14}
 * 12. If @p x is greater than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_15}
 *     1. Return @p{one - r / ax}.
 * 13. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFL_16}
 *     1. Return @p{r / ax - one}.
 *
 * @calls
 * - fabsl()
 * - expl()
 */
long double
erfl(long double x)
{
	long double ax,R,S,P,Q,s,y,z,r;
	int32_t i;
	uint16_t hx;

	GET_LDBL_EXPSIGN(hx, x);

	if((hx & 0x7fff) == 0x7fff) {	/* erfl(nan)=nan */
		i = (hx >> 15) << 1;
		return (1 - i) + one / x;	/* erfl(+-inf)=+-1 */
	}

	ax = fabsl(x);
	if(ax < 0.84375) {
	    if(ax < LDBL_ERF_TINY) {
	        if(ax < 0x1p-16373L) {
		    /* avoid spurious underflow */
		    return ((8 * x + efx8 * x) / 8);
		}
		return (x + efx * x);
	    }
	    z = x * x;
	    r = pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * (pp4 + z * pp5))));
	    s = one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * (qq5 +
		z * qq6)))));
	    y = r / s;
	    return (x + x * y);
	}
	if(ax < 1.25) {
	    s = ax - one;
	    P = pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 +
		s * (pa6 + s * pa7))))));
	    Q = one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s * (qa5 +
		s * (qa6 + s * qa7))))));
	    if(x >= 0) {
		return (erx + P / Q);
	    } else {
		return (-erx - P / Q);
	    }
	}
	if(ax >= 7) {			/* inf>|x|>= 7 */
	    if(x >= 0) {
		return (one - tiny);
	    } else {
		return (tiny - one);
	    }
	}
	s = one / (ax * ax);
	if(ax < 2.85715) {	/* |x| < 2.85715 */
	    R = ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 +
		s * (ra6 + s * (ra7 + s * (ra8 + s * ra9))))))));
	    S = one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s * (sa5 +
		s * (sa6 + s * (sa7 + s * (sa8 + s * sa9))))))));
	} else {	/* |x| >= 2.85715 */
	    R = rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (rb5 +
		s * (rb6 + s * rb7))))));
	    S = one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (sb5 +
		s * (sb6 + s * sb7))))));
	}
	z = (float)ax;
	r = expl(-z * z - 0.5625) * expl((z - ax) * (z + ax) + R / S);
	if(x >= 0) {
	    return (one - r / ax);
	} else {
	    return (r / ax - one);
	}
}


/**
 * @funcname erfcl
 *
 * @description
 * Computes the complementary error function of x (C standard), for the long
 * double of x86_64 (the 80-bit extended format, whose leading bit is explicit),
 * as the double erfc() does: below 2^-67 in magnitude (@p{LDBL_ERFC_TINY}), 1 -
 * x; below 0.84375, 1 - (x + x*P(x*x)/Q(x*x)) (from 1/4 on, 0.5 - (x*y + (x -
 * 0.5)) for accuracy); below 1.25, (1 - erx) - P(s)/Q(s) or 1 + (erx +
 * P(s)/Q(s)) with s = |x| - 1; below 108, exp(-z*z -
 * 0.5625)*exp((z - |x|)*(z + |x|) + R(1/(x*x))/S(1/(x*x)))/|x| for a positive x
 * and 2 minus it for a negative one, z being |x| rounded to a float, the
 * approximation R/S taken on [1.25, 2.85715], [2.85715, 7] or [7, 108], and 2
 * rounded below -7; from 108 on in magnitude, 0 with underflow (tiny*tiny) for
 * a positive x and 2 rounded for a negative one. +infinity gives +0, -infinity
 * 2 and the NaNs a NaN.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The complementary error function of x, or a NaN.
 *
 * @globals
 * @table
 * @row{erx, const long double, erf(1) rounded to fewer bits, the constant term
 *   of the approximation on [0.84375, 1.25]}
 * @row{half, const double, 0.5}
 * @row{one, const double, 1.0}
 * @row{pa0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa6, const long double, The coefficient of degree 6 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pa7, const long double, The coefficient of degree 7 of the numerator of
 *   the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375, 1.25]}
 * @row{pp0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{pp5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qa1, const long double, The coefficient of degree 1 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa2, const long double, The coefficient of degree 2 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa3, const long double, The coefficient of degree 3 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa4, const long double, The coefficient of degree 4 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa5, const long double, The coefficient of degree 5 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa6, const long double, The coefficient of degree 6 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qa7, const long double, The coefficient of degree 7 of the denominator
 *   of the rational approximation of erf(|x|) - erx in |x| - 1 on [0.84375,
 *   1.25]}
 * @row{qq1, const long double, The coefficient of degree 1 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq2, const long double, The coefficient of degree 2 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq3, const long double, The coefficient of degree 3 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq4, const long double, The coefficient of degree 4 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq5, const long double, The coefficient of degree 5 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{qq6, const long double, The coefficient of degree 6 of the denominator
 *   of the rational approximation of (erf(x) - x)/x in x*x on [0, 0.84375]}
 * @row{ra0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra6, const long double, The coefficient of degree 6 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra7, const long double, The coefficient of degree 7 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra8, const long double, The coefficient of degree 8 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{ra9, const long double, The coefficient of degree 9 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [1.25, 2.85715]}
 * @row{rb0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb6, const long double, The coefficient of degree 6 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rb7, const long double, The coefficient of degree 7 of the numerator of
 *   the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in 1/(x*x)
 *   on [2.85715, 7]}
 * @row{rc0, const long double, The coefficient of degree 0 of the numerator of
 *   the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x) on
 *   [7, 108]}
 * @row{rc1, const long double, The coefficient of degree 1 of the numerator of
 *   the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x) on
 *   [7, 108]}
 * @row{rc2, const long double, The coefficient of degree 2 of the numerator of
 *   the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x) on
 *   [7, 108]}
 * @row{rc3, const long double, The coefficient of degree 3 of the numerator of
 *   the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x) on
 *   [7, 108]}
 * @row{rc4, const long double, The coefficient of degree 4 of the numerator of
 *   the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x) on
 *   [7, 108]}
 * @row{rc5, const long double, The coefficient of degree 5 of the numerator of
 *   the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x) on
 *   [7, 108]}
 * @row{sa1, const long double, The coefficient of degree 1 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa2, const long double, The coefficient of degree 2 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa3, const long double, The coefficient of degree 3 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa4, const long double, The coefficient of degree 4 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa5, const long double, The coefficient of degree 5 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa6, const long double, The coefficient of degree 6 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa7, const long double, The coefficient of degree 7 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa8, const long double, The coefficient of degree 8 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sa9, const long double, The coefficient of degree 9 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [1.25, 2.85715]}
 * @row{sb1, const long double, The coefficient of degree 1 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb2, const long double, The coefficient of degree 2 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb3, const long double, The coefficient of degree 3 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb4, const long double, The coefficient of degree 4 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb5, const long double, The coefficient of degree 5 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb6, const long double, The coefficient of degree 6 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sb7, const long double, The coefficient of degree 7 of the denominator
 *   of the rational approximation of log(|x|*erfc(|x|)) + x*x + 0.5625 in
 *   1/(x*x) on [2.85715, 7]}
 * @row{sc1, const long double, The coefficient of degree 1 of the denominator
 *   of the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x)
 *   on [7, 108]}
 * @row{sc2, const long double, The coefficient of degree 2 of the denominator
 *   of the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x)
 *   on [7, 108]}
 * @row{sc3, const long double, The coefficient of degree 3 of the denominator
 *   of the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x)
 *   on [7, 108]}
 * @row{sc4, const long double, The coefficient of degree 4 of the denominator
 *   of the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x)
 *   on [7, 108]}
 * @row{sc5, const long double, The coefficient of degree 5 of the denominator
 *   of the rational approximation of log(x*erfc(x)) + x*x + 0.5625 in 1/(x*x)
 *   on [7, 108]}
 * @row{tiny, const volatile long double, 2 raised to the power -10000, volatile
 *   so that the sums and the product with it are computed when the function
 *   runs, raising the inexact or the underflow exception}
 * @row{two, const double, 2.0}
 * @endtable
 *
 * @locals
 * @table
 * @row{ax, long double, The magnitude of @p x}
 * @row{R, long double, The numerator of the approximation from 1.25 on}
 * @row{S, long double, The denominator of the approximation from 1.25 on}
 * @row{P, long double, The numerator of the approximation on [0.84375, 1.25]}
 * @row{Q, long double, The denominator of the approximation on [0.84375, 1.25]}
 * @row{s, long double, The denominator of the approximation below 0.84375,
 *   @p{ax - 1} or @p{1 / (ax * ax)}}
 * @row{y, long double, The quotient of the approximation below 0.84375}
 * @row{z, long double, The square of @p x, @p ax rounded to a float, or a part
 *   of the result}
 * @row{r, long double, The numerator of the approximation below 0.84375, or
 *   @p{exp(-ax * ax - 0.5625 + R / S)}}
 * @row{hx, uint16_t, The bits of the sign and the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}: If @p x is finite and not zero,
 *   @p erfcl() shall return the complementary error function of @p x within 3
 *   ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ERFL_X86_64_ERFCL_02, LLRQ_LIBM_ERFL_X86_64_ERFCL_03,
 *     LLRQ_LIBM_ERFL_X86_64_ERFCL_04, LLRQ_LIBM_ERFL_X86_64_ERFCL_05,
 *     LLRQ_LIBM_ERFL_X86_64_ERFCL_06, LLRQ_LIBM_ERFL_X86_64_ERFCL_07,
 *     LLRQ_LIBM_ERFL_X86_64_ERFCL_08, LLRQ_LIBM_ERFL_X86_64_ERFCL_09,
 *     LLRQ_LIBM_ERFL_X86_64_ERFCL_10, LLRQ_LIBM_ERFL_X86_64_ERFCL_11,
 *     LLRQ_LIBM_ERFL_X86_64_ERFCL_12, LLRQ_LIBM_ERFL_X86_64_ERFCL_13,
 *     LLRQ_LIBM_ERFL_X86_64_ERFCL_14, LLRQ_LIBM_ERFL_X86_64_ERFCL_15,
 *     LLRQ_LIBM_ERFL_X86_64_ERFCL_16, LLRQ_LIBM_ERFL_X86_64_ERFCL_17,
 *     LLRQ_LIBM_ERFL_X86_64_ERFCL_18, LLRQ_LIBM_ERFL_X86_64_ERFCL_19}
 * - @hlrid{HLRQ_LIBM_ERFL_X86_64_ERFCL_02}: If @p x is +0 or -0, @p erfcl()
 *   shall return 1.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERFL_X86_64_ERFCL_02, LLRQ_LIBM_ERFL_X86_64_ERFCL_03}
 * - @hlrid{HLRQ_LIBM_ERFL_X86_64_ERFCL_03}: If @p x is +infinity, @p erfcl()
 *   shall return +0.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @hlrid{HLRQ_LIBM_ERFL_X86_64_ERFCL_04}: If @p x is -infinity, @p erfcl()
 *   shall return 2.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @hlrid{HLRQ_LIBM_ERFL_X86_64_ERFCL_05}: If @p x is a NaN, @p erfcl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_01}: If @p{(hx & 0x7fff)} is @p{0x7fff},
 *   @p hx being the bits of the sign and the exponent of @p x
 *   (@p{GET_LDBL_EXPSIGN()}; @p x is an infinity or a NaN), @p erfcl() shall
 *   return @p{((hx >> 15) << 1) + one / x}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_03,
 *     HLRQ_LIBM_ERFL_X86_64_ERFCL_04, HLRQ_LIBM_ERFL_X86_64_ERFCL_05}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_02}: If @p{(hx & 0x7fff)} is not
 *   @p{0x7fff}, @p erfcl() shall call @p fabsl() once with @p x and set @p ax
 *   to its result.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01,
 *     HLRQ_LIBM_ERFL_X86_64_ERFCL_02}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_03}: If @p ax is less than
 *   @p{LDBL_ERFC_TINY}, @p erfcl() shall return @p{one - x}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01,
 *     HLRQ_LIBM_ERFL_X86_64_ERFCL_02}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_04}: If @p ax is at least
 *   @p{LDBL_ERFC_TINY} and less than @p{0.84375}, @p erfcl() shall set @p z to
 *   @p{x * x}, @p r to @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * (pp4 + z *
 *   pp5))))}, @p s to @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z *
 *   (qq5 + z * qq6)))))} and @p y to @p{r / s}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_05}: If @p ax is at least
 *   @p{LDBL_ERFC_TINY} and less than @p{0.25}, @p erfcl() shall return
 *   @p{one - (x + x * y)}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_06}: If @p ax is at least @p{0.25} and
 *   less than @p{0.84375}, @p erfcl() shall set @p r to @p{x * y}, add @p{x -
 *   half} to it and return @p{half - r}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_07}: If @p ax is at least @p{0.84375}
 *   and less than @p{1.25}, @p erfcl() shall set @p s to @p{ax - one}, @p P to
 *   @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 + s * (pa6 +
 *   s * pa7))))))} and @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s *
 *   (qa4 + s * (qa5 + s * (qa6 + s * qa7))))))}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_08}: If @p ax is at least @p{0.84375}
 *   and less than @p{1.25} and @p x is not less than 0, @p erfcl() shall set
 *   @p z to @p{one - erx} and return @p{z - P / Q}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_09}: If @p ax is at least @p{0.84375}
 *   and less than @p{1.25} and @p x is less than 0, @p erfcl() shall set @p z
 *   to @p{erx + P / Q} and return @p{one + z}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_10}: If @p ax is at least @p{1.25} and
 *   less than 108, @p erfcl() shall set @p s to @p{one / (ax * ax)}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_11}: If @p ax is at least @p{1.25} and
 *   less than @p{2.85715}, @p erfcl() shall set @p R to @p{ra0 + s * (ra1 +
 *   s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 + s * (ra6 + s * (ra7 + s *
 *   (ra8 + s * ra9))))))))} and @p S to @p{one + s * (sa1 + s * (sa2 + s *
 *   (sa3 + s * (sa4 + s * (sa5 + s * (sa6 + s * (sa7 + s * (sa8 + s *
 *   sa9))))))))}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_12}: If @p ax is at least @p{2.85715}
 *   and less than 7, @p erfcl() shall set @p R to @p{rb0 + s * (rb1 + s *
 *   (rb2 + s * (rb3 + s * (rb4 + s * (rb5 + s * (rb6 + s * rb7))))))} and @p S
 *   to @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (sb5 + s *
 *   (sb6 + s * sb7))))))}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_13}: If @p ax is at least 7 and less
 *   than 108 and @p x is less than -7, @p erfcl() shall return @p{two - tiny}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_14}: If @p ax is at least 7 and less
 *   than 108 and @p x is not less than -7, @p erfcl() shall set @p R to
 *   @p{rc0 + s * (rc1 + s * (rc2 + s * (rc3 + s * (rc4 + s * rc5))))} and @p S
 *   to @p{one + s * (sc1 + s * (sc2 + s * (sc3 + s * (sc4 + s * sc5))))}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_15}: If @p ax is at least @p{1.25} and
 *   less than 108, and @p x is not less than -7, @p erfcl() shall set @p z to
 *   @p ax rounded to a float and @p r to the product of the results of
 *   @p expl() called once with @p{-z * z - 0.5625} and once with
 *   @p{(z - ax) * (z + ax) + R / S}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_16}: If @p ax is at least @p{1.25} and
 *   less than 108, and @p x is not less than -7 and @p x is greater than 0,
 *   @p erfcl() shall return @p{r / ax}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_17}: If @p ax is at least @p{1.25} and
 *   less than 108, and @p x is not less than -7 and @p x is not greater than 0,
 *   @p erfcl() shall return @p{two - r / ax}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_18}: If @p ax is at least 108, @p{(hx &
 *   0x7fff)} is not @p{0x7fff} and @p x is greater than 0, @p erfcl() shall
 *   return @p{tiny * tiny}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 * - @llrid{LLRQ_LIBM_ERFL_X86_64_ERFCL_19}: If @p ax is at least 108, @p{(hx &
 *   0x7fff)} is not @p{0x7fff} and @p x is not greater than 0, @p erfcl() shall
 *   return @p{two - tiny}.
 *   @traced_from{HLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 *
 * @design
 * 1. Use the macro @p{GET_LDBL_EXPSIGN()} with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_01},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_02},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_03},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_04},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_05},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_06},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_07},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_08},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_09},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_10},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_11},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_12},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_13},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_14},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_15},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_16},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_17},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_18},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_19}
 * 2. If @p{(hx & 0x7fff)} is equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_01}
 *    1. Return @p{((hx >> 15) << 1) + one / x}.
 * 3. Call @p fabsl() with the argument @p x, and store the result in @p ax.
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_02}
 * 4. If @p ax is less than @p{0.84375L}:
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_03},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_04},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_05},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_06}
 *    1. If @p ax is less than @p{LDBL_ERFC_TINY}:
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_03}
 *       1. Return @p{one - x}.
 *    2. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_04}
 *    3. Set @p r to @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * (pp4 + z *
 *       pp5))))}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_04}
 *    4. Set @p s to @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z *
 *       (qq5 + z * qq6)))))}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_04}
 *    5. Set @p y to @p{r / s}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_04}
 *    6. If @p ax is less than @p{0.25L}:
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_05}
 *       1. Return @p{one - (x + x * y)}.
 *    7. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_06}
 *       1. Set @p r to @p{x * y}.
 *       2. Add @p{(x - half)} to @p r.
 *       3. Return @p{half - r}.
 * 5. If @p ax is less than @p{1.25L}: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_07},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_08},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_09}
 *    1. Set @p s to @p{ax - one}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_07}
 *    2. Set @p P to @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s *
 *       (pa5 + s * (pa6 + s * pa7))))))}.
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_07}
 *    3. Set @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s *
 *       (qa5 + s * (qa6 + s * qa7))))))}.
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_07}
 *    4. If @p x is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_08}
 *       1. Set @p z to @p{one - erx}.
 *       2. Return @p{z - P / Q}.
 *    5. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_09}
 *       1. Set @p z to @p{erx + P / Q}.
 *       2. Return @p{one + z}.
 * 6. If @p ax is less than @p 108: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_10},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_11},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_12},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_13},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_14},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_15},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_16},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_17}
 *    1. Set @p s to @p{one / (ax * ax)}.
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_10}
 *    2. If @p ax is less than @p{2.85715}:
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_11}
 *       1. Set @p R to @p{ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s *
 *          (ra5 + s * (ra6 + s * (ra7 + s * (ra8 + s * ra9))))))))}.
 *       2. Set @p S to @p{one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s *
 *          (sa5 + s * (sa6 + s * (sa7 + s * (sa8 + s * sa9))))))))}.
 *    3. Otherwise, if @p ax is less than @p 7:
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_12}
 *       1. Set @p R to @p{rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s *
 *          (rb5 + s * (rb6 + s * rb7))))))}.
 *       2. Set @p S to @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s *
 *          (sb5 + s * (sb6 + s * sb7))))))}.
 *    4. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_13},
 *       @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_14}
 *       1. If @p x is less than @p{-7}: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_13}
 *          1. Return @p{two - tiny}.
 *       2. Set @p R to @p{rc0 + s * (rc1 + s * (rc2 + s * (rc3 + s * (rc4 + s *
 *          rc5))))}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_14}
 *       3. Set @p S to @p{one + s * (sc1 + s * (sc2 + s * (sc3 + s * (sc4 + s *
 *          sc5))))}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_14}
 *    5. Set @p z to @p{(float)ax}. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_15}
 *    6. Call @p expl() with the argument @p{-z * z - 0.5625}, call @p expl()
 *       with the argument @p{(z - ax) * (z + ax) + R / S}, and set @p r to the
 *       product of the results. @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_15}
 *    7. If @p x is greater than @p 0: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_16}
 *       1. Return @p{r / ax}.
 *    8. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_17}
 *       1. Return @p{two - r / ax}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_18},
 *    @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_19}
 *    1. If @p x is greater than @p 0: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_18}
 *       1. Return @p{tiny * tiny}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_ERFL_X86_64_ERFCL_19}
 *       1. Return @p{two - tiny}.
 *
 * @calls
 * - fabsl()
 * - expl()
 */
long double
erfcl(long double x)
{
	long double ax,R,S,P,Q,s,y,z,r;
	uint16_t hx;

	GET_LDBL_EXPSIGN(hx, x);

	if((hx & 0x7fff) == 0x7fff) {	/* erfcl(nan)=nan */
					/* erfcl(+-inf)=0,2 */
	    return ((hx >> 15) << 1) + one / x;
	}

	ax = fabsl(x);
	if(ax < 0.84375L) {
	    if(ax < LDBL_ERFC_TINY) {
		return (one - x);
	    }
	    z = x * x;
	    r = pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * (pp4 + z * pp5))));
	    s = one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * (qq5 +
		z * qq6)))));
	    y = r / s;
	    if(ax < 0.25L) {  	/* x<1/4 */
		return (one - (x + x * y));
	    } else {
		r = x * y;
		r += (x - half);
	       return (half - r);
	    }
	}
	if(ax < 1.25L) {
	    s = ax - one;
	    P = pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 +
		s * (pa6 + s * pa7))))));
	    Q = one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s * (qa5 +
		s * (qa6 + s * qa7))))));
	    if(x >= 0) {
	        z = one - erx; return (z - P / Q);
	    } else {
		z = (erx + P / Q); return (one + z);
	    }
	}

	if(ax < 108) {			/* |x| < 108 */
 	    s = one / (ax * ax);
	    if(ax < 2.85715) {		/* |x| < 2.85715 */
		R = ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 +
		    s * (ra6 + s * (ra7 + s * (ra8 + s * ra9))))))));
		S = one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s * (sa5 +
		    s * (sa6 + s * (sa7 + s * (sa8 + s * sa9))))))));
	    } else if(ax < 7) {		/* | |x| < 7 */
		R = rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (rb5 +
		    s * (rb6 + s * rb7))))));
		S = one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (sb5 +
		    s * (sb6 + s * sb7))))));
	    } else {
		if(x < -7) {
		    return (two - tiny);/* x < -7 */
		}
		R = rc0 + s * (rc1 + s * (rc2 + s * (rc3 + s * (rc4 +
		    s * rc5))));
		S = one + s * (sc1 + s * (sc2 + s * (sc3 + s * (sc4 +
		    s * sc5))));
	    }
	    z = (float)ax;
	    r = expl(-z * z - 0.5625) * expl((z - ax) * (z + ax) + R / S);
	    if(x > 0) {
		return (r / ax);
	    } else {
		return (two - r / ax);
	    }
	} else {
	    if(x > 0) {
		return (tiny * tiny);
	    } else {
		return (two - tiny);
	    }
	}
}

