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
 */

/*
 * libm test, partition P1.
 *
 * Checks libpok's mathematical library from the main process: the types,
 * constants and macros of <math.h>, the classification macros for float,
 * double and long double (each through its own function: a float
 * subnormal is not a double subnormal, a long double maximum is not a
 * double infinity), and the comparison macros. The references are written
 * with GCC's built-in constants and hexadecimal constants, not with the
 * functions under test. The last line is "P1 DONE: <n> failure(s)" (see
 * tests/README). Checks named after a requirement (HLRQ_..., SRQ_...)
 * verify it.
 *
 * MISRA C:2025 Dir 1.2 deviation (this file): the reference values are
 * GCC's built-in infinities and NaNs (__builtin_inff(), __builtin_nansf(),
 * ...), which C can't write otherwise.
 */

#include <math.h>
#include <float.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/process.h>

/* The length of the name of a check. */
#define NAME_SIZE 96

/* The number of classification macros: fpclassify() ... signbit(). */
#define N_MACROS 6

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

void main(void)
{
    test_header();
    test_classification();
    test_comparison();
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}
