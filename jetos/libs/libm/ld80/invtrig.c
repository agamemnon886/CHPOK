/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2008 David Schultz <das@FreeBSD.ORG>
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/ld80/invtrig.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld80/invtrig.c: the code for the long double of x86_64 (the
 * 80-bit extended format, whose leading bit is explicit), built for that
 * architecture only, the code for the other format being in
 * libpok/libm/ld128/invtrig.c; the polynomials P(), Q(), T_even() and T_odd(),
 * static inline functions of the header of the format (ld80/invtrig.h,
 * ld128/invtrig.h), are functions of this file, _ItL_P(), _ItL_Q(),
 * _ItL_T_even() and _ItL_T_odd(), declared in math_private.h, without the
 * backslashes that continued their lines; the coefficients that only they use
 * (pS0 ..., qS1 ..., aT) are static, under their own names (the header named
 * them _ItL_pS0 ... with macros), and the tables that asinl(), acosl(), atanl()
 * and atan2l() use have the names that the macros of the header gave them
 * (_ItL_atanhi, _ItL_atanlo, _ItL_pi_lo), declared in math_private.h; the
 * header itself is not ported: its thresholds are macros of
 * libpok/libm/<arch>/_fpmath.h and math_private.h; the type LONGDOUBLE of the
 * header (a struct for STRUCT_DECLS, which nothing defines) is long double; the
 * file and the functions have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * The tables and the polynomials of the long double inverse trigonometric
 * functions of libm for the long double of x86_64 (FreeBSD msun).
 */

#include "math_private.h"

/*
 * asinl() and acosl()
 */
static const long double
pS0 = 1.66666666666666666631e-01L,
pS1 = -4.16313987993683104320e-01L,
pS2 = 3.69068046323246813704e-01L,
pS3 = -1.36213932016738603108e-01L,
pS4 = 1.78324189708471965733e-02L,
pS5 = -2.19216428382605211588e-04L,
pS6 = -7.10526623669075243183e-06L,
qS1 = -2.94788392796209867269e+00L,
qS2 = 3.27309890266528636716e+00L,
qS3 = -1.68285799854822427013e+00L,
qS4 = 3.90699412641738801874e-01L,
qS5 = -3.14365703596053263322e-02L;

/*
 * atanl()
 */
const long double _ItL_atanhi[] = {
	 4.63647609000806116202e-01L,
	 7.85398163397448309628e-01L,
	 9.82793723247329067960e-01L,
	 1.57079632679489661926e+00L,
};

const long double _ItL_atanlo[] = {
	 1.18469937025062860669e-20L,
	-1.25413940316708300586e-20L,
	 2.55232234165405176172e-20L,
	-2.50827880633416601173e-20L,
};

static const long double aT[] = {
	 3.33333333333333333017e-01L,
	-1.99999999999999632011e-01L,
	 1.42857142857046531280e-01L,
	-1.11111111100562372733e-01L,
	 9.09090902935647302252e-02L,
	-7.69230552476207730353e-02L,
	 6.66661718042406260546e-02L,
	-5.88158892835030888692e-02L,
	 5.25499891539726639379e-02L,
	-4.70119845393155721494e-02L,
	 4.03539201366454414072e-02L,
	-2.91303858419364158725e-02L,
	 1.24822046299269234080e-02L,
};

const long double _ItL_pi_lo = -5.01655761266833202345e-20L;

/**
 * @funcname _ItL_P
 *
 * @description
 * Computes the numerator of the rational approximation of asinl() and acosl():
 * x times the polynomial in x of degree 6 with the coefficients pS0 to pS6, so
 * that asin(t) = t + t*P(t*t)/Q(t*t), for the long double of x86_64 (the 80-bit
 * extended format, whose significand holds its leading bit), by Horner's
 * scheme.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The value of the polynomial.
 *
 * @globals
 * @table
 * @row{pS0, const long double, The coefficient of x raised to the power 1 in
 *   the result}
 * @row{pS1, const long double, The coefficient of x raised to the power 2 in
 *   the result}
 * @row{pS2, const long double, The coefficient of x raised to the power 3 in
 *   the result}
 * @row{pS3, const long double, The coefficient of x raised to the power 4 in
 *   the result}
 * @row{pS4, const long double, The coefficient of x raised to the power 5 in
 *   the result}
 * @row{pS5, const long double, The coefficient of x raised to the power 6 in
 *   the result}
 * @row{pS6, const long double, The coefficient of x raised to the power 7 in
 *   the result}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_INVTRIG_X86_64__ITL_P_01}: @p{_ItL_P()} shall return x
 *   times the polynomial of the coefficients pS0 to pS6 at x, evaluated by
 *   Horner's scheme (each operation rounded to a long double).
 *   @traced_from{SRQ_LIBM_TRIG_001, SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_INVTRIG_X86_64__ITL_P_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_INVTRIG_X86_64__ITL_P_01}: @p{_ItL_P()} shall return
 *   @p{x * (pS0 + x * (pS1 + x * (pS2 + x * (pS3 + x * (pS4 + x * (pS5 + x *
 *   pS6))))))}.
 *   @traced_from{HLRQ_LIBM_INVTRIG_X86_64__ITL_P_01}
 *
 * @design
 * 1. Return @p{(x * (pS0 + x * (pS1 + x * (pS2 + x * (pS3 + x * (pS4 + x *
 *    (pS5 + x * pS6)))))))}. @llrref{LLRQ_LIBM_INVTRIG_X86_64__ITL_P_01}
 *
 * @calls
 * None.
 */
long double
_ItL_P(long double x)
{

	return (x * (pS0 + x * (pS1 + x * (pS2 + x * (pS3 + x *
		(pS4 + x * (pS5 + x * pS6)))))));
}

