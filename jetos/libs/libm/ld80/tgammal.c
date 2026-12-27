/*-
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Copyright (c) 1992, 1993
 *	The Regents of the University of California.  All rights reserved.
 * Copyright (c) 1985, 1993
 *	The Regents of the University of California.  All rights reserved.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-23: ported from FreeBSD
 * lib/msun/ld80/b_tgammal.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld80/tgammal.c: the code for the long double of x86_64 (the
 * 80-bit extended format, whose leading bit is explicit), built for that
 * architecture only, the code for the other format being in
 * libpok/libm/ld128/tgammal.c; ld80/b_logl.c and ld80/b_expl.c, which it
 * includes, are written in this file (the second copyright line is that of
 * b_expl.c): struct Double is libm_ddl_t of math_private.h, its members a and b
 * hi and lo; N of b_logl.c is LOG_D_N of math_private.h, as in
 * libpok/libm/tgamma.c; sinpil() and cospil(), which the library doesn't have,
 * are __kernel_sinpil() and __kernel_cospil() (ld80/k_sinpil.c, k_cospil.c),
 * for the arguments of at most 1/4 that neg_gam() passes; tgammal() returns a
 * NaN argument at once, so that its comparisons don't raise FE_INVALID for a
 * quiet NaN, and makes the infinity above xmax by a multiplication by LDBL_MAX,
 * which raises FE_OVERFLOW (FreeBSD's x / 0 raised FE_DIVBYZERO); ENTERI() and
 * RETURNI(), which do nothing on x86_64 but return, are left out (a plain
 * return) and so is <ieeefp.h>, for i386; the constants of LD80C() and their
 * macros are long doubles initialised with the decimal values, which is what
 * LD80C() gives on x86_64; the checks of the long double format (#error), which
 * libpok/libm/x86_64/_fpmath.h makes, are left out; the space at the end of a
 * line is removed; the locals that the functions don't use (logx of
 * large_gam(), rhi and rlo of smaller_gam()) are left out (-Wunused-variable);
 * the comments that described __log__D(), __exp__D() and smaller_gam() are in
 * their Doxygen headers; fixed in neg_gam(): below -1753, where gamma(1-x)
 * overflows, FreeBSD squared expl() of half of lgammal(x), which lost about 15
 * bits where the result is normal (the absolute error of lgammal(), about
 * 11400, becomes a relative one) and stored the sign in signgam, which
 * tgammal() is not to change: neg_gam() computes the logarithm of the result in
 * extra precision from large_gam() of 1 - x and __log__D() of pi over the sine,
 * and passes it to __exp__D(), as neg_gam() of libpok/libm/tgamma.c does below
 * -170 (the rounding correction with its sign), the locals lg and lsine holding
 * the two logarithms; and the result is 0 below -1766, where every value of the
 * gamma function is less than half of the smallest subnormal, where FreeBSD
 * returned 0 below -1760 (the values near the poles from -1765 to -1760 are
 * subnormals: errors up to 5.4e10 ulp); fixed in __exp__D(): the results of an
 * argument below lntiny and above lnhuge are 2 raised to the powers 2 *
 * LDBL_MIN_EXP and 2 * LDBL_MAX_EXP, 0 and an infinity, where FreeBSD kept the
 * 2 raised to the powers -5000 and 5000 of the double version, finite long
 * doubles; the file and the functions have Doxygen headers, with their
 * requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces; if and else
 * instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: pos_gam() is the part of tgammal()
 * for a positive argument, which neg_gam() calls too: it called tgammal() again
 * (no recursion). At -2 raised to the power -116, tgammal() returns 1/x as it
 * does near 0.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The original code, FreeBSD's old svn r93211, contain the following
 * attribution:
 *
 *    This code by P. McIlroy, Oct 1992;
 *
 *    The financial support of UUNET Communications Services is greatfully
 *    acknowledged.
 *
 * bsdrc/b_tgamma.c converted to long double by Steven G. Kargl.
 */

/*
 * See bsdsrc/t_tgamma.c for implementation details.
 */

/**
 * @file
 * tgammal() of libm for the long double of x86_64 (FreeBSD msun, from 4.4BSD):
 * the gamma function.
 */

#include <float.h>

#include <math.h>
#include "fpmath.h"
#include "math_private.h"

/*
 * See bsdsrc/b_log.c for implementation details.
 *
 * bsdrc/b_log.c converted to long double by Steven G. Kargl.
 */

/*
 * Coefficients in the polynomial approximation of log(1+f/F).
 * Domain of x is [0,1./256] with 2**(-84.48) precision.
 */
static const long double
    A1 = 8.33333333333333333356e-02L,
    A2 = 1.25000000000000000781e-02L,
    A3 = 2.23214285711721994134e-03L,
    A4 = 4.34030476540000360640e-04L;

/*
 * Table of log(Fj) = logF_head[j] + logF_tail[j], for Fj = 1+j/128.
 * Used for generation of extend precision logarithms.
 * The constant 35184372088832 is 2^45, so the divide is exact.
 * It ensures correct reading of logF_head, even for inaccurate
 * decimal-to-binary conversion routines.  (Everybody gets the
 * right answer for integers less than 2^53.)
 * Values for log(F) were generated using error < 10^-57 absolute
 * with the bc -l package.
 */

static double logF_head[LOG_D_N + 1] = {
	0.,
	.007782140442060381246,
	.015504186535963526694,
	.023167059281547608406,
	.030771658666765233647,
	.038318864302141264488,
	.045809536031242714670,
	.053244514518837604555,
	.060624621816486978786,
	.067950661908525944454,
	.075223421237524235039,
	.082443669210988446138,
	.089612158689760690322,
	.096729626458454731618,
	.103796793681567578460,
	.110814366340264314203,
	.117783035656430001836,
	.124703478501032805070,
	.131576357788617315236,
	.138402322859292326029,
	.145182009844575077295,
	.151916042025732167530,
	.158605030176659056451,
	.165249572895390883786,
	.171850256926518341060,
	.178407657472689606947,
	.184922338493834104156,
	.191394852999565046047,
	.197825743329758552135,
	.204215541428766300668,
	.210564769107350002741,
	.216873938300523150246,
	.223143551314024080056,
	.229374101064877322642,
	.235566071312860003672,
	.241719936886966024758,
	.247836163904594286577,
	.253915209980732470285,
	.259957524436686071567,
	.265963548496984003577,
	.271933715484010463114,
	.277868451003087102435,
	.283768173130738432519,
	.289633292582948342896,
	.295464212893421063199,
	.301261330578199704177,
	.307025035294827830512,
	.312755710004239517729,
	.318453731118097493890,
	.324119468654316733591,
	.329753286372579168528,
	.335355541920762334484,
	.340926586970454081892,
	.346466767346100823488,
	.351976423156884266063,
	.357455888922231679316,
	.362905493689140712376,
	.368325561158599157352,
	.373716409793814818840,
	.379078352934811846353,
	.384411698910298582632,
	.389716751140440464951,
	.394993808240542421117,
	.400243164127459749579,
	.405465108107819105498,
	.410659924985338875558,
	.415827895143593195825,
	.420969294644237379543,
	.426084395310681429691,
	.431173464818130014464,
	.436236766774527495726,
	.441274560805140936281,
	.446287102628048160113,
	.451274644139630254358,
	.456237433481874177232,
	.461175715122408291790,
	.466089729924533457960,
	.470979715219073113985,
	.475845904869856894947,
	.480688529345570714212,
	.485507815781602403149,
	.490303988045525329653,
	.495077266798034543171,
	.499827869556611403822,
	.504556010751912253908,
	.509261901790523552335,
	.513945751101346104405,
	.518607764208354637958,
	.523248143765158602036,
	.527867089620485785417,
	.532464798869114019908,
	.537041465897345915436,
	.541597282432121573947,
	.546132437597407260909,
	.550647117952394182793,
	.555141507540611200965,
	.559615787935399566777,
	.564070138285387656651,
	.568504735352689749561,
	.572919753562018740922,
	.577315365035246941260,
	.581691739635061821900,
	.586049045003164792433,
	.590387446602107957005,
	.594707107746216934174,
	.599008189645246602594,
	.603290851438941899687,
	.607555250224322662688,
	.611801541106615331955,
	.616029877215623855590,
	.620240409751204424537,
	.624433288012369303032,
	.628608659422752680256,
	.632766669570628437213,
	.636907462236194987781,
	.641031179420679109171,
	.645137961373620782978,
	.649227946625615004450,
	.653301272011958644725,
	.657358072709030238911,
	.661398482245203922502,
	.665422632544505177065,
	.669430653942981734871,
	.673422675212350441142,
	.677398823590920073911,
	.681359224807238206267,
	.685304003098281100392,
	.689233281238557538017,
	.693147180560117703862
};

