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
 * Modified by Kirill Brazhnikov, 2026-12-18: erfcf() returns the complementary
 * error function computed in double by erfc() and rounded to a float (fdlibm's
 * float version was up to 64 ulp wrong), and the constants half and two, which
 * only it used, are removed; high and low level requirements of erff() and
 * erfcf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_erff.c -- float version of s_erf.c.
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
 * erff() (fdlibm, from Sun Microsystems) and erfcf(), computed through erfc(),
 * of libm.
 */

#include <math.h>
#include "math_private.h"

static const float
tiny = 1e-30,
one = 1.0000000000e+00, /* 0x3F800000 */
	/* c = (subfloat)0.84506291151 */
erx = 8.4506291151e-01, /* 0x3f58560b */
/*
 * Coefficients for approximation to  erf on [0,0.84375]
 */
efx = 1.2837916613e-01, /* 0x3e0375d4 */
efx8 = 1.0270333290e+00, /* 0x3f8375d4 */
pp0 = 1.2837916613e-01, /* 0x3e0375d4 */
pp1 = -3.2504209876e-01, /* 0xbea66beb */
pp2 = -2.8481749818e-02, /* 0xbce9528f */
pp3 = -5.7702702470e-03, /* 0xbbbd1489 */
pp4 = -2.3763017452e-05, /* 0xb7c756b1 */
qq1 = 3.9791721106e-01, /* 0x3ecbbbce */
qq2 = 6.5022252500e-02, /* 0x3d852a63 */
qq3 = 5.0813062117e-03, /* 0x3ba68116 */
qq4 = 1.3249473704e-04, /* 0x390aee49 */
qq5 = -3.9602282413e-06, /* 0xb684e21a */
/*
 * Coefficients for approximation to  erf  in [0.84375,1.25]
 */
pa0 = -2.3621185683e-03, /* 0xbb1acdc6 */
pa1 = 4.1485610604e-01, /* 0x3ed46805 */
pa2 = -3.7220788002e-01, /* 0xbebe9208 */
pa3 = 3.1834661961e-01, /* 0x3ea2fe54 */
pa4 = -1.1089469492e-01, /* 0xbde31cc2 */
pa5 = 3.5478305072e-02, /* 0x3d1151b3 */
pa6 = -2.1663755178e-03, /* 0xbb0df9c0 */
qa1 = 1.0642088205e-01, /* 0x3dd9f331 */
qa2 = 5.4039794207e-01, /* 0x3f0a5785 */
qa3 = 7.1828655899e-02, /* 0x3d931ae7 */
qa4 = 1.2617121637e-01, /* 0x3e013307 */
qa5 = 1.3637083583e-02, /* 0x3c5f6e13 */
qa6 = 1.1984500103e-02, /* 0x3c445aa3 */
/*
 * Coefficients for approximation to  erfc in [1.25,1/0.35]
 */
ra0 = -9.8649440333e-03, /* 0xbc21a093 */
ra1 = -6.9385856390e-01, /* 0xbf31a0b7 */
ra2 = -1.0558626175e+01, /* 0xc128f022 */
ra3 = -6.2375331879e+01, /* 0xc2798057 */
ra4 = -1.6239666748e+02, /* 0xc322658c */
ra5 = -1.8460508728e+02, /* 0xc3389ae7 */
ra6 = -8.1287437439e+01, /* 0xc2a2932b */
ra7 = -9.8143291473e+00, /* 0xc11d077e */
sa1 = 1.9651271820e+01, /* 0x419d35ce */
sa2 = 1.3765776062e+02, /* 0x4309a863 */
sa3 = 4.3456588745e+02, /* 0x43d9486f */
sa4 = 6.4538726807e+02, /* 0x442158c9 */
sa5 = 4.2900814819e+02, /* 0x43d6810b */
sa6 = 1.0863500214e+02, /* 0x42d9451f */
sa7 = 6.5702495575e+00, /* 0x40d23f7c */
sa8 = -6.0424413532e-02, /* 0xbd777f97 */
/*
 * Coefficients for approximation to  erfc in [1/.35,28]
 */
