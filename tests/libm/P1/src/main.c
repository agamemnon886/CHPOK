/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-16: checks of <fenv.h>, named
 * after the HLRs of fenv.c of each architecture: the flags that operations
 * set, clearing, testing, saving and raising them, the rounding directions
 * in float, double and long double, the environment saved, restored, held
 * and updated, the default environment, and that the classification and
 * comparison macros raise no exception for NaNs; two processes, ENV_A and
 * ENV_B, check that each process starts with the default environment and
 * keeps its own. The trigonometric and hyperbolic functions in double and
 * float: each within 2 ulp of the exact value at the arguments of refs.c
 * (written by tests/libm/gen_refs.py with mpmath), and their special
 * values and exceptions, named after their HLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-12-17: the bits of the numbers are
 * read and written through unions instead of memcpy() (Rule 21.15), and
 * the table of the special cases is in the function that uses it. The
 * exponential and logarithmic functions in double and float: exp(),
 * expm1(), log(), log10(), log1p() and log2() within 2 ulp at the
 * arguments of refs.c and at their special values, and frexp(), ilogb(),
 * ldexp(), logb(), modf() and scalbn(): their exact results, the values
 * that they store and their exceptions, named after their HLRs. The power
 * functions: cbrt(), hypot() and pow() within 2 ulp and sqrt() correctly
 * rounded at the arguments of refs.c (the table of the functions takes
 * those of two arguments), their special values, the overflows of
 * hypot() and pow(), and fabs() with the exact functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-18: the error and gamma functions:
 * erf(), erfc() and lgamma() in double and float within the bounds of
 * their HLRs at the arguments of refs.c (each function has a bound for
 * double and one for float), lgamma() at negative arguments within its
 * bound relative to the terms that cancel, their special values, the
 * overflow of lgamma() and the sign that it stores in signgam. The
 * rounding, remainder and manipulation functions: ceil(), floor(), rint(),
 * round() and trunc() with the exact functions, fmod(), remainder(),
 * copysign() and nextafter() in a table of their own, rint() in the four
 * rounding directions, the zero of remainder() and the overflow of
 * nextafter() in a directed rounding direction, and the rounding
 * functions at a signaling NaN. The Bessel functions j0(), j1(), jn(),
 * y0(), y1() and yn(): each within the bound of its HLRs at the arguments
 * of refs.c (relative to the value or to the amplitude of the
 * oscillation), their special values, poles, domain errors and overflows,
 * and a result of yn() near the largest finite double. nearbyint(),
 * lrint(), llrint(), lround(), llround() and their float versions in the
 * rounding directions: their results, the flag of the inexact exception
 * that nearbyint() leaves as it was, and the invalid exception out of
 * range.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: remquo(), nan(), nexttoward(),
 * scalbln() and their float versions: the remainder and the low 31 bits of the
 * quotient that remquo() stores, the integer at quo left as it was for an
 * invalid argument or a NaN, the bits of the NaN of nan(), nexttoward() and
 * scalbln() in the table of the functions of two arguments, and nexttoward()
 * toward a long double that is not a double. fdim(), fmax() and fmin() in the
 * table of the functions of two arguments (the zeros of different signs and the
 * NaNs as missing data), fmax() and fmin() at a signaling NaN, and fma() and
 * fmaf() in the rounding directions: one rounding of the exact result, the
 * product far below the addend, a product beyond the largest finite number,
 * underflow, overflow, the zeros and the special values, with their exceptions.
 * exp2() and tgamma() in double and float: within 2 ulp at the arguments of
 * refs.c, tgamma() within 4 ulp at the negative arguments of refs.c, their
 * special values and their overflows. The long double functions that round to
 * an integral value or work on the exponent or the bits of their argument
 * (fabsl() ... nexttowardl()): their exact results, the values that they store
 * and their exceptions at the cases of their HLRs, in the rounding directions
 * where the result depends on them, and the bits of the NaN of nanl().
 * The long double functions fmaxl(), fminl(), fdiml(), fmodl(), remainderl(),
 * remquol(), fmal(), sqrtl(), cbrtl() and hypotl() at the cases of their HLRs
 * (test_long3()): their results, the quotient that remquol() stores or leaves
 * as it was, and their exceptions; long_id() takes the name of the function.
 * sinl(), cosl() and tanl() (test_long4()): each within 2 ulp of the exact
 * value at arguments that take each path of the argument reduction of the
 * long double format, in a table for each format, and their special values
 * and exceptions. asinl(), acosl(), atanl() and atan2l() (test_long5()) the
 * same way, at arguments that take each path of each function in the format,
 * and so are sinhl(), coshl() and tanhl() (test_long6()), with their
 * overflows; long_id() names the files of sinhl(), coshl() and tanhl(), one
 * for each format. So are expl(), expm1l() and exp2l() (test_long7()), with
 * their overflows and underflows to 0; long_id() names their files too
 * (expm1l() is in that of expl()). So are logl(), log10l(), log2l() and
 * log1pl() (test_long8()), all in the file of logl(), with the poles and the
 * invalid arguments. So is powl() (test_long9()), with its overflows and
 * underflows (to 0 and to a subnormal number) and, on x86_64, its signaling
 * NaNs.
 *
 * Modified by Kirill Brazhnikov, 2026-12-20: asinhl(), acoshl() and atanhl()
 * (test_long10()) the same way, at arguments that take each path of each
 * function in the format, with their special values: the poles of atanhl() and
 * the invalid arguments of acoshl() and atanhl().
 *
 * Modified by Kirill Brazhnikov, 2026-12-23: erfl(), erfcl(), lgammal() and
 * tgammal() (test_long11()) the same way, each case with its HLR and the bound
 * of that HLR (lgammal() at a negative argument in ulp of the largest of 1, the
 * result and lgammal() of the opposite argument), with their special values,
 * the poles, the overflows and the sign that lgammal() stores in signgam;
 * long_id() names the files of erfl() and erfcl() (erfl.c) and of tgammal(),
 * one for each format.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the main process also runs the
 * checks of <tgmath.h> (tgmath_test.c), which the file of their own keeps apart
 * from these checks: the header replaces the names of the functions with its
 * macros. The main process also runs the checks of the arithmetic, the
 * comparisons and the conversions of long double on arm64 (tf_test.c). The
 * comparison macros are also checked with two long doubles, each case with the
 * HLR of the function that the macro calls and the exceptions that it raises.
 * pow() and powf() are also checked with exponents above 2^64 in magnitude, and
 * the checks of an overflow make sure that no underflow is raised with it.
 * FLT_ROUNDS is checked in each rounding direction.
 */

/*
 * libm test, partition P1.
 *
 * Checks libpok's mathematical library from the main process: the types,
 * constants and macros of <math.h>, the classification macros for float,
 * double and long double (each through its own function: a float
 * subnormal is not a double subnormal, a long double maximum is not a
 * double infinity), the comparison macros, and the floating-point
 * environment of <fenv.h>, which the processes ENV_A and ENV_B check per
 * process in NORMAL mode (ENV_A prints the DONE line), the
 * trigonometric, hyperbolic, exponential, logarithmic, power, error,
 * gamma and Bessel functions: their accuracy against the references of
 * refs.c, and their special values and exceptions (and the sign that
 * lgamma() stores),
 * and the functions with an exact result (fabs(), frexp(), ilogb(),
 * ldexp(), logb(), modf(), scalbn(), ceil(), floor(), rint(), round(),
 * trunc(), fmod(), remainder(), copysign(), nextafter(), nearbyint(),
 * lrint(), llrint(), lround(), llround()): their results, what they store
 * and their exceptions. The checks of the type-generic macros of <tgmath.h>
 * are in tgmath_test.c, those of the arithmetic, the comparisons and the
 * conversions of long double on arm64 in tf_test.c. The
 * other references are written with the compiler's built-in constants and
 * hexadecimal constants, not with the functions under test. The last line
 * is "P1 DONE: <n> failure(s)" (see tests/README). Checks named after a
 * requirement (HLRQ_..., SRQ_...) verify it.
 *
 * MISRA C:2025 Rule 21.12 deviation (this file): the test checks the
 * functions of libpok's <fenv.h>, so it has to use them.
 *
 * MISRA C:2025 Dir 1.2 deviation (this file): the reference values are
 * the compiler's built-in infinities and NaNs (__builtin_inff(),
 * __builtin_nansf(), ...), which C can't write otherwise.
 */

#include <ctype.h>
#include <math.h>
#include <float.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <fenv.h>
#include <arinc653/types.h>
#include <arinc653/process.h>
#include <arinc653/partition.h>
#include <arinc653/time.h>

#include "refs.h"
#include "tf_test.h"
#include "tgmath_test.h"

/* The length of the name of a check. */
#define NAME_SIZE 96

/* The number of classification macros: fpclassify() ... signbit(). */
#define N_MACROS 6

/* The architecture in the identifiers of the requirements of fenv.c. */
#if defined(__x86_64__)
#define FENV_ARCH "X86_64"
#else
#define FENV_ARCH "ARM64"
#endif

/* A value that is no rounding direction on either architecture. */
#define NOT_A_ROUNDING 0x1000

/* The comparison macros that call a function for a long double. */
#define COMPARE_GREATER 0U
#define COMPARE_GREATEREQUAL 1U
#define COMPARE_LESS 2U
#define COMPARE_LESSEQUAL 3U
#define COMPARE_LESSGREATER 4U
#define N_COMPARE 5U

/* The HLRs of these functions: the answer 1, 0, a quiet and a signaling NaN. */
#define COMPARE_HLR_TRUE 1
#define COMPARE_HLR_FALSE 2
#define COMPARE_HLR_QUIET 3
#define COMPARE_HLR_SIGNALING 4

/* The time that the process ENV_A waits for ENV_B: 10 ms, in nanoseconds. */
#define ENV_WAIT 10000000

/* The fields of a double: the bits of its fraction, its exponent field. */
#define DBL_FRACTION_BITS ((uint64_t) DBL_MANT_DIG - 1U)
#define DBL_EXPONENT_FIELD 0x7ffU
/* The bias of the exponent of a double. */
#define DBL_EXPONENT_BIAS (DBL_MAX_EXP - 1)
/* The bits of the fraction of a float, the exponent of its least normal. */
#define FLT_FRACTION_BITS (FLT_MANT_DIG - 1)
#define FLT_LEAST_EXPONENT (FLT_MIN_EXP - 1)

/* The accuracy that the HLRs require, in ulp. */
#define MAX_ULP 2.0
/* The bound of sqrt() and sqrtf(), which round correctly: half an ulp. */
#define SQRT_ULP 0.5
/* The bound of erfc() and lgamma() in double, which their HLRs state. */
#define ERFC_LGAMMA_ULP 3.0
/*
 * The bound of lgamma() at a negative argument, in ulp of the largest of
 * 1, the magnitude of the result and that of lgamma() of the opposite
 * argument (the terms whose difference it computes).
 */
#define LGAMMA_NEG_ULP 4.0
/* The bound of tgamma() at a negative argument (its HLR 02), in ulp. */
#define TGAMMA_NEG_ULP 4.0
/* The HLR of tgamma() at a negative argument. */
#define TGAMMA_HLR_NEGATIVE 2
/* Arguments whose lgamma() overflows: in double and in float. */
#define LGAMMA_OVERFLOW 1.0e306
#define LGAMMAF_OVERFLOW 1.0e37F
/* The HLRs of lgamma() and lgammaf() that the test of lgamma() checks. */
#define LGAMMA_HLR_OVERFLOW 6
#define LGAMMA_HLR_PLUS 7
#define LGAMMA_HLR_MINUS 8
#define LGAMMA_HLR_NEGATIVE 9
/* The error given to an infinite or NaN result: above any bound. */
#define BAD_ERROR 1.0e9
/* The places of the Bessel functions in bessel_fn[] (and in refs.c). */
#define BESSEL_J0 0
#define BESSEL_J1 1
#define BESSEL_JN 2
#define BESSEL_Y0 3
#define BESSEL_Y1 4
#define BESSEL_YN 5
/*
 * An order and an argument whose yn() is between half the largest finite
 * double and the largest finite double in magnitude (about -0.97 times
 * the largest finite double): HLR 12 of yn().
 */
#define YN_BAND_ORDER 1000
#define YN_BAND_X 0x1.758a62aae5e8dp+8
#define YN_HLR_BAND 12
/*
 * The conversions of test_conversions(), in the order of conversions[]
 * (llroundf() last).
 */
#define CONV_LRINT 0
#define CONV_LLRINT 1
#define CONV_LRINTF 2
#define CONV_LLRINTF 3
#define CONV_LROUND 4
#define CONV_LLROUND 5
#define CONV_LROUNDF 6
/* The first conversion that rounds halfway cases away from zero. */
#define CONV_FIRST_ROUND CONV_LROUND
/* The number of conversions of each kind (rint or round). */
#define CONV_PER_KIND 4
/* Arguments whose y1() and yn() of order 2 overflow. */
#define Y1_OVERFLOW 0x1p-1074
#define YN_OVERFLOW 1.0e-200

/* What a special case returns: a number, a NaN or a constant of refs.c. */
#define RESULT_NUMBER 0
#define RESULT_NAN 1
#define RESULT_CONSTANT 2

/* The exceptions that the special cases check. */
#define CHECKED_EXCEPTIONS (FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW)
/* The exceptions that the cases of two arguments check. */
#define BINARY_EXCEPTIONS (CHECKED_EXCEPTIONS | FE_UNDERFLOW)
/*
 * The integer at quo before remquo() is called: remquo() writes no other
 * value in the cases that leave it as it was.
 */
#define REMQUO_UNWRITTEN 0x5a5a
/* The exceptions that the cases of fma() and fmaf() check. */
#define FMA_EXCEPTIONS (BINARY_EXCEPTIONS | FE_INEXACT)
/* The bits of the quiet NaN of nan() and of nanf(). */
#define NAN_BITS 0x7ff8000000000000U
#define NANF_BITS 0x7fc00000U

/* A number of each type, the class it has and the sign it has. */
typedef struct {
    float x;
    int32_t cls;
    int32_t neg;
    const char *what;
} float_case_t;

typedef struct {
    double x;
    int32_t cls;
    int32_t neg;
    const char *what;
} double_case_t;

typedef struct {
    long double x;
    int32_t cls;
    int32_t neg;
    const char *what;
} long_double_case_t;

/* A constant M_* and its long double version, with their exact values. */
typedef struct {
    const char *name;
    double value;
    double exact;
    long double lvalue;
    long double lexact;
} constant_t;

static int32_t fails;

static void check_true(const char *name, pok_bool_t ok)
{
    if (ok) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL\n", name);
        fails++;
    }
}

static void check_int(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

/* The number of the HLR of the fpclassify() functions for a class. */
static int32_t class_hlr(int32_t cls)
{
    int32_t hlr;

    switch (cls) {
    case FP_ZERO:
        hlr = 1;
        break;
    case FP_NORMAL:
        hlr = 2;
        break;
    case FP_SUBNORMAL:
        hlr = 3;
        break;
    case FP_INFINITE:
        hlr = 4;
        break;
    default:
        hlr = 5;
        break;
    }
    return hlr;
}

/* The number of the HLR of a yes/no function: 01 for 1, 02 for 0. */
static int32_t yes_no_hlr(int32_t want)
{
    return (want != 0) ? 1 : 2;
}

static void check_one(const char *id, int32_t hlr, const char *what,
                      int32_t got, int32_t want)
{
    char name[NAME_SIZE];

    (void) snprintf(name, sizeof(name), "HLRQ_LIBM_%s_%02d: %s", id,
                    (int) hlr, what);
    check_int(name, got, want);
}

/*
 * Checks the results of the six classification macros (got, in the order
 * of ids) for a number of class cls and sign neg.
 */
static void check_case(const char *const ids[N_MACROS], const char *what,
                       int32_t cls, int32_t neg, const int32_t got[N_MACROS])
{
    const int32_t finite = ((cls != FP_INFINITE) && (cls != FP_NAN)) ? 1 : 0;
    const int32_t inf = (cls == FP_INFINITE) ? 1 : 0;
    const int32_t nan = (cls == FP_NAN) ? 1 : 0;
    const int32_t normal = (cls == FP_NORMAL) ? 1 : 0;

    check_one(ids[0], class_hlr(cls), what, got[0], cls);
    check_one(ids[1], yes_no_hlr(finite), what, got[1], finite);
    check_one(ids[2], yes_no_hlr(inf), what, got[2], inf);
    check_one(ids[3], yes_no_hlr(nan), what, got[3], nan);
    check_one(ids[4], yes_no_hlr(normal), what, got[4], normal);
    check_one(ids[5], yes_no_hlr(neg), what, got[5], neg);
}

/*
 * The classification macros for float, double and long double numbers:
 * each class, each sign, the limits of the subnormal and normal numbers,
 * quiet and signaling NaNs. A float subnormal checks that the float
 * functions are called (it is a normal double), a long double maximum that
 * the long double functions are (it is a double infinity).
 */
static void test_classification(void)
{
    /*
     * The identifiers of the functions of the classification macros, without
     * HLRQ_LIBM_ and the number, for each type, in the order fpclassify(),
     * isfinite(), isinf(), isnan(), isnormal(), signbit().
     */
    static const char *const float_ids[N_MACROS] = {
        "FPCLASSIFY___FPCLASSIFYF", "S_ISFINITE___ISFINITEF",
        "S_ISINF___ISINFF", "S_ISNAN___ISNANF",
        "S_ISNORMAL___ISNORMALF", "S_SIGNBIT___SIGNBITF"
    };

    static const char *const double_ids[N_MACROS] = {
        "FPCLASSIFY___FPCLASSIFYD", "S_ISFINITE___ISFINITE",
        "S_ISINF___ISINF", "S_ISNAN___ISNAN",
        "S_ISNORMAL___ISNORMAL", "S_SIGNBIT___SIGNBIT"
    };

    static const char *const long_double_ids[N_MACROS] = {
        "FPCLASSIFYL___FPCLASSIFYL", "S_ISFINITE___ISFINITEL",
        "S_ISINF___ISINFL", "S_ISNAN___ISNANL",
        "S_ISNORMAL___ISNORMALL", "S_SIGNBIT___SIGNBITL"
    };

    static const float_case_t float_cases[] = {
        { 0.0f, FP_ZERO, 0, "+0" },
        { -0.0f, FP_ZERO, 1, "-0" },
        { FLT_TRUE_MIN, FP_SUBNORMAL, 0, "FLT_TRUE_MIN" },
        { -(FLT_MIN - FLT_TRUE_MIN), FP_SUBNORMAL, 1, "-largest subnormal" },
        { FLT_MIN, FP_NORMAL, 0, "FLT_MIN" },
        { -1.0f, FP_NORMAL, 1, "-1" },
        { FLT_MAX, FP_NORMAL, 0, "FLT_MAX" },
        { __builtin_inff(), FP_INFINITE, 0, "+infinity" },
        { -__builtin_inff(), FP_INFINITE, 1, "-infinity" },
        { __builtin_nanf(""), FP_NAN, 0, "quiet NaN" },
        { -__builtin_nanf(""), FP_NAN, 1, "-quiet NaN" },
        { __builtin_nansf(""), FP_NAN, 0, "signaling NaN" }
    };

    static const double_case_t double_cases[] = {
        { 0.0, FP_ZERO, 0, "+0" },
        { -0.0, FP_ZERO, 1, "-0" },
        { DBL_TRUE_MIN, FP_SUBNORMAL, 0, "DBL_TRUE_MIN" },
        { -(DBL_MIN - DBL_TRUE_MIN), FP_SUBNORMAL, 1, "-largest subnormal" },
        { (double) FLT_TRUE_MIN, FP_NORMAL, 0, "FLT_TRUE_MIN" },
        { DBL_MIN, FP_NORMAL, 0, "DBL_MIN" },
        { -1.0, FP_NORMAL, 1, "-1" },
        { DBL_MAX, FP_NORMAL, 0, "DBL_MAX" },
        { __builtin_inf(), FP_INFINITE, 0, "+infinity" },
        { -__builtin_inf(), FP_INFINITE, 1, "-infinity" },
        { __builtin_nan(""), FP_NAN, 0, "quiet NaN" },
        { -__builtin_nan(""), FP_NAN, 1, "-quiet NaN" },
        { __builtin_nans(""), FP_NAN, 0, "signaling NaN" },
        { __builtin_nan("0x12345"), FP_NAN, 0, "NaN with a payload" }
    };

    static const long_double_case_t long_double_cases[] = {
        { 0.0L, FP_ZERO, 0, "+0" },
        { -0.0L, FP_ZERO, 1, "-0" },
        { LDBL_TRUE_MIN, FP_SUBNORMAL, 0, "LDBL_TRUE_MIN" },
        { -(LDBL_MIN - LDBL_TRUE_MIN), FP_SUBNORMAL, 1, "-largest subnormal" },
        { (long double) DBL_TRUE_MIN, FP_NORMAL, 0, "DBL_TRUE_MIN" },
        { LDBL_MIN, FP_NORMAL, 0, "LDBL_MIN" },
        { -1.0L, FP_NORMAL, 1, "-1" },
        { LDBL_MAX, FP_NORMAL, 0, "LDBL_MAX" },
        { __builtin_infl(), FP_INFINITE, 0, "+infinity" },
        { -__builtin_infl(), FP_INFINITE, 1, "-infinity" },
        { __builtin_nanl(""), FP_NAN, 0, "quiet NaN" },
        { -__builtin_nanl(""), FP_NAN, 1, "-quiet NaN" },
        { __builtin_nansl(""), FP_NAN, 0, "signaling NaN" },
        { __builtin_nanl("0x12345"), FP_NAN, 0, "NaN with a payload" }
    };

    int32_t got[N_MACROS];
    size_t i;

    check_true("float, double and long double have different sizes",
               (sizeof(float) < sizeof(double)) &&
               (sizeof(double) < sizeof(long double)));
    for (i = 0U; i < (sizeof(float_cases) / sizeof(float_cases[0])); i++) {
        const float x = float_cases[i].x;

        got[0] = fpclassify(x);
        got[1] = isfinite(x);
        got[2] = isinf(x);
        got[3] = isnan(x);
        got[4] = isnormal(x);
        got[5] = signbit(x);
        check_case(float_ids, float_cases[i].what, float_cases[i].cls,
                   float_cases[i].neg, got);
    }
    for (i = 0U; i < (sizeof(double_cases) / sizeof(double_cases[0])); i++) {
        const double x = double_cases[i].x;

        got[0] = fpclassify(x);
        got[1] = isfinite(x);
        got[2] = isinf(x);
        got[3] = isnan(x);
        got[4] = isnormal(x);
        got[5] = signbit(x);
        check_case(double_ids, double_cases[i].what, double_cases[i].cls,
                   double_cases[i].neg, got);
    }
    for (i = 0U;
         i < (sizeof(long_double_cases) / sizeof(long_double_cases[0]));
         i++) {
        const long double x = long_double_cases[i].x;

        got[0] = fpclassify(x);
        got[1] = isfinite(x);
        got[2] = isinf(x);
        got[3] = isnan(x);
        got[4] = isnormal(x);
        got[5] = signbit(x);
        check_case(long_double_ids, long_double_cases[i].what,
                   long_double_cases[i].cls, long_double_cases[i].neg, got);
    }
}

/* The comparison macros, with numbers of the three types and NaNs. */
static void test_comparison(void)
{
    const double nan = __builtin_nan("");
    const float one = 1.0f;
    const long double two = 2.0L;

    check_int("SRQ_LIBM_CLASS_007: isgreater(2, 1)", isgreater(two, one), 1);
    check_int("SRQ_LIBM_CLASS_007: isgreater(1, 2)", isgreater(one, two), 0);
    check_int("SRQ_LIBM_CLASS_007: isgreater(NaN, 1)", isgreater(nan, one),
              0);
    check_int("SRQ_LIBM_CLASS_007: isgreaterequal(1, 1)",
              isgreaterequal(one, 1.0), 1);
    check_int("SRQ_LIBM_CLASS_007: isgreaterequal(1, 2)",
              isgreaterequal(one, two), 0);
    check_int("SRQ_LIBM_CLASS_007: isgreaterequal(1, NaN)",
              isgreaterequal(one, nan), 0);
    check_int("SRQ_LIBM_CLASS_007: isless(1, 2)", isless(one, two), 1);
    check_int("SRQ_LIBM_CLASS_007: isless(2, 1)", isless(two, one), 0);
    check_int("SRQ_LIBM_CLASS_007: isless(NaN, 2)", isless(nan, two), 0);
    check_int("SRQ_LIBM_CLASS_007: islessequal(2, 2)",
              islessequal(two, 2.0f), 1);
    check_int("SRQ_LIBM_CLASS_007: islessequal(2, 1)",
              islessequal(two, one), 0);
    check_int("SRQ_LIBM_CLASS_007: islessequal(NaN, NaN)",
              islessequal(nan, nan), 0);
    check_int("SRQ_LIBM_CLASS_007: islessgreater(1, 2)",
              islessgreater(one, two), 1);
    check_int("SRQ_LIBM_CLASS_007: islessgreater(2, 1)",
              islessgreater(two, one), 1);
    check_int("SRQ_LIBM_CLASS_007: islessgreater(1, 1)",
              islessgreater(one, 1.0L), 0);
    check_int("SRQ_LIBM_CLASS_007: islessgreater(NaN, 1)",
              islessgreater(nan, one), 0);
    check_int("SRQ_LIBM_CLASS_008: isunordered(NaN, 1)",
              isunordered(nan, one), 1);
    check_int("SRQ_LIBM_CLASS_008: isunordered(1, NaN)",
              isunordered(one, nan), 1);
    check_int("SRQ_LIBM_CLASS_008: isunordered(1, 2)",
              isunordered(one, two), 0);
}

/* Returns the comparison macro number op of x and y. */
static int32_t compare_long(uint32_t op, long double x, long double y)
{
    int32_t answer;

    switch (op) {
    case COMPARE_GREATER:
        answer = isgreater(x, y);
        break;
    case COMPARE_GREATEREQUAL:
        answer = isgreaterequal(x, y);
        break;
    case COMPARE_LESS:
        answer = isless(x, y);
        break;
    case COMPARE_LESSEQUAL:
        answer = islessequal(x, y);
        break;
    default:
        answer = islessgreater(x, y);
        break;
    }
    return answer;
}

/*
 * The comparison macros with two long doubles, whose functions raise the
 * invalid exception for a signaling NaN only.
 */
static void test_comparison_long(void)
{
    /* The functions of the macros, by number, in the names of the HLRs. */
    static const char *const names[N_COMPARE] = {
        "ISGREATERL", "ISGREATEREQUALL", "ISLESSL", "ISLESSEQUALL",
        "ISLESSGREATERL"
    };
    /*
     * The two numbers, and for each macro the HLR of its function that they
     * verify (COMPARE_HLR_TRUE ... COMPARE_HLR_SIGNALING).
     */
    static const struct {
        const char *what;
        long double x;
        long double y;
        int32_t hlrs[N_COMPARE];
    } cases[] = {
        { "(1, 2)", 1.0L, 2.0L, { 2, 2, 1, 1, 1 } },
        { "(2, 1)", 2.0L, 1.0L, { 1, 1, 2, 2, 1 } },
        { "(1, 1)", 1.0L, 1.0L, { 2, 1, 2, 1, 2 } },
        { "(0, -0)", 0.0L, -0.0L, { 2, 1, 2, 1, 2 } },
        { "(-infinity, infinity)", -__builtin_infl(), __builtin_infl(),
          { 2, 2, 1, 1, 1 } },
        { "(1, 1 + epsilon)", 1.0L, 1.0L + LDBL_EPSILON, { 2, 2, 1, 1, 1 } },
        { "(NaN, 1)", __builtin_nanl(""), 1.0L, { 3, 3, 3, 3, 3 } },
        { "(1, NaN)", 1.0L, __builtin_nanl(""), { 3, 3, 3, 3, 3 } },
        { "(NaN, NaN)", __builtin_nanl(""), __builtin_nanl(""),
          { 3, 3, 3, 3, 3 } },
        { "(signaling NaN, 1)", __builtin_nansl(""), 1.0L,
          { 4, 4, 4, 4, 4 } },
        { "(1, signaling NaN)", 1.0L, __builtin_nansl(""),
          { 4, 4, 4, 4, 4 } }
    };
    char name[NAME_SIZE];
    size_t i;
    uint32_t op;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        for (op = 0U; op < N_COMPARE; op++) {
            const int32_t hlr = cases[i].hlrs[op];
            int32_t answer;
            int32_t raised;

            (void) feclearexcept(FE_ALL_EXCEPT);
            answer = compare_long(op, cases[i].x, cases[i].y);
            raised = fetestexcept(FE_ALL_EXCEPT);
            (void) feclearexcept(FE_ALL_EXCEPT);
            (void) snprintf(name, sizeof(name),
                            "HLRQ_LIBM_COMPAREL___%s_%02d: %s", names[op],
                            (int) hlr, cases[i].what);
            check_true(name,
                       (answer == ((hlr == COMPARE_HLR_TRUE) ? 1 : 0)) &&
                       (raised == ((hlr == COMPARE_HLR_SIGNALING) ?
                                   FE_INVALID : 0)));
        }
    }
}

/*
 * The types, constants and macros of <math.h>: float_t and double_t (their
 * sizes), the infinities and the NaN (their values; their types are
 * reviewed), the classes, FP_ILOGB0 and FP_ILOGBNAN (and the
 * values that ilogb() returns), math_errhandling, and the constants M_*,
 * each equal to the exact value rounded to its type.
 */
static void test_header(void)
{
    static const constant_t constants[] = {
        { "M_E", M_E, 0x1.5bf0a8b1457695355fb8ac404e7a79ep+1,
          M_El, 0x1.5bf0a8b1457695355fb8ac404e7a79ep+1L },
        { "M_EGAMMA", M_EGAMMA, 0x1.2788cfc6fb618f49a37c7f0202a596ap-1,
          M_EGAMMAl, 0x1.2788cfc6fb618f49a37c7f0202a596ap-1L },
        { "M_LOG2E", M_LOG2E, 0x1.71547652b82fe1777d0ffda0d23a7d2p+0,
          M_LOG2El, 0x1.71547652b82fe1777d0ffda0d23a7d2p+0L },
        { "M_LOG10E", M_LOG10E, 0x1.bcb7b1526e50e32a6ab7555f5a67b86p-2,
          M_LOG10El, 0x1.bcb7b1526e50e32a6ab7555f5a67b86p-2L },
        { "M_LN2", M_LN2, 0x1.62e42fefa39ef35793c7673007e5ed6p-1,
          M_LN2l, 0x1.62e42fefa39ef35793c7673007e5ed6p-1L },
        { "M_LN10", M_LN10, 0x1.26bb1bbb5551582dd4adac5705a6146p+1,
          M_LN10l, 0x1.26bb1bbb5551582dd4adac5705a6146p+1L },
        { "M_PHI", M_PHI, 0x1.9e3779b97f4a7c15f39cc0605cedc84p+0,
          M_PHIl, 0x1.9e3779b97f4a7c15f39cc0605cedc84p+0L },
        { "M_PI", M_PI, 0x1.921fb54442d18469898cc51701b839ap+1,
          M_PIl, 0x1.921fb54442d18469898cc51701b839ap+1L },
        { "M_PI_2", M_PI_2, 0x1.921fb54442d18469898cc51701b839ap+0,
          M_PI_2l, 0x1.921fb54442d18469898cc51701b839ap+0L },
        { "M_PI_4", M_PI_4, 0x1.921fb54442d18469898cc51701b839ap-1,
          M_PI_4l, 0x1.921fb54442d18469898cc51701b839ap-1L },
        { "M_1_PI", M_1_PI, 0x1.45f306dc9c882a53f84eafa3ea69bb8p-2,
          M_1_PIl, 0x1.45f306dc9c882a53f84eafa3ea69bb8p-2L },
        { "M_1_SQRTPI", M_1_SQRTPI, 0x1.20dd750429b6d11ae3a914fed7fd868p-1,
          M_1_SQRTPIl, 0x1.20dd750429b6d11ae3a914fed7fd868p-1L },
        { "M_2_PI", M_2_PI, 0x1.45f306dc9c882a53f84eafa3ea69bb8p-1,
          M_2_PIl, 0x1.45f306dc9c882a53f84eafa3ea69bb8p-1L },
        { "M_2_SQRTPI", M_2_SQRTPI, 0x1.20dd750429b6d11ae3a914fed7fd868p+0,
          M_2_SQRTPIl, 0x1.20dd750429b6d11ae3a914fed7fd868p+0L },
        { "M_SQRT2", M_SQRT2, 0x1.6a09e667f3bcc908b2fb1366ea957d4p+0,
          M_SQRT2l, 0x1.6a09e667f3bcc908b2fb1366ea957d4p+0L },
        { "M_SQRT3", M_SQRT3, 0x1.bb67ae8584caa73b25742d7078b83b8p+0,
          M_SQRT3l, 0x1.bb67ae8584caa73b25742d7078b83b8p+0L },
        { "M_SQRT1_2", M_SQRT1_2, 0x1.6a09e667f3bcc908b2fb1366ea957d4p-1,
          M_SQRT1_2l, 0x1.6a09e667f3bcc908b2fb1366ea957d4p-1L },
        { "M_SQRT1_3", M_SQRT1_3, 0x1.279a74590331c4d218f81e4afb257d0p-1,
          M_SQRT1_3l, 0x1.279a74590331c4d218f81e4afb257d0p-1L },
    };
    /*
     * NAN is read from a variable: the classification macros give their
     * argument to sizeof, whose operand has no function call (MISRA C:2025
     * Rule 13.6), and NAN is written with __builtin_nanf().
     */
    const float nan_value = NAN;
    char name[NAME_SIZE];
    size_t i;

    check_true("SRQ_LIBM_MATH_001: float_t is float",
               sizeof(float_t) == sizeof(float));
    check_true("SRQ_LIBM_MATH_001: double_t is double",
               sizeof(double_t) == sizeof(double));
    check_true("SRQ_LIBM_MATH_002: HUGE_VAL, +infinity",
               HUGE_VAL == __builtin_inf());
    check_true("SRQ_LIBM_MATH_002: HUGE_VALF, +infinity",
               HUGE_VALF == __builtin_inff());
    check_true("SRQ_LIBM_MATH_002: HUGE_VALL, +infinity",
               HUGE_VALL == __builtin_infl());
    check_true("SRQ_LIBM_MATH_003: INFINITY, +infinity",
               INFINITY == __builtin_inff());
    check_true("SRQ_LIBM_MATH_003: NAN, a quiet NaN with its sign bit clear",
               (isnan(nan_value) == 1) && (signbit(nan_value) == 0));
    check_true("SRQ_LIBM_MATH_004: the classes are distinct",
               (FP_INFINITE != FP_NAN) && (FP_INFINITE != FP_NORMAL) &&
               (FP_INFINITE != FP_SUBNORMAL) && (FP_INFINITE != FP_ZERO) &&
               (FP_NAN != FP_NORMAL) && (FP_NAN != FP_SUBNORMAL) &&
               (FP_NAN != FP_ZERO) && (FP_NORMAL != FP_SUBNORMAL) &&
               (FP_NORMAL != FP_ZERO) && (FP_SUBNORMAL != FP_ZERO));
    check_int("SRQ_LIBM_MATH_005: FP_ILOGB0", FP_ILOGB0, -INT_MAX);
    check_int("SRQ_LIBM_MATH_005: FP_ILOGBNAN", FP_ILOGBNAN, INT_MAX);
    check_int("SRQ_LIBM_MATH_005: ilogb(0) is FP_ILOGB0", ilogb(0.0),
              FP_ILOGB0);
    check_int("SRQ_LIBM_MATH_005: ilogb(NaN) is FP_ILOGBNAN",
              ilogb(__builtin_nan("")), FP_ILOGBNAN);
    check_int("SRQ_LIBM_MATH_005: ilogbf(0) is FP_ILOGB0", ilogbf(0.0f),
              FP_ILOGB0);
    check_int("SRQ_LIBM_MATH_005: ilogbf(NaN) is FP_ILOGBNAN",
              ilogbf(__builtin_nanf("")), FP_ILOGBNAN);
    check_int("SRQ_LIBM_MATH_006: MATH_ERRNO", MATH_ERRNO, 1);
    check_int("SRQ_LIBM_MATH_006: MATH_ERREXCEPT", MATH_ERREXCEPT, 2);
    check_int("SRQ_LIBM_MATH_006: math_errhandling", math_errhandling,
              MATH_ERREXCEPT);
    for (i = 0U; i < (sizeof(constants) / sizeof(constants[0])); i++) {
        (void) snprintf(name, sizeof(name), "SRQ_LIBM_MATH_007: %s",
                        constants[i].name);
        check_true(name, constants[i].value == constants[i].exact);
        (void) snprintf(name, sizeof(name), "SRQ_LIBM_MATH_007: %sl",
                        constants[i].name);
        check_true(name, constants[i].lvalue == constants[i].lexact);
    }
}

/*
 * The operands and the result of the operations of several checks,
 * volatile so that the compiler does them when the test runs, in its
 * floating-point environment.
 */
static volatile double v_one = 1.0;
static volatile long double l_one = 1.0L;
static volatile double v_result;

/* Names a check after the HLR of a function of fenv.c of this architecture. */
static void check_fenv(const char *func, int32_t hlr, const char *what,
                       pok_bool_t ok)
{
    char name[NAME_SIZE];

    (void) snprintf(name, sizeof(name), "HLRQ_LIBM_FENV_%s_%s_%02d: %s",
                    FENV_ARCH, func, (int) hlr, what);
    check_true(name, ok);
}

/* Raises the divide-by-zero and the invalid exceptions by operations. */
static void raise_by_operations(void)
{
    static volatile double v_zero = 0.0;

    v_result = v_one / v_zero;
    v_result = v_zero / v_zero;
}

/* The exception flags: what operations set, clearing, testing, saving. */
static void test_fenv_flags(void)
{
    static volatile double v_max = DBL_MAX;
    static volatile double v_min = DBL_MIN;
    static volatile long double l_zero = 0.0L;
    long double quotient;
    fexcept_t flags;

    (void) fesetenv(FE_DFL_ENV);
    raise_by_operations();
    check_true("SRQ_LIBM_FENV_005: 1 / 0 and 0 / 0 set FE_DIVBYZERO and "
               "FE_INVALID",
               fetestexcept(FE_ALL_EXCEPT) == (FE_DIVBYZERO | FE_INVALID));
    check_fenv("FETESTEXCEPT", 1, "a subset",
               fetestexcept(FE_DIVBYZERO | FE_OVERFLOW) == FE_DIVBYZERO);
    check_fenv("FETESTEXCEPT", 1, "none set",
               fetestexcept(FE_OVERFLOW | FE_UNDERFLOW) == 0);
    check_fenv("FECLEAREXCEPT", 1, "one flag",
               (feclearexcept(FE_DIVBYZERO) == 0) &&
               (fetestexcept(FE_ALL_EXCEPT) == FE_INVALID));
    raise_by_operations();
    check_fenv("FECLEAREXCEPT", 1, "every flag",
               (feclearexcept(FE_ALL_EXCEPT) == 0) &&
               (fetestexcept(FE_ALL_EXCEPT) == 0));
    v_result = v_max * v_max;
    check_true("SRQ_LIBM_FENV_005: DBL_MAX * DBL_MAX sets FE_OVERFLOW and "
               "FE_INEXACT",
               fetestexcept(FE_ALL_EXCEPT) == (FE_OVERFLOW | FE_INEXACT));
    (void) feclearexcept(FE_ALL_EXCEPT);
    v_result = v_min * v_min;
    check_true("SRQ_LIBM_FENV_005: DBL_MIN * DBL_MIN sets FE_UNDERFLOW and "
               "FE_INEXACT",
               fetestexcept(FE_ALL_EXCEPT) == (FE_UNDERFLOW | FE_INEXACT));
    (void) feclearexcept(FE_ALL_EXCEPT);
    quotient = l_one / l_zero;
    v_result = (double) quotient;
    check_true("SRQ_LIBM_FENV_005: a long double 1 / 0 sets FE_DIVBYZERO",
               fetestexcept(FE_DIVBYZERO) == FE_DIVBYZERO);

    (void) feclearexcept(FE_ALL_EXCEPT);
    raise_by_operations();
    check_fenv("FEGETEXCEPTFLAG", 1, "the states of two flags",
               fegetexceptflag(&flags, FE_DIVBYZERO | FE_OVERFLOW) == 0);
    (void) feclearexcept(FE_ALL_EXCEPT);
    check_fenv("FESETEXCEPTFLAG", 1, "the flags saved, and no other",
               (fesetexceptflag(&flags, FE_DIVBYZERO | FE_OVERFLOW) == 0) &&
               (fetestexcept(FE_ALL_EXCEPT) == FE_DIVBYZERO));
    (void) feclearexcept(FE_ALL_EXCEPT);
    check_fenv("FESETEXCEPTFLAG", 1, "a flag clear in the saved states",
               (feraiseexcept(FE_OVERFLOW) == 0) &&
               (fesetexceptflag(&flags, FE_OVERFLOW) == 0) &&
               (fetestexcept(FE_ALL_EXCEPT) == 0));

    check_fenv("FERAISEEXCEPT", 1, "FE_OVERFLOW and FE_INEXACT",
               (feraiseexcept(FE_OVERFLOW | FE_INEXACT) == 0) &&
               (fetestexcept(FE_ALL_EXCEPT) == (FE_OVERFLOW | FE_INEXACT)));
    (void) feclearexcept(FE_ALL_EXCEPT);
    check_fenv("FERAISEEXCEPT", 1, "every exception and other bits",
               (feraiseexcept(-1) == 0) &&
               (fetestexcept(-1) == FE_ALL_EXCEPT));
    check_fenv("FECLEAREXCEPT", 1, "every exception and other bits",
               (feclearexcept(-1) == 0) && (fetestexcept(-1) == 0) &&
               (fegetround() == FE_TONEAREST));
    /* No exception was unmasked: the operations don't trap. */
    raise_by_operations();
    check_fenv("FECLEAREXCEPT", 1, "the masks unchanged",
               fetestexcept(FE_ALL_EXCEPT) == (FE_DIVBYZERO | FE_INVALID));
    (void) feclearexcept(FE_ALL_EXCEPT);
}

/*
 * Returns 1 if 1 / 3 rounds up in double, float and long double, 0 if it
 * rounds down in each (in long double on arm64, down is also the nearest),
 * and -1 otherwise.
 */
static int32_t third_rounds_up(void)
{
    static volatile double v_three = 3.0;
    static volatile float f_one = 1.0f;
    static volatile float f_three = 3.0f;
    static volatile long double l_three = 3.0L;
    const double d = v_one / v_three;
    const float f = f_one / f_three;
    const long double l = l_one / l_three;
    int32_t up;

    /* 1/3 is below the nearest double, float and long double. */
    if ((d > 0x1.5555555555555p-2) && (f > 0x1.555554p-2f) &&
        (l > 0x1.5555555555555554p-2L)) {
        up = 1;
    } else if ((d == 0x1.5555555555555p-2) && (f == 0x1.555554p-2f) &&
               (l < 0x1.5555555555555556p-2L)) {
        up = 0;
    } else {
        up = -1;
    }
    return up;
}

/* The rounding directions. */
static void test_fenv_rounding(void)
{
    (void) fesetenv(FE_DFL_ENV);
    check_fenv("FEGETROUND", 1, "FE_TONEAREST at first",
               fegetround() == FE_TONEAREST);
    check_fenv("FESETROUND", 1, "FE_UPWARD",
               (fesetround(FE_UPWARD) == 0) && (fegetround() == FE_UPWARD) &&
               (third_rounds_up() == 1));
    check_fenv("FESETROUND", 1, "FE_DOWNWARD",
               (fesetround(FE_DOWNWARD) == 0) &&
               (fegetround() == FE_DOWNWARD) && (third_rounds_up() == 0));
    check_fenv("FESETROUND", 1, "FE_TOWARDZERO",
               (fesetround(FE_TOWARDZERO) == 0) &&
               (fegetround() == FE_TOWARDZERO) && (third_rounds_up() == 0));
    check_fenv("FESETROUND", 2, "no rounding direction",
               (fesetround(NOT_A_ROUNDING) == -1) &&
               (fesetround(-1) == -1) && (fegetround() == FE_TOWARDZERO));
    check_fenv("FESETROUND", 1, "FE_TONEAREST",
               (fesetround(FE_TONEAREST) == 0) &&
               (fegetround() == FE_TONEAREST));
    check_true("SRQ_LIBC_LANG_002: FLT_ROUNDS to nearest", FLT_ROUNDS == 1);
    (void) fesetround(FE_TOWARDZERO);
    check_true("SRQ_LIBC_LANG_002: FLT_ROUNDS toward zero", FLT_ROUNDS == 0);
    (void) fesetround(FE_UPWARD);
    check_true("SRQ_LIBC_LANG_002: FLT_ROUNDS upward", FLT_ROUNDS == 2);
    (void) fesetround(FE_DOWNWARD);
    check_true("SRQ_LIBC_LANG_002: FLT_ROUNDS downward", FLT_ROUNDS == 3);
    (void) fesetround(FE_TONEAREST);
}

/* The environment: saving, restoring, holding and updating. */
static void test_fenv_env(void)
{
    fenv_t env;
    fenv_t held;

    (void) fesetenv(FE_DFL_ENV);
    (void) fesetround(FE_UPWARD);
    (void) feraiseexcept(FE_INEXACT);
    check_fenv("FEGETENV", 1, "the environment unchanged",
               (fegetenv(&env) == 0) && (fegetround() == FE_UPWARD) &&
               (fetestexcept(FE_ALL_EXCEPT) == FE_INEXACT));
    (void) fesetround(FE_DOWNWARD);
    (void) feraiseexcept(FE_OVERFLOW);
    check_fenv("FESETENV", 1, "the saved rounding and flags",
               (fesetenv(&env) == 0) && (fegetround() == FE_UPWARD) &&
               (fetestexcept(FE_ALL_EXCEPT) == FE_INEXACT) &&
               (third_rounds_up() == 1));
    check_fenv("FESETENV", 2, "FE_DFL_ENV",
               (fesetenv(FE_DFL_ENV) == 0) && (fegetround() == FE_TONEAREST) &&
               (fetestexcept(FE_ALL_EXCEPT) == 0));

    (void) fesetround(FE_UPWARD);
    (void) feraiseexcept(FE_OVERFLOW);
    check_fenv("FEHOLDEXCEPT", 1, "the flags cleared, the rounding kept",
               (feholdexcept(&held) == 0) &&
               (fetestexcept(FE_ALL_EXCEPT) == 0) &&
               (fegetround() == FE_UPWARD));
    /* Every exception is masked: the operations don't trap. */
    raise_by_operations();
    check_fenv("FEHOLDEXCEPT", 1, "the exceptions masked",
               fetestexcept(FE_ALL_EXCEPT) == (FE_DIVBYZERO | FE_INVALID));
    (void) feclearexcept(FE_INVALID);
    (void) fesetround(FE_DOWNWARD);
    check_fenv("FEUPDATEENV", 1, "the saved environment and the new flags",
               (feupdateenv(&held) == 0) && (fegetround() == FE_UPWARD) &&
               (fetestexcept(FE_ALL_EXCEPT) ==
                (FE_OVERFLOW | FE_DIVBYZERO)));
    (void) fesetenv(FE_DFL_ENV);
}

/*
 * The classification and comparison macros raise no exception for NaNs,
 * signaling ones included.
 */
static void test_fenv_quiet(void)
{
    const float snan = __builtin_nansf("");
    const double nan = __builtin_nan("");

    (void) feclearexcept(FE_ALL_EXCEPT);
    check_true("SRQ_LIBM_CLASS_004: isnan() of a signaling NaN, no exception",
               (isnan(snan) == 1) && (fetestexcept(FE_ALL_EXCEPT) == 0));
    check_true("SRQ_LIBM_CLASS_001: fpclassify() of a signaling NaN, no "
               "exception",
               (fpclassify(snan) == FP_NAN) &&
               (fetestexcept(FE_ALL_EXCEPT) == 0));
    check_true("SRQ_LIBM_CLASS_007: isless() with a NaN, no exception",
               (isless(nan, v_one) == 0) &&
               (fetestexcept(FE_ALL_EXCEPT) == 0));
    check_true("SRQ_LIBM_CLASS_008: isunordered() with a NaN, no exception",
               (isunordered(nan, v_one) == 1) &&
               (fetestexcept(FE_ALL_EXCEPT) == 0));
}

/*
 * A double and its bits, a float and its bits.
 *
 * MISRA C:2025 Rule 19.2 deviation: the test reads the bits of the numbers
 * that the functions return, and writes numbers from their bits, through
 * these unions; memcpy() between the two types would violate Rule 21.15.
 */
typedef union {
    double d;
    uint64_t bits;
} double_bits_t;

typedef union {
    float f;
    uint32_t bits;
} float_bits_t;

/* The bits of a double and of a float, and back. */
static double double_of(uint64_t bits)
{
    double_bits_t u;

    u.bits = bits;
    return u.d;
}

static float float_of(uint32_t bits)
{
    float_bits_t u;

    u.bits = bits;
    return u.f;
}

static uint64_t bits_of(double d)
{
    double_bits_t u;

    u.d = d;
    return u.bits;
}

static uint32_t bits_of_float(float f)
{
    float_bits_t u;

    u.f = f;
    return u.bits;
}

/* The biased exponent field of a double. */
static uint64_t exponent_field(double v)
{
    return (bits_of(v) >> DBL_FRACTION_BITS) & DBL_EXPONENT_FIELD;
}

/*
 * The ulp of a double at v: the spacing of the doubles in the binade of v,
 * or that of the subnormal doubles below the least normal one.
 */
static double ulp_double(double v)
{
    const uint64_t field = exponent_field(v);
    uint64_t bits;

    if (field > DBL_FRACTION_BITS) {
        bits = (field - DBL_FRACTION_BITS) << DBL_FRACTION_BITS;
    } else if (field == 0U) {
        bits = 1U;
    } else {
        bits = (uint64_t) 1U << (field - 1U);
    }
    return double_of(bits);
}

/* The ulp of a float at v (a double), as ulp_double() for a double. */
static double ulp_float(double v)
{
    const int64_t e = (int64_t) exponent_field(v) - DBL_EXPONENT_BIAS;
    const int64_t u = (e < FLT_LEAST_EXPONENT) ?
        (FLT_LEAST_EXPONENT - FLT_FRACTION_BITS) : (e - FLT_FRACTION_BITS);

    return double_of((uint64_t) (u + DBL_EXPONENT_BIAS) << DBL_FRACTION_BITS);
}

static double magnitude(double d)
{
    return (d < 0.0) ? -d : d;
}

/* The functions of one argument checked against refs.c. */
typedef double (*double_fn_t)(double);
typedef float (*float_fn_t)(float);
typedef double (*double_fn2_t)(double, double);
typedef float (*float_fn2_t)(float, float);

typedef struct {
    const char *name;
    const char *id;
    const char *fid;
    double_fn_t d;
    float_fn_t f;
    const ref_double_t *dref;
    const ref_float_t *fref;
    double_fn2_t d2;
    float_fn2_t f2;
    double max_ulp;     /* The bound of HLR 01 in double, in ulp. */
    double max_ulp_f;   /* The bound of HLR 01 in float. */
} unary_t;

static const unary_t unary[] = {
    /* A function of two arguments has d and f NULL, and d2 and f2. */
    { "sin", "SIN_SIN", "SINF_SINF", sin, sinf, ref_sin, ref_sinf, NULL, NULL,
      MAX_ULP, MAX_ULP },
    { "cos", "COS_COS", "COSF_COSF", cos, cosf, ref_cos, ref_cosf, NULL, NULL,
      MAX_ULP, MAX_ULP },
    { "tan", "TAN_TAN", "TANF_TANF", tan, tanf, ref_tan, ref_tanf, NULL, NULL,
      MAX_ULP, MAX_ULP },
    { "asin", "ASIN_ASIN", "ASINF_ASINF", asin, asinf, ref_asin, ref_asinf,
      NULL, NULL, MAX_ULP, MAX_ULP },
    { "acos", "ACOS_ACOS", "ACOSF_ACOSF", acos, acosf, ref_acos, ref_acosf,
      NULL, NULL, MAX_ULP, MAX_ULP },
    { "atan", "ATAN_ATAN", "ATANF_ATANF", atan, atanf, ref_atan, ref_atanf,
      NULL, NULL, MAX_ULP, MAX_ULP },
    { "sinh", "SINH_SINH", "SINHF_SINHF", sinh, sinhf, ref_sinh, ref_sinhf,
      NULL, NULL, MAX_ULP, MAX_ULP },
    { "cosh", "COSH_COSH", "COSHF_COSHF", cosh, coshf, ref_cosh, ref_coshf,
      NULL, NULL, MAX_ULP, MAX_ULP },
    { "tanh", "TANH_TANH", "TANHF_TANHF", tanh, tanhf, ref_tanh, ref_tanhf,
      NULL, NULL, MAX_ULP, MAX_ULP },
    { "asinh", "ASINH_ASINH", "ASINHF_ASINHF", asinh, asinhf, ref_asinh,
      ref_asinhf, NULL, NULL, MAX_ULP, MAX_ULP },
    { "acosh", "ACOSH_ACOSH", "ACOSHF_ACOSHF", acosh, acoshf, ref_acosh,
      ref_acoshf, NULL, NULL, MAX_ULP, MAX_ULP },
    { "atanh", "ATANH_ATANH", "ATANHF_ATANHF", atanh, atanhf, ref_atanh,
      ref_atanhf, NULL, NULL, MAX_ULP, MAX_ULP },
    { "exp", "EXP_EXP", "EXPF_EXPF", exp, expf, ref_exp, ref_expf, NULL, NULL,
      MAX_ULP, MAX_ULP },
    { "expm1", "EXPM1_EXPM1", "EXPM1F_EXPM1F", expm1, expm1f, ref_expm1,
      ref_expm1f, NULL, NULL, MAX_ULP, MAX_ULP },
    { "log", "LOG_LOG", "LOGF_LOGF", log, logf, ref_log, ref_logf, NULL, NULL,
      MAX_ULP, MAX_ULP },
    { "log10", "LOG10_LOG10", "LOG10F_LOG10F", log10, log10f, ref_log10,
      ref_log10f, NULL, NULL, MAX_ULP, MAX_ULP },
    { "log1p", "LOG1P_LOG1P", "LOG1PF_LOG1PF", log1p, log1pf, ref_log1p,
      ref_log1pf, NULL, NULL, MAX_ULP, MAX_ULP },
    { "log2", "LOG2_LOG2", "LOG2F_LOG2F", log2, log2f, ref_log2, ref_log2f,
      NULL, NULL, MAX_ULP, MAX_ULP },
    { "cbrt", "CBRT_CBRT", "CBRTF_CBRTF", cbrt, cbrtf, ref_cbrt, ref_cbrtf,
      NULL, NULL, MAX_ULP, MAX_ULP },
    { "sqrt", "SQRT_SQRT", "SQRTF_SQRTF", sqrt, sqrtf, ref_sqrt, ref_sqrtf,
      NULL, NULL, SQRT_ULP, SQRT_ULP },
    { "atan2", "ATAN2_ATAN2", "ATAN2F_ATAN2F", NULL, NULL, ref_atan2,
      ref_atan2f, atan2, atan2f, MAX_ULP, MAX_ULP },
    { "hypot", "HYPOT_HYPOT", "HYPOTF_HYPOTF", NULL, NULL, ref_hypot,
      ref_hypotf, hypot, hypotf, MAX_ULP, MAX_ULP },
    { "pow", "POW_POW", "POWF_POWF", NULL, NULL, ref_pow, ref_powf, pow, powf,
      MAX_ULP, MAX_ULP },
    { "erf", "ERF_ERF", "ERFF_ERFF", erf, erff, ref_erf, ref_erff, NULL, NULL,
      MAX_ULP, MAX_ULP },
    { "erfc", "ERF_ERFC", "ERFF_ERFCF", erfc, erfcf, ref_erfc, ref_erfcf,
      NULL, NULL, ERFC_LGAMMA_ULP, MAX_ULP },
    { "lgamma", "LGAMMA_LGAMMA", "LGAMMAF_LGAMMAF", lgamma, lgammaf,
      ref_lgamma, ref_lgammaf, NULL, NULL, ERFC_LGAMMA_ULP, MAX_ULP },
    { "exp2", "EXP2_EXP2", "EXP2F_EXP2F", exp2, exp2f, ref_exp2, ref_exp2f,
      NULL, NULL, MAX_ULP, MAX_ULP },
    { "tgamma", "TGAMMA_TGAMMA", "TGAMMAF_TGAMMAF", tgamma, tgammaf,
      ref_tgamma, ref_tgammaf, NULL, NULL, MAX_ULP, MAX_ULP }
};

#define N_UNARY (sizeof(unary) / sizeof(unary[0]))

static double call_double(const unary_t *u, double y, double x)
{
    return (u->d != NULL) ? u->d(y) : u->d2(y, x);
}

static float call_float(const unary_t *u, float y, float x)
{
    return (u->f != NULL) ? u->f(y) : u->f2(y, x);
}

/* Names a check after HLR hlr of the function with the identifier id. */
static void check_hlr(const char *id, int32_t hlr, const char *what,
                      pok_bool_t ok)
{
    char name[NAME_SIZE];

    (void) snprintf(name, sizeof(name), "HLRQ_LIBM_%s_%02d: %s", id,
                    (int) hlr, what);
    check_true(name, ok);
}

/*
 * HLR 01 of each function: its result at each argument of refs.c is
 * within max_ulp ulp of the exact value, in double and in float. A failed
 * check is preceded by the worst argument.
 */
static void test_accuracy(void)
{
    char what[NAME_SIZE];
    size_t i;
    size_t k;

    for (i = 0U; i < N_UNARY; i++) {
        const unary_t *u = &unary[i];
        double worst = 0.0;
        double worst_f = 0.0;
        size_t at = 0U;
        size_t at_f = 0U;

        for (k = 0U; k < (size_t) REF_COUNT; k++) {
            const ref_double_t *r = &u->dref[k];
            const ref_float_t *rf = &u->fref[k];
            const double hi = double_of(r->hi);
            const double got = call_double(u, double_of(r->y),
                                           double_of(r->x));
            const double got_f = (double) call_float(u, float_of(rf->y),
                                                     float_of(rf->x));
            double err = magnitude((got - hi) - double_of(r->lo)) /
                ulp_double(hi);
            double err_f = magnitude(got_f - double_of(rf->exact)) /
                ulp_float(double_of(rf->exact));

            if (isnan(got) || isinf(got)) {
                err = BAD_ERROR;
            }
            if (isnan(got_f) || isinf(got_f)) {
                err_f = BAD_ERROR;
            }
            if (err > worst) {
                worst = err;
                at = k;
            }
            if (err_f > worst_f) {
                worst_f = err_f;
                at_f = k;
            }
        }
        if (worst > u->max_ulp) {
            (void) printf("worst %s(%a, %a): %g ulp\n", u->name,
                          double_of(u->dref[at].y), double_of(u->dref[at].x),
                          worst);
        }
        (void) snprintf(what, sizeof(what), "%s() within %g ulp at %d "
                        "arguments", u->name, u->max_ulp, REF_COUNT);
        check_hlr(u->id, 1, what, worst <= u->max_ulp);
        if (worst_f > u->max_ulp_f) {
            (void) printf("worst %sf(%a, %a): %g ulp\n", u->name,
                          (double) float_of(u->fref[at_f].y),
                          (double) float_of(u->fref[at_f].x), worst_f);
        }
        (void) snprintf(what, sizeof(what), "%sf() within %g ulp at %d "
                        "arguments", u->name, u->max_ulp_f, REF_COUNT);
        check_hlr(u->fid, 1, what, worst_f <= u->max_ulp_f);
    }
}

/*
 * A special case: the function, its HLR, the arguments (y the first and
 * x the second of a function of two, x unused otherwise), the result (a
 * number, a NaN, or the constant of ref_constants[] at the place value
 * times sign) and the exceptions of CHECKED_EXCEPTIONS that it raises.
 */
typedef struct {
    const char *name;
    int32_t hlr;
    double y;
    double x;
    int32_t result;
    double value;
    int32_t constant;
    int32_t raised;
} special_t;

static const unary_t *find_unary(const char *name)
{
    const unary_t *found = &unary[0];
    size_t i;

    for (i = 0U; i < N_UNARY; i++) {
        if (strcmp(unary[i].name, name) == 0) {
            found = &unary[i];
        }
    }
    return found;
}

/* Whether a double result is the one that a special case expects. */
static pok_bool_t is_expected(const special_t *s, double got)
{
    pok_bool_t ok;

    if (s->result == RESULT_NAN) {
        ok = isnan(got) ? TRUE : FALSE;
    } else if (s->result == RESULT_CONSTANT) {
        const double c = double_of(ref_constants[s->constant].d);

        ok = (bits_of(got) == bits_of((s->value < 0.0) ? -c : c)) ?
            TRUE : FALSE;
    } else {
        ok = (bits_of(got) == bits_of(s->value)) ? TRUE : FALSE;
    }
    return ok;
}

/* The same for a float result. */
static pok_bool_t is_expected_float(const special_t *s, float got)
{
    pok_bool_t ok;

    if (s->result == RESULT_NAN) {
        ok = isnan(got) ? TRUE : FALSE;
    } else if (s->result == RESULT_CONSTANT) {
        const float c = float_of(ref_constants[s->constant].f);

        ok = (bits_of_float(got) == bits_of_float((s->value < 0.0) ? -c : c))
            ? TRUE : FALSE;
    } else {
        ok = (bits_of_float(got) == bits_of_float((float) s->value)) ?
            TRUE : FALSE;
    }
    return ok;
}

/*
 * The special cases of the HLRs of each function, in double and in float:
 * the result and the exceptions raised.
 */
static void test_specials(void)
{
    static const special_t specials[] = {
        { "sin", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "sin", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "sin", 3, INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "sin", 3, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "sin", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "cos", 2, 0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "cos", 2, -0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "cos", 3, INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "cos", 3, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "cos", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "tan", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "tan", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "tan", 3, INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "tan", 3, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "tan", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "asin", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "asin", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "asin", 3, 2.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "asin", 3, -2.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "asin", 3, INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "asin", 3, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "asin", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "acos", 2, 1.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "acos", 3, 2.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "acos", 3, -2.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "acos", 3, INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "acos", 3, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "acos", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "atan", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "atan", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "atan", 3, INFINITY, 0.0, RESULT_CONSTANT, 1.0, REF_PI_2, 0 },
        { "atan", 3, -INFINITY, 0.0, RESULT_CONSTANT, -1.0, REF_PI_2, 0 },
        { "atan", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "atan2", 1, 1.0, 0.0, RESULT_CONSTANT, 1.0, REF_PI_2, 0 },
        { "atan2", 1, -1.0, -0.0, RESULT_CONSTANT, -1.0, REF_PI_2, 0 },
        { "atan2", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "atan2", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "atan2", 2, 0.0, 1.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "atan2", 2, -0.0, 1.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "atan2", 3, 0.0, -0.0, RESULT_CONSTANT, 1.0, REF_PI, 0 },
        { "atan2", 3, -0.0, -0.0, RESULT_CONSTANT, -1.0, REF_PI, 0 },
        { "atan2", 3, 0.0, -1.0, RESULT_CONSTANT, 1.0, REF_PI, 0 },
        { "atan2", 3, -0.0, -1.0, RESULT_CONSTANT, -1.0, REF_PI, 0 },
        { "atan2", 4, INFINITY, 1.0, RESULT_CONSTANT, 1.0, REF_PI_2, 0 },
        { "atan2", 4, -INFINITY, -1.0, RESULT_CONSTANT, -1.0, REF_PI_2, 0 },
        { "atan2", 4, INFINITY, 0.0, RESULT_CONSTANT, 1.0, REF_PI_2, 0 },
        { "atan2", 5, 1.0, INFINITY, RESULT_NUMBER, 0.0, 0, 0 },
        { "atan2", 5, -1.0, INFINITY, RESULT_NUMBER, -0.0, 0, 0 },
        { "atan2", 5, 0.0, INFINITY, RESULT_NUMBER, 0.0, 0, 0 },
        { "atan2", 6, 1.0, -INFINITY, RESULT_CONSTANT, 1.0, REF_PI, 0 },
        { "atan2", 6, -1.0, -INFINITY, RESULT_CONSTANT, -1.0, REF_PI, 0 },
        { "atan2", 7, INFINITY, INFINITY, RESULT_CONSTANT, 1.0, REF_PI_4, 0 },
        { "atan2", 7, -INFINITY, INFINITY, RESULT_CONSTANT, -1.0, REF_PI_4, 0 },
        { "atan2", 8, INFINITY, -INFINITY, RESULT_CONSTANT, 1.0, REF_PI3_4, 0 },
        { "atan2", 8, -INFINITY, -INFINITY, RESULT_CONSTANT, -1.0, REF_PI3_4,
          0 },
        { "atan2", 9, NAN, 1.0, RESULT_NAN, 0.0, 0, 0 },
        { "atan2", 9, 1.0, NAN, RESULT_NAN, 0.0, 0, 0 },
        { "atan2", 9, NAN, NAN, RESULT_NAN, 0.0, 0, 0 },
        { "sinh", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "sinh", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "sinh", 3, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "sinh", 3, -INFINITY, 0.0, RESULT_NUMBER, -INFINITY, 0, 0 },
        { "sinh", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "sinh", 5, 1000.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_OVERFLOW },
        { "sinh", 5, -1000.0, 0.0, RESULT_NUMBER, -INFINITY, 0, FE_OVERFLOW },
        { "cosh", 2, 0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "cosh", 2, -0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "cosh", 3, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "cosh", 3, -INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "cosh", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "cosh", 5, 1000.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_OVERFLOW },
        { "cosh", 5, -1000.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_OVERFLOW },
        { "tanh", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "tanh", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "tanh", 3, INFINITY, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "tanh", 3, -INFINITY, 0.0, RESULT_NUMBER, -1.0, 0, 0 },
        { "tanh", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "asinh", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "asinh", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "asinh", 3, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "asinh", 3, -INFINITY, 0.0, RESULT_NUMBER, -INFINITY, 0, 0 },
        { "asinh", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "acosh", 2, 1.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "acosh", 3, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "acosh", 4, 0.5, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "acosh", 4, 0.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "acosh", 4, -1.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "acosh", 4, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "acosh", 5, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "atanh", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "atanh", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "atanh", 3, 1.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "atanh", 3, -1.0, 0.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "atanh", 4, 2.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "atanh", 4, -2.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "atanh", 4, INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "atanh", 4, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "atanh", 5, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "exp", 2, 0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "exp", 2, -0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "exp", 3, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "exp", 4, -INFINITY, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "exp", 5, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "exp", 6, 1000.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_OVERFLOW },
        { "expm1", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "expm1", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "expm1", 3, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "expm1", 4, -INFINITY, 0.0, RESULT_NUMBER, -1.0, 0, 0 },
        { "expm1", 5, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "expm1", 6, 1000.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_OVERFLOW },
        { "log", 2, 1.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "log", 3, 0.0, 0.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "log", 3, -0.0, 0.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "log", 4, -1.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "log", 4, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "log", 5, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "log", 6, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "log10", 2, 1.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "log10", 3, 0.0, 0.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "log10", 3, -0.0, 0.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "log10", 4, -1.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "log10", 4, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "log10", 5, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "log10", 6, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "log2", 2, 1.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "log2", 3, 0.0, 0.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "log2", 3, -0.0, 0.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "log2", 4, -1.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "log2", 4, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "log2", 5, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "log2", 6, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "log1p", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "log1p", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "log1p", 3, -1.0, 0.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "log1p", 4, -2.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "log1p", 4, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "log1p", 5, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "log1p", 6, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "cbrt", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "cbrt", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "cbrt", 3, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "cbrt", 3, -INFINITY, 0.0, RESULT_NUMBER, -INFINITY, 0, 0 },
        { "cbrt", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "sqrt", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "sqrt", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "sqrt", 3, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "sqrt", 4, -1.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "sqrt", 4, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "sqrt", 5, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "hypot", 2, INFINITY, NAN, RESULT_NUMBER, INFINITY, 0, 0 },
        { "hypot", 2, NAN, -INFINITY, RESULT_NUMBER, INFINITY, 0, 0 },
        { "hypot", 2, -INFINITY, 1.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "hypot", 2, 1.0, INFINITY, RESULT_NUMBER, INFINITY, 0, 0 },
        { "hypot", 3, NAN, 1.0, RESULT_NAN, 0.0, 0, 0 },
        { "hypot", 3, 1.0, NAN, RESULT_NAN, 0.0, 0, 0 },
        { "hypot", 5, 0.0, -3.5, RESULT_NUMBER, 3.5, 0, 0 },
        { "hypot", 5, -0.0, 2.0, RESULT_NUMBER, 2.0, 0, 0 },
        { "hypot", 5, 5.0, 0.0, RESULT_NUMBER, 5.0, 0, 0 },
        { "hypot", 5, -5.0, -0.0, RESULT_NUMBER, 5.0, 0, 0 },
        { "pow", 1, 0.5, 1e20, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 1, 1.5, -1e20, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 2, NAN, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "pow", 2, 2.0, -0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "pow", 2, INFINITY, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "pow", 3, 1.0, NAN, RESULT_NUMBER, 1.0, 0, 0 },
        { "pow", 3, 1.0, INFINITY, RESULT_NUMBER, 1.0, 0, 0 },
        { "pow", 3, 1.0, -3.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "pow", 4, NAN, 2.0, RESULT_NAN, 0.0, 0, 0 },
        { "pow", 4, 2.0, NAN, RESULT_NAN, 0.0, 0, 0 },
        { "pow", 4, -1.0, NAN, RESULT_NAN, 0.0, 0, 0 },
        { "pow", 5, -2.0, 0.5, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "pow", 5, -2.0, 1.5, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "pow", 6, 0.0, -3.0, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "pow", 6, -0.0, -3.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "pow", 6, -0.0, -1.0, RESULT_NUMBER, -INFINITY, 0, FE_DIVBYZERO },
        { "pow", 7, 0.0, -2.0, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "pow", 7, -0.0, -2.0, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "pow", 7, -0.0, -0.5, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "pow", 7, 0.0, -2.5, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "pow", 8, 0.0, -INFINITY, RESULT_NUMBER, INFINITY, 0, 0 },
        { "pow", 8, -0.0, -INFINITY, RESULT_NUMBER, INFINITY, 0, 0 },
        { "pow", 9, 0.0, 3.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 9, -0.0, 3.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "pow", 9, -0.0, 1.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "pow", 10, -0.0, 2.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 10, -0.0, 0.5, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 10, -0.0, INFINITY, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 11, -1.0, INFINITY, RESULT_NUMBER, 1.0, 0, 0 },
        { "pow", 11, -1.0, -INFINITY, RESULT_NUMBER, 1.0, 0, 0 },
        { "pow", 12, 0.5, -INFINITY, RESULT_NUMBER, INFINITY, 0, 0 },
        { "pow", 12, -0.5, -INFINITY, RESULT_NUMBER, INFINITY, 0, 0 },
        { "pow", 13, 2.0, -INFINITY, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 13, -2.0, -INFINITY, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 14, 0.5, INFINITY, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 14, -0.5, INFINITY, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 15, 2.0, INFINITY, RESULT_NUMBER, INFINITY, 0, 0 },
        { "pow", 15, -2.0, INFINITY, RESULT_NUMBER, INFINITY, 0, 0 },
        { "pow", 16, -INFINITY, -3.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "pow", 16, INFINITY, -3.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 17, -INFINITY, -2.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 17, -INFINITY, -0.5, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 17, -INFINITY, -INFINITY, RESULT_NUMBER, 0.0, 0, 0 },
        { "pow", 18, -INFINITY, 3.0, RESULT_NUMBER, -INFINITY, 0, 0 },
        { "pow", 18, INFINITY, 3.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "pow", 19, -INFINITY, 2.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "pow", 19, -INFINITY, 0.5, RESULT_NUMBER, INFINITY, 0, 0 },
        { "pow", 19, INFINITY, INFINITY, RESULT_NUMBER, INFINITY, 0, 0 },
        { "erf", 2, 0.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "erf", 2, -0.0, 0.0, RESULT_NUMBER, -0.0, 0, 0 },
        { "erf", 3, INFINITY, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "erf", 3, -INFINITY, 0.0, RESULT_NUMBER, -1.0, 0, 0 },
        { "erf", 4, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "erfc", 2, 0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "erfc", 2, -0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "erfc", 3, INFINITY, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "erfc", 4, -INFINITY, 0.0, RESULT_NUMBER, 2.0, 0, 0 },
        { "erfc", 5, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "lgamma", 2, 1.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "lgamma", 2, 2.0, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "lgamma", 3, 0.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "lgamma", 3, -0.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "lgamma", 3, -1.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "lgamma", 3, -2.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "lgamma", 3, -1.0e30, 0.0, RESULT_NUMBER, INFINITY, 0,
          FE_DIVBYZERO },
        { "lgamma", 4, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "lgamma", 4, -INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "lgamma", 5, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "exp2", 2, 0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "exp2", 2, -0.0, 0.0, RESULT_NUMBER, 1.0, 0, 0 },
        { "exp2", 3, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "exp2", 4, -INFINITY, 0.0, RESULT_NUMBER, 0.0, 0, 0 },
        { "exp2", 5, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "exp2", 6, 1024.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_OVERFLOW },
        { "tgamma", 3, 0.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_DIVBYZERO },
        { "tgamma", 3, -0.0, 0.0, RESULT_NUMBER, -INFINITY, 0,
          FE_DIVBYZERO },
        { "tgamma", 4, -1.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "tgamma", 4, -20.0, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "tgamma", 4, -INFINITY, 0.0, RESULT_NAN, 0.0, 0, FE_INVALID },
        { "tgamma", 5, INFINITY, 0.0, RESULT_NUMBER, INFINITY, 0, 0 },
        { "tgamma", 6, NAN, 0.0, RESULT_NAN, 0.0, 0, 0 },
        { "tgamma", 7, 1000.0, 0.0, RESULT_NUMBER, INFINITY, 0, FE_OVERFLOW }
    };
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(specials) / sizeof(specials[0])); i++) {
        const special_t *s = &specials[i];
        const unary_t *u = find_unary(s->name);
        double got;
        float got_f;
        int32_t raised;
        int32_t raised_f;

        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_double(u, s->y, s->x);
        raised = fetestexcept(CHECKED_EXCEPTIONS);
        (void) feclearexcept(FE_ALL_EXCEPT);
        got_f = call_float(u, (float) s->y, (float) s->x);
        raised_f = fetestexcept(CHECKED_EXCEPTIONS);
        (void) feclearexcept(FE_ALL_EXCEPT);
        if (u->d == NULL) {
            (void) snprintf(what, sizeof(what), "%s(%g, %g)", s->name, s->y,
                            s->x);
        } else {
            (void) snprintf(what, sizeof(what), "%s(%g)", s->name, s->y);
        }
        check_hlr(u->id, s->hlr, what,
                  (is_expected(s, got) && (raised == s->raised)) ?
                  TRUE : FALSE);
        if (u->d == NULL) {
            (void) snprintf(what, sizeof(what), "%sf(%g, %g)", s->name,
                            s->y, s->x);
        } else {
            (void) snprintf(what, sizeof(what), "%sf(%g)", s->name, s->y);
        }
        check_hlr(u->fid, s->hlr, what,
                  (is_expected_float(s, got_f) && (raised_f == s->raised)) ?
                  TRUE : FALSE);
    }
}

/*
 * A case of a function with an exact result: the function (fabs, frexp,
 * ilogb, ldexp, logb, modf, scalbn, ceil, floor, rint, round or trunc), its
 * HLR, the arguments (n is the
 * power of ldexp() and scalbn()), the result (ilogb()'s as a double), the
 * value that it stores (frexp()'s exponent, modf()'s integral part, 0 for
 * the others) and the exceptions of CHECKED_EXCEPTIONS that it raises.
 */
typedef struct {
    const char *name;
    int32_t hlr;
    double x;
    int32_t n;
    double result;
    double stored;
    int32_t raised;
} exact_case_t;

/* Whether got is want: the same bits, or both NaNs. */
static pok_bool_t same_double(double got, double want)
{
    pok_bool_t same;

    if (isnan(want) != 0) {
        same = (isnan(got) != 0) ? TRUE : FALSE;
    } else {
        same = (bits_of(got) == bits_of(want)) ? TRUE : FALSE;
    }
    return same;
}

/* Calls the double function of c, and stores what it stores at stored. */
static double call_exact(const exact_case_t *c, double *stored)
{
    double result;
    int e = 0;
    double ip = 0.0;

    *stored = 0.0;
    if (strcmp(c->name, "frexp") == 0) {
        result = frexp(c->x, &e);
        *stored = (double) e;
    } else if (strcmp(c->name, "ilogb") == 0) {
        result = (double) ilogb(c->x);
    } else if (strcmp(c->name, "ldexp") == 0) {
        result = ldexp(c->x, (int) c->n);
    } else if (strcmp(c->name, "logb") == 0) {
        result = logb(c->x);
    } else if (strcmp(c->name, "modf") == 0) {
        result = modf(c->x, &ip);
        *stored = ip;
    } else if (strcmp(c->name, "fabs") == 0) {
        result = fabs(c->x);
    } else if (strcmp(c->name, "ceil") == 0) {
        result = ceil(c->x);
    } else if (strcmp(c->name, "floor") == 0) {
        result = floor(c->x);
    } else if (strcmp(c->name, "rint") == 0) {
        result = rint(c->x);
    } else if (strcmp(c->name, "round") == 0) {
        result = round(c->x);
    } else if (strcmp(c->name, "trunc") == 0) {
        result = trunc(c->x);
    } else {
        result = scalbn(c->x, (int) c->n);
    }
    return result;
}

/* The same for the float function of c, its results as doubles. */
static double call_exact_float(const exact_case_t *c, double *stored)
{
    const float x = (float) c->x;
    double result;
    int e = 0;
    float ip = 0.0F;

    *stored = 0.0;
    if (strcmp(c->name, "frexp") == 0) {
        result = (double) frexpf(x, &e);
        *stored = (double) e;
    } else if (strcmp(c->name, "ilogb") == 0) {
        result = (double) ilogbf(x);
    } else if (strcmp(c->name, "ldexp") == 0) {
        result = (double) ldexpf(x, (int) c->n);
    } else if (strcmp(c->name, "logb") == 0) {
        result = (double) logbf(x);
    } else if (strcmp(c->name, "modf") == 0) {
        result = (double) modff(x, &ip);
        *stored = (double) ip;
    } else if (strcmp(c->name, "fabs") == 0) {
        result = (double) fabsf(x);
    } else if (strcmp(c->name, "ceil") == 0) {
        result = (double) ceilf(x);
    } else if (strcmp(c->name, "floor") == 0) {
        result = (double) floorf(x);
    } else if (strcmp(c->name, "rint") == 0) {
        result = (double) rintf(x);
    } else if (strcmp(c->name, "round") == 0) {
        result = (double) roundf(x);
    } else if (strcmp(c->name, "trunc") == 0) {
        result = (double) truncf(x);
    } else {
        result = (double) scalbnf(x, (int) c->n);
    }
    return result;
}

/* Checks the cases of exact_double[] (in_float FALSE) or exact_float[]. */
static void check_exact(const exact_case_t *cases, size_t count,
                        pok_bool_t in_float)
{
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;
    size_t k;

    for (i = 0U; i < count; i++) {
        const exact_case_t *c = &cases[i];
        const char *suffix = (in_float == TRUE) ? "F" : "";
        double stored;
        double got;
        int32_t raised;
        char upper[NAME_SIZE];

        for (k = 0U; (c->name[k] != '\0') &&
             (k < ((size_t) NAME_SIZE - 1U)); k++) {
            upper[k] = (char) toupper((unsigned char) c->name[k]);
        }
        upper[k] = '\0';
        (void) snprintf(id, sizeof(id), "%s%s_%s%s", upper, suffix, upper,
                        suffix);
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = (in_float == TRUE) ? call_exact_float(c, &stored) :
            call_exact(c, &stored);
        raised = fetestexcept(CHECKED_EXCEPTIONS);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s%s(%g, %d)", c->name,
                        (in_float == TRUE) ? "f" : "", c->x, (int) c->n);
        check_hlr(id, c->hlr, what,
                  (same_double(got, c->result) &&
                   same_double(stored, c->stored) &&
                   (raised == c->raised)) ? TRUE : FALSE);
    }
}

/*
 * The functions with an exact result (fabs(), frexp(), ilogb(), ldexp(),
 * logb(), modf(), scalbn(), ceil(), floor(), rint() (in the default
 * rounding direction), round(), trunc() and their float versions): the
 * result, the value stored and the exceptions of the cases of their HLRs.
 */
static void test_exact(void)
{
    /* The cases in double. */
    static const exact_case_t exact_double[] = {
        { "frexp", 1, 12.0, 0, 0.75, 4.0, 0 },
        { "frexp", 1, -0x1p-1074, 0, -0.5, -1073.0, 0 },
        { "frexp", 1, DBL_MAX, 0, 0x1.fffffffffffffp-1, 1024.0, 0 },
        { "frexp", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "frexp", 3, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "frexp", 4, NAN, 0, NAN, 0.0, 0 },
        { "ilogb", 1, 12.0, 0, 3.0, 0.0, 0 },
        { "ilogb", 1, 0x1p-1074, 0, -1074.0, 0.0, 0 },
        { "ilogb", 1, -0x1.8p-1030, 0, -1030.0, 0.0, 0 },
        { "ilogb", 2, 0.0, 0, (double) FP_ILOGB0, 0.0, FE_INVALID },
        { "ilogb", 2, -0.0, 0, (double) FP_ILOGB0, 0.0, FE_INVALID },
        { "ilogb", 3, INFINITY, 0, (double) INT_MAX, 0.0, FE_INVALID },
        { "ilogb", 3, -INFINITY, 0, (double) INT_MAX, 0.0, FE_INVALID },
        { "ilogb", 4, NAN, 0, (double) FP_ILOGBNAN, 0.0, FE_INVALID },
        { "logb", 1, 12.0, 0, 3.0, 0.0, 0 },
        { "logb", 1, 0x1p-1074, 0, -1074.0, 0.0, 0 },
        { "logb", 1, -0x1.8p-1030, 0, -1030.0, 0.0, 0 },
        { "logb", 2, -0.0, 0, -INFINITY, 0.0, FE_DIVBYZERO },
        { "logb", 2, 0.0, 0, -INFINITY, 0.0, FE_DIVBYZERO },
        { "logb", 3, -INFINITY, 0, INFINITY, 0.0, 0 },
        { "logb", 4, NAN, 0, NAN, 0.0, 0 },
        { "ldexp", 1, 0.75, 4, 12.0, 0.0, 0 },
        { "ldexp", 1, 1.0, -1074, 0x1p-1074, 0.0, 0 },
        { "ldexp", 1, 1.5, -1074, 0x1p-1073, 0.0, 0 },
        { "ldexp", 1, 1.0, -2000, 0.0, 0.0, 0 },
        { "ldexp", 1, -1.0, INT32_MIN, -0.0, 0.0, 0 },
        { "ldexp", 1, 0x1p-1074, 2000, 0x1p926, 0.0, 0 },
        { "ldexp", 1, 1.0, 1023, 0x1p1023, 0.0, 0 },
        { "ldexp", 2, -0.0, 5, -0.0, 0.0, 0 },
        { "ldexp", 3, -INFINITY, -5, -INFINITY, 0.0, 0 },
        { "ldexp", 4, NAN, 1, NAN, 0.0, 0 },
        { "ldexp", 5, 1.0, 2000, INFINITY, 0.0, FE_OVERFLOW },
        { "ldexp", 5, -1.0, INT32_MAX, -INFINITY, 0.0, FE_OVERFLOW },
        { "ldexp", 5, 0x1p-1074, 60000, INFINITY, 0.0, FE_OVERFLOW },
        { "scalbn", 1, 0.75, 4, 12.0, 0.0, 0 },
        { "scalbn", 1, 1.0, -1074, 0x1p-1074, 0.0, 0 },
        { "scalbn", 1, 1.5, -1074, 0x1p-1073, 0.0, 0 },
        { "scalbn", 1, 1.0, -2000, 0.0, 0.0, 0 },
        { "scalbn", 1, -1.0, INT32_MIN, -0.0, 0.0, 0 },
        { "scalbn", 1, 0x1p-1074, 2000, 0x1p926, 0.0, 0 },
        { "scalbn", 1, 1.0, 1023, 0x1p1023, 0.0, 0 },
        { "scalbn", 2, -0.0, 5, -0.0, 0.0, 0 },
        { "scalbn", 3, -INFINITY, -5, -INFINITY, 0.0, 0 },
        { "scalbn", 4, NAN, 1, NAN, 0.0, 0 },
        { "scalbn", 5, 1.0, 2000, INFINITY, 0.0, FE_OVERFLOW },
        { "scalbn", 5, -1.0, INT32_MAX, -INFINITY, 0.0, FE_OVERFLOW },
        { "scalbn", 5, 0x1p-1074, 60000, INFINITY, 0.0, FE_OVERFLOW },
        { "modf", 1, -3.5, 0, -0.5, -3.0, 0 },
        { "modf", 1, 0.25, 0, 0.25, 0.0, 0 },
        { "modf", 1, -0.25, 0, -0.25, -0.0, 0 },
        { "modf", 1, -12.0, 0, -0.0, -12.0, 0 },
        { "modf", 1, 1099511627776.5, 0, 0.5, 1099511627776.0, 0 },
        { "modf", 1, 1099511627776.0, 0, 0.0, 1099511627776.0, 0 },
        { "modf", 1, -4503599627370495.5, 0, -0.5, -4503599627370495.0,
          0 },
        { "modf", 1, 1e300, 0, 0.0, 1e300, 0 },
        { "modf", 2, -INFINITY, 0, -0.0, -INFINITY, 0 },
        { "modf", 2, INFINITY, 0, 0.0, INFINITY, 0 },
        { "fabs", 1, -3.5, 0, 3.5, 0.0, 0 },
        { "fabs", 1, -0x1p-1074, 0, 0x1p-1074, 0.0, 0 },
        { "fabs", 2, -0.0, 0, 0.0, 0.0, 0 },
        { "fabs", 3, -INFINITY, 0, INFINITY, 0.0, 0 },
        { "fabs", 4, NAN, 0, NAN, 0.0, 0 },
        { "modf", 3, NAN, 0, NAN, NAN, 0 },
        { "ceil", 1, 1.5, 0, 2.0, 0.0, 0 },
        { "ceil", 1, -1.5, 0, -1.0, 0.0, 0 },
        { "ceil", 1, -0.5, 0, -0.0, 0.0, 0 },
        { "ceil", 1, 0.25, 0, 1.0, 0.0, 0 },
        { "floor", 1, 1.5, 0, 1.0, 0.0, 0 },
        { "floor", 1, -1.5, 0, -2.0, 0.0, 0 },
        { "floor", 1, 0.5, 0, 0.0, 0.0, 0 },
        { "floor", 1, -0.25, 0, -1.0, 0.0, 0 },
        { "trunc", 1, 1.75, 0, 1.0, 0.0, 0 },
        { "trunc", 1, -1.75, 0, -1.0, 0.0, 0 },
        { "trunc", 1, -0.5, 0, -0.0, 0.0, 0 },
        { "round", 1, 2.5, 0, 3.0, 0.0, 0 },
        { "round", 1, -2.5, 0, -3.0, 0.0, 0 },
        { "round", 1, -0.5, 0, -1.0, 0.0, 0 },
        { "round", 1, 1.25, 0, 1.0, 0.0, 0 },
        { "round", 1, -0.25, 0, -0.0, 0.0, 0 },
        { "rint", 1, 2.5, 0, 2.0, 0.0, 0 },
        { "rint", 1, 3.5, 0, 4.0, 0.0, 0 },
        { "rint", 1, -0.5, 0, -0.0, 0.0, 0 },
        { "rint", 1, 0.75, 0, 1.0, 0.0, 0 },
        { "ceil", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "ceil", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "ceil", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "ceil", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "ceil", 3, NAN, 0, NAN, 0.0, 0 },
        { "floor", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "floor", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "floor", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "floor", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "floor", 3, NAN, 0, NAN, 0.0, 0 },
        { "trunc", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "trunc", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "trunc", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "trunc", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "trunc", 3, NAN, 0, NAN, 0.0, 0 },
        { "round", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "round", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "round", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "round", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "round", 3, NAN, 0, NAN, 0.0, 0 },
        { "rint", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "rint", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "rint", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "rint", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "rint", 3, NAN, 0, NAN, 0.0, 0 },
        { "ceil", 1, 0x1.0000000000001p20, 0, 0x1.00001p20, 0.0, 0 },
        { "ceil", 1, 0x1.0000000000001p30, 0, 0x1.00000004p30, 0.0, 0 },
        { "ceil", 1, 0x1.fffffffffffffp51, 0, 0x1p52, 0.0, 0 },
        { "ceil", 1, -0x1.fffffffffffffp51, 0, -0x1.ffffffffffffep51, 0.0, 0 },
        { "floor", 1, -0x1.0000000000001p20, 0, -0x1.00001p20, 0.0, 0 },
        { "floor", 1, -0x1.0000000000001p30, 0, -0x1.00000004p30, 0.0, 0 },
        { "floor", 1, -0x1.fffffffffffffp51, 0, -0x1p52, 0.0, 0 },
        { "trunc", 1, 0x1.0000000000001p30, 0, 0x1p30, 0.0, 0 },
        { "round", 1, 0.49999999999999994, 0, 0.0, 0.0, 0 },
        { "rint", 1, 0x1.0000000000001p30, 0, 0x1p30, 0.0, 0 },
        { "rint", 1, 0x1.0000200004p18, 0, 0x1.00004p18, 0.0, 0 }
    };

    /* The cases in float (each value is a float). */
    static const exact_case_t exact_float[] = {
        { "frexp", 1, 12.0, 0, 0.75, 4.0, 0 },
        { "frexp", 1, -0x1p-149, 0, -0.5, -148.0, 0 },
        { "frexp", 1, FLT_MAX, 0, 0x1.fffffep-1, 128.0, 0 },
        { "frexp", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "frexp", 3, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "frexp", 4, NAN, 0, NAN, 0.0, 0 },
        { "ilogb", 1, 12.0, 0, 3.0, 0.0, 0 },
        { "ilogb", 1, 0x1p-149, 0, -149.0, 0.0, 0 },
        { "ilogb", 1, -0x1.8p-140, 0, -140.0, 0.0, 0 },
        { "ilogb", 2, 0.0, 0, (double) FP_ILOGB0, 0.0, FE_INVALID },
        { "ilogb", 2, -0.0, 0, (double) FP_ILOGB0, 0.0, FE_INVALID },
        { "ilogb", 3, INFINITY, 0, (double) INT_MAX, 0.0, FE_INVALID },
        { "ilogb", 3, -INFINITY, 0, (double) INT_MAX, 0.0, FE_INVALID },
        { "ilogb", 4, NAN, 0, (double) FP_ILOGBNAN, 0.0, FE_INVALID },
        { "logb", 1, 12.0, 0, 3.0, 0.0, 0 },
        { "logb", 1, 0x1p-149, 0, -149.0, 0.0, 0 },
        { "logb", 1, -0x1.8p-140, 0, -140.0, 0.0, 0 },
        { "logb", 2, -0.0, 0, -INFINITY, 0.0, FE_DIVBYZERO },
        { "logb", 2, 0.0, 0, -INFINITY, 0.0, FE_DIVBYZERO },
        { "logb", 3, -INFINITY, 0, INFINITY, 0.0, 0 },
        { "logb", 4, NAN, 0, NAN, 0.0, 0 },
        { "ldexp", 1, 0.75, 4, 12.0, 0.0, 0 },
        { "ldexp", 1, 1.0, -149, 0x1p-149, 0.0, 0 },
        { "ldexp", 1, 1.5, -149, 0x1p-148, 0.0, 0 },
        { "ldexp", 1, 1.0, -300, 0.0, 0.0, 0 },
        { "ldexp", 1, -1.0, INT32_MIN, -0.0, 0.0, 0 },
        { "ldexp", 1, 0x1p-149, 200, 0x1p51, 0.0, 0 },
        { "ldexp", 1, 1.0, 127, 0x1p127, 0.0, 0 },
        { "ldexp", 2, -0.0, 5, -0.0, 0.0, 0 },
        { "ldexp", 3, -INFINITY, -5, -INFINITY, 0.0, 0 },
        { "ldexp", 4, NAN, 1, NAN, 0.0, 0 },
        { "ldexp", 5, 1.0, 300, INFINITY, 0.0, FE_OVERFLOW },
        { "ldexp", 5, -1.0, INT32_MAX, -INFINITY, 0.0, FE_OVERFLOW },
        { "ldexp", 5, 0x1p-149, 60000, INFINITY, 0.0, FE_OVERFLOW },
        { "scalbn", 1, 0.75, 4, 12.0, 0.0, 0 },
        { "scalbn", 1, 1.0, -149, 0x1p-149, 0.0, 0 },
        { "scalbn", 1, 1.5, -149, 0x1p-148, 0.0, 0 },
        { "scalbn", 1, 1.0, -300, 0.0, 0.0, 0 },
        { "scalbn", 1, -1.0, INT32_MIN, -0.0, 0.0, 0 },
        { "scalbn", 1, 0x1p-149, 200, 0x1p51, 0.0, 0 },
        { "scalbn", 1, 1.0, 127, 0x1p127, 0.0, 0 },
        { "scalbn", 2, -0.0, 5, -0.0, 0.0, 0 },
        { "scalbn", 3, -INFINITY, -5, -INFINITY, 0.0, 0 },
        { "scalbn", 4, NAN, 1, NAN, 0.0, 0 },
        { "scalbn", 5, 1.0, 300, INFINITY, 0.0, FE_OVERFLOW },
        { "scalbn", 5, -1.0, INT32_MAX, -INFINITY, 0.0, FE_OVERFLOW },
        { "scalbn", 5, 0x1p-149, 60000, INFINITY, 0.0, FE_OVERFLOW },
        { "modf", 1, -3.5, 0, -0.5, -3.0, 0 },
        { "modf", 1, 0.25, 0, 0.25, 0.0, 0 },
        { "modf", 1, -0.25, 0, -0.25, -0.0, 0 },
        { "modf", 1, -12.0, 0, -0.0, -12.0, 0 },
        { "modf", 1, 1048576.5, 0, 0.5, 1048576.0, 0 },
        { "modf", 1, 0x1p100, 0, 0.0, 0x1p100, 0 },
        { "modf", 2, -INFINITY, 0, -0.0, -INFINITY, 0 },
        { "modf", 2, INFINITY, 0, 0.0, INFINITY, 0 },
        { "fabs", 1, -3.5, 0, 3.5, 0.0, 0 },
        { "fabs", 1, -0x1p-149, 0, 0x1p-149, 0.0, 0 },
        { "fabs", 2, -0.0, 0, 0.0, 0.0, 0 },
        { "fabs", 3, -INFINITY, 0, INFINITY, 0.0, 0 },
        { "fabs", 4, NAN, 0, NAN, 0.0, 0 },
        { "modf", 3, NAN, 0, NAN, NAN, 0 },
        { "ceil", 1, 1.5, 0, 2.0, 0.0, 0 },
        { "ceil", 1, -1.5, 0, -1.0, 0.0, 0 },
        { "ceil", 1, -0.5, 0, -0.0, 0.0, 0 },
        { "ceil", 1, 0.25, 0, 1.0, 0.0, 0 },
        { "floor", 1, 1.5, 0, 1.0, 0.0, 0 },
        { "floor", 1, -1.5, 0, -2.0, 0.0, 0 },
        { "floor", 1, 0.5, 0, 0.0, 0.0, 0 },
        { "floor", 1, -0.25, 0, -1.0, 0.0, 0 },
        { "trunc", 1, 1.75, 0, 1.0, 0.0, 0 },
        { "trunc", 1, -1.75, 0, -1.0, 0.0, 0 },
        { "trunc", 1, -0.5, 0, -0.0, 0.0, 0 },
        { "round", 1, 2.5, 0, 3.0, 0.0, 0 },
        { "round", 1, -2.5, 0, -3.0, 0.0, 0 },
        { "round", 1, -0.5, 0, -1.0, 0.0, 0 },
        { "round", 1, 1.25, 0, 1.0, 0.0, 0 },
        { "round", 1, -0.25, 0, -0.0, 0.0, 0 },
        { "rint", 1, 2.5, 0, 2.0, 0.0, 0 },
        { "rint", 1, 3.5, 0, 4.0, 0.0, 0 },
        { "rint", 1, -0.5, 0, -0.0, 0.0, 0 },
        { "rint", 1, 0.75, 0, 1.0, 0.0, 0 },
        { "ceil", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "ceil", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "ceil", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "ceil", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "ceil", 3, NAN, 0, NAN, 0.0, 0 },
        { "floor", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "floor", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "floor", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "floor", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "floor", 3, NAN, 0, NAN, 0.0, 0 },
        { "trunc", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "trunc", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "trunc", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "trunc", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "trunc", 3, NAN, 0, NAN, 0.0, 0 },
        { "round", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "round", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "round", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "round", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "round", 3, NAN, 0, NAN, 0.0, 0 },
        { "rint", 2, 3.0, 0, 3.0, 0.0, 0 },
        { "rint", 2, -0.0, 0, -0.0, 0.0, 0 },
        { "rint", 2, INFINITY, 0, INFINITY, 0.0, 0 },
        { "rint", 2, -INFINITY, 0, -INFINITY, 0.0, 0 },
        { "rint", 3, NAN, 0, NAN, 0.0, 0 },
        { "ceil", 1, 0x1.000002p20, 0, 0x1.00001p20, 0.0, 0 },
        { "ceil", 1, 0x1.fffffep22, 0, 0x1p23, 0.0, 0 },
        { "floor", 1, -0x1.000002p20, 0, -0x1.00001p20, 0.0, 0 },
        { "trunc", 1, -0x1.000002p20, 0, -0x1p20, 0.0, 0 },
        { "round", 1, 0x1.fffffep-2, 0, 0.0, 0.0, 0 },
        { "rint", 1, 0x1.000006p21, 0, 0x1.000008p21, 0.0, 0 }
    };

    check_exact(exact_double, sizeof(exact_double) / sizeof(exact_double[0]),
                FALSE);
    check_exact(exact_float, sizeof(exact_float) / sizeof(exact_float[0]),
                TRUE);
}

/*
 * A case of a function of two arguments with an exact result: the function
 * (fmod, remainder, copysign or nextafter), its HLR, the arguments, the
 * result and the exceptions of BINARY_EXCEPTIONS that it raises.
 */
typedef struct {
    const char *name;
    int32_t hlr;
    double x;
    double y;
    double result;
    int32_t raised;
} binary_case_t;

/* Calls the double function of c. */
static double call_binary(const binary_case_t *c)
{
    double result;

    if (strcmp(c->name, "fmod") == 0) {
        result = fmod(c->x, c->y);
    } else if (strcmp(c->name, "remainder") == 0) {
        result = remainder(c->x, c->y);
    } else if (strcmp(c->name, "copysign") == 0) {
        result = copysign(c->x, c->y);
    } else if (strcmp(c->name, "nexttoward") == 0) {
        result = nexttoward(c->x, (long double) c->y);
    } else if (strcmp(c->name, "scalbln") == 0) {
        result = scalbln(c->x, (long) c->y);
    } else if (strcmp(c->name, "fdim") == 0) {
        result = fdim(c->x, c->y);
    } else if (strcmp(c->name, "fmax") == 0) {
        result = fmax(c->x, c->y);
    } else if (strcmp(c->name, "fmin") == 0) {
        result = fmin(c->x, c->y);
    } else {
        result = nextafter(c->x, c->y);
    }
    return result;
}

/* The same for the float function of c, its result as a double. */
static double call_binary_float(const binary_case_t *c)
{
    const float x = (float) c->x;
    const float y = (float) c->y;
    double result;

    if (strcmp(c->name, "fmod") == 0) {
        result = (double) fmodf(x, y);
    } else if (strcmp(c->name, "remainder") == 0) {
        result = (double) remainderf(x, y);
    } else if (strcmp(c->name, "copysign") == 0) {
        result = (double) copysignf(x, y);
    } else if (strcmp(c->name, "nexttoward") == 0) {
        result = (double) nexttowardf(x, (long double) c->y);
    } else if (strcmp(c->name, "scalbln") == 0) {
        result = (double) scalblnf(x, (long) c->y);
    } else if (strcmp(c->name, "fdim") == 0) {
        result = (double) fdimf(x, y);
    } else if (strcmp(c->name, "fmax") == 0) {
        result = (double) fmaxf(x, y);
    } else if (strcmp(c->name, "fmin") == 0) {
        result = (double) fminf(x, y);
    } else {
        result = (double) nextafterf(x, y);
    }
    return result;
}

/* Checks the cases of binary_double[] (in_float FALSE) or binary_float[]. */
static void check_binary(const binary_case_t *cases, size_t count,
                         pok_bool_t in_float)
{
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    char upper[NAME_SIZE];
    size_t i;
    size_t k;

    for (i = 0U; i < count; i++) {
        const binary_case_t *c = &cases[i];
        const char *suffix = (in_float == TRUE) ? "F" : "";
        double got;
        int32_t raised;

        for (k = 0U; (c->name[k] != '\0') &&
             (k < ((size_t) NAME_SIZE - 1U)); k++) {
            upper[k] = (char) toupper((unsigned char) c->name[k]);
        }
        upper[k] = '\0';
        (void) snprintf(id, sizeof(id), "%s%s_%s%s", upper, suffix, upper,
                        suffix);
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = (in_float == TRUE) ? call_binary_float(c) : call_binary(c);
        raised = fetestexcept(BINARY_EXCEPTIONS);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s%s(%g, %g)", c->name,
                        (in_float == TRUE) ? "f" : "", c->x, c->y);
        check_hlr(id, c->hlr, what,
                  (same_double(got, c->result) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
}

/*
 * The functions of two arguments with an exact result (fmod(),
 * remainder(), copysign(), nextafter(), nexttoward(), scalbln(), fdim(),
 * fmax(), fmin() and their float versions): the result and the exceptions
 * of the cases of their HLRs. The second argument of nexttoward() is
 * converted to a long double, that of scalbln() is the exponent, converted
 * to a long.
 */
static void test_binary(void)
{
    /* The cases in double. */
    static const binary_case_t binary_double[] = {
        { "fmod", 1, 5.5, 2.0, 1.5, 0 },
        { "fmod", 1, -5.5, 2.0, -1.5, 0 },
        { "fmod", 1, 5.5, -2.0, 1.5, 0 },
        { "fmod", 1, -6.0, 3.0, -0.0, 0 },
        { "fmod", 1, 0x1p1000, 3.0, 1.0, 0 },
        { "fmod", 1, 0x3p-1074, 0x2p-1074, 0x1p-1074, 0 },
        { "fmod", 2, -0.0, 3.0, -0.0, 0 },
        { "fmod", 3, -5.0, INFINITY, -5.0, 0 },
        { "fmod", 4, INFINITY, 2.0, NAN, FE_INVALID },
        { "fmod", 4, 5.0, -0.0, NAN, FE_INVALID },
        { "fmod", 5, NAN, 2.0, NAN, 0 },
        { "fmod", 5, 2.0, NAN, NAN, 0 },
        { "remainder", 1, 5.5, 2.0, -0.5, 0 },
        { "remainder", 1, 5.0, 2.0, 1.0, 0 },
        { "remainder", 1, 7.0, 2.0, -1.0, 0 },
        { "remainder", 1, -4.0, 2.0, -0.0, 0 },
        { "remainder", 1, 0x1p1000, 3.0, 1.0, 0 },
        { "remainder", 2, -0.0, 3.0, -0.0, 0 },
        { "remainder", 3, 5.0, -INFINITY, 5.0, 0 },
        { "remainder", 4, -INFINITY, 2.0, NAN, FE_INVALID },
        { "remainder", 4, 5.0, 0.0, NAN, FE_INVALID },
        { "remainder", 5, NAN, 2.0, NAN, 0 },
        { "remainder", 5, 2.0, NAN, NAN, 0 },
        { "copysign", 1, 3.0, -0.0, -3.0, 0 },
        { "copysign", 1, -2.0, 1.0, 2.0, 0 },
        { "copysign", 1, INFINITY, -1.0, -INFINITY, 0 },
        { "copysign", 1, NAN, -1.0, NAN, 0 },
        { "nextafter", 2, 0.0, -0.0, -0.0, 0 },
        { "nextafter", 2, 2.0, 2.0, 2.0, 0 },
        { "nextafter", 3, NAN, 1.0, NAN, 0 },
        { "nextafter", 3, 1.0, NAN, NAN, 0 },
        { "nextafter", 1, 1.0, 2.0, 0x1.0000000000001p0, 0 },
        { "nextafter", 1, 1.0, 0.0, 0x1.fffffffffffffp-1, 0 },
        { "nextafter", 1, -1.0, -2.0, -0x1.0000000000001p0, 0 },
        { "nextafter", 1, -1.0, 1.0, -0x1.fffffffffffffp-1, 0 },
        { "nextafter", 4, DBL_MAX, INFINITY, INFINITY, FE_OVERFLOW },
        { "nextafter", 4, -DBL_MAX, -INFINITY, -INFINITY, FE_OVERFLOW },
        { "nextafter", 5, 0.0, 1.0, 0x1p-1074, FE_UNDERFLOW },
        { "nextafter", 5, -0.0, -1.0, -0x1p-1074, FE_UNDERFLOW },
        { "nextafter", 5, DBL_MIN, 0.0, 0x0.fffffffffffffp-1022, FE_UNDERFLOW },
        { "nextafter", 5, 0x1p-1074, 0.0, 0.0, FE_UNDERFLOW },
        { "nexttoward", 1, 1.0, 2.0, 0x1.0000000000001p0, 0 },
        { "nexttoward", 1, -1.0, 1.0, -0x1.fffffffffffffp-1, 0 },
        { "nexttoward", 1, INFINITY, 0.0, DBL_MAX, 0 },
        { "nexttoward", 2, 0.0, -0.0, -0.0, 0 },
        { "nexttoward", 2, 2.0, 2.0, 2.0, 0 },
        { "nexttoward", 3, NAN, 1.0, NAN, 0 },
        { "nexttoward", 3, 1.0, NAN, NAN, 0 },
        { "nexttoward", 4, DBL_MAX, INFINITY, INFINITY, FE_OVERFLOW },
        { "nexttoward", 4, -DBL_MAX, -INFINITY, -INFINITY, FE_OVERFLOW },
        { "nexttoward", 5, 0.0, 1.0, 0x1p-1074, FE_UNDERFLOW },
        { "nexttoward", 5, 0x1p-1074, 0.0, 0.0, FE_UNDERFLOW },
        { "scalbln", 1, 1.0, 10.0, 1024.0, 0 },
        { "scalbln", 1, 0x1p-1000, 2000.0, 0x1p1000, 0 },
        { "scalbln", 1, -1.0, -1074.0, -0x1p-1074, 0 },
        { "scalbln", 1, 1.0, -0x1p63, 0.0, FE_UNDERFLOW },
        { "scalbln", 2, -0.0, 5.0, -0.0, 0 },
        { "scalbln", 3, -INFINITY, -5.0, -INFINITY, 0 },
        { "scalbln", 4, NAN, 3.0, NAN, 0 },
        { "scalbln", 5, 1.0, 2000.0, INFINITY, FE_OVERFLOW },
        { "scalbln", 5, -1.0, 0x1p62, -INFINITY, FE_OVERFLOW },
        { "fdim", 1, 5.0, 3.0, 2.0, 0 },
        { "fdim", 1, INFINITY, 1.0, INFINITY, 0 },
        { "fdim", 2, 3.0, 5.0, 0.0, 0 },
        { "fdim", 2, -0.0, 0.0, 0.0, 0 },
        { "fdim", 2, -INFINITY, 1.0, 0.0, 0 },
        { "fdim", 3, NAN, 1.0, NAN, 0 },
        { "fdim", 3, 1.0, NAN, NAN, 0 },
        { "fmax", 1, 3.0, 2.0, 3.0, 0 },
        { "fmax", 2, -2.0, INFINITY, INFINITY, 0 },
        { "fmax", 3, -2.0, -2.0, -2.0, 0 },
        { "fmax", 4, -0.0, 0.0, 0.0, 0 },
        { "fmax", 4, 0.0, -0.0, 0.0, 0 },
        { "fmax", 5, NAN, -1.0, -1.0, 0 },
        { "fmax", 6, -1.0, NAN, -1.0, 0 },
        { "fmax", 7, NAN, NAN, NAN, 0 },
        { "fmin", 1, 2.0, 3.0, 2.0, 0 },
        { "fmin", 2, INFINITY, -2.0, -2.0, 0 },
        { "fmin", 3, 5.0, 5.0, 5.0, 0 },
        { "fmin", 4, -0.0, 0.0, -0.0, 0 },
        { "fmin", 4, 0.0, -0.0, -0.0, 0 },
        { "fmin", 5, NAN, 1.0, 1.0, 0 },
        { "fmin", 6, 1.0, NAN, 1.0, 0 },
        { "fmin", 7, NAN, NAN, NAN, 0 },
        { "fdim", 4, DBL_MAX, -DBL_MAX, INFINITY, FE_OVERFLOW }
    };

    /* The cases in float (each value is a float). */
    static const binary_case_t binary_float[] = {
        { "fmod", 1, 5.5, 2.0, 1.5, 0 },
        { "fmod", 1, -5.5, 2.0, -1.5, 0 },
        { "fmod", 1, 5.5, -2.0, 1.5, 0 },
        { "fmod", 1, -6.0, 3.0, -0.0, 0 },
        { "fmod", 1, 0x1p100, 3.0, 1.0, 0 },
        { "fmod", 2, -0.0, 3.0, -0.0, 0 },
        { "fmod", 3, -5.0, INFINITY, -5.0, 0 },
        { "fmod", 4, INFINITY, 2.0, NAN, FE_INVALID },
        { "fmod", 4, 5.0, -0.0, NAN, FE_INVALID },
        { "fmod", 5, NAN, 2.0, NAN, 0 },
        { "fmod", 5, 2.0, NAN, NAN, 0 },
        { "remainder", 1, 5.5, 2.0, -0.5, 0 },
        { "remainder", 1, 5.0, 2.0, 1.0, 0 },
        { "remainder", 1, 7.0, 2.0, -1.0, 0 },
        { "remainder", 1, -4.0, 2.0, -0.0, 0 },
        { "remainder", 1, 0x1p100, 3.0, 1.0, 0 },
        { "remainder", 2, -0.0, 3.0, -0.0, 0 },
        { "remainder", 3, 5.0, -INFINITY, 5.0, 0 },
        { "remainder", 4, -INFINITY, 2.0, NAN, FE_INVALID },
        { "remainder", 4, 5.0, 0.0, NAN, FE_INVALID },
        { "remainder", 5, NAN, 2.0, NAN, 0 },
        { "remainder", 5, 2.0, NAN, NAN, 0 },
        { "copysign", 1, 3.0, -0.0, -3.0, 0 },
        { "copysign", 1, -2.0, 1.0, 2.0, 0 },
        { "copysign", 1, INFINITY, -1.0, -INFINITY, 0 },
        { "copysign", 1, NAN, -1.0, NAN, 0 },
        { "nextafter", 2, 0.0, -0.0, -0.0, 0 },
        { "nextafter", 2, 2.0, 2.0, 2.0, 0 },
        { "nextafter", 3, NAN, 1.0, NAN, 0 },
        { "nextafter", 3, 1.0, NAN, NAN, 0 },
        { "fmod", 1, 0x3p-149, 0x2p-149, 0x1p-149, 0 },
        { "nextafter", 1, 1.0, 2.0, 0x1.000002p0, 0 },
        { "nextafter", 1, 1.0, 0.0, 0x1.fffffep-1, 0 },
        { "nextafter", 1, -1.0, -2.0, -0x1.000002p0, 0 },
        { "nextafter", 1, -1.0, 1.0, -0x1.fffffep-1, 0 },
        { "nextafter", 4, FLT_MAX, INFINITY, INFINITY, FE_OVERFLOW },
        { "nextafter", 4, -FLT_MAX, -INFINITY, -INFINITY, FE_OVERFLOW },
        { "nextafter", 5, 0.0, 1.0, 0x1p-149, FE_UNDERFLOW },
        { "nextafter", 5, -0.0, -1.0, -0x1p-149, FE_UNDERFLOW },
        { "nextafter", 5, FLT_MIN, 0.0, 0x1.fffffcp-127, FE_UNDERFLOW },
        { "nextafter", 5, 0x1p-149, 0.0, 0.0, FE_UNDERFLOW },
        { "nexttoward", 1, 1.0, 2.0, 0x1.000002p0, 0 },
        { "nexttoward", 1, -1.0, 1.0, -0x1.fffffep-1, 0 },
        { "nexttoward", 1, INFINITY, 0.0, FLT_MAX, 0 },
        { "nexttoward", 2, 0.0, -0.0, -0.0, 0 },
        { "nexttoward", 2, 2.0, 2.0, 2.0, 0 },
        { "nexttoward", 3, NAN, 1.0, NAN, 0 },
        { "nexttoward", 3, 1.0, NAN, NAN, 0 },
        { "nexttoward", 4, FLT_MAX, INFINITY, INFINITY, FE_OVERFLOW },
        { "nexttoward", 4, -FLT_MAX, -INFINITY, -INFINITY, FE_OVERFLOW },
        { "nexttoward", 5, 0.0, 1.0, 0x1p-149, FE_UNDERFLOW },
        { "nexttoward", 5, 0x1p-149, 0.0, 0.0, FE_UNDERFLOW },
        { "scalbln", 1, 1.0, 10.0, 1024.0, 0 },
        { "scalbln", 1, 0x1p-100, 200.0, 0x1p100, 0 },
        { "scalbln", 1, -1.0, -149.0, -0x1p-149, 0 },
        { "scalbln", 1, 1.0, -0x1p63, 0.0, FE_UNDERFLOW },
        { "scalbln", 2, -0.0, 5.0, -0.0, 0 },
        { "scalbln", 3, -INFINITY, -5.0, -INFINITY, 0 },
        { "scalbln", 4, NAN, 3.0, NAN, 0 },
        { "scalbln", 5, 1.0, 200.0, INFINITY, FE_OVERFLOW },
        { "scalbln", 5, -1.0, 0x1p62, -INFINITY, FE_OVERFLOW },
        { "fdim", 1, 5.0, 3.0, 2.0, 0 },
        { "fdim", 1, INFINITY, 1.0, INFINITY, 0 },
        { "fdim", 2, 3.0, 5.0, 0.0, 0 },
        { "fdim", 2, -0.0, 0.0, 0.0, 0 },
        { "fdim", 2, -INFINITY, 1.0, 0.0, 0 },
        { "fdim", 3, NAN, 1.0, NAN, 0 },
        { "fdim", 3, 1.0, NAN, NAN, 0 },
        { "fmax", 1, 3.0, 2.0, 3.0, 0 },
        { "fmax", 2, -2.0, INFINITY, INFINITY, 0 },
        { "fmax", 3, -2.0, -2.0, -2.0, 0 },
        { "fmax", 4, -0.0, 0.0, 0.0, 0 },
        { "fmax", 4, 0.0, -0.0, 0.0, 0 },
        { "fmax", 5, NAN, -1.0, -1.0, 0 },
        { "fmax", 6, -1.0, NAN, -1.0, 0 },
        { "fmax", 7, NAN, NAN, NAN, 0 },
        { "fmin", 1, 2.0, 3.0, 2.0, 0 },
        { "fmin", 2, INFINITY, -2.0, -2.0, 0 },
        { "fmin", 3, 5.0, 5.0, 5.0, 0 },
        { "fmin", 4, -0.0, 0.0, -0.0, 0 },
        { "fmin", 4, 0.0, -0.0, -0.0, 0 },
        { "fmin", 5, NAN, 1.0, 1.0, 0 },
        { "fmin", 6, 1.0, NAN, 1.0, 0 },
        { "fmin", 7, NAN, NAN, NAN, 0 },
        { "fdim", 4, FLT_MAX, -FLT_MAX, INFINITY, FE_OVERFLOW }
    };

    check_binary(binary_double,
                 sizeof(binary_double) / sizeof(binary_double[0]), FALSE);
    check_binary(binary_float,
                 sizeof(binary_float) / sizeof(binary_float[0]), TRUE);
}

/* rint() of x in a rounding direction, and the result. */
typedef struct {
    int32_t mode;
    double x;
    double result;
} rint_case_t;

/*
 * rint() and rintf() in the four rounding directions (HLR 01): the integral
 * value in the current direction, and the inexact exception raised.
 */
static void test_rint(void)
{
    static const rint_case_t cases[] = {
        { FE_TONEAREST, 2.5, 2.0 }, { FE_UPWARD, 2.5, 3.0 },
        { FE_DOWNWARD, 2.5, 2.0 }, { FE_TOWARDZERO, 2.5, 2.0 },
        { FE_TONEAREST, -2.5, -2.0 }, { FE_UPWARD, -2.5, -2.0 },
        { FE_DOWNWARD, -2.5, -3.0 }, { FE_TOWARDZERO, -2.5, -2.0 },
        { FE_UPWARD, -0.5, -0.0 }, { FE_DOWNWARD, 0.5, 0.0 }
    };
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const rint_case_t *c = &cases[i];
        double got;
        float got_f;
        int32_t inexact;
        int32_t inexact_f;

        (void) fesetround(c->mode);
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = rint(c->x);
        inexact = fetestexcept(FE_INEXACT);
        (void) feclearexcept(FE_ALL_EXCEPT);
        got_f = rintf((float) c->x);
        inexact_f = fetestexcept(FE_INEXACT);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) fesetround(FE_TONEAREST);
        (void) snprintf(what, sizeof(what), "rint(%g) in direction %#x",
                        c->x, (unsigned int) c->mode);
        check_hlr("RINT_RINT", 1, what,
                  (same_double(got, c->result) && (inexact != 0)) ?
                  TRUE : FALSE);
        (void) snprintf(what, sizeof(what), "rintf(%g) in direction %#x",
                        c->x, (unsigned int) c->mode);
        check_hlr("RINTF_RINTF", 1, what,
                  (same_double((double) got_f, c->result) &&
                   (inexact_f != 0)) ? TRUE : FALSE);
    }
}

/*
 * The results that must not depend on the rounding direction: a zero
 * remainder has the sign of x in the downward direction too (HLR 01 of
 * remainder() and remainderf()), and an overflow of nextafter() is an
 * infinity in the direction toward zero too (HLR 04).
 */
static void test_directed(void)
{
    double got;
    float got_f;
    int32_t raised;
    int32_t raised_f;

    (void) fesetround(FE_DOWNWARD);
    got = remainder(6.0, 3.0);
    got_f = remainderf(6.0F, 3.0F);
    (void) fesetround(FE_TONEAREST);
    check_hlr("REMAINDER_REMAINDER", 1, "remainder(6, 3) downward is +0",
              same_double(got, 0.0));
    check_hlr("REMAINDERF_REMAINDERF", 1, "remainderf(6, 3) downward is +0",
              same_double((double) got_f, 0.0));
    (void) fesetround(FE_TOWARDZERO);
    (void) feclearexcept(FE_ALL_EXCEPT);
    got = nextafter(DBL_MAX, INFINITY);
    raised = fetestexcept(BINARY_EXCEPTIONS);
    (void) feclearexcept(FE_ALL_EXCEPT);
    got_f = nextafterf(FLT_MAX, INFINITY);
    raised_f = fetestexcept(BINARY_EXCEPTIONS);
    (void) feclearexcept(FE_ALL_EXCEPT);
    (void) fesetround(FE_TONEAREST);
    check_hlr("NEXTAFTER_NEXTAFTER", 4, "nextafter(DBL_MAX, inf) toward 0",
              (same_double(got, INFINITY) && (raised == FE_OVERFLOW)) ?
              TRUE : FALSE);
    check_hlr("NEXTAFTERF_NEXTAFTERF", 4, "nextafterf(FLT_MAX, inf) toward 0",
              (same_double((double) got_f, INFINITY) &&
               (raised_f == FE_OVERFLOW)) ? TRUE : FALSE);
}

/*
 * The rounding functions at a signaling NaN (HLR 04 of ceil(), floor(),
 * rint(), round(), trunc() and their float versions): a NaN, and the
 * invalid exception raised. The NaNs are read from volatile objects of
 * each type, so that no conversion quiets them before the call.
 */
static void test_signaling(void)
{
    static const char *const names[] = {
        "ceil", "floor", "rint", "round", "trunc"
    };
    static const char *const ids[] = {
        "CEIL_CEIL", "FLOOR_FLOOR", "RINT_RINT", "ROUND_ROUND", "TRUNC_TRUNC"
    };
    static const char *const fids[] = {
        "CEILF_CEILF", "FLOORF_FLOORF", "RINTF_RINTF", "ROUNDF_ROUNDF",
        "TRUNCF_TRUNCF"
    };
    static const double_fn_t fns[] = { ceil, floor, rint, round, trunc };
    static const float_fn_t ffns[] = { ceilf, floorf, rintf, roundf, truncf };
    volatile double snan = __builtin_nans("");
    volatile float snanf = __builtin_nansf("");
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(fns) / sizeof(fns[0])); i++) {
        double got;
        float got_f;
        int32_t raised;
        int32_t raised_f;

        (void) feclearexcept(FE_ALL_EXCEPT);
        got = fns[i](snan);
        raised = fetestexcept(CHECKED_EXCEPTIONS);
        (void) feclearexcept(FE_ALL_EXCEPT);
        got_f = ffns[i](snanf);
        raised_f = fetestexcept(CHECKED_EXCEPTIONS);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(signaling NaN)", names[i]);
        check_hlr(ids[i], 4, what,
                  ((isnan(got) != 0) && (raised == FE_INVALID)) ?
                  TRUE : FALSE);
        (void) snprintf(what, sizeof(what), "%sf(signaling NaN)", names[i]);
        check_hlr(fids[i], 4, what,
                  ((isnan(got_f) != 0) && (raised_f == FE_INVALID)) ?
                  TRUE : FALSE);
    }
}

/*
 * An overflow of a function of two arguments: its identifiers, its
 * functions, its HLR, the arguments in double and in float, and the
 * infinity that both return.
 */
typedef struct {
    const char *id;
    const char *fid;
    double_fn2_t d2;
    float_fn2_t f2;
    int32_t hlr;
    double y;
    double x;
    float yf;
    float xf;
    double result;
} overflow_t;

/*
 * The overflows of hypot() and pow() and their float versions, which need
 * other arguments in each type: the infinity returned and FE_OVERFLOW.
 */
static void test_overflow(void)
{
    static const overflow_t cases[] = {
        { "HYPOT_HYPOT", "HYPOTF_HYPOTF", hypot, hypotf, 4, DBL_MAX, DBL_MAX,
          FLT_MAX, FLT_MAX, INFINITY },
        { "POW_POW", "POWF_POWF", pow, powf, 20, 10.0, 400.0, 10.0F, 50.0F,
          INFINITY },
        { "POW_POW", "POWF_POWF", pow, powf, 20, -10.0, 401.0, -10.0F, 51.0F,
          -INFINITY },
        { "POW_POW", "POWF_POWF", pow, powf, 20, 1.5, 1e10, 1.5F, 1e10F,
          INFINITY },
        { "POW_POW", "POWF_POWF", pow, powf, 20, 1.5, 1e20, 1.5F, 1e20F,
          INFINITY },
        { "POW_POW", "POWF_POWF", pow, powf, 20, 0.5, -1e20, 0.5F, -1e20F,
          INFINITY }
    };
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const overflow_t *c = &cases[i];
        double got;
        float got_f;
        int32_t raised;

        (void) feclearexcept(FE_ALL_EXCEPT);
        got = c->d2(c->y, c->x);
        raised = fetestexcept(BINARY_EXCEPTIONS);
        (void) snprintf(what, sizeof(what), "overflow at (%g, %g)", c->y,
                        c->x);
        check_hlr(c->id, c->hlr, what,
                  (same_double(got, c->result) && (raised == FE_OVERFLOW)) ?
                  TRUE : FALSE);
        (void) feclearexcept(FE_ALL_EXCEPT);
        got_f = c->f2(c->yf, c->xf);
        raised = fetestexcept(BINARY_EXCEPTIONS);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "overflow at (%g, %g)",
                        (double) c->yf, (double) c->xf);
        check_hlr(c->fid, c->hlr, what,
                  (same_double((double) got_f, c->result) &&
                   (raised == FE_OVERFLOW)) ? TRUE : FALSE);
    }
}

/* An argument of lgamma() and the sign that it stores in signgam. */
typedef struct {
    double x;
    int32_t sign;
} sign_case_t;

/*
 * tgamma() at the negative arguments of refs.c: within the bound of its HLR
 * 02.
 */
static void test_tgamma_negative(void)
{
    char what[NAME_SIZE];
    double worst = 0.0;
    size_t at = 0U;
    size_t k;

    for (k = 0U; k < (size_t) REF_COUNT; k++) {
        const ref_double_t *r = &ref_tgamma_neg[k];
        const double hi = double_of(r->hi);
        const double got = tgamma(double_of(r->y));
        double err = magnitude((got - hi) - double_of(r->lo)) /
            ulp_double(hi);

        if ((isnan(got) != 0) || (isinf(got) != 0)) {
            err = BAD_ERROR;
        }
        if (err > worst) {
            worst = err;
            at = k;
        }
    }
    if (worst > TGAMMA_NEG_ULP) {
        (void) printf("worst tgamma(%a): %g ulp\n",
                      double_of(ref_tgamma_neg[at].y), worst);
    }
    (void) snprintf(what, sizeof(what), "tgamma() within %g ulp at %d "
                    "negative arguments", TGAMMA_NEG_ULP, REF_COUNT);
    check_hlr("TGAMMA_TGAMMA", TGAMMA_HLR_NEGATIVE, what,
              (worst <= TGAMMA_NEG_ULP) ? TRUE : FALSE);
}

/*
 * The checks of lgamma() and lgammaf() that the table of the special cases
 * can't make: the error at the negative arguments of refs.c relative to the
 * terms that cancel (HLR 09 of lgamma()), the overflow, whose arguments
 * differ in double and in float (HLR 06), and the sign that they store in
 * signgam (HLRs 07 and 08).
 */
static void test_lgamma(void)
{
    static const sign_case_t signs[] = {
        { 0.5, 1 }, { 3.0, 1 }, { 0.0, 1 }, { -0.0, -1 }, { INFINITY, 1 },
        { -INFINITY, 1 }, { NAN, 1 }, { -1.0, 1 }, { -1.0e30, 1 },
        { -0.5, -1 }, { -1.5, 1 }, { -2.5, -1 }, { -1.0e-30, -1 }
    };
    char what[NAME_SIZE];
    double worst = 0.0;
    size_t at = 0U;
    size_t k;
    double got;
    float got_f;
    int32_t raised;

    for (k = 0U; k < (size_t) REF_COUNT; k++) {
        const ref_double_t *r = &ref_lgamma_neg[k];
        double err;

        got = lgamma(double_of(r->y));
        err = magnitude((got - double_of(r->hi)) - double_of(r->lo)) /
            ulp_double(double_of(r->x));
        if ((isnan(got) != 0) || (isinf(got) != 0)) {
            err = BAD_ERROR;
        }
        if (err > worst) {
            worst = err;
            at = k;
        }
    }
    if (worst > LGAMMA_NEG_ULP) {
        (void) printf("worst lgamma(%a): %g ulp\n",
                      double_of(ref_lgamma_neg[at].y), worst);
    }
    (void) snprintf(what, sizeof(what), "lgamma() within %g ulp of the "
                    "terms at %d negative arguments", LGAMMA_NEG_ULP,
                    REF_COUNT);
    check_hlr("LGAMMA_LGAMMA", LGAMMA_HLR_NEGATIVE, what,
              (worst <= LGAMMA_NEG_ULP) ? TRUE : FALSE);

    (void) feclearexcept(FE_ALL_EXCEPT);
    got = lgamma(LGAMMA_OVERFLOW);
    raised = fetestexcept(CHECKED_EXCEPTIONS);
    (void) feclearexcept(FE_ALL_EXCEPT);
    (void) snprintf(what, sizeof(what), "lgamma() overflows at %g",
                    LGAMMA_OVERFLOW);
    check_hlr("LGAMMA_LGAMMA", LGAMMA_HLR_OVERFLOW, what,
              (same_double(got, INFINITY) && (raised == FE_OVERFLOW)) ?
              TRUE : FALSE);
    got_f = lgammaf(LGAMMAF_OVERFLOW);
    raised = fetestexcept(CHECKED_EXCEPTIONS);
    (void) feclearexcept(FE_ALL_EXCEPT);
    (void) snprintf(what, sizeof(what), "lgammaf() overflows at %g",
                    (double) LGAMMAF_OVERFLOW);
    check_hlr("LGAMMAF_LGAMMAF", LGAMMA_HLR_OVERFLOW, what,
              (same_double((double) got_f, INFINITY) &&
               (raised == FE_OVERFLOW)) ? TRUE : FALSE);

    for (k = 0U; k < (sizeof(signs) / sizeof(signs[0])); k++) {
        const sign_case_t *c = &signs[k];
        const int32_t hlr = (c->sign > 0) ? LGAMMA_HLR_PLUS :
            LGAMMA_HLR_MINUS;

        signgam = 0;
        (void) lgamma(c->x);
        (void) snprintf(what, sizeof(what), "signgam of lgamma(%g)", c->x);
        check_hlr("LGAMMA_LGAMMA", hlr, what,
                  ((int32_t) signgam == c->sign) ? TRUE : FALSE);
        signgam = 0;
        (void) lgammaf((float) c->x);
        (void) snprintf(what, sizeof(what), "signgam of lgammaf(%g)", c->x);
        check_hlr("LGAMMAF_LGAMMAF", hlr, what,
                  ((int32_t) signgam == c->sign) ? TRUE : FALSE);
    }
    (void) feclearexcept(FE_ALL_EXCEPT);
}

/* The Bessel functions: of one argument (f) or of an order and one (fn). */
typedef double (*double_int_fn_t)(int, double);

typedef struct {
    const char *name;
    const char *id;
    double_fn_t f;
    double_int_fn_t fn;
} bessel_fn_t;

static const bessel_fn_t bessel_fn[] = {
    { "j0", "J0_J0", j0, NULL }, { "j1", "J1_J1", j1, NULL },
    { "jn", "JN_JN", NULL, jn }, { "y0", "J0_Y0", y0, NULL },
    { "y1", "J1_Y1", y1, NULL }, { "yn", "JN_YN", NULL, yn }
};

/* Calls the Bessel function fn with the order n and the argument x. */
static double call_bessel(int32_t fn, int32_t n, double x)
{
    const bessel_fn_t *b = &bessel_fn[fn];

    return (b->f != NULL) ? b->f(x) : b->fn((int) n, x);
}

/*
 * The accuracy HLRs of the Bessel functions: the error of each result at
 * the arguments of ref_bessel[], in ulp of its scale, is within the bound
 * of its HLR. One check per function and HLR, preceded by the worst
 * argument if it fails.
 */
static void test_bessel(void)
{
    char what[NAME_SIZE];
    size_t k = 0U;

    while (k < (size_t) REF_BESSEL_COUNT) {
        const ref_bessel_t *first = &ref_bessel[k];
        const bessel_fn_t *b = &bessel_fn[first->fn];
        double worst = 0.0;     /* The largest error divided by its bound. */
        size_t at = k;
        int32_t count = 0;

        while ((k < (size_t) REF_BESSEL_COUNT) &&
               (ref_bessel[k].fn == first->fn) &&
               (ref_bessel[k].hlr == first->hlr)) {
            const ref_bessel_t *r = &ref_bessel[k];
            const double got = call_bessel(r->fn, r->n, double_of(r->x));
            double err = magnitude((got - double_of(r->hi)) -
                                   double_of(r->lo)) /
                (ulp_double(double_of(r->scale)) * (double) r->bound);

            if ((isnan(got) != 0) || (isinf(got) != 0)) {
                err = BAD_ERROR;
            }
            if (err > worst) {
                worst = err;
                at = k;
            }
            count++;
            k++;
        }
        if (worst > 1.0) {
            (void) printf("worst %s(%d, %a): %g times the bound of %d ulp\n",
                          b->name, (int) ref_bessel[at].n,
                          double_of(ref_bessel[at].x), worst,
                          (int) ref_bessel[at].bound);
        }
        (void) snprintf(what, sizeof(what), "%s() within its bound at %d "
                        "arguments", b->name, (int) count);
        check_hlr(b->id, first->hlr, what, (worst <= 1.0) ? TRUE : FALSE);
    }
}

/*
 * A special case of a Bessel function: the function (its place in
 * bessel_fn[]), its HLR, the order (that of the name for j0(), j1(), y0()
 * and y1()), the argument, the result (a number or a NaN) and the
 * exceptions of CHECKED_EXCEPTIONS that it raises.
 */
typedef struct {
    int32_t fn;
    int32_t hlr;
    int32_t n;
    double x;
    int32_t result;
    double value;
    int32_t raised;
} bessel_special_t;

/*
 * The special values, poles, domain errors and overflows of the Bessel
 * functions, and the result of yn() whose magnitude is between half the
 * largest finite double and the largest finite double.
 */
static void test_bessel_specials(void)
{
    static const bessel_special_t cases[] = {
        { BESSEL_J0, 3, 0, 0.0, RESULT_NUMBER, 1.0, 0 },
        { BESSEL_J0, 3, 0, -0.0, RESULT_NUMBER, 1.0, 0 },
        { BESSEL_J0, 4, 0, INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_J0, 4, 0, -INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_J0, 5, 0, NAN, RESULT_NAN, 0.0, 0 },
        { BESSEL_J1, 3, 1, 0.0, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_J1, 3, 1, -0.0, RESULT_NUMBER, -0.0, 0 },
        { BESSEL_J1, 4, 1, INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_J1, 5, 1, -INFINITY, RESULT_NUMBER, -0.0, 0 },
        { BESSEL_J1, 6, 1, NAN, RESULT_NAN, 0.0, 0 },
        { BESSEL_Y0, 3, 0, 0.0, RESULT_NUMBER, -HUGE_VAL, FE_DIVBYZERO },
        { BESSEL_Y0, 3, 0, -0.0, RESULT_NUMBER, -HUGE_VAL, FE_DIVBYZERO },
        { BESSEL_Y0, 4, 0, -1.0, RESULT_NAN, 0.0, FE_INVALID },
        { BESSEL_Y0, 4, 0, -INFINITY, RESULT_NAN, 0.0, FE_INVALID },
        { BESSEL_Y0, 5, 0, INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_Y0, 6, 0, NAN, RESULT_NAN, 0.0, 0 },
        { BESSEL_Y1, 3, 1, 0.0, RESULT_NUMBER, -HUGE_VAL, FE_DIVBYZERO },
        { BESSEL_Y1, 3, 1, -0.0, RESULT_NUMBER, -HUGE_VAL, FE_DIVBYZERO },
        { BESSEL_Y1, 4, 1, -1.0, RESULT_NAN, 0.0, FE_INVALID },
        { BESSEL_Y1, 4, 1, -INFINITY, RESULT_NAN, 0.0, FE_INVALID },
        { BESSEL_Y1, 5, 1, INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_Y1, 6, 1, NAN, RESULT_NAN, 0.0, 0 },
        { BESSEL_Y1, 7, 1, Y1_OVERFLOW, RESULT_NUMBER, -HUGE_VAL,
          FE_OVERFLOW },
        { BESSEL_JN, 5, 0, 0.0, RESULT_NUMBER, 1.0, 0 },
        { BESSEL_JN, 5, 0, -0.0, RESULT_NUMBER, 1.0, 0 },
        { BESSEL_JN, 6, 2, -0.0, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 6, -4, 0.0, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 6, INT_MIN, 0.0, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 7, 3, -0.0, RESULT_NUMBER, -0.0, 0 },
        { BESSEL_JN, 7, 1, 0.0, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 8, -3, 0.0, RESULT_NUMBER, -0.0, 0 },
        { BESSEL_JN, 8, -1, -0.0, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 9, 5, INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 9, -5, INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 10, 3, -INFINITY, RESULT_NUMBER, -0.0, 0 },
        { BESSEL_JN, 10, 1, -INFINITY, RESULT_NUMBER, -0.0, 0 },
        { BESSEL_JN, 11, 2, -INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 11, -3, -INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 11, 0, -INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 11, INT_MIN, -INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_JN, 12, 4, NAN, RESULT_NAN, 0.0, 0 },
        { BESSEL_YN, 5, 0, 0.0, RESULT_NUMBER, -HUGE_VAL, FE_DIVBYZERO },
        { BESSEL_YN, 5, 2, -0.0, RESULT_NUMBER, -HUGE_VAL, FE_DIVBYZERO },
        { BESSEL_YN, 5, -2, 0.0, RESULT_NUMBER, -HUGE_VAL, FE_DIVBYZERO },
        { BESSEL_YN, 5, INT_MIN, 0.0, RESULT_NUMBER, -HUGE_VAL,
          FE_DIVBYZERO },
        { BESSEL_YN, 6, -3, 0.0, RESULT_NUMBER, HUGE_VAL, FE_DIVBYZERO },
        { BESSEL_YN, 6, -1, -0.0, RESULT_NUMBER, HUGE_VAL, FE_DIVBYZERO },
        { BESSEL_YN, 7, 3, -1.0, RESULT_NAN, 0.0, FE_INVALID },
        { BESSEL_YN, 7, -1, -INFINITY, RESULT_NAN, 0.0, FE_INVALID },
        { BESSEL_YN, 8, 2, INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_YN, 8, -1, INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_YN, 8, INT_MIN, INFINITY, RESULT_NUMBER, 0.0, 0 },
        { BESSEL_YN, 9, 5, NAN, RESULT_NAN, 0.0, 0 },
        { BESSEL_YN, 10, 2, YN_OVERFLOW, RESULT_NUMBER, -HUGE_VAL,
          FE_OVERFLOW },
        { BESSEL_YN, 10, 1, Y1_OVERFLOW, RESULT_NUMBER, -HUGE_VAL,
          FE_OVERFLOW },
        { BESSEL_YN, 11, -3, YN_OVERFLOW, RESULT_NUMBER, HUGE_VAL,
          FE_OVERFLOW },
        { BESSEL_YN, 11, -1, Y1_OVERFLOW, RESULT_NUMBER, HUGE_VAL,
          FE_OVERFLOW }
    };
    char what[NAME_SIZE];
    size_t i;
    double got;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const bessel_special_t *c = &cases[i];
        const double want = (c->result == RESULT_NAN) ? NAN : c->value;
        int32_t raised;

        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_bessel(c->fn, c->n, c->x);
        raised = fetestexcept(CHECKED_EXCEPTIONS);
        (void) snprintf(what, sizeof(what), "%s(%d, %g)",
                        bessel_fn[c->fn].name, (int) c->n, c->x);
        check_hlr(bessel_fn[c->fn].id, c->hlr, what,
                  (same_double(got, want) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
    (void) feclearexcept(FE_ALL_EXCEPT);
    got = yn(YN_BAND_ORDER, YN_BAND_X);
    (void) feclearexcept(FE_ALL_EXCEPT);
    (void) snprintf(what, sizeof(what), "yn(%d, %a) below half of -DBL_MAX",
                    YN_BAND_ORDER, YN_BAND_X);
    check_hlr("JN_YN", YN_HLR_BAND, what,
              (got <= -(DBL_MAX / 2.0)) ? TRUE : FALSE);
}

/*
 * A case of nearbyint() and nearbyintf(): the rounding direction, the
 * argument, the result and the HLR that it checks.
 */
typedef struct {
    int32_t mode;
    double x;
    double result;
    int32_t hlr;
} nearby_case_t;

/*
 * nearbyint() and nearbyintf(): the integral value in the rounding
 * direction, with the flag of FE_INEXACT left as it was (clear, then set)
 * and no other exception raised, and the invalid exception for a
 * signaling NaN.
 */
static void test_nearbyint(void)
{
    static const nearby_case_t cases[] = {
        { FE_TONEAREST, 2.5, 2.0, 1 }, { FE_UPWARD, 2.5, 3.0, 1 },
        { FE_DOWNWARD, -2.5, -3.0, 1 }, { FE_TOWARDZERO, -2.75, -2.0, 1 },
        { FE_UPWARD, -0.5, -0.0, 1 }, { FE_TONEAREST, 3.0, 3.0, 2 },
        { FE_TONEAREST, -0.0, -0.0, 2 }, { FE_UPWARD, INFINITY, INFINITY, 2 },
        { FE_DOWNWARD, -INFINITY, -INFINITY, 2 }, { FE_TONEAREST, NAN, NAN, 3 }
    };
    static const int32_t before[] = { 0, FE_INEXACT };
    volatile double snan = __builtin_nans("");
    volatile float snanf = __builtin_nansf("");
    char what[NAME_SIZE];
    size_t i;
    size_t k;
    double got;
    float got_f;
    int32_t raised;
    int32_t raised_f;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const nearby_case_t *c = &cases[i];

        for (k = 0U; k < (sizeof(before) / sizeof(before[0])); k++) {
            (void) fesetround(c->mode);
            (void) feclearexcept(FE_ALL_EXCEPT);
            (void) feraiseexcept(before[k]);
            got = nearbyint(c->x);
            raised = fetestexcept(CHECKED_EXCEPTIONS | FE_INEXACT);
            (void) feclearexcept(FE_ALL_EXCEPT);
            (void) feraiseexcept(before[k]);
            got_f = nearbyintf((float) c->x);
            raised_f = fetestexcept(CHECKED_EXCEPTIONS | FE_INEXACT);
            (void) feclearexcept(FE_ALL_EXCEPT);
            (void) fesetround(FE_TONEAREST);
            (void) snprintf(what, sizeof(what), "nearbyint(%g) in direction "
                            "%#x, inexact flag %#x", c->x,
                            (unsigned int) c->mode, (unsigned int) before[k]);
            check_hlr("NEARBYINT_NEARBYINT", c->hlr, what,
                      (same_double(got, c->result) &&
                       (raised == before[k])) ? TRUE : FALSE);
            (void) snprintf(what, sizeof(what), "nearbyintf(%g) in direction "
                            "%#x, inexact flag %#x", c->x,
                            (unsigned int) c->mode, (unsigned int) before[k]);
            check_hlr("NEARBYINTF_NEARBYINTF", c->hlr, what,
                      (same_double((double) got_f, c->result) &&
                       (raised_f == before[k])) ? TRUE : FALSE);
        }
    }
    (void) feclearexcept(FE_ALL_EXCEPT);
    got = nearbyint(snan);
    raised = fetestexcept(CHECKED_EXCEPTIONS | FE_INEXACT);
    (void) feclearexcept(FE_ALL_EXCEPT);
    got_f = nearbyintf(snanf);
    raised_f = fetestexcept(CHECKED_EXCEPTIONS | FE_INEXACT);
    (void) feclearexcept(FE_ALL_EXCEPT);
    check_hlr("NEARBYINT_NEARBYINT", 4, "nearbyint(signaling NaN)",
              ((isnan(got) != 0) && (raised == FE_INVALID)) ? TRUE : FALSE);
    check_hlr("NEARBYINTF_NEARBYINTF", 4, "nearbyintf(signaling NaN)",
              ((isnan(got_f) != 0) && (raised_f == FE_INVALID)) ?
              TRUE : FALSE);
}

/* A conversion to a 64-bit integer that test_conversions() checks. */
typedef struct {
    const char *name;
    const char *id;
} conversion_t;

/* Calls the conversion of conversions[] at place fn with x. */
static int64_t call_conversion(int32_t fn, double x)
{
    int64_t result;

    switch (fn) {
    case CONV_LRINT:
        result = (int64_t) lrint(x);
        break;
    case CONV_LLRINT:
        result = (int64_t) llrint(x);
        break;
    case CONV_LRINTF:
        result = (int64_t) lrintf((float) x);
        break;
    case CONV_LLRINTF:
        result = (int64_t) llrintf((float) x);
        break;
    case CONV_LROUND:
        result = (int64_t) lround(x);
        break;
    case CONV_LLROUND:
        result = (int64_t) llround(x);
        break;
    case CONV_LROUNDF:
        result = (int64_t) lroundf((float) x);
        break;
    default:    /* llroundf() */
        result = (int64_t) llroundf((float) x);
        break;
    }
    return result;
}

/*
 * A case of the conversions of one kind (away TRUE: lround() and the
 * like, FALSE: lrint() and the like), each argument a float as well: the
 * rounding direction, the argument, the result, the exceptions raised of
 * CHECKED_EXCEPTIONS and FE_INEXACT (FE_INEXACT not checked for lround()
 * and the like, whose HLRs leave it open) and the HLR that it checks.
 */
typedef struct {
    pok_bool_t away;
    int32_t mode;
    double x;
    int64_t result;
    int32_t raised;
    int32_t hlr;
} conversion_case_t;

/*
 * lrint(), llrint(), lround(), llround() and their float versions: the
 * integral value in range, with the inexact exception for lrint() and
 * llrint() if it differs from the argument, and INT64_MIN with the invalid
 * exception for a NaN, an infinity or a value out of range.
 */
static void test_conversions(void)
{
    static const conversion_t conversions[] = {
        { "lrint", "LRINT_LRINT" }, { "llrint", "LLRINT_LLRINT" },
        { "lrintf", "LRINTF_LRINTF" }, { "llrintf", "LLRINTF_LLRINTF" },
        { "lround", "LROUND_LROUND" }, { "llround", "LLROUND_LLROUND" },
        { "lroundf", "LROUNDF_LROUNDF" }, { "llroundf", "LLROUNDF_LLROUNDF" }
    };
    static const conversion_case_t cases[] = {
        { FALSE, FE_TONEAREST, 2.5, 2, FE_INEXACT, 2 },
        { FALSE, FE_UPWARD, 2.5, 3, FE_INEXACT, 2 },
        { FALSE, FE_DOWNWARD, -2.5, -3, FE_INEXACT, 2 },
        { FALSE, FE_TOWARDZERO, -2.75, -2, FE_INEXACT, 2 },
        { FALSE, FE_TONEAREST, 7.0, 7, 0, 1 },
        { FALSE, FE_TONEAREST, -0x1p63, INT64_MIN, 0, 1 },
        { FALSE, FE_UPWARD, 0x1.fffffep62, 0x7fffff8000000000, 0, 1 },
        { FALSE, FE_TONEAREST, 0x1p63, INT64_MIN, FE_INVALID, 3 },
        { FALSE, FE_TONEAREST, -0x1p64, INT64_MIN, FE_INVALID, 3 },
        { FALSE, FE_TONEAREST, INFINITY, INT64_MIN, FE_INVALID, 3 },
        { FALSE, FE_TONEAREST, -INFINITY, INT64_MIN, FE_INVALID, 3 },
        { FALSE, FE_TONEAREST, NAN, INT64_MIN, FE_INVALID, 3 },
        { TRUE, FE_TONEAREST, 2.5, 3, 0, 2 },
        { TRUE, FE_UPWARD, -2.5, -3, 0, 2 },
        { TRUE, FE_DOWNWARD, 0.25, 0, 0, 2 },
        { TRUE, FE_TONEAREST, -0.5, -1, 0, 2 },
        { TRUE, FE_TONEAREST, 7.0, 7, 0, 1 },
        { TRUE, FE_TONEAREST, -0x1p63, INT64_MIN, 0, 1 },
        { TRUE, FE_TONEAREST, 0x1.fffffep62, 0x7fffff8000000000, 0, 1 },
        { TRUE, FE_TONEAREST, 0x1p63, INT64_MIN, FE_INVALID, 3 },
        { TRUE, FE_TONEAREST, -INFINITY, INT64_MIN, FE_INVALID, 3 },
        { TRUE, FE_TONEAREST, NAN, INT64_MIN, FE_INVALID, 3 }
    };
    char what[NAME_SIZE];
    size_t i;
    int32_t k;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const conversion_case_t *c = &cases[i];
        const int32_t first = c->away ? CONV_FIRST_ROUND : CONV_LRINT;
        const int32_t mask = c->away ? CHECKED_EXCEPTIONS :
            (CHECKED_EXCEPTIONS | FE_INEXACT);

        for (k = first; k < (first + CONV_PER_KIND); k++) {
            int64_t got;
            int32_t raised;

            (void) fesetround(c->mode);
            (void) feclearexcept(FE_ALL_EXCEPT);
            got = call_conversion(k, c->x);
            raised = fetestexcept(mask);
            (void) feclearexcept(FE_ALL_EXCEPT);
            (void) fesetround(FE_TONEAREST);
            (void) snprintf(what, sizeof(what), "%s(%g) in direction %#x",
                            conversions[k].name, c->x,
                            (unsigned int) c->mode);
            check_hlr(conversions[k].id, c->hlr, what,
                      ((got == c->result) && (raised == c->raised)) ?
                      TRUE : FALSE);
        }
    }
}

/*
 * A case of remquo() and remquof() (each value a float as well): the HLR
 * that it checks, the arguments, the remainder, the integer that it stores
 * at quo (REMQUO_UNWRITTEN if it leaves it as it was) and the exceptions
 * raised of BINARY_EXCEPTIONS.
 */
typedef struct {
    int32_t hlr;
    double x;
    double y;
    double result;
    int32_t quo;
    int32_t raised;
} remquo_case_t;

/* Checks the cases of remquo() (in_float FALSE) or of remquof(). */
static void check_remquo(const remquo_case_t *cases, size_t count,
                         pok_bool_t in_float)
{
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < count; i++) {
        const remquo_case_t *c = &cases[i];
        int quo = REMQUO_UNWRITTEN;
        double got;
        int32_t raised;

        (void) feclearexcept(FE_ALL_EXCEPT);
        if (in_float == TRUE) {
            got = (double) remquof((float) c->x, (float) c->y, &quo);
        } else {
            got = remquo(c->x, c->y, &quo);
        }
        raised = fetestexcept(BINARY_EXCEPTIONS);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(%a, %a)",
                        (in_float == TRUE) ? "remquof" : "remquo", c->x,
                        c->y);
        check_hlr((in_float == TRUE) ? "REMQUOF_REMQUOF" : "REMQUO_REMQUO",
                  c->hlr, what,
                  (same_double(got, c->result) && ((int32_t) quo == c->quo) &&
                   (raised == c->raised)) ? TRUE : FALSE);
    }
}

/*
 * remquo() and remquof(): the remainder, the low 31 bits of the quotient
 * with the sign of x/y, a quotient of more than 31 bits, halfway cases,
 * subnormal arguments, and the integer at quo left as it was for an
 * invalid argument or a NaN.
 */
static void test_remquo(void)
{
    static const remquo_case_t remquo_double[] = {
        { 1, 5.5, 2.0, -0.5, 3, 0 },
        { 1, -5.5, 2.0, 0.5, -3, 0 },
        { 1, 5.0, 2.0, 1.0, 2, 0 },
        { 1, 7.0, -2.0, -1.0, -4, 0 },
        { 1, -4.0, 2.0, -0.0, -2, 0 },
        { 1, 6.0, 6.0, 0.0, 1, 0 },
        { 1, -6.0, 6.0, -0.0, -1, 0 },
        { 1, 0x1p1000, 3.0, 1.0, 1431655765, 0 },
        { 1, 0x3p-1074, 0x2p-1074, -0x1p-1074, 2, 0 },
        { 1, 0x5p-1074, 0x2p-1074, 0x1p-1074, 2, 0 },
        { 2, -0.0, 3.0, -0.0, 0, 0 },
        { 3, 5.0, -INFINITY, 5.0, 0, 0 },
        { 4, INFINITY, 2.0, NAN, REMQUO_UNWRITTEN, FE_INVALID },
        { 4, 5.0, -0.0, NAN, REMQUO_UNWRITTEN, FE_INVALID },
        { 5, NAN, 2.0, NAN, REMQUO_UNWRITTEN, 0 },
        { 5, 2.0, NAN, NAN, REMQUO_UNWRITTEN, 0 }
    };
    static const remquo_case_t remquo_float[] = {
        { 1, 5.5, 2.0, -0.5, 3, 0 },
        { 1, -5.5, 2.0, 0.5, -3, 0 },
        { 1, 5.0, 2.0, 1.0, 2, 0 },
        { 1, 7.0, -2.0, -1.0, -4, 0 },
        { 1, -4.0, 2.0, -0.0, -2, 0 },
        { 1, 6.0, 6.0, 0.0, 1, 0 },
        { 1, -6.0, 6.0, -0.0, -1, 0 },
        { 1, 0x1p100, 3.0, 1.0, 1431655765, 0 },
        { 1, 0x3p-149, 0x2p-149, -0x1p-149, 2, 0 },
        { 1, 0x5p-149, 0x2p-149, 0x1p-149, 2, 0 },
        { 2, -0.0, 3.0, -0.0, 0, 0 },
        { 3, 5.0, -INFINITY, 5.0, 0, 0 },
        { 4, INFINITY, 2.0, NAN, REMQUO_UNWRITTEN, FE_INVALID },
        { 4, 5.0, -0.0, NAN, REMQUO_UNWRITTEN, FE_INVALID },
        { 5, NAN, 2.0, NAN, REMQUO_UNWRITTEN, 0 },
        { 5, 2.0, NAN, NAN, REMQUO_UNWRITTEN, 0 }
    };

    check_remquo(remquo_double,
                 sizeof(remquo_double) / sizeof(remquo_double[0]), FALSE);
    check_remquo(remquo_float,
                 sizeof(remquo_float) / sizeof(remquo_float[0]), TRUE);
}

/*
 * A case of fma() or fmaf(): the HLR that it checks, the rounding
 * direction, the arguments, the result and the exceptions raised of
 * FMA_EXCEPTIONS.
 */
typedef struct {
    int32_t hlr;
    int32_t mode;
    double x;
    double y;
    double z;
    double result;
    int32_t raised;
} fma_case_t;

/* Checks the cases of fma() (in_float FALSE) or of fmaf(). */
static void check_fma(const fma_case_t *cases, size_t count,
                      pok_bool_t in_float)
{
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < count; i++) {
        const fma_case_t *c = &cases[i];
        double got;
        int32_t raised;

        (void) fesetround(c->mode);
        (void) feclearexcept(FE_ALL_EXCEPT);
        if (in_float == TRUE) {
            got = (double) fmaf((float) c->x, (float) c->y, (float) c->z);
        } else {
            got = fma(c->x, c->y, c->z);
        }
        raised = fetestexcept(FMA_EXCEPTIONS);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) fesetround(FE_TONEAREST);
        (void) snprintf(what, sizeof(what),
                        "%s(%a, %a, %a) in direction %#x",
                        (in_float == TRUE) ? "fmaf" : "fma", c->x, c->y, c->z,
                        (unsigned int) c->mode);
        check_hlr((in_float == TRUE) ? "FMAF_FMAF" : "FMA_FMA", c->hlr, what,
                  (same_double(got, c->result) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
}

/*
 * fma() and fmaf(): one rounding of the exact x * y + z (where a rounded
 * product would give another result), in the rounding directions, a product
 * far below z, a product beyond the largest finite number that z brings
 * back, underflow, overflow, the signs of zeros, infinities and NaNs; and
 * fmax() and fmin() at a signaling NaN, the other argument without an
 * exception.
 */
static void test_fma(void)
{
    static const fma_case_t fma_double[] = {
        { 1, FE_TONEAREST, 0x1.0000002p0, 0x1.ffffffcp-1, -1.0,
          -0x1p-54, 0 },
        { 1, FE_TONEAREST, DBL_MAX, 2.0, -DBL_MAX, DBL_MAX, 0 },
        { 2, FE_TONEAREST, 0x1.0000000000001p0, 0x1.0000000000001p0, 1.0,
          0x1.0000000000001p1, FE_INEXACT },
        { 2, FE_UPWARD, 0x1.0000000000001p0, 0x1.0000000000001p0, 1.0,
          0x1.0000000000002p1, FE_INEXACT },
        { 2, FE_DOWNWARD, 0x1.0000000000001p0, 0x1.0000000000001p0, 1.0,
          0x1.0000000000001p1, FE_INEXACT },
        { 2, FE_TONEAREST, 0x1p-100, 0x1p-100, 1.0, 1.0, FE_INEXACT },
        { 2, FE_UPWARD, 0x1p-100, 0x1p-100, 1.0, 0x1.0000000000001p0,
          FE_INEXACT },
        { 2, FE_TOWARDZERO, -0x1p-100, 0x1p-100, 1.0, 0x1.fffffffffffffp-1,
          FE_INEXACT },
        { 2, FE_DOWNWARD, 0x1p-100, -0x1p-100, -1.0, -0x1.0000000000001p0,
          FE_INEXACT },
        { 3, FE_TONEAREST, 0x1p-600, 0x1p-500, 0x1p-1074, 0x1p-1074,
          FE_UNDERFLOW | FE_INEXACT },
        { 4, FE_TONEAREST, DBL_MAX, 2.0, 1.0, INFINITY,
          FE_OVERFLOW | FE_INEXACT },
        { 5, FE_TONEAREST, 2.0, 3.0, -6.0, 0.0, 0 },
        { 5, FE_DOWNWARD, 2.0, 3.0, -6.0, -0.0, 0 },
        { 5, FE_TONEAREST, -0.0, 1.0, -0.0, -0.0, 0 },
        { 5, FE_TONEAREST, 0.0, -1.0, 0.0, 0.0, 0 },
        { 6, FE_TONEAREST, NAN, 1.0, 1.0, NAN, 0 },
        { 6, FE_TONEAREST, 1.0, 1.0, NAN, NAN, 0 },
        { 7, FE_TONEAREST, INFINITY, 0.0, 1.0, NAN, FE_INVALID },
        { 8, FE_TONEAREST, INFINITY, 2.0, -INFINITY, NAN, FE_INVALID },
        { 9, FE_TONEAREST, INFINITY, -2.0, 1.0, -INFINITY, 0 },
        { 9, FE_TONEAREST, 2.0, INFINITY, INFINITY, INFINITY, 0 },
        { 10, FE_TONEAREST, 2.0, 3.0, -INFINITY, -INFINITY, 0 }
    };
    static const fma_case_t fma_float[] = {
        { 1, FE_TONEAREST, 0x1.0008p0, 0x1.fffp-1, -1.0, -0x1p-26, 0 },
        { 1, FE_TONEAREST, FLT_MAX, 2.0, -FLT_MAX, FLT_MAX, 0 },
        { 2, FE_TONEAREST, 0x1.000002p0, 0x1.000002p0, 1.0, 0x1.000002p1,
          FE_INEXACT },
        { 2, FE_UPWARD, 0x1.000002p0, 0x1.000002p0, 1.0, 0x1.000004p1,
          FE_INEXACT },
        { 2, FE_DOWNWARD, 0x1.000002p0, 0x1.000002p0, 1.0, 0x1.000002p1,
          FE_INEXACT },
        { 2, FE_TONEAREST, 0x1p-60, 0x1p-60, 1.0, 1.0, FE_INEXACT },
        { 2, FE_UPWARD, 0x1p-60, 0x1p-60, 1.0, 0x1.000002p0, FE_INEXACT },
        { 2, FE_TOWARDZERO, -0x1p-60, 0x1p-60, 1.0, 0x1.fffffep-1,
          FE_INEXACT },
        { 2, FE_DOWNWARD, 0x1p-60, -0x1p-60, -1.0, -0x1.000002p0,
          FE_INEXACT },
        { 3, FE_TONEAREST, 0x1p-80, 0x1p-80, 0x1p-149, 0x1p-149,
          FE_UNDERFLOW | FE_INEXACT },
        { 4, FE_TONEAREST, FLT_MAX, 2.0, 1.0, INFINITY,
          FE_OVERFLOW | FE_INEXACT },
        { 5, FE_TONEAREST, 2.0, 3.0, -6.0, 0.0, 0 },
        { 5, FE_DOWNWARD, 2.0, 3.0, -6.0, -0.0, 0 },
        { 5, FE_TONEAREST, -0.0, 1.0, -0.0, -0.0, 0 },
        { 5, FE_TONEAREST, 0.0, -1.0, 0.0, 0.0, 0 },
        { 6, FE_TONEAREST, NAN, 1.0, 1.0, NAN, 0 },
        { 6, FE_TONEAREST, 1.0, 1.0, NAN, NAN, 0 },
        { 7, FE_TONEAREST, INFINITY, 0.0, 1.0, NAN, FE_INVALID },
        { 8, FE_TONEAREST, INFINITY, 2.0, -INFINITY, NAN, FE_INVALID },
        { 9, FE_TONEAREST, INFINITY, -2.0, 1.0, -INFINITY, 0 },
        { 9, FE_TONEAREST, 2.0, INFINITY, INFINITY, INFINITY, 0 },
        { 10, FE_TONEAREST, 2.0, 3.0, -INFINITY, -INFINITY, 0 }
    };
    volatile double snan = __builtin_nans("");
    volatile float snanf = __builtin_nansf("");
    double got;
    float got_f;
    int32_t raised;

    check_fma(fma_double, sizeof(fma_double) / sizeof(fma_double[0]),
              FALSE);
    check_fma(fma_float, sizeof(fma_float) / sizeof(fma_float[0]), TRUE);
    (void) feclearexcept(FE_ALL_EXCEPT);
    got = fmax(snan, 2.0);
    raised = fetestexcept(FE_ALL_EXCEPT);
    check_hlr("FMAX_FMAX", 5, "fmax(signaling NaN, 2)",
              ((got == 2.0) && (raised == 0)) ? TRUE : FALSE);
    (void) feclearexcept(FE_ALL_EXCEPT);
    got_f = fminf(-3.0F, snanf);
    raised = fetestexcept(FE_ALL_EXCEPT);
    (void) feclearexcept(FE_ALL_EXCEPT);
    check_hlr("FMINF_FMINF", 6, "fminf(-3, signaling NaN)",
              ((got_f == -3.0F) && (raised == 0)) ? TRUE : FALSE);
}

/*
 * nexttoward() and nexttowardf() toward a long double that no double is:
 * the next number in its direction, and the overflow toward the largest
 * long double; and the bits of the NaNs of nan() and nanf(), whatever the
 * string.
 */
static void test_toward_and_nan(void)
{
    const long double above_one = 1.0L + LDBL_EPSILON;
    double got;
    float got_f;
    int32_t raised;
    int32_t raised_f;

    (void) feclearexcept(FE_ALL_EXCEPT);
    got = nexttoward(1.0, above_one);
    got_f = nexttowardf(1.0F, above_one);
    raised = fetestexcept(BINARY_EXCEPTIONS);
    check_hlr("NEXTTOWARD_NEXTTOWARD", 1, "nexttoward(1, 1 + LDBL_EPSILON)",
              (bits_of(got) == bits_of(0x1.0000000000001p0)) ? TRUE : FALSE);
    check_hlr("NEXTTOWARDF_NEXTTOWARDF", 1,
              "nexttowardf(1, 1 + LDBL_EPSILON)",
              ((bits_of_float(got_f) == bits_of_float(0x1.000002p0F)) &&
               (raised == 0)) ? TRUE : FALSE);
    (void) feclearexcept(FE_ALL_EXCEPT);
    got = nexttoward(DBL_MAX, LDBL_MAX);
    raised = fetestexcept(BINARY_EXCEPTIONS);
    (void) feclearexcept(FE_ALL_EXCEPT);
    got_f = nexttowardf(-FLT_MAX, -LDBL_MAX);
    raised_f = fetestexcept(BINARY_EXCEPTIONS);
    (void) feclearexcept(FE_ALL_EXCEPT);
    check_hlr("NEXTTOWARD_NEXTTOWARD", 4, "nexttoward(DBL_MAX, LDBL_MAX)",
              ((got == INFINITY) && (raised == FE_OVERFLOW)) ? TRUE : FALSE);
    check_hlr("NEXTTOWARDF_NEXTTOWARDF", 4,
              "nexttowardf(-FLT_MAX, -LDBL_MAX)",
              ((got_f == -INFINITY) && (raised_f == FE_OVERFLOW)) ?
              TRUE : FALSE);
    check_hlr("NAN_NAN", 1, "nan(\"\") and nan(\"0x12\")",
              ((bits_of(nan("")) == NAN_BITS) &&
               (bits_of(nan("0x12")) == NAN_BITS)) ? TRUE : FALSE);
    check_hlr("NANF_NANF", 1, "nanf(\"\") and nanf(\"abc\")",
              ((bits_of_float(nanf("")) == NANF_BITS) &&
               (bits_of_float(nanf("abc")) == NANF_BITS)) ? TRUE : FALSE);
}

/*
 * A case of a long double function of S4.5a: the function, its HLR, the
 * rounding direction, the exceptions raised before the call, the
 * arguments (y the second one of copysignl(), nextafterl() and
 * nexttowardl(), n the power of ldexpl(), scalbnl() and scalblnl()), the
 * result (the integer of ilogbl(), lrintl() ... as a long double), the
 * value that it stores (frexpl()'s exponent, modfl()'s integral part, 0
 * for the others), the exceptions checked and those of them raised after
 * the call.
 */
typedef struct {
    const char *name;
    int32_t hlr;
    int32_t direction;
    int32_t before;
    long double x;
    long double y;
    int64_t n;
    long double result;
    long double stored;
    int32_t checked;
    int32_t raised;
} long_case_t;

/* Whether got is want: both NaNs, or equal with the same sign. */
static pok_bool_t same_long(long double got, long double want)
{
    pok_bool_t same;

    if (isnan(want) != 0) {
        same = (isnan(got) != 0) ? TRUE : FALSE;
    } else {
        same = ((got == want) && (signbit(got) == signbit(want))) ?
            TRUE : FALSE;
    }
    return same;
}

/* Calls the function of c, and stores what it stores at stored. */
static long double call_long(const long_case_t *c, long double *stored)
{
    long double result;
    int e = 0;
    long double ip = 0.0L;
    const char *f = c->name;

    *stored = 0.0L;
    if (strcmp(f, "fabsl") == 0) {
        result = fabsl(c->x);
    } else if (strcmp(f, "copysignl") == 0) {
        result = copysignl(c->x, c->y);
    } else if (strcmp(f, "ceill") == 0) {
        result = ceill(c->x);
    } else if (strcmp(f, "floorl") == 0) {
        result = floorl(c->x);
    } else if (strcmp(f, "truncl") == 0) {
        result = truncl(c->x);
    } else if (strcmp(f, "roundl") == 0) {
        result = roundl(c->x);
    } else if (strcmp(f, "rintl") == 0) {
        result = rintl(c->x);
    } else if (strcmp(f, "nearbyintl") == 0) {
        result = nearbyintl(c->x);
    } else if (strcmp(f, "lrintl") == 0) {
        result = (long double) lrintl(c->x);
    } else if (strcmp(f, "llrintl") == 0) {
        result = (long double) llrintl(c->x);
    } else if (strcmp(f, "lroundl") == 0) {
        result = (long double) lroundl(c->x);
    } else if (strcmp(f, "llroundl") == 0) {
        result = (long double) llroundl(c->x);
    } else if (strcmp(f, "modfl") == 0) {
        result = modfl(c->x, &ip);
        *stored = ip;
    } else if (strcmp(f, "frexpl") == 0) {
        result = frexpl(c->x, &e);
        *stored = (long double) e;
    } else if (strcmp(f, "ilogbl") == 0) {
        result = (long double) ilogbl(c->x);
    } else if (strcmp(f, "logbl") == 0) {
        result = logbl(c->x);
    } else if (strcmp(f, "ldexpl") == 0) {
        result = ldexpl(c->x, (int) c->n);
    } else if (strcmp(f, "scalbnl") == 0) {
        result = scalbnl(c->x, (int) c->n);
    } else if (strcmp(f, "scalblnl") == 0) {
        result = scalblnl(c->x, (long) c->n);
    } else if (strcmp(f, "nextafterl") == 0) {
        result = nextafterl(c->x, c->y);
    } else {
        result = nexttowardl(c->x, c->y);
    }
    return result;
}

/*
 * The identifier of the HLRs of the function name: <F>_<F>, or
 * <F>_<arch>_<F> for a function with a file for each long double format
 * (libpok/libm/ld80 and ld128), and <G>_<arch>_<F> for a function in the
 * file of another function G (expm1l() in that of expl(), log10l(), log2l()
 * and log1pl() in that of logl()).
 */
static void long_id(const char *name, char *id, size_t size)
{
    static const char *const split[] = { "ceill", "floorl", "ilogbl",
                                         "logbl", "sqrtl", "cbrtl",
                                         "sinhl", "coshl", "tanhl",
                                         "expl", "exp2l", "logl",
                                         "powl", "tgammal" };
    /* The functions in the file of another (expl.c, logl.c), and its name. */
    static const char *const other[][2] = { { "expm1l", "EXPL" },
                                            { "log10l", "LOGL" },
                                            { "log2l", "LOGL" },
                                            { "log1pl", "LOGL" },
                                            { "erfl", "ERFL" },
                                            { "erfcl", "ERFL" } };
    const char *file = NULL;
    char upper[NAME_SIZE];
    size_t k;
    pok_bool_t is_split = FALSE;

    for (k = 0U; (name[k] != '\0') && (k < ((size_t) NAME_SIZE - 1U));
         k++) {
        upper[k] = (char) toupper((unsigned char) name[k]);
    }
    upper[k] = '\0';
    for (k = 0U; k < (sizeof(split) / sizeof(split[0])); k++) {
        if (strcmp(name, split[k]) == 0) {
            is_split = TRUE;
        }
    }
    for (k = 0U; k < (sizeof(other) / sizeof(other[0])); k++) {
        if (strcmp(name, other[k][0]) == 0) {
            file = other[k][1];
        }
    }
    if (file != NULL) {
        (void) snprintf(id, size, "%s_%s_%s", file, FENV_ARCH, upper);
    } else if (is_split == TRUE) {
        (void) snprintf(id, size, "%s_%s_%s", upper, FENV_ARCH, upper);
    } else {
        (void) snprintf(id, size, "%s_%s", upper, upper);
    }
}

/* The number of bits of the significand of the 80-bit extended format. */
#define LDBL80_MANT_DIG 64

/*
 * Whether v has the bits of the quiet NaN of nanl(): on x86_64 the 10 bytes
 * of the 80-bit format, 0x7fffc000000000000000; on arm64 the 16 bytes of
 * binary128, 0x7fff8000000000000000000000000000 (little-endian).
 */
static pok_bool_t nanl_bits(long double v)
{
    static const uint8_t want80[] = { 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0xc0U,
                                      0xffU, 0x7fU };
    static const uint8_t want128[] = { 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
                                       0U, 0U, 0U, 0U, 0x80U, 0xffU, 0x7fU };
    const pok_bool_t is80 = (LDBL_MANT_DIG == LDBL80_MANT_DIG) ? TRUE : FALSE;
    const uint8_t *const want = (is80 == TRUE) ? want80 : want128;
    const size_t count = (is80 == TRUE) ? sizeof(want80) : sizeof(want128);
    union {
        long double e;
        uint8_t b[sizeof(long double)];
    } u;
    size_t k;
    pok_bool_t same = TRUE;

    (void) memset(&u, 0, sizeof(u));
    u.e = v;
    for (k = 0U; k < count; k++) {
        if (u.b[k] != want[k]) {
            same = FALSE;
        }
    }
    return same;
}

/* The power that gives the smallest subnormal long double from 1. */
#define LDBL_TRUE_MIN_EXP (LDBL_MIN_EXP - LDBL_MANT_DIG)

/*
 * The checks of the exceptions: those of the special values (C),
 * with the underflow exception (B), with the inexact exception too (I).
 */
#define LC CHECKED_EXCEPTIONS
#define LB BINARY_EXCEPTIONS
#define LI (BINARY_EXCEPTIONS | FE_INEXACT)

/* The largest long that a long double holds exactly, 2 to the power 63 - 1. */
#define LONG_MAX_LD 0x1.fffffffffffffffcp62L

/*
 * The long double functions that round to an integral value or work on
 * the exponent or the bits of their argument (fabsl(), copysignl(),
 * ceill(), floorl(), truncl(), roundl(), rintl(), nearbyintl(), lrintl(),
 * llrintl(), lroundl(), llroundl(), modfl(), frexpl(), ilogbl(), logbl(),
 * ldexpl(), scalbnl(), scalblnl(), nextafterl(), nexttowardl()) at the
 * cases of their HLRs, in both long double formats: the result, the value
 * stored and the exceptions; and the bits of the NaN of nanl().
 */
static void test_long(void)
{
    static const long_case_t cases[] = {
        { "fabsl", 1, FE_TONEAREST, 0, -3.5L, 0.0L, 0, 3.5L, 0.0L, LC, 0 },
        { "fabsl", 1, FE_TONEAREST, 0, -LDBL_TRUE_MIN, 0.0L, 0,
          LDBL_TRUE_MIN, 0.0L, LC, 0 },
        { "fabsl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 0, 0.0L, 0.0L, LC, 0 },
        { "fabsl", 3, FE_TONEAREST, 0, -INFINITY, 0.0L, 0, INFINITY, 0.0L,
          LC, 0 },
        { "fabsl", 4, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, 0.0L, LC, 0 },
        { "copysignl", 1, FE_TONEAREST, 0, 3.5L, -0.0L, 0, -3.5L, 0.0L,
          LC, 0 },
        { "copysignl", 1, FE_TONEAREST, 0, -INFINITY, 1.0L, 0, INFINITY,
          0.0L, LC, 0 },
        { "copysignl", 1, FE_TONEAREST, 0, NAN, -1.0L, 0, NAN, 0.0L, LC,
          0 },
        { "ceill", 1, FE_TONEAREST, 0, 1.5L, 0.0L, 0, 2.0L, 0.0L, LC, 0 },
        { "ceill", 1, FE_TONEAREST, 0, 1.25L, 0.0L, 0, 2.0L, 0.0L, LC, 0 },
        { "ceill", 1, FE_TONEAREST, 0, -1.5L, 0.0L, 0, -1.0L, 0.0L, LC, 0 },
        { "ceill", 1, FE_TONEAREST, 0, -0.5L, 0.0L, 0, -0.0L, 0.0L, LC, 0 },
        { "ceill", 1, FE_TONEAREST, 0, 0.25L, 0.0L, 0, 1.0L, 0.0L, LC, 0 },
        { "ceill", 1, FE_TONEAREST, 0, 2147483648.5L, 0.0L, 0,
          2147483649.0L, 0.0L, LC, 0 },
        { "ceill", 1, FE_TONEAREST, 0, 0x1p48L + 0.5L, 0.0L, 0,
          0x1p48L + 1.0L, 0.0L, LC, 0 },
        { "ceill", 1, FE_TONEAREST, 0, 0x1p40L - 0.5L, 0.0L, 0, 0x1p40L,
          0.0L, LC, 0 },
        { "ceill", 1, FE_TONEAREST, 0, 0x1p60L - 0.5L, 0.0L, 0, 0x1p60L,
          0.0L, LC, 0 },
        { "ceill", 1, FE_TONEAREST, 0, 0x1p62L + 0.5L, 0.0L, 0,
          0x1p62L + 1.0L, 0.0L, LC, 0 },
        { "ceill", 2, FE_TONEAREST, 0, 3.0L, 0.0L, 0, 3.0L, 0.0L, LC, 0 },
        { "ceill", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 0, -0.0L, 0.0L, LC, 0 },
        { "ceill", 2, FE_TONEAREST, 0, 0x1p100L, 0.0L, 0, 0x1p100L, 0.0L,
          LC, 0 },
        { "ceill", 2, FE_TONEAREST, 0, -INFINITY, 0.0L, 0, -INFINITY, 0.0L,
          LC, 0 },
        { "ceill", 3, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, 0.0L, LC, 0 },
        { "ceill", 4, FE_TONEAREST, 0, __builtin_nansl(""), 0.0L, 0, NAN,
          0.0L, LC, FE_INVALID },
        { "floorl", 1, FE_TONEAREST, 0, 1.5L, 0.0L, 0, 1.0L, 0.0L, LC, 0 },
        { "floorl", 1, FE_TONEAREST, 0, -1.25L, 0.0L, 0, -2.0L, 0.0L, LC,
          0 },
        { "floorl", 1, FE_TONEAREST, 0, -1.5L, 0.0L, 0, -2.0L, 0.0L, LC, 0 },
        { "floorl", 1, FE_TONEAREST, 0, 0.5L, 0.0L, 0, 0.0L, 0.0L, LC, 0 },
        { "floorl", 1, FE_TONEAREST, 0, -0.25L, 0.0L, 0, -1.0L, 0.0L, LC,
          0 },
        { "floorl", 1, FE_TONEAREST, 0, -2147483648.5L, 0.0L, 0,
          -2147483649.0L, 0.0L, LC, 0 },
        { "floorl", 1, FE_TONEAREST, 0, -(0x1p48L + 0.5L), 0.0L, 0,
          -(0x1p48L + 1.0L), 0.0L, LC, 0 },
        { "floorl", 1, FE_TONEAREST, 0, -(0x1p40L - 0.5L), 0.0L, 0,
          -0x1p40L, 0.0L, LC, 0 },
        { "floorl", 1, FE_TONEAREST, 0, -(0x1p60L - 0.5L), 0.0L, 0,
          -0x1p60L, 0.0L, LC, 0 },
        { "floorl", 2, FE_TONEAREST, 0, -3.0L, 0.0L, 0, -3.0L, 0.0L, LC, 0 },
        { "floorl", 2, FE_TONEAREST, 0, 0.0L, 0.0L, 0, 0.0L, 0.0L, LC, 0 },
        { "floorl", 2, FE_TONEAREST, 0, INFINITY, 0.0L, 0, INFINITY, 0.0L,
          LC, 0 },
        { "floorl", 3, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, 0.0L, LC, 0 },
        { "floorl", 4, FE_TONEAREST, 0, __builtin_nansl(""), 0.0L, 0, NAN,
          0.0L, LC, FE_INVALID },
        { "truncl", 1, FE_TONEAREST, 0, 1.75L, 0.0L, 0, 1.0L, 0.0L, LC, 0 },
        { "truncl", 1, FE_TONEAREST, 0, -1.75L, 0.0L, 0, -1.0L, 0.0L, LC,
          0 },
        { "truncl", 1, FE_TONEAREST, 0, -0.5L, 0.0L, 0, -0.0L, 0.0L, LC, 0 },
        { "truncl", 1, FE_TONEAREST, 0, 0x1p62L + 0.5L, 0.0L, 0, 0x1p62L,
          0.0L, LC, 0 },
        { "truncl", 2, FE_TONEAREST, 0, 4.0L, 0.0L, 0, 4.0L, 0.0L, LC, 0 },
        { "truncl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 0, -0.0L, 0.0L, LC, 0 },
        { "truncl", 2, FE_TONEAREST, 0, 0x1p70L, 0.0L, 0, 0x1p70L, 0.0L, LC,
          0 },
        { "truncl", 2, FE_TONEAREST, 0, INFINITY, 0.0L, 0, INFINITY, 0.0L,
          LC, 0 },
        { "truncl", 3, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, 0.0L, LC, 0 },
        { "truncl", 4, FE_TONEAREST, 0, __builtin_nansl(""), 0.0L, 0, NAN,
          0.0L, LC, FE_INVALID },
        { "roundl", 1, FE_TONEAREST, 0, 2.5L, 0.0L, 0, 3.0L, 0.0L, LC, 0 },
        { "roundl", 1, FE_TONEAREST, 0, -2.5L, 0.0L, 0, -3.0L, 0.0L, LC, 0 },
        { "roundl", 1, FE_TONEAREST, 0, -0.5L, 0.0L, 0, -1.0L, 0.0L, LC, 0 },
        { "roundl", 1, FE_TONEAREST, 0, 1.25L, 0.0L, 0, 1.0L, 0.0L, LC, 0 },
        { "roundl", 1, FE_TONEAREST, 0, -0.25L, 0.0L, 0, -0.0L, 0.0L, LC,
          0 },
        { "roundl", 1, FE_TONEAREST, 0, 0x1p62L + 0.5L, 0.0L, 0,
          0x1p62L + 1.0L, 0.0L, LC, 0 },
        { "roundl", 2, FE_TONEAREST, 0, 5.0L, 0.0L, 0, 5.0L, 0.0L, LC, 0 },
        { "roundl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 0, -0.0L, 0.0L, LC, 0 },
        { "roundl", 2, FE_TONEAREST, 0, -INFINITY, 0.0L, 0, -INFINITY, 0.0L,
          LC, 0 },
        { "roundl", 3, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, 0.0L, LC, 0 },
        { "roundl", 4, FE_TONEAREST, 0, __builtin_nansl(""), 0.0L, 0, NAN,
          0.0L, LC, FE_INVALID },
        { "rintl", 1, FE_TONEAREST, 0, 2.5L, 0.0L, 0, 2.0L, 0.0L, LI,
          FE_INEXACT },
        { "rintl", 1, FE_TONEAREST, 0, 3.5L, 0.0L, 0, 4.0L, 0.0L, LI,
          FE_INEXACT },
        { "rintl", 1, FE_TONEAREST, 0, -0.5L, 0.0L, 0, -0.0L, 0.0L, LI,
          FE_INEXACT },
        { "rintl", 1, FE_TONEAREST, 0, 0x1p62L + 0.5L, 0.0L, 0, 0x1p62L,
          0.0L, LI, FE_INEXACT },
        { "rintl", 1, FE_UPWARD, 0, 1.25L, 0.0L, 0, 2.0L, 0.0L, LI,
          FE_INEXACT },
        { "rintl", 1, FE_DOWNWARD, 0, -1.25L, 0.0L, 0, -2.0L, 0.0L, LI,
          FE_INEXACT },
        { "rintl", 1, FE_TOWARDZERO, 0, -1.75L, 0.0L, 0, -1.0L, 0.0L, LI,
          FE_INEXACT },
        { "rintl", 1, FE_UPWARD, 0, -0.25L, 0.0L, 0, -0.0L, 0.0L, LI,
          FE_INEXACT },
        { "rintl", 2, FE_TONEAREST, 0, 7.0L, 0.0L, 0, 7.0L, 0.0L, LI, 0 },
        { "rintl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 0, -0.0L, 0.0L, LI, 0 },
        { "rintl", 2, FE_TONEAREST, 0, 0x1p70L, 0.0L, 0, 0x1p70L, 0.0L, LI,
          0 },
        { "rintl", 2, FE_TONEAREST, 0, INFINITY, 0.0L, 0, INFINITY, 0.0L,
          LI, 0 },
        { "rintl", 3, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, 0.0L, LC, 0 },
        { "rintl", 4, FE_TONEAREST, 0, __builtin_nansl(""), 0.0L, 0, NAN,
          0.0L, LC, FE_INVALID },
        { "nearbyintl", 1, FE_TONEAREST, 0, 2.5L, 0.0L, 0, 2.0L, 0.0L, LI,
          0 },
        { "nearbyintl", 1, FE_TONEAREST, FE_INEXACT, 2.5L, 0.0L, 0, 2.0L,
          0.0L, LI, FE_INEXACT },
        { "nearbyintl", 1, FE_UPWARD, 0, 1.25L, 0.0L, 0, 2.0L, 0.0L, LI, 0 },
        { "nearbyintl", 1, FE_DOWNWARD, 0, -1.25L, 0.0L, 0, -2.0L, 0.0L, LI,
          0 },
        { "nearbyintl", 1, FE_TOWARDZERO, FE_INEXACT, -1.75L, 0.0L, 0,
          -1.0L, 0.0L, LI, FE_INEXACT },
        { "nearbyintl", 2, FE_TONEAREST, 0, 7.0L, 0.0L, 0, 7.0L, 0.0L, LC,
          0 },
        { "nearbyintl", 2, FE_TONEAREST, 0, -INFINITY, 0.0L, 0, -INFINITY,
          0.0L, LC, 0 },
        { "nearbyintl", 3, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, 0.0L, LC, 0 },
        { "nearbyintl", 4, FE_TONEAREST, 0, __builtin_nansl(""), 0.0L, 0,
          NAN, 0.0L, LC, FE_INVALID },
        { "lrintl", 1, FE_TONEAREST, 0, -12.0L, 0.0L, 0, -12.0L, 0.0L, LI,
          0 },
        { "lrintl", 1, FE_TONEAREST, 0, -0x1p63L, 0.0L, 0, -0x1p63L, 0.0L,
          LI, 0 },
        { "lrintl", 1, FE_TONEAREST, 0, LONG_MAX_LD, 0.0L, 0, LONG_MAX_LD,
          0.0L, LI, 0 },
        { "lrintl", 2, FE_TONEAREST, 0, 2.5L, 0.0L, 0, 2.0L, 0.0L, LI,
          FE_INEXACT },
        { "lrintl", 2, FE_UPWARD, 0, 2.25L, 0.0L, 0, 3.0L, 0.0L, LI,
          FE_INEXACT },
        { "lrintl", 3, FE_TONEAREST, 0, NAN, 0.0L, 0, -0x1p63L, 0.0L, LC,
          FE_INVALID },
        { "lrintl", 3, FE_TONEAREST, 0, INFINITY, 0.0L, 0, -0x1p63L, 0.0L,
          LC, FE_INVALID },
        { "lrintl", 3, FE_TONEAREST, 0, 0x1p63L, 0.0L, 0, -0x1p63L, 0.0L,
          LC, FE_INVALID },
        { "lrintl", 3, FE_DOWNWARD, 0, -0x1p63L - 1.0L, 0.0L, 0, -0x1p63L,
          0.0L, LC, FE_INVALID },
        { "llrintl", 1, FE_TONEAREST, 0, -12.0L, 0.0L, 0, -12.0L, 0.0L, LI,
          0 },
        { "llrintl", 1, FE_TONEAREST, 0, LONG_MAX_LD, 0.0L, 0, LONG_MAX_LD,
          0.0L, LI, 0 },
        { "llrintl", 2, FE_TONEAREST, 0, 3.5L, 0.0L, 0, 4.0L, 0.0L, LI,
          FE_INEXACT },
        { "llrintl", 2, FE_TOWARDZERO, 0, -3.75L, 0.0L, 0, -3.0L, 0.0L, LI,
          FE_INEXACT },
        { "llrintl", 3, FE_TONEAREST, 0, -INFINITY, 0.0L, 0, -0x1p63L, 0.0L,
          LC, FE_INVALID },
        { "llrintl", 3, FE_TONEAREST, 0, 0x1p64L, 0.0L, 0, -0x1p63L, 0.0L,
          LC, FE_INVALID },
        { "lroundl", 1, FE_TONEAREST, 0, -12.0L, 0.0L, 0, -12.0L, 0.0L, LC,
          0 },
        { "lroundl", 1, FE_TONEAREST, 0, -0x1p63L, 0.0L, 0, -0x1p63L, 0.0L,
          LC, 0 },
        { "lroundl", 2, FE_TONEAREST, 0, 2.5L, 0.0L, 0, 3.0L, 0.0L, LC, 0 },
        { "lroundl", 2, FE_DOWNWARD, 0, -2.5L, 0.0L, 0, -3.0L, 0.0L, LC, 0 },
        { "lroundl", 2, FE_TONEAREST, 0, 0x1p62L + 0.5L, 0.0L, 0,
          0x1p62L + 1.0L, 0.0L, LC, 0 },
        { "lroundl", 3, FE_TONEAREST, 0, NAN, 0.0L, 0, -0x1p63L, 0.0L, LC,
          FE_INVALID },
        { "lroundl", 3, FE_TONEAREST, 0, LONG_MAX_LD + 0.5L, 0.0L, 0,
          -0x1p63L, 0.0L, LC, FE_INVALID },
        { "llroundl", 1, FE_TONEAREST, 0, LONG_MAX_LD, 0.0L, 0, LONG_MAX_LD,
          0.0L, LC, 0 },
        { "llroundl", 2, FE_UPWARD, 0, -3.5L, 0.0L, 0, -4.0L, 0.0L, LC, 0 },
        { "llroundl", 3, FE_TONEAREST, 0, -0x1p63L - 1.0L, 0.0L, 0, -0x1p63L,
          0.0L, LC, FE_INVALID },
        { "llroundl", 3, FE_TONEAREST, 0, INFINITY, 0.0L, 0, -0x1p63L, 0.0L,
          LC, FE_INVALID },
        { "modfl", 1, FE_TONEAREST, 0, -3.5L, 0.0L, 0, -0.5L, -3.0L, LC, 0 },
        { "modfl", 1, FE_TONEAREST, 0, 1.5L, 0.0L, 0, 0.5L, 1.0L, LC, 0 },
        { "modfl", 1, FE_TONEAREST, 0, 0.25L, 0.0L, 0, 0.25L, 0.0L, LC, 0 },
        { "modfl", 1, FE_TONEAREST, 0, -0.25L, 0.0L, 0, -0.25L, -0.0L, LC,
          0 },
        { "modfl", 1, FE_TONEAREST, 0, -12.0L, 0.0L, 0, -0.0L, -12.0L, LC,
          0 },
        { "modfl", 1, FE_TONEAREST, 0, 0x1p40L + 0.5L, 0.0L, 0, 0.5L,
          0x1p40L, LC, 0 },
        { "modfl", 1, FE_TONEAREST, 0, 0x1p60L + 0.5L, 0.0L, 0, 0.5L,
          0x1p60L, LC, 0 },
        { "modfl", 1, FE_TONEAREST, 0, 0x1p60L, 0.0L, 0, 0.0L, 0x1p60L, LC,
          0 },
        { "modfl", 1, FE_TONEAREST, 0, -0x1p70L, 0.0L, 0, -0.0L, -0x1p70L,
          LC, 0 },
        { "modfl", 2, FE_TONEAREST, 0, -INFINITY, 0.0L, 0, -0.0L, -INFINITY,
          LC, 0 },
        { "modfl", 3, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, NAN, LC, 0 },
        { "frexpl", 1, FE_TONEAREST, 0, 12.0L, 0.0L, 0, 0.75L, 4.0L, LC, 0 },
        { "frexpl", 1, FE_TONEAREST, 0, -LDBL_TRUE_MIN, 0.0L, 0, -0.5L,
          (long double) (LDBL_TRUE_MIN_EXP + 1), LC, 0 },
        { "frexpl", 1, FE_TONEAREST, 0, LDBL_MAX, 0.0L, 0,
          1.0L - (LDBL_EPSILON / 2.0L), (long double) LDBL_MAX_EXP, LC, 0 },
        { "frexpl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 0, -0.0L, 0.0L, LC, 0 },
        { "frexpl", 3, FE_TONEAREST, 0, -INFINITY, 0.0L, 0, -INFINITY, 0.0L,
          LC, 0 },
        { "frexpl", 4, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, 0.0L, LC, 0 },
        { "ilogbl", 1, FE_TONEAREST, 0, 12.0L, 0.0L, 0, 3.0L, 0.0L, LC, 0 },
        { "ilogbl", 1, FE_TONEAREST, 0, LDBL_TRUE_MIN, 0.0L, 0,
          (long double) LDBL_TRUE_MIN_EXP, 0.0L, LC, 0 },
        { "ilogbl", 1, FE_TONEAREST, 0, -0x1.8p-16390L, 0.0L, 0, -16390.0L,
          0.0L, LC, 0 },
        { "ilogbl", 1, FE_TONEAREST, 0, 0x1p-16440L, 0.0L, 0, -16440.0L,
          0.0L, LC, 0 },
        { "ilogbl", 2, FE_TONEAREST, 0, 0.0L, 0.0L, 0,
          (long double) FP_ILOGB0, 0.0L, LC, FE_INVALID },
        { "ilogbl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 0,
          (long double) FP_ILOGB0, 0.0L, LC, FE_INVALID },
        { "ilogbl", 3, FE_TONEAREST, 0, -INFINITY, 0.0L, 0,
          (long double) INT_MAX, 0.0L, LC, FE_INVALID },
        { "ilogbl", 3, FE_TONEAREST, 0, INFINITY, 0.0L, 0,
          (long double) INT_MAX, 0.0L, LC, FE_INVALID },
        { "ilogbl", 4, FE_TONEAREST, 0, NAN, 0.0L, 0,
          (long double) FP_ILOGBNAN, 0.0L, LC, FE_INVALID },
        { "logbl", 1, FE_TONEAREST, 0, 12.0L, 0.0L, 0, 3.0L, 0.0L, LC, 0 },
        { "logbl", 1, FE_TONEAREST, 0, -LDBL_TRUE_MIN, 0.0L, 0,
          (long double) LDBL_TRUE_MIN_EXP, 0.0L, LC, 0 },
        { "logbl", 1, FE_TONEAREST, 0, -0x1.8p-16390L, 0.0L, 0, -16390.0L,
          0.0L, LC, 0 },
        { "logbl", 1, FE_TONEAREST, 0, 0x1p-16440L, 0.0L, 0, -16440.0L,
          0.0L, LC, 0 },
        { "logbl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 0, -INFINITY, 0.0L, LC,
          FE_DIVBYZERO },
        { "logbl", 2, FE_TONEAREST, 0, 0.0L, 0.0L, 0, -INFINITY, 0.0L, LC,
          FE_DIVBYZERO },
        { "logbl", 3, FE_TONEAREST, 0, -INFINITY, 0.0L, 0, INFINITY, 0.0L,
          LC, 0 },
        { "logbl", 4, FE_TONEAREST, 0, NAN, 0.0L, 0, NAN, 0.0L, LC, 0 },
        { "ldexpl", 1, FE_TONEAREST, 0, 0.75L, 0.0L, 4, 12.0L, 0.0L, LC, 0 },
        { "ldexpl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, LDBL_TRUE_MIN_EXP,
          LDBL_TRUE_MIN, 0.0L, LC, 0 },
        { "ldexpl", 1, FE_TONEAREST, 0, 1.5L, 0.0L, LDBL_TRUE_MIN_EXP,
          2.0L * LDBL_TRUE_MIN, 0.0L, LC, 0 },
        { "ldexpl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, -20000, 0.0L, 0.0L, LC,
          0 },
        { "ldexpl", 1, FE_TONEAREST, 0, -1.0L, 0.0L, INT32_MIN, -0.0L, 0.0L,
          LC, 0 },
        { "ldexpl", 1, FE_TONEAREST, 0, 0x1p-16400L, 0.0L, 20000, 0x1p3600L,
          0.0L, LC, 0 },
        { "ldexpl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, 16383, 0x1p16383L, 0.0L,
          LC, 0 },
        { "ldexpl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 5, -0.0L, 0.0L, LC, 0 },
        { "ldexpl", 3, FE_TONEAREST, 0, -INFINITY, 0.0L, -5, -INFINITY, 0.0L,
          LC, 0 },
        { "ldexpl", 4, FE_TONEAREST, 0, NAN, 0.0L, 1, NAN, 0.0L, LC, 0 },
        { "ldexpl", 5, FE_TONEAREST, 0, 1.0L, 0.0L, 20000, INFINITY, 0.0L, LC,
          FE_OVERFLOW },
        { "ldexpl", 5, FE_TONEAREST, 0, -1.0L, 0.0L, INT32_MAX, -INFINITY,
          0.0L, LC, FE_OVERFLOW },
        { "ldexpl", 5, FE_TONEAREST, 0, 0x1p-16400L, 0.0L, 50000, INFINITY,
          0.0L, LC, FE_OVERFLOW },
        { "scalbnl", 1, FE_TONEAREST, 0, 0.75L, 0.0L, 4, 12.0L, 0.0L, LC, 0 },
        { "scalbnl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, LDBL_TRUE_MIN_EXP,
          LDBL_TRUE_MIN, 0.0L, LC, 0 },
        { "scalbnl", 1, FE_TONEAREST, 0, 1.5L, 0.0L, LDBL_TRUE_MIN_EXP,
          2.0L * LDBL_TRUE_MIN, 0.0L, LC, 0 },
        { "scalbnl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, -20000, 0.0L, 0.0L, LC,
          0 },
        { "scalbnl", 1, FE_TONEAREST, 0, -1.0L, 0.0L, INT32_MIN, -0.0L, 0.0L,
          LC, 0 },
        { "scalbnl", 1, FE_TONEAREST, 0, 0x1p-16400L, 0.0L, 20000, 0x1p3600L,
          0.0L, LC, 0 },
        { "scalbnl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, 16383, 0x1p16383L, 0.0L,
          LC, 0 },
        { "scalbnl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 5, -0.0L, 0.0L, LC, 0 },
        { "scalbnl", 3, FE_TONEAREST, 0, -INFINITY, 0.0L, -5, -INFINITY, 0.0L,
          LC, 0 },
        { "scalbnl", 4, FE_TONEAREST, 0, NAN, 0.0L, 1, NAN, 0.0L, LC, 0 },
        { "scalbnl", 5, FE_TONEAREST, 0, 1.0L, 0.0L, 20000, INFINITY, 0.0L, LC,
          FE_OVERFLOW },
        { "scalbnl", 5, FE_TONEAREST, 0, -1.0L, 0.0L, INT32_MAX, -INFINITY,
          0.0L, LC, FE_OVERFLOW },
        { "scalbnl", 5, FE_TONEAREST, 0, 0x1p-16400L, 0.0L, 50000, INFINITY,
          0.0L, LC, FE_OVERFLOW },
        { "scalblnl", 1, FE_TONEAREST, 0, 0.75L, 0.0L, 4, 12.0L, 0.0L, LC, 0 },
        { "scalblnl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, LDBL_TRUE_MIN_EXP,
          LDBL_TRUE_MIN, 0.0L, LC, 0 },
        { "scalblnl", 1, FE_TONEAREST, 0, 1.5L, 0.0L, LDBL_TRUE_MIN_EXP,
          2.0L * LDBL_TRUE_MIN, 0.0L, LC, 0 },
        { "scalblnl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, -20000, 0.0L, 0.0L, LC,
          0 },
        { "scalblnl", 1, FE_TONEAREST, 0, -1.0L, 0.0L, INT32_MIN, -0.0L, 0.0L,
          LC, 0 },
        { "scalblnl", 1, FE_TONEAREST, 0, 0x1p-16400L, 0.0L, 20000, 0x1p3600L,
          0.0L, LC, 0 },
        { "scalblnl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, 16383, 0x1p16383L, 0.0L,
          LC, 0 },
        { "scalblnl", 2, FE_TONEAREST, 0, -0.0L, 0.0L, 5, -0.0L, 0.0L, LC, 0 },
        { "scalblnl", 3, FE_TONEAREST, 0, -INFINITY, 0.0L, -5, -INFINITY, 0.0L,
          LC, 0 },
        { "scalblnl", 4, FE_TONEAREST, 0, NAN, 0.0L, 1, NAN, 0.0L, LC, 0 },
        { "scalblnl", 5, FE_TONEAREST, 0, 1.0L, 0.0L, 20000, INFINITY, 0.0L, LC,
          FE_OVERFLOW },
        { "scalblnl", 5, FE_TONEAREST, 0, -1.0L, 0.0L, INT32_MAX, -INFINITY,
          0.0L, LC, FE_OVERFLOW },
        { "scalblnl", 5, FE_TONEAREST, 0, 0x1p-16400L, 0.0L, 50000, INFINITY,
          0.0L, LC, FE_OVERFLOW },
        { "scalblnl", 1, FE_TONEAREST, 0, -1.0L, 0.0L,
          -((int64_t) UINT32_MAX + 1), -0.0L,
          0.0L, LC, 0 },
        { "scalblnl", 5, FE_TONEAREST, 0, 1.0L, 0.0L, (int64_t) UINT32_MAX + 1,
          INFINITY,
          0.0L, LC, FE_OVERFLOW },
        { "nextafterl", 1, FE_TONEAREST, 0, 1.0L, 2.0L, 0,
          1.0L + LDBL_EPSILON, 0.0L, LB, 0 },
        { "nextafterl", 1, FE_TONEAREST, 0, 1.0L, 0.0L, 0,
          1.0L - (LDBL_EPSILON / 2.0L), 0.0L, LB, 0 },
        { "nextafterl", 1, FE_TONEAREST, 0, -1.0L, 0.0L, 0,
          -1.0L + (LDBL_EPSILON / 2.0L), 0.0L, LB, 0 },
        { "nextafterl", 1, FE_TONEAREST, 0, 2.0L - LDBL_EPSILON, 3.0L, 0,
          2.0L, 0.0L, LB, 0 },
        { "nextafterl", 1, FE_TONEAREST, 0, 2.0L, -3.0L, 0,
          2.0L - LDBL_EPSILON, 0.0L, LB, 0 },
        { "nextafterl", 1, FE_TONEAREST, 0, LDBL_MIN - LDBL_TRUE_MIN,
          1.0L, 0, LDBL_MIN, 0.0L, LC, 0 },
        { "nextafterl", 2, FE_TONEAREST, 0, 3.0L, 3.0L, 0, 3.0L, 0.0L, LB,
          0 },
        { "nextafterl", 2, FE_TONEAREST, 0, 0.0L, -0.0L, 0, -0.0L, 0.0L, LB,
          0 },
        { "nextafterl", 3, FE_TONEAREST, 0, NAN, 1.0L, 0, NAN, 0.0L, LB, 0 },
        { "nextafterl", 3, FE_TONEAREST, 0, 1.0L, NAN, 0, NAN, 0.0L, LB, 0 },
        { "nextafterl", 4, FE_TONEAREST, 0, LDBL_MAX, INFINITY, 0, INFINITY,
          0.0L, LC, FE_OVERFLOW },
        { "nextafterl", 4, FE_TONEAREST, 0, -LDBL_MAX, -INFINITY, 0,
          -INFINITY, 0.0L, LC, FE_OVERFLOW },
        { "nextafterl", 5, FE_TONEAREST, 0, LDBL_MIN, 0.0L, 0,
          LDBL_MIN - LDBL_TRUE_MIN, 0.0L, LB, FE_UNDERFLOW },
        { "nextafterl", 5, FE_TONEAREST, 0, 0.0L, 1.0L, 0, LDBL_TRUE_MIN,
          0.0L, LB, FE_UNDERFLOW },
        { "nextafterl", 5, FE_TONEAREST, 0, -0.0L, -1.0L, 0, -LDBL_TRUE_MIN,
          0.0L, LB, FE_UNDERFLOW },
        { "nextafterl", 5, FE_TONEAREST, 0, LDBL_TRUE_MIN, -1.0L, 0, 0.0L,
          0.0L, LB, FE_UNDERFLOW },
        { "nextafterl", 5, FE_TONEAREST, 0, -LDBL_TRUE_MIN, 0.0L, 0, -0.0L,
          0.0L, LB, FE_UNDERFLOW },
        { "nexttowardl", 1, FE_TONEAREST, 0, 1.0L, 2.0L, 0,
          1.0L + LDBL_EPSILON, 0.0L, LB, 0 },
        { "nexttowardl", 2, FE_TONEAREST, 0, -3.0L, -3.0L, 0, -3.0L, 0.0L,
          LB, 0 },
        { "nexttowardl", 3, FE_TONEAREST, 0, 1.0L, NAN, 0, NAN, 0.0L, LB,
          0 },
        { "nexttowardl", 4, FE_TONEAREST, 0, LDBL_MAX, INFINITY, 0, INFINITY,
          0.0L, LC, FE_OVERFLOW },
        { "nexttowardl", 5, FE_TONEAREST, 0, 0.0L, 1.0L, 0, LDBL_TRUE_MIN,
          0.0L, LB, FE_UNDERFLOW },
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long_case_t *c = &cases[i];
        long double stored;
        long double got;
        int32_t raised;

        long_id(c->name, id, sizeof(id));
        (void) fesetround(c->direction);
        (void) feclearexcept(FE_ALL_EXCEPT);
        if (c->before != 0) {
            (void) feraiseexcept(c->before);
        }
        got = call_long(c, &stored);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) fesetround(FE_TONEAREST);
        (void) snprintf(what, sizeof(what), "%s(%La, %La, %lld) case %u",
                        c->name, c->x, c->y, (long long) c->n,
                        (unsigned int) i);
        check_hlr(id, c->hlr, what,
                  (same_long(got, c->result) &&
                   same_long(stored, c->stored) &&
                   (raised == c->raised)) ? TRUE : FALSE);
    }
    check_hlr("NANL_NANL", 1, "nanl(\"\") and nanl(\"0x12\")",
              (nanl_bits(nanl("")) && nanl_bits(nanl("0x12"))) ?
              TRUE : FALSE);
}

/*
 * A case of a long double function of S4.5b: the function, its HLR, the
 * rounding direction, the arguments (z the third one of fmal()), the
 * result, the quotient that remquol() stores (0 for the others; remquol()
 * finds REMQUOL_UNSET at quo, which it leaves for a NaN), the exceptions
 * checked and those of them raised after the call.
 */
typedef struct {
    const char *name;
    int32_t hlr;
    int32_t direction;
    long double x;
    long double y;
    long double z;
    long double result;
    int32_t quo;
    int32_t checked;
    int32_t raised;
} long3_case_t;

/* The value at quo before remquol() is called. */
#define REMQUOL_UNSET 12345

/* Calls the function of c, and stores the quotient of remquol() at quo. */
static long double call_long3(const long3_case_t *c, int32_t *quo)
{
    long double result;
    int q = REMQUOL_UNSET;
    const char *f = c->name;

    if (strcmp(f, "fmaxl") == 0) {
        result = fmaxl(c->x, c->y);
    } else if (strcmp(f, "fminl") == 0) {
        result = fminl(c->x, c->y);
    } else if (strcmp(f, "fdiml") == 0) {
        result = fdiml(c->x, c->y);
    } else if (strcmp(f, "fmodl") == 0) {
        result = fmodl(c->x, c->y);
    } else if (strcmp(f, "remainderl") == 0) {
        result = remainderl(c->x, c->y);
    } else if (strcmp(f, "remquol") == 0) {
        result = remquol(c->x, c->y, &q);
    } else if (strcmp(f, "fmal") == 0) {
        result = fmal(c->x, c->y, c->z);
    } else if (strcmp(f, "sqrtl") == 0) {
        result = sqrtl(c->x);
    } else if (strcmp(f, "cbrtl") == 0) {
        result = cbrtl(c->x);
    } else {
        result = hypotl(c->x, c->y);
    }
    *quo = (strcmp(f, "remquol") == 0) ? (int32_t) q : 0;
    return result;
}

/* 2 raised to the power 100, whose quotient by 3 has more than 31 bits. */
#define TWO_100 0x1p100L

/* The last 31 bits of the quotient of 2 to the power 100 by 3. */
#define TWO_100_BY_3_BITS 1431655765

/*
 * The long double functions of S4.5b (fmaxl(), fminl(), fdiml(), fmodl(),
 * remainderl(), remquol(), fmal(), sqrtl(), cbrtl(), hypotl()) at the
 * cases of their HLRs, in both long double formats: the result, the
 * quotient of remquol() and the exceptions.
 */
static void test_long3(void)
{
    static const long3_case_t cases[] = {
        { "fmaxl", 1, FE_TONEAREST, 3.0L, 2.0L, 0.0L, 3.0L, 0, LC, 0 },
        { "fmaxl", 2, FE_TONEAREST, 2.0L, 3.0L, 0.0L, 3.0L, 0, LC, 0 },
        { "fmaxl", 3, FE_TONEAREST, -2.0L, -2.0L, 0.0L, -2.0L, 0, LC, 0 },
        { "fmaxl", 4, FE_TONEAREST, -0.0L, 0.0L, 0.0L, 0.0L, 0, LC, 0 },
        { "fmaxl", 4, FE_TONEAREST, 0.0L, -0.0L, 0.0L, 0.0L, 0, LC, 0 },
        { "fmaxl", 5, FE_TONEAREST, NAN, -1.0L, 0.0L, -1.0L, 0, LC, 0 },
        { "fmaxl", 6, FE_TONEAREST, -1.0L, NAN, 0.0L, -1.0L, 0, LC, 0 },
        { "fmaxl", 7, FE_TONEAREST, NAN, NAN, 0.0L, NAN, 0, LC, 0 },
        { "fminl", 1, FE_TONEAREST, 2.0L, 3.0L, 0.0L, 2.0L, 0, LC, 0 },
        { "fminl", 2, FE_TONEAREST, 3.0L, 2.0L, 0.0L, 2.0L, 0, LC, 0 },
        { "fminl", 3, FE_TONEAREST, 2.0L, 2.0L, 0.0L, 2.0L, 0, LC, 0 },
        { "fminl", 4, FE_TONEAREST, 0.0L, -0.0L, 0.0L, -0.0L, 0, LC, 0 },
        { "fminl", 4, FE_TONEAREST, -0.0L, 0.0L, 0.0L, -0.0L, 0, LC, 0 },
        { "fminl", 5, FE_TONEAREST, NAN, 1.0L, 0.0L, 1.0L, 0, LC, 0 },
        { "fminl", 6, FE_TONEAREST, 1.0L, NAN, 0.0L, 1.0L, 0, LC, 0 },
        { "fminl", 7, FE_TONEAREST, NAN, NAN, 0.0L, NAN, 0, LC, 0 },
        { "fdiml", 1, FE_TONEAREST, 5.0L, 3.0L, 0.0L, 2.0L, 0, LC, 0 },
        { "fdiml", 2, FE_TONEAREST, 3.0L, 5.0L, 0.0L, 0.0L, 0, LC, 0 },
        { "fdiml", 3, FE_TONEAREST, NAN, 1.0L, 0.0L, NAN, 0, LC, 0 },
        { "fdiml", 4, FE_TONEAREST, LDBL_MAX, -LDBL_MAX, 0.0L, INFINITY, 0,
          LC, FE_OVERFLOW },
        { "fmodl", 1, FE_TONEAREST, 5.5L, 2.0L, 0.0L, 1.5L, 0, LI, 0 },
        { "fmodl", 1, FE_TONEAREST, -5.5L, 2.0L, 0.0L, -1.5L, 0, LI, 0 },
        { "fmodl", 1, FE_TONEAREST, -3.0L, 3.0L, 0.0L, -0.0L, 0, LI, 0 },
        { "fmodl", 1, FE_TONEAREST, LDBL_MAX, LDBL_TRUE_MIN, 0.0L, 0.0L, 0,
          LI, 0 },
        { "fmodl", 1, FE_TONEAREST, 1.5L * LDBL_MIN, LDBL_MIN, 0.0L,
          0.5L * LDBL_MIN, 0, LI, 0 },
        { "fmodl", 1, FE_TONEAREST, 3.0L * LDBL_TRUE_MIN, 2.0L * LDBL_TRUE_MIN,
          0.0L, LDBL_TRUE_MIN, 0, LI, 0 },
        { "fmodl", 2, FE_TONEAREST, -0.0L, 3.0L, 0.0L, -0.0L, 0, LI, 0 },
        { "fmodl", 3, FE_TONEAREST, 2.5L, INFINITY, 0.0L, 2.5L, 0, LI, 0 },
        { "fmodl", 4, FE_TONEAREST, INFINITY, 2.0L, 0.0L, NAN, 0, LC,
          FE_INVALID },
        { "fmodl", 4, FE_TONEAREST, 1.0L, -0.0L, 0.0L, NAN, 0, LC,
          FE_INVALID },
        { "fmodl", 5, FE_TONEAREST, NAN, 2.0L, 0.0L, NAN, 0, LC, 0 },
        { "remainderl", 1, FE_TONEAREST, 5.5L, 2.0L, 0.0L, -0.5L, 0, LI, 0 },
        { "remainderl", 1, FE_TONEAREST, 3.0L, 2.0L, 0.0L, -1.0L, 0, LI, 0 },
        { "remainderl", 1, FE_TONEAREST, 5.0L, 2.0L, 0.0L, 1.0L, 0, LI, 0 },
        { "remainderl", 1, FE_DOWNWARD, 4.0L, 2.0L, 0.0L, 0.0L, 0, LI, 0 },
        { "remainderl", 1, FE_TONEAREST, -4.0L, 2.0L, 0.0L, -0.0L, 0, LI, 0 },
        { "remainderl", 1, FE_TONEAREST, 3.0L * LDBL_TRUE_MIN,
          2.0L * LDBL_TRUE_MIN, 0.0L, -LDBL_TRUE_MIN, 0, LI, 0 },
        { "remainderl", 2, FE_TONEAREST, 0.0L, 1.0L, 0.0L, 0.0L, 0, LI, 0 },
        { "remainderl", 3, FE_TONEAREST, 1.25L, -INFINITY, 0.0L, 1.25L, 0, LI,
          0 },
        { "remainderl", 4, FE_TONEAREST, INFINITY, 1.0L, 0.0L, NAN, 0, LC,
          FE_INVALID },
        { "remainderl", 4, FE_TONEAREST, 1.0L, -0.0L, 0.0L, NAN, 0, LC,
          FE_INVALID },
        { "remainderl", 5, FE_TONEAREST, 1.0L, NAN, 0.0L, NAN, 0, LC, 0 },
        { "remquol", 1, FE_TONEAREST, 5.5L, 2.0L, 0.0L, -0.5L, 3, LI, 0 },
        { "remquol", 1, FE_TONEAREST, -5.5L, 2.0L, 0.0L, 0.5L, -3, LI, 0 },
        { "remquol", 1, FE_TONEAREST, 6.0L, -3.0L, 0.0L, 0.0L, -2, LI, 0 },
        { "remquol", 1, FE_TONEAREST, -3.0L, 3.0L, 0.0L, -0.0L, -1, LI, 0 },
        { "remquol", 1, FE_TONEAREST, 1.0L, 3.0L, 0.0L, 1.0L, 0, LI, 0 },
        { "remquol", 1, FE_TONEAREST, TWO_100, 3.0L, 0.0L, 1.0L,
          TWO_100_BY_3_BITS, LI, 0 },
        { "remquol", 1, FE_TONEAREST, 3.0L * LDBL_TRUE_MIN,
          2.0L * LDBL_TRUE_MIN, 0.0L, -LDBL_TRUE_MIN, 2, LI, 0 },
        { "remquol", 2, FE_TONEAREST, -0.0L, 5.0L, 0.0L, -0.0L, 0, LI, 0 },
        { "remquol", 3, FE_TONEAREST, 7.0L, INFINITY, 0.0L, 7.0L, 0, LI, 0 },
        { "remquol", 4, FE_TONEAREST, INFINITY, 2.0L, 0.0L, NAN,
          REMQUOL_UNSET, LC, FE_INVALID },
        { "remquol", 4, FE_TONEAREST, 2.0L, 0.0L, 0.0L, NAN, REMQUOL_UNSET,
          LC, FE_INVALID },
        { "remquol", 5, FE_TONEAREST, NAN, 2.0L, 0.0L, NAN, REMQUOL_UNSET,
          LC, 0 },
        { "fmal", 1, FE_TONEAREST, 2.0L, 3.0L, 4.0L, 10.0L, 0, LI, 0 },
        { "fmal", 1, FE_TONEAREST, 1.0L + LDBL_EPSILON, 1.0L - LDBL_EPSILON,
          -1.0L, -LDBL_EPSILON * LDBL_EPSILON, 0, LI, 0 },
        { "fmal", 1, FE_UPWARD, 0x1p-200L, 0x1p-200L, 1.0L,
          1.0L + LDBL_EPSILON, 0, LI, FE_INEXACT },
        { "fmal", 2, FE_TONEAREST, 0x1p-200L, 0x1p-200L, 1.0L, 1.0L, 0, LI,
          FE_INEXACT },
        { "fmal", 2, FE_TONEAREST, 1.0L + LDBL_EPSILON, 1.0L + LDBL_EPSILON,
          0.0L, 1.0L + (2.0L * LDBL_EPSILON), 0, LI, FE_INEXACT },
        { "fmal", 3, FE_TONEAREST, LDBL_TRUE_MIN, 0.5L, 0.0L, 0.0L, 0, LI,
          FE_UNDERFLOW | FE_INEXACT },
        { "fmal", 4, FE_TONEAREST, LDBL_MAX, LDBL_MAX, 1.0L, INFINITY, 0, LC,
          FE_OVERFLOW },
        { "fmal", 5, FE_TONEAREST, 2.0L, 3.0L, -6.0L, 0.0L, 0, LI, 0 },
        { "fmal", 5, FE_DOWNWARD, 2.0L, 3.0L, -6.0L, -0.0L, 0, LI, 0 },
        { "fmal", 5, FE_TONEAREST, -0.0L, 1.0L, -0.0L, -0.0L, 0, LI, 0 },
        { "fmal", 6, FE_TONEAREST, NAN, 1.0L, 1.0L, NAN, 0, LC, 0 },
        { "fmal", 7, FE_TONEAREST, INFINITY, 0.0L, 1.0L, NAN, 0, LC,
          FE_INVALID },
        { "fmal", 8, FE_TONEAREST, INFINITY, 2.0L, -INFINITY, NAN, 0, LC,
          FE_INVALID },
        { "fmal", 9, FE_TONEAREST, -INFINITY, 2.0L, 5.0L, -INFINITY, 0, LC,
          0 },
        { "fmal", 10, FE_TONEAREST, 2.0L, 3.0L, -INFINITY, -INFINITY, 0, LC,
          0 },
        { "sqrtl", 1, FE_TONEAREST, 2.25L, 0.0L, 0.0L, 1.5L, 0, LI, 0 },
        { "sqrtl", 1, FE_TONEAREST, 0x1p-16400L, 0.0L, 0.0L, 0x1p-8200L, 0,
          LI, 0 },
        { "sqrtl", 1, FE_UPWARD, 1.0L + LDBL_EPSILON, 0.0L, 0.0L,
          1.0L + LDBL_EPSILON, 0, LI, FE_INEXACT },
        { "sqrtl", 6, FE_DOWNWARD, 1.0L + LDBL_EPSILON, 0.0L, 0.0L, 1.0L, 0,
          LI, FE_INEXACT },
        { "sqrtl", 6, FE_TONEAREST, 1.0L + LDBL_EPSILON, 0.0L, 0.0L, 1.0L, 0,
          LI, FE_INEXACT },
        { "sqrtl", 2, FE_TONEAREST, -0.0L, 0.0L, 0.0L, -0.0L, 0, LI, 0 },
        { "sqrtl", 3, FE_TONEAREST, INFINITY, 0.0L, 0.0L, INFINITY, 0, LI,
          0 },
        { "sqrtl", 4, FE_TONEAREST, -1.0L, 0.0L, 0.0L, NAN, 0, LC,
          FE_INVALID },
        { "sqrtl", 4, FE_TONEAREST, -INFINITY, 0.0L, 0.0L, NAN, 0, LC,
          FE_INVALID },
        { "sqrtl", 5, FE_TONEAREST, NAN, 0.0L, 0.0L, NAN, 0, LC, 0 },
        { "cbrtl", 1, FE_TONEAREST, 27.0L, 0.0L, 0.0L, 3.0L, 0, LB, 0 },
        { "cbrtl", 1, FE_TONEAREST, -0x1p-300L, 0.0L, 0.0L, -0x1p-100L, 0,
          LB, 0 },
        { "cbrtl", 1, FE_TONEAREST, 0x1p-16443L, 0.0L, 0.0L, 0x1p-5481L, 0,
          LB, 0 },
        { "cbrtl", 2, FE_TONEAREST, -0.0L, 0.0L, 0.0L, -0.0L, 0, LI, 0 },
        { "cbrtl", 3, FE_TONEAREST, -INFINITY, 0.0L, 0.0L, -INFINITY, 0, LI,
          0 },
        { "cbrtl", 4, FE_TONEAREST, NAN, 0.0L, 0.0L, NAN, 0, LC, 0 },
        { "hypotl", 1, FE_TONEAREST, 3.0L, -4.0L, 0.0L, 5.0L, 0, LB, 0 },
        { "hypotl", 1, FE_TONEAREST, 0x3p9000L, 0x4p9000L, 0.0L, 0x5p9000L, 0,
          LB, 0 },
        { "hypotl", 1, FE_TONEAREST, 0x3p-9000L, -0x4p-9000L, 0.0L,
          0x5p-9000L, 0, LB, 0 },
        { "hypotl", 1, FE_TONEAREST, 3.0L * LDBL_TRUE_MIN,
          4.0L * LDBL_TRUE_MIN, 0.0L, 5.0L * LDBL_TRUE_MIN, 0, LB, 0 },
        { "hypotl", 1, FE_TONEAREST, 0x1p200L, 1.0L, 0.0L, 0x1p200L, 0, LB,
          0 },
        { "hypotl", 2, FE_TONEAREST, INFINITY, NAN, 0.0L, INFINITY, 0, LC,
          0 },
        { "hypotl", 2, FE_TONEAREST, NAN, -INFINITY, 0.0L, INFINITY, 0, LC,
          0 },
        { "hypotl", 2, FE_TONEAREST, -INFINITY, INFINITY, 0.0L, INFINITY, 0,
          LC, 0 },
        { "hypotl", 3, FE_TONEAREST, NAN, 1.0L, 0.0L, NAN, 0, LC, 0 },
        { "hypotl", 4, FE_TONEAREST, LDBL_MAX, LDBL_MAX, 0.0L, INFINITY, 0,
          LC, FE_OVERFLOW },
        { "hypotl", 5, FE_TONEAREST, 0.0L, -2.5L, 0.0L, 2.5L, 0, LC, 0 },
        { "hypotl", 5, FE_TONEAREST, -LDBL_TRUE_MIN, -0.0L, 0.0L,
          LDBL_TRUE_MIN, 0, LC, 0 },
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long3_case_t *c = &cases[i];
        int32_t quo;
        long double got;
        int32_t raised;

        long_id(c->name, id, sizeof(id));
        (void) fesetround(c->direction);
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_long3(c, &quo);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) fesetround(FE_TONEAREST);
        (void) snprintf(what, sizeof(what), "%s(%La, %La, %La) case %u",
                        c->name, c->x, c->y, c->z, (unsigned int) i);
        check_hlr(id, c->hlr, what,
                  (same_long(got, c->result) && (quo == c->quo) &&
                   (raised == c->raised)) ? TRUE : FALSE);
    }
}

/*
 * An accuracy case of a long double function of S4.5c: the function, the
 * argument, and the exact result as the sum of hi, the exact result rounded
 * to a long double, and lo, the rest rounded (computed with mpmath for each
 * long double format).
 */
typedef struct {
    const char *name;
    long double x;
    long double hi;
    long double lo;
} long4_case_t;

/*
 * A special case of a long double function of S4.5c: the function, its
 * HLR, the argument, the result, the exceptions checked and those of them
 * raised after the call.
 */
typedef struct {
    const char *name;
    int32_t hlr;
    long double x;
    long double result;
    int32_t checked;
    int32_t raised;
} long4_special_t;

/* Calls sinl(), cosl() or tanl(), as name says, with x. */
static long double call_long4(const char *name, long double x)
{
    long double result;

    if (strcmp(name, "sinl") == 0) {
        result = sinl(x);
    } else if (strcmp(name, "cosl") == 0) {
        result = cosl(x);
    } else {
        result = tanl(x);
    }
    return result;
}

/*
 * The long double functions of S4.5c (sinl(), cosl(), tanl()): HLR 01, each
 * within MAX_ULP ulp of the exact value at arguments that take each path of
 * the argument reduction of the format (none, one, two and three
 * subtractions of pi/2, the large range), and the special values of the
 * other HLRs, with their exceptions.
 */
static void test_long4(void)
{
    static const long4_case_t cases[] = {
#if defined(__x86_64__)
        /* 0.5 */
        { "sinl", 0x8000000000000000p-64L,
          0xf57743a2582f7f44p-65L,
          -0x9b43c9b027c8499ap-130L },
        /* -0x1p-40 */
        { "sinl", -0x8000000000000000p-103L,
          -0x8000000000000000p-103L,
          0xaaaaaaaaaaaaaaabp-186L },
        /* 0.7, kernel of tanl past 0.67434 */
        { "sinl", 0xb333333333333333p-64L,
          0xa4eb734a30cdc2a7p-64L,
          0xd87192be357a04dcp-129L },
        /* -0.7 */
        { "sinl", -0xb333333333333333p-64L,
          -0xa4eb734a30cdc2a7p-64L,
          -0xd87192be357a04dcp-129L },
        /* 1, one subtraction of pi/2 */
        { "sinl", 0x8000000000000000p-63L,
          0xd76aa47848677021p-64L,
          -0xe4585bd8ebc30f36p-130L },
        /* 2 */
        { "sinl", 0x8000000000000000p-62L,
          0xe8c7b7568da22efdp-64L,
          0xb848188009c9bb95p-129L },
        /* -3 */
        { "sinl", -0xc000000000000000p-62L,
          -0x9081c36db6aada79p-66L,
          0xdfa2f72f9d5f2d35p-133L },
        /* 10 */
        { "sinl", 0xa000000000000000p-60L,
          -0x8b44f7af9a7a92cep-64L,
          -0xff6457c049c40013p-129L },
        /* 1e6 */
        { "sinl", 0xf424000000000000p-44L,
          -0xb332592b46c33a4dp-65L,
          0xe334b64591adffcdp-130L },
        /* near 15978244*pi/2, two subtractions */
        { "sinl", 0xbf7ca37deeb9fc93p-39L,
          0x8000003d6e6ba358p-79L,
          0x8317ae91233ec3ccp-144L },
        /* near 4190328*pi/2, three subtractions */
        { "sinl", 0xc8df0fa932d066a9p-41L,
          0xb88fbc32527d1133p-106L,
          -0xab00eb65075ac298p-171L },
        /* 2^70, large range */
        { "sinl", 0x8000000000000000p7L,
          -0xff88af6ff6098c83p-64L,
          0xf3c535b0c291cc73p-129L },
        /* -1e300 */
        { "sinl", -0xbf21e44003acdd2dp933L,
          -0xb5412e861ddef8ecp-64L,
          0xdecbc42425942be0p-129L },
        /* largest */
        { "sinl", 0xffffffffffffffffp16320L,
          0xfdfd9d4b6d0e5f7cp-64L,
          -0xd35e6a9e1578e28ep-129L },
        /* 0.5 */
        { "cosl", 0x8000000000000000p-64L,
          0xe0a94032dbea7ceep-64L,
          -0x8444c4ba0a0a4cf5p-129L },
        /* -0x1p-40 */
        { "cosl", -0x8000000000000000p-103L,
          0x8000000000000000p-63L,
          -0x8000000000000000p-144L },
        /* 0.7, kernel of tanl past 0.67434 */
        { "cosl", 0xb333333333333333p-64L,
          0xc3ccb294fcec930cp-64L,
          -0xd5bb19608c7b21f2p-133L },
        /* -0.7 */
        { "cosl", -0xb333333333333333p-64L,
          0xc3ccb294fcec930cp-64L,
          -0xd5bb19608c7b21f2p-133L },
        /* 1, one subtraction of pi/2 */
        { "cosl", 0x8000000000000000p-63L,
          0x8a51407da8345c92p-64L,
          -0xf6e649a25e390b59p-130L },
        /* 2 */
        { "cosl", 0x8000000000000000p-62L,
          -0xd51132ba9b902522p-65L,
          0xcd0753448d4f2898p-130L },
        /* -3 */
        { "cosl", -0xc000000000000000p-62L,
          -0xfd7025f42f2e9308p-64L,
          0x801f4082563eb053p-130L },
        /* 10 */
        { "cosl", 0xa000000000000000p-60L,
          -0xd6cd64486358f905p-64L,
          0x81d5f4666b1b3c45p-132L },
        /* 1e6 */
        { "cosl", 0xf424000000000000p-44L,
          0xefcefcc836996357p-64L,
          0xc89a83199fe1a547p-129L },
        /* near 15978244*pi/2, two subtractions */
        { "cosl", 0xbf7ca37deeb9fc93p-39L,
          0xffffffff7fffff85p-64L,
          0xca26e59828dd9340p-134L },
        /* near 4190328*pi/2, three subtractions */
        { "cosl", 0xc8df0fa932d066a9p-41L,
          0x8000000000000000p-63L,
          -0x850eef3c2125e37ep-149L },
        /* 2^70, large range */
        { "cosl", 0x8000000000000000p7L,
          0xf70cb40e23ee08aap-68L,
          -0x868555968ab82d0fp-134L },
        /* -1e300 */
        { "cosl", -0xbf21e44003acdd2dp933L,
          -0xb4c8a3d095a93267p-64L,
          -0xacb94b7db29b4bfbp-129L },
        /* largest */
        { "cosl", 0xffffffffffffffffp16320L,
          -0x800bbd0061d4f543p-66L,
          0x8580943c0a46dbe9p-132L },
        /* 0.5 */
        { "tanl", 0x8000000000000000p-64L,
          0x8bda7adf9a3a5219p-64L,
          -0x869b7f877dbbb337p-129L },
        /* -0x1p-40 */
        { "tanl", -0x8000000000000000p-103L,
          -0x8000000000000000p-103L,
          -0xaaaaaaaaaaaaaaabp-185L },
        /* 0.7, kernel of tanl past 0.67434 */
        { "tanl", 0xb333333333333333p-64L,
          0xd7a03617e3c572a6p-64L,
          0xf53e7e3231927a53p-130L },
        /* -0.7 */
        { "tanl", -0xb333333333333333p-64L,
          -0xd7a03617e3c572a6p-64L,
          -0xf53e7e3231927a53p-130L },
        /* 1, one subtraction of pi/2 */
        { "tanl", 0x8000000000000000p-63L,
          0xc75922e5f71d2dc5p-63L,
          0xcc7d41323140b3b5p-128L },
        /* 2 */
        { "tanl", 0x8000000000000000p-62L,
          -0x8bd7b1704a87c1dbp-62L,
          0xf66f78550985063ep-127L },
        /* -3 */
        { "tanl", -0xc000000000000000p-62L,
          0x91f7b892a5c37866p-66L,
          0xb0b27dff8542a94fp-131L },
        /* 10 */
        { "tanl", 0xa000000000000000p-60L,
          0xa5faf9a5f1bc12f0p-64L,
          -0xa97682dbb816e435p-131L },
        /* 1e6 */
        { "tanl", 0xf424000000000000p-44L,
          -0xbf4bb455b9a60084p-65L,
          -0xb09ec67721356cf8p-134L },
        /* near 15978244*pi/2, two subtractions */
        { "tanl", 0xbf7ca37deeb9fc93p-39L,
          0x8000003dae6ba3b5p-79L,
          -0xd1a50e0c906feb24p-144L },
        /* near 4190328*pi/2, three subtractions */
        { "tanl", 0xc8df0fa932d066a9p-41L,
          0xb88fbc32527d1133p-106L,
          -0xab00e566304902fap-171L },
        /* 2^70, large range */
        { "tanl", 0x8000000000000000p7L,
          -0x846555de33edcf4dp-59L,
          0xda218392702bd89ap-128L },
        /* -1e300 */
        { "tanl", -0xbf21e44003acdd2dp933L,
          0x805558d665b191bcp-63L,
          0xd543ef40afcdb5b7p-129L },
        /* largest */
        { "tanl", 0xffffffffffffffffp16320L,
          -0xfde654994ce86fdbp-61L,
          0x822f7692d4c78e6dp-129L },
#else
        /* 0.5 */
        { "sinl", 0x10000000000000000000000000000p-113L,
          0x1eaee8744b05efe8764bc364fd838p-114L,
          -0x12666d0ba4b0350ec32a74cfc96c3p-228L },
        /* -0x1p-40 */
        { "sinl", -0x10000000000000000000000000000p-152L,
          -0x1ffffffffffffffffffffaaaaaaabp-153L,
          0x15555555555554444444444444444p-267L },
        /* 0.7, kernel of tanl past 0.67434 */
        { "sinl", 0x16666666666666666666666666666p-113L,
          0x149d6e694619b854f26c373c69aa5p-113L,
          0x12476e25ab0540b339e7ea42f5a9ep-228L },
        /* -0.7 */
        { "sinl", -0x16666666666666666666666666666p-113L,
          -0x149d6e694619b854f26c373c69aa5p-113L,
          -0x12476e25ab0540b339e7ea42f5a9ep-228L },
        /* 1, one subtraction of pi/2 */
        { "sinl", 0x10000000000000000000000000000p-112L,
          0x1aed548f090cee0418dd3d2138a1ep-113L,
          0x1e1944f2888997a8c5a6f7db652ffp-227L },
        /* 2 */
        { "sinl", 0x10000000000000000000000000000p-111L,
          0x1d18f6ead1b445dfab848188009cap-113L,
          -0x111abaad8074327e42a18e0775dd2p-227L },
        /* -3 */
        { "sinl", -0x18000000000000000000000000000p-111L,
          -0x1210386db6d55b4f1c817423418a8p-115L,
          -0x1a596bc5bef59678f73900049c577p-230L },
        /* 10 */
        { "sinl", 0x14000000000000000000000000000p-109L,
          -0x11689ef5f34f5259cff6457c049c4p-113L,
          -0x129d5f0a3d33fb91fafbffa149dd4p-237L },
        /* 1e6 */
        { "sinl", 0x1e848000000000000000000000000p-93L,
          -0x16664b2568d8674991ccb49ba6e52p-114L,
          -0x1942dbc3fdefe0c73cefa818453edp-237L },
        /* near 9662482742581*pi/2, two subtractions */
        { "sinl", 0x1b9bb5d9532aa078f632c77de7c6ap-69L,
          0x1ffffffffffffffffffffbffffffep-113L,
          0x1bbc0e788f30d400d3206ce3631dep-229L },
        /* near 20687293114661*pi/2, three subtractions */
        { "sinl", 0x1d8df42abcfedada4ad99ea3ba1b8p-68L,
          0x10000000000000000000000000000p-112L,
          -0x15dff5079c4ab486f879da4d3964ep-264L },
        /* 2^70, large range */
        { "sinl", 0x10000000000000000000000000000p-42L,
          -0x1ff115edfec1319050c3aca4f3d6ep-113L,
          -0x19c67aa4fdb8f850a9ef74692252bp-228L },
        /* -1e300 */
        { "sinl", -0x17e43c8800759ba59c08e14c7cd7bp884L,
          0x1efca9749760d666d0c25320248d4p-113L,
          -0x109ac02d93b3f263a7a5475f4958dp-227L },
        /* largest */
        { "sinl", 0x1ffffffffffffffffffffffffffffp16271L,
          0x1e761623db0b6ffc87a2204a2b017p-113L,
          -0x123361c0fbc2ab402cb1161249a90p-227L },
        /* 0.5 */
        { "cosl", 0x10000000000000000000000000000p-113L,
          0x1c1528065b7d4f9db7bbb3b45f5f6p-113L,
          -0x133d54d4ca62bb05e0aa146e57a86p-227L },
        /* -0x1p-40 */
        { "cosl", -0x10000000000000000000000000000p-152L,
          0x1ffffffffffffffffffff00000000p-113L,
          0x15555555555555555555549f49f4ap-277L },
        /* 0.7, kernel of tanl past 0.67434 */
        { "cosl", 0x16666666666666666666666666666p-113L,
          0x187996529f9d92617b0ac86b2b080p-113L,
          -0x12352e3ca5157476b40e75f1d03cbp-228L },
        /* -0.7 */
        { "cosl", -0x16666666666666666666666666666p-113L,
          0x187996529f9d92617b0ac86b2b080p-113L,
          -0x12352e3ca5157476b40e75f1d03cbp-228L },
        /* 1, one subtraction of pi/2 */
        { "cosl", 0x10000000000000000000000000000p-112L,
          0x114a280fb5068b923848cdb2ed0e3p-113L,
          0x1e94d11b9d44a7cb61dbf91801206p-227L },
        /* 2 */
        { "cosl", 0x10000000000000000000000000000p-111L,
          -0x1aa22657537204a4332f8acbb72b1p-114L,
          0x144be5dcf9790a2c72da0febe3484p-229L },
        /* -3 */
        { "cosl", -0x18000000000000000000000000000p-111L,
          -0x1fae04be85e5d260fbff05fbed4e1p-113L,
          0x160a50adae3c6fca881e4cdce1bc6p-227L },
        /* 10 */
        { "cosl", 0x14000000000000000000000000000p-109L,
          -0x1ad9ac890c6b1f209efc54173329dp-113L,
          0x19e229968f92932c71cb1c3ee9ca0p-227L },
        /* 1e6 */
        { "cosl", 0x1e848000000000000000000000000p-93L,
          0x1df9df9906d32c6aec89a83199fe2p-113L,
          -0x16ae40c0be4c024d07ca6b9798dadp-227L },
        /* near 9662482742581*pi/2, two subtractions */
        { "cosl", 0x1b9bb5d9532aa078f632c77de7c6ap-69L,
          -0x100000003c887e307b97c597886a2p-153L,
          -0x142b8e3341eade076ed01cfa7c8ccp-267L },
        /* near 20687293114661*pi/2, three subtractions */
        { "cosl", 0x1d8df42abcfedada4ad99ea3ba1b8p-68L,
          -0x1a7518f1ec2d4ff9d14984f86c995p-188L,
          0x1270d0561547a3cd9c78cb1ecde83p-305L },
        /* 2^70, large range */
        { "cosl", 0x10000000000000000000000000000p-42L,
          0x1ee19681c47dc1153bcbd5534baa4p-117L,
          -0x1687abc687617eff1643611ad5dadp-233L },
        /* -1e300 */
        { "cosl", -0x17e43c8800759ba59c08e14c7cd7bp884L,
          -0x1ff3b84c806473b58bc98f7f92a6dp-115L,
          0x150239ac30fc574ddb81b9c944c40p-231L },
        /* largest */
        { "cosl", 0x1ffffffffffffffffffffffffffffp16271L,
          -0x139b7257ed4a6f0d97d1cb93ef07ep-114L,
          0x1cb76014b7d5e108b9b0d52a66a99p-228L },
        /* 0.5 */
        { "tanl", 0x10000000000000000000000000000p-113L,
          0x117b4f5bf3474a431796480788244p-113L,
          0x13322999dfa8bdeafcdf20521a587p-227L },
        /* -0x1p-40 */
        { "tanl", -0x10000000000000000000000000000p-152L,
          -0x10000000000000000000055555555p-152L,
          -0x1555555555555dddddddddddddddep-266L },
        /* 0.7, kernel of tanl past 0.67434 */
        { "tanl", 0x16666666666666666666666666666p-113L,
          0x1af406c2fc78ae54d29ab71f29cbcp-113L,
          -0x106748d304867864e7c6c8b4d9ba7p-229L },
        /* -0.7 */
        { "tanl", -0x16666666666666666666666666666p-113L,
          -0x1af406c2fc78ae54d29ab71f29cbcp-113L,
          0x106748d304867864e7c6c8b4d9ba7p-229L },
        /* 1, one subtraction of pi/2 */
        { "tanl", 0x10000000000000000000000000000p-112L,
          0x18eb245cbee3a5b8acc7d41323141p-112L,
          -0x1312ab76a05cce4cd59b508b29c4ap-226L },
        /* 2 */
        { "tanl", 0x10000000000000000000000000000p-111L,
          -0x117af62e0950f83b5099087aaf67bp-111L,
          0x18f90f263c50ce9b2dd79f721b685p-229L },
        /* -3 */
        { "tanl", -0x18000000000000000000000000000p-111L,
          0x123ef71254b86f0ccb0b27dff8543p-115L,
          -0x15ac3d6012e4017854ff38b2690eap-229L },
        /* 10 */
        { "tanl", 0x14000000000000000000000000000p-109L,
          0x14bf5f34be37825dfd5a25f4911fap-113L,
          0x11bcb12020c57ac56c312b7ee1c33p-227L },
        /* 1e6 */
        { "tanl", 0x1e848000000000000000000000000p-93L,
          -0x17e9768ab734c01080b09ec677213p-114L,
          -0x15b3deb5c48babedf59f6661034dep-228L },
        /* near 9662482742581*pi/2, two subtractions */
        { "tanl", 0x1b9bb5d9532aa078f632c77de7c6ap-69L,
          -0x1fffffff86ef03a0d2d8ee6b9f0f8p-72L,
          -0x1240dae4a126fa4f228ca1e1ca1a3p-187L },
        /* near 20687293114661*pi/2, three subtractions */
        { "tanl", 0x1d8df42abcfedada4ad99ea3ba1b8p-68L,
          -0x135a132c5b5e3b9d2c36de2bf9e8dp-37L,
          -0x11fa39b699d9d45f65ec2d83415acp-153L },
        /* 2^70, large range */
        { "tanl", 0x10000000000000000000000000000p-42L,
          -0x108caabbc67db9e99f25de7c6d8fdp-108L,
          -0x109d9654ba64bdc106c7a3e08f721p-222L },
        /* -1e300 */
        { "tanl", -0x17e43c8800759ba59c08e14c7cd7bp884L,
          -0x1f08923483293c70f2f4ce3c0d468p-111L,
          -0x1c41edd5d46322ee103d58047485fp-226L },
        /* largest */
        { "tanl", 0x1ffffffffffffffffffffffffffffp16271L,
          -0x18db7162c7114540eca807fae7391p-111L,
          -0x171f3754cec5dc3d4f9ef3e6df6e3p-225L },
#endif
    };
    static const long4_special_t specials[] = {
        { "sinl", 1, LDBL_TRUE_MIN, LDBL_TRUE_MIN, LC, 0 },
        { "sinl", 2, 0.0L, 0.0L, LI, 0 },
        { "sinl", 2, -0.0L, -0.0L, LI, 0 },
        { "sinl", 3, INFINITY, NAN, LC, FE_INVALID },
        { "sinl", 3, -INFINITY, NAN, LC, FE_INVALID },
        { "sinl", 4, NAN, NAN, LC, 0 },
        { "cosl", 1, -LDBL_TRUE_MIN, 1.0L, LC, 0 },
        { "cosl", 2, 0.0L, 1.0L, LI, 0 },
        { "cosl", 2, -0.0L, 1.0L, LI, 0 },
        { "cosl", 3, INFINITY, NAN, LC, FE_INVALID },
        { "cosl", 3, -INFINITY, NAN, LC, FE_INVALID },
        { "cosl", 4, NAN, NAN, LC, 0 },
        { "tanl", 1, -LDBL_TRUE_MIN, -LDBL_TRUE_MIN, LC, 0 },
        { "tanl", 2, 0.0L, 0.0L, LI, 0 },
        { "tanl", 2, -0.0L, -0.0L, LI, 0 },
        { "tanl", 3, INFINITY, NAN, LC, FE_INVALID },
        { "tanl", 3, -INFINITY, NAN, LC, FE_INVALID },
        { "tanl", 4, NAN, NAN, LC, 0 },
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long4_case_t *c = &cases[i];
        long double got = call_long4(c->name, c->x);
        long double err = fabsl((got - c->hi) - c->lo) /
            ldexpl(1.0L, ilogbl(c->hi) - (LDBL_MANT_DIG - 1));

        long_id(c->name, id, sizeof(id));
        (void) snprintf(what, sizeof(what), "%s(%La) within %g ulp",
                        c->name, c->x, MAX_ULP);
        check_hlr(id, 1, what,
                  (err <= (long double) MAX_ULP) ? TRUE : FALSE);
    }
    for (i = 0U; i < (sizeof(specials) / sizeof(specials[0])); i++) {
        const long4_special_t *c = &specials[i];
        long double got;
        int32_t raised;

        long_id(c->name, id, sizeof(id));
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_long4(c->name, c->x);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(%La) special case %u",
                        c->name, c->x, (unsigned int) i);
        check_hlr(id, c->hlr, what,
                  (same_long(got, c->result) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
}

/*
 * 3*pi/4 rounded to the long double of the architecture, which atan2l()
 * returns for an infinite y and x -infinity (computed with mpmath).
 */
#if defined(__x86_64__)
#define LONG_3PI_4 0x96cbe3f9990e91a8p-62L
#else
#define LONG_3PI_4 0x12d97c7f3321d234f272993d1414ap-111L
#endif

/*
 * An accuracy case of a long double function of S4.5c2: the function, its
 * first argument a, its second argument b (atan2l() only), and the exact
 * result as the sum of hi, the exact result rounded to a long double, and lo,
 * the rest rounded (computed with mpmath for each long double format).
 */
typedef struct {
    const char *name;
    long double a;
    long double b;
    long double hi;
    long double lo;
} long5_case_t;

/*
 * A special case of a long double function of S4.5c2: the function, its HLR,
 * its arguments a and b (b for atan2l() only), the result, the exceptions
 * checked and those of them raised after the call.
 */
typedef struct {
    const char *name;
    int32_t hlr;
    long double a;
    long double b;
    long double result;
    int32_t checked;
    int32_t raised;
} long5_special_t;

/* Calls asinl(), acosl(), atanl() or atan2l(), as name says, with a (and b). */
static long double call_long5(const char *name, long double a, long double b)
{
    long double result;

    if (strcmp(name, "asinl") == 0) {
        result = asinl(a);
    } else if (strcmp(name, "acosl") == 0) {
        result = acosl(a);
    } else if (strcmp(name, "atanl") == 0) {
        result = atanl(a);
    } else {
        result = atan2l(a, b);
    }
    return result;
}

/*
 * The long double functions of S4.5c2 (asinl(), acosl(), atanl(), atan2l()):
 * HLR 01, each within MAX_ULP ulp of the exact value at arguments that take
 * each path of the function in the long double format (its thresholds differ
 * between the formats), and the special values of the other HLRs, with their
 * exceptions.
 */
static void test_long5(void)
{
    static const long5_case_t cases[] = {
#if defined(__x86_64__)
        /* 0x1p-60, x itself */
        { "asinl", 0x8000000000000000p-123L, 0.0L,
          0x8000000000000000p-123L,
          0xaaaaaaaaaaaaaaabp-246L },
        /* -0x1p-40, x itself on x86_64, the polynomial on arm64 */
        { "asinl", -0x8000000000000000p-103L, 0.0L,
          -0x8000000000000000p-103L,
          -0xaaaaaaaaaaaaaaabp-186L },
        /* 0.3 */
        { "asinl", 0x999999999999999ap-65L, 0.0L,
          0x9c00acf0a7b7f5b8p-65L,
          0xaf3becc84834ea25p-130L },
        /* -0.45 */
        { "asinl", -0xe666666666666666p-65L, 0.0L,
          -0xeefbddd43a9e63e4p-65L,
          -0xdda966cd567187e1p-133L },
        /* 0.6, s split */
        { "asinl", 0x999999999999999ap-64L, 0.0L,
          0xa4bc7d1934f70925p-64L,
          -0xccaf01ab7504a6c2p-129L },
        /* -0.9 */
        { "asinl", -0xe666666666666666p-64L, 0.0L,
          -0x8f549b82fd0b8fa3p-63L,
          -0xb5a6fe1b42192aeep-129L },
        /* 0.97, close to 1 */
        { "asinl", 0xf851eb851eb851ecp-64L, 0.0L,
          0xa9a129c4c0f64171p-63L,
          0x9dcc1170b7fa8d18p-128L },
        /* -0.999 */
        { "asinl", -0xffbe76c8b4395810p-64L, 0.0L,
          -0xc3564d68c7c01b87p-63L,
          0xbffc84a0faf0ac9ap-128L },
        /* 1 */
        { "asinl", 0x8000000000000000p-63L, 0.0L,
          0xc90fdaa22168c235p-63L,
          -0xece675d1fc8f8cbbp-129L },
        /* -1 */
        { "asinl", -0x8000000000000000p-63L, 0.0L,
          -0xc90fdaa22168c235p-63L,
          0xece675d1fc8f8cbbp-129L },
        /* 0x1p-120, pi/2 */
        { "acosl", 0x8000000000000000p-183L, 0.0L,
          0xc90fdaa22168c235p-63L,
          -0xece675d1fc8f8ebbp-129L },
        /* -0x1p-80, pi/2 on x86_64, the polynomial on arm64 */
        { "acosl", -0x8000000000000000p-143L, 0.0L,
          0xc90fdaa22168c235p-63L,
          -0xece475d1fc8f8cbbp-129L },
        /* 0.3 */
        { "acosl", 0x999999999999999ap-65L, 0.0L,
          0xa20faf65f77ac4c7p-63L,
          -0xa242361b105500e7p-128L },
        /* -0.45 */
        { "acosl", -0xe666666666666666p-65L, 0.0L,
          0x8267690b98082d97p-62L,
          -0xdf0bdf652728743dp-129L },
        /* -0.6, x below -0.5 */
        { "acosl", -0x999999999999999ap-64L, 0.0L,
          0x8db70c975df22364p-62L,
          -0xee655ddf5c650cdfp-127L },
        /* -0.999 */
        { "acosl", -0xffbe76c8b4395810p-64L, 0.0L,
          0xc633140574946edep-62L,
          -0x9b37dfc4fc9c397cp-127L },
        /* 0.6, x above 0.5 */
        { "acosl", 0x999999999999999ap-64L, 0.0L,
          0xed63382b0dda7b45p-64L,
          -0x80ddd09a1e2b97e5p-131L },
        /* 0.999 */
        { "acosl", 0xffbe76c8b4395810p-64L, 0.0L,
          0xb731a72b3514d5c5p-68L,
          -0xced6c9006ae3386ep-133L },
        /* -1 */
        { "acosl", -0x8000000000000000p-63L, 0.0L,
          0xc90fdaa22168c235p-62L,
          -0xece675d1fc8f8cbbp-128L },
        /* 0x1p-60, x itself */
        { "atanl", 0x8000000000000000p-123L, 0.0L,
          0x8000000000000000p-123L,
          -0xaaaaaaaaaaaaaaabp-245L },
        /* -0x1p-40, x itself on x86_64, the polynomial on arm64 */
        { "atanl", -0x8000000000000000p-103L, 0.0L,
          -0x8000000000000000p-103L,
          0xaaaaaaaaaaaaaaabp-185L },
        /* 0.3 */
        { "atanl", 0x999999999999999ap-65L, 0.0L,
          0x9539d330f5782f19p-65L,
          0x9aba7bb9f99da011p-130L },
        /* 0.5, atan(1/2) + atan(t) */
        { "atanl", 0x8000000000000000p-64L, 0.0L,
          0xed63382b0dda7b45p-65L,
          0xdfc88bd978751a07p-130L },
        /* -1, atan(1) + atan(t) */
        { "atanl", -0x8000000000000000p-63L, 0.0L,
          -0xc90fdaa22168c235p-64L,
          0xece675d1fc8f8cbbp-130L },
        /* 2, atan(3/2) + atan(t) */
        { "atanl", 0x8000000000000000p-62L, 0.0L,
          0x8db70c975df22363p-63L,
          0xd19aa220a39af321p-128L },
        /* -10, pi/2 + atan(t) */
        { "atanl", -0xa000000000000000p-60L, 0.0L,
          -0xbc4de960b0029c17p-63L,
          -0xabf0cd4b6aae57a3p-128L },
        /* 1e10 */
        { "atanl", 0x9502f90000000000p-30L, 0.0L,
          0xc90fdaa1ea6f0281p-63L,
          0xaa5768deb7056e6bp-130L },
        /* 0x1p70, pi/2 on x86_64, pi/2 + atan(t) on arm64 */
        { "atanl", 0x8000000000000000p7L, 0.0L,
          0xc90fdaa22168c235p-63L,
          -0xf4e675d1fc8f8cbbp-129L },
        /* -0x1p120, pi/2 */
        { "atanl", -0x8000000000000000p57L, 0.0L,
          -0xc90fdaa22168c235p-63L,
          0xece675d1fc8f8ebbp-129L },
        /* 0.5, 1: atanl() */
        { "atan2l", 0x8000000000000000p-64L, 0x8000000000000000p-63L,
          0xed63382b0dda7b45p-65L,
          0xdfc88bd978751a07p-130L },
        /* 2, +0 */
        { "atan2l", 0x8000000000000000p-62L, 0.0L,
          0xc90fdaa22168c235p-63L,
          -0xece675d1fc8f8cbbp-129L },
        /* -2, -0 */
        { "atan2l", -0x8000000000000000p-62L, -0.0L,
          -0xc90fdaa22168c235p-63L,
          0xece675d1fc8f8cbbp-129L },
        /* 1, 2 */
        { "atan2l", 0x8000000000000000p-63L, 0x8000000000000000p-62L,
          0xed63382b0dda7b45p-65L,
          0xdfc88bd978751a07p-130L },
        /* -1, 3 */
        { "atan2l", -0x8000000000000000p-63L, 0xc000000000000000p-62L,
          -0xa4bc7d1934f70924p-65L,
          -0xcd43f9522bed64f7p-132L },
        /* 1, -2 */
        { "atan2l", 0x8000000000000000p-63L, -0x8000000000000000p-62L,
          0xab63739cbfad72ccp-62L,
          0xb64ece6f4aa65986p-129L },
        /* -3, -0.5 */
        { "atan2l", -0xc000000000000000p-62L, -0x8000000000000000p-64L,
          -0xde3372265e039fa1p-63L,
          0xfd9aee2ed5a3249ap-128L },
        /* 1e30, 1e-30: y/x huge */
        { "atan2l", 0xc9f2c9cd04674edfp36L, 0xa2425ff75e14fc32p-163L,
          0xc90fdaa22168c235p-63L,
          -0xece675d1fc8f8cbbp-129L },
        /* -1e30, -1e-30 */
        { "atan2l", -0xc9f2c9cd04674edfp36L, -0xa2425ff75e14fc32p-163L,
          -0xc90fdaa22168c235p-63L,
          0xece675d1fc8f8cbbp-129L },
        /* 1e-30, -1e30: y/x tiny, x negative */
        { "atan2l", 0xa2425ff75e14fc32p-163L, -0xc9f2c9cd04674edfp36L,
          0xc90fdaa22168c235p-62L,
          -0xece675d1fc8f8cbbp-128L },
        /* -1e-30, -1e30 */
        { "atan2l", -0xa2425ff75e14fc32p-163L, -0xc9f2c9cd04674edfp36L,
          -0xc90fdaa22168c235p-62L,
          0xece675d1fc8f8cbbp-128L },
        /* 1e-30, 1e30: y/x tiny, x positive */
        { "atan2l", 0xa2425ff75e14fc32p-163L, 0xc9f2c9cd04674edfp36L,
          0xcdb02555653131b6p-263L,
          0xa4390d701b657010p-328L },
#else
        /* 0x1p-60, x itself */
        { "asinl", 0x10000000000000000000000000000p-172L, 0.0L,
          0x10000000000000000000000000000p-172L,
          0x15555555555555555555555555555p-295L },
        /* -0x1p-40, x itself on x86_64, the polynomial on arm64 */
        { "asinl", -0x10000000000000000000000000000p-152L, 0.0L,
          -0x1000000000000000000002aaaaaabp-152L,
          0x15555555555550888888888888889p-266L },
        /* 0.3 */
        { "asinl", 0x13333333333333333333333333333p-114L, 0.0L,
          0x1380159e14f6feb6fd88b9bdfca98p-114L,
          0x14bfbadefe1a85af8fca1c094f9acp-230L },
        /* -0.45 */
        { "asinl", -0x1cccccccccccccccccccccccccccdp-114L, 0.0L,
          -0x1ddf7bba8753cc7c9010a28ffcbdep-114L,
          -0x1607c471108b1b8e64f9bb508438cp-230L },
        /* 0.6, s split */
        { "asinl", 0x13333333333333333333333333333p-113L, 0.0L,
          0x14978fa3269ee12483350fe548afbp-113L,
          0x193dc7e10d13dd6573ce4290cccb2p-229L },
        /* -0.9 */
        { "asinl", -0x1cccccccccccccccccccccccccccdp-113L, 0.0L,
          -0x11ea93705fa171f4745bf745646d7p-112L,
          0x1e669e0c9738888d5d85375ece9e6p-226L },
        /* 0.97, close to 1 */
        { "asinl", 0x1f0a3d70a3d70a3d70a3d70a3d70ap-113L, 0.0L,
          0x15342538981ec82e0a4561bd5f0cfp-112L,
          -0x12da1a109629bc6c105b15c7e5315p-226L },
        /* -0.999 */
        { "asinl", -0x1ff7ced916872b020c49ba5e353f8p-113L, 0.0L,
          -0x186ac9ad18f803715d6b525cd80d9p-112L,
          0x1a8d551eac1de35ea52096b2c3daep-227L },
        /* 1 */
        { "asinl", 0x10000000000000000000000000000p-112L, 0.0L,
          0x1921fb54442d18469898cc51701b8p-112L,
          0x1cd129024e088a67cc74020bbea64p-227L },
        /* -1 */
        { "asinl", -0x10000000000000000000000000000p-112L, 0.0L,
          -0x1921fb54442d18469898cc51701b8p-112L,
          -0x1cd129024e088a67cc74020bbea64p-227L },
        /* 0x1p-120, pi/2 */
        { "acosl", 0x10000000000000000000000000000p-232L, 0.0L,
          0x1921fb54442d18469898cc51701b8p-112L,
          0x1c5129024e088a67cc74020bbea64p-227L },
        /* -0x1p-80, pi/2 on x86_64, the polynomial on arm64 */
        { "acosl", -0x10000000000000000000000000000p-192L, 0.0L,
          0x1921fb54442d18469898dc51701b8p-112L,
          0x1cd129024e088a67cc74020bbea64p-227L },
        /* 0.3 */
        { "acosl", 0x13333333333333333333333333333p-114L, 0.0L,
          0x1441f5ecbeef5898d9369de1f0f12p-112L,
          0x1a3931a66e4539b1da7abe8a94b2ep-227L },
        /* -0.45 */
        { "acosl", -0x1cccccccccccccccccccccccccccdp-114L, 0.0L,
          0x104ced21730105b2de4e7a7ab7a58p-111L,
          -0x1036ef37c7f309133376634518695p-226L },
        /* -0.6, x below -0.5 */
        { "acosl", -0x13333333333333333333333333333p-113L, 0.0L,
          0x11b6e192ebbe446c6d19aa220a39bp-111L,
          -0x1cdf65056eb27e3ed6986d500e270p-227L },
        /* -0.999 */
        { "acosl", -0x1ff7ced916872b020c49ba5e353f8p-113L, 0.0L,
          0x18c66280ae928ddbfb020f5724149p-111L,
          -0x1f6f0b071785563db62b2529c14d3p-225L },
        /* 0.6, x above 0.5 */
        { "acosl", 0x13333333333333333333333333333p-113L, 0.0L,
          0x1dac670561bb4f68adfc88bd97875p-113L,
          0x1681b70a0ac3930e6f8071678b737p-227L },
        /* 0.999 */
        { "acosl", 0x1ff7ced916872b020c49ba5e353f8p-113L, 0.0L,
          0x16e634e566a29aa765af3e9301beep-117L,
          -0x14303be0bb324731cd6ce82fafdc4p-232L },
        /* -1 */
        { "acosl", -0x10000000000000000000000000000p-112L, 0.0L,
          0x1921fb54442d18469898cc51701b8p-111L,
          0x1cd129024e088a67cc74020bbea64p-226L },
        /* 0x1p-60, x itself */
        { "atanl", 0x10000000000000000000000000000p-172L, 0.0L,
          0x10000000000000000000000000000p-172L,
          -0x15555555555555555555555555555p-294L },
        /* -0x1p-40, x itself on x86_64, the polynomial on arm64 */
        { "atanl", -0x10000000000000000000000000000p-152L, 0.0L,
          -0x1ffffffffffffffffffff55555555p-153L,
          -0x1555555555556eeeeeeeeeeeeeeefp-267L },
        /* 0.3 */
        { "atanl", 0x13333333333333333333333333333p-114L, 0.0L,
          0x12a73a661eaf05e31ded6aab2eddfp-114L,
          0x1a0394cd5b104c7090ebe795e17b4p-229L },
        /* 0.5, atan(1/2) + atan(t) */
        { "atanl", 0x10000000000000000000000000000p-113L, 0.0L,
          0x1dac670561bb4f68adfc88bd97875p-114L,
          0x1a06dc282b0e4c39be01c59e2dcddp-230L },
        /* -1, atan(1) + atan(t) */
        { "atanl", -0x10000000000000000000000000000p-112L, 0.0L,
          -0x1921fb54442d18469898cc51701b8p-113L,
          -0x1cd129024e088a67cc74020bbea64p-228L },
        /* 2, atan(3/2) + atan(t) */
        { "atanl", 0x10000000000000000000000000000p-111L, 0.0L,
          0x11b6e192ebbe446c6d19aa220a39bp-112L,
          -0x19beca0add64fc7dad30daa01c4e0p-229L },
        /* -10, pi/2 + atan(t) */
        { "atanl", -0x14000000000000000000000000000p-109L, 0.0L,
          -0x1789bd2c16005382eabf0cd4b6aaep-112L,
          -0x15e8ac666bf086f4de4139ab63d99p-226L },
        /* 1e10 */
        { "atanl", 0x12a05f20000000000000000000000p-79L, 0.0L,
          0x1921fb543d4de05022a95da37adc1p-112L,
          0x16e6b22b00016364856ccd80b6112p-226L },
        /* 0x1p70, pi/2 on x86_64, pi/2 + atan(t) on arm64 */
        { "atanl", 0x10000000000000000000000000000p-42L, 0.0L,
          0x1921fb54442d18469858cc51701b8p-112L,
          0x1cd129024e088a67cc74020bc950ep-227L },
        /* -0x1p120, pi/2 */
        { "atanl", -0x10000000000000000000000000000p8L, 0.0L,
          -0x1921fb54442d18469898cc51701b8p-112L,
          -0x1c5129024e088a67cc74020bbea64p-227L },
        /* 0.5, 1: atanl() */
        { "atan2l", 0x10000000000000000000000000000p-113L,
          0x10000000000000000000000000000p-112L,
          0x1dac670561bb4f68adfc88bd97875p-114L,
          0x1a06dc282b0e4c39be01c59e2dcddp-230L },
        /* 2, +0 */
        { "atan2l", 0x10000000000000000000000000000p-111L, 0.0L,
          0x1921fb54442d18469898cc51701b8p-112L,
          0x1cd129024e088a67cc74020bbea64p-227L },
        /* -2, -0 */
        { "atan2l", -0x10000000000000000000000000000p-111L, -0.0L,
          -0x1921fb54442d18469898cc51701b8p-112L,
          -0x1cd129024e088a67cc74020bbea64p-227L },
        /* 1, 2 */
        { "atan2l", 0x10000000000000000000000000000p-112L,
          0x10000000000000000000000000000p-111L,
          0x1dac670561bb4f68adfc88bd97875p-114L,
          0x1a06dc282b0e4c39be01c59e2dcddp-230L },
        /* -1, 3 */
        { "atan2l", -0x10000000000000000000000000000p-112L,
          0x18000000000000000000000000000p-111L,
          -0x14978fa3269ee12483350fe548afbp-114L,
          -0x164f71f84344f7595cf390a43332cp-228L },
        /* 1, -2 */
        { "atan2l", 0x10000000000000000000000000000p-112L,
          -0x10000000000000000000000000000p-111L,
          0x156c6e7397f5ae5982d93b39bd2aap-111L,
          -0x1a67a2601a542d2de7b60d27121b5p-225L },
        /* -3, -0.5 */
        { "atan2l", -0x18000000000000000000000000000p-111L,
          -0x10000000000000000000000000000p-113L,
          -0x1bc66e44cbc073f41026511d12a5dp-112L,
          0x124cc06ed8a2fd7efd6349ed32579p-227L },
        /* 1e30, 1e-30: y/x huge */
        { "atan2l", 0x193e5939a08ce9dbd480000000000p-13L,
          0x14484bfeebc29f863424b06f3529ap-212L,
          0x1921fb54442d18469898cc51701b8p-112L,
          0x1cd129024e088a67cc74013e0e80ep-227L },
        /* -1e30, -1e-30 */
        { "atan2l", -0x193e5939a08ce9dbd480000000000p-13L,
          -0x14484bfeebc29f863424b06f3529ap-212L,
          -0x1921fb54442d18469898cc51701b8p-112L,
          -0x1cd129024e088a67cc7402d96ecb9p-227L },
        /* 1e-30, -1e30: y/x tiny, x negative */
        { "atan2l", 0x14484bfeebc29f863424b06f3529ap-212L,
          -0x193e5939a08ce9dbd480000000000p-13L,
          0x1921fb54442d18469898cc51701b8p-111L,
          0x1cd129024e088a67cc7401a4e6939p-226L },
        /* -1e-30, -1e30 */
        { "atan2l", -0x14484bfeebc29f863424b06f3529ap-212L,
          -0x193e5939a08ce9dbd480000000000p-13L,
          -0x1921fb54442d18469898cc51701b8p-111L,
          -0x1cd129024e088a67cc7401a4e6939p-226L },
        /* 1e-30, 1e30: y/x tiny, x positive */
        { "atan2l", 0x14484bfeebc29f863424b06f3529ap-212L,
          0x193e5939a08ce9dbd480000000000p-13L,
          0x19b604aaaca62636c6f25e825960dp-312L,
          -0x13dd8171e81870d36b560cd0da8e4p-428L },
#endif
    };
    static const long5_special_t specials[] = {
        { "asinl", 1, LDBL_TRUE_MIN, 0.0L, LDBL_TRUE_MIN, LC, 0 },
        { "asinl", 2, 0.0L, 0.0L, 0.0L, LI, 0 },
        { "asinl", 2, -0.0L, 0.0L, -0.0L, LI, 0 },
        { "asinl", 3, 2.0L, 0.0L, NAN, LC, FE_INVALID },
        { "asinl", 3, -1.5L, 0.0L, NAN, LC, FE_INVALID },
        { "asinl", 3, INFINITY, 0.0L, NAN, LC, FE_INVALID },
        { "asinl", 3, -INFINITY, 0.0L, NAN, LC, FE_INVALID },
        { "asinl", 4, NAN, 0.0L, NAN, LC, 0 },
        { "acosl", 2, 1.0L, 0.0L, 0.0L, LI, 0 },
        { "acosl", 3, 1.5L, 0.0L, NAN, LC, FE_INVALID },
        { "acosl", 3, -2.0L, 0.0L, NAN, LC, FE_INVALID },
        { "acosl", 3, INFINITY, 0.0L, NAN, LC, FE_INVALID },
        { "acosl", 3, -INFINITY, 0.0L, NAN, LC, FE_INVALID },
        { "acosl", 4, NAN, 0.0L, NAN, LC, 0 },
        { "atanl", 2, 0.0L, 0.0L, 0.0L, LI, 0 },
        { "atanl", 2, -0.0L, 0.0L, -0.0L, LI, 0 },
        { "atanl", 3, INFINITY, 0.0L, M_PI_2l, LC, 0 },
        { "atanl", 3, -INFINITY, 0.0L, -M_PI_2l, LC, 0 },
        { "atanl", 4, NAN, 0.0L, NAN, LC, 0 },
        { "atan2l", 2, 0.0L, 1.0L, 0.0L, LI, 0 },
        { "atan2l", 2, -0.0L, 2.0L, -0.0L, LI, 0 },
        { "atan2l", 2, 0.0L, 0.0L, 0.0L, LI, 0 },
        { "atan2l", 2, -0.0L, 0.0L, -0.0L, LI, 0 },
        { "atan2l", 2, -0.0L, INFINITY, -0.0L, LI, 0 },
        { "atan2l", 3, 0.0L, -0.0L, M_PIl, LC, 0 },
        { "atan2l", 3, -0.0L, -0.0L, -M_PIl, LC, 0 },
        { "atan2l", 3, 0.0L, -1.0L, M_PIl, LC, 0 },
        { "atan2l", 3, -0.0L, -INFINITY, -M_PIl, LC, 0 },
        { "atan2l", 4, INFINITY, 3.0L, M_PI_2l, LC, 0 },
        { "atan2l", 4, -INFINITY, -3.0L, -M_PI_2l, LC, 0 },
        { "atan2l", 4, INFINITY, 0.0L, M_PI_2l, LC, 0 },
        { "atan2l", 4, -INFINITY, -0.0L, -M_PI_2l, LC, 0 },
        { "atan2l", 5, 3.0L, INFINITY, 0.0L, LI, 0 },
        { "atan2l", 5, -3.0L, INFINITY, -0.0L, LI, 0 },
        { "atan2l", 6, 3.0L, -INFINITY, M_PIl, LC, 0 },
        { "atan2l", 6, -3.0L, -INFINITY, -M_PIl, LC, 0 },
        { "atan2l", 7, INFINITY, INFINITY, M_PI_4l, LC, 0 },
        { "atan2l", 7, -INFINITY, INFINITY, -M_PI_4l, LC, 0 },
        { "atan2l", 8, INFINITY, -INFINITY, LONG_3PI_4, LC, 0 },
        { "atan2l", 8, -INFINITY, -INFINITY, -LONG_3PI_4, LC, 0 },
        { "atan2l", 9, NAN, 1.0L, NAN, LC, 0 },
        { "atan2l", 9, 1.0L, NAN, NAN, LC, 0 },
        { "atan2l", 9, NAN, NAN, NAN, LC, 0 },
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long5_case_t *c = &cases[i];
        long double got = call_long5(c->name, c->a, c->b);
        long double err = fabsl((got - c->hi) - c->lo) /
            ldexpl(1.0L, ilogbl(c->hi) - (LDBL_MANT_DIG - 1));

        long_id(c->name, id, sizeof(id));
        (void) snprintf(what, sizeof(what), "%s(%La, %La) within %g ulp",
                        c->name, c->a, c->b, MAX_ULP);
        check_hlr(id, 1, what,
                  (err <= (long double) MAX_ULP) ? TRUE : FALSE);
    }
    for (i = 0U; i < (sizeof(specials) / sizeof(specials[0])); i++) {
        const long5_special_t *c = &specials[i];
        long double got;
        int32_t raised;

        long_id(c->name, id, sizeof(id));
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_long5(c->name, c->a, c->b);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(%La, %La) special case %u",
                        c->name, c->a, c->b, (unsigned int) i);
        check_hlr(id, c->hlr, what,
                  (same_long(got, c->result) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
}

/* Calls sinhl(), coshl() or tanhl(), as name says, with x. */
static long double call_long6(const char *name, long double x)
{
    long double result;

    if (strcmp(name, "sinhl") == 0) {
        result = sinhl(x);
    } else if (strcmp(name, "coshl") == 0) {
        result = coshl(x);
    } else {
        result = tanhl(x);
    }
    return result;
}

/*
 * The long double functions of S4.5c3 (sinhl(), coshl(), tanhl()), in the
 * cases of test_long4(): HLR 01, each within MAX_ULP ulp of the exact value
 * at arguments that take each path of the function in the long double format
 * (x itself or 1, the polynomial, __k_hexpl() with divl() or not, __hexpl(),
 * 1 - tiny), and the special values of the other HLRs, with the overflows.
 */
static void test_long6(void)
{
    static const long4_case_t cases[] = {
#if defined(__x86_64__)
        /* 0x1p-70, x itself */
        { "sinhl", 0x8000000000000000p-133L,
          0x8000000000000000p-133L,
          0xaaaaaaaaaaaaaaabp-276L },
        /* -0x1p-40, x itself on x86_64, the polynomial on arm64 */
        { "sinhl", -0x8000000000000000p-103L,
          -0x8000000000000000p-103L,
          -0xaaaaaaaaaaaaaaabp-186L },
        /* 0.3, the polynomial */
        { "sinhl", 0x999999999999999ap-65L,
          0x9bea157aa5c932ffp-65L,
          0xb1245f0238e7a6e4p-131L },
        /* -0.9 */
        { "sinhl", -0xe666666666666666p-64L,
          -0x8364e66adb57be98p-63L,
          -0xde01badbb7bc5153p-129L },
        /* 1, __k_hexpl() */
        { "sinhl", 0x8000000000000000p-63L,
          0x966cfe2275cc12d4p-63L,
          0x92521fc193ff5731p-134L },
        /* -2.5 */
        { "sinhl", -0xa000000000000000p-62L,
          -0xc19b466d85b696a0p-61L,
          0xd05b8ad30e70209fp-130L },
        /* 30 */
        { "sinhl", 0xf000000000000000p-59L,
          0x9b823857614764f4p-21L,
          0xf8807738dcda8010p-87L },
        /* -63.9 */
        { "sinhl", -0xff9999999999999ap-58L,
          -0x91d64684b01d4611p28L,
          0xd5847849135763bep-41L },
        /* 64, __hexpl() */
        { "sinhl", 0x8000000000000000p-57L,
          0xa12cc167acbe6903p28L,
          -0xc70a92c493f3a2a8p-39L },
        /* -1000 */
        { "sinhl", -0xfa00000000000000p-54L,
          -0xcf391bcd76b9d6c0p1378L,
          -0xac567f5468a3ff05p1312L },
        /* 11356.5, close to the overflow */
        { "sinhl", 0xb172000000000000p-50L,
          0xfa13dba329dd768dp16319L,
          -0x98b7f4cf72115809p16254L },
        /* 0x1p-70, 1 */
        { "coshl", 0x8000000000000000p-133L,
          0x8000000000000000p-63L,
          0x8000000000000000p-204L },
        /* -0x1p-40, 1 on x86_64, the polynomial on arm64 */
        { "coshl", -0x8000000000000000p-103L,
          0x8000000000000000p-63L,
          0x8000000000000000p-144L },
        /* 0.5, the polynomial */
        { "coshl", 0x8000000000000000p-64L,
          0x90560c3157468323p-63L,
          -0xfb8b61f3effe2ee6p-129L },
        /* -0.99 */
        { "coshl", -0xfd70a3d70a3d70a4p-64L,
          0xc405191d203907dcp-63L,
          -0xd0fc7e546ce15958p-128L },
        /* 1, __k_hexpl() */
        { "coshl", 0x8000000000000000p-63L,
          0xc583aa8ecfaa8261p-63L,
          0xbd28100196a4f66bp-128L },
        /* -3 */
        { "coshl", -0xc000000000000000p-62L,
          0xa11524beb0c2f252p-60L,
          -0xd3be155f3d70a80fp-126L },
        /* 50 */
        { "coshl", 0xc800000000000000p-58L,
          0x8c881f20405a2b32p8L,
          0xd7740cf8c5d8b4f4p-57L },
        /* 64, __hexpl() */
        { "coshl", 0x8000000000000000p-57L,
          0xa12cc167acbe6903p28L,
          -0xc70a92c493f3a2a8p-39L },
        /* -700 */
        { "coshl", -0xaf00000000000000p-54L,
          0xeca2efa7c7647118p945L,
          0xce49a1291b957451p879L },
        /* -11356.5, close to the overflow */
        { "coshl", -0xb172000000000000p-50L,
          0xfa13dba329dd768dp16319L,
          -0x98b7f4cf72115809p16254L },
        /* 0x1p-70, x itself */
        { "tanhl", 0x8000000000000000p-133L,
          0x8000000000000000p-133L,
          -0xaaaaaaaaaaaaaaabp-275L },
        /* -0x1p-40, x itself on x86_64, the polynomial on arm64 */
        { "tanhl", -0x8000000000000000p-103L,
          -0x8000000000000000p-103L,
          0xaaaaaaaaaaaaaaabp-185L },
        /* 0.1, the polynomial */
        { "tanhl", 0xcccccccccccccccdp-67L,
          0xcc1ebbcafa09cee0p-67L,
          -0xbf202d8049dbd32dp-134L },
        /* -0.24 */
        { "tanhl", -0xf5c28f5c28f5c28fp-66L,
          -0xf125cc3a759cc293p-66L,
          0xff37d721c969941ap-131L },
        /* 0.25, divl() */
        { "tanhl", 0x8000000000000000p-65L,
          0xfacbf534d0e42f8ap-66L,
          -0xa728e27b8d637f37p-131L },
        /* -1 */
        { "tanhl", -0x8000000000000000p-63L,
          -0xc2f7d5a8a79ca2acp-64L,
          -0xc657c527884e9fccp-130L },
        /* 1.4 */
        { "tanhl", 0xb333333333333333p-63L,
          0xe2a667d67d08be4ep-64L,
          -0xd7f0457fae86e841p-129L },
        /* 1.5, 1 - 1/(e^2x/2 + 1/2) */
        { "tanhl", 0xc000000000000000p-63L,
          0xe7b7cbc36fabbb07p-64L,
          -0xc48ab947388cc0b4p-129L },
        /* -5 */
        { "tanhl", -0xa000000000000000p-61L,
          -0xfffa0cb346f889a8p-64L,
          -0xb7186cb572c9bb8cp-136L },
        /* 39.5 */
        { "tanhl", 0x9e00000000000000p-58L,
          0x8000000000000000p-63L,
          -0x826d268a2948c60fp-176L },
        /* 40, 1 - tiny */
        { "tanhl", 0xa000000000000000p-58L,
          0x8000000000000000p-63L,
          -0xbfecba69b9722438p-178L },
        /* -1e4 */
        { "tanhl", -0x9c40000000000000p-50L,
          -0x8000000000000000p-63L,
          0.0L },
#else
        /* 0x1p-70, x itself */
        { "sinhl", 0x10000000000000000000000000000p-182L,
          0x10000000000000000000000000000p-182L,
          0x15555555555555555555555555555p-325L },
        /* -0x1p-40, x itself on x86_64, the polynomial on arm64 */
        { "sinhl", -0x10000000000000000000000000000p-152L,
          -0x1000000000000000000002aaaaaabp-152L,
          0x15555555555554ccccccccccccccdp-266L },
        /* 0.3, the polynomial */
        { "sinhl", 0x13333333333333333333333333333p-114L,
          0x137d42af54b9265fd827c5777f709p-114L,
          0x1a86a25d79bc08840bb5786777925p-228L },
        /* -0.9 */
        { "sinhl", -0x1cccccccccccccccccccccccccccdp-113L,
          -0x106c9ccd5b6af7d3101c05d5cff3bp-112L,
          -0x15e2ec9355c8ee8ca1a6bfe44cccdp-228L },
        /* 1, __k_hexpl() */
        { "sinhl", 0x10000000000000000000000000000p-112L,
          0x12cd9fc44eb9825a80249487f0650p-112L,
          -0x1519dec3be6df2de7372227f83315p-231L },
        /* -2.5 */
        { "sinhl", -0x14000000000000000000000000000p-111L,
          -0x183368cdb0b6d2d3ff2fa4752cf19p-110L,
          0x104f40568afd5a3c3bfddbfa87428p-229L },
        /* 30 */
        { "sinhl", 0x1e000000000000000000000000000p-108L,
          0x1370470aec28ec9e87c403b9c6e6dp-70L,
          0x10020eaa5f9f4d124abc5231be50ep-184L },
        /* -63.9 */
        { "sinhl", -0x1ff33333333333333333333333333p-107L,
          -0x123ac8d09603a8c04c7ccd1250282p-21L,
          -0x13d4f85aa79a80ffc9a74ef946d6bp-138L },
        /* 64, __hexpl() */
        { "sinhl", 0x10000000000000000000000000000p-106L,
          0x1425982cf597cd205ce3d5b4edb03p-21L,
          0x1756054bd2bbe34ab2e668d9e016ep-137L },
        /* -1000 */
        { "sinhl", -0x1f400000000000000000000000000p-103L,
          -0x19e72379aed73ad80562b3faa3452p1329L,
          0x1f60aadf3602e98db0c4e6fa832c3p1207L },
        /* 11356.5, close to the overflow */
        { "sinhl", 0x162e4000000000000000000000000p-99L,
          0x1f427b74653baed1967480b308defp16270L,
          -0x160223206c103358565f2d5062d90p16156L },
        /* 0x1p-70, 1 */
        { "coshl", 0x10000000000000000000000000000p-182L,
          0x10000000000000000000000000000p-112L,
          0x10000000000000000000000000000p-253L },
        /* -0x1p-40, 1 on x86_64, the polynomial on arm64 */
        { "coshl", -0x10000000000000000000000000000p-152L,
          0x10000000000000000000080000000p-112L,
          0x15555555555555555555560b60b61p-277L },
        /* 0.5, the polynomial */
        { "coshl", 0x10000000000000000000000000000p-113L,
          0x120ac1862ae8d0645823a4f060801p-112L,
          -0x1773133327848e0656f536b48d0bap-228L },
        /* -0.99 */
        { "coshl", -0x1fae147ae147ae147ae147ae147aep-113L,
          0x1880a323a40720fb6ff81d1b2e0b1p-112L,
          -0x109e515f2755c8b6fccf7dc6b5284p-230L },
        /* 1, __k_hexpl() */
        { "coshl", 0x10000000000000000000000000000p-112L,
          0x18b07551d9f5504c2bd28100196a5p-112L,
          -0x132ac280e44611deae7628566d2b1p-229L },
        /* -3 */
        { "coshl", -0x18000000000000000000000000000p-111L,
          0x1422a497d6185e4a39620f5506148p-109L,
          -0x1501e901ceea761eb11859883f440p-223L },
        /* 50 */
        { "coshl", 0x19000000000000000000000000000p-107L,
          0x119103e4080b45664d7740cf8c5d9p-41L,
          -0x12c2fd6edd7a86c06fb876af7db93p-155L },
        /* 64, __hexpl() */
        { "coshl", 0x10000000000000000000000000000p-106L,
          0x1425982cf597cd205ce3d5b4edb03p-21L,
          0x1756054bd2bbe34ab47d062112353p-137L },
        /* -700 */
        { "coshl", -0x15e00000000000000000000000000p-103L,
          0x1d945df4f8ec8e2306724d0948dcbp896L,
          -0x1175da54822239fe99738a58b0b15p782L },
        /* -11356.5, close to the overflow */
        { "coshl", -0x162e4000000000000000000000000p-99L,
          0x1f427b74653baed1967480b308defp16270L,
          -0x160223206c103358565f2d5062d90p16156L },
        /* 0x1p-70, x itself */
        { "tanhl", 0x10000000000000000000000000000p-182L,
          0x10000000000000000000000000000p-182L,
          -0x15555555555555555555555555555p-324L },
        /* -0x1p-40, x itself on x86_64, the polynomial on arm64 */
        { "tanhl", -0x10000000000000000000000000000p-152L,
          -0x1ffffffffffffffffffff55555555p-153L,
          -0x15555555555566666666666666666p-267L },
        /* 0.1, the polynomial */
        { "tanhl", 0x1999999999999999999999999999ap-116L,
          0x1983d7795f4139dbf6ad5f637e736p-116L,
          -0x10bec201795bebfe0c8844a304c4bp-233L },
        /* -0.24 */
        { "tanhl", -0x1eb851eb851eb851eb851eb851eb8p-115L,
          -0x1e24b9874eb398525aee13b2eee12p-115L,
          0x1e625a4cfa98225d531da82498968p-230L },
        /* 0.25, divl() */
        { "tanhl", 0x10000000000000000000000000000p-114L,
          0x1f597ea69a1c85f1358d71d84729dp-115L,
          -0x1fcdc7b17568497c6b0101e448e81p-229L },
        /* -1 */
        { "tanhl", -0x10000000000000000000000000000p-112L,
          -0x185efab514f394558632be293c427p-113L,
          -0x13f98af3361eb8d011100ad8f6695p-227L },
        /* 1.4 */
        { "tanhl", 0x16666666666666666666666666666p-112L,
          0x1c54ccfacfa117c9b545457b24a3cp-113L,
          0x1aac8085c9bb1d8474bc9eb50b64ap-228L },
        /* 1.5, 1 - 1/(e^2x/2 + 1/2) */
        { "tanhl", 0x18000000000000000000000000000p-112L,
          0x1cf6f9786df57760d3b7546b8c773p-113L,
          0x1fa5d9f73ea12265c394a5dc696dap-228L },
        /* -5 */
        { "tanhl", -0x14000000000000000000000000000p-110L,
          -0x1fff419668df11350016e30d96ae6p-113L,
          0x1b2239d9133835f16151af2da20ccp-227L },
        /* 39.5 */
        { "tanhl", 0x13c00000000000000000000000000p-107L,
          0x1ffffffffffffffffffffffffffffp-113L,
          -0x136934514a46307b4f446954808c9p-231L },
        /* 40, 1 - tiny */
        { "tanhl", 0x14000000000000000000000000000p-107L,
          0x10000000000000000000000000000p-112L,
          -0x17fd974d372e4486f72358acdd126p-227L },
        /* -1e4 */
        { "tanhl", -0x13880000000000000000000000000p-99L,
          -0x10000000000000000000000000000p-112L,
          0.0L },
#endif
    };
    static const long4_special_t specials[] = {
        { "sinhl", 1, LDBL_TRUE_MIN, LDBL_TRUE_MIN, LC, 0 },
        { "sinhl", 2, 0.0L, 0.0L, LI, 0 },
        { "sinhl", 2, -0.0L, -0.0L, LI, 0 },
        { "sinhl", 3, INFINITY, INFINITY, LC, 0 },
        { "sinhl", 3, -INFINITY, -INFINITY, LC, 0 },
        { "sinhl", 4, NAN, NAN, LC, 0 },
        { "sinhl", 5, 11357.2167L, INFINITY, LC, FE_OVERFLOW },
        { "sinhl", 5, -11357.25L, -INFINITY, LC, FE_OVERFLOW },
        { "sinhl", 5, LDBL_MAX, INFINITY, LC, FE_OVERFLOW },
        { "sinhl", 5, -LDBL_MAX, -INFINITY, LC, FE_OVERFLOW },
        { "coshl", 1, -LDBL_TRUE_MIN, 1.0L, LC, 0 },
        { "coshl", 2, 0.0L, 1.0L, LC, 0 },
        { "coshl", 2, -0.0L, 1.0L, LC, 0 },
        { "coshl", 3, INFINITY, INFINITY, LC, 0 },
        { "coshl", 3, -INFINITY, INFINITY, LC, 0 },
        { "coshl", 4, NAN, NAN, LC, 0 },
        { "coshl", 5, 11357.2167L, INFINITY, LC, FE_OVERFLOW },
        { "coshl", 5, -11357.25L, INFINITY, LC, FE_OVERFLOW },
        { "coshl", 5, -LDBL_MAX, INFINITY, LC, FE_OVERFLOW },
        { "tanhl", 1, LDBL_MAX, 1.0L, LC, 0 },
        { "tanhl", 1, -LDBL_TRUE_MIN, -LDBL_TRUE_MIN, LC, 0 },
        { "tanhl", 2, 0.0L, 0.0L, LI, 0 },
        { "tanhl", 2, -0.0L, -0.0L, LI, 0 },
        { "tanhl", 3, INFINITY, 1.0L, LI, 0 },
        { "tanhl", 3, -INFINITY, -1.0L, LI, 0 },
        { "tanhl", 4, NAN, NAN, LC, 0 },
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long4_case_t *c = &cases[i];
        long double got = call_long6(c->name, c->x);
        long double err = fabsl((got - c->hi) - c->lo) /
            ldexpl(1.0L, ilogbl(c->hi) - (LDBL_MANT_DIG - 1));

        long_id(c->name, id, sizeof(id));
        (void) snprintf(what, sizeof(what), "%s(%La) within %g ulp",
                        c->name, c->x, MAX_ULP);
        check_hlr(id, 1, what,
                  (err <= (long double) MAX_ULP) ? TRUE : FALSE);
    }
    for (i = 0U; i < (sizeof(specials) / sizeof(specials[0])); i++) {
        const long4_special_t *c = &specials[i];
        long double got;
        int32_t raised;

        long_id(c->name, id, sizeof(id));
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_long6(c->name, c->x);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(%La) special case %u",
                        c->name, c->x, (unsigned int) i);
        check_hlr(id, c->hlr, what,
                  (same_long(got, c->result) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
}

/* Calls expl(), expm1l() or exp2l(), as name says, with x. */
static long double call_long7(const char *name, long double x)
{
    long double result;

    if (strcmp(name, "expl") == 0) {
        result = expl(x);
    } else if (strcmp(name, "expm1l") == 0) {
        result = expm1l(x);
    } else {
        result = exp2l(x);
    }
    return result;
}

/*
 * The long double functions of S4.5d1 (expl(), expm1l(), exp2l()), in the
 * cases of test_long4(): HLR 01, each within MAX_ULP ulp of the exact value
 * at arguments that take each path of the function in the long double format
 * (1 + x or x itself, the polynomials, each case of the power of 2 k), and
 * the special values of the other HLRs, with the overflows and underflows to
 * 0.
 */
static void test_long7(void)
{
    static const long4_case_t cases[] = {
#if defined(__x86_64__)
        /* 0x1p-120, 1 + x */
        { "expl", 0x8000000000000000p-183L,
          0x8000000000000000p-63L,
          0x8000000000000000p-183L },
        /* -0x1p-80, 1 + x on x86_64, __k_expl() on arm64 */
        { "expl", -0x8000000000000000p-143L,
          0x8000000000000000p-63L,
          -0x8000000000000000p-143L },
        /* 0.5 */
        { "expl", 0x8000000000000000p-64L,
          0xd3094c70f034de4cp-63L,
          -0xd201054920cc064ep-128L },
        /* -1 */
        { "expl", -0x8000000000000000p-63L,
          0xbc5ab1b16779be35p-65L,
          0xeb7b1e0a4153e437p-130L },
        /* 10 */
        { "expl", 0xa000000000000000p-60L,
          0xac14ee7ca82afcf8p-49L,
          0xfd5180ada2699175p-115L },
        /* -700 */
        { "expl", -0xaf00000000000000p-54L,
          0x8a79587dc983f856p-1073L,
          -0xd3cb530430c9c4d6p-1140L },
        /* 9000, |x| from 8192 on */
        { "expl", 0x8ca0000000000000p-50L,
          0x98c93388338521c5p12921L,
          0x832035b2b5bb4bffp12856L },
        /* -9000 */
        { "expl", -0x8ca0000000000000p-50L,
          0xd67851727c4d2d20p-13048L,
          0xe955343a57ef8940p-13113L },
        /* 11356.52, k = LDBL_MAX_EXP */
        { "expl", 0xb172147ae147ae14p-50L,
          0xff212516b14a9f13p16320L,
          0xe508d44d25ce3522p16251L },
        /* -11354.9, k below LDBL_MIN_EXP */
        { "expl", -0xb16b99999999999ap-50L,
          0xa24028d898ed971fp-16445L,
          0.0L },
        /* -0x1p-120, x itself */
        { "expm1l", -0x8000000000000000p-183L,
          -0x8000000000000000p-183L,
          0x8000000000000000p-304L },
        /* 0x1p-80, x itself on x86_64, the polynomial on arm64 */
        { "expm1l", 0x8000000000000000p-143L,
          0x8000000000000000p-143L,
          0x8000000000000000p-224L },
        /* 0.1, the polynomial (D on arm64) */
        { "expm1l", 0xcccccccccccccccdp-67L,
          0xd763d9ad0069cd7cp-67L,
          0x94b76e01445065a6p-132L },
        /* -0.1, the polynomial (C on arm64) */
        { "expm1l", -0xcccccccccccccccdp-67L,
          -0xc2e4998ab5315ff6p-67L,
          0xc1abbbd357edc507p-132L },
        /* 0.01 */
        { "expm1l", 0xa3d70a3d70a3d70ap-70L,
          0xa4a974bc8899f3f9p-70L,
          0xcaa91ad8a5ed59afp-136L },
        /* -0.005, ix below LDBL_EXP_BIAS - 7 */
        { "expm1l", -0xa3d70a3d70a3d70ap-71L,
          -0xa36e5b60b5d43b52p-71L,
          0x8e15784c65cc6689p-136L },
        /* 0.2, k = 0 */
        { "expm1l", 0xcccccccccccccccdp-66L,
          0xe2b767962b233a06p-66L,
          -0xae7818f744618b7bp-132L },
        /* -0.5, k = -1 */
        { "expm1l", -0x8000000000000000p-64L,
          -0xc974d039069f6018p-65L,
          -0xa62972ab3cc8a260p-130L },
        /* -10, k below -7 */
        { "expm1l", -0xa000000000000000p-60L,
          -0xfffd0650c953706dp-64L,
          0xa716c91d542621ccp-129L },
        /* 2 */
        { "expm1l", 0x8000000000000000p-62L,
          0xcc7325c6a6ed6e62p-61L,
          -0xc5c45df949754458p-126L },
        /* -3 */
        { "expm1l", -0xc000000000000000p-62L,
          -0xf341279998a7a89bp-64L,
          -0xb7d9fcdc6f7ef300p-129L },
        /* 50 */
        { "expm1l", 0xc800000000000000p-58L,
          0x8c881f20405a2b32p9L,
          0xd6740cf8c5d8b4f4p-56L },
        /* 100 */
        { "expm1l", 0xc800000000000000p-57L,
          0x9a4a54d8b8dfa566p81L,
          0x89424cc890a194d1p14L },
        /* 200 */
        { "expm1l", 0xc800000000000000p-56L,
          0xb9fb0753cfadca2bp225L,
          0xbc6af1e9977fbe19p160L },
        /* -100, tiny - 1 on x86_64 */
        { "expm1l", -0xc800000000000000p-57L,
          -0x8000000000000000p-63L,
          0xd460f8a7157ae57ap-208L },
        /* 11356.52, k = LDBL_MAX_EXP */
        { "expm1l", 0xb172147ae147ae14p-50L,
          0xff212516b14a9f13p16320L,
          0xe508d44d25ce3522p16251L },
        /* 0x1p-120, 1 + x */
        { "exp2l", 0x8000000000000000p-183L,
          0x8000000000000000p-63L,
          0xb17217f7d1cf79acp-184L },
        /* 0x1p-70, 1 + x on x86_64, the table on arm64 */
        { "exp2l", 0x8000000000000000p-133L,
          0x8000000000000000p-63L,
          0xb17217f7d1cf79acp-134L },
        /* 0.3 */
        { "exp2l", 0x999999999999999ap-65L,
          0x9d9623dffc19470ep-63L,
          -0xa6be6fced1dd8577p-132L },
        /* -0.7 */
        { "exp2l", -0xb333333333333333p-64L,
          0x9d9623dffc19470ep-64L,
          -0xa6be6fced1dd8577p-133L },
        /* 10.5 */
        { "exp2l", 0xa800000000000000p-60L,
          0xb504f333f9de6484p-53L,
          0xb2fb1366ea957d3ep-118L },
        /* -100.25 */
        { "exp2l", -0xc880000000000000p-57L,
          0xd744fccad69d6af4p-164L,
          0xe69a2ee640b4ff78p-230L },
        /* 15000 */
        { "exp2l", 0xea60000000000000p-50L,
          0x8000000000000000p14937L,
          0.0L },
        /* 16383.9, k = LDBL_MAX_EXP */
        { "exp2l", 0xffff99999999999ap-50L,
          0xeedb4008bd58a0fbp16320L,
          0xda98f76d6b7271e8p16255L },
        /* -16381.7, k below LDBL_MIN_EXP */
        { "exp2l", -0xfff6cccccccccccdp-50L,
          0x9d9623dffc194198p-16445L,
          0.0L },
#else
        /* 0x1p-120, 1 + x */
        { "expl", 0x10000000000000000000000000000p-232L,
          0x10000000000000000000000000000p-112L,
          0x10000000000000000000000000000p-232L },
        /* -0x1p-80, 1 + x on x86_64, __k_expl() on arm64 */
        { "expl", -0x10000000000000000000000000000p-192L,
          0x1fffffffffffffffffffe00000000p-113L,
          0x1ffffffffffffffffffff55555555p-274L },
        /* 0.5 */
        { "expl", 0x10000000000000000000000000000p-113L,
          0x1a61298e1e069bc972dfefab6df34p-112L,
          -0x193826b83a4fb3d2e298eed00dbe7p-230L },
        /* -1 */
        { "expl", -0x10000000000000000000000000000p-112L,
          0x178b56362cef37c6aeb7b1e0a4154p-114L,
          -0x1bc8959fe9552a4e23333f6d18bd7p-230L },
        /* 10 */
        { "expl", 0x14000000000000000000000000000p-109L,
          0x15829dcf95055f9f07ea8c056d135p-98L,
          -0x1ba2acf4656b467890672e10f2272p-213L },
        /* -700 */
        { "expl", -0x15e00000000000000000000000000p-103L,
          0x114f2b0fb9307f0abcb0d2b3ef3cep-1122L,
          -0x1c4d67296b9542699d0f16d87f928p-1236L },
        /* 9000, |x| from 8192 on */
        { "expl", 0x11940000000000000000000000000p-99L,
          0x131926710670a438a832035b2b5bbp12872L,
          0x12ffd95a087271bdcc2a2ab57dcd9p12758L },
        /* -9000 */
        { "expl", -0x11940000000000000000000000000p-99L,
          0x1acf0a2e4f89a5a40e955343a57f0p-13097L,
          -0x1dafeb053ee81e5725f46edc801edp-13211L },
        /* 11356.52, k = LDBL_MAX_EXP */
        { "expl", 0x162e428f5c28f5c28f5c28f5c28f6p-99L,
          0x1fe424a2d62957b6135ef99195d71p16271L,
          0x1dc7d11efd20b22305f561170c58fp16156L },
        /* -11354.9, k below LDBL_MIN_EXP */
        { "expl", -0x162d7333333333333333333333333p-99L,
          0x1448051b131db4eb05c763d1262d6p-16494L,
          0.0L },
        /* -0x1p-120, x itself */
        { "expm1l", -0x10000000000000000000000000000p-232L,
          -0x10000000000000000000000000000p-232L,
          0x10000000000000000000000000000p-353L },
        /* 0x1p-80, x itself on x86_64, the polynomial on arm64 */
        { "expm1l", 0x10000000000000000000000000000p-192L,
          0x10000000000000000000080000000p-192L,
          0x155555555555555555555aaaaaaabp-355L },
        /* 0.1, the polynomial (D on arm64) */
        { "expm1l", 0x1999999999999999999999999999ap-116L,
          0x1aec7b35a00d39af8238c09856ab2p-116L,
          -0x1a1d074793b36b9c9bc1ce74a27d4p-233L },
        /* -0.1, the polynomial (C on arm64) */
        { "expm1l", -0x1999999999999999999999999999ap-116L,
          -0x185c933156a62bfeae1ac7f0d3122p-116L,
          0x11c9b6fce10cadf96e882695d922fp-231L },
        /* 0.01 */
        { "expm1l", 0x147ae147ae147ae147ae147ae147bp-119L,
          0x14952e9791133e7f2e171fbbd191cp-119L,
          -0x1ac012d922b5535725922293550aap-234L },
        /* -0.005, ix below LDBL_EXP_BIAS - 7 */
        { "expm1l", -0x147ae147ae147ae147ae147ae147bp-120L,
          -0x146dcb6c16ba876a3ec2eea8f1466p-120L,
          -0x1c5a4fe07c276b3b4ae07bd8072cdp-234L },
        /* 0.2, k = 0 */
        { "expm1l", 0x1999999999999999999999999999ap-115L,
          0x1c56ecf2c5646740b2bb19c5bbfe6p-115L,
          -0x1a6f824b0ca3554f6e48c998bc2d6p-230L },
        /* -0.5, k = -1 */
        { "expm1l", -0x10000000000000000000000000000p-113L,
          -0x192e9a0720d3ec030a62972ab3cc9p-114L,
          0x1767e347bf8ad0e80abbce4ae9586p-228L },
        /* -10, k below -7 */
        { "expm1l", -0x14000000000000000000000000000p-109L,
          -0x1fffa0ca192a6e0d958e936e2abdap-113L,
          0x10e5f2bdf1d29cb282668b9a7147dp-228L },
        /* 2 */
        { "expm1l", 0x10000000000000000000000000000p-111L,
          0x198e64b8d4ddadcc33a3ba206b68bp-110L,
          -0x1115ee1461426c377814a61288688p-224L },
        /* -3 */
        { "expm1l", -0x18000000000000000000000000000p-111L,
          -0x1e6824f33314f5136b7d9fcdc6f7fp-113L,
          0x1a00e822b8e7370c631851dc89ee4p-230L },
        /* 50 */
        { "expm1l", 0x19000000000000000000000000000p-107L,
          0x119103e4080b45664d6740cf8c5d9p-40L,
          -0x12c2fd6f17c581696bc8f45db912ap-154L },
        /* 100 */
        { "expm1l", 0x19000000000000000000000000000p-106L,
          0x13494a9b171bf4acc225093322428p32L,
          0x194d115b7184fcd71450909eb331ap-82L },
        /* 200 */
        { "expm1l", 0x19000000000000000000000000000p-105L,
          0x173f60ea79f5b9456bc6af1e99780p176L,
          -0x1079ab09e09c3a38576fa9250ac33p62L },
        /* -100, tiny - 1 on x86_64 */
        { "expm1l", -0x19000000000000000000000000000p-106L,
          -0x10000000000000000000000000000p-112L,
          0x1a8c1f14e2af5caf3dd91375c74fdp-257L },
        /* 11356.52, k = LDBL_MAX_EXP */
        { "expm1l", 0x162e428f5c28f5c28f5c28f5c28f6p-99L,
          0x1fe424a2d62957b6135ef99195d71p16271L,
          0x1dc7d11efd20b22305f561170c58fp16156L },
        /* 0x1p-120, 1 + x */
        { "exp2l", 0x10000000000000000000000000000p-232L,
          0x10000000000000000000000000000p-112L,
          0x162e42fefa39ef35793c7673007e6p-233L },
        /* 0x1p-70, 1 + x on x86_64, the table on arm64 */
        { "exp2l", 0x10000000000000000000000000000p-182L,
          0x1000000000000000002c5c85fdf47p-112L,
          0x1ef35795b363100012464908d9b80p-227L },
        /* 0.3 */
        { "exp2l", 0x13333333333333333333333333333p-114L,
          0x13b2c47bff8328e1bc9e2e1a51f2bp-112L,
          0x19e921c14615002ddb891ce72c5dap-226L },
        /* -0.7 */
        { "exp2l", -0x16666666666666666666666666666p-113L,
          0x13b2c47bff8328e1bc9e2e1a51f2cp-113L,
          -0x186f7cf15dc1e73ab9a061669aa3ep-227L },
        /* 10.5 */
        { "exp2l", 0x15000000000000000000000000000p-109L,
          0x16a09e667f3bcc908b2fb1366ea95p-102L,
          0x1f4f8eb7b05d449dd426768bd642cp-216L },
        /* -100.25 */
        { "exp2l", -0x19100000000000000000000000000p-106L,
          0x1ae89f995ad3ad5e8734d1773205ap-213L,
          0x1fef0eb99d7a9102c58b5ae09d6d0p-327L },
        /* 15000 */
        { "exp2l", 0x1d4c0000000000000000000000000p-99L,
          0x10000000000000000000000000000p14888L,
          0.0L },
        /* 16383.9, k = LDBL_MAX_EXP */
        { "exp2l", 0x1ffff333333333333333333333333p-99L,
          0x1ddb680117ab120da0b8b120e0b0ep16271L,
          0x1b3ca804c35c6ebfb7787137d7452p16157L },
        /* -16381.7, k below LDBL_MIN_EXP */
        { "exp2l", -0x1ffed99999999999999999999999ap-99L,
          0x13b2c47bff8328e1bc9e2e1a5143fp-16494L,
          0.0L },
#endif
    };
    static const long4_special_t specials[] = {
        { "expl", 1, -12000.0L, 0.0L, LC, 0 },
        { "expl", 1, -LDBL_MAX, 0.0L, LC, 0 },
        { "expl", 2, 0.0L, 1.0L, LI, 0 },
        { "expl", 2, -0.0L, 1.0L, LI, 0 },
        { "expl", 3, INFINITY, INFINITY, LC, 0 },
        { "expl", 4, -INFINITY, 0.0L, LC, 0 },
        { "expl", 5, NAN, NAN, LC, 0 },
        { "expl", 6, 11357.0L, INFINITY, LC, FE_OVERFLOW },
        { "expl", 6, LDBL_MAX, INFINITY, LC, FE_OVERFLOW },
        { "expm1l", 1, -LDBL_MAX, -1.0L, LC, 0 },
        { "expm1l", 1, -200.0L, -1.0L, LC, 0 },
        { "expm1l", 2, 0.0L, 0.0L, LI, 0 },
        { "expm1l", 2, -0.0L, -0.0L, LI, 0 },
        { "expm1l", 3, INFINITY, INFINITY, LC, 0 },
        { "expm1l", 4, -INFINITY, -1.0L, LC, 0 },
        { "expm1l", 5, NAN, NAN, LC, 0 },
        { "expm1l", 6, 11357.0L, INFINITY, LC, FE_OVERFLOW },
        { "expm1l", 6, LDBL_MAX, INFINITY, LC, FE_OVERFLOW },
        { "exp2l", 1, -17000.0L, 0.0L, LC, 0 },
        { "exp2l", 2, 0.0L, 1.0L, LI, 0 },
        { "exp2l", 2, -0.0L, 1.0L, LI, 0 },
        { "exp2l", 3, INFINITY, INFINITY, LC, 0 },
        { "exp2l", 4, -INFINITY, 0.0L, LC, 0 },
        { "exp2l", 5, NAN, NAN, LC, 0 },
        { "exp2l", 6, 16384.0L, INFINITY, LC, FE_OVERFLOW },
        { "exp2l", 6, LDBL_MAX, INFINITY, LC, FE_OVERFLOW },
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long4_case_t *c = &cases[i];
        long double got = call_long7(c->name, c->x);
        long double err = fabsl((got - c->hi) - c->lo) /
            ldexpl(1.0L, ilogbl(c->hi) - (LDBL_MANT_DIG - 1));

        long_id(c->name, id, sizeof(id));
        (void) snprintf(what, sizeof(what), "%s(%La) within %g ulp",
                        c->name, c->x, MAX_ULP);
        check_hlr(id, 1, what,
                  (err <= (long double) MAX_ULP) ? TRUE : FALSE);
    }
    for (i = 0U; i < (sizeof(specials) / sizeof(specials[0])); i++) {
        const long4_special_t *c = &specials[i];
        long double got;
        int32_t raised;

        long_id(c->name, id, sizeof(id));
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_long7(c->name, c->x);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(%La) special case %u",
                        c->name, c->x, (unsigned int) i);
        check_hlr(id, c->hlr, what,
                  (same_long(got, c->result) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
}

/* Calls logl(), log10l(), log2l() or log1pl(), as name says, with x. */
static long double call_long8(const char *name, long double x)
{
    long double result;

    if (strcmp(name, "logl") == 0) {
        result = logl(x);
    } else if (strcmp(name, "log10l") == 0) {
        result = log10l(x);
    } else if (strcmp(name, "log2l") == 0) {
        result = log2l(x);
    } else {
        result = log1pl(x);
    }
    return result;
}

/*
 * The long double functions of S4.5d2 (logl(), log10l(), log2l(),
 * log1pl()), in the cases of test_long4(): HLR 01, each within MAX_ULP ulp
 * of the exact value at arguments that take each path of the function in the
 * long double format (a subnormal argument, near 1, the cases of log1pl()),
 * and the special values of the other HLRs, with their exceptions.
 */
static void test_long8(void)
{
    static const long4_case_t cases[] = {
#if defined(__x86_64__)
        /* 0x1p-16400, subnormal */
        { "logl", 0x8000000000000000p-16463L,
          -0xb19e747dcfc3ed8ap-50L,
          -0xd358b213a7cfcdb4p-116L },
        /* 0.5 */
        { "logl", 0x8000000000000000p-64L,
          -0xb17217f7d1cf79acp-64L,
          0xd871319ff0342543p-130L },
        /* 0.9, k = -1 */
        { "logl", 0xe666666666666666p-64L,
          -0xd7c74108520aeb77p-67L,
          0xd10a58a380e5f00cp-132L },
        /* 1 - 0x1p-30 */
        { "logl", 0xfffffffc00000000p-64L,
          -0x8000000100000003p-93L,
          0xaaaaaa9aaaaaaa77p-158L },
        /* 1 + 0x1p-40 */
        { "logl", 0x8000000000800000p-63L,
          0xffffffffff800000p-104L,
          0xaaaaaaaaaa2aaaabp-185L },
        /* 1.5 */
        { "logl", 0xc000000000000000p-63L,
          0xcf991f65fcc25f96p-65L,
          -0x9728990bfadde7e6p-130L },
        /* 3 */
        { "logl", 0xc000000000000000p-62L,
          0x8c9f53d5681854bbp-63L,
          0xa4198d55053b7cb6p-128L },
        /* 1e10 */
        { "logl", 0x9502f90000000000p-30L,
          0xb834f1551552d71dp-59L,
          -0xb626e89338f0669ap-124L },
        /* 0x1.8p13000 */
        { "logl", 0xc000000000000000p12937L,
          0x8ccd4676c125b8efp-50L,
          0xb6f0d2dd9458b478p-116L },
        /* 0x1p-16400, subnormal */
        { "log10l", 0x8000000000000000p-16463L,
          -0x9a4722ab9d0eeb96p-51L,
          -0xeb5a7804ecfee139p-116L },
        /* 0.3 */
        { "log10l", 0x999999999999999ap-65L,
          -0x85db61a6c0a80bddp-64L,
          0xac57585c872d052ap-129L },
        /* 1 + 0x1p-50 */
        { "log10l", 0x8000000000002000p-63L,
          0xde5bd8a9372855cap-115L,
          -0x8b72f86ab8b9c141p-180L },
        /* 7 */
        { "log10l", 0xe000000000000000p-61L,
          0xd858585bc661f94bp-64L,
          0xd25ff1500bfb45b4p-129L },
        /* 0x1.3p1000 */
        { "log10l", 0x9800000000000000p937L,
          0x968d647e08cb5057p-55L,
          -0xbe738448f1b8c1ebp-125L },
        /* 0x1p-16400, subnormal */
        { "log2l", 0x8000000000000000p-16463L,
          -0x8020000000000000p-49L,
          0.0L },
        /* 0.7 */
        { "log2l", 0xb333333333333333p-64L,
          -0x83bb1144b3e890c6p-64L,
          -0xc6d962061caa53d4p-129L },
        /* 1 - 0x1p-60 */
        { "log2l", 0xfffffffffffffff0p-64L,
          -0xb8aa3b295c17f0c2p-123L,
          0xf84c4fc96c4676b7p-188L },
        /* 5 */
        { "log2l", 0xa000000000000000p-61L,
          0x949a784bcd1b8afep-62L,
          0x9257edfe9b5fb69ap-127L },
        /* 0x1.3p1000 */
        { "log2l", 0x9800000000000000p937L,
          0xfa0fde0b5c813405p-54L,
          0x8ea366629e13bcd8p-121L },
        /* 0x1p-120, x itself */
        { "log1pl", 0x8000000000000000p-183L,
          0x8000000000000000p-183L,
          -0x8000000000000000p-304L },
        /* -0x1p-70, x itself on x86_64 */
        { "log1pl", -0x8000000000000000p-133L,
          -0x8000000000000000p-133L,
          -0x8000000000000000p-204L },
        /* 0x1p-100, 1 + x rounded to 1 (fixed on arm64) */
        { "log1pl", 0x8000000000000000p-163L,
          0x8000000000000000p-163L,
          -0x8000000000000000p-264L },
        /* 1e-10 */
        { "log1pl", 0xdbe6fecebdedd5bfp-97L,
          0xdbe6fece8eb493a6p-97L,
          -0xb7f5f5dbf62fc018p-164L },
        /* -0.3 */
        { "log1pl", -0x999999999999999ap-65L,
          -0xb69e192709fa762ap-65L,
          0x82957afec7adcfc5p-133L },
        /* -0.999 */
        { "log1pl", -0xffbe76c8b4395810p-64L,
          -0xdd0c54cc7ffd01f2p-61L,
          -0xbf0482828879667bp-126L },
        /* 0.5 */
        { "log1pl", 0x8000000000000000p-64L,
          0xcf991f65fcc25f96p-65L,
          -0x9728990bfadde7e6p-130L },
        /* 1, f_lo = 1 */
        { "log1pl", 0x8000000000000000p-63L,
          0xb17217f7d1cf79acp-64L,
          -0xd871319ff0342543p-130L },
        /* 100 */
        { "log1pl", 0xc800000000000000p-57L,
          0x93af1138ddd185f2p-61L,
          -0xe4c34d60226f332dp-127L },
        /* 0x1p200, f_lo = 0 on x86_64 */
        { "log1pl", 0x8000000000000000p137L,
          0x8aa122b99bea170ep-56L,
          0xd6e7913b0c5742e4p-122L },
        /* 0x1p300, f_lo = 0 */
        { "log1pl", 0x8000000000000000p237L,
          0xcff1b41669df2295p-56L,
          0xa12dacec4941722bp-121L },
#else
        /* 0x1p-16400, subnormal */
        { "logl", 0x10000000000000000000000000000p-16512L,
          -0x1633ce8fb9f87db1469ac5909d3e8p-99L,
          0x19262679001187954749d520cabd4p-215L },
        /* 0.5 */
        { "logl", 0x10000000000000000000000000000p-113L,
          -0x162e42fefa39ef35793c7673007e6p-113L,
          0x12a17e1979b31ace93a4ebe5d148fp-229L },
        /* 0.9, k = -1 */
        { "logl", 0x1cccccccccccccccccccccccccccdp-113L,
          -0x1af8e8210a415d6e61283e0400d51p-116L,
          -0x163237d5e366ea2809e9110bfe0d0p-231L },
        /* 1 - 0x1p-30 */
        { "logl", 0x1fffffff800000000000000000000p-113L,
          -0x10000000200000005555555655555p-142L,
          -0x15622222224ccccccd5f15f16115fp-256L },
        /* 1 + 0x1p-40 */
        { "logl", 0x10000000001000000000000000000p-112L,
          0x1ffffffffff0000000000aaaaaaabp-153L,
          -0x1575555555553bbbbbbbbbd111111p-267L },
        /* 1.5 */
        { "logl", 0x18000000000000000000000000000p-112L,
          0x19f323ecbf984bf2b68d766f40522p-114L,
          0x1819f483fecd151f5f0ace2b5e3b1p-230L },
        /* 3 */
        { "logl", 0x18000000000000000000000000000p-111L,
          0x1193ea7aad030a976a4198d55053bp-112L,
          0x1f2d6f8510b66df8237c0f65fbba9p-226L },
        /* 1e10 */
        { "logl", 0x12a05f20000000000000000000000p-79L,
          0x17069e2aa2aa5ae3949d9176cc710p-108L,
          -0x19a672660be3d7854456eda42ceecp-222L },
        /* 0x1.8p13000 */
        { "logl", 0x18000000000000000000000000000p12888L,
          0x1199a8ced824b71de5b78696eca2cp-99L,
          0x168ef3417c95f03d4056209a38a9fp-213L },
        /* 0x1p-16400, subnormal */
        { "log10l", 0x10000000000000000000000000000p-16512L,
          -0x1348e45573a1dd72ceb5a7804ecffp-100L,
          0x1ec6f69247dd15ba3073467df27b0p-216L },
        /* 0.3 */
        { "log10l", 0x13333333333333333333333333333p-114L,
          -0x10bb6c34d815017b9e7e5e2bef2eep-113L,
          -0x16484618a920afe1020e22503f750p-229L },
        /* 1 + 0x1p-50 */
        { "log10l", 0x10000000000004000000000000000p-112L,
          0x1bcb7b1526e50ab93748d07954746p-164L,
          0x1f5fa55e27308a31ef27a78032071p-279L },
        /* 7 */
        { "log10l", 0x1c000000000000000000000000000p-110L,
          0x1b0b0b0b78cc3f296d25ff1500bfbp-113L,
          0x116d0049a7949d23648a4e48fd571p-227L },
        /* 0x1.3p1000 */
        { "log10l", 0x13000000000000000000000000000p888L,
          0x12d1ac8fc1196a0adfa0c63ddb872p-104L,
          0x1cf855f1a5fcdf4d85882cc913e66p-219L },
        /* 0x1p-16400, subnormal */
        { "log2l", 0x10000000000000000000000000000p-16512L,
          -0x10040000000000000000000000000p-98L,
          0.0L },
        /* 0.7 */
        { "log2l", 0x16666666666666666666666666666p-113L,
          -0x10776228967d1218bf3cdb0b245b4p-113L,
          -0x173902ca4f16212d6f70e9bdd1b17p-227L },
        /* 1 - 0x1p-60 */
        { "log2l", 0x1ffffffffffffffe0000000000000p-113L,
          -0x171547652b82fe18307b3b03693bap-172L,
          0x1dadc92a6b2fe8d8e29ef74414b1cp-286L },
        /* 5 */
        { "log2l", 0x14000000000000000000000000000p-110L,
          0x12934f0979a3715fc9257edfe9b60p-111L,
          -0x12599349d500e4262958b724a9bfcp-225L },
        /* 0x1.3p1000 */
        { "log2l", 0x13000000000000000000000000000p888L,
          0x1f41fbc16b902680a23a8d998a785p-103L,
          -0x10ca0db30a91252b56f94aa609c77p-219L },
        /* 0x1p-120, x itself */
        { "log1pl", 0x10000000000000000000000000000p-232L,
          0x10000000000000000000000000000p-232L,
          -0x10000000000000000000000000000p-353L },
        /* -0x1p-70, x itself on x86_64 */
        { "log1pl", -0x10000000000000000000000000000p-182L,
          -0x10000000000000000020000000000p-182L,
          -0x15555555555555555595555555555p-324L },
        /* 0x1p-100, 1 + x rounded to 1 (fixed on arm64) */
        { "log1pl", 0x10000000000000000000000000000p-212L,
          0x1fffffffffffffffffffffffff000p-213L,
          0x15555555555555555555555554555p-414L },
        /* 1e-10 */
        { "log1pl", 0x1b7cdfd9d7bdbab7d6ae6881cb511p-146L,
          0x1b7cdfd9d1d69274b3ce90aa5f78fp-146L,
          -0x11a671a17d28fc307de115e3169c5p-260L },
        /* -0.3 */
        { "log1pl", -0x13333333333333333333333333333p-114L,
          -0x16d3c324e13f4ec52cb1b077b94c1p-114L,
          0x13d7cd10c742eedb00a5d0e2c5fd2p-229L },
        /* -0.999 */
        { "log1pl", -0x1ff7ced916872b020c49ba5e353f8p-113L,
          -0x1ba18a998fffa0444bf0482828891p-110L,
          -0x1e7aa7afc6ed8f19eb2b8b5260060p-226L },
        /* 0.5 */
        { "log1pl", 0x10000000000000000000000000000p-113L,
          0x19f323ecbf984bf2b68d766f40522p-114L,
          0x1819f483fecd151f5f0ace2b5e3b1p-230L },
        /* 1, f_lo = 1 */
        { "log1pl", 0x10000000000000000000000000000p-112L,
          0x162e42fefa39ef35793c7673007e6p-113L,
          -0x12a17e1979b31ace93a4ebe5d148fp-229L },
        /* 100 */
        { "log1pl", 0x19000000000000000000000000000p-106L,
          0x1275e2271bba30be38d9e594feec8p-110L,
          0x199a63a9388d68679c9104ec83afep-224L },
        /* 0x1p200, f_lo = 0 on x86_64 */
        { "log1pl", 0x10000000000000000000000000000p88L,
          0x11542457337d42e1c6b73c89d862cp-105L,
          -0x17a38aa0f9c4fb3c58d6361262e04p-219L },
        /* 0x1p300, f_lo = 0 */
        { "log1pl", 0x10000000000000000000000000000p188L,
          0x19fe3682cd3be452aa12dacec4941p-105L,
          0x1c8ab00e895887257abeaee3abafap-219L },
#endif
    };
    static const long4_special_t specials[] = {
        { "logl", 2, 1.0L, 0.0L, LI, 0 },
        { "logl", 3, 0.0L, -INFINITY, LC, FE_DIVBYZERO },
        { "logl", 3, -0.0L, -INFINITY, LC, FE_DIVBYZERO },
        { "logl", 4, -1.0L, NAN, LC, FE_INVALID },
        { "logl", 4, -INFINITY, NAN, LC, FE_INVALID },
        { "logl", 5, INFINITY, INFINITY, LC, 0 },
        { "logl", 6, NAN, NAN, LC, 0 },
        { "log10l", 2, 1.0L, 0.0L, LC, 0 },
        { "log10l", 3, 0.0L, -INFINITY, LC, FE_DIVBYZERO },
        { "log10l", 3, -0.0L, -INFINITY, LC, FE_DIVBYZERO },
        { "log10l", 4, -LDBL_TRUE_MIN, NAN, LC, FE_INVALID },
        { "log10l", 4, -INFINITY, NAN, LC, FE_INVALID },
        { "log10l", 5, INFINITY, INFINITY, LC, 0 },
        { "log10l", 6, NAN, NAN, LC, 0 },
        { "log2l", 2, 1.0L, 0.0L, LC, 0 },
        { "log2l", 3, 0.0L, -INFINITY, LC, FE_DIVBYZERO },
        { "log2l", 3, -0.0L, -INFINITY, LC, FE_DIVBYZERO },
        { "log2l", 4, -2.0L, NAN, LC, FE_INVALID },
        { "log2l", 4, -INFINITY, NAN, LC, FE_INVALID },
        { "log2l", 5, INFINITY, INFINITY, LC, 0 },
        { "log2l", 6, NAN, NAN, LC, 0 },
        { "log1pl", 1, LDBL_TRUE_MIN, LDBL_TRUE_MIN, LC, 0 },
        { "log1pl", 2, 0.0L, 0.0L, LI, 0 },
        { "log1pl", 2, -0.0L, -0.0L, LI, 0 },
        { "log1pl", 3, -1.0L, -INFINITY, LC, FE_DIVBYZERO },
        { "log1pl", 4, -2.0L, NAN, LC, FE_INVALID },
        { "log1pl", 4, -INFINITY, NAN, LC, FE_INVALID },
        { "log1pl", 5, INFINITY, INFINITY, LC, 0 },
        { "log1pl", 6, NAN, NAN, LC, 0 },
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long4_case_t *c = &cases[i];
        long double got = call_long8(c->name, c->x);
        long double err = fabsl((got - c->hi) - c->lo) /
            ldexpl(1.0L, ilogbl(c->hi) - (LDBL_MANT_DIG - 1));

        long_id(c->name, id, sizeof(id));
        (void) snprintf(what, sizeof(what), "%s(%La) within %g ulp",
                        c->name, c->x, MAX_ULP);
        check_hlr(id, 1, what,
                  (err <= (long double) MAX_ULP) ? TRUE : FALSE);
    }
    for (i = 0U; i < (sizeof(specials) / sizeof(specials[0])); i++) {
        const long4_special_t *c = &specials[i];
        long double got;
        int32_t raised;

        long_id(c->name, id, sizeof(id));
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_long8(c->name, c->x);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(%La) special case %u",
                        c->name, c->x, (unsigned int) i);
        check_hlr(id, c->hlr, what,
                  (same_long(got, c->result) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
}

/*
 * powl() (S4.5d3): HLR 01, within MAX_ULP ulp of the exact value at arguments
 * that take each path of the function in the long double format (x subnormal,
 * |y| tiny or large, x near 1, exact results and a midpoint, results near the
 * overflow and the underflow, the cases of y on arm64), its underflows to 0
 * and to a subnormal number, and the special values of the other HLRs, with
 * their exceptions (on x86_64 the signaling NaNs too).
 */
static void test_long9(void)
{
    static const long5_case_t cases[] = {
#if defined(__x86_64__)
        /* 1.5, 2.5 */
        { "powl", 0xc000000000000000p-63L, 0xa000000000000000p-62L,
          0xb05cfeb4522aa265p-62L,
          0xe170dae176804409p-129L },
        /* 0.7, -3.3 */
        { "powl", 0xb333333333333333p-64L, -0xd333333333333333p-62L,
          0xcfa966542a2c0808p-62L,
          -0xe302f8a98b59310ep-127L },
        /* 10, 100.25 */
        { "powl", 0xa000000000000000p-60L, 0xc880000000000000p-57L,
          0x8215508dd2eaa828p270L,
          0xd18de590260e8046p204L },
        /* 2.5, -10.5 */
        { "powl", 0xa000000000000000p-62L, -0xa800000000000000p-60L,
          0x8b1414cb7c43973fp-77L,
          0xe9c1312528cf184fp-142L },
        /* -3, 5: x negative, y odd, exact */
        { "powl", -0xc000000000000000p-62L, 0xa000000000000000p-61L,
          -0xf300000000000000p-56L,
          0.0L },
        /* -1.5, -7 */
        { "powl", -0xc000000000000000p-63L, -0xe000000000000000p-61L,
          -0xefbab407f5b2fa44p-68L,
          0xaf1d6181d079bccfp-133L },
        /* -2.5, 4: y even */
        { "powl", -0xa000000000000000p-62L, 0x8000000000000000p-61L,
          0x9c40000000000000p-58L,
          0.0L },
        /* -0.9, -1001: |x| < 1, y odd */
        { "powl", -0xe666666666666666p-64L, -0xfa40000000000000p-54L,
          -0x8e870a822d7d3e68p89L,
          0xc260178578743c64p23L },
        /* -1, 3: -1 (x special on arm64) */
        { "powl", -0x8000000000000000p-63L, 0xc000000000000000p-62L,
          -0x8000000000000000p-63L,
          0.0L },
        /* -1, 0x1p80: 1 */
        { "powl", -0x8000000000000000p-63L, 0x8000000000000000p17L,
          0x8000000000000000p-63L,
          0.0L },
        /* 9, 0.5: exact (sqrtl() on arm64) */
        { "powl", 0x9000000000000000p-60L, 0x8000000000000000p-64L,
          0xc000000000000000p-62L,
          0.0L },
        /* 2, 0.5 */
        { "powl", 0x8000000000000000p-62L, 0x8000000000000000p-64L,
          0xb504f333f9de6484p-63L,
          0xb2fb1366ea957d3ep-128L },
        /* 3, -1: 1/x on arm64 */
        { "powl", 0xc000000000000000p-62L, -0x8000000000000000p-63L,
          0xaaaaaaaaaaaaaaabp-65L,
          -0xaaaaaaaaaaaaaaabp-130L },
        /* 5, 1: x on arm64 */
        { "powl", 0xa000000000000000p-61L, 0x8000000000000000p-63L,
          0xa000000000000000p-61L,
          0.0L },
        /* 1.1, 2: x*x on arm64 */
        { "powl", 0x8ccccccccccccccdp-63L, 0x8000000000000000p-62L,
          0x9ae147ae147ae148p-63L,
          0xf5c28f5c28f5c290p-130L },
        /* 2, 10: exact */
        { "powl", 0x8000000000000000p-62L, 0xa000000000000000p-60L,
          0x8000000000000000p-53L,
          0.0L },
        /* 1.5, 3: exact */
        { "powl", 0xc000000000000000p-63L, 0xc000000000000000p-62L,
          0xd800000000000000p-62L,
          0.0L },
        /* 0x100000001, 2: a midpoint on x86_64 */
        { "powl", 0x8000000080000000p-31L, 0x8000000000000000p-62L,
          0x8000000100000000p1L,
          0x8000000000000000p-63L },
        /* 1 + 0x1p-40, 0x1p-30: 1 + y log2 x */
        { "powl", 0x8000000000800000p-63L, 0x8000000000000000p-93L,
          0x8000000000000000p-63L,
          0xffffffffff800000p-134L },
        /* 3, 0x1p-90: |y| below 0x1p-80 */
        { "powl", 0xc000000000000000p-62L, 0x8000000000000000p-153L,
          0x8000000000000000p-63L,
          0x8c9f53d5681854bbp-153L },
        /* 0.75, -0x1p-85 */
        { "powl", 0xc000000000000000p-64L, -0x8000000000000000p-148L,
          0x8000000000000000p-63L,
          0x934b1089a6dc93c2p-150L },
        /* 0x1p-16400, 0.7: x subnormal */
        { "powl", 0x8000000000000000p-16463L, 0xb333333333333333p-64L,
          0x8000000000000471p-11543L,
          -0xf459d19f9b234ee1p-11609L },
        /* 0x1.8p-16420, -0.001: x subnormal */
        { "powl", 0xc000000000000000p-16483L, -0x83126e978d4fdf3bp-73L,
          0xab2f700903770e80p-47L,
          -0xe06e36f600fbd90ap-113L },
        /* 2, 16383.5: near the overflow */
        { "powl", 0x8000000000000000p-62L, 0xfffe000000000000p-50L,
          0xb504f333f9de6484p16320L,
          0xb2fb1366ea957d3ep16255L },
        /* 2, -16300.5: far down, normal */
        { "powl", 0x8000000000000000p-62L, -0xfeb2000000000000p-50L,
          0xb504f333f9de6484p-16364L,
          0xb2fb1366ea957d3ep-16429L },
        /* 0.5, 16000.25 */
        { "powl", 0x8000000000000000p-64L, 0xfa01000000000000p-50L,
          0xd744fccad69d6af4p-16064L,
          0xe69a2ee640b4ff78p-16130L },
        /* 100, -2000.7 */
        { "powl", 0xc800000000000000p-57L, -0xfa16666666666666p-53L,
          0xc70a788c5ee2ca52p-13356L,
          -0xfbd1c2109446bba8p-13421L },
        /* 0x1p16000, 1.0234 */
        { "powl", 0x8000000000000000p15937L, 0x82fec56d5cfaacdap-63L,
          0xa8e5a29dca9b6779p16311L,
          0x9cb33a5f76e44b3ep16246L },
        /* 1 + 0x1p-60, 0x1p70: x near 1, |y| large */
        { "powl", 0x8000000000000008p-63L, 0x8000000000000000p7L,
          0x9fc169073a8cf91bp1414L,
          -0xb5d709bfec6f5d44p1346L },
        /* 1 - 0x1p-60, 0x1p70 */
        { "powl", 0xfffffffffffffff0p-64L, 0x8000000000000000p7L,
          0xcd1d09977435b2d4p-1541L,
          -0x9a61542ca31d8a31p-1607L },
        /* 1 + 0x1p-63, 0x1p60 */
        { "powl", 0x8000000000000001p-63L, 0x8000000000000000p-3L,
          0x910b022db7ae67cep-63L,
          0xc925c2f9727ff34fp-128L },
#else
        /* 1.5, 2.5 */
        { "powl", 0x18000000000000000000000000000p-112L,
          0x14000000000000000000000000000p-111L,
          0x160b9fd68a45544ca385c36b85da0p-111L,
          0x110256626d8396aae75d130d44015p-227L },
        /* 0.7, -3.3 */
        { "powl", 0x16666666666666666666666666666p-113L,
          -0x1a666666666666666666666666666p-111L,
          0x19f52cca85458100e0be7f5e8d23fp-111L,
          -0x1d85299a7af5260e5864ae04c6c50p-227L },
        /* 10, 100.25 */
        { "powl", 0x14000000000000000000000000000p-109L,
          0x19100000000000000000000000000p-106L,
          0x1042aa11ba5d5505068c6f2c81307p221L,
          0x1008cfe67893ec5f2ff46e02cb20cp107L },
        /* 2.5, -10.5 */
        { "powl", 0x14000000000000000000000000000p-111L,
          -0x15000000000000000000000000000p-109L,
          0x116282996f8872e7ee9c1312528cfp-126L,
          0x184e8d176a6321edad3477c655ec2p-242L },
        /* -3, 5: x negative, y odd, exact */
        { "powl", -0x18000000000000000000000000000p-111L,
          0x14000000000000000000000000000p-110L,
          -0x1e600000000000000000000000000p-105L,
          0.0L },
        /* -1.5, -7 */
        { "powl", -0x18000000000000000000000000000p-112L,
          -0x1c000000000000000000000000000p-110L,
          -0x1df75680feb65f48750e29e7e2f86p-117L,
          -0x10cc24fd4ec73a691d9d707d7bba4p-231L },
        /* -2.5, 4: y even */
        { "powl", -0x14000000000000000000000000000p-111L,
          0x10000000000000000000000000000p-110L,
          0x13880000000000000000000000000p-107L,
          0.0L },
        /* -0.9, -1001: |x| < 1, y odd */
        { "powl", -0x1cccccccccccccccccccccccccccdp-113L,
          -0x1f480000000000000000000000000p-103L,
          -0x11d0e15045afa7ae03d01a6e47d52p40L,
          0x1337af4c17b6c4033cace469f457bp-76L },
        /* -1, 3: -1 (x special on arm64) */
        { "powl", -0x10000000000000000000000000000p-112L,
          0x18000000000000000000000000000p-111L,
          -0x10000000000000000000000000000p-112L,
          0.0L },
        /* -1, 0x1p80: 1 */
        { "powl", -0x10000000000000000000000000000p-112L,
          0x10000000000000000000000000000p-32L,
          0x10000000000000000000000000000p-112L,
          0.0L },
        /* 9, 0.5: exact (sqrtl() on arm64) */
        { "powl", 0x12000000000000000000000000000p-109L,
          0x10000000000000000000000000000p-113L,
          0x18000000000000000000000000000p-111L,
          0.0L },
        /* 2, 0.5 */
        { "powl", 0x10000000000000000000000000000p-111L,
          0x10000000000000000000000000000p-113L,
          0x16a09e667f3bcc908b2fb1366ea95p-112L,
          0x1f4f8eb7b05d449dd426768bd642cp-226L },
        /* 3, -1: 1/x on arm64 */
        { "powl", 0x18000000000000000000000000000p-111L,
          -0x10000000000000000000000000000p-112L,
          0x15555555555555555555555555555p-114L,
          0x15555555555555555555555555555p-228L },
        /* 5, 1: x on arm64 */
        { "powl", 0x14000000000000000000000000000p-110L,
          0x10000000000000000000000000000p-112L,
          0x14000000000000000000000000000p-110L,
          0.0L },
        /* 1.1, 2: x*x on arm64 */
        { "powl", 0x1199999999999999999999999999ap-112L,
          0x10000000000000000000000000000p-111L,
          0x135c28f5c28f5c28f5c28f5c28f5dp-112L,
          0x147ae147ae147ae147ae147ae1480p-229L },
        /* 2, 10: exact */
        { "powl", 0x10000000000000000000000000000p-111L,
          0x14000000000000000000000000000p-109L,
          0x10000000000000000000000000000p-102L,
          0.0L },
        /* 1.5, 3: exact */
        { "powl", 0x18000000000000000000000000000p-112L,
          0x18000000000000000000000000000p-111L,
          0x1b000000000000000000000000000p-111L,
          0.0L },
        /* 0x100000001, 2: a midpoint on x86_64 */
        { "powl", 0x10000000100000000000000000000p-80L,
          0x10000000000000000000000000000p-111L,
          0x10000000200000001000000000000p-48L,
          0.0L },
        /* 1 + 0x1p-40, 0x1p-30: 1 + y log2 x */
        { "powl", 0x10000000001000000000000000000p-112L,
          0x10000000000000000000000000000p-142L,
          0x1000000000000000003fffffffffep-112L,
          0x1002aaaaaa9aa8aaaac00eac44442p-253L },
        /* 3, 0x1p-90: |y| below 0x1p-80 */
        { "powl", 0x18000000000000000000000000000p-111L,
          0x10000000000000000000000000000p-202L,
          0x10000000000000000000000464faap-112L,
          -0x154bf3d5a256f99ca116dc457d83cp-228L },
        /* 0.75, -0x1p-85 */
        { "powl", 0x18000000000000000000000000000p-113L,
          -0x10000000000000000000000000000p-197L,
          0x100000000000000000000024d2c42p-112L,
          0x134db92783beb768bf07d5c5c079ap-227L },
        /* 0x1p-16400, 0.7: x subnormal */
        { "powl", 0x10000000000000000000000000000p-16512L,
          0x16666666666666666666666666666p-113L,
          0x100000000000000000000000008e2p-11592L,
          -0x1e8b3a33f36e45bd52a4bd097de0ap-11706L },
        /* 0x1.8p-16420, -0.001: x subnormal */
        { "powl", 0x18000000000000000000000000000p-16532L,
          -0x10624dd2f1a9fbe76c8b439581062p-122L,
          0x1565ee01206ee1d0b3713917b67d1p-96L,
          0x1c0e4d2816e36c6cae8e5a25998c4p-210L },
        /* 2, 16383.5: near the overflow */
        { "powl", 0x10000000000000000000000000000p-111L,
          0x1fffc000000000000000000000000p-99L,
          0x16a09e667f3bcc908b2fb1366ea95p16271L,
          0x1f4f8eb7b05d449dd426768bd642cp16157L },
        /* 2, -16300.5: far down, normal */
        { "powl", 0x10000000000000000000000000000p-111L,
          -0x1fd64000000000000000000000000p-99L,
          0x16a09e667f3bcc908b2fb1366ea95p-16413L,
          0x1f4f8eb7b05d449dd426768bd642cp-16527L },
        /* 0.5, 16000.25 */
        { "powl", 0x10000000000000000000000000000p-113L,
          0x1f402000000000000000000000000p-99L,
          0x1ae89f995ad3ad5e8734d1773205ap-16113L,
          0x1fef0eb99d7a9102c58b5ae09d6d0p-16227L },
        /* 100, -2000.7 */
        { "powl", 0x19000000000000000000000000000p-106L,
          -0x1f42ccccccccccccccccccccccccdp-102L,
          0x18e14f118bdc57db8aa83f09d5db5p-13405L,
          0x1dcf7beae0da715ee41a199203a63p-13519L },
        /* 0x1p16000, 1.0234 */
        { "powl", 0x10000000000000000000000000000p15888L,
          0x105fd8adab9f559b3d07c84b5dcc6p-112L,
          0x151cb453b9536c45693a8476cab56p16262L,
          -0x1357e511e25aae396583095f11c71p16148L },
        /* 1 + 0x1p-60, 0x1p70: x near 1, |y| large */
        { "powl", 0x10000000000000010000000000000p-112L,
          0x10000000000000000000000000000p-42L,
          0x13f82d20e7519f235e9451ec80272p1365L,
          0x145782c5d051a9ba25a0ba561d2f8p1249L },
        /* 1 - 0x1p-60, 0x1p70 */
        { "powl", 0x1ffffffffffffffe0000000000000p-113L,
          0x10000000000000000000000000000p-42L,
          0x19a3a132ee86b65a7b2cf55e9ae71p-1590L,
          0x1d73cbcffda2418a34ffa871971f1p-1705L },
        /* 1 + 0x1p-112, 0x1p100: |y| above 1.4986e9, x near 1 */
        { "powl", 0x10000000000000000000000000001p-112L,
          0x10000000000000000000000000000p-12L,
          0x10010008002aab5557777d27df7e1p-112L,
          0x1e0cc45f2226891b21b39d7c53292p-228L },
#endif
    };
    /*
     * At a negative x and an odd y, the arm64 code tests the parity of y
     * with floorl(), which raises FE_INEXACT: those cases leave it out.
     */
    static const long5_special_t specials[] = {
        { "powl", 1, 2.0L, -20000.0L, 0.0L, LC, 0 },
        { "powl", 1, -2.0L, -20001.0L, -0.0L, LC, 0 },
        { "powl", 1, 2.0L, -16495.0L, 0.0L, LC, 0 },
        { "powl", 1, 0.5L, 0x1p80L, 0.0L, LC, 0 },
        { "powl", 1, -0.5L, 0x1p120L, 0.0L, LC, 0 },
        { "powl", 1, 0.75L, 0x1p127L, 0.0L, LC, 0 },
        { "powl", 1, 1.0L + LDBL_EPSILON, -0x1p127L, 0.0L, LC, 0 },
        { "powl", 1, 1.5L, -0x1p31L, 0.0L, LC, 0 },
        { "powl", 1, 0.25L, 0x1p31L, 0.0L, LC, 0 },
        /* 2^-16400, exact */
        { "powl", 1, 0x1p-100L, 164.0L, 0x1p-16400L, LC, 0 },
        { "powl", 2, NAN, 0.0L, 1.0L, LI, 0 },
        { "powl", 2, 3.0L, -0.0L, 1.0L, LI, 0 },
        { "powl", 2, INFINITY, 0.0L, 1.0L, LI, 0 },
        { "powl", 2, 0.0L, -0.0L, 1.0L, LI, 0 },
        { "powl", 3, 1.0L, NAN, 1.0L, LC, 0 },
        { "powl", 3, 1.0L, INFINITY, 1.0L, LC, 0 },
        { "powl", 3, 1.0L, -3.5L, 1.0L, LC, 0 },
        { "powl", 4, NAN, 2.0L, NAN, LC, 0 },
        { "powl", 4, 2.0L, NAN, NAN, LC, 0 },
        { "powl", 4, NAN, NAN, NAN, LC, 0 },
        { "powl", 4, -1.0L, NAN, NAN, LC, 0 },
        { "powl", 4, 0.0L, NAN, NAN, LC, 0 },
        { "powl", 5, -2.0L, 0.5L, NAN, LC, FE_INVALID },
        { "powl", 5, -3.0L, 1.25L, NAN, LC, FE_INVALID },
        { "powl", 5, -0.5L, -2.5L, NAN, LC, FE_INVALID },
        { "powl", 5, -1.0L, -2.5L, NAN, LC, FE_INVALID },
        { "powl", 6, 0.0L, -3.0L, INFINITY, LI, FE_DIVBYZERO },
        { "powl", 6, -0.0L, -3.0L, -INFINITY, LB, FE_DIVBYZERO },
        { "powl", 6, -0.0L, -1.0L, -INFINITY, LB, FE_DIVBYZERO },
        { "powl", 7, 0.0L, -2.0L, INFINITY, LI, FE_DIVBYZERO },
        { "powl", 7, -0.0L, -0.5L, INFINITY, LI, FE_DIVBYZERO },
        { "powl", 7, -0.0L, -4.0L, INFINITY, LI, FE_DIVBYZERO },
        { "powl", 8, 0.0L, -INFINITY, INFINITY, LI, 0 },
        { "powl", 8, -0.0L, -INFINITY, INFINITY, LI, 0 },
        { "powl", 9, 0.0L, 3.0L, 0.0L, LI, 0 },
        { "powl", 9, -0.0L, 3.0L, -0.0L, LB, 0 },
        { "powl", 9, -0.0L, 1.0L, -0.0L, LB, 0 },
        { "powl", 10, 0.0L, 2.0L, 0.0L, LI, 0 },
        { "powl", 10, -0.0L, 0.5L, 0.0L, LI, 0 },
        { "powl", 10, -0.0L, INFINITY, 0.0L, LI, 0 },
        { "powl", 10, -0.0L, 4.0L, 0.0L, LI, 0 },
        { "powl", 11, -1.0L, INFINITY, 1.0L, LI, 0 },
        { "powl", 11, -1.0L, -INFINITY, 1.0L, LI, 0 },
        { "powl", 12, 0.5L, -INFINITY, INFINITY, LI, 0 },
        { "powl", 12, -0.5L, -INFINITY, INFINITY, LI, 0 },
        { "powl", 13, 2.0L, -INFINITY, 0.0L, LI, 0 },
        { "powl", 13, -3.0L, -INFINITY, 0.0L, LI, 0 },
        { "powl", 14, 0.5L, INFINITY, 0.0L, LI, 0 },
        { "powl", 14, -0.25L, INFINITY, 0.0L, LI, 0 },
        { "powl", 15, 2.0L, INFINITY, INFINITY, LI, 0 },
        { "powl", 15, -1.5L, INFINITY, INFINITY, LI, 0 },
        { "powl", 16, -INFINITY, -3.0L, -0.0L, LB, 0 },
        { "powl", 16, INFINITY, -1.0L, 0.0L, LI, 0 },
        { "powl", 16, -INFINITY, -1.0L, -0.0L, LB, 0 },
        { "powl", 17, INFINITY, -2.0L, 0.0L, LI, 0 },
        { "powl", 17, -INFINITY, -0.5L, 0.0L, LI, 0 },
        { "powl", 17, -INFINITY, -INFINITY, 0.0L, LI, 0 },
        { "powl", 18, -INFINITY, 3.0L, -INFINITY, LB, 0 },
        { "powl", 18, INFINITY, 1.0L, INFINITY, LI, 0 },
        { "powl", 18, -INFINITY, 1.0L, -INFINITY, LB, 0 },
        { "powl", 19, -INFINITY, 2.0L, INFINITY, LI, 0 },
        { "powl", 19, -INFINITY, 0.5L, INFINITY, LI, 0 },
        { "powl", 19, INFINITY, INFINITY, INFINITY, LI, 0 },
        { "powl", 19, -INFINITY, INFINITY, INFINITY, LI, 0 },
        { "powl", 20, 2.0L, 20000.0L, INFINITY, LC, FE_OVERFLOW },
        { "powl", 20, -2.0L, 20001.0L, -INFINITY, LC, FE_OVERFLOW },
        { "powl", 20, 2.0L, 16384.0L, INFINITY, LC, FE_OVERFLOW },
        { "powl", 20, 10.0L, 5000.0L, INFINITY, LC, FE_OVERFLOW },
        { "powl", 20, 1.0L + 0x1p-60L, 0x1p80L, INFINITY, LC, FE_OVERFLOW },
        { "powl", 20, 1.0L + LDBL_EPSILON, 0x1p127L, INFINITY, LC,
          FE_OVERFLOW },
        { "powl", 20, 1.5L, 0x1p31L, INFINITY, LC, FE_OVERFLOW },
        { "powl", 20, 0.25L, -0x1p31L, INFINITY, LC, FE_OVERFLOW },
        { "powl", 20, 0.75L, -0x1p127L, INFINITY, LC, FE_OVERFLOW },
        { "powl", 20, -1.5L, 0x1p120L, INFINITY, LC, FE_OVERFLOW },
#if defined(__x86_64__)
        /* 2^-16400.5 rounded to a subnormal number */
        { "powl", 1, 2.0L, -16400.5L, 0x16a09e667f3cp-16445L, LI,
          FE_UNDERFLOW | FE_INEXACT },
        { "powl", 21, __builtin_nansl(""), 2.0L, NAN, LC, FE_INVALID },
        { "powl", 21, 2.0L, __builtin_nansl(""), NAN, LC, FE_INVALID },
        { "powl", 21, __builtin_nansl(""), 0.0L, NAN, LC, FE_INVALID },
        { "powl", 21, 1.0L, __builtin_nansl(""), NAN, LC, FE_INVALID },
        { "powl", 21, -2.0L, __builtin_nansl(""), NAN, LC, FE_INVALID },
        { "powl", 21, 0.0L, __builtin_nansl(""), NAN, LC, FE_INVALID },
        { "powl", 21, INFINITY, __builtin_nansl(""), NAN, LC,
          FE_INVALID },
#else
        /* 2^-16400.5 rounded to a subnormal number */
        { "powl", 1, 2.0L, -16400.5L,
          0x2d413cccfe779921165f626dp-16494L, LI,
          FE_UNDERFLOW | FE_INEXACT },
#endif
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long5_case_t *c = &cases[i];
        long double got = powl(c->a, c->b);
        long double err = fabsl((got - c->hi) - c->lo) /
            ldexpl(1.0L, ilogbl(c->hi) - (LDBL_MANT_DIG - 1));

        long_id(c->name, id, sizeof(id));
        (void) snprintf(what, sizeof(what), "%s(%La, %La) within %g ulp",
                        c->name, c->a, c->b, MAX_ULP);
        check_hlr(id, 1, what,
                  (err <= (long double) MAX_ULP) ? TRUE : FALSE);
    }
    for (i = 0U; i < (sizeof(specials) / sizeof(specials[0])); i++) {
        const long5_special_t *c = &specials[i];
        long double got;
        int32_t raised;

        long_id(c->name, id, sizeof(id));
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = powl(c->a, c->b);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(%La, %La) special case %u",
                        c->name, c->a, c->b, (unsigned int) i);
        check_hlr(id, c->hlr, what,
                  (same_long(got, c->result) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
}

/* Calls asinhl(), acoshl() or atanhl(), as name says, with x. */
static long double call_long10(const char *name, long double x)
{
    long double result;

    if (strcmp(name, "asinhl") == 0) {
        result = asinhl(x);
    } else if (strcmp(name, "acoshl") == 0) {
        result = acoshl(x);
    } else {
        result = atanhl(x);
    }
    return result;
}

/*
 * The long double functions of S4.5d4 (asinhl(), acoshl(), atanhl()), in
 * the cases of test_long4(): HLR 01, each within MAX_ULP ulp of the exact
 * value at arguments that take each path of the function in the long double
 * format (the argument itself, log1pl(), logl(), the logarithm plus ln 2),
 * and the special values of the other HLRs, with their exceptions.
 */
static void test_long10(void)
{
    static const long4_case_t cases[] = {
#if defined(__x86_64__)
        /* 0x1p-70, x itself */
        { "asinhl", 0x8000000000000000p-133L,
          0x8000000000000000p-133L,
          -0xaaaaaaaaaaaaaaabp-276L },
        /* -0x1p-40, x itself on x86_64 */
        { "asinhl", -0x8000000000000000p-103L,
          -0x8000000000000000p-103L,
          0xaaaaaaaaaaaaaaabp-186L },
        /* 0.3, log1pl() */
        { "asinhl", 0x999999999999999ap-65L,
          0x9762752b2fe60796p-65L,
          0xb3a8476933dc9d04p-134L },
        /* -1.5 */
        { "asinhl", -0xc000000000000000p-63L,
          -0x98ee00485b1ec341p-63L,
          -0xfc97555a32111ea0p-129L },
        /* 3, logl() */
        { "asinhl", 0xc000000000000000p-62L,
          0xe8c2da83f6e06ff0p-63L,
          -0x9ac3a4fe206c6298p-128L },
        /* -100 */
        { "asinhl", -0xc800000000000000p-57L,
          -0xa98c0549e9e14f9ep-61L,
          0x94dbee830b018616p-126L },
        /* 0x1p40, log|x| + ln 2 on x86_64 */
        { "asinhl", 0x8000000000000000p-23L,
          0xe35a2eb584d1d3e4p-59L,
          0xd55e00d6287a6084p-126L },
        /* -0x1p70, log|x| + ln 2 */
        { "asinhl", -0x8000000000000000p7L,
          -0xc4da9296ecc22afbp-58L,
          0xd80ec986b73cecabp-123L },
        /* 0x1.8p13000 */
        { "asinhl", 0xc000000000000000p12937L,
          0x8cd00c3f2105002dp-50L,
          0xa35ae2319bb1e74ep-117L },
        /* 1 + 0x1p-40, log1pl() and the rounding error */
        { "acoshl", 0x8000000000800000p-63L,
          0xb504f333f9cf4ec5p-83L,
          0xd4fc1fca9da552c0p-148L },
        /* 1 + 0x1p-9 */
        { "acoshl", 0x8040000000000000p-63L,
          0xfff556885ad972c9p-68L,
          -0x94a50a0216da0f02p-139L },
        /* 1.5 */
        { "acoshl", 0xc000000000000000p-63L,
          0xf661657628b04ca6p-64L,
          -0xfdefdab4b9c7ef96p-132L },
        /* 3, logl() */
        { "acoshl", 0xc000000000000000p-62L,
          0xe1a1b30bcea13661p-63L,
          -0x9c1985c8b6b9d6b1p-129L },
        /* 100 */
        { "acoshl", 0xc800000000000000p-57L,
          0xa98b9c6e5e313451p-61L,
          0xf905b089596c5a78p-130L },
        /* 0x1p40, log x + ln 2 on x86_64 */
        { "acoshl", 0x8000000000000000p-23L,
          0xe35a2eb584d1d3e4p-59L,
          0xd55de0d6287a6084p-126L },
        /* 0x1p70, log x + ln 2 */
        { "acoshl", 0x8000000000000000p7L,
          0xc4da9296ecc22afbp-58L,
          -0xd80ec986b73cecabp-123L },
        /* 0x1.8p13000 */
        { "acoshl", 0xc000000000000000p12937L,
          0x8cd00c3f2105002dp-50L,
          0xa35ae2319bb1e74ep-117L },
        /* 0x1p-70, x itself */
        { "atanhl", 0x8000000000000000p-133L,
          0x8000000000000000p-133L,
          0xaaaaaaaaaaaaaaabp-275L },
        /* -0x1p-40, x itself on x86_64 */
        { "atanhl", -0x8000000000000000p-103L,
          -0x8000000000000000p-103L,
          -0xaaaaaaaaaaaaaaabp-185L },
        /* 0.3, below 0.5 */
        { "atanhl", 0x999999999999999ap-65L,
          0x9e795a830be4aa8ap-65L,
          0x9358a16bc139a288p-130L },
        /* -0.25 */
        { "atanhl", -0x8000000000000000p-65L,
          -0x82c577d408a28d39p-65L,
          -0xed785f040876d4fap-131L },
        /* 0.5, from 0.5 */
        { "atanhl", 0x8000000000000000p-64L,
          0x8c9f53d5681854bbp-64L,
          0xa4198d55053b7cb6p-129L },
        /* -0.75 */
        { "atanhl", -0xc000000000000000p-64L,
          -0xf913957192d2baa3p-64L,
          -0xf69496cf261be046p-129L },
        /* 0.999 */
        { "atanhl", 0xffbe76c8b4395810p-64L,
          0xf3367ef4e3e1730ep-62L,
          -0x855631757fc485f1p-128L },
        /* 1 - 0x1p-60 */
        { "atanhl", 0xfffffffffffffff0p-64L,
          0xa920bed833f9bff8p-59L,
          -0xc725f1a63878d9c3p-124L },
#else
        /* 0x1p-70, x itself */
        { "asinhl", 0x10000000000000000000000000000p-182L,
          0x10000000000000000000000000000p-182L,
          -0x15555555555555555555555555555p-325L },
        /* -0x1p-40, x itself on x86_64 */
        { "asinhl", -0x10000000000000000000000000000p-152L,
          -0x1ffffffffffffffffffffaaaaaaabp-153L,
          0x1555555555554bbbbbbbbbbbbbbbcp-267L },
        /* 0.3, log1pl() */
        { "asinhl", 0x13333333333333333333333333333p-114L,
          0x12ec4ea565fcc0f2b4710d5ae5b1fp-114L,
          0x19ee78f6707c35069dbb49d04fd38p-228L },
        /* -1.5 */
        { "asinhl", -0x18000000000000000000000000000p-112L,
          -0x131dc0090b63d86827e4baaad1909p-112L,
          0x1c2bf7830b148aa4826d1cbfe0bafp-226L },
        /* 3, logl() */
        { "asinhl", 0x18000000000000000000000000000p-111L,
          0x1d185b507edc0dfdf653c5b01df94p-112L,
          -0x18a60136d7f486324830eb0752193p-226L },
        /* -100 */
        { "asinhl", -0x19000000000000000000000000000p-106L,
          -0x153180a93d3c29f3b6b24117cf4fep-110L,
          -0x1e7a982c4580470de702612d8bcf1p-224L },
        /* 0x1p40, log|x| + ln 2 on x86_64 */
        { "asinhl", 0x10000000000000000000000000000p-72L,
          0x1c6b45d6b09a3a7c8355780358a1fp-108L,
          -0x19f7ba6428fb5ef62b4ad38f9d096p-222L },
        /* -0x1p70, log|x| + ln 2 */
        { "asinhl", -0x10000000000000000000000000000p-42L,
          -0x189b5252dd98455f527f1367948c3p-107L,
          -0x1354d81bdcfd4e42d4350a4d0bd32p-223L },
        /* 0x1.8p13000 */
        { "asinhl", 0x18000000000000000000000000000p12888L,
          0x119a0187e420a005a28d6b88c66ecp-99L,
          0x1e74e09ffe7c768a25878cf54cc42p-213L },
        /* 1 + 0x1p-40, log1pl() and the rounding error */
        { "acoshl", 0x10000000001000000000000000000p-112L,
          0x16a09e667f39e9d8ad4fc1fca9da5p-132L,
          0x14afeee207d6d32e70a7d97ceba64p-246L },
        /* 1 + 0x1p-9 */
        { "acoshl", 0x10080000000000000000000000000p-112L,
          0x1ffeaad10b5b2e591fdad6bd7f7a5p-117L,
          -0x1a0f021a3786525d066997df9ee4ap-231L },
        /* 1.5 */
        { "acoshl", 0x18000000000000000000000000000p-112L,
          0x1ecc2caec5160994be04204a968c7p-113L,
          0x106993d646668ef93bede0141ce3bp-232L },
        /* 3, logl() */
        { "acoshl", 0x18000000000000000000000000000p-111L,
          0x1c34366179d426cc1b1f33d1ba4a3p-112L,
          0x14a79a77500ff0bb5cbb035c9c45fp-228L },
        /* 100 */
        { "acoshl", 0x19000000000000000000000000000p-106L,
          0x1531738dcbc6268a20f905b089597p-110L,
          -0x1d2c3ecd8234eeec17c71f85827f8p-225L },
        /* 0x1p40, log x + ln 2 on x86_64 */
        { "acoshl", 0x10000000000000000000000000000p-72L,
          0x1c6b45d6b09a3a7c8355778358a1fp-108L,
          -0x19f7ba6428fb5ef62b4ad38f9d096p-222L },
        /* 0x1p70, log x + ln 2 */
        { "acoshl", 0x10000000000000000000000000000p-42L,
          0x189b5252dd98455f527f1367948c3p-107L,
          0x1354d81b9cfd4e42d4350a4d0bd32p-223L },
        /* 0x1.8p13000 */
        { "acoshl", 0x18000000000000000000000000000p12888L,
          0x119a0187e420a005a28d6b88c66ecp-99L,
          0x1e74e09ffe7c768a25878cf54cc42p-213L },
        /* 0x1p-70, x itself */
        { "atanhl", 0x10000000000000000000000000000p-182L,
          0x10000000000000000000000000000p-182L,
          0x15555555555555555555555555555p-324L },
        /* -0x1p-40, x itself on x86_64 */
        { "atanhl", -0x10000000000000000000000000000p-152L,
          -0x10000000000000000000055555555p-152L,
          -0x15555555555562222222222222222p-266L },
        /* 0.3, below 0.5 */
        { "atanhl", 0x13333333333333333333333333333p-114L,
          0x13cf2b50617c95513b24a908ab329p-114L,
          -0x1db2737387b83a164bee23d19fb08p-228L },
        /* -0.25 */
        { "atanhl", -0x10000000000000000000000000000p-114L,
          -0x1058aefa811451a7276bc2f82043bp-114L,
          -0x1a9f459c16f39f7f500e23b9b9e11p-228L },
        /* 0.5, from 0.5 */
        { "atanhl", 0x10000000000000000000000000000p-113L,
          0x1193ea7aad030a976a4198d55053bp-113L,
          0x1f2d6f8510b66df8237c0f65fbba9p-227L },
        /* -0.75 */
        { "atanhl", -0x18000000000000000000000000000p-113L,
          -0x1f2272ae325a57546f69496cf261cp-113L,
          0x1fb9b3ca319bb163c005519ab5429p-229L },
        /* 0.999 */
        { "atanhl", 0x1ff7ced916872b020c49ba5e353f8p-113L,
          0x1e66cfde9c7c2e67bc9a0347e3d43p-111L,
          0x1b667a64a9da7c6db0afd841e6818p-225L },
        /* 1 - 0x1p-60 */
        { "atanhl", 0x1ffffffffffffffe0000000000000p-113L,
          0x152417db067f37fef38da0e59c787p-108L,
          0x131e89e7dc00a5398da0bce9cf989p-223L },
#endif
    };
    static const long4_special_t specials[] = {
        { "asinhl", 2, 0.0L, 0.0L, LI, 0 },
        { "asinhl", 2, -0.0L, -0.0L, LI, 0 },
        { "asinhl", 3, INFINITY, INFINITY, LI, 0 },
        { "asinhl", 3, -INFINITY, -INFINITY, LI, 0 },
        { "asinhl", 4, NAN, NAN, LC, 0 },
        { "acoshl", 2, 1.0L, 0.0L, LI, 0 },
        { "acoshl", 3, INFINITY, INFINITY, LI, 0 },
        { "acoshl", 4, 0.5L, NAN, LC, FE_INVALID },
        { "acoshl", 4, 0.0L, NAN, LC, FE_INVALID },
        { "acoshl", 4, -1.0L, NAN, LC, FE_INVALID },
        { "acoshl", 4, -INFINITY, NAN, LC, FE_INVALID },
        { "acoshl", 5, NAN, NAN, LC, 0 },
        { "atanhl", 2, 0.0L, 0.0L, LI, 0 },
        { "atanhl", 2, -0.0L, -0.0L, LI, 0 },
        { "atanhl", 3, 1.0L, INFINITY, LC, FE_DIVBYZERO },
        { "atanhl", 3, -1.0L, -INFINITY, LC, FE_DIVBYZERO },
        { "atanhl", 4, 2.0L, NAN, LC, FE_INVALID },
        { "atanhl", 4, -1.0L - LDBL_EPSILON, NAN, LC, FE_INVALID },
        { "atanhl", 4, INFINITY, NAN, LC, FE_INVALID },
        { "atanhl", 4, -INFINITY, NAN, LC, FE_INVALID },
        { "atanhl", 5, NAN, NAN, LC, 0 },
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long4_case_t *c = &cases[i];
        long double got = call_long10(c->name, c->x);
        long double err = fabsl((got - c->hi) - c->lo) /
            ldexpl(1.0L, ilogbl(c->hi) - (LDBL_MANT_DIG - 1));

        long_id(c->name, id, sizeof(id));
        (void) snprintf(what, sizeof(what), "%s(%La) within %g ulp",
                        c->name, c->x, MAX_ULP);
        check_hlr(id, 1, what,
                  (err <= (long double) MAX_ULP) ? TRUE : FALSE);
    }
    for (i = 0U; i < (sizeof(specials) / sizeof(specials[0])); i++) {
        const long4_special_t *c = &specials[i];
        long double got;
        int32_t raised;

        long_id(c->name, id, sizeof(id));
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_long10(c->name, c->x);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(%La) special case %u",
                        c->name, c->x, (unsigned int) i);
        check_hlr(id, c->hlr, what,
                  (same_long(got, c->result) && (raised == c->raised)) ?
                  TRUE : FALSE);
    }
}

/*
 * An accuracy case of erfl(), erfcl(), lgammal() or tgammal(): the
 * function, the HLR that the case checks and its bound in ulp, the argument,
 * the exact result as the sum of hi, the exact result rounded to a long
 * double, and lo, the rest rounded, and the number whose ulp is the unit of
 * the error (0: the result; for lgammal() at a negative argument, the
 * largest of 1, the result and lgammal() of the opposite argument).
 */
typedef struct {
    const char *name;
    int32_t hlr;
    double bound;
    long double x;
    long double hi;
    long double lo;
    long double scale;
} long11_case_t;

/*
 * A special case of erfl(), erfcl(), lgammal() or tgammal(): the function,
 * its HLR, the argument, the result, the exceptions checked and those of
 * them raised after the call, and the sign that lgammal() stores in signgam
 * (0 for the other functions).
 */
typedef struct {
    const char *name;
    int32_t hlr;
    long double x;
    long double result;
    int32_t checked;
    int32_t raised;
    int32_t sign;
} long11_special_t;

/* An argument of lgammal(), the sign that it stores in signgam and its HLR. */
typedef struct {
    long double x;
    int32_t sign;
    int32_t hlr;
} long11_sign_t;

/* Calls erfl(), erfcl(), lgammal() or tgammal(), as name says, with x. */
static long double call_long11(const char *name, long double x)
{
    long double result;

    if (strcmp(name, "erfl") == 0) {
        result = erfl(x);
    } else if (strcmp(name, "erfcl") == 0) {
        result = erfcl(x);
    } else if (strcmp(name, "lgammal") == 0) {
        result = lgammal(x);
    } else {
        result = tgammal(x);
    }
    return result;
}

/*
 * The long double functions of S4.5e (erfl(), erfcl(), lgammal(),
 * tgammal()): the HLR of each case within its bound, at arguments that take
 * each path of the function in the long double format, and the special
 * values of the other HLRs, with their exceptions, and the sign that
 * lgammal() stores in signgam (HLRs 07 and 08).
 */
static void test_long11(void)
{
    static const long11_case_t cases[] = {
#if defined(__x86_64__)
        /* 0x1p-16380, (8x + efx8 x)/8 */
        { "erfl", 1, MAX_ULP,
          0x8000000000000000p-16443L,
          0x906eba8214db688dp-16443L,
          0xe3a914fed7fd8688p-16508L,
          0.0L },
        /* 0x1p-40, x + efx x on x86_64 */
        { "erfl", 1, MAX_ULP,
          0x8000000000000000p-103L,
          0x906eba8214db688dp-103L,
          0xe3a8b4b5065178a1p-168L,
          0.0L },
        /* -0x1p-60, x + efx x */
        { "erfl", 1, MAX_ULP,
          -0x8000000000000000p-123L,
          -0x906eba8214db688dp-123L,
          -0xe3a914fed7fd8628p-188L,
          0.0L },
        /* 0.5, below 0.84375 */
        { "erfl", 1, MAX_ULP,
          0x8000000000000000p-64L,
          0x853f7ae0c76e915fp-64L,
          -0xfec1cb9cbb0ad67cp-129L,
          0.0L },
        /* 1, below 1.25 */
        { "erfl", 1, MAX_ULP,
          0x8000000000000000p-63L,
          0xd7bb3d3a08445637p-64L,
          -0xfeef0244f2d90c5ap-129L,
          0.0L },
        /* -1.1 */
        { "erfl", 1, MAX_ULP,
          -0x8ccccccccccccccdp-63L,
          -0xe1551e939815fd97p-64L,
          -0xb1880d0babb88df5p-129L,
          0.0L },
        /* 2, below 2.85715 */
        { "erfl", 1, MAX_ULP,
          0x8000000000000000p-62L,
          0xfecd70a13caf1997p-64L,
          0xa006412e68cfbbd0p-130L,
          0.0L },
        /* -2 */
        { "erfl", 1, MAX_ULP,
          -0x8000000000000000p-62L,
          -0xfecd70a13caf1997p-64L,
          -0xa006412e68cfbbd0p-130L,
          0.0L },
        /* 4 */
        { "erfl", 1, MAX_ULP,
          0x8000000000000000p-61L,
          0xffffffbdc88bb10bp-64L,
          0xa1958576d00c64e0p-130L,
          0.0L },
        /* 8, 1 - tiny on x86_64 */
        { "erfl", 1, MAX_ULP,
          0x8000000000000000p-60L,
          0x8000000000000000p-63L,
          -0xe3a7e2090befdbb6p-160L,
          0.0L },
        /* -10, tiny - 1 */
        { "erfl", 1, MAX_ULP,
          -0xa000000000000000p-60L,
          -0x8000000000000000p-63L,
          0xbec53f9545167ceap-212L,
          0.0L },
        /* 0x1p-70, 1 - x on x86_64 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x8000000000000000p-133L,
          0x8000000000000000p-63L,
          -0x906eba8214db688dp-133L,
          0.0L },
        /* -0x1p-120, 1 - x */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x8000000000000000p-183L,
          0x8000000000000000p-63L,
          0x906eba8214db688dp-183L,
          0.0L },
        /* 0.1, below 1/4 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0xcccccccccccccccdp-67L,
          0xe335a15db04ccc61p-64L,
          0x970c685e287ea0b2p-129L,
          0.0L },
        /* 0.5, from 1/4 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x8000000000000000p-64L,
          0xf5810a3e7122dd43p-65L,
          -0x9f1a31a27a94c208p-136L,
          0.0L },
        /* -0.5 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x8000000000000000p-64L,
          0xc29fbd7063b748afp-63L,
          0x809f1a31a27a94c2p-128L,
          0.0L },
        /* 1, below 1.25 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x8000000000000000p-63L,
          0xa1130b17deeea726p-66L,
          -0x887edd869379d322p-136L,
          0.0L },
        /* -1 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x8000000000000000p-63L,
          0xebdd9e9d04222b1bp-63L,
          0x80887edd869379d3p-128L,
          0.0L },
        /* 2, below 2.85715 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x8000000000000000p-62L,
          0x9947af61a873346cp-71L,
          -0xc825cd19f77a05f7p-143L,
          0.0L },
        /* -2 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x8000000000000000p-62L,
          0xff66b8509e578cccp-63L,
          -0xd7fe6fb465cc110cp-128L,
          0.0L },
        /* 5 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0xa000000000000000p-61L,
          0xd860d3acfbb9c49bp-103L,
          -0xad10ab8f42adff30p-171L,
          0.0L },
        /* -5 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0xa000000000000000p-61L,
          0xffffffffff279f2cp-63L,
          0xa6088c76ca15a215p-128L,
          0.0L },
        /* 8, from 7 on x86_64 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x8000000000000000p-60L,
          0xe3a7e2090befdbb6p-160L,
          -0xffe0ba4edc5ee246p-226L,
          0.0L },
        /* 10, from 9 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0xa000000000000000p-60L,
          0xbec53f9545167ceap-212L,
          -0x8c773ea389b32142p-277L,
          0.0L },
        /* -10, 2 - tiny */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0xa000000000000000p-60L,
          0x8000000000000000p-62L,
          -0xbec53f9545167ceap-212L,
          0.0L },
        /* 50 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0xc800000000000000p-58L,
          0xddb4c7bd058dd25cp-3677L,
          -0xac4172b2981a8caep-3744L,
          0.0L },
        /* 0x1p-70, -log(x) */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x8000000000000000p-133L,
          0xc214ca370d7aed14p-58L,
          -0xd9c17ec1cf30e9e6p-125L,
          0.0L },
        /* 0.1 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0xcccccccccccccccdp-67L,
          0x902c71af9ef76f90p-62L,
          -0x80a3987422a003a8p-129L,
          0.0L },
        /* 0.5 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x8000000000000000p-64L,
          0x928682473d0de85fp-64L,
          -0xa06a93957bc0b668p-129L,
          0.0L },
        /* 0.8 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0xcccccccccccccccdp-64L,
          0x9bb588471200818dp-66L,
          0xd78bf6bd0a14682dp-132L,
          0.0L },
        /* 1.1 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x8ccccccccccccccdp-63L,
          -0xcc470b82ec4f21bdp-68L,
          -0x96d61e052b28e783p-134L,
          0.0L },
        /* 1.5, around tc */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0xc000000000000000p-63L,
          -0xf75cad84a60c8a69p-67L,
          0xbce053a7c595c39ep-133L,
          0.0L },
        /* 1.9 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0xf333333333333333p-63L,
          -0x9fadf9e25dbaaf26p-68L,
          -0xcf87f85795a9d1dbp-133L,
          0.0L },
        /* 2.5, below 8 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0xa000000000000000p-62L,
          0x91c1f404d33f3cfcp-65L,
          -0xff8c8e97022b2f72p-130L,
          0.0L },
        /* 7.9 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0xfccccccccccccccdp-61L,
          0x8530316824e9024fp-60L,
          -0xb28d6ce03d6cbd11p-129L,
          0.0L },
        /* 100, from 8 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0xc800000000000000p-57L,
          0xb3912da43ca3102dp-55L,
          0xf759b9e04467f4d8p-124L,
          0.0L },
        /* 0x1p80, x (log(x) - 1) */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x8000000000000000p17L,
          0xd9ce9df5c6435817p22L,
          -0x8747957897a4445ep-43L,
          0.0L },
        /* 0x1p120 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x8000000000000000p57L,
          0xa45af67854b28211p63L,
          0xd45785e83b3c6f2fp-5L,
          0.0L },
        /* -0x1p-70, -log|x| */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0x8000000000000000p-133L,
          0xc214ca370d7aed14p-58L,
          -0xd92dba59ebb3391fp-125L,
          0xc214ca370d7aed14p-58L },
        /* -0.5, the reflection formula */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0x8000000000000000p-64L,
          0xa1fc4d1f876eb105p-63L,
          0xf35cd39a8c2536f7p-129L,
          0xa1fc4d1f876eb105p-63L },
        /* -1.5 */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0xc000000000000000p-63L,
          0xdc2c0a8c107c3240p-64L,
          -0xc10edfdf766bd516p-129L,
          0x8000000000000000p-63L },
        /* -2.5 */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0xa000000000000000p-62L,
          -0xe65fcfaf6878ac47p-68L,
          -0xc36c2db7d384ba03p-133L,
          0x8000000000000000p-63L },
        /* -10.3 */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0xa4cccccccccccccdp-60L,
          -0xe751fbb5c51aaa40p-60L,
          0x806418099d433d43p-125L,
          0xe751fbb5c51aaa40p-60L },
        /* -100.7 */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0xc966666666666666p-57L,
          -0xb6ce5e6594dee732p-55L,
          0xf1b74cd04847b337p-120L,
          0xb6ce5e6594dee732p-55L },
        /* 0x1p-120, 1/x */
        { "tgammal", 1, MAX_ULP,
          0x8000000000000000p-183L,
          0x8000000000000000p57L,
          -0x93c467e37db0c7a5p-64L,
          0.0L },
        /* 0x1p-70 */
        { "tgammal", 1, MAX_ULP,
          0x8000000000000000p-133L,
          0x8000000000000000p7L,
          -0x93c467e37db0c7a5p-64L,
          0.0L },
        /* 0.01, below 1/32 on arm64 */
        { "tgammal", 1, MAX_ULP,
          0xa3d70a3d70a3d70ap-70L,
          0xc6dd7bcbf6f9e910p-57L,
          0xd6ab5d2604b5e14cp-123L,
          0.0L },
        /* 0.5 */
        { "tgammal", 1, MAX_ULP,
          0x8000000000000000p-64L,
          0xe2dfc48da77b553dp-63L,
          -0xf13eb7ca891b1f00p-130L,
          0.0L },
        /* 1.5 */
        { "tgammal", 1, MAX_ULP,
          0xc000000000000000p-63L,
          0xe2dfc48da77b553dp-64L,
          -0xf13eb7ca891b1f00p-131L,
          0.0L },
        /* 3.5, the product on arm64 */
        { "tgammal", 1, MAX_ULP,
          0xe000000000000000p-62L,
          0xd4b1c844cd039fe9p-62L,
          0x9dd533b21f7692f0p-129L,
          0.0L },
        /* 7.9 */
        { "tgammal", 1, MAX_ULP,
          0xfccccccccccccccdp-61L,
          0x80d5ad0618d7fc14p-51L,
          0xdb83bb3a34ced0bfp-116L,
          0.0L },
        /* 9.5, from 8 on arm64 */
        { "tgammal", 1, MAX_ULP,
          0x9800000000000000p-60L,
          0xe8fe3b22a3ac4e8fp-47L,
          0xad5fc308be4bad1ap-112L,
          0.0L },
        /* 100.5 */
        { "tgammal", 1, MAX_ULP,
          0xc900000000000000p-57L,
          0xadcc1ba6dc605a15p458L,
          0xd366ee06b2c8b5afp393L,
          0.0L },
        /* 1700.5 */
        { "tgammal", 1, MAX_ULP,
          0xd490000000000000p-53L,
          0xfd9d6cd772bf604ep15728L,
          -0xb49f89a0c567e681p15662L,
          0.0L },
        /* -0x1p-120 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x8000000000000000p-183L,
          -0x8000000000000000p57L,
          -0x93c467e37db0c7a5p-64L,
          0.0L },
        /* -0.01 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0xa3d70a3d70a3d70ap-70L,
          -0xc92ca5362ad8195fp-57L,
          0xca30b5a7d66e59eap-122L,
          0.0L },
        /* -0.5, the reflection formula */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x8000000000000000p-64L,
          -0xe2dfc48da77b553dp-62L,
          0xf13eb7ca891b1f00p-129L,
          0.0L },
        /* -1.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0xc000000000000000p-63L,
          0x973fd85e6fa78e29p-62L,
          -0xd2dfc94c6c2f2fd5p-127L,
          0.0L },
        /* -3.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0xe000000000000000p-62L,
          0x8a49005657749f3bp-65L,
          0xd508e08f31da0fd8p-133L,
          0.0L },
        /* -9.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x9800000000000000p-60L,
          0xba08cb7d65f3679ep-82L,
          -0xab691667abe49803p-149L,
          0.0L },
        /* -100.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0xc900000000000000p-57L,
          -0xbc997da89b148efcp-590L,
          -0xe5e183c9e7c7aa84p-656L,
          0.0L },
        /* -1700.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0xd490000000000000p-53L,
          -0xf46d2f2d9b38d129p-15865L,
          0xdfe2158b75fb8524p-15930L,
          0.0L },
#else
        /* 0x1p-16380, (8x + efx8 x)/8 */
        { "erfl", 1, MAX_ULP,
          0x10000000000000000000000000000p-16492L,
          0x120dd750429b6d11ae3a914fed7fep-16492L,
          -0x1e5df5fb2f8a29e0c574632f53e7ap-16606L,
          0.0L },
        /* 0x1p-40, x + efx x on x86_64 */
        { "erfl", 1, MAX_ULP,
          0x10000000000000000000000000000p-152L,
          0x120dd750429b6d11ae3a8b4b50651p-152L,
          0x1e28234292d270ed651252a5a12efp-266L,
          0.0L },
        /* -0x1p-60, x + efx x */
        { "erfl", 1, MAX_ULP,
          -0x10000000000000000000000000000p-172L,
          -0x120dd750429b6d11ae3a914fed7fep-172L,
          0x1e76086f9a8da3c787b2069bbe79ap-286L,
          0.0L },
        /* 0.5, below 0.84375 */
        { "erfl", 1, MAX_ULP,
          0x10000000000000000000000000000p-113L,
          0x10a7ef5c18edd22bd013e346344f5p-113L,
          0x14c20856dec4ee57393c37d35784cp-228L,
          0.0L },
        /* 1, below 1.25 */
        { "erfl", 1, MAX_ULP,
          0x10000000000000000000000000000p-112L,
          0x1af767a741088ac6d0110fdbb0d27p-113L,
          -0x18b379cf05ae87dc2b14a9150be3fp-230L,
          0.0L },
        /* -1.1 */
        { "erfl", 1, MAX_ULP,
          -0x1199999999999999999999999999ap-112L,
          -0x1c2aa3d27302bfb2e6c9ed4550945p-113L,
          -0x18e44661980b0aaadbe532bd83747p-227L,
          0.0L },
        /* 2, below 2.85715 */
        { "erfl", 1, MAX_ULP,
          0x10000000000000000000000000000p-111L,
          0x1fd9ae142795e332e500320973468p-113L,
          -0x110bf411ea88bc8de27472b940649p-228L,
          0.0L },
        /* -2 */
        { "erfl", 1, MAX_ULP,
          -0x10000000000000000000000000000p-111L,
          -0x1fd9ae142795e332e500320973468p-113L,
          0x110bf411ea88bc8de27472b940649p-228L,
          0.0L },
        /* 4 */
        { "erfl", 1, MAX_ULP,
          0x10000000000000000000000000000p-110L,
          0x1ffffff7b9117621650cac2bb6806p-113L,
          0x1938175cad4733f25f037e60064aap-228L,
          0.0L },
        /* 8, 1 - tiny on x86_64 */
        { "erfl", 1, MAX_ULP,
          0x10000000000000000000000000000p-109L,
          0x1fffffffffffffffffffffffe38b0p-113L,
          0x1df6f410244a3ff82e93b717b8918p-228L,
          0.0L },
        /* -10, tiny - 1 */
        { "erfl", 1, MAX_ULP,
          -0x14000000000000000000000000000p-109L,
          -0x10000000000000000000000000000p-112L,
          0x17d8a7f2a8a2cf9d37388c15c764dp-261L,
          0.0L },
        /* 0x1p-70, 1 - x on x86_64 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x10000000000000000000000000000p-182L,
          0x1fffffffffffffffff6f91457deb2p-113L,
          0x125dca38add6025004f2efafe5859p-227L,
          0.0L },
        /* -0x1p-120, 1 - x */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x10000000000000000000000000000p-232L,
          0x10000000000000000000000000000p-112L,
          0x120dd750429b6d11ae3a914fed7fep-232L,
          0.0L },
        /* 0.1, below 1/4 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x1999999999999999999999999999ap-116L,
          0x1c66b42bb609998c2a559170ef326p-113L,
          -0x1f1b206e5fa0372c7a1537e255ee2p-231L,
          0.0L },
        /* 0.5, from 1/4 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x10000000000000000000000000000p-113L,
          0x1eb02147ce245ba85fd8397397616p-114L,
          -0x14c20856dec4ee57393c37d35784cp-228L,
          0.0L },
        /* -0.5 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x10000000000000000000000000000p-113L,
          0x1853f7ae0c76e915e809f1a31a27bp-112L,
          -0x1acf7dea484ec46a31b0f20b2a1edp-226L,
          0.0L },
        /* 1, below 1.25 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x10000000000000000000000000000p-112L,
          0x14226162fbddd4e4bfbbc0913cb64p-115L,
          0x18b379cf05ae87dc2b14a9150be3fp-230L,
          0.0L },
        /* -1 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x10000000000000000000000000000p-112L,
          0x1d7bb3d3a0844563680887edd8693p-112L,
          0x1e74c8630fa517823d4eb56eaf41cp-226L,
          0.0L },
        /* 2, below 2.85715 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x10000000000000000000000000000p-111L,
          0x1328f5ec350e668d7fe6fb465cc11p-120L,
          0x17e823d511791bc4e8e57280c921dp-237L,
          0.0L },
        /* -2 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x10000000000000000000000000000p-111L,
          0x1fecd70a13caf19972801904b9a34p-112L,
          -0x110bf411ea88bc8de27472b940649p-228L,
          0.0L },
        /* 5 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x14000000000000000000000000000p-110L,
          0x1b0c1a759f7738935ea5dea8e17aap-152L,
          0x100681fdf83d3af382db3818f4f2cp-266L,
          0.0L },
        /* -5 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x14000000000000000000000000000p-110L,
          0x1fffffffffe4f3e58a6088c76ca16p-112L,
          -0x177aa385ea900681fdf83d3af382ep-226L,
          0.0L },
        /* 8, from 7 on x86_64 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x10000000000000000000000000000p-109L,
          0x1c74fc41217dfb76b800fa2d891d1p-209L,
          -0x1c48c0f0888dce5bb010c9f78f373p-323L,
          0.0L },
        /* 10, from 9 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x14000000000000000000000000000p-109L,
          0x17d8a7f2a8a2cf9d37388c15c764dp-261L,
          -0x10a0cbcad722597436f739c604dbbp-376L,
          0.0L },
        /* -10, 2 - tiny */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          -0x14000000000000000000000000000p-109L,
          0x10000000000000000000000000000p-111L,
          -0x17d8a7f2a8a2cf9d37388c15c764dp-261L,
          0.0L },
        /* 50 */
        { "erfcl", 1, ERFC_LGAMMA_ULP,
          0x19000000000000000000000000000p-107L,
          0x1bb698f7a0b1ba4b7d4efa35359f9p-3726L,
          0x17352427e6dbba122e3fd717fe7bap-3840L,
          0.0L },
        /* 0x1p-70, -log(x) */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x10000000000000000000000000000p-182L,
          0x18429946e1af5da27c98fa04f8c34p-107L,
          -0x1d3ccb42d5ce9df467db4025aed11p-222L,
          0.0L },
        /* 0.1 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x1999999999999999999999999999ap-116L,
          0x12058e35f3deedf2001323dbd1936p-111L,
          0x120ac424e3ca7b47a37e9791f2141p-225L,
          0.0L },
        /* 0.5 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x10000000000000000000000000000p-113L,
          0x1250d048e7a1bd0bd5f956c6a843fp-113L,
          0x1266179b76fcecfc981b8ce00bb2cp-227L,
          0.0L },
        /* 0.8 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x1999999999999999999999999999ap-113L,
          0x1376b108e2401031bf70a76d57fffp-115L,
          -0x1722110b6e5c1df8ae1ff220c8ee6p-230L,
          0.0L },
        /* 1.1 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x1199999999999999999999999999ap-112L,
          -0x1988e1705d89e4374dedba67b1bf0p-117L,
          -0x1f739511b4810c2beb59c77d45d1fp-233L,
          0.0L },
        /* 1.5, around tc */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x18000000000000000000000000000p-112L,
          -0x1eeb95b094c1914d1a18fd62c1d35p-116L,
          -0x1e311bc552c989f85f6704cfff614p-232L,
          0.0L },
        /* 1.9 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x1e666666666666666666666666666p-112L,
          -0x13f5bf3c4bb755e4840630a2a1bc5p-117L,
          0x106a6cdea9cb28c9915cfba1e5fd7p-231L,
          0.0L },
        /* 2.5, below 8 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x14000000000000000000000000000p-111L,
          0x12383e809a67e79f700737168fdd5p-114L,
          -0x17b92936aaf2a6af5c67798450ceap-229L,
          0.0L },
        /* 7.9 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x1f99999999999999999999999999ap-110L,
          0x10a6062d049d2049d8e536bad68cfp-109L,
          -0x1c5b83d3042465082f6b0a39edad6p-223L,
          0.0L },
        /* 100, from 8 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x19000000000000000000000000000p-106L,
          0x167225b487946205a0f759b9e0446p-104L,
          0x1fd35ea960ea514fc9ce6aceec36bp-218L,
          0.0L },
        /* 0x1p80, x (log(x) - 1) */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x10000000000000000000000000000p-32L,
          0x1b39d3beb8c86b02d78b86a87685cp-27L,
          -0x111762233bf5a735622c99e3a368cp-141L,
          0.0L },
        /* 0x1p120 */
        { "lgammal", 1, ERFC_LGAMMA_ULP,
          0x10000000000000000000000000000p8L,
          0x148b5ecf0a96504221a8af0bd0768p14L,
          -0x1c86850c085800f349a963eb64accp-100L,
          0.0L },
        /* -0x1p-70, -log|x| */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0x10000000000000000000000000000p-182L,
          0x18429946e1af5da27c9b491698513p-107L,
          0x18dc295761f9522bc27e2aae8bd5ap-222L,
          0x18429946e1af5da27c9b491698513p-107L },
        /* -0.5, the reflection formula */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0x10000000000000000000000000000p-113L,
          0x143f89a3f0edd620a79ae69cd4613p-112L,
          -0x192123f573b7ecdb8666d70cb44fcp-226L,
          0x143f89a3f0edd620a79ae69cd4613p-112L },
        /* -1.5 */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0x18000000000000000000000000000p-112L,
          0x1b858151820f8647f3ef120208994p-113L,
          0x1574f309316d074a0ea1f04257324p-228L,
          0x10000000000000000000000000000p-112L },
        /* -2.5 */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0x14000000000000000000000000000p-111L,
          -0x1ccbf9f5ed0f1588ec36c2db7d385p-117L,
          0x117f55801e94181cb617aa205f0a7p-231L,
          0x10000000000000000000000000000p-112L },
        /* -10.3 */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0x1499999999999999999999999999ap-109L,
          -0x1cea3f76b8a35547da22dcbc41bf6p-109L,
          0x1c054729051544920b48a8d1433fcp-224L,
          0x1cea3f76b8a35547da22dcbc41bf6p-109L },
        /* -100.7 */
        { "lgammal", 9, LGAMMA_NEG_ULP,
          -0x192cccccccccccccccccccccccccdp-106L,
          -0x16d9cbccb29bdce6385d0cc1e2c9fp-104L,
          -0x1a468e50e0275c712f55b9b0e7404p-220L,
          0x16d9cbccb29bdce6385d0cc1e2c9fp-104L },
        /* 0x1p-120, 1/x */
        { "tgammal", 1, MAX_ULP,
          0x10000000000000000000000000000p-232L,
          0x10000000000000000000000000000p8L,
          -0x12788cfc6fb618f49a37c7f0202a6p-113L,
          0.0L },
        /* 0x1p-70 */
        { "tgammal", 1, MAX_ULP,
          0x10000000000000000000000000000p-182L,
          0x1fffffffffffffffffb61dcc0e412p-43L,
          0x1e70b6646d172e8c1fc7709570a3dp-157L,
          0.0L },
        /* 0.01, below 1/32 on arm64 */
        { "tgammal", 1, MAX_ULP,
          0x147ae147ae147ae147ae147ae147bp-119L,
          0x18dbaf797edf3d21fd559694cc016p-106L,
          -0x1abd3cbff22c16170aadf5ca1e3e9p-220L,
          0.0L },
        /* 0.5 */
        { "tgammal", 1, MAX_ULP,
          0x10000000000000000000000000000p-113L,
          0x1c5bf891b4ef6aa79c3b0520d5db9p-112L,
          0x1c1ff1c90aa37b1d9296e50805e9fp-227L,
          0.0L },
        /* 1.5 */
        { "tgammal", 1, MAX_ULP,
          0x18000000000000000000000000000p-112L,
          0x1c5bf891b4ef6aa79c3b0520d5db9p-113L,
          0x1c1ff1c90aa37b1d9296e50805e9fp-228L,
          0.0L },
        /* 3.5, the product on arm64 */
        { "tgammal", 1, MAX_ULP,
          0x1c000000000000000000000000000p-111L,
          0x1a96390899a073fd227754cec87dep-111L,
          -0x16d106a9c3035e4a234944a43d3a5p-225L,
          0.0L },
        /* 7.9 */
        { "tgammal", 1, MAX_ULP,
          0x1f99999999999999999999999999ap-110L,
          0x101ab5a0c31aff825a20cc0b32352p-100L,
          -0x1c14bf39091f990627ec44f5933bfp-219L,
          0.0L },
        /* 9.5, from 8 on arm64 */
        { "tgammal", 1, MAX_ULP,
          0x13000000000000000000000000000p-109L,
          0x1d1fc764547589d1ead5fc308be4cp-96L,
          -0x14b973cc855d0dfd2ea60d1979b72p-210L,
          0.0L },
        /* 100.5 */
        { "tgammal", 1, MAX_ULP,
          0x19200000000000000000000000000p-106L,
          0x15b98374db8c0b42ad366ee06b2c9p409L,
          -0x12944755507389e5485ecf5a5f20ep295L,
          0.0L },
        /* 1700.5 */
        { "tgammal", 1, MAX_ULP,
          0x1a920000000000000000000000000p-102L,
          0x1fb3ad9aee57ec09ba5b03b2f9d4cp15679L,
          0x197ef6412e25af089368ab8a69154p15562L,
          0.0L },
        /* -0x1p-120 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x10000000000000000000000000000p-232L,
          -0x10000000000000000000000000000p8L,
          -0x12788cfc6fb618f49a37c7f0202a6p-113L,
          0.0L },
        /* -0.01 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x147ae147ae147ae147ae147ae147bp-119L,
          -0x192594a6c55b032bc9fd328c2dd43p-106L,
          -0x1e53e52f40aafe744ff33eef34f6ap-220L,
          0.0L },
        /* -0.5, the reflection formula */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x10000000000000000000000000000p-113L,
          -0x1c5bf891b4ef6aa79c3b0520d5db9p-111L,
          -0x1c1ff1c90aa37b1d9296e50805e9fp-226L,
          0.0L },
        /* -1.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x18000000000000000000000000000p-112L,
          0x12e7fb0bcdf4f1c512d2036b393d1p-111L,
          -0x17eab424a39303419e4611faa6b96p-226L,
          0.0L },
        /* -3.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x1c000000000000000000000000000p-111L,
          0x1149200acaee93e761aa11c11e63bp-114L,
          0x107ec3977ab57adab054ff1863538p-228L,
          0.0L },
        /* -9.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x13000000000000000000000000000p-109L,
          0x1741196facbe6cf3bd525ba661507p-131L,
          -0x13005d93b9e17c9ee1e518f25803ap-246L,
          0.0L },
        /* -100.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x19200000000000000000000000000p-106L,
          -0x17932fb5136291df872f0c1e4f3e4p-639L,
          0x155f1073e1a26ecaebadd9b913607p-754L,
          0.0L },
        /* -1700.5 */
        { "tgammal", 2, TGAMMA_NEG_ULP,
          -0x1a920000000000000000000000000p-102L,
          -0x1e8da5e5b3671a251201dea748a04p-15914L,
          -0x1eb7168371a803f55f3c168d56a76p-16028L,
          0.0L },
#endif
    };
    static const long11_special_t specials[] = {
        { "erfl", 2, 0.0L, 0.0L, LI, 0, 0 },
        { "erfl", 2, -0.0L, -0.0L, LI, 0, 0 },
        { "erfl", 3, INFINITY, 1.0L, LI, 0, 0 },
        { "erfl", 3, -INFINITY, -1.0L, LI, 0, 0 },
        { "erfl", 4, NAN, NAN, LC, 0, 0 },
        { "erfcl", 2, 0.0L, 1.0L, LI, 0, 0 },
        { "erfcl", 2, -0.0L, 1.0L, LI, 0, 0 },
        { "erfcl", 3, INFINITY, 0.0L, LI, 0, 0 },
        { "erfcl", 4, -INFINITY, 2.0L, LI, 0, 0 },
        { "erfcl", 5, NAN, NAN, LC, 0, 0 },
        { "erfcl", 1, 120.0L, 0.0L, LB, FE_UNDERFLOW, 0 },
        { "lgammal", 2, 1.0L, 0.0L, LC, 0, 1 },
        { "lgammal", 2, 2.0L, 0.0L, LC, 0, 1 },
        { "lgammal", 3, 0.0L, INFINITY, LC, FE_DIVBYZERO, 1 },
        { "lgammal", 3, -0.0L, INFINITY, LC, FE_DIVBYZERO, -1 },
        { "lgammal", 3, -1.0L, INFINITY, LC, FE_DIVBYZERO, 1 },
        { "lgammal", 3, -2.0L, INFINITY, LC, FE_DIVBYZERO, 1 },
        { "lgammal", 3, -0x1p70L, INFINITY, LC, FE_DIVBYZERO, 1 },
        { "lgammal", 4, INFINITY, INFINITY, LC, 0, 1 },
        { "lgammal", 4, -INFINITY, INFINITY, LC, 0, 1 },
        { "lgammal", 5, NAN, NAN, LC, 0, 1 },
        { "lgammal", 6, LDBL_MAX, INFINITY, LC, FE_OVERFLOW, 1 },
        { "tgammal", 3, 0.0L, INFINITY, LC, FE_DIVBYZERO, 0 },
        { "tgammal", 3, -0.0L, -INFINITY, LC, FE_DIVBYZERO, 0 },
        { "tgammal", 4, -1.0L, NAN, LC, FE_INVALID, 0 },
        { "tgammal", 4, -2.0L, NAN, LC, FE_INVALID, 0 },
        { "tgammal", 4, -INFINITY, NAN, LC, FE_INVALID, 0 },
        { "tgammal", 5, INFINITY, INFINITY, LC, 0, 0 },
        { "tgammal", 6, NAN, NAN, LC, 0, 0 },
        { "tgammal", 7, 2000.0L, INFINITY, LC, FE_OVERFLOW, 0 },
        { "tgammal", 7, -LDBL_TRUE_MIN, -INFINITY, LC, FE_OVERFLOW, 0 },
    };
    static const long11_sign_t signs[] = {
        { 0.5L, 1, 7 }, { 100.0L, 1, 7 }, { -1.5L, 1, 7 }, { -3.5L, 1, 7 },
        { -0x1p-70L, -1, 8 }, { -0.5L, -1, 8 }, { -2.5L, -1, 8 },
        { -100.7L, -1, 8 },
    };
    char id[NAME_SIZE];
    char what[NAME_SIZE];
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        const long11_case_t *c = &cases[i];
        long double got = call_long11(c->name, c->x);
        long double unit = (c->scale != 0.0L) ? c->scale : c->hi;
        long double err = fabsl((got - c->hi) - c->lo) /
            ldexpl(1.0L, ilogbl(unit) - (LDBL_MANT_DIG - 1));

        long_id(c->name, id, sizeof(id));
        (void) snprintf(what, sizeof(what), "%s(%La) within %g ulp",
                        c->name, c->x, c->bound);
        check_hlr(id, c->hlr, what,
                  (err <= (long double) c->bound) ? TRUE : FALSE);
    }
    for (i = 0U; i < (sizeof(specials) / sizeof(specials[0])); i++) {
        const long11_special_t *c = &specials[i];
        long double got;
        int32_t raised;
        pok_bool_t ok;

        long_id(c->name, id, sizeof(id));
        signgam = 0;
        (void) feclearexcept(FE_ALL_EXCEPT);
        got = call_long11(c->name, c->x);
        raised = fetestexcept(c->checked);
        (void) feclearexcept(FE_ALL_EXCEPT);
        (void) snprintf(what, sizeof(what), "%s(%La) special case %u",
                        c->name, c->x, (unsigned int) i);
        ok = (same_long(got, c->result) && (raised == c->raised)) ?
            TRUE : FALSE;
        if ((c->sign != 0) && (signgam != c->sign)) {
            ok = FALSE;
        }
        check_hlr(id, c->hlr, what, ok);
    }
    for (i = 0U; i < (sizeof(signs) / sizeof(signs[0])); i++) {
        const long11_sign_t *c = &signs[i];

        signgam = 0;
        (void) lgammal(c->x);
        (void) snprintf(what, sizeof(what), "signgam of lgammal(%La)", c->x);
        check_hlr("LGAMMAL_LGAMMAL", c->hlr, what,
                  (signgam == c->sign) ? TRUE : FALSE);
    }
}

/* Checks that the environment of a process starts as the default one. */
static void check_default_start(const char *process)
{
    char name[NAME_SIZE];

    (void) snprintf(name, sizeof(name), "SRQ_LIBM_FENV_012: %s starts with "
                    "the default environment", process);
    check_true(name, (fegetround() == FE_TONEAREST) &&
                     (fetestexcept(FE_ALL_EXCEPT) == 0));
}

/*
 * The process ENV_B: its environment starts as the default one, whatever
 * ENV_A and the main process set in theirs; it then changes its own.
 */
static void env_b(void)
{
    check_default_start("ENV_B");
    (void) fesetround(FE_DOWNWARD);
    (void) feraiseexcept(FE_OVERFLOW);
    STOP_SELF();
}

/*
 * The process ENV_A: its environment starts as the default one; it sets
 * its own, lets ENV_B run, and checks that its environment is still the one
 * it set. It prints the DONE line.
 */
static void env_a(void)
{
    RETURN_CODE_TYPE ret;

    check_default_start("ENV_A");
    (void) fesetround(FE_UPWARD);
    (void) feraiseexcept(FE_INEXACT);
    TIMED_WAIT(ENV_WAIT, &ret);
    check_int("TIMED_WAIT() in ENV_A", ret, NO_ERROR);
    check_true("each process has its own floating-point environment",
               (fegetround() == FE_UPWARD) &&
               (fetestexcept(FE_ALL_EXCEPT) == FE_INEXACT));
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

/* Creates and starts a process of the test. */
static RETURN_CODE_TYPE start_process(void (*entry)(void), const char *name,
                                      PRIORITY_TYPE priority)
{
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = 8192,
        .BASE_PRIORITY = priority,
        .DEADLINE = SOFT,
        .ENTRY_POINT = entry,
    };
    size_t i = 0U;

    while ((name[i] != '\0') && (i < (sizeof(attrs.NAME) - 1U))) {
        attrs.NAME[i] = name[i];
        i++;
    }
    attrs.NAME[i] = '\0';
    CREATE_PROCESS(&attrs, &pid, &ret);
    if (ret == NO_ERROR) {
        START(pid, &ret);
    }
    return ret;
}

void main(void)
{
    RETURN_CODE_TYPE ret;

    test_header();
    test_classification();
    test_comparison();
    test_comparison_long();
    test_fenv_flags();
    test_fenv_rounding();
    test_fenv_env();
    test_fenv_quiet();
    test_accuracy();
    test_specials();
    test_exact();
    test_overflow();
    test_lgamma();
    test_tgamma_negative();
    test_bessel();
    test_bessel_specials();
    test_binary();
    test_rint();
    test_directed();
    test_signaling();
    test_nearbyint();
    test_conversions();
    test_remquo();
    test_toward_and_nan();
    test_fma();
    test_long();
    test_long3();
    test_long4();
    test_long5();
    test_long6();
    test_long7();
    test_long8();
    test_long9();
    test_long10();
    test_long11();
    fails += tgmath_test();
    fails += tf_test();
    /* The main process leaves a changed environment behind. */
    (void) fesetround(FE_TOWARDZERO);
    (void) feraiseexcept(FE_DIVBYZERO);
    ret = start_process(env_a, "ENV_A", 20);
    check_int("start ENV_A", ret, NO_ERROR);
    if (ret == NO_ERROR) {
        ret = start_process(env_b, "ENV_B", 10);
        check_int("start ENV_B", ret, NO_ERROR);
    }
    if (ret == NO_ERROR) {
        SET_PARTITION_MODE(NORMAL, &ret);
    }
    /* Reached only if the processes could not run. */
    check_true("processes ENV_A and ENV_B run in NORMAL mode", FALSE);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}