static double logF_tail[LOG_D_N + 1] = {
	0.,
	-.00000000000000543229938420049,
	 .00000000000000172745674997061,
	-.00000000000001323017818229233,
	-.00000000000001154527628289872,
	-.00000000000000466529469958300,
	 .00000000000005148849572685810,
	-.00000000000002532168943117445,
	-.00000000000005213620639136504,
	-.00000000000001819506003016881,
	 .00000000000006329065958724544,
	 .00000000000008614512936087814,
	-.00000000000007355770219435028,
	 .00000000000009638067658552277,
	 .00000000000007598636597194141,
	 .00000000000002579999128306990,
	-.00000000000004654729747598444,
	-.00000000000007556920687451336,
	 .00000000000010195735223708472,
	-.00000000000017319034406422306,
	-.00000000000007718001336828098,
	 .00000000000010980754099855238,
	-.00000000000002047235780046195,
	-.00000000000008372091099235912,
	 .00000000000014088127937111135,
	 .00000000000012869017157588257,
	 .00000000000017788850778198106,
	 .00000000000006440856150696891,
	 .00000000000016132822667240822,
	-.00000000000007540916511956188,
	-.00000000000000036507188831790,
	 .00000000000009120937249914984,
	 .00000000000018567570959796010,
	-.00000000000003149265065191483,
	-.00000000000009309459495196889,
	 .00000000000017914338601329117,
	-.00000000000001302979717330866,
	 .00000000000023097385217586939,
	 .00000000000023999540484211737,
	 .00000000000015393776174455408,
	-.00000000000036870428315837678,
	 .00000000000036920375082080089,
	-.00000000000009383417223663699,
	 .00000000000009433398189512690,
	 .00000000000041481318704258568,
	-.00000000000003792316480209314,
	 .00000000000008403156304792424,
	-.00000000000034262934348285429,
	 .00000000000043712191957429145,
	-.00000000000010475750058776541,
	-.00000000000011118671389559323,
	 .00000000000037549577257259853,
	 .00000000000013912841212197565,
	 .00000000000010775743037572640,
	 .00000000000029391859187648000,
	-.00000000000042790509060060774,
	 .00000000000022774076114039555,
	 .00000000000010849569622967912,
	-.00000000000023073801945705758,
	 .00000000000015761203773969435,
	 .00000000000003345710269544082,
	-.00000000000041525158063436123,
	 .00000000000032655698896907146,
	-.00000000000044704265010452446,
	 .00000000000034527647952039772,
	-.00000000000007048962392109746,
	 .00000000000011776978751369214,
	-.00000000000010774341461609578,
	 .00000000000021863343293215910,
	 .00000000000024132639491333131,
	 .00000000000039057462209830700,
	-.00000000000026570679203560751,
	 .00000000000037135141919592021,
	-.00000000000017166921336082431,
	-.00000000000028658285157914353,
	-.00000000000023812542263446809,
	 .00000000000006576659768580062,
	-.00000000000028210143846181267,
	 .00000000000010701931762114254,
	 .00000000000018119346366441110,
	 .00000000000009840465278232627,
	-.00000000000033149150282752542,
	-.00000000000018302857356041668,
	-.00000000000016207400156744949,
	 .00000000000048303314949553201,
	-.00000000000071560553172382115,
	 .00000000000088821239518571855,
	-.00000000000030900580513238244,
	-.00000000000061076551972851496,
	 .00000000000035659969663347830,
	 .00000000000035782396591276383,
	-.00000000000046226087001544578,
	 .00000000000062279762917225156,
	 .00000000000072838947272065741,
	 .00000000000026809646615211673,
	-.00000000000010960825046059278,
	 .00000000000002311949383800537,
	-.00000000000058469058005299247,
	-.00000000000002103748251144494,
	-.00000000000023323182945587408,
	-.00000000000042333694288141916,
	-.00000000000043933937969737844,
	 .00000000000041341647073835565,
	 .00000000000006841763641591466,
	 .00000000000047585534004430641,
	 .00000000000083679678674757695,
	-.00000000000085763734646658640,
	 .00000000000021913281229340092,
	-.00000000000062242842536431148,
	-.00000000000010983594325438430,
	 .00000000000065310431377633651,
	-.00000000000047580199021710769,
	-.00000000000037854251265457040,
	 .00000000000040939233218678664,
	 .00000000000087424383914858291,
	 .00000000000025218188456842882,
	-.00000000000003608131360422557,
	-.00000000000050518555924280902,
	 .00000000000078699403323355317,
	-.00000000000067020876961949060,
	 .00000000000016108575753932458,
	 .00000000000058527188436251509,
	-.00000000000035246757297904791,
	-.00000000000018372084495629058,
	 .00000000000088606689813494916,
	 .00000000000066486268071468700,
	 .00000000000063831615170646519,
	 .00000000000025144230728376072,
	-.00000000000017239444525614834
};

/**
 * @funcname __log__D
 *
 * @description
 * Computes the natural logarithm of x in extra precision, as hi plus lo, hi
 * rounded to 24 bits (FreeBSD: to 63 bits), by Tang's method of tables (P.
 * Tang, Table-Driven Implementation of the Logarithm in IEEE Floating-Point
 * Arithmetic, ACM Trans. Math. Software 16(4), 378-400, 1990): x is 2 raised to
 * the power m times F(1 + f/F), with F = 1 + j/128 and the magnitude of f/F at
 * most 1/256; the logarithms of 2 and of F come in two parts from the tables,
 * that of 1 + f/F from 2 f/(2F + f) and a polynomial. tgammal() uses it for the
 * logarithm of the gamma function.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, finite and greater than 0 (tgammal()
 *   passes values from 3 to about 2 raised to the power 53).}
 * @endtable
 *
 * @return The logarithm of x as hi plus lo.
 *
 * @globals
 * @table
 * @row{A1, const long double, A coefficient of the polynomial of log(1 + f/F)}
 * @row{A2, const long double, A coefficient of the polynomial}
 * @row{A3, const long double, A coefficient of the polynomial}
 * @row{A4, const long double, A coefficient of the polynomial}
 * @row{logF_head, double[], The high parts of the logarithms of 1 + j/128, and
 *   of 2 at index 128}
 * @row{logF_tail, double[], The low parts of the logarithms of 1 + j/128, and
 *   of 2 at index 128}
 * @endtable
 *
 * @locals
 * @table
 * @row{m, int, The exponent of x}
 * @row{j, int, The index of F in the tables}
 * @row{F, long double, 1 + j/128, the nearest to g}
 * @row{f, long double, g minus F}
 * @row{g, long double, The fraction of x in [1, 2), then 1/(2F + f)}
 * @row{q, long double, The polynomial part of log(1 + f/F)}
 * @row{u, long double, 2 f/(2F + f)}
 * @row{v, long double, The square of u}
 * @row{u1, long double, The high part of the result}
 * @row{u2, long double, The low part of the result}
 * @row{r, libm_ddl_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}: If @p x is at least 3 and
 *   less than 2 raised to the power 64, @p{__log__D()} shall return a pair
 *   whose @p hi plus @p lo is the natural logarithm of @p x with a relative
 *   error less than 2 raised to the power -63, @p hi having at most 24
 *   significant bits.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01,
 *     LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_02,
 *     LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_03,
 *     LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_04,
 *     LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_05,
 *     LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}: @p{__log__D()} shall call
 *   @p frexpl() once with @p x, setting @p g to the fraction and @p m to the
 *   exponent, then multiply @p g by 2 and subtract 1 from @p m.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_02}: If and only if @p m is then
 *   @p{DBL_MIN_EXP - 1} (-1022), @p{__log__D()} shall set @p j to the result of
 *   @p ilogbl() called once with @p g, add @p j to @p m and set @p g to the
 *   result of @p ldexpl() called once with @p g and @p{-j}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_03}: @p{__log__D()} shall set @p j
 *   to @p{LOG_D_N * (g - 1) + 0.5L} converted to an @p{int}, @p F to @p{(1.L /
 *   LOG_D_N) * j + 1}, @p f to @p{g - F}, @p g to @p{1 / (2 * F + f)}, @p u to
 *   @p{2 * f * g}, @p v to @p{u * u} and @p q to @p{u * v * (A1 + v * (A2 + v *
 *   (A3 + v * A4)))}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_04}: If @p m or @p j is not 0,
 *   @p{__log__D()} shall set @p u1 to @p{u + 513}, then subtract 513 from it.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_05}: If @p m and @p j are 0,
 *   @p{__log__D()} shall set @p u1 to @p u converted to a float.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}: @p{__log__D()} shall set
 *   @p u2 to @p{(2 * (f - F * u1) - u1 * f) * g}, add @p{m * (long
 *   double)logF_head[LOG_D_N] + logF_head[j]} to @p u1, add @p{logF_tail[j]},
 *   @p q and @p{logF_tail[LOG_D_N] * m} to @p u2, set @p{r.hi} to @p{u1 + u2}
 *   converted to a float and @p{r.lo} to @p{(u1 - r.hi) + u2}, and return @p r.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}
 *
 * @design
 * 1. Call @p frexpl() with the arguments @p x and @p{&m}, and store the result
 *    in @p g. @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}
 * 2. Multiply @p g by @p 2. @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}
 * 3. Decrement @p m. @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_01}
 * 4. If @p m is equal to @p{DBL_MIN_EXP - 1}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_02}
 *    1. Call @p ilogbl() with the argument @p g, and store the result in @p j.
 *    2. Add @p j to @p m.
 *    3. Call @p ldexpl() with the arguments @p g and @p{-j}, and store the
 *       result in @p g.
 * 5. Set @p j to @p{LOG_D_N * (g - 1) + 0.5L}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_03}
 * 6. Set @p F to @p{(1.L / LOG_D_N) * j + 1}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_03}
 * 7. Set @p f to @p{g - F}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_03}
 * 8. Set @p g to @p{1 / (2 * F + f)}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_03}
 * 9. Set @p u to @p{2 * f * g}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_03}
 * 10. Set @p v to @p{u * u}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_03}
 * 11. Set @p q to @p{u * v * (A1 + v * (A2 + v * (A3 + v * A4)))}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_03}
 * 12. If @p{(m | j)} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_04}
 *     1. Set @p u1 to @p{u + 513}.
 *     2. Subtract @p 513 from @p u1.
 * 13. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_05}
 *     1. Set @p u1 to @p{(float)u}.
 * 14. Set @p u2 to @p{(2 * (f - F * u1) - u1 * f) * g}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}
 * 15. Add @p{m * (long double)logF_head[LOG_D_N] + logF_head[j]} to @p u1.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}
 * 16. Add @p{logF_tail[j]} to @p u2.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}
 * 17. Add @p q to @p u2. @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}
 * 18. Add @p{logF_tail[LOG_D_N] * m} to @p u2.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}
 * 19. Set @p{r.hi} to @p{(float)(u1 + u2)}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}
 * 20. Set @p{r.lo} to @p{(u1 - r.hi) + u2}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}
 * 21. Return @p{(r)}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64___LOG__D_06}
 *
 * @calls
 * - frexpl()
 * - ilogbl()
 * - ldexpl()
 */