rb0 = -9.8649431020e-03, /* 0xbc21a092 */
rb1 = -7.9928326607e-01, /* 0xbf4c9dd4 */
rb2 = -1.7757955551e+01, /* 0xc18e104b */
rb3 = -1.6063638306e+02, /* 0xc320a2ea */
rb4 = -6.3756646729e+02, /* 0xc41f6441 */
rb5 = -1.0250950928e+03, /* 0xc480230b */
rb6 = -4.8351919556e+02, /* 0xc3f1c275 */
sb1 = 3.0338060379e+01, /* 0x41f2b459 */
sb2 = 3.2579251099e+02, /* 0x43a2e571 */
sb3 = 1.5367296143e+03, /* 0x44c01759 */
sb4 = 3.1998581543e+03, /* 0x4547fdbb */
sb5 = 2.5530502930e+03, /* 0x451f90ce */
sb6 = 4.7452853394e+02, /* 0x43ed43a7 */
sb7 = -2.2440952301e+01; /* 0xc1b38712 */

/**
 * @funcname erff
 *
 * @description
 * Computes the error function of x, in float (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The error function of x.
 *
 * @globals
 * @table
 * @row{efx, const float, A constant of the algorithm}
 * @row{efx8, const float, A constant of the algorithm}
 * @row{erx, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @row{pa0, const float, A constant of the algorithm}
 * @row{pa1, const float, A constant of the algorithm}
 * @row{pa2, const float, A constant of the algorithm}
 * @row{pa3, const float, A constant of the algorithm}
 * @row{pa4, const float, A constant of the algorithm}
 * @row{pa5, const float, A constant of the algorithm}
 * @row{pa6, const float, A constant of the algorithm}
 * @row{pp0, const float, A constant of the algorithm}
 * @row{pp1, const float, A constant of the algorithm}
 * @row{pp2, const float, A constant of the algorithm}
 * @row{pp3, const float, A constant of the algorithm}
 * @row{pp4, const float, A constant of the algorithm}
 * @row{qa1, const float, A constant of the algorithm}
 * @row{qa2, const float, A constant of the algorithm}
 * @row{qa3, const float, A constant of the algorithm}
 * @row{qa4, const float, A constant of the algorithm}
 * @row{qa5, const float, A constant of the algorithm}
 * @row{qa6, const float, A constant of the algorithm}
 * @row{qq1, const float, A constant of the algorithm}
 * @row{qq2, const float, A constant of the algorithm}
 * @row{qq3, const float, A constant of the algorithm}
 * @row{qq4, const float, A constant of the algorithm}
 * @row{qq5, const float, A constant of the algorithm}
 * @row{ra0, const float, A constant of the algorithm}
 * @row{ra1, const float, A constant of the algorithm}
 * @row{ra2, const float, A constant of the algorithm}
 * @row{ra3, const float, A constant of the algorithm}
 * @row{ra4, const float, A constant of the algorithm}
 * @row{ra5, const float, A constant of the algorithm}
 * @row{ra6, const float, A constant of the algorithm}
 * @row{ra7, const float, A constant of the algorithm}
 * @row{rb0, const float, A constant of the algorithm}
 * @row{rb1, const float, A constant of the algorithm}
 * @row{rb2, const float, A constant of the algorithm}
 * @row{rb3, const float, A constant of the algorithm}
 * @row{rb4, const float, A constant of the algorithm}
 * @row{rb5, const float, A constant of the algorithm}
 * @row{rb6, const float, A constant of the algorithm}
 * @row{sa1, const float, A constant of the algorithm}
 * @row{sa2, const float, A constant of the algorithm}
 * @row{sa3, const float, A constant of the algorithm}
 * @row{sa4, const float, A constant of the algorithm}
 * @row{sa5, const float, A constant of the algorithm}
 * @row{sa6, const float, A constant of the algorithm}
 * @row{sa7, const float, A constant of the algorithm}
 * @row{sa8, const float, A constant of the algorithm}
 * @row{sb1, const float, A constant of the algorithm}
 * @row{sb2, const float, A constant of the algorithm}
 * @row{sb3, const float, A constant of the algorithm}
 * @row{sb4, const float, A constant of the algorithm}
 * @row{sb5, const float, A constant of the algorithm}
 * @row{sb6, const float, A constant of the algorithm}
 * @row{sb7, const float, A constant of the algorithm}
 * @row{tiny, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{P, float, A temporary of the computation}
 * @row{Q, float, A temporary of the computation}
 * @row{R, float, A temporary of the computation}
 * @row{S, float, A temporary of the computation}
 * @row{hx, int32_t, The bits of x}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix, int32_t, The bits of x}
 * @row{r, float, A temporary of the computation}
 * @row{s, float, A temporary of the computation}
 * @row{y, float, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ERFF_ERFF_01}: If @p x is finite and not zero, @p erff()
 *   shall return the error function of @p x within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ERFF_ERFF_02, LLRQ_LIBM_ERFF_ERFF_03,
 *     LLRQ_LIBM_ERFF_ERFF_04, LLRQ_LIBM_ERFF_ERFF_05, LLRQ_LIBM_ERFF_ERFF_06,
 *     LLRQ_LIBM_ERFF_ERFF_07, LLRQ_LIBM_ERFF_ERFF_08, LLRQ_LIBM_ERFF_ERFF_09,
 *     LLRQ_LIBM_ERFF_ERFF_10, LLRQ_LIBM_ERFF_ERFF_11, LLRQ_LIBM_ERFF_ERFF_12,
 *     LLRQ_LIBM_ERFF_ERFF_13, LLRQ_LIBM_ERFF_ERFF_14, LLRQ_LIBM_ERFF_ERFF_15}
 * - @hlrid{HLRQ_LIBM_ERFF_ERFF_02}: If @p x is +0 or -0, @p erff() shall return
 *   @p x.
 *   @traced_from{SRQ_LIBM_ERF_001}
 *   @traces_to{LLRQ_LIBM_ERFF_ERFF_02}
 * - @hlrid{HLRQ_LIBM_ERFF_ERFF_03}: If @p x is an infinity, @p erff() shall
 *   return 1 with the sign of @p x.
 *   @traced_from{SRQ_LIBM_ERF_001}
 *   @traces_to{LLRQ_LIBM_ERFF_ERFF_01}
 * - @hlrid{HLRQ_LIBM_ERFF_ERFF_04}: If @p x is a NaN, @p erff() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_ERF_001}
 *   @traces_to{LLRQ_LIBM_ERFF_ERFF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_01}: If @p ix, the bits of @p x without its sign
 *   bit, is at least @p{0x7f800000} (@p x is an infinity or a NaN), @p erff()
 *   shall return @p{(float)(1 - i) + one / x}, with @p i 2 if the sign bit of
 *   @p x is set and 0 if it is not.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_03, HLRQ_LIBM_ERFF_ERFF_04}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_02}: If @p ix is less than @p{0x04000000},
 *   @p erff() shall return @p{(float)0.125 * ((float)8.0 * x + efx8 * x)}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01, HLRQ_LIBM_ERFF_ERFF_02}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_03}: If @p ix is at least @p{0x04000000} and
 *   less than @p{0x31800000}, @p erff() shall return @p{x + efx * x}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_04}: If @p ix is at least @p{0x31800000} and
 *   less than @p{0x3f580000}, @p erff() shall set @p z to @p{x * x}, @p r to
 *   @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)))}, @p s to
 *   @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))))} and @p y
 *   to @p{r / s}, and return @p{x + x * y}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_05}: If @p ix is at least @p{0x3f580000} and
 *   less than @p{0x3fa00000}, @p erff() shall call @p fabsf() once with @p x
 *   and set @p s to its result minus @p one, @p P to
 *   @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 + s *
 *   pa6)))))} and @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 +
 *   s * (qa5 + s * qa6)))))}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_06}: If @p ix is at least @p{0x3f580000} and
 *   less than @p{0x3fa00000} and @p hx, the bits of @p x, is not less than 0,
 *   @p erff() shall return @p{erx + P / Q}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_07}: If @p ix is at least @p{0x3f580000} and
 *   less than @p{0x3fa00000} and @p hx is less than 0, @p erff() shall return
 *   @p{-erx - P / Q}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_08}: If @p ix is at least @p{0x40c00000} and
 *   less than @p{0x7f800000} and @p hx is not less than 0, @p erff() shall
 *   return @p{one - tiny}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_09}: If @p ix is at least @p{0x40c00000} and
 *   less than @p{0x7f800000} and @p hx is less than 0, @p erff() shall return
 *   @p{tiny - one}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_10}: If @p ix is at least @p{0x3fa00000} and
 *   less than @p{0x40c00000}, @p erff() shall call @p fabsf() once with @p x,
 *   store its result in @p x and set @p s to @p{one / (x * x)}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_11}: If @p ix is at least @p{0x3fa00000} and
 *   less than @p{0x4036DB6E}, @p erff() shall set @p R to
 *   @p{ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 + s * (ra6 +
 *   s * ra7))))))} and @p S to @p{one + s * (sa1 + s * (sa2 + s * (sa3 + s *
 *   (sa4 + s * (sa5 + s * (sa6 + s * (sa7 + s * sa8)))))))}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_12}: If @p ix is at least @p{0x4036DB6E} and
 *   less than @p{0x40c00000}, @p erff() shall set @p R to
 *   @p{rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (rb5 + s *
 *   rb6)))))} and @p S to @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 +
 *   s * (sb5 + s * (sb6 + s * sb7))))))}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_13}: If @p ix is at least @p{0x3fa00000} and
 *   less than @p{0x40c00000}, @p erff() shall set the bits of @p z to the bits
 *   of @p x with their low 12 bits 0 and @p r to the product of the results of
 *   @p{__ieee754_expf()} called once with @p{-z * z - (float)0.5625} and once
 *   with @p{(z - x) * (z + x) + R / S}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_14}: If @p ix is at least @p{0x3fa00000} and
 *   less than @p{0x40c00000} and @p hx is not less than 0, @p erff() shall
 *   return @p{one - r / x}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 * - @llrid{LLRQ_LIBM_ERFF_ERFF_15}: If @p ix is at least @p{0x3fa00000} and
 *   less than @p{0x40c00000} and @p hx is less than 0, @p erff() shall return
 *   @p{r / x - one}.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_01}, @llrref{LLRQ_LIBM_ERFF_ERFF_02},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_03}, @llrref{LLRQ_LIBM_ERFF_ERFF_04},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_05}, @llrref{LLRQ_LIBM_ERFF_ERFF_06},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_07}, @llrref{LLRQ_LIBM_ERFF_ERFF_08},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_09}, @llrref{LLRQ_LIBM_ERFF_ERFF_10},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_11}, @llrref{LLRQ_LIBM_ERFF_ERFF_12},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_13}, @llrref{LLRQ_LIBM_ERFF_ERFF_14},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_15}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_ERFF_ERFF_01},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_02}, @llrref{LLRQ_LIBM_ERFF_ERFF_03},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_04}, @llrref{LLRQ_LIBM_ERFF_ERFF_05},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_06}, @llrref{LLRQ_LIBM_ERFF_ERFF_07},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_08}, @llrref{LLRQ_LIBM_ERFF_ERFF_09},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_10}, @llrref{LLRQ_LIBM_ERFF_ERFF_11},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_12}, @llrref{LLRQ_LIBM_ERFF_ERFF_13},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_14}, @llrref{LLRQ_LIBM_ERFF_ERFF_15}
 * 3. If @p ix is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_01}
 *    1. Set @p i to @p{((uint32_t)hx >> 31) << 1}.
 *    2. Return @p{(float)(1 - i) + one / x}.
 * 4. If @p ix is less than @p{0x3f580000}: @llrref{LLRQ_LIBM_ERFF_ERFF_02},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_03}, @llrref{LLRQ_LIBM_ERFF_ERFF_04}
 *    1. If @p ix is less than @p{0x31800000}: @llrref{LLRQ_LIBM_ERFF_ERFF_02},
 *       @llrref{LLRQ_LIBM_ERFF_ERFF_03}
 *       1. If @p ix is less than @p{0x04000000}:
 *          @llrref{LLRQ_LIBM_ERFF_ERFF_02}
 *          1. Return @p{(float)0.125 * ((float)8.0 * x + efx8 * x)}.
 *       2. Return @p{x + efx * x}. @llrref{LLRQ_LIBM_ERFF_ERFF_03}
 *    2. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_ERFF_ERFF_04}
 *    3. Set @p r to @p{pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)))}.
 *       @llrref{LLRQ_LIBM_ERFF_ERFF_04}
 *    4. Set @p s to @p{one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z *
 *       qq5))))}. @llrref{LLRQ_LIBM_ERFF_ERFF_04}
 *    5. Set @p y to @p{r / s}. @llrref{LLRQ_LIBM_ERFF_ERFF_04}
 *    6. Return @p{x + x * y}. @llrref{LLRQ_LIBM_ERFF_ERFF_04}
 * 5. If @p ix is less than @p{0x3fa00000}: @llrref{LLRQ_LIBM_ERFF_ERFF_05},
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_06}, @llrref{LLRQ_LIBM_ERFF_ERFF_07}
 *    1. Set @p s to @p{fabsf(x) - one}. @llrref{LLRQ_LIBM_ERFF_ERFF_05}
 *    2. Set @p P to @p{pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s *
 *       (pa5 + s * pa6)))))}. @llrref{LLRQ_LIBM_ERFF_ERFF_05}
 *    3. Set @p Q to @p{one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s *
 *       (qa5 + s * qa6)))))}. @llrref{LLRQ_LIBM_ERFF_ERFF_05}
 *    4. If @p hx is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_ERFF_ERFF_06}
 *       1. Return @p{erx + P / Q}.
 *    5. Otherwise: @llrref{LLRQ_LIBM_ERFF_ERFF_07}
 *       1. Return @p{-erx - P / Q}.
 * 6. If @p ix is greater than or equal to @p{0x40c00000}:
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_08}, @llrref{LLRQ_LIBM_ERFF_ERFF_09}
 *    1. If @p hx is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_ERFF_ERFF_08}
 *       1. Return @p{one - tiny}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_ERFF_ERFF_09}
 *       1. Return @p{tiny - one}.
 * 7. Call @p fabsf() with the argument @p x, and store the result in @p x.
 *    @llrref{LLRQ_LIBM_ERFF_ERFF_10}
 * 8. Set @p s to @p{one / (x * x)}. @llrref{LLRQ_LIBM_ERFF_ERFF_10}
 * 9. If @p ix is less than @p{0x4036DB6E}: @llrref{LLRQ_LIBM_ERFF_ERFF_11}
 *    1. Set @p R to
 *       @p{ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (ra5 + s *
 *       (ra6 + s * ra7))))))}.
 *    2. Set @p S to
 *       @p{one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s * (sa5 + s *
 *       (sa6 + s * (sa7 + s * sa8)))))))}.
 * 10. Otherwise: @llrref{LLRQ_LIBM_ERFF_ERFF_12}
 *     1. Set @p R to @p{rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s *
 *        (rb5 + s * rb6)))))}.
 *     2. Set @p S to
 *        @p{one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (sb5 + s *
 *        (sb6 + s * sb7))))))}.
 * 11. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *     @llrref{LLRQ_LIBM_ERFF_ERFF_13}
 * 12. Use the macro @p SET_FLOAT_WORD() with the arguments @p z and
 *     @p{ix & 0xfffff000}. @llrref{LLRQ_LIBM_ERFF_ERFF_13}
 * 13. Set @p r to
 *     @p{__ieee754_expf(-z * z - (float)0.5625) * __ieee754_expf((z - x) * (z +
 *     x) + R / S)}. @llrref{LLRQ_LIBM_ERFF_ERFF_13}
 * 14. If @p hx is greater than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_ERFF_ERFF_14}
 *     1. Return @p{one - r / x}.
 * 15. Otherwise: @llrref{LLRQ_LIBM_ERFF_ERFF_15}
 *     1. Return @p{r / x - one}.
 *
 * @calls
 * - fabsf()
 * - `__ieee754_expf()`
 */
