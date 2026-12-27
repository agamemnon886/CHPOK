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
 * lib/msun/ld128/invtrig.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld128/invtrig.c: the code for the long double of arm64
 * (binary128, whose leading bit is implicit), built for that architecture only,
 * the code for the other format being in libpok/libm/ld80/invtrig.c; the
 * polynomials P(), Q(), T_even() and T_odd(), static inline functions of the
 * header of the format (ld80/invtrig.h, ld128/invtrig.h), are functions of this
 * file, _ItL_P(), _ItL_Q(), _ItL_T_even() and _ItL_T_odd(), declared in
 * math_private.h, without the backslashes that continued their lines; the
 * coefficients that only they use (pS0 ..., qS1 ..., aT) are static, under
 * their own names (the header named them _ItL_pS0 ... with macros), and the
 * tables that asinl(), acosl(), atanl() and atan2l() use have the names that
 * the macros of the header gave them (_ItL_atanhi, _ItL_atanlo, _ItL_pi_lo),
 * declared in math_private.h; the header itself is not ported: its thresholds
 * are macros of libpok/libm/<arch>/_fpmath.h and math_private.h; the spaces at
 * the end of lines are removed; the file and the functions have Doxygen
 * headers, with their requirements.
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
 * functions of libm for the long double of arm64 (FreeBSD msun).
 */

#include "math_private.h"

/*
 * asinl() and acosl()
 */
static const long double
pS0 = 1.66666666666666666666666666666700314e-01L,
pS1 = -7.32816946414566252574527475428622708e-01L,
pS2 = 1.34215708714992334609030036562143589e+00L,
pS3 = -1.32483151677116409805070261790752040e+00L,
pS4 = 7.61206183613632558824485341162121989e-01L,
pS5 = -2.56165783329023486777386833928147375e-01L,
pS6 = 4.80718586374448793411019434585413855e-02L,
pS7 = -4.42523267167024279410230886239774718e-03L,
pS8 = 1.44551535183911458253205638280410064e-04L,
pS9 = -2.10558957916600254061591040482706179e-07L,
qS1 = -4.84690167848739751544716485245697428e+00L,
qS2 = 9.96619113536172610135016921140206980e+00L,
qS3 = -1.13177895428973036660836798461641458e+01L,
qS4 = 7.74004374389488266169304117714658761e+00L,
qS5 = -3.25871986053534084709023539900339905e+00L,
qS6 = 8.27830318881232209752469022352928864e-01L,
qS7 = -1.18768052702942805423330715206348004e-01L,
qS8 = 8.32600764660522313269101537926539470e-03L,
qS9 = -1.99407384882605586705979504567947007e-04L;

/*
 * atanl()
 */
const long double _ItL_atanhi[] = {
	 4.63647609000806116214256231461214397e-01L,
	 7.85398163397448309615660845819875699e-01L,
	 9.82793723247329067985710611014666038e-01L,
	 1.57079632679489661923132169163975140e+00L,
};

const long double _ItL_atanlo[] = {
	 4.89509642257333492668618435220297706e-36L,
	 2.16795253253094525619926100651083806e-35L,
	-2.31288434538183565909319952098066272e-35L,
	 4.33590506506189051239852201302167613e-35L,
};

static const long double aT[] = {
	 3.33333333333333333333333333333333125e-01L,
	-1.99999999999999999999999999999180430e-01L,
	 1.42857142857142857142857142125269827e-01L,
	-1.11111111111111111111110834490810169e-01L,
	 9.09090909090909090908522355708623681e-02L,
	-7.69230769230769230696553844935357021e-02L,
	 6.66666666666666660390096773046256096e-02L,
	-5.88235294117646671706582985209643694e-02L,
	 5.26315789473666478515847092020327506e-02L,
	-4.76190476189855517021024424991436144e-02L,
	 4.34782608678695085948531993458097026e-02L,
	-3.99999999632663469330634215991142368e-02L,
	 3.70370363987423702891250829918659723e-02L,
	-3.44827496515048090726669907612335954e-02L,
	 3.22579620681420149871973710852268528e-02L,
	-3.03020767654269261041647570626778067e-02L,
	 2.85641979882534783223403715930946138e-02L,
	-2.69824879726738568189929461383741323e-02L,
	 2.54194698498808542954187110873675769e-02L,
	-2.35083879708189059926183138130183215e-02L,
	 2.04832358998165364349957325067131428e-02L,
	-1.54489555488544397858507248612362957e-02L,
	 8.64492360989278761493037861575248038e-03L,
	-2.58521121597609872727919154569765469e-03L,
};