static libm_ddl_t
__log__D(long double x)
{
	int m, j;
	long double F, f, g, q, u, v, u1, u2;
	libm_ddl_t r;

	/*
	 * Argument reduction: 1 <= g < 2; x/2^m = g;
	 * y = F*(1 + f/F) for |f| <= 2^-8
	 */
	g = frexpl(x, &m);
	g *= 2;
	m--;
	if (m == DBL_MIN_EXP - 1) {
		j = ilogbl(g);
		m += j;
		g = ldexpl(g, -j);
	}
	j = LOG_D_N * (g - 1) + 0.5L;
	F = (1.L / LOG_D_N) * j + 1;
	f = g - F;

	g = 1 / (2 * F + f);
	u = 2 * f * g;
	v = u * u;
	q = u * v * (A1 + v * (A2 + v * (A3 + v * A4)));
	if (m | j) {
		u1 = u + 513;
		u1 -= 513;
	} else {
		u1 = (float)u;
	}
	u2 = (2 * (f - F * u1) - u1 * f) * g;

	u1 += m * (long double)logF_head[LOG_D_N] + logF_head[j];

	u2 += logF_tail[j];
	u2 += q;
	u2 += logF_tail[LOG_D_N] * m;
	r.hi = (float)(u1 + u2);		/* Only difference is here. */
	r.lo = (u1 - r.hi) + u2;
	return (r);
}

/*
 * See bsdsrc/b_exp.c for implementation details.
 *
 * bsdrc/b_exp.c converted to long double by Steven G. Kargl.
 */

static const long double
    p1 = 1.66666666666666666671e-01L,
    p2 = -2.77777777777777775377e-03L,
    p3 = 6.61375661375629297465e-05L,
    p4 = -1.65343915327882529784e-06L,
    p5 = 4.17535101591534118469e-08L,
    p6 = -1.05679137034774806475e-09L,
    p7 = 2.64819349895429516863e-11L;

/*
 * lnhuge = (LDBL_MAX_EXP + 9) * log(2.)
 * lntiny = (LDBL_MIN_EXP - 64 - 10) * log(2.)
 * invln2 = 1 / log(2.)
 */
static const long double
ln2hi = 6.93147180369123816490e-01L,
ln2lo = 1.90821492927058781614e-10L,
lnhuge = 1.13627617309191834574e+04L,
lntiny = -1.14057368561139000667e+04L,
invln2 = 1.44269504088896340739e+00L;

/**
 * @funcname __exp__D
 *
 * @description
 * Computes e raised to the power x + c, for a correction c of x smaller than x
 * and not overlapping it (K. C. Ng's exp() of 4.3BSD): x + c is reduced to k ln
 * 2 + r, with the magnitude of r at most half of ln 2, e raised to the power r
 * is 1 + r + r R(r)/(2 - R(r)) with R a polynomial, and the result is scaled by
 * 2 raised to the power k. tgammal() uses it to take the exponential of the
 * logarithm of the gamma function.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{c, long double, [in] The correction of x.}
 * @endtable
 *
 * @return e raised to the power x + c.
 *
 * @globals
 * @table
 * @row{p1, const long double, A coefficient of the polynomial R}
 * @row{p2, const long double, A coefficient of the polynomial R}
 * @row{p3, const long double, A coefficient of the polynomial R}
 * @row{p4, const long double, A coefficient of the polynomial R}
 * @row{p5, const long double, A coefficient of the polynomial R}
 * @row{p6, const long double, A coefficient of the polynomial}
 * @row{p7, const long double, A coefficient of the polynomial}
 * @row{ln2hi, const long double, The high 32 bits of ln 2, rounded down}
 * @row{ln2lo, const long double, ln 2 minus ln2hi, rounded}
 * @row{lnhuge, const long double, The logarithm of 2 raised to the power 1033,
 *   above which the result overflows}
 * @row{lntiny, const long double, The logarithm of 2 raised to the power -1084,
 *   below which the result underflows to 0}
 * @row{invln2, const long double, 1/ln 2}
 * @endtable
 *
 * @locals
 * @table
 * @row{hi, long double, x minus k ln2hi}
 * @row{lo, long double, k ln2lo minus c}
 * @row{z, long double, x times 1/ln 2, then the square of the reduced argument}
 * @row{k, int, The power of 2 of the scaling}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_01}: If @p x is finite, the
 *   magnitude of @p c is less than half an ulp of @p x and e raised to the
 *   power @p{x + c} is not greater than the largest finite long double,
 *   @p{__exp__D()} shall return e raised to the power @p{x + c} within 1 ulp of
 *   the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_02,
 *     LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_03}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_02}: If @p x is finite and e
 *   raised to the power @p{x + c} is greater than the largest finite long
 *   double, @p{__exp__D()} shall return @p{HUGE_VALL} and raise
 *   @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_02,
 *     LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_05}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_03}: If @p x is -infinity,
 *   @p{__exp__D()} shall return +0.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_04}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_04}: If @p x is +infinity,
 *   @p{__exp__D()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_06}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_05}: If @p x is a NaN,
 *   @p{__exp__D()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_01}: If @p x is a NaN,
 *   @p{__exp__D()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_05}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_02}: If @p x is at least @p lntiny
 *   and not greater than @p lnhuge, @p{__exp__D()} shall set @p z to
 *   @p{invln2 * x}, @p k to @p z plus the result of @p copysignl() called once
 *   with 0.5 and @p x, converted to an @p{int}, @p hi to @p{x - k * ln2hi},
 *   @p lo to @p{k * ln2lo - c}, @p x to @p{hi - lo}, @p z to @p{x * x}, @p c to
 *   @p{x - z * (p1 + z * (p2 + z * (p3 + z * (p4 + z * (p5 + z * (p6 + z *
 *   p7))))))} and then to @p{(x * c) / (2 - c)}, and return the result of
 *   @p ldexpl() called once with @p{1 + (hi - (lo - c))} and @p k.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_01,
 *     HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_03}: If @p x is finite and less
 *   than @p lntiny, @p{__exp__D()} shall return the result of @p ldexpl()
 *   called once with 1 and @p{2 * LDBL_MIN_EXP}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_04}: If @p x is -infinity,
 *   @p{__exp__D()} shall return 0.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_03}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_05}: If @p x is finite and greater
 *   than @p lnhuge, @p{__exp__D()} shall return the result of @p ldexpl()
 *   called once with 1 and @p{2 * LDBL_MAX_EXP}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_06}: If @p x is +infinity,
 *   @p{__exp__D()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64___EXP__D_04}
 *
 * @design
 * 1. If @p x is not equal to @p{x}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_01}
 *    1. Return @p{(x)}.
 * 2. If @p x is less than or equal to @p{lnhuge}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_02},
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_03},
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_04}
 *    1. If @p x is greater than or equal to @p{lntiny}:
 *       @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_02}
 *       1. Set @p z to @p{invln2 * x}.
 *       2. Call @p copysignl() with the arguments @p{0.5L} and @p x, and set
 *          @p k to @p z plus its result.
 *       3. Set @p hi to @p{x - k * ln2hi}.
 *       4. Set @p lo to @p{k * ln2lo - c}.
 *       5. Set @p x to @p{hi - lo}.
 *       6. Set @p z to @p{x * x}.
 *       7. Set @p c to @p{x - z * (p1 + z * (p2 + z * (p3 + z * (p4 + z * (p5 +
 *          z * (p6 + z * p7))))))}.
 *       8. Set @p c to @p{(x * c) / (2 - c)}.
 *       9. Call @p ldexpl() with the arguments @p{1 + (hi - (lo - c))} and
 *          @p k, and return its result.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_03},
 *       @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_04}
 *       1. If @p{isfinite(x)} holds:
 *          @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_03}
 *          1. Call @p ldexpl() with the arguments @p{1.} and @p{2 *
 *             LDBL_MIN_EXP}, and return its result.
 *       2. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_04}
 *          1. Return @p 0.
 * 3. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_05},
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_06}
 *    1. If @p{isfinite(x)} holds: @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_05}
 *       1. Call @p ldexpl() with the arguments @p{1.} and @p{2 * LDBL_MAX_EXP},
 *          and return its result.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_X86_64___EXP__D_06}
 *       1. Return @p x.
 *
 * @calls
 * - copysignl()
 * - ldexpl()
 * - `__isfinitel()`
 */