float
erff(float x)
{
	int32_t hx,ix,i;
	float R,S,P,Q,s,y,z,r;
	GET_FLOAT_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix >= 0x7f800000) {		/* erf(nan)=nan */
	    i = ((uint32_t)hx >> 31) << 1;
	    return (float)(1 - i) + one / x;	/* erf(+-inf)=+-1 */
	}

	if(ix < 0x3f580000) {		/* |x|<0.84375 */
	    if(ix < 0x31800000) { 	/* |x|<2**-28 */
	        if (ix < 0x04000000) {
		    /*avoid underflow */
		    return (float)0.125 * ((float)8.0 * x + efx8 * x);
		}
		return x + efx * x;
	    }
	    z = x * x;
	    r = pp0 + z * (pp1 + z * (pp2 + z * (pp3 + z * pp4)));
	    s = one + z * (qq1 + z * (qq2 + z * (qq3 + z * (qq4 + z * qq5))));
	    y = r / s;
	    return x + x * y;
	}
	if(ix < 0x3fa00000) {		/* 0.84375 <= |x| < 1.25 */
	    s = fabsf(x) - one;
	    P = pa0 + s * (pa1 + s * (pa2 + s * (pa3 + s * (pa4 + s * (pa5 +
		s * pa6)))));
	    Q = one + s * (qa1 + s * (qa2 + s * (qa3 + s * (qa4 + s * (qa5 +
		s * qa6)))));
	    if(hx >= 0) {
		return erx + P / Q;
	    } else {
		return -erx - P / Q;
	    }
	}
	if (ix >= 0x40c00000) {		/* inf>|x|>=6 */
	    if(hx >= 0) {
		return one - tiny;
	    } else {
		return tiny - one;
	    }
	}
	x = fabsf(x);
 	s = one / (x * x);
	if(ix < 0x4036DB6E) {	/* |x| < 1/0.35 */
	    R = ra0 + s * (ra1 + s * (ra2 + s * (ra3 + s * (ra4 + s * (
				ra5 + s * (ra6 + s * ra7))))));
	    S = one + s * (sa1 + s * (sa2 + s * (sa3 + s * (sa4 + s * (
				sa5 + s * (sa6 + s * (sa7 + s * sa8)))))));
	} else {	/* |x| >= 1/0.35 */
	    R = rb0 + s * (rb1 + s * (rb2 + s * (rb3 + s * (rb4 + s * (
				rb5 + s * rb6)))));
	    S = one + s * (sb1 + s * (sb2 + s * (sb3 + s * (sb4 + s * (
				sb5 + s * (sb6 + s * sb7))))));
	}
	GET_FLOAT_WORD(ix,x);
	SET_FLOAT_WORD(z,ix & 0xfffff000);
	r = __ieee754_expf(-z * z - (float)0.5625) *
	    __ieee754_expf((z - x) * (z + x) + R / S);
	if(hx >= 0) {
	    return one - r / x;
	} else {
	    return  r / x - one;
	}
}