const long double _ItL_pi_lo = 8.67181013012378102479704402604335225e-35L;

/**
 * @funcname _ItL_P
 *
 * @description
 * Computes the numerator of the rational approximation of asinl() and acosl():
 * x times the polynomial in x of degree 9 with the coefficients pS0 to pS9, so
 * that asin(t) = t + t*P(t*t)/Q(t*t), for the long double of arm64 (binary128,
 * whose leading bit is implicit), by Horner's scheme.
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
 * @row{pS7, const long double, The coefficient of x raised to the power 8 in
 *   the result}
 * @row{pS8, const long double, The coefficient of x raised to the power 9 in
 *   the result}
 * @row{pS9, const long double, The coefficient of x raised to the power 10 in
 *   the result}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_INVTRIG_ARM64__ITL_P_01}: @p{_ItL_P()} shall return x
 *   times the polynomial of the coefficients pS0 to pS9 at x, evaluated by
 *   Horner's scheme (each operation rounded to a long double).
 *   @traced_from{SRQ_LIBM_TRIG_001, SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_INVTRIG_ARM64__ITL_P_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_INVTRIG_ARM64__ITL_P_01}: @p{_ItL_P()} shall return @p{x *
 *   (pS0 + x * (pS1 + x * (pS2 + x * (pS3 + x * (pS4 + x * (pS5 + x * (pS6 +
 *   x * (pS7 + x * (pS8 + x * pS9)))))))))}.
 *   @traced_from{HLRQ_LIBM_INVTRIG_ARM64__ITL_P_01}
 *
 * @design
 * 1. Return @p{(x * (pS0 + x * (pS1 + x * (pS2 + x * (pS3 + x * (pS4 + x *
 *    (pS5 + x * (pS6 + x * (pS7 + x * (pS8 + x * pS9))))))))))}.
 *    @llrref{LLRQ_LIBM_INVTRIG_ARM64__ITL_P_01}
 *
 * @calls
 * None.
 */
long double
_ItL_P(long double x)
{

	return (x * (pS0 + x * (pS1 + x * (pS2 + x * (pS3 + x *
		(pS4 + x * (pS5 + x * (pS6 + x * (pS7 + x * (pS8 + x *
		pS9))))))))));
}

/**
 * @funcname _ItL_Q
 *
 * @description
 * Computes the denominator of the rational approximation of asinl() and
 * acosl(): 1 plus x times the polynomial in x of degree 8 with the coefficients
 * qS1 to qS9, for the long double of arm64 (binary128, whose leading bit is
 * implicit), by Horner's scheme.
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
 * @row{qS6, const long double, The coefficient of x raised to the power 6}
 * @row{qS7, const long double, The coefficient of x raised to the power 7}
 * @row{qS8, const long double, The coefficient of x raised to the power 8}
 * @row{qS9, const long double, The coefficient of x raised to the power 9}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_INVTRIG_ARM64__ITL_Q_01}: @p{_ItL_Q()} shall return 1 plus
 *   x times the polynomial of the coefficients qS1 to qS9 at x, evaluated by
 *   Horner's scheme (each operation rounded to a long double).
 *   @traced_from{SRQ_LIBM_TRIG_001, SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_INVTRIG_ARM64__ITL_Q_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_INVTRIG_ARM64__ITL_Q_01}: @p{_ItL_Q()} shall return
 *   @p{1.0 + x * (qS1 + x * (qS2 + x * (qS3 + x * (qS4 + x * (qS5 + x * (qS6 +
 *   x * (qS7 + x * (qS8 + x * qS9))))))))}.
 *   @traced_from{HLRQ_LIBM_INVTRIG_ARM64__ITL_Q_01}
 *
 * @design
 * 1. Return @p{(1.0 + x * (qS1 + x * (qS2 + x * (qS3 + x * (qS4 + x * (qS5 +
 *    x * (qS6 + x * (qS7 + x * (qS8 + x * qS9)))))))))}.
 *    @llrref{LLRQ_LIBM_INVTRIG_ARM64__ITL_Q_01}
 *
 * @calls
 * None.
 */
long double
_ItL_Q(long double x)
{

	return (1.0 + x * (qS1 + x * (qS2 + x * (qS3 + x * (qS4 + x *
		(qS5 + x * (qS6 + x * (qS7 + x * (qS8 + x * qS9)))))))));
}