static long double
__exp__D(long double x, long double c)
{
	long double hi, lo, z;
	int k;

	if (x != x) {	/* x is NaN. */
		return(x);
	}

	if (x <= lnhuge) {
		if (x >= lntiny) {
			/* argument reduction: x --> x - k*ln2 */
			z = invln2 * x;
			k = z + copysignl(0.5L, x);

		    	/*
			 * Express (x + c) - k * ln2 as hi - lo.
			 * Let x = hi - lo rounded.
			 */
			hi = x - k * ln2hi;	/* Exact. */
			lo = k * ln2lo - c;
			x = hi - lo;

			/* Return 2^k*[1+x+x*c/(2+c)]  */
			z = x * x;
			c = x - z * (p1 + z * (p2 + z * (p3 + z * (p4 +
			    z * (p5 + z * (p6 + z * p7))))));
			c = (x * c) / (2 - c);

			return (ldexpl(1 + (hi - (lo - c)), k));
		} else {
			/* exp(-INF) is 0. exp(-big) underflows to 0.  */
			if (isfinite(x)) {
				return ldexpl(1., 2 * LDBL_MIN_EXP);
			} else {
				return 0;
			}
		}
	} else {
		/* exp(INF) is INF, exp(+big#) overflows to INF */
		if (isfinite(x)) {
			return ldexpl(1., 2 * LDBL_MAX_EXP);
		} else {
			return x;
		}
	}
}

static const double zero = 0.;
static const volatile double tiny = 1e-300;

/*
 * x >= 6
 *
 * Use the asymptotic approximation (Stirling's formula) adjusted for
 * equal-ripples:
 *
 * log(G(x)) ~= (x-0.5)*(log(x)-1) + 0.5(log(2*pi)-1) + 1/x*P(1/(x*x))
 *
 * Keep extra precision in multiplying (x-.5)(log(x)-1), to avoid
 * premature round-off.
 *
 * Accurate to max(ulp(1/128) absolute, 2^-66 relative) error.
 */

/*
 * The following is a decomposition of 0.5 * (log(2*pi) - 1) into the
 * first 12 bits in ln2pi_hi and the trailing 64 bits in ln2pi_lo.  The
 * variables are clearly misnamed.
 */
static const long double
ln2pi_hi = 4.18945312500000000000e-01L,
ln2pi_lo = -6.77929532725821967032e-06L;

static const long double
    Pa0 = 8.33333333333333333288e-02L,
    Pa1 = -2.77777777777776516326e-03L,
    Pa2 = 7.93650793635429639018e-04L,
    Pa3 = -5.95238087960599252215e-04L,
    Pa4 = 8.41749082509607342883e-04L,
    Pa5 = -1.91728055205541624556e-03L,
    Pa6 = 6.38893788027752396194e-03L,
    Pa7 = -2.83771309846297590312e-02L,
    Pa8 = 1.38341887683837576925e-01L,
    Pa9 = -4.69876818515470146031e-01L;

/**
 * @funcname large_gam
 *
 * @description
 * Computes the logarithm of the gamma function of x, for x at least 6, in extra
 * precision as hi plus lo, by Stirling's formula adjusted for equal ripples:
 * (x - 0.5)(log(x) - 1) + 0.5(log(2 pi) - 1) + P(1/x^2)/x, with P a polynomial
 * of degree 9 and the product (x - 0.5)(log(x) - 1) in extra precision
 * (FreeBSD: accurate to the larger of an ulp of 1/128 and 2 raised to the power
 * -66 relative).
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, at least 6.}
 * @endtable
 *
 * @return The logarithm of the gamma function of x as hi plus lo.
 *
 * @globals
 * @table
 * @row{ln2pi_hi, const long double, The high part of 0.5(log(2 pi) - 1)}
 * @row{ln2pi_lo, const long double, The low part of 0.5(log(2 pi) - 1)}
 * @row{Pa0, const long double, A coefficient of the polynomial P}
 * @row{Pa1, const long double, A coefficient of the polynomial P}
 * @row{Pa2, const long double, A coefficient of the polynomial P}
 * @row{Pa3, const long double, A coefficient of the polynomial P}
 * @row{Pa4, const long double, A coefficient of the polynomial P}
 * @row{Pa5, const long double, A coefficient of the polynomial P}
 * @row{Pa6, const long double, A coefficient of the polynomial P}
 * @row{Pa7, const long double, A coefficient of the polynomial P}
 * @row{Pa8, const long double, A coefficient of the polynomial P}
 * @row{Pa9, const long double, A coefficient of the polynomial P}
 * @endtable
 *
 * @locals
 * @table
 * @row{p, long double, P(1/x^2)/x}
 * @row{z, long double, 1/x^2}
 * @row{thi, long double, The high part of (x - 0.5)(log(x) - 1)}
 * @row{tlo, long double, Its low part, then the sum of the small terms}
 * @row{xhi, long double, The high 24 bits of x - 0.5}
 * @row{xlo, long double, x - 0.5 minus xhi}
 * @row{u, libm_ddl_t, log(x) - 1, then the result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}: If @p x is at least 6 and
 *   not greater than 1767, @p large_gam() shall return a pair whose @p hi plus
 *   @p lo is the natural logarithm of the gamma function of @p x with an error
 *   less than 2 raised to the power -64.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}: @p large_gam() shall set
 *   @p z to @p{1 / (x * x)}, @p p to @p{Pa0 + z * (Pa1 + z * (Pa2 + z * (Pa3 +
 *   z * (Pa4 + z * (Pa5 + z * (Pa6 + z * (Pa7 + z * (Pa8 + z * Pa9))))))))}
 *   divided by @p x, @p u to the result of @p{__log__D()} called once with @p x
 *   and subtract 1 from @p{u.hi}, subtract 0.5 from @p x, set @p xhi to @p x
 *   converted to a float, @p xlo to @p{x - xhi}, @p thi to @p{xhi * u.hi},
 *   @p tlo to @p{xlo * u.hi + x * u.lo} plus @p ln2pi_lo plus @p p, @p{u.hi} to
 *   @p{ln2pi_hi + tlo} plus @p thi and @p{u.lo} to @p{thi - u.hi} plus
 *   @p ln2pi_hi plus @p tlo, and return @p u.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 *
 * @design
 * 1. Set @p z to @p{1 / (x * x)}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 2. Set @p p to @p{Pa0 + z * (Pa1 + z * (Pa2 + z * (Pa3 + z * (Pa4 + z *
 *    (Pa5 + z * (Pa6 + z * (Pa7 + z * (Pa8 + z * Pa9))))))))}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 3. Divide @p p by @p x. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 4. Call @p{__log__D()} with the argument @p x, and store the result in @p u.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 5. Subtract @p 1 from @p{u.hi}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 6. Subtract @p{0.5L} from @p x.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 7. Set @p xhi to @p{(float)x}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 8. Set @p xlo to @p{x - xhi}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 9. Set @p thi to @p{xhi * u.hi}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 10. Set @p tlo to @p{xlo * u.hi + x * u.lo}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 11. Add @p ln2pi_lo to @p tlo. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 12. Add @p p to @p tlo. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 13. Set @p{u.hi} to @p{ln2pi_hi + tlo}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 14. Add @p thi to @p{u.hi}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 15. Set @p{u.lo} to @p{thi - u.hi}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 16. Add @p ln2pi_hi to @p{u.lo}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 17. Add @p tlo to @p{u.lo}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 * 18. Return @p{(u)}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_LARGE_GAM_01}
 *
 * @calls
 * - `__log__D()`
 */