/**
 * @funcname erfcf
 *
 * @description
 * Computes the complementary error function of x, in float (C standard), as the
 * complementary error function of x in double (erfc()) rounded to a float,
 * which keeps it within 0.5 ulp.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The complementary error function of x.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ERFF_ERFCF_01}: If @p x is finite and not zero, @p erfcf()
 *   shall return the complementary error function of @p x within 2 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ERFF_ERFCF_01}
 * - @hlrid{HLRQ_LIBM_ERFF_ERFCF_02}: If @p x is +0 or -0, @p erfcf() shall
 *   return 1.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERFF_ERFCF_01}
 * - @hlrid{HLRQ_LIBM_ERFF_ERFCF_03}: If @p x is +infinity, @p erfcf() shall
 *   return +0.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERFF_ERFCF_01}
 * - @hlrid{HLRQ_LIBM_ERFF_ERFCF_04}: If @p x is -infinity, @p erfcf() shall
 *   return 2.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERFF_ERFCF_01}
 * - @hlrid{HLRQ_LIBM_ERFF_ERFCF_05}: If @p x is a NaN, @p erfcf() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_ERF_002}
 *   @traces_to{LLRQ_LIBM_ERFF_ERFCF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ERFF_ERFCF_01}: @p erfcf() shall call @p erfc() once with
 *   @p x converted to a double, and return its result converted to a float,
 *   rounded in the current rounding direction.
 *   @traced_from{HLRQ_LIBM_ERFF_ERFCF_01, HLRQ_LIBM_ERFF_ERFCF_02,
 *     HLRQ_LIBM_ERFF_ERFCF_03, HLRQ_LIBM_ERFF_ERFCF_04,
 *     HLRQ_LIBM_ERFF_ERFCF_05}
 *
 * @design
 * 1. Call @p erfc() with the argument @p{(double)x}, and return its result
 *    converted to @p{float}. @llrref{LLRQ_LIBM_ERFF_ERFCF_01}
 *
 * @calls
 * - erfc()
 */
float
erfcf(float x)
{
	return (float)erfc((double)x);
}
