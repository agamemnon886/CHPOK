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
 * keeps its own.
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
 * process in NORMAL mode (ENV_A prints the DONE line). The references are
 * written with GCC's built-in constants and hexadecimal constants, not with
 * the functions under test. The last line is "P1 DONE: <n> failure(s)" (see
 * tests/README). Checks named after a requirement (HLRQ_..., SRQ_...)
 * verify it.
 *
 * MISRA C:2025 Rule 21.12 deviation (this file): the test checks the
 * functions of libpok's <fenv.h>, so it has to use them.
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
#include <fenv.h>
#include <arinc653/types.h>
#include <arinc653/process.h>
#include <arinc653/partition.h>
#include <arinc653/time.h>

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

/* The time that the process ENV_A waits for ENV_B: 10 ms, in nanoseconds. */
#define ENV_WAIT 10000000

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
    test_fenv_flags();
    test_fenv_rounding();
    test_fenv_env();
    test_fenv_quiet();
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