/**
 * @funcname _ItL_T_even
 *
 * @description
 * Computes the even terms of the polynomial of atanl(): the polynomial in x of
 * degree 11 with the coefficients aT[0], aT[2] ... aT[22] (x being the fourth
 * power of the reduced argument), for the long double of arm64 (binary128,
 * whose leading bit is implicit), by Horner's scheme.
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
 * - @hlrid{HLRQ_LIBM_INVTRIG_ARM64__ITL_T_EVEN_01}: @p{_ItL_T_even()} shall
 *   return the polynomial of the coefficients aT[0], aT[2] ... aT[22] at x,
 *   evaluated by Horner's scheme (each operation rounded to a long double).
 *   @traced_from{SRQ_LIBM_TRIG_003, SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_INVTRIG_ARM64__ITL_T_EVEN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_INVTRIG_ARM64__ITL_T_EVEN_01}: @p{_ItL_T_even()} shall
 *   return @p{aT[0] + x * (aT[2] + x * (aT[4] + x * (aT[6] + x * (aT[8] + x *
 *   (aT[10] + x * (aT[12] + x * (aT[14] + x * (aT[16] + x * (aT[18] + x *
 *   (aT[20] + x * aT[22]))))))))))}.
 *   @traced_from{HLRQ_LIBM_INVTRIG_ARM64__ITL_T_EVEN_01}
 *
 * @design
 * 1. Return @p{(aT[0] + x * (aT[2] + x * (aT[4] + x * (aT[6] + x * (aT[8] + x *
 *    (aT[10] + x * (aT[12] + x * (aT[14] + x * (aT[16] + x * (aT[18] + x *
 *    (aT[20] + x * aT[22])))))))))))}.
 *    @llrref{LLRQ_LIBM_INVTRIG_ARM64__ITL_T_EVEN_01}
 *
 * @calls
 * None.
 */
long double
_ItL_T_even(long double x)
{

	return (aT[0] + x * (aT[2] + x * (aT[4] + x * (aT[6] + x *
		(aT[8] + x * (aT[10] + x * (aT[12] + x * (aT[14] + x *
		(aT[16] + x * (aT[18] + x * (aT[20] + x * aT[22])))))))))));
}

/**
 * @funcname _ItL_T_odd
 *
 * @description
 * Computes the odd terms of the polynomial of atanl(): the polynomial in x of
 * degree 11 with the coefficients aT[1], aT[3] ... aT[23] (x being the fourth
 * power of the reduced argument), for the long double of arm64 (binary128,
 * whose leading bit is implicit), by Horner's scheme.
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
 * - @hlrid{HLRQ_LIBM_INVTRIG_ARM64__ITL_T_ODD_01}: @p{_ItL_T_odd()} shall
 *   return the polynomial of the coefficients aT[1], aT[3] ... aT[23] at x,
 *   evaluated by Horner's scheme (each operation rounded to a long double).
 *   @traced_from{SRQ_LIBM_TRIG_003, SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_INVTRIG_ARM64__ITL_T_ODD_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_INVTRIG_ARM64__ITL_T_ODD_01}: @p{_ItL_T_odd()} shall
 *   return @p{aT[1] + x * (aT[3] + x * (aT[5] + x * (aT[7] + x * (aT[9] + x *
 *   (aT[11] + x * (aT[13] + x * (aT[15] + x * (aT[17] + x * (aT[19] + x *
 *   (aT[21] + x * aT[23]))))))))))}.
 *   @traced_from{HLRQ_LIBM_INVTRIG_ARM64__ITL_T_ODD_01}
 *
 * @design
 * 1. Return @p{(aT[1] + x * (aT[3] + x * (aT[5] + x * (aT[7] + x * (aT[9] + x *
 *    (aT[11] + x * (aT[13] + x * (aT[15] + x * (aT[17] + x * (aT[19] + x *
 *    (aT[21] + x * aT[23])))))))))))}.
 *    @llrref{LLRQ_LIBM_INVTRIG_ARM64__ITL_T_ODD_01}
 *
 * @calls
 * None.
 */
long double
_ItL_T_odd(long double x)
{

	return (aT[1] + x * (aT[3] + x * (aT[5] + x * (aT[7] + x *
		(aT[9] + x * (aT[11] + x * (aT[13] + x * (aT[15] + x *
		(aT[17] + x * (aT[19] + x * (aT[21] + x * aT[23])))))))))));
}