static libm_ddl_t
large_gam(long double x)
{
	long double p, z, thi, tlo, xhi, xlo;
	libm_ddl_t u;

	z = 1 / (x * x);
	p = Pa0 + z * (Pa1 + z * (Pa2 + z * (Pa3 + z * (Pa4 + z * (Pa5 +
	    z * (Pa6 + z * (Pa7 + z * (Pa8 + z * Pa9))))))));
	p = p / x;

	u = __log__D(x);
	u.hi -= 1;

	/* Split (x - 0.5) in high and low parts. */
	x -= 0.5L;
	xhi = (float)x;
	xlo = x - xhi;

	/* Compute  t = (x-.5)*(log(x)-1) in extra precision. */
	thi = xhi * u.hi;
	tlo = xlo * u.hi + x * u.lo;

	/* Compute thi + tlo + ln2pi_hi + ln2pi_lo + p. */
	tlo += ln2pi_lo;
	tlo += p;
	u.hi = ln2pi_hi + tlo;
	u.hi += thi;
	u.lo = thi - u.hi;
	u.lo += ln2pi_hi;
	u.lo += tlo;
	return (u);
}

/*
 * Rational approximation, A0 + x * x * P(x) / Q(x), on the interval
 * [1.066.., 2.066..] accurate to 4.25e-19.
 *
 * Returns r.a + r.b = a0 + (z + c)^2 * p / q, with r.a truncated.
 */
static const long double
    a0_hi = 8.85603194410888700265e-01L,
    a0_lo = 1.40907742727049706207e-20L;

static const long double
P0 = 4.28486815855585429733e-01L,
P1 = 2.25543885805587730552e-01L,
P2 = 2.86644652514293482381e-02L,
P3 = 4.78512567772456362048e-03L,
P4 = 2.18273781132301146458e-03L,
P5 = 2.20487522485636008928e-04L,
P6 = 2.46095923774929264284e-05L,
P7 = 2.42946473022376182921e-06L,
P8 = 1.63549217667765869987e-07L,
Q1 = 8.31409582658993993626e-01L,
Q2 = -5.49785826915643198508e-02L,
Q3 = -1.02429960435139887683e-01L,
Q4 = 1.02484853505908820524e-02L,
Q5 = 4.02161632832052872697e-03L,
Q6 = -7.27898206351223022157e-04L,
Q7 = 7.12342421869453515194e-06L,
Q8 = 3.62522053809474067060e-06L;

/**
 * @funcname ratfun_gam
 *
 * @description
 * Computes the gamma function of 1 + x0 + z + c (x0 + 1 being the minimum of
 * the gamma function) as hi plus lo, hi rounded to 24 bits, by a rational
 * approximation a0 + (z + c)^2 P(z)/Q(z) on [1.066, 2.066] (FreeBSD: accurate
 * to 4.25e-19), with the square of z + c and the quotient in extra precision.
 *
 * @params
 * @table
 * @row{z, long double, [in] The argument minus 1 + x0.}
 * @row{c, long double, [in] A correction of z.}
 * @endtable
 *
 * @return a0 + (z + c)^2 P(z)/Q(z) as hi plus lo.
 *
 * @globals
 * @table
 * @row{a0_hi, const long double, The high part of the minimum of the gamma
 *   function, a0}
 * @row{a0_lo, const long double, The low part of a0}
 * @row{P0, const long double, A coefficient of the numerator P}
 * @row{P1, const long double, A coefficient of the numerator P}
 * @row{P2, const long double, A coefficient of the numerator P}
 * @row{P3, const long double, A coefficient of the numerator P}
 * @row{P4, const long double, A coefficient of the numerator P}
 * @row{P5, const long double, A coefficient of the numerator P}
 * @row{P6, const long double, A coefficient of the numerator P}
 * @row{P7, const long double, A coefficient of the numerator P}
 * @row{P8, const long double, A coefficient of the numerator P}
 * @row{Q1, const long double, A coefficient of the denominator Q}
 * @row{Q2, const long double, A coefficient of the denominator Q}
 * @row{Q3, const long double, A coefficient of the denominator Q}
 * @row{Q4, const long double, A coefficient of the denominator Q}
 * @row{Q5, const long double, A coefficient of the denominator Q}
 * @row{Q6, const long double, A coefficient of the denominator Q}
 * @row{Q7, const long double, A coefficient of the denominator Q}
 * @row{Q8, const long double, A coefficient of the denominator Q}
 * @endtable
 *
 * @locals
 * @table
 * @row{p, long double, P(z), then P(z)/Q(z)}
 * @row{q, long double, Q(z), then the square of the high 24 bits of z}
 * @row{thi, long double, The high part of z, then of (z + c)^2, then of (z +
 *   c)^2 P/Q}
 * @row{tlo, long double, The low part of these}
 * @row{r, libm_ddl_t, P/Q in two parts, then the result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}: If @p{z + c} is at least
 *   @p left and not greater than @p{1 + left} (1 + x0 + z + c is in [1.066,
 *   2.066]) and the magnitude of @p c is less than an ulp of @p z,
 *   @p ratfun_gam() shall return a pair whose @p hi plus @p lo is the gamma
 *   function of @p{1 + x0 + z + c} within 1 ulp of the exact value.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}: @p ratfun_gam() shall set
 *   @p q to @p{1 + z * (Q1 + z * (Q2 + z * (Q3 + z * (Q4 + z * (Q5 + z * (Q6 +
 *   z * (Q7 + z * Q8)))))))}, @p p to @p{P0 + z * (P1 + z * (P2 + z * (P3 + z *
 *   (P4 + z * (P5 + z * (P6 + z * (P7 + z * P8)))))))} divided by @p q, @p thi
 *   to @p z converted to a float, @p tlo to @p{((z - thi) + c) * (thi + z)},
 *   then multiply @p thi by itself, set @p q to @p thi, @p thi to @p thi
 *   converted to a float and add @p{q - thi} to @p tlo, set @p{r.hi} to @p p
 *   converted to a float, @p{r.lo} to @p{p - r.hi}, @p tlo to @p{tlo * p +
 *   thi * r.lo + a0_lo}, multiply @p thi by @p{r.hi}, set @p{r.hi} to @p{thi +
 *   a0_hi} converted to a float and @p{r.lo} to @p{((a0_hi - r.hi) + thi) +
 *   tlo}, and return @p r.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 *
 * @design
 * 1. Set @p q to @p{1 + z * (Q1 + z * (Q2 + z * (Q3 + z * (Q4 + z * (Q5 + z *
 *    (Q6 + z * (Q7 + z * Q8)))))))}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 2. Set @p p to @p{P0 + z * (P1 + z * (P2 + z * (P3 + z * (P4 + z * (P5 + z *
 *    (P6 + z * (P7 + z * P8)))))))}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 3. Set @p p to @p{p / q}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 4. Set @p thi to @p{(float)z}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 5. Set @p tlo to @p{(z - thi) + c}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 6. Multiply @p tlo by @p{(thi + z)}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 7. Multiply @p thi by @p thi. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 8. Set @p q to @p thi. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 9. Set @p thi to @p{(float)thi}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 10. Add @p{(q - thi)} to @p tlo.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 11. Set @p{r.hi} to @p{(float)p}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 12. Set @p{r.lo} to @p{p - r.hi}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 13. Set @p tlo to @p{tlo * p + thi * r.lo + a0_lo}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 14. Multiply @p thi by @p{r.hi}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 15. Set @p{r.hi} to @p{(float)(thi + a0_hi)}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 16. Set @p{r.lo} to @p{((a0_hi - r.hi) + thi) + tlo}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 * 17. Return @p{(r)}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_RATFUN_GAM_01}
 *
 * @calls
 * None.
 */
static libm_ddl_t
ratfun_gam(long double z, long double c)
{
	long double p, q, thi, tlo;
	libm_ddl_t r;

	q = 1 + z * (Q1 + z * (Q2 + z * (Q3 + z * (Q4 + z * (Q5 +
	    z * (Q6 + z * (Q7 + z * Q8)))))));
	p = P0 + z * (P1 + z * (P2 + z * (P3 + z * (P4 + z * (P5 +
	    z * (P6 + z * (P7 + z * P8)))))));
	p = p / q;

	/* Split z into high and low parts. */
	thi = (float)z;
	tlo = (z - thi) + c;
	tlo *= (thi + z);

	/* Split (z+c)^2 into high and low parts. */
	thi *= thi;
	q = thi;
	thi = (float)thi;
	tlo += (q - thi);

	/* Split p/q into high and low parts. */
	r.hi = (float)p;
	r.lo = p - r.hi;

	tlo = tlo * p + thi * r.lo + a0_lo;
	thi *= r.hi;				/* t = (z+c)^2*(P/Q) */
	r.hi = (float)(thi + a0_hi);
	r.lo = ((a0_hi - r.hi) + thi) + tlo;
	return (r);				/* r = a0 + t */
}

/*
 * x < 6
 *
 * Use argument reduction G(x+1) = xG(x) to reach the range [1.066124,
 * 2.066124].  Use a rational approximation centered at the minimum
 * (x0+1) to ensure monotonicity.
 *
 * Good to < 1 ulp.  (provably .90 ulp; .87 ulp on 1,000,000 runs.)
 * It also has correct monotonicity.
 */
static const long double
  x0 = 4.61632144968362341254e-01L;