/**
 * @funcname _ItL_Q
 *
 * @description
 * Computes the denominator of the rational approximation of asinl() and
 * acosl(): 1 plus x times the polynomial in x of degree 4 with the coefficients
 * qS1 to qS5, for the long double of x86_64 (the 80-bit extended format, whose
 * significand holds its leading bit), by Horner's scheme.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The value of the polynomial.
 *
 * @globals
 * @table
 * @row{qS1, const long double, The coefficient of x raised to the power 1}
 * @row{qS2, const long double, The coefficient of x raised to the power 2}
 * @row{qS3, const long double, The coefficient of x raised to the power 3}
 * @row{qS4, const long double, The coefficient of x raised to the power 4}
 * @row{qS5, const long double, The coefficient of x raised to the power 5}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_INVTRIG_X86_64__ITL_Q_01}: @p{_ItL_Q()} shall return 1
 *   plus x times the polynomial of the coefficients qS1 to qS5 at x, evaluated
 *   by Horner's scheme (each operation rounded to a long double).
 *   @traced_from{SRQ_LIBM_TRIG_001, SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_INVTRIG_X86_64__ITL_Q_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_INVTRIG_X86_64__ITL_Q_01}: @p{_ItL_Q()} shall return
 *   @p{1.0 + x * (qS1 + x * (qS2 + x * (qS3 + x * (qS4 + x * qS5))))}.
 *   @traced_from{HLRQ_LIBM_INVTRIG_X86_64__ITL_Q_01}
 *
 * @design
 * 1. Return @p{(1.0 + x * (qS1 + x * (qS2 + x * (qS3 + x * (qS4 + x *
 *    qS5)))))}. @llrref{LLRQ_LIBM_INVTRIG_X86_64__ITL_Q_01}
 *
 * @calls
 * None.
 */
long double
_ItL_Q(long double x)
{

	return (1.0 + x * (qS1 + x * (qS2 + x * (qS3 + x * (qS4 + x * qS5)))));
}

/**
 * @funcname _ItL_T_even
 *
 * @description
 * Computes the even terms of the polynomial of atanl(): the polynomial in x of
 * degree 6 with the coefficients aT[0], aT[2] ... aT[12] (x being the fourth
 * power of the reduced argument), for the long double of x86_64 (the 80-bit
 * extended format, whose significand holds its leading bit), by Horner's
 * scheme.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The value of the polynomial.
 *
 * @globals
 * @table
 * @row{aT, const long double[], The coefficients of the polynomial of the arc
 *   tangent}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_INVTRIG_X86_64__ITL_T_EVEN_01}: @p{_ItL_T_even()} shall
 *   return the polynomial of the coefficients aT[0], aT[2] ... aT[12] at x,
 *   evaluated by Horner's scheme (each operation rounded to a long double).
 *   @traced_from{SRQ_LIBM_TRIG_003, SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_INVTRIG_X86_64__ITL_T_EVEN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_INVTRIG_X86_64__ITL_T_EVEN_01}: @p{_ItL_T_even()} shall
 *   return @p{aT[0] + x * (aT[2] + x * (aT[4] + x * (aT[6] + x * (aT[8] + x *
 *   (aT[10] + x * aT[12])))))}.
 *   @traced_from{HLRQ_LIBM_INVTRIG_X86_64__ITL_T_EVEN_01}
 *
 * @design
 * 1. Return @p{(aT[0] + x * (aT[2] + x * (aT[4] + x * (aT[6] + x * (aT[8] + x *
 *    (aT[10] + x * aT[12]))))))}.
 *    @llrref{LLRQ_LIBM_INVTRIG_X86_64__ITL_T_EVEN_01}
 *
 * @calls
 * None.
 */
long double
_ItL_T_even(long double x)
{

	return (aT[0] + x * (aT[2] + x * (aT[4] + x * (aT[6] + x *
		(aT[8] + x * (aT[10] + x * aT[12]))))));
}

/**
 * @funcname _ItL_T_odd
 *
 * @description
 * Computes the odd terms of the polynomial of atanl(): the polynomial in x of
 * degree 5 with the coefficients aT[1], aT[3] ... aT[11] (x being the fourth
 * power of the reduced argument), for the long double of x86_64 (the 80-bit
 * extended format, whose significand holds its leading bit), by Horner's
 * scheme.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The value of the polynomial.
 *
 * @globals
 * @table
 * @row{aT, const long double[], The coefficients of the polynomial of the arc
 *   tangent}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_INVTRIG_X86_64__ITL_T_ODD_01}: @p{_ItL_T_odd()} shall
 *   return the polynomial of the coefficients aT[1], aT[3] ... aT[11] at x,
 *   evaluated by Horner's scheme (each operation rounded to a long double).
 *   @traced_from{SRQ_LIBM_TRIG_003, SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_INVTRIG_X86_64__ITL_T_ODD_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_INVTRIG_X86_64__ITL_T_ODD_01}: @p{_ItL_T_odd()} shall
 *   return @p{aT[1] + x * (aT[3] + x * (aT[5] + x * (aT[7] + x * (aT[9] + x *
 *   aT[11]))))}.
 *   @traced_from{HLRQ_LIBM_INVTRIG_X86_64__ITL_T_ODD_01}
 *
 * @design
 * 1. Return @p{(aT[1] + x * (aT[3] + x * (aT[5] + x * (aT[7] + x * (aT[9] + x *
 *    aT[11])))))}. @llrref{LLRQ_LIBM_INVTRIG_X86_64__ITL_T_ODD_01}
 *
 * @calls
 * None.
 */
long double
_ItL_T_odd(long double x)
{

	return (aT[1] + x * (aT[3] + x * (aT[5] + x * (aT[7] + x *
		(aT[9] + x * aT[11])))));
}