static const double
    left = -0.3955078125;	/* left boundary for rat. approx */

/**
 * @funcname small_gam
 *
 * @description
 * Computes the gamma function of x for x at least 1 + left + x0 (1.066) and
 * less than 6: the recurrence G(x + 1) = x G(x), in extra precision, brings the
 * argument to [1.066, 2.066], where ratfun_gam() approximates it around the
 * minimum, so that the result is monotonic (FreeBSD: less than 0.9 ulp,
 * provably).
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The gamma function of x.
 *
 * @globals
 * @table
 * @row{left, const double, The left end of the interval of ratfun_gam(), minus
 *   1 + x0}
 * @row{x0, const long double, The abscissa of the minimum of the gamma
 *   function, minus 1}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, long double, A product of the recurrence}
 * @row{y, long double, x - 1, then the argument reduced, then the result}
 * @row{ym1, long double, y - 1}
 * @row{yy, libm_ddl_t, y - 1 in two parts, then the result of ratfun_gam()}
 * @row{r, libm_ddl_t, The product of the recurrence in two parts}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_01}: If @p x is at least @p{1 +
 *   left + x0} and less than 6, @p small_gam() shall return the gamma function
 *   of @p x within 1 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_01,
 *     LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_02,
 *     LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_03,
 *     LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_04,
 *     LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_01}: @p small_gam() shall set
 *   @p y to @p{x - 1}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_02}: If @p y is not greater than
 *   @p{1 + (left + x0)}, @p small_gam() shall return the sum of the parts of
 *   the result of @p ratfun_gam() called once with @p{y - x0} and 0.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_03}: If @p y is greater than
 *   @p{1 + (left + x0)}, @p small_gam() shall set @p{r.hi} to @p y converted to
 *   a float, @p{yy.hi} to @p{r.hi - 1}, @p y to @p{y - 1} and @p{r.lo} and
 *   @p{yy.lo} to @p{y - yy.hi}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_04}: If @p y is greater than
 *   @p{1 + (left + x0)}, @p small_gam() shall run a loop while @p{ym1}, first
 *   @p{y - 1}, is greater than @p{left + x0}, each pass setting @p t to
 *   @p{r.hi * yy.hi}, @p{r.lo} to @p{r.hi * yy.lo + y * r.lo}, @p{r.hi} to @p t
 *   converted to a float and adding @p{t - r.hi} to @p{r.lo}, then setting @p y
 *   to @p ym1 and subtracting 1 from @p ym1 and from @p{yy.hi}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_05}: If @p y is greater than
 *   @p{1 + (left + x0)}, after the loop @p small_gam() shall set @p yy to the
 *   result of @p ratfun_gam() called once with @p{y - x0} and 0 and return
 *   @p{r.lo * (yy.hi + yy.lo) + r.hi * yy.lo} plus @p{yy.hi * r.hi}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_01}
 *
 * @design
 * 1. Set @p y to @p{x - 1}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_01}
 * 2. If @p y is less than or equal to @p{1 + (left + x0)}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_02}
 *    1. Call @p ratfun_gam() with the arguments @p{y - x0} and @p 0, and store
 *       the result in @p yy.
 *    2. Return @p{(yy.hi + yy.lo)}.
 * 3. Set @p{r.hi} to @p{(float)y}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_03}
 * 4. Set @p{yy.hi} to @p{r.hi - 1}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_03}
 * 5. Set @p y to @p{y - 1}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_03}
 * 6. Set @p{yy.lo} to @p{y - yy.hi}, and @p{r.lo} to it.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_03}
 * 7. Set @p ym1 to @p{y - 1}; then while @p ym1 is greater than @p{left + x0},
 *    repeat (after each pass: set @p y to @p ym1. Decrement @p ym1. Decrement
 *    @p{yy.hi}): @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_04}
 *    1. Set @p t to @p{r.hi * yy.hi}.
 *    2. Set @p{r.lo} to @p{r.hi * yy.lo + y * r.lo}.
 *    3. Set @p{r.hi} to @p{(float)t}.
 *    4. Add @p{(t - r.hi)} to @p{r.lo}.
 * 8. Call @p ratfun_gam() with the arguments @p{y - x0} and @p 0, and store the
 *    result in @p yy. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_05}
 * 9. Set @p y to @p{r.lo * (yy.hi + yy.lo) + r.hi * yy.lo}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_05}
 * 10. Add @p{yy.hi * r.hi} to @p y.
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_05}
 * 11. Return @p{(y)}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALL_GAM_05}
 *
 * @calls
 * - ratfun_gam()
 */
static long double
small_gam(long double x)
{
	long double t, y, ym1;
	libm_ddl_t yy, r;

	y = x - 1;

	if (y <= 1 + (left + x0)) {
		yy = ratfun_gam(y - x0, 0);
		return (yy.hi + yy.lo);
	}

	r.hi = (float)y;
	yy.hi = r.hi - 1;
	y = y - 1 ;
	r.lo = yy.lo = y - yy.hi;

	/* Argument reduction: G(x+1) = x*G(x) */
	for (ym1 = y - 1; ym1 > left + x0; y = ym1--, yy.hi--) {
		t = r.hi * yy.hi;
		r.lo = r.hi * yy.lo + y * r.lo;
		r.hi = (float)t;
		r.lo += (t - r.hi);
	}

	/* Return r*tgamma(y). */
	yy = ratfun_gam(y - x0, 0);
	y = r.lo * (yy.hi + yy.lo) + r.hi * yy.lo;
	y += yy.hi * r.hi;
	return (y);
}

/**
 * @funcname smaller_gam
 *
 * @description
 * Computes the gamma function of x for x greater than 0 and less than 1 +
 * left + x0 (1.066), as G(x + 1)/x, with G(x + 1) from ratfun_gam() and the
 * division in extra precision; below x0 + left (0.066), x + 1 is first written
 * as 1 + x0 + t + d, in extra precision (FreeBSD: accurate to 1 ulp).
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The gamma function of x.
 *
 * @globals
 * @table
 * @row{left, const double, The left end of the interval of ratfun_gam(), minus
 *   1 + x0}
 * @row{x0, const long double, The abscissa of the minimum of the gamma
 *   function, minus 1}
 * @endtable
 *
 * @locals
 * @table
 * @row{d, long double, A rounding error, then the correction of t, then the
 *   high part of the quotient}
 * @row{t, long double, The argument of ratfun_gam()}
 * @row{xhi, long double, The high 24 bits of x}
 * @row{xlo, long double, x minus xhi}
 * @row{r, libm_ddl_t, The result of ratfun_gam()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_01}: If @p x is greater than 2
 *   raised to the power -116 and less than @p{1 + left + x0}, @p smaller_gam()
 *   shall return the gamma function of @p x within 1 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_01,
 *     LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_02,
 *     LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_01}: If @p x is less than
 *   @p{x0 + left}, @p smaller_gam() shall set @p t to @p x converted to a
 *   float, @p d to @p{(t + x) * (x - t)}, multiply @p t by itself, set @p xhi
 *   to @p{t + x} converted to a float and @p xlo to @p{x - xhi} plus @p t plus
 *   @p d, then @p t to @p{1 - x0} plus @p x, @p d to @p{1 - x0} minus @p t plus
 *   @p x, and @p x to @p{xhi + xlo}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_02}: If @p x is at least
 *   @p{x0 + left}, @p smaller_gam() shall set @p xhi to @p x converted to a
 *   float, @p xlo to @p{x - xhi}, @p t to @p{x - x0} and @p d to @p{- x0 - t}
 *   plus @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_03}: @p smaller_gam() shall set
 *   @p r to the result of @p ratfun_gam() called once with @p t and @p d, @p d
 *   to @p{r.hi / x} converted to a float, subtract @p{d * xhi} and @p{d * xlo}
 *   from @p{r.hi} and add @p{r.lo} to it, and return @p{d + r.hi / x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_01}
 *
 * @design
 * 1. If @p x is less than @p{x0 + left}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_01}
 *    1. Set @p t to @p{(float)x}.
 *    2. Set @p d to @p{(t + x) * (x - t)}.
 *    3. Multiply @p t by @p t.
 *    4. Set @p xhi to @p{(float)(t + x)}.
 *    5. Set @p xlo to @p{x - xhi}.
 *    6. Add @p t to @p xlo.
 *    7. Add @p d to @p xlo.
 *    8. Set @p t to @p{1 - x0}.
 *    9. Add @p x to @p t.
 *    10. Set @p d to @p{1 - x0}.
 *    11. Subtract @p t from @p d.
 *    12. Add @p x to @p d.
 *    13. Set @p x to @p{xhi + xlo}.
 * 2. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_02}
 *    1. Set @p xhi to @p{(float)x}.
 *    2. Set @p xlo to @p{x - xhi}.
 *    3. Set @p t to @p{x - x0}.
 *    4. Set @p d to @p{- x0 - t}.
 *    5. Add @p x to @p d.
 * 3. Call @p ratfun_gam() with the arguments @p t and @p d, and store the
 *    result in @p r. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_03}
 * 4. Set @p d to @p{(float)(r.hi / x)}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_03}
 * 5. Subtract @p{d * xhi} from @p{r.hi}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_03}
 * 6. Subtract @p{d * xlo} from @p{r.hi}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_03}
 * 7. Add @p{r.lo} to @p{r.hi}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_03}
 * 8. Return @p{(d + r.hi / x)}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_SMALLER_GAM_03}
 *
 * @calls
 * - ratfun_gam()
 */
static long double
smaller_gam(long double x)
{
	long double d, t, xhi, xlo;
	libm_ddl_t r;

	if (x < x0 + left) {
		t = (float)x;
		d = (t + x) * (x - t);
		t *= t;
		xhi = (float)(t + x);
		xlo = x - xhi;
		xlo += t;
		xlo += d;
		t = 1 - x0;
		t += x;
		d = 1 - x0;
		d -= t;
		d += x;
		x = xhi + xlo;
	} else {
		xhi = (float)x;
		xlo = x - xhi;
		t = x - x0;
		d = - x0 - t;
		d += x;
	}

	r = ratfun_gam(t, d);
	d = (float)(r.hi / x);
	r.hi -= d * xhi;
	r.hi -= d * xlo;
	r.hi += r.lo;

	return (d + r.hi / x);
}

/*
 * x < 0
 *
 * Use reflection formula, G(x) = pi/(sin(pi*x)*x*G(x)).
 * At negative integers, return NaN and raise invalid.
 */
static const long double
pi = 3.14159265358979323851e+00L;

/*
 * xmax comes from lgamma(xmax) - emax * log(2) = 0.
 * static const float  xmax = 35.040095f
 * static const double xmax = 171.624376956302725;
 * ld80: LD80C(0xdb718c066b352e20, 10, 1.75554834290446291689e+03L),
 * ld128: 1.75554834290446291700388921607020320e+03L,
 *
 * iota is a sloppy threshold to isolate x = 0.
 */
static const double xmax = 1755.54834290446291689;
static const double iota = 0x1p-116;

/**
 * @funcname pos_gam
 *
 * @description
 * Computes the gamma function of a positive x, by ranges: from 6 up, the
 * exponential of large_gam(); from 1.066 to 6, small_gam(); below,
 * smaller_gam(). FreeBSD gives an error below 0.9 ulp (provably). Above xmax
 * (1755.55) the result overflows.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, greater than @p{iota}.}
 * @endtable
 *
 * @return The gamma function of x.
 *
 * @globals
 * @table
 * @row{xmax, const double, The largest x whose gamma function is finite, about
 *   1755.55}
 * @row{left, const double, The left end of the interval of ratfun_gam(), minus
 *   1 + x0}
 * @row{x0, const long double, The abscissa of the minimum of the gamma
 *   function, minus 1}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, libm_ddl_t, The logarithm of the result, from large_gam()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_01}: If @p x is finite and greater
 *   than 2 raised to the power -116 and the gamma function of @p x is not
 *   greater than the largest finite long double, @p pos_gam() shall return the
 *   gamma function of @p x within 2 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_02,
 *     LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_03, LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_04}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_02}: If @p x is +infinity,
 *   @p pos_gam() shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_01}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_03}: If @p x is finite and the
 *   gamma function of @p x is greater than the largest finite long double,
 *   @p pos_gam() shall return @p{HUGE_VALL} and raise @p{FE_OVERFLOW}, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_01,
 *     LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_01}: If @p x is greater than
 *   @p xmax, @p pos_gam() shall return @p{x * LDBL_MAX}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_02,
 *     HLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_03}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_02}: If @p x is at least 6 and not
 *   greater than @p xmax, @p pos_gam() shall set @p u to the result of
 *   @p large_gam() called once with @p x and return the result of
 *   @p{__exp__D()} called once with @p{u.hi} and @p{u.lo}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_01,
 *     HLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_03}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_03}: If @p x is at least @p{1 +
 *   left + x0} and less than 6, @p pos_gam() shall return the result of
 *   @p small_gam() called once with @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_04}: If @p x is less than @p{1 +
 *   left + x0}, @p pos_gam() shall return the result of @p smaller_gam() called
 *   once with @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_01}
 *
 * @design
 * 1. If @p x is greater than or equal to @p 6:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_01},
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_02}
 *    1. If @p x is greater than @p{xmax}:
 *       @llrref{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_01}
 *       1. Return @p{(x * LDBL_MAX)}.
 *    2. Call @p large_gam() with the argument @p x, and store the result in
 *       @p u. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_02}
 *    3. Call @p{__exp__D()} with the arguments @p{u.hi} and @p{u.lo}, and
 *       return its result. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_02}
 * 2. If @p x is greater than or equal to @p{1 + left + x0}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_03}
 *    1. Call @p small_gam() with the argument @p x, and return its result.
 * 3. Call @p smaller_gam() with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_POS_GAM_04}
 *
 * @calls
 * - large_gam()
 * - `__exp__D()`
 * - small_gam()
 * - smaller_gam()
 */
static long double
pos_gam(long double x)
{
	libm_ddl_t u;

	if (x >= 6) {
		if (x > xmax) {
			return (x * LDBL_MAX);	/* overflow */
		}
		u = large_gam(x);
		return (__exp__D(u.hi, u.lo));
	}

	if (x >= 1 + left + x0) {
		return (small_gam(x));
	}

	return (smaller_gam(x));
}

/**
 * @funcname neg_gam
 *
 * @description
 * Computes the gamma function of a negative x by the reflection formula G(x) =
 * pi/(sin(pi x) x G(-x)): sin(pi x) comes from @p{__kernel_sinpil()} or
 * @p{__kernel_cospil()} of the distance of x to the nearest integer; below
 * -1753, where G(-x) overflows, the logarithms are subtracted in extra
 * precision and the result is their exponential, and below -1766 it underflows.
 * A negative integer gives a NaN and the invalid exception.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, negative and finite.}
 * @endtable
 *
 * @return The gamma function of x, or a NaN.
 *
 * @globals
 * @table
 * @row{zero, const double, 0}
 * @row{tiny, const volatile double, 1e-300: its square underflows}
 * @row{pi, const long double, pi, rounded to the long double}
 * @endtable
 *
 * @locals
 * @table
 * @row{sgn, int, The sign of the result}
 * @row{lg, libm_ddl_t, The logarithm of G(1 - x), then of the magnitude of the
 *   result}
 * @row{lsine, libm_ddl_t, The logarithm of pi/sin(pi x)}
 * @row{y, long double, ceill(x), its half, then 1 - x, then the result}
 * @row{z, long double, The distance of x to an integer, then the sine, then a
 *   correction}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}: If @p x is finite, less than
 *   -2 raised to the power -116 and not an integer, @p neg_gam() shall return
 *   the gamma function of @p x within 4 ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01,
 *     LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_03, LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_04,
 *     LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_05, LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_06,
 *     LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_07, LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08,
 *     LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_09, LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_10,
 *     LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_11}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_02}: If @p x is a negative integer,
 *   @p neg_gam() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01,
 *     LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}: @p neg_gam() shall set @p sgn
 *   to 1 and @p y to the result of @p ceill() called once with @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01,
 *     HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_02}: If @p y is equal to @p x,
 *   @p neg_gam() shall return @p{(x - x) / zero}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_03}: If @p x is not an integer,
 *   @p neg_gam() shall set @p z to @p{y - x}, then to @p{1 - z} if and only if
 *   it is greater than 0.5, and set @p y to @p{y / 2}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_04}: If and only if @p x is not an
 *   integer and @p y is equal to the result of @p ceill() called once with
 *   @p y, @p neg_gam() shall set @p sgn to -1.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_05}: If @p x is not an integer and
 *   @p z is less than 0.25, @p neg_gam() shall set @p z to the result of
 *   @p{__kernel_sinpil()} called once with @p z.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_06}: If @p x is not an integer and
 *   @p z is at least 0.25, @p neg_gam() shall set @p z to the result of
 *   @p{__kernel_cospil()} called once with @p{0.5 - z}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_07}: If @p x is not an integer and
 *   @p x is less than -1766, @p neg_gam() shall return @p{sgn * tiny * tiny}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}: If @p x is not an integer and
 *   @p x is at least -1766 and less than -1753, @p neg_gam() shall set @p lg to
 *   the result of @p large_gam() called once with @p{1 - x}, @p lsine to the
 *   result of @p{__log__D()} called once with @p{pi / z}, subtract @p{lsine.hi}
 *   from @p{lg.hi} and @p{lsine.lo} from @p{lg.lo}, set @p y to @p{-(lg.hi +
 *   lg.lo)} and @p z to @p{-((y + lg.hi) + lg.lo)}, set @p y to the result of
 *   @p{__exp__D()} called once with @p y and @p z, and return @p{-y} if @p sgn
 *   is less than 0 and @p y if it is not.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_09}: If @p x is not an integer,
 *   @p x is at least -1753 and @p{1 - y} is equal to @p x, with @p y @p{1 - x},
 *   @p neg_gam() shall set @p y to the result of @p pos_gam() called once with
 *   @p y.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_10}: If @p x is not an integer,
 *   @p x is at least -1753 and @p{1 - y} is not equal to @p x, with @p y @p{1 -
 *   x}, @p neg_gam() shall set @p y to @p{-x} times the result of @p pos_gam()
 *   called once with @p{-x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_11}: If @p x is not an integer and
 *   @p x is at least -1753, @p neg_gam() shall negate @p y if and only if
 *   @p sgn is less than 0, and return @p{pi / (y * z)}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 *
 * @design
 * 1. Set @p sgn to @p 1. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * 2. Call @p ceill() with the argument @p x, and store the result in @p y.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_01}
 * 3. If @p y is equal to @p{x}: @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_02}
 *    1. Return @p{((x - x) / zero)}.
 * 4. Set @p z to @p{y - x}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_03}
 * 5. If @p z is greater than @p{0.5}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_03}
 *    1. Set @p z to @p{1 - z}.
 * 6. Set @p y to @p{y / 2}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_03}
 * 7. If @p y is equal to @p{ceill(y)}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_04}
 *    1. Set @p sgn to @p -1.
 * 8. If @p z is less than @p{0.25}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_05}
 *    1. Call @p{__kernel_sinpil()} with the argument @p z, and store the result
 *       in @p z.
 * 9. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_06}
 *    1. Call @p{__kernel_cospil()} with the argument @p{0.5 - z}, and store the
 *       result in @p z.
 * 10. If @p x is less than @p -1753:
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_07},
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *     1. If @p x is less than @p -1766:
 *        @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_07}
 *        1. Return @p{(sgn * tiny * tiny)}.
 *     2. Set @p y to @p{1 - x}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *     3. Call @p large_gam() with the argument @p y, and store the result in
 *        @p lg. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *     4. Call @p{__log__D()} with the argument @p{pi / z}, and store the result
 *        in @p lsine. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *     5. Subtract @p{lsine.hi} from @p{lg.hi}.
 *        @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *     6. Subtract @p{lsine.lo} from @p{lg.lo}.
 *        @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *     7. Set @p y to @p{-(lg.hi + lg.lo)}.
 *        @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *     8. Set @p z to @p{-((y + lg.hi) + lg.lo)}.
 *        @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *     9. Call @p{__exp__D()} with the arguments @p y and @p z, and store the
 *        result in @p y. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *     10. If @p sgn is less than @p 0:
 *         @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 *         1. Set @p y to @p{-y}.
 *     11. Return @p{(y)}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_08}
 * 11. Set @p y to @p{1 - x}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_09},
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_10}
 * 12. If @p{1 - y} is equal to @p{x}:
 *     @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_09}
 *     1. Call @p pos_gam() with the argument @p y, and store the result in
 *        @p y.
 * 13. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_10}
 *     1. Call @p pos_gam() with the argument @p{-x}, and set @p y to @p{-x}
 *        times its result.
 * 14. If @p sgn is less than @p 0: @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_11}
 *     1. Set @p y to @p{-y}.
 * 15. Return @p{(pi / (y * z))}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_NEG_GAM_11}
 *
 * @calls
 * - ceill()
 * - `__kernel_sinpil()`
 * - `__kernel_cospil()`
 * - large_gam()
 * - `__log__D()`
 * - `__exp__D()`
 * - pos_gam()
 */
static long double
neg_gam(long double x)
{
	int sgn = 1;
	libm_ddl_t lg, lsine;
	long double y, z;

	y = ceill(x);
	if (y == x) {		/* Negative integer. */
		return ((x - x) / zero);
	}

	z = y - x;
	if (z > 0.5) {
		z = 1 - z;
	}

	y = y / 2;
	if (y == ceill(y)) {
		sgn = -1;
	}

	if (z < 0.25) {
		z = __kernel_sinpil(z);
	} else {
		z = __kernel_cospil(0.5 - z);
	}

	/* Special case: G(1-x) = Inf; G(x) may be nonzero. */
	if (x < -1753) {

		if (x < -1766) {
			return (sgn * tiny * tiny);
		}

		y = 1 - x;			/* exact: 1024 < |x| < 2048 */
		lg = large_gam(y);
		lsine = __log__D(pi / z);	/* = TRUNC(log(u)) + small */
		lg.hi -= lsine.hi;		/* exact (opposite signs) */
		lg.lo -= lsine.lo;
		y = -(lg.hi + lg.lo);
		z = -((y + lg.hi) + lg.lo);
		y = __exp__D(y, z);
		if (sgn < 0) {
			y = -y;
		}
		return (y);
	}

	y = 1 - x;
	if (1 - y == x) {
		y = pos_gam(y);
	} else {		/* 1-x is inexact */
		y = - x * pos_gam(-x);
	}

	if (sgn < 0) {
		y = -y;
	}
	return (pi / (y * z));
}

/**
 * @funcname tgammal
 *
 * @description
 * Computes the gamma function of x (C standard): above 2 raised to the power
 * -116, pos_gam(); near 0, 1/x; below, neg_gam() by the reflection formula.
 * FreeBSD gives an error below 0.9 ulp (provably) for x greater than 0 and
 * below 4 ulp (observed) for x less than 0. A NaN is returned at once, without
 * the invalid exception that the comparisons would raise.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The gamma function of x, or a NaN.
 *
 * @globals
 * @table
 * @row{iota, const double, 2 raised to the power -116: the magnitude below
 *   which the gamma function is 1/x}
 * @row{tiny, const volatile double, 1e-300: 1 minus it raises the inexact
 *   exception}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, libm_ddl_t, Its member @p hi gets @p{1 - tiny}, which raises the
 *   inexact exception}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_01}: If @p x is finite and greater
 *   than 0 and the gamma function of @p x is not greater than the largest
 *   finite long double, @p tgammal() shall return the gamma function of @p x
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_02,
 *     LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_03}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_02}: If @p x is finite, less than 0
 *   and not an integer and the magnitude of the gamma function of @p x is not
 *   greater than the largest finite long double, @p tgammal() shall return the
 *   gamma function of @p x within 4 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_03,
 *     LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_06}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_03}: If @p x is +0 or -0,
 *   @p tgammal() shall return @p{HUGE_VALL} with the sign of @p x and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_04}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_04}: If @p x is a negative integer
 *   or -infinity, @p tgammal() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_05,
 *     LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_06}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_05}: If @p x is +infinity,
 *   @p tgammal() shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_02}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_06}: If @p x is a NaN, @p tgammal()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_01}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_07}: If @p x is finite, not zero
 *   and not a negative integer and the magnitude of the gamma function of @p x
 *   is greater than the largest finite long double, @p tgammal() shall return
 *   @p{HUGE_VALL} with the sign of the gamma function of @p x and raise
 *   @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_02,
 *     LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_03, LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_06}

 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_01}: If @p x is not equal to itself
 *   (a NaN), @p tgammal() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_06}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_02}: If @p x is greater than
 *   @p iota, @p tgammal() shall return the result of @p pos_gam() called once
 *   with @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_05, HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_03}: If @p x is at least @p{-iota},
 *   not greater than @p iota and not 0, @p tgammal() shall set @p{u.hi} to @p{1
 *   - tiny} and return @p{1 / x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_02, HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_04}: If @p x is +0 or -0,
 *   @p tgammal() shall return @p{1 / x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_03}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_05}: If @p x is -infinity,
 *   @p tgammal() shall return @p{x - x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_04}
 * - @llrid{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_06}: If @p x is finite and less
 *   than @p{-iota}, @p tgammal() shall return the result of @p neg_gam() called
 *   once with @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_02,
 *     HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_04, HLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_07}
 *
 * @design
 * 1. If @p x is not equal to @p{x}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_01}
 *    1. Return @p{(x + x)}.
 * 2. If @p x is greater than @p{iota}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_02}
 *    1. Call @p pos_gam() with the argument @p x, and return its result.
 * 3. If @p x is greater than or equal to @p{-iota}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_03},
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_04}
 *    1. If @p x is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_03}
 *       1. Set @p{u.hi} to @p{1 - tiny}.
 *    2. Return @p{(1 / x)}. @llrref{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_03},
 *       @llrref{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_04}
 * 4. If not (@p{isfinite(x)} holds):
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_05}
 *    1. Return @p{(x - x)}.
 * 5. Call @p neg_gam() with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_TGAMMAL_X86_64_TGAMMAL_06}
 *
 * @calls
 * - pos_gam()
 * - `__isfinitel()`
 * - neg_gam()
 */
long double
tgammal(long double x)
{
	libm_ddl_t u;

	if (x != x) {			/* x is NaN */
		return (x + x);
	}

	if (x > iota) {
		return (pos_gam(x));
	}
	if (x >= -iota) {
		if (x != 0) {
			u.hi = 1 - tiny;	/* raise inexact */
		}
		return (1 / x);
	}

	if (!isfinite(x)) {
		return (x - x);		/* x is NaN or -Inf */
	}

	return (neg_gam(x));
}

