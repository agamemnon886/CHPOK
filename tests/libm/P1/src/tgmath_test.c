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
 * Modified by Kirill Brazhnikov, 2026-12-24: the checks of tg_one(),
 * tg_exact(), tg_two() and tg_mixed() are split into functions of 30 checks at
 * most, whose frames fit in the stack of the main process with clang.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: tg_two_hypot(), tg_mixed_fmax(),
 * tg_mixed_hypot() and tg_mixed_remainder() are split again: with SANITIZE=1 on
 * arm64, the stack could be too small for them (make stack-report).
 */

/*
 * Checks of <tgmath.h> for the libm test (partition P1): for each
 * type-generic macro, that it calls the version of its function that the
 * sizes of its arguments choose (SRQ_LIBM_TGMATH_001): the version for long
 * double if one of them is larger than a double, else the one for double if
 * one is larger than a float, else the one for float, at an argument of each
 * type (float, double, long double, and the integer types int32_t, of the
 * size of a float, and int64_t, of the size of a double) and, for the
 * functions of several arguments, at arguments of different types. Each
 * check compares the value of the macro with that of the version it must
 * call (the double version called as (name)(...), which the macro doesn't
 * replace), and with the values of the other versions that the arguments
 * tell apart, which must differ from it. Arguments that the narrower types
 * can't hold tell the versions of a function with an exact result apart; at
 * float arguments, such a function gives the same value in each version,
 * and the check compares only the value of the macro with it. The
 * checks of SRQ_LIBM_TGMATH_002 add TG_PROBE, a float, to the value of each
 * macro whose function returns a floating type, at float arguments: the sum
 * is that of a long double, which keeps it, not that of a float, which
 * rounds it off.
 *
 * MISRA C:2025 Rule 21.11 deviation (this file): the test checks the macros
 * of <tgmath.h>, so it includes the header.
 *
 * MISRA C:2025 Rule 21.23 deviation (this file): the test calls the macros
 * of several arguments with arguments of different types, to check the
 * version that they choose.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <tgmath.h>
#include "tgmath_test.h"

/* The number of checks that failed. */
static int32_t tg_fails;

/* Reports a check, which passed if ok is true. */
static void tg_report(const char *name, bool ok)
{
    if (ok) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL\n", name);
        tg_fails++;
    }
}

/*
 * Checks a value of a type-generic macro: got, the value of the macro, is
 * want, the value of the version that it must call, and differs from a and
 * b, the values of other versions at the same arguments.
 */
static void tg_check(const char *name, long double got, long double want,
                     long double a, long double b)
{
    tg_report(name, (got == want) && (want != a) && (want != b));
}

/*
 * Checks a value of a type-generic macro at arguments where the other
 * versions give the same value: got, the value of the macro, is want.
 */
static void tg_check_same(const char *name, long double got,
                          long double want)
{
    tg_report(name, got == want);
}

/*
 * Checks the type of the value of a type-generic macro whose function
 * returns a floating type: got, the value of the macro plus TG_PROBE, is the
 * long double sum of v, the value of the float version, and TG_PROBE, which
 * the float sum rounds off.
 */
static void tg_check_long(const char *name, long double got, float v)
{
    long double sum = (long double) v + (long double) TG_PROBE;

    tg_report(name, (got == sum) && (sum != (long double) (v + TG_PROBE)));
}

/*
 * Checks the functions of one argument with an inexact result, at an argument
 * of each type: acos(), asin(), atan(), acosh() and asinh(). The functions of
 * the test are kept small: each call needs its own part of the frame, and the
 * stack of the main process has 8 KB.
 */
static void tg_one(void)
{
    float xf;
    double xd;
    long double xl;
    int32_t x32;
    int64_t x64;

    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: acos(float)", acos(xf), acosf(xf),
             (acos)((double) xf), acosl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: acos(double)", acos(xd), (acos)(xd),
             acosf((float) xd), acosl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: acos(long double)", acos(xl), acosl(xl),
             acosf((float) xl), (acos)((double) xl));
    x32 = 0;
    tg_check("SRQ_LIBM_TGMATH_001: acos(int32_t)", acos(x32),
             acosf((float) x32), (acos)((double) x32),
             acosl((long double) x32));
    x64 = 0;
    tg_check("SRQ_LIBM_TGMATH_001: acos(int64_t)", acos(x64),
             (acos)((double) x64), acosf((float) x64),
             acosl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: asin(float)", asin(xf), asinf(xf),
             (asin)((double) xf), asinl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: asin(double)", asin(xd), (asin)(xd),
             asinf((float) xd), asinl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: asin(long double)", asin(xl), asinl(xl),
             asinf((float) xl), (asin)((double) xl));
    x32 = 1;
    tg_check("SRQ_LIBM_TGMATH_001: asin(int32_t)", asin(x32),
             asinf((float) x32), (asin)((double) x32),
             asinl((long double) x32));
    x64 = 1;
    tg_check("SRQ_LIBM_TGMATH_001: asin(int64_t)", asin(x64),
             (asin)((double) x64), asinf((float) x64),
             asinl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: atan(float)", atan(xf), atanf(xf),
             (atan)((double) xf), atanl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: atan(double)", atan(xd), (atan)(xd),
             atanf((float) xd), atanl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: atan(long double)", atan(xl), atanl(xl),
             atanf((float) xl), (atan)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: atan(int32_t)", atan(x32),
             atanf((float) x32), (atan)((double) x32),
             atanl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: atan(int64_t)", atan(x64),
             (atan)((double) x64), atanf((float) x64),
             atanl((long double) x64));
    xf = 1.3f;
    tg_check("SRQ_LIBM_TGMATH_001: acosh(float)", acosh(xf), acoshf(xf),
             (acosh)((double) xf), acoshl((long double) xf));
    xd = 1.3;
    tg_check("SRQ_LIBM_TGMATH_001: acosh(double)", acosh(xd), (acosh)(xd),
             acoshf((float) xd), acoshl((long double) xd));
    xl = 1.3L;
    tg_check("SRQ_LIBM_TGMATH_001: acosh(long double)", acosh(xl), acoshl(xl),
             acoshf((float) xl), (acosh)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: acosh(int32_t)", acosh(x32),
             acoshf((float) x32), (acosh)((double) x32),
             acoshl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: acosh(int64_t)", acosh(x64),
             (acosh)((double) x64), acoshf((float) x64),
             acoshl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: asinh(float)", asinh(xf), asinhf(xf),
             (asinh)((double) xf), asinhl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: asinh(double)", asinh(xd), (asinh)(xd),
             asinhf((float) xd), asinhl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: asinh(long double)", asinh(xl), asinhl(xl),
             asinhf((float) xl), (asinh)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: asinh(int32_t)", asinh(x32),
             asinhf((float) x32), (asinh)((double) x32),
             asinhl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: asinh(int64_t)", asinh(x64),
             (asinh)((double) x64), asinhf((float) x64),
             asinhl((long double) x64));
}

/*
 * The same for atanh(), cos(), sin(), tan() and cosh().
 */
static void tg_one_atanh(void)
{
    float xf;
    double xd;
    long double xl;
    int32_t x32;
    int64_t x64;

    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: atanh(float)", atanh(xf), atanhf(xf),
             (atanh)((double) xf), atanhl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: atanh(double)", atanh(xd), (atanh)(xd),
             atanhf((float) xd), atanhl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: atanh(long double)", atanh(xl), atanhl(xl),
             atanhf((float) xl), (atanh)((double) xl));
    x32 = 0;
    tg_check_same("SRQ_LIBM_TGMATH_001: atanh(int32_t)", atanh(x32),
                  atanhf((float) x32));
    x64 = 0;
    tg_check_same("SRQ_LIBM_TGMATH_001: atanh(int64_t)", atanh(x64),
                  (atanh)((double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: cos(float)", cos(xf), cosf(xf),
             (cos)((double) xf), cosl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: cos(double)", cos(xd), (cos)(xd),
             cosf((float) xd), cosl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: cos(long double)", cos(xl), cosl(xl),
             cosf((float) xl), (cos)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: cos(int32_t)", cos(x32), cosf((float) x32),
             (cos)((double) x32), cosl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: cos(int64_t)", cos(x64), (cos)((double) x64),
             cosf((float) x64), cosl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: sin(float)", sin(xf), sinf(xf),
             (sin)((double) xf), sinl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: sin(double)", sin(xd), (sin)(xd),
             sinf((float) xd), sinl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: sin(long double)", sin(xl), sinl(xl),
             sinf((float) xl), (sin)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: sin(int32_t)", sin(x32), sinf((float) x32),
             (sin)((double) x32), sinl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: sin(int64_t)", sin(x64), (sin)((double) x64),
             sinf((float) x64), sinl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: tan(float)", tan(xf), tanf(xf),
             (tan)((double) xf), tanl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: tan(double)", tan(xd), (tan)(xd),
             tanf((float) xd), tanl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: tan(long double)", tan(xl), tanl(xl),
             tanf((float) xl), (tan)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: tan(int32_t)", tan(x32), tanf((float) x32),
             (tan)((double) x32), tanl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: tan(int64_t)", tan(x64), (tan)((double) x64),
             tanf((float) x64), tanl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: cosh(float)", cosh(xf), coshf(xf),
             (cosh)((double) xf), coshl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: cosh(double)", cosh(xd), (cosh)(xd),
             coshf((float) xd), coshl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: cosh(long double)", cosh(xl), coshl(xl),
             coshf((float) xl), (cosh)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: cosh(int32_t)", cosh(x32),
             coshf((float) x32), (cosh)((double) x32),
             coshl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: cosh(int64_t)", cosh(x64),
             (cosh)((double) x64), coshf((float) x64),
             coshl((long double) x64));
}

/*
 * The same for sinh(), tanh(), exp(), log() and sqrt().
 */
static void tg_one_sinh(void)
{
    float xf;
    double xd;
    long double xl;
    int32_t x32;
    int64_t x64;

    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: sinh(float)", sinh(xf), sinhf(xf),
             (sinh)((double) xf), sinhl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: sinh(double)", sinh(xd), (sinh)(xd),
             sinhf((float) xd), sinhl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: sinh(long double)", sinh(xl), sinhl(xl),
             sinhf((float) xl), (sinh)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: sinh(int32_t)", sinh(x32),
             sinhf((float) x32), (sinh)((double) x32),
             sinhl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: sinh(int64_t)", sinh(x64),
             (sinh)((double) x64), sinhf((float) x64),
             sinhl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: tanh(float)", tanh(xf), tanhf(xf),
             (tanh)((double) xf), tanhl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: tanh(double)", tanh(xd), (tanh)(xd),
             tanhf((float) xd), tanhl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: tanh(long double)", tanh(xl), tanhl(xl),
             tanhf((float) xl), (tanh)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: tanh(int32_t)", tanh(x32),
             tanhf((float) x32), (tanh)((double) x32),
             tanhl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: tanh(int64_t)", tanh(x64),
             (tanh)((double) x64), tanhf((float) x64),
             tanhl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: exp(float)", exp(xf), expf(xf),
             (exp)((double) xf), expl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: exp(double)", exp(xd), (exp)(xd),
             expf((float) xd), expl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: exp(long double)", exp(xl), expl(xl),
             expf((float) xl), (exp)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: exp(int32_t)", exp(x32), expf((float) x32),
             (exp)((double) x32), expl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: exp(int64_t)", exp(x64), (exp)((double) x64),
             expf((float) x64), expl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: log(float)", log(xf), logf(xf),
             (log)((double) xf), logl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: log(double)", log(xd), (log)(xd),
             logf((float) xd), logl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: log(long double)", log(xl), logl(xl),
             logf((float) xl), (log)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: log(int32_t)", log(x32), logf((float) x32),
             (log)((double) x32), logl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: log(int64_t)", log(x64), (log)((double) x64),
             logf((float) x64), logl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: sqrt(float)", sqrt(xf), sqrtf(xf),
             (sqrt)((double) xf), sqrtl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: sqrt(double)", sqrt(xd), (sqrt)(xd),
             sqrtf((float) xd), sqrtl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: sqrt(long double)", sqrt(xl), sqrtl(xl),
             sqrtf((float) xl), (sqrt)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: sqrt(int32_t)", sqrt(x32),
             sqrtf((float) x32), (sqrt)((double) x32),
             sqrtl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: sqrt(int64_t)", sqrt(x64),
             (sqrt)((double) x64), sqrtf((float) x64),
             sqrtl((long double) x64));
}

/*
 * The same for cbrt(), erf(), erfc(), exp2() and expm1().
 */
static void tg_one_cbrt(void)
{
    float xf;
    double xd;
    long double xl;
    int32_t x32;
    int64_t x64;

    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: cbrt(float)", cbrt(xf), cbrtf(xf),
             (cbrt)((double) xf), cbrtl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: cbrt(double)", cbrt(xd), (cbrt)(xd),
             cbrtf((float) xd), cbrtl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: cbrt(long double)", cbrt(xl), cbrtl(xl),
             cbrtf((float) xl), (cbrt)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: cbrt(int32_t)", cbrt(x32),
             cbrtf((float) x32), (cbrt)((double) x32),
             cbrtl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: cbrt(int64_t)", cbrt(x64),
             (cbrt)((double) x64), cbrtf((float) x64),
             cbrtl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: erf(float)", erf(xf), erff(xf),
             (erf)((double) xf), erfl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: erf(double)", erf(xd), (erf)(xd),
             erff((float) xd), erfl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: erf(long double)", erf(xl), erfl(xl),
             erff((float) xl), (erf)((double) xl));
    x32 = 1;
    tg_check("SRQ_LIBM_TGMATH_001: erf(int32_t)", erf(x32), erff((float) x32),
             (erf)((double) x32), erfl((long double) x32));
    x64 = 1;
    tg_check("SRQ_LIBM_TGMATH_001: erf(int64_t)", erf(x64), (erf)((double) x64),
             erff((float) x64), erfl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: erfc(float)", erfc(xf), erfcf(xf),
             (erfc)((double) xf), erfcl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: erfc(double)", erfc(xd), (erfc)(xd),
             erfcf((float) xd), erfcl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: erfc(long double)", erfc(xl), erfcl(xl),
             erfcf((float) xl), (erfc)((double) xl));
    x32 = 1;
    tg_check("SRQ_LIBM_TGMATH_001: erfc(int32_t)", erfc(x32),
             erfcf((float) x32), (erfc)((double) x32),
             erfcl((long double) x32));
    x64 = 1;
    tg_check("SRQ_LIBM_TGMATH_001: erfc(int64_t)", erfc(x64),
             (erfc)((double) x64), erfcf((float) x64),
             erfcl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: exp2(float)", exp2(xf), exp2f(xf),
             (exp2)((double) xf), exp2l((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: exp2(double)", exp2(xd), (exp2)(xd),
             exp2f((float) xd), exp2l((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: exp2(long double)", exp2(xl), exp2l(xl),
             exp2f((float) xl), (exp2)((double) xl));
    x32 = 3;
    tg_check_same("SRQ_LIBM_TGMATH_001: exp2(int32_t)", exp2(x32),
                  exp2f((float) x32));
    x64 = 3;
    tg_check_same("SRQ_LIBM_TGMATH_001: exp2(int64_t)", exp2(x64),
                  (exp2)((double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: expm1(float)", expm1(xf), expm1f(xf),
             (expm1)((double) xf), expm1l((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: expm1(double)", expm1(xd), (expm1)(xd),
             expm1f((float) xd), expm1l((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: expm1(long double)", expm1(xl), expm1l(xl),
             expm1f((float) xl), (expm1)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: expm1(int32_t)", expm1(x32),
             expm1f((float) x32), (expm1)((double) x32),
             expm1l((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: expm1(int64_t)", expm1(x64),
             (expm1)((double) x64), expm1f((float) x64),
             expm1l((long double) x64));
}

/*
 * The same for lgamma(), log10(), log1p(), log2() and tgamma().
 */
static void tg_one_lgamma(void)
{
    float xf;
    double xd;
    long double xl;
    int32_t x32;
    int64_t x64;

    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: lgamma(float)", lgamma(xf), lgammaf(xf),
             (lgamma)((double) xf), lgammal((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: lgamma(double)", lgamma(xd), (lgamma)(xd),
             lgammaf((float) xd), lgammal((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: lgamma(long double)", lgamma(xl),
             lgammal(xl), lgammaf((float) xl), (lgamma)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: lgamma(int32_t)", lgamma(x32),
             lgammaf((float) x32), (lgamma)((double) x32),
             lgammal((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: lgamma(int64_t)", lgamma(x64),
             (lgamma)((double) x64), lgammaf((float) x64),
             lgammal((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: log10(float)", log10(xf), log10f(xf),
             (log10)((double) xf), log10l((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: log10(double)", log10(xd), (log10)(xd),
             log10f((float) xd), log10l((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: log10(long double)", log10(xl), log10l(xl),
             log10f((float) xl), (log10)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: log10(int32_t)", log10(x32),
             log10f((float) x32), (log10)((double) x32),
             log10l((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: log10(int64_t)", log10(x64),
             (log10)((double) x64), log10f((float) x64),
             log10l((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: log1p(float)", log1p(xf), log1pf(xf),
             (log1p)((double) xf), log1pl((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: log1p(double)", log1p(xd), (log1p)(xd),
             log1pf((float) xd), log1pl((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: log1p(long double)", log1p(xl), log1pl(xl),
             log1pf((float) xl), (log1p)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: log1p(int32_t)", log1p(x32),
             log1pf((float) x32), (log1p)((double) x32),
             log1pl((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: log1p(int64_t)", log1p(x64),
             (log1p)((double) x64), log1pf((float) x64),
             log1pl((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: log2(float)", log2(xf), log2f(xf),
             (log2)((double) xf), log2l((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: log2(double)", log2(xd), (log2)(xd),
             log2f((float) xd), log2l((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: log2(long double)", log2(xl), log2l(xl),
             log2f((float) xl), (log2)((double) xl));
    x32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: log2(int32_t)", log2(x32),
             log2f((float) x32), (log2)((double) x32),
             log2l((long double) x32));
    x64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: log2(int64_t)", log2(x64),
             (log2)((double) x64), log2f((float) x64),
             log2l((long double) x64));
    xf = 0.3f;
    tg_check("SRQ_LIBM_TGMATH_001: tgamma(float)", tgamma(xf), tgammaf(xf),
             (tgamma)((double) xf), tgammal((long double) xf));
    xd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: tgamma(double)", tgamma(xd), (tgamma)(xd),
             tgammaf((float) xd), tgammal((long double) xd));
    xl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: tgamma(long double)", tgamma(xl),
             tgammal(xl), tgammaf((float) xl), (tgamma)((double) xl));
    x32 = 30;
    tg_check("SRQ_LIBM_TGMATH_001: tgamma(int32_t)", tgamma(x32),
             tgammaf((float) x32), (tgamma)((double) x32),
             tgammal((long double) x32));
    x64 = 30;
    tg_check("SRQ_LIBM_TGMATH_001: tgamma(int64_t)", tgamma(x64),
             (tgamma)((double) x64), tgammaf((float) x64),
             tgammal((long double) x64));
}

/*
 * Checks the functions of one argument with an exact result, at an argument of
 * each type that the narrower types can't hold: fabs(), ceil(), floor() and
 * trunc().
 */
static void tg_exact(void)
{
    float xf;
    double xd;
    long double xl;
    int32_t x32;
    int64_t x64;

    xf = -0.3f;
    tg_check_same("SRQ_LIBM_TGMATH_001: fabs(float)", fabs(xf), fabsf(xf));
    xd = -0.3;
    tg_check("SRQ_LIBM_TGMATH_001: fabs(double)", fabs(xd), (fabs)(xd),
             fabsf((float) xd), fabsf((float) xd));
    xl = -0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fabs(long double)", fabs(xl), fabsl(xl),
             fabsf((float) xl), (fabs)((double) xl));
    x32 = -16777217;
    tg_check("SRQ_LIBM_TGMATH_001: fabs(int32_t)", fabs(x32),
             fabsf((float) x32), (fabs)((double) x32),
             fabsl((long double) x32));
    x64 = -9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: fabs(int64_t)", fabs(x64),
             (fabs)((double) x64), fabsf((float) x64),
             fabsl((long double) x64));
    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: ceil(float)", ceil(xf), ceilf(xf));
    xd = 16777216.5;
    tg_check("SRQ_LIBM_TGMATH_001: ceil(double)", ceil(xd), (ceil)(xd),
             ceilf((float) xd), ceilf((float) xd));
    xl = 9007199254740992.5L;
    tg_check("SRQ_LIBM_TGMATH_001: ceil(long double)", ceil(xl), ceill(xl),
             ceilf((float) xl), (ceil)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: ceil(int32_t)", ceil(x32),
             ceilf((float) x32), (ceil)((double) x32),
             ceill((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: ceil(int64_t)", ceil(x64),
             (ceil)((double) x64), ceilf((float) x64),
             ceill((long double) x64));
    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: floor(float)", floor(xf), floorf(xf));
    xd = 16777217.5;
    tg_check("SRQ_LIBM_TGMATH_001: floor(double)", floor(xd), (floor)(xd),
             floorf((float) xd), floorf((float) xd));
    xl = 9007199254740993.5L;
    tg_check("SRQ_LIBM_TGMATH_001: floor(long double)", floor(xl), floorl(xl),
             floorf((float) xl), (floor)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: floor(int32_t)", floor(x32),
             floorf((float) x32), (floor)((double) x32),
             floorl((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: floor(int64_t)", floor(x64),
             (floor)((double) x64), floorf((float) x64),
             floorl((long double) x64));
    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: trunc(float)", trunc(xf), truncf(xf));
    xd = 16777217.5;
    tg_check("SRQ_LIBM_TGMATH_001: trunc(double)", trunc(xd), (trunc)(xd),
             truncf((float) xd), truncf((float) xd));
    xl = 9007199254740993.5L;
    tg_check("SRQ_LIBM_TGMATH_001: trunc(long double)", trunc(xl), truncl(xl),
             truncf((float) xl), (trunc)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: trunc(int32_t)", trunc(x32),
             truncf((float) x32), (trunc)((double) x32),
             truncl((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: trunc(int64_t)", trunc(x64),
             (trunc)((double) x64), truncf((float) x64),
             truncl((long double) x64));
}

/*
 * The same for round(), rint(), nearbyint() and logb().
 */
static void tg_exact_round(void)
{
    float xf;
    double xd;
    long double xl;
    int32_t x32;
    int64_t x64;

    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: round(float)", round(xf), roundf(xf));
    xd = 16777216.5;
    tg_check("SRQ_LIBM_TGMATH_001: round(double)", round(xd), (round)(xd),
             roundf((float) xd), roundf((float) xd));
    xl = 9007199254740992.5L;
    tg_check("SRQ_LIBM_TGMATH_001: round(long double)", round(xl), roundl(xl),
             roundf((float) xl), (round)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: round(int32_t)", round(x32),
             roundf((float) x32), (round)((double) x32),
             roundl((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: round(int64_t)", round(x64),
             (round)((double) x64), roundf((float) x64),
             roundl((long double) x64));
    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: rint(float)", rint(xf), rintf(xf));
    xd = 16777216.75;
    tg_check("SRQ_LIBM_TGMATH_001: rint(double)", rint(xd), (rint)(xd),
             rintf((float) xd), rintf((float) xd));
    xl = 9007199254740992.75L;
    tg_check("SRQ_LIBM_TGMATH_001: rint(long double)", rint(xl), rintl(xl),
             rintf((float) xl), (rint)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: rint(int32_t)", rint(x32),
             rintf((float) x32), (rint)((double) x32),
             rintl((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: rint(int64_t)", rint(x64),
             (rint)((double) x64), rintf((float) x64),
             rintl((long double) x64));
    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: nearbyint(float)", nearbyint(xf),
                  nearbyintf(xf));
    xd = 16777216.75;
    tg_check("SRQ_LIBM_TGMATH_001: nearbyint(double)", nearbyint(xd),
             (nearbyint)(xd), nearbyintf((float) xd), nearbyintf((float) xd));
    xl = 9007199254740992.75L;
    tg_check("SRQ_LIBM_TGMATH_001: nearbyint(long double)", nearbyint(xl),
             nearbyintl(xl), nearbyintf((float) xl), (nearbyint)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: nearbyint(int32_t)", nearbyint(x32),
             nearbyintf((float) x32), (nearbyint)((double) x32),
             nearbyintl((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: nearbyint(int64_t)", nearbyint(x64),
             (nearbyint)((double) x64), nearbyintf((float) x64),
             nearbyintl((long double) x64));
    xf = 0.3f;
    tg_check_same("SRQ_LIBM_TGMATH_001: logb(float)", logb(xf), logbf(xf));
    xd = 33554431.5;
    tg_check("SRQ_LIBM_TGMATH_001: logb(double)", logb(xd), (logb)(xd),
             logbf((float) xd), logbf((float) xd));
    xl = 18014398509481983.5L;
    tg_check("SRQ_LIBM_TGMATH_001: logb(long double)", logb(xl), logbl(xl),
             logbf((float) xl), (logb)((double) xl));
    x32 = 33554431;
    tg_check("SRQ_LIBM_TGMATH_001: logb(int32_t)", logb(x32),
             logbf((float) x32), (logb)((double) x32),
             logbl((long double) x32));
    x64 = 18014398172020737;
    tg_check("SRQ_LIBM_TGMATH_001: logb(int64_t)", logb(x64),
             (logb)((double) x64), logbf((float) x64), logbf((float) x64));
}

/*
 * The same for ilogb(), lrint(), llrint() and lround().
 */
static void tg_exact_ilogb(void)
{
    float xf;
    double xd;
    long double xl;
    int32_t x32;
    int64_t x64;

    xf = 0.3f;
    tg_check_same("SRQ_LIBM_TGMATH_001: ilogb(float)", ilogb(xf), ilogbf(xf));
    xd = 33554431.5;
    tg_check("SRQ_LIBM_TGMATH_001: ilogb(double)", ilogb(xd), (ilogb)(xd),
             ilogbf((float) xd), ilogbf((float) xd));
    xl = 18014398509481983.5L;
    tg_check("SRQ_LIBM_TGMATH_001: ilogb(long double)", ilogb(xl), ilogbl(xl),
             ilogbf((float) xl), (ilogb)((double) xl));
    x32 = 33554431;
    tg_check("SRQ_LIBM_TGMATH_001: ilogb(int32_t)", ilogb(x32),
             ilogbf((float) x32), (ilogb)((double) x32),
             ilogbl((long double) x32));
    x64 = 18014398172020737;
    tg_check("SRQ_LIBM_TGMATH_001: ilogb(int64_t)", ilogb(x64),
             (ilogb)((double) x64), ilogbf((float) x64), ilogbf((float) x64));
    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: lrint(float)", lrint(xf), lrintf(xf));
    xd = 16777216.75;
    tg_check("SRQ_LIBM_TGMATH_001: lrint(double)", lrint(xd), (lrint)(xd),
             lrintf((float) xd), lrintf((float) xd));
    xl = 9007199254740992.75L;
    tg_check("SRQ_LIBM_TGMATH_001: lrint(long double)", lrint(xl), lrintl(xl),
             lrintf((float) xl), (lrint)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: lrint(int32_t)", lrint(x32),
             lrintf((float) x32), (lrint)((double) x32),
             lrintl((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: lrint(int64_t)", lrint(x64),
             (lrint)((double) x64), lrintf((float) x64),
             lrintl((long double) x64));
    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: llrint(float)", llrint(xf),
                  llrintf(xf));
    xd = 16777216.75;
    tg_check("SRQ_LIBM_TGMATH_001: llrint(double)", llrint(xd), (llrint)(xd),
             llrintf((float) xd), llrintf((float) xd));
    xl = 9007199254740992.75L;
    tg_check("SRQ_LIBM_TGMATH_001: llrint(long double)", llrint(xl),
             llrintl(xl), llrintf((float) xl), (llrint)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: llrint(int32_t)", llrint(x32),
             llrintf((float) x32), (llrint)((double) x32),
             llrintl((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: llrint(int64_t)", llrint(x64),
             (llrint)((double) x64), llrintf((float) x64),
             llrintl((long double) x64));
    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: lround(float)", lround(xf),
                  lroundf(xf));
    xd = 16777216.5;
    tg_check("SRQ_LIBM_TGMATH_001: lround(double)", lround(xd), (lround)(xd),
             lroundf((float) xd), lroundf((float) xd));
    xl = 9007199254740992.5L;
    tg_check("SRQ_LIBM_TGMATH_001: lround(long double)", lround(xl),
             lroundl(xl), lroundf((float) xl), (lround)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: lround(int32_t)", lround(x32),
             lroundf((float) x32), (lround)((double) x32),
             lroundl((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: lround(int64_t)", lround(x64),
             (lround)((double) x64), lroundf((float) x64),
             lroundl((long double) x64));
}

/*
 * The same for  and llround().
 */
static void tg_exact_llround(void)
{
    float xf;
    double xd;
    long double xl;
    int32_t x32;
    int64_t x64;

    xf = 1.5f;
    tg_check_same("SRQ_LIBM_TGMATH_001: llround(float)", llround(xf),
                  llroundf(xf));
    xd = 16777216.5;
    tg_check("SRQ_LIBM_TGMATH_001: llround(double)", llround(xd), (llround)(xd),
             llroundf((float) xd), llroundf((float) xd));
    xl = 9007199254740992.5L;
    tg_check("SRQ_LIBM_TGMATH_001: llround(long double)", llround(xl),
             llroundl(xl), llroundf((float) xl), (llround)((double) xl));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: llround(int32_t)", llround(x32),
             llroundf((float) x32), (llround)((double) x32),
             llroundl((long double) x32));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: llround(int64_t)", llround(x64),
             (llround)((double) x64), llroundf((float) x64),
             llroundl((long double) x64));
}

/*
 * Checks frexp(), ldexp(), scalbn(), scalbln() and nexttoward(), whose other
 * parameter is not generic.
 */
static void tg_exponent(void)
{
    float xf;
    double xd;
    long double tl;
    long double xl;
    int32_t ei;
    int32_t q0;
    int32_t q1;
    int32_t q2;
    int32_t q3;
    int32_t x32;
    int64_t en;
    int64_t x64;

    xf = 0.3f;
    tg_check_same("SRQ_LIBM_TGMATH_001: frexp(float, int *)", frexp(xf, &q0),
                  frexpf(xf, &q1));
    xd = 16777217.0;
    tg_check("SRQ_LIBM_TGMATH_001: frexp(double, int *)", frexp(xd, &q0),
             (frexp)(xd, &q2), frexpf((float) xd, &q1),
             frexpf((float) xd, &q1));
    xl = 9007199254740993.0L;
    tg_check("SRQ_LIBM_TGMATH_001: frexp(long double, int *)", frexp(xl, &q0),
             frexpl(xl, &q3), frexpf((float) xl, &q1),
             (frexp)((double) xl, &q2));
    x32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: frexp(int32_t, int *)", frexp(x32, &q0),
             frexpf((float) x32, &q1), (frexp)((double) x32, &q2),
             frexpl((long double) x32, &q3));
    x64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: frexp(int64_t, int *)", frexp(x64, &q0),
             (frexp)((double) x64, &q2), frexpf((float) x64, &q1),
             frexpl((long double) x64, &q3));
    xf = 0.3f;
    ei = -140;
    tg_check("SRQ_LIBM_TGMATH_001: ldexp(float, int)", ldexp(xf, ei),
             ldexpf(xf, ei), (ldexp)((double) xf, ei),
             ldexpl((long double) xf, ei));
    xd = 0.3;
    ei = -1060;
    tg_check("SRQ_LIBM_TGMATH_001: ldexp(double, int)", ldexp(xd, ei),
             (ldexp)(xd, ei), ldexpf((float) xd, ei),
             ldexpl((long double) xd, ei));
    xl = 0.3L;
    ei = 1;
    tg_check("SRQ_LIBM_TGMATH_001: ldexp(long double, int)", ldexp(xl, ei),
             ldexpl(xl, ei), ldexpf((float) xl, ei), (ldexp)((double) xl, ei));
    x32 = 16777217;
    ei = 1;
    tg_check("SRQ_LIBM_TGMATH_001: ldexp(int32_t, int)", ldexp(x32, ei),
             ldexpf((float) x32, ei), (ldexp)((double) x32, ei),
             ldexpl((long double) x32, ei));
    x64 = 9007199791611905;
    ei = 1;
    tg_check("SRQ_LIBM_TGMATH_001: ldexp(int64_t, int)", ldexp(x64, ei),
             (ldexp)((double) x64, ei), ldexpf((float) x64, ei),
             ldexpl((long double) x64, ei));
    xf = 0.3f;
    ei = -140;
    tg_check("SRQ_LIBM_TGMATH_001: scalbn(float, int)", scalbn(xf, ei),
             scalbnf(xf, ei), (scalbn)((double) xf, ei),
             scalbnl((long double) xf, ei));
    xd = 0.3;
    ei = -1060;
    tg_check("SRQ_LIBM_TGMATH_001: scalbn(double, int)", scalbn(xd, ei),
             (scalbn)(xd, ei), scalbnf((float) xd, ei),
             scalbnl((long double) xd, ei));
    xl = 0.3L;
    ei = 1;
    tg_check("SRQ_LIBM_TGMATH_001: scalbn(long double, int)", scalbn(xl, ei),
             scalbnl(xl, ei), scalbnf((float) xl, ei),
             (scalbn)((double) xl, ei));
    x32 = 16777217;
    ei = 1;
    tg_check("SRQ_LIBM_TGMATH_001: scalbn(int32_t, int)", scalbn(x32, ei),
             scalbnf((float) x32, ei), (scalbn)((double) x32, ei),
             scalbnl((long double) x32, ei));
    x64 = 9007199791611905;
    ei = 1;
    tg_check("SRQ_LIBM_TGMATH_001: scalbn(int64_t, int)", scalbn(x64, ei),
             (scalbn)((double) x64, ei), scalbnf((float) x64, ei),
             scalbnl((long double) x64, ei));
    xf = 0.3f;
    en = -140;
    tg_check("SRQ_LIBM_TGMATH_001: scalbln(float, long)", scalbln(xf, en),
             scalblnf(xf, en), (scalbln)((double) xf, en),
             scalblnl((long double) xf, en));
    xd = 0.3;
    en = -1060;
    tg_check("SRQ_LIBM_TGMATH_001: scalbln(double, long)", scalbln(xd, en),
             (scalbln)(xd, en), scalblnf((float) xd, en),
             scalblnl((long double) xd, en));
    xl = 0.3L;
    en = 1;
    tg_check("SRQ_LIBM_TGMATH_001: scalbln(long double, long)", scalbln(xl, en),
             scalblnl(xl, en), scalblnf((float) xl, en),
             (scalbln)((double) xl, en));
    x32 = 16777217;
    en = 1;
    tg_check("SRQ_LIBM_TGMATH_001: scalbln(int32_t, long)", scalbln(x32, en),
             scalblnf((float) x32, en), (scalbln)((double) x32, en),
             scalblnl((long double) x32, en));
    x64 = 9007199791611905;
    en = 1;
    tg_check("SRQ_LIBM_TGMATH_001: scalbln(int64_t, long)", scalbln(x64, en),
             (scalbln)((double) x64, en), scalblnf((float) x64, en),
             scalblnl((long double) x64, en));
    xf = 1.0f;
    tl = 2.0L;
    tg_check("SRQ_LIBM_TGMATH_001: nexttoward(float, long double)",
             nexttoward(xf, tl), nexttowardf(xf, tl),
             (nexttoward)((double) xf, tl), nexttowardl((long double) xf, tl));
    xd = 1.0;
    tl = 2.0L;
    tg_check("SRQ_LIBM_TGMATH_001: nexttoward(double, long double)",
             nexttoward(xd, tl), (nexttoward)(xd, tl),
             nexttowardf((float) xd, tl), nexttowardl((long double) xd, tl));
    xl = 1.0L;
    tl = 2.0L;
    tg_check("SRQ_LIBM_TGMATH_001: nexttoward(long double, long double)",
             nexttoward(xl, tl), nexttowardl(xl, tl),
             nexttowardf((float) xl, tl), (nexttoward)((double) xl, tl));
    x32 = 1;
    tl = 2.0L;
    tg_check("SRQ_LIBM_TGMATH_001: nexttoward(int32_t, long double)",
             nexttoward(x32, tl), nexttowardf((float) x32, tl),
             (nexttoward)((double) x32, tl),
             nexttowardl((long double) x32, tl));
    x64 = 1;
    tl = 2.0L;
    tg_check("SRQ_LIBM_TGMATH_001: nexttoward(int64_t, long double)",
             nexttoward(x64, tl), (nexttoward)((double) x64, tl),
             nexttowardf((float) x64, tl), nexttowardl((long double) x64, tl));
}

/*
 * Checks the functions of two arguments, both of one type: atan2(),
 * copysign(), fdim(), fmax(), fmin() and fmod().
 */
static void tg_two(void)
{
    float xf;
    float yf;
    double xd;
    double yd;
    long double xl;
    long double yl;
    int32_t x32;
    int32_t y32;
    int64_t x64;
    int64_t y64;

    xf = 0.3f;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(float, float)", atan2(xf, yf),
             atan2f(xf, yf), (atan2)((double) xf, (double) yf),
             atan2l((long double) xf, (long double) yf));
    xd = 0.3;
    yd = 0.7;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(double, double)", atan2(xd, yd),
             (atan2)(xd, yd), atan2f((float) xd, (float) yd),
             atan2l((long double) xd, (long double) yd));
    xl = 0.3L;
    yl = 0.7L;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(long double, long double)",
             atan2(xl, yl), atan2l(xl, yl), atan2f((float) xl, (float) yl),
             (atan2)((double) xl, (double) yl));
    x32 = 1;
    y32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(int32_t, int32_t)", atan2(x32, y32),
             atan2f((float) x32, (float) y32),
             (atan2)((double) x32, (double) y32),
             atan2l((long double) x32, (long double) y32));
    x64 = 1;
    y64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(int64_t, int64_t)", atan2(x64, y64),
             (atan2)((double) x64, (double) y64),
             atan2f((float) x64, (float) y64),
             atan2l((long double) x64, (long double) y64));
    xf = 0.3f;
    yf = -1.0f;
    tg_check_same("SRQ_LIBM_TGMATH_001: copysign(float, float)",
                  copysign(xf, yf), copysignf(xf, yf));
    xd = 0.3;
    yd = -1.0;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(double, double)", copysign(xd, yd),
             (copysign)(xd, yd), copysignf((float) xd, (float) yd),
             copysignf((float) xd, (float) yd));
    xl = 0.3L;
    yl = -1.0L;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(long double, long double)",
             copysign(xl, yl), copysignl(xl, yl),
             copysignf((float) xl, (float) yl),
             (copysign)((double) xl, (double) yl));
    x32 = 16777217;
    y32 = -1;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(int32_t, int32_t)",
             copysign(x32, y32), copysignf((float) x32, (float) y32),
             (copysign)((double) x32, (double) y32),
             copysignl((long double) x32, (long double) y32));
    x64 = 9007199791611905;
    y64 = -1;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(int64_t, int64_t)",
             copysign(x64, y64), (copysign)((double) x64, (double) y64),
             copysignf((float) x64, (float) y64),
             copysignl((long double) x64, (long double) y64));
    xf = 1.0f;
    yf = 0.000000000931322574615478515625f;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(float, float)", fdim(xf, yf),
             fdimf(xf, yf), (fdim)((double) xf, (double) yf),
             fdiml((long double) xf, (long double) yf));
    xd = 1.0;
    yd = 0.000000000931322574615478515625;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(double, double)", fdim(xd, yd),
             (fdim)(xd, yd), fdimf((float) xd, (float) yd),
             fdimf((float) xd, (float) yd));
    xl = 1.0L;
    yl = 0.000000000000000000867361737988403547L;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(long double, long double)",
             fdim(xl, yl), fdiml(xl, yl), fdimf((float) xl, (float) yl),
             (fdim)((double) xl, (double) yl));
    x32 = 16777217;
    y32 = 1;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(int32_t, int32_t)", fdim(x32, y32),
             fdimf((float) x32, (float) y32),
             (fdim)((double) x32, (double) y32),
             fdiml((long double) x32, (long double) y32));
    x64 = 9007199791611905;
    y64 = 0;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(int64_t, int64_t)", fdim(x64, y64),
             (fdim)((double) x64, (double) y64),
             fdimf((float) x64, (float) y64),
             fdiml((long double) x64, (long double) y64));
    xf = 0.3f;
    yf = 0.1f;
    tg_check_same("SRQ_LIBM_TGMATH_001: fmax(float, float)", fmax(xf, yf),
                  fmaxf(xf, yf));
    xd = 0.3;
    yd = 0.1;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(double, double)", fmax(xd, yd),
             (fmax)(xd, yd), fmaxf((float) xd, (float) yd),
             fmaxf((float) xd, (float) yd));
    xl = 0.3L;
    yl = 0.1L;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(long double, long double)",
             fmax(xl, yl), fmaxl(xl, yl), fmaxf((float) xl, (float) yl),
             (fmax)((double) xl, (double) yl));
    x32 = 16777217;
    y32 = 1;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(int32_t, int32_t)", fmax(x32, y32),
             fmaxf((float) x32, (float) y32),
             (fmax)((double) x32, (double) y32),
             fmaxl((long double) x32, (long double) y32));
    x64 = 9007199791611905;
    y64 = 1;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(int64_t, int64_t)", fmax(x64, y64),
             (fmax)((double) x64, (double) y64),
             fmaxf((float) x64, (float) y64),
             fmaxl((long double) x64, (long double) y64));
    xf = 0.3f;
    yf = 0.7f;
    tg_check_same("SRQ_LIBM_TGMATH_001: fmin(float, float)", fmin(xf, yf),
                  fminf(xf, yf));
    xd = 0.3;
    yd = 0.7;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(double, double)", fmin(xd, yd),
             (fmin)(xd, yd), fminf((float) xd, (float) yd),
             fminf((float) xd, (float) yd));
    xl = 0.3L;
    yl = 0.7L;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(long double, long double)",
             fmin(xl, yl), fminl(xl, yl), fminf((float) xl, (float) yl),
             (fmin)((double) xl, (double) yl));
    x32 = 16777217;
    y32 = 33554435;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(int32_t, int32_t)", fmin(x32, y32),
             fminf((float) x32, (float) y32),
             (fmin)((double) x32, (double) y32),
             fminl((long double) x32, (long double) y32));
    x64 = 9007199791611905;
    y64 = 18014398509481984;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(int64_t, int64_t)", fmin(x64, y64),
             (fmin)((double) x64, (double) y64),
             fminf((float) x64, (float) y64),
             fminl((long double) x64, (long double) y64));
    xf = 0.3f;
    yf = 0.1f;
    tg_check_same("SRQ_LIBM_TGMATH_001: fmod(float, float)", fmod(xf, yf),
                  fmodf(xf, yf));
    xd = 0.3;
    yd = 0.1;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(double, double)", fmod(xd, yd),
             (fmod)(xd, yd), fmodf((float) xd, (float) yd),
             fmodf((float) xd, (float) yd));
    xl = 0.3L;
    yl = 0.1L;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(long double, long double)",
             fmod(xl, yl), fmodl(xl, yl), fmodf((float) xl, (float) yl),
             (fmod)((double) xl, (double) yl));
    x32 = 16777217;
    y32 = 10;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(int32_t, int32_t)", fmod(x32, y32),
             fmodf((float) x32, (float) y32),
             (fmod)((double) x32, (double) y32),
             fmodl((long double) x32, (long double) y32));
    x64 = 9007199791611905;
    y64 = 10;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(int64_t, int64_t)", fmod(x64, y64),
             (fmod)((double) x64, (double) y64),
             fmodf((float) x64, (float) y64),
             fmodl((long double) x64, (long double) y64));
}

/*
 * The same for hypot(), nextafter() and pow().
 */
static void tg_two_hypot(void)
{
    float xf;
    float yf;
    double xd;
    double yd;
    long double xl;
    long double yl;
    int32_t x32;
    int32_t y32;
    int64_t x64;
    int64_t y64;

    xf = 0.3f;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(float, float)", hypot(xf, yf),
             hypotf(xf, yf), (hypot)((double) xf, (double) yf),
             hypotl((long double) xf, (long double) yf));
    xd = 0.3;
    yd = 0.7;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(double, double)", hypot(xd, yd),
             (hypot)(xd, yd), hypotf((float) xd, (float) yd),
             hypotl((long double) xd, (long double) yd));
    xl = 0.3L;
    yl = 0.7L;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(long double, long double)",
             hypot(xl, yl), hypotl(xl, yl), hypotf((float) xl, (float) yl),
             (hypot)((double) xl, (double) yl));
    x32 = 1;
    y32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(int32_t, int32_t)", hypot(x32, y32),
             hypotf((float) x32, (float) y32),
             (hypot)((double) x32, (double) y32),
             hypotl((long double) x32, (long double) y32));
    x64 = 1;
    y64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(int64_t, int64_t)", hypot(x64, y64),
             (hypot)((double) x64, (double) y64),
             hypotf((float) x64, (float) y64),
             hypotl((long double) x64, (long double) y64));
    xf = 1.0f;
    yf = 2.0f;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(float, float)", nextafter(xf, yf),
             nextafterf(xf, yf), (nextafter)((double) xf, (double) yf),
             nextafterl((long double) xf, (long double) yf));
    xd = 1.0;
    yd = 2.0;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(double, double)",
             nextafter(xd, yd), (nextafter)(xd, yd),
             nextafterf((float) xd, (float) yd),
             nextafterl((long double) xd, (long double) yd));
    xl = 1.0L;
    yl = 2.0L;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(long double, long double)",
             nextafter(xl, yl), nextafterl(xl, yl),
             nextafterf((float) xl, (float) yl),
             (nextafter)((double) xl, (double) yl));
    x32 = 1;
    y32 = 2;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(int32_t, int32_t)",
             nextafter(x32, y32), nextafterf((float) x32, (float) y32),
             (nextafter)((double) x32, (double) y32),
             nextafterl((long double) x32, (long double) y32));
    x64 = 1;
    y64 = 2;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(int64_t, int64_t)",
             nextafter(x64, y64), (nextafter)((double) x64, (double) y64),
             nextafterf((float) x64, (float) y64),
             nextafterl((long double) x64, (long double) y64));
    xf = 0.3f;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: pow(float, float)", pow(xf, yf),
             powf(xf, yf), (pow)((double) xf, (double) yf),
             powl((long double) xf, (long double) yf));
    xd = 0.3;
    yd = 0.7;
    tg_check("SRQ_LIBM_TGMATH_001: pow(double, double)", pow(xd, yd),
             (pow)(xd, yd), powf((float) xd, (float) yd),
             powl((long double) xd, (long double) yd));
    xl = 0.3L;
    yl = 0.7L;
    tg_check("SRQ_LIBM_TGMATH_001: pow(long double, long double)", pow(xl, yl),
             powl(xl, yl), powf((float) xl, (float) yl),
             (pow)((double) xl, (double) yl));
    x32 = 3;
    y32 = 40;
    tg_check("SRQ_LIBM_TGMATH_001: pow(int32_t, int32_t)", pow(x32, y32),
             powf((float) x32, (float) y32), (pow)((double) x32, (double) y32),
             powl((long double) x32, (long double) y32));
    x64 = 3;
    y64 = 40;
    tg_check("SRQ_LIBM_TGMATH_001: pow(int64_t, int64_t)", pow(x64, y64),
             (pow)((double) x64, (double) y64), powf((float) x64, (float) y64),
             powl((long double) x64, (long double) y64));
}

/*
 * The same for remainder(), remquo() and fma().
 */
static void tg_two_remainder(void)
{
    float xf;
    float yf;
    float zf;
    double xd;
    double yd;
    double zd;
    long double xl;
    long double yl;
    long double zl;
    int32_t q0;
    int32_t q1;
    int32_t q2;
    int32_t q3;
    int32_t x32;
    int32_t y32;
    int32_t z32;
    int64_t x64;
    int64_t y64;
    int64_t z64;

    xf = 0.3f;
    yf = 0.1f;
    tg_check_same("SRQ_LIBM_TGMATH_001: remainder(float, float)",
                  remainder(xf, yf), remainderf(xf, yf));
    xd = 0.3;
    yd = 0.1;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(double, double)",
             remainder(xd, yd), (remainder)(xd, yd),
             remainderf((float) xd, (float) yd),
             remainderf((float) xd, (float) yd));
    xl = 0.3L;
    yl = 0.1L;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(long double, long double)",
             remainder(xl, yl), remainderl(xl, yl),
             remainderf((float) xl, (float) yl),
             (remainder)((double) xl, (double) yl));
    x32 = 16777217;
    y32 = 10;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(int32_t, int32_t)",
             remainder(x32, y32), remainderf((float) x32, (float) y32),
             (remainder)((double) x32, (double) y32),
             remainderl((long double) x32, (long double) y32));
    x64 = 9007199791611905;
    y64 = 10;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(int64_t, int64_t)",
             remainder(x64, y64), (remainder)((double) x64, (double) y64),
             remainderf((float) x64, (float) y64),
             remainderl((long double) x64, (long double) y64));
    xf = 0.3f;
    yf = 0.1f;
    tg_check_same("SRQ_LIBM_TGMATH_001: remquo(float, float, int *)",
                  remquo(xf, yf, &q0), remquof(xf, yf, &q1));
    xd = 0.3;
    yd = 0.1;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(double, double, int *)",
             remquo(xd, yd, &q0), (remquo)(xd, yd, &q2),
             remquof((float) xd, (float) yd, &q1),
             remquof((float) xd, (float) yd, &q1));
    xl = 0.3L;
    yl = 0.1L;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(long double, long double, int *)",
             remquo(xl, yl, &q0), remquol(xl, yl, &q3),
             remquof((float) xl, (float) yl, &q1),
             (remquo)((double) xl, (double) yl, &q2));
    x32 = 16777217;
    y32 = 10;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(int32_t, int32_t, int *)",
             remquo(x32, y32, &q0), remquof((float) x32, (float) y32, &q1),
             (remquo)((double) x32, (double) y32, &q2),
             remquol((long double) x32, (long double) y32, &q3));
    x64 = 9007199791611905;
    y64 = 10;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(int64_t, int64_t, int *)",
             remquo(x64, y64, &q0), (remquo)((double) x64, (double) y64, &q2),
             remquof((float) x64, (float) y64, &q1),
             remquol((long double) x64, (long double) y64, &q3));
    xf = 1.000244140625f;
    yf = 1.0001220703125f;
    zf = 0.0f;
    tg_check("SRQ_LIBM_TGMATH_001: fma(float, float, float)", fma(xf, yf, zf),
             fmaf(xf, yf, zf), (fma)((double) xf, (double) yf, (double) zf),
             fmal((long double) xf, (long double) yf, (long double) zf));
    xd = 1.000000000931322574615478515625;
    yd = 1.000000000931322574615478515625;
    zd = 0.0;
    tg_check("SRQ_LIBM_TGMATH_001: fma(double, double, double)",
             fma(xd, yd, zd), (fma)(xd, yd, zd),
             fmaf((float) xd, (float) yd, (float) zd),
             fmal((long double) xd, (long double) yd, (long double) zd));
    xl = 1.000000000000000000867361737988403547L;
    yl = 1.000000000000000000867361737988403547L;
    zl = 0.0L;
    tg_check("SRQ_LIBM_TGMATH_001: fma(long double, long double, long double)",
             fma(xl, yl, zl), fmal(xl, yl, zl),
             fmaf((float) xl, (float) yl, (float) zl),
             (fma)((double) xl, (double) yl, (double) zl));
    x32 = 4097;
    y32 = 4097;
    z32 = 0;
    tg_check("SRQ_LIBM_TGMATH_001: fma(int32_t, int32_t, int32_t)",
             fma(x32, y32, z32), fmaf((float) x32, (float) y32, (float) z32),
             (fma)((double) x32, (double) y32, (double) z32),
             fmal((long double) x32, (long double) y32, (long double) z32));
    x64 = 9007199791611905;
    y64 = 1;
    z64 = 0;
    tg_check("SRQ_LIBM_TGMATH_001: fma(int64_t, int64_t, int64_t)",
             fma(x64, y64, z64),
             (fma)((double) x64, (double) y64, (double) z64),
             fmaf((float) x64, (float) y64, (float) z64),
             fmal((long double) x64, (long double) y64, (long double) z64));
}

/*
 * Checks the functions of several arguments of different types, where the
 * largest chooses: atan2(), copysign() and fdim().
 */
static void tg_mixed(void)
{
    float xf;
    float yf;
    double xd;
    double yd;
    long double xl;
    long double yl;
    int32_t x32;
    int32_t y32;
    int64_t x64;
    int64_t y64;

    xf = 0.7f;
    yd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(float, double)", atan2(xf, yd),
             (atan2)((double) xf, yd), atan2f(xf, (float) yd),
             atan2l((long double) xf, (long double) yd));
    xd = 0.3;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(double, float)", atan2(xd, yf),
             (atan2)(xd, (double) yf), atan2f((float) xd, yf),
             atan2l((long double) xd, (long double) yf));
    xf = 0.7f;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(float, long double)", atan2(xf, yl),
             atan2l((long double) xf, yl), atan2f(xf, (float) yl),
             (atan2)((double) xf, (double) yl));
    xl = 0.3L;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(long double, float)", atan2(xl, yf),
             atan2l(xl, (long double) yf), atan2f((float) xl, yf),
             (atan2)((double) xl, (double) yf));
    xd = 0.7;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(double, long double)", atan2(xd, yl),
             atan2l((long double) xd, yl), atan2f((float) xd, (float) yl),
             (atan2)(xd, (double) yl));
    xl = 0.3L;
    yd = 0.7;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(long double, double)", atan2(xl, yd),
             atan2l(xl, (long double) yd), atan2f((float) xl, (float) yd),
             (atan2)((double) xl, yd));
    x32 = 16777217;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(int32_t, float)", atan2(x32, yf),
             atan2f((float) x32, yf), (atan2)((double) x32, (double) yf),
             atan2l((long double) x32, (long double) yf));
    xf = 0.7f;
    y32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(float, int32_t)", atan2(xf, y32),
             atan2f(xf, (float) y32), (atan2)((double) xf, (double) y32),
             atan2l((long double) xf, (long double) y32));
    xf = 0.7f;
    y64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(float, int64_t)", atan2(xf, y64),
             (atan2)((double) xf, (double) y64), atan2f(xf, (float) y64),
             atan2l((long double) xf, (long double) y64));
    x64 = 9007199791611905;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: atan2(int64_t, float)", atan2(x64, yf),
             (atan2)((double) x64, (double) yf), atan2f((float) x64, yf),
             atan2l((long double) x64, (long double) yf));
    xf = 0.3f;
    yd = 0.3;
    tg_check_same("SRQ_LIBM_TGMATH_001: copysign(float, double)",
                  copysign(xf, yd), (copysign)((double) xf, yd));
    xd = 0.3;
    yf = -1.0f;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(double, float)", copysign(xd, yf),
             (copysign)(xd, (double) yf), copysignf((float) xd, yf),
             copysignf((float) xd, yf));
    xf = 0.3f;
    yl = 0.3L;
    tg_check_same("SRQ_LIBM_TGMATH_001: copysign(float, long double)",
                  copysign(xf, yl), copysignl((long double) xf, yl));
    xl = 0.3L;
    yf = -1.0f;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(long double, float)",
             copysign(xl, yf), copysignl(xl, (long double) yf),
             copysignf((float) xl, yf), (copysign)((double) xl, (double) yf));
    xd = 0.3;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(double, long double)",
             copysign(xd, yl), copysignl((long double) xd, yl),
             copysignf((float) xd, (float) yl),
             copysignf((float) xd, (float) yl));
    xl = 0.3L;
    yd = -1.0;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(long double, double)",
             copysign(xl, yd), copysignl(xl, (long double) yd),
             copysignf((float) xl, (float) yd), (copysign)((double) xl, yd));
    x32 = 16777217;
    yf = -1.0f;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(int32_t, float)", copysign(x32, yf),
             copysignf((float) x32, yf), (copysign)((double) x32, (double) yf),
             copysignl((long double) x32, (long double) yf));
    xf = 0.3f;
    y32 = 16777217;
    tg_check_same("SRQ_LIBM_TGMATH_001: copysign(float, int32_t)",
                  copysign(xf, y32), copysignf(xf, (float) y32));
    xf = 0.3f;
    y64 = 9007199791611905;
    tg_check_same("SRQ_LIBM_TGMATH_001: copysign(float, int64_t)",
                  copysign(xf, y64), (copysign)((double) xf, (double) y64));
    x64 = 9007199791611905;
    yf = -1.0f;
    tg_check("SRQ_LIBM_TGMATH_001: copysign(int64_t, float)", copysign(x64, yf),
             (copysign)((double) x64, (double) yf), copysignf((float) x64, yf),
             copysignl((long double) x64, (long double) yf));
    xf = 1.0f;
    yd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(float, double)", fdim(xf, yd),
             (fdim)((double) xf, yd), fdimf(xf, (float) yd),
             fdiml((long double) xf, (long double) yd));
    xd = 0.3;
    yf = 0.000000000931322574615478515625f;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(double, float)", fdim(xd, yf),
             (fdim)(xd, (double) yf), fdimf((float) xd, yf),
             fdimf((float) xd, yf));
    xf = 1.0f;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(float, long double)", fdim(xf, yl),
             fdiml((long double) xf, yl), fdimf(xf, (float) yl),
             (fdim)((double) xf, (double) yl));
    xl = 0.3L;
    yf = 0.000000000931322574615478515625f;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(long double, float)", fdim(xl, yf),
             fdiml(xl, (long double) yf), fdimf((float) xl, yf),
             (fdim)((double) xl, (double) yf));
    xd = 1.0;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(double, long double)", fdim(xd, yl),
             fdiml((long double) xd, yl), fdimf((float) xd, (float) yl),
             (fdim)(xd, (double) yl));
    xl = 0.3L;
    yd = 0.000000000931322574615478515625;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(long double, double)", fdim(xl, yd),
             fdiml(xl, (long double) yd), fdimf((float) xl, (float) yd),
             (fdim)((double) xl, yd));
    x32 = 16777217;
    yf = 0.000000000931322574615478515625f;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(int32_t, float)", fdim(x32, yf),
             fdimf((float) x32, yf), (fdim)((double) x32, (double) yf),
             fdiml((long double) x32, (long double) yf));
    xf = 33554436.0f;
    y32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(float, int32_t)", fdim(xf, y32),
             fdimf(xf, (float) y32), (fdim)((double) xf, (double) y32),
             fdiml((long double) xf, (long double) y32));
    xf = 36028797018963968.0f;
    y64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(float, int64_t)", fdim(xf, y64),
             (fdim)((double) xf, (double) y64), fdimf(xf, (float) y64),
             fdiml((long double) xf, (long double) y64));
    x64 = 9007199791611905;
    yf = 0.000000000931322574615478515625f;
    tg_check("SRQ_LIBM_TGMATH_001: fdim(int64_t, float)", fdim(x64, yf),
             (fdim)((double) x64, (double) yf), fdimf((float) x64, yf),
             fdiml((long double) x64, (long double) yf));
}

/*
 * The same for fmax() and fmin().
 */
static void tg_mixed_fmax(void)
{
    float xf;
    float yf;
    double xd;
    double yd;
    long double xl;
    long double yl;
    int32_t x32;
    int32_t y32;
    int64_t x64;
    int64_t y64;

    xf = 0.1f;
    yd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(float, double)", fmax(xf, yd),
             (fmax)((double) xf, yd), fmaxf(xf, (float) yd),
             fmaxf(xf, (float) yd));
    xd = 0.3;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(double, float)", fmax(xd, yf),
             (fmax)(xd, (double) yf), fmaxf((float) xd, yf),
             fmaxf((float) xd, yf));
    xf = 0.1f;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(float, long double)", fmax(xf, yl),
             fmaxl((long double) xf, yl), fmaxf(xf, (float) yl),
             (fmax)((double) xf, (double) yl));
    xl = 0.3L;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(long double, float)", fmax(xl, yf),
             fmaxl(xl, (long double) yf), fmaxf((float) xl, yf),
             (fmax)((double) xl, (double) yf));
    xd = 0.1;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(double, long double)", fmax(xd, yl),
             fmaxl((long double) xd, yl), fmaxf((float) xd, (float) yl),
             (fmax)(xd, (double) yl));
    xl = 0.3L;
    yd = 0.1;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(long double, double)", fmax(xl, yd),
             fmaxl(xl, (long double) yd), fmaxf((float) xl, (float) yd),
             (fmax)((double) xl, yd));
    x32 = 16777217;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(int32_t, float)", fmax(x32, yf),
             fmaxf((float) x32, yf), (fmax)((double) x32, (double) yf),
             fmaxl((long double) x32, (long double) yf));
    xf = 0.1f;
    y32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(float, int32_t)", fmax(xf, y32),
             fmaxf(xf, (float) y32), (fmax)((double) xf, (double) y32),
             fmaxl((long double) xf, (long double) y32));
    xf = 0.1f;
    y64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(float, int64_t)", fmax(xf, y64),
             (fmax)((double) xf, (double) y64), fmaxf(xf, (float) y64),
             fmaxl((long double) xf, (long double) y64));
    x64 = 9007199791611905;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: fmax(int64_t, float)", fmax(x64, yf),
             (fmax)((double) x64, (double) yf), fmaxf((float) x64, yf),
             fmaxl((long double) x64, (long double) yf));
    xf = 1e30f;
    yd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(float, double)", fmin(xf, yd),
             (fmin)((double) xf, yd), fminf(xf, (float) yd),
             fminf(xf, (float) yd));
    xd = 0.3;
    yf = 1e30f;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(double, float)", fmin(xd, yf),
             (fmin)(xd, (double) yf), fminf((float) xd, yf),
             fminf((float) xd, yf));
    xf = 1e30f;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(float, long double)", fmin(xf, yl),
             fminl((long double) xf, yl), fminf(xf, (float) yl),
             (fmin)((double) xf, (double) yl));
    xl = 0.3L;
    yf = 1e30f;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(long double, float)", fmin(xl, yf),
             fminl(xl, (long double) yf), fminf((float) xl, yf),
             (fmin)((double) xl, (double) yf));
    xd = 1e30;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(double, long double)", fmin(xd, yl),
             fminl((long double) xd, yl), fminf((float) xd, (float) yl),
             (fmin)(xd, (double) yl));
    xl = 0.3L;
    yd = 1e30;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(long double, double)", fmin(xl, yd),
             fminl(xl, (long double) yd), fminf((float) xl, (float) yd),
             (fmin)((double) xl, yd));
    x32 = 16777217;
    yf = 1e30f;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(int32_t, float)", fmin(x32, yf),
             fminf((float) x32, yf), (fmin)((double) x32, (double) yf),
             fminl((long double) x32, (long double) yf));
    xf = 1e30f;
    y32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(float, int32_t)", fmin(xf, y32),
             fminf(xf, (float) y32), (fmin)((double) xf, (double) y32),
             fminl((long double) xf, (long double) y32));
    xf = 1e30f;
    y64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(float, int64_t)", fmin(xf, y64),
             (fmin)((double) xf, (double) y64), fminf(xf, (float) y64),
             fminl((long double) xf, (long double) y64));
    x64 = 9007199791611905;
    yf = 1e30f;
    tg_check("SRQ_LIBM_TGMATH_001: fmin(int64_t, float)", fmin(x64, yf),
             (fmin)((double) x64, (double) yf), fminf((float) x64, yf),
             fminl((long double) x64, (long double) yf));
}

/*
 * The same for fmod().
 */
static void tg_mixed_fmod(void)
{
    float xf;
    float yf;
    double xd;
    double yd;
    long double xl;
    long double yl;
    int32_t x32;
    int32_t y32;
    int64_t x64;
    int64_t y64;

    xf = 0.7f;
    yd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(float, double)", fmod(xf, yd),
             (fmod)((double) xf, yd), fmodf(xf, (float) yd),
             fmodf(xf, (float) yd));
    xd = 0.3;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(double, float)", fmod(xd, yf),
             (fmod)(xd, (double) yf), fmodf((float) xd, yf),
             fmodf((float) xd, yf));
    xf = 0.7f;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(float, long double)", fmod(xf, yl),
             fmodl((long double) xf, yl), fmodf(xf, (float) yl),
             (fmod)((double) xf, (double) yl));
    xl = 0.3L;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(long double, float)", fmod(xl, yf),
             fmodl(xl, (long double) yf), fmodf((float) xl, yf),
             (fmod)((double) xl, (double) yf));
    xd = 0.7;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(double, long double)", fmod(xd, yl),
             fmodl((long double) xd, yl), fmodf((float) xd, (float) yl),
             (fmod)(xd, (double) yl));
    xl = 0.3L;
    yd = 0.1;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(long double, double)", fmod(xl, yd),
             fmodl(xl, (long double) yd), fmodf((float) xl, (float) yd),
             (fmod)((double) xl, yd));
    x32 = 16777217;
    yf = 10.0f;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(int32_t, float)", fmod(x32, yf),
             fmodf((float) x32, yf), (fmod)((double) x32, (double) yf),
             fmodl((long double) x32, (long double) yf));
    xf = 33554436.0f;
    y32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(float, int32_t)", fmod(xf, y32),
             fmodf(xf, (float) y32), (fmod)((double) xf, (double) y32),
             fmodl((long double) xf, (long double) y32));
    xf = 36028797018963968.0f;
    y64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(float, int64_t)", fmod(xf, y64),
             (fmod)((double) xf, (double) y64), fmodf(xf, (float) y64),
             fmodl((long double) xf, (long double) y64));
    x64 = 9007199791611905;
    yf = 10.0f;
    tg_check("SRQ_LIBM_TGMATH_001: fmod(int64_t, float)", fmod(x64, yf),
             (fmod)((double) x64, (double) yf), fmodf((float) x64, yf),
             fmodl((long double) x64, (long double) yf));
}

/*
 * The same for hypot() and nextafter().
 */
static void tg_mixed_hypot(void)
{
    float xf;
    float yf;
    double xd;
    double yd;
    long double xl;
    long double yl;
    int32_t x32;
    int32_t y32;
    int64_t x64;
    int64_t y64;

    xf = 0.7f;
    yd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(float, double)", hypot(xf, yd),
             (hypot)((double) xf, yd), hypotf(xf, (float) yd),
             hypotl((long double) xf, (long double) yd));
    xd = 0.3;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(double, float)", hypot(xd, yf),
             (hypot)(xd, (double) yf), hypotf((float) xd, yf),
             hypotl((long double) xd, (long double) yf));
    xf = 0.7f;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(float, long double)", hypot(xf, yl),
             hypotl((long double) xf, yl), hypotf(xf, (float) yl),
             (hypot)((double) xf, (double) yl));
    xl = 0.3L;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(long double, float)", hypot(xl, yf),
             hypotl(xl, (long double) yf), hypotf((float) xl, yf),
             (hypot)((double) xl, (double) yf));
    xd = 0.7;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(double, long double)", hypot(xd, yl),
             hypotl((long double) xd, yl), hypotf((float) xd, (float) yl),
             (hypot)(xd, (double) yl));
    xl = 0.3L;
    yd = 0.7;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(long double, double)", hypot(xl, yd),
             hypotl(xl, (long double) yd), hypotf((float) xl, (float) yd),
             (hypot)((double) xl, yd));
    x32 = 16777217;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(int32_t, float)", hypot(x32, yf),
             hypotf((float) x32, yf), (hypot)((double) x32, (double) yf),
             hypotl((long double) x32, (long double) yf));
    xf = 0.7f;
    y32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(float, int32_t)", hypot(xf, y32),
             hypotf(xf, (float) y32), (hypot)((double) xf, (double) y32),
             hypotl((long double) xf, (long double) y32));
    xf = 0.7f;
    y64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(float, int64_t)", hypot(xf, y64),
             (hypot)((double) xf, (double) y64), hypotf(xf, (float) y64),
             hypotl((long double) xf, (long double) y64));
    x64 = 9007199791611905;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: hypot(int64_t, float)", hypot(x64, yf),
             (hypot)((double) x64, (double) yf), hypotf((float) x64, yf),
             hypotl((long double) x64, (long double) yf));
    xf = 1.0f;
    yd = 2.0;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(float, double)", nextafter(xf, yd),
             (nextafter)((double) xf, yd), nextafterf(xf, (float) yd),
             nextafterl((long double) xf, (long double) yd));
    xd = 1.0;
    yf = 2.0f;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(double, float)", nextafter(xd, yf),
             (nextafter)(xd, (double) yf), nextafterf((float) xd, yf),
             nextafterl((long double) xd, (long double) yf));
    xf = 1.0f;
    yl = 2.0L;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(float, long double)",
             nextafter(xf, yl), nextafterl((long double) xf, yl),
             nextafterf(xf, (float) yl), (nextafter)((double) xf, (double) yl));
    xl = 1.0L;
    yf = 2.0f;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(long double, float)",
             nextafter(xl, yf), nextafterl(xl, (long double) yf),
             nextafterf((float) xl, yf), (nextafter)((double) xl, (double) yf));
    xd = 1.0;
    yl = 2.0L;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(double, long double)",
             nextafter(xd, yl), nextafterl((long double) xd, yl),
             nextafterf((float) xd, (float) yl), (nextafter)(xd, (double) yl));
    xl = 1.0L;
    yd = 2.0;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(long double, double)",
             nextafter(xl, yd), nextafterl(xl, (long double) yd),
             nextafterf((float) xl, (float) yd), (nextafter)((double) xl, yd));
    x32 = 1;
    yf = 2.0f;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(int32_t, float)",
             nextafter(x32, yf), nextafterf((float) x32, yf),
             (nextafter)((double) x32, (double) yf),
             nextafterl((long double) x32, (long double) yf));
    xf = 1.0f;
    y32 = 2;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(float, int32_t)",
             nextafter(xf, y32), nextafterf(xf, (float) y32),
             (nextafter)((double) xf, (double) y32),
             nextafterl((long double) xf, (long double) y32));
    xf = 1.0f;
    y64 = 2;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(float, int64_t)",
             nextafter(xf, y64), (nextafter)((double) xf, (double) y64),
             nextafterf(xf, (float) y64),
             nextafterl((long double) xf, (long double) y64));
    x64 = 1;
    yf = 2.0f;
    tg_check("SRQ_LIBM_TGMATH_001: nextafter(int64_t, float)",
             nextafter(x64, yf), (nextafter)((double) x64, (double) yf),
             nextafterf((float) x64, yf),
             nextafterl((long double) x64, (long double) yf));
}

/*
 * The same for pow().
 */
static void tg_mixed_pow(void)
{
    float xf;
    float yf;
    double xd;
    double yd;
    long double xl;
    long double yl;
    int32_t x32;
    int32_t y32;
    int64_t x64;
    int64_t y64;

    xf = 0.7f;
    yd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: pow(float, double)", pow(xf, yd),
             (pow)((double) xf, yd), powf(xf, (float) yd),
             powl((long double) xf, (long double) yd));
    xd = 0.3;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: pow(double, float)", pow(xd, yf),
             (pow)(xd, (double) yf), powf((float) xd, yf),
             powl((long double) xd, (long double) yf));
    xf = 0.7f;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: pow(float, long double)", pow(xf, yl),
             powl((long double) xf, yl), powf(xf, (float) yl),
             (pow)((double) xf, (double) yl));
    xl = 0.3L;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: pow(long double, float)", pow(xl, yf),
             powl(xl, (long double) yf), powf((float) xl, yf),
             (pow)((double) xl, (double) yf));
    xd = 0.7;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: pow(double, long double)", pow(xd, yl),
             powl((long double) xd, yl), powf((float) xd, (float) yl),
             (pow)(xd, (double) yl));
    xl = 0.3L;
    yd = 0.7;
    tg_check("SRQ_LIBM_TGMATH_001: pow(long double, double)", pow(xl, yd),
             powl(xl, (long double) yd), powf((float) xl, (float) yd),
             (pow)((double) xl, yd));
    x32 = 3;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: pow(int32_t, float)", pow(x32, yf),
             powf((float) x32, yf), (pow)((double) x32, (double) yf),
             powl((long double) x32, (long double) yf));
    xf = 0.7f;
    y32 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: pow(float, int32_t)", pow(xf, y32),
             powf(xf, (float) y32), (pow)((double) xf, (double) y32),
             powl((long double) xf, (long double) y32));
    xf = 0.7f;
    y64 = 3;
    tg_check("SRQ_LIBM_TGMATH_001: pow(float, int64_t)", pow(xf, y64),
             (pow)((double) xf, (double) y64), powf(xf, (float) y64),
             powl((long double) xf, (long double) y64));
    x64 = 3;
    yf = 0.7f;
    tg_check("SRQ_LIBM_TGMATH_001: pow(int64_t, float)", pow(x64, yf),
             (pow)((double) x64, (double) yf), powf((float) x64, yf),
             powl((long double) x64, (long double) yf));
}

/*
 * The same for remainder().
 */
static void tg_mixed_remainder(void)
{
    float xf;
    float yf;
    double xd;
    double yd;
    long double xl;
    long double yl;
    int32_t x32;
    int32_t y32;
    int64_t x64;
    int64_t y64;

    xf = 0.7f;
    yd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(float, double)", remainder(xf, yd),
             (remainder)((double) xf, yd), remainderf(xf, (float) yd),
             remainderf(xf, (float) yd));
    xd = 0.3;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(double, float)", remainder(xd, yf),
             (remainder)(xd, (double) yf), remainderf((float) xd, yf),
             remainderf((float) xd, yf));
    xf = 0.7f;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(float, long double)",
             remainder(xf, yl), remainderl((long double) xf, yl),
             remainderf(xf, (float) yl), (remainder)((double) xf, (double) yl));
    xl = 0.3L;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(long double, float)",
             remainder(xl, yf), remainderl(xl, (long double) yf),
             remainderf((float) xl, yf), (remainder)((double) xl, (double) yf));
    xd = 0.7;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(double, long double)",
             remainder(xd, yl), remainderl((long double) xd, yl),
             remainderf((float) xd, (float) yl), (remainder)(xd, (double) yl));
    xl = 0.3L;
    yd = 0.1;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(long double, double)",
             remainder(xl, yd), remainderl(xl, (long double) yd),
             remainderf((float) xl, (float) yd), (remainder)((double) xl, yd));
    x32 = 16777217;
    yf = 10.0f;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(int32_t, float)",
             remainder(x32, yf), remainderf((float) x32, yf),
             (remainder)((double) x32, (double) yf),
             remainderl((long double) x32, (long double) yf));
    xf = 33554436.0f;
    y32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(float, int32_t)",
             remainder(xf, y32), remainderf(xf, (float) y32),
             (remainder)((double) xf, (double) y32),
             remainderl((long double) xf, (long double) y32));
    xf = 36028797018963968.0f;
    y64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(float, int64_t)",
             remainder(xf, y64), (remainder)((double) xf, (double) y64),
             remainderf(xf, (float) y64),
             remainderl((long double) xf, (long double) y64));
    x64 = 9007199791611905;
    yf = 10.0f;
    tg_check("SRQ_LIBM_TGMATH_001: remainder(int64_t, float)",
             remainder(x64, yf), (remainder)((double) x64, (double) yf),
             remainderf((float) x64, yf),
             remainderl((long double) x64, (long double) yf));
}

/*
 * The same for remquo() and fma().
 */
static void tg_mixed_remquo(void)
{
    float xf;
    float yf;
    float zf;
    double xd;
    double yd;
    double zd;
    long double xl;
    long double yl;
    long double zl;
    int32_t q0;
    int32_t q1;
    int32_t q2;
    int32_t q3;
    int32_t x32;
    int32_t y32;
    int64_t x64;
    int64_t y64;
    int64_t z64;

    xf = 0.7f;
    yd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(float, double, int *)",
             remquo(xf, yd, &q0), (remquo)((double) xf, yd, &q2),
             remquof(xf, (float) yd, &q1), remquof(xf, (float) yd, &q1));
    xd = 0.3;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(double, float, int *)",
             remquo(xd, yf, &q0), (remquo)(xd, (double) yf, &q2),
             remquof((float) xd, yf, &q1), remquof((float) xd, yf, &q1));
    xf = 0.7f;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(float, long double, int *)",
             remquo(xf, yl, &q0), remquol((long double) xf, yl, &q3),
             remquof(xf, (float) yl, &q1),
             (remquo)((double) xf, (double) yl, &q2));
    xl = 0.3L;
    yf = 0.1f;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(long double, float, int *)",
             remquo(xl, yf, &q0), remquol(xl, (long double) yf, &q3),
             remquof((float) xl, yf, &q1),
             (remquo)((double) xl, (double) yf, &q2));
    xd = 0.7;
    yl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(double, long double, int *)",
             remquo(xd, yl, &q0), remquol((long double) xd, yl, &q3),
             remquof((float) xd, (float) yl, &q1),
             (remquo)(xd, (double) yl, &q2));
    xl = 0.3L;
    yd = 0.1;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(long double, double, int *)",
             remquo(xl, yd, &q0), remquol(xl, (long double) yd, &q3),
             remquof((float) xl, (float) yd, &q1),
             (remquo)((double) xl, yd, &q2));
    x32 = 16777217;
    yf = 10.0f;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(int32_t, float, int *)",
             remquo(x32, yf, &q0), remquof((float) x32, yf, &q1),
             (remquo)((double) x32, (double) yf, &q2),
             remquol((long double) x32, (long double) yf, &q3));
    xf = 33554436.0f;
    y32 = 16777217;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(float, int32_t, int *)",
             remquo(xf, y32, &q0), remquof(xf, (float) y32, &q1),
             (remquo)((double) xf, (double) y32, &q2),
             remquol((long double) xf, (long double) y32, &q3));
    xf = 36028797018963968.0f;
    y64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(float, int64_t, int *)",
             remquo(xf, y64, &q0), (remquo)((double) xf, (double) y64, &q2),
             remquof(xf, (float) y64, &q1),
             remquol((long double) xf, (long double) y64, &q3));
    x64 = 9007199791611905;
    yf = 10.0f;
    tg_check("SRQ_LIBM_TGMATH_001: remquo(int64_t, float, int *)",
             remquo(x64, yf, &q0), (remquo)((double) x64, (double) yf, &q2),
             remquof((float) x64, yf, &q1),
             remquol((long double) x64, (long double) yf, &q3));
    xf = 1.0f;
    yf = 1.0f;
    zd = 0.3;
    tg_check("SRQ_LIBM_TGMATH_001: fma(float, float, double)", fma(xf, yf, zd),
             (fma)((double) xf, (double) yf, zd), fmaf(xf, yf, (float) zd),
             fmal((long double) xf, (long double) yf, (long double) zd));
    xf = 1.0f;
    yd = 0.3;
    zf = 0.0f;
    tg_check("SRQ_LIBM_TGMATH_001: fma(float, double, float)", fma(xf, yd, zf),
             (fma)((double) xf, yd, (double) zf), fmaf(xf, (float) yd, zf),
             fmaf(xf, (float) yd, zf));
    xd = 0.3;
    yf = 1.0f;
    zf = 0.0f;
    tg_check("SRQ_LIBM_TGMATH_001: fma(double, float, float)", fma(xd, yf, zf),
             (fma)(xd, (double) yf, (double) zf), fmaf((float) xd, yf, zf),
             fmaf((float) xd, yf, zf));
    xf = 1.0f;
    yf = 1.0f;
    zl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fma(float, float, long double)",
             fma(xf, yf, zl), fmal((long double) xf, (long double) yf, zl),
             fmaf(xf, yf, (float) zl),
             (fma)((double) xf, (double) yf, (double) zl));
    xf = 1.0f;
    yl = 0.3L;
    zf = 0.0f;
    tg_check("SRQ_LIBM_TGMATH_001: fma(float, long double, float)",
             fma(xf, yl, zf), fmal((long double) xf, yl, (long double) zf),
             fmaf(xf, (float) yl, zf),
             (fma)((double) xf, (double) yl, (double) zf));
    xl = 0.3L;
    yf = 1.0f;
    zf = 0.0f;
    tg_check("SRQ_LIBM_TGMATH_001: fma(long double, float, float)",
             fma(xl, yf, zf), fmal(xl, (long double) yf, (long double) zf),
             fmaf((float) xl, yf, zf),
             (fma)((double) xl, (double) yf, (double) zf));
    xd = 1.0;
    yd = 1.0;
    zl = 0.3L;
    tg_check("SRQ_LIBM_TGMATH_001: fma(double, double, long double)",
             fma(xd, yd, zl), fmal((long double) xd, (long double) yd, zl),
             fmaf((float) xd, (float) yd, (float) zl),
             (fma)(xd, yd, (double) zl));
    xl = 0.3L;
    yd = 1.0;
    zd = 0.0;
    tg_check("SRQ_LIBM_TGMATH_001: fma(long double, double, double)",
             fma(xl, yd, zd), fmal(xl, (long double) yd, (long double) zd),
             fmaf((float) xl, (float) yd, (float) zd),
             (fma)((double) xl, yd, zd));
    x32 = 16777217;
    y32 = 1;
    zf = 0.0f;
    tg_check("SRQ_LIBM_TGMATH_001: fma(int32_t, int32_t, float)",
             fma(x32, y32, zf), fmaf((float) x32, (float) y32, zf),
             (fma)((double) x32, (double) y32, (double) zf),
             fmal((long double) x32, (long double) y32, (long double) zf));
    xf = 1.0f;
    yf = 1.0f;
    z64 = 9007199791611905;
    tg_check("SRQ_LIBM_TGMATH_001: fma(float, float, int64_t)",
             fma(xf, yf, z64), (fma)((double) xf, (double) yf, (double) z64),
             fmaf(xf, yf, (float) z64),
             fmal((long double) xf, (long double) yf, (long double) z64));
}

/*
 * Checks that the value of each macro whose function returns a floating type
 * is a long double, at float arguments.
 */
static void tg_types(void)
{
    float xf;
    float yf;
    float zf;
    long double tl;
    int32_t ei;
    int32_t q0;
    int32_t q1;
    int64_t en;

    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: acos(float) + 2^-60",
                  acos(xf) + TG_PROBE, acosf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: asin(float) + 2^-60",
                  asin(xf) + TG_PROBE, asinf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: atan(float) + 2^-60",
                  atan(xf) + TG_PROBE, atanf(xf));
    xf = 1.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: acosh(float) + 2^-60",
                  acosh(xf) + TG_PROBE, acoshf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: asinh(float) + 2^-60",
                  asinh(xf) + TG_PROBE, asinhf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: atanh(float) + 2^-60",
                  atanh(xf) + TG_PROBE, atanhf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: cos(float) + 2^-60", cos(xf) + TG_PROBE,
                  cosf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: sin(float) + 2^-60", sin(xf) + TG_PROBE,
                  sinf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: tan(float) + 2^-60", tan(xf) + TG_PROBE,
                  tanf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: cosh(float) + 2^-60",
                  cosh(xf) + TG_PROBE, coshf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: sinh(float) + 2^-60",
                  sinh(xf) + TG_PROBE, sinhf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: tanh(float) + 2^-60",
                  tanh(xf) + TG_PROBE, tanhf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: exp(float) + 2^-60", exp(xf) + TG_PROBE,
                  expf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: log(float) + 2^-60", log(xf) + TG_PROBE,
                  logf(xf));
    xf = 0.3f;
    yf = 0.7f;
    tg_check_long("SRQ_LIBM_TGMATH_002: pow(float, float) + 2^-60",
                  pow(xf, yf) + TG_PROBE, powf(xf, yf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: sqrt(float) + 2^-60",
                  sqrt(xf) + TG_PROBE, sqrtf(xf));
    xf = -0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: fabs(float) + 2^-60",
                  fabs(xf) + TG_PROBE, fabsf(xf));
    xf = 0.3f;
    yf = 0.7f;
    tg_check_long("SRQ_LIBM_TGMATH_002: atan2(float, float) + 2^-60",
                  atan2(xf, yf) + TG_PROBE, atan2f(xf, yf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: cbrt(float) + 2^-60",
                  cbrt(xf) + TG_PROBE, cbrtf(xf));
    xf = 1.5f;
    tg_check_long("SRQ_LIBM_TGMATH_002: ceil(float) + 2^-60",
                  ceil(xf) + TG_PROBE, ceilf(xf));
    xf = 0.3f;
    yf = -1.0f;
    tg_check_long("SRQ_LIBM_TGMATH_002: copysign(float, float) + 2^-60",
                  copysign(xf, yf) + TG_PROBE, copysignf(xf, yf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: erf(float) + 2^-60", erf(xf) + TG_PROBE,
                  erff(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: erfc(float) + 2^-60",
                  erfc(xf) + TG_PROBE, erfcf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: exp2(float) + 2^-60",
                  exp2(xf) + TG_PROBE, exp2f(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: expm1(float) + 2^-60",
                  expm1(xf) + TG_PROBE, expm1f(xf));
    xf = 1.0f;
    yf = 0.000000000931322574615478515625f;
    tg_check_long("SRQ_LIBM_TGMATH_002: fdim(float, float) + 2^-60",
                  fdim(xf, yf) + TG_PROBE, fdimf(xf, yf));
    xf = 1.5f;
    tg_check_long("SRQ_LIBM_TGMATH_002: floor(float) + 2^-60",
                  floor(xf) + TG_PROBE, floorf(xf));
    xf = 1.000244140625f;
    yf = 1.0001220703125f;
    zf = 0.0f;
    tg_check_long("SRQ_LIBM_TGMATH_002: fma(float, float, float) + 2^-60",
                  fma(xf, yf, zf) + TG_PROBE, fmaf(xf, yf, zf));
    xf = 0.3f;
    yf = 0.1f;
    tg_check_long("SRQ_LIBM_TGMATH_002: fmax(float, float) + 2^-60",
                  fmax(xf, yf) + TG_PROBE, fmaxf(xf, yf));
    xf = 0.3f;
    yf = 0.7f;
    tg_check_long("SRQ_LIBM_TGMATH_002: fmin(float, float) + 2^-60",
                  fmin(xf, yf) + TG_PROBE, fminf(xf, yf));
    xf = 0.3f;
    yf = 0.1f;
    tg_check_long("SRQ_LIBM_TGMATH_002: fmod(float, float) + 2^-60",
                  fmod(xf, yf) + TG_PROBE, fmodf(xf, yf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: frexp(float, int *) + 2^-60",
                  frexp(xf, &q0) + TG_PROBE, frexpf(xf, &q1));
    xf = 0.3f;
    yf = 0.7f;
    tg_check_long("SRQ_LIBM_TGMATH_002: hypot(float, float) + 2^-60",
                  hypot(xf, yf) + TG_PROBE, hypotf(xf, yf));
    xf = 0.3f;
    ei = 1;
    tg_check_long("SRQ_LIBM_TGMATH_002: ldexp(float, int) + 2^-60",
                  ldexp(xf, ei) + TG_PROBE, ldexpf(xf, ei));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: lgamma(float) + 2^-60",
                  lgamma(xf) + TG_PROBE, lgammaf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: log10(float) + 2^-60",
                  log10(xf) + TG_PROBE, log10f(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: log1p(float) + 2^-60",
                  log1p(xf) + TG_PROBE, log1pf(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: log2(float) + 2^-60",
                  log2(xf) + TG_PROBE, log2f(xf));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: logb(float) + 2^-60",
                  logb(xf) + TG_PROBE, logbf(xf));
    xf = 1.5f;
    tg_check_long("SRQ_LIBM_TGMATH_002: nearbyint(float) + 2^-60",
                  nearbyint(xf) + TG_PROBE, nearbyintf(xf));
    xf = 1.0f;
    yf = 2.0f;
    tg_check_long("SRQ_LIBM_TGMATH_002: nextafter(float, float) + 2^-60",
                  nextafter(xf, yf) + TG_PROBE, nextafterf(xf, yf));
    xf = 1.0f;
    tl = 2.0L;
    tg_check_long("SRQ_LIBM_TGMATH_002: nexttoward(float, long double) + 2^-60",
                  nexttoward(xf, tl) + TG_PROBE, nexttowardf(xf, tl));
    xf = 0.3f;
    yf = 0.1f;
    tg_check_long("SRQ_LIBM_TGMATH_002: remainder(float, float) + 2^-60",
                  remainder(xf, yf) + TG_PROBE, remainderf(xf, yf));
    xf = 0.3f;
    yf = 0.1f;
    tg_check_long("SRQ_LIBM_TGMATH_002: remquo(float, float, int *) + 2^-60",
                  remquo(xf, yf, &q0) + TG_PROBE, remquof(xf, yf, &q1));
    xf = 1.5f;
    tg_check_long("SRQ_LIBM_TGMATH_002: rint(float) + 2^-60",
                  rint(xf) + TG_PROBE, rintf(xf));
    xf = 1.5f;
    tg_check_long("SRQ_LIBM_TGMATH_002: round(float) + 2^-60",
                  round(xf) + TG_PROBE, roundf(xf));
    xf = 0.3f;
    en = 1;
    tg_check_long("SRQ_LIBM_TGMATH_002: scalbln(float, long) + 2^-60",
                  scalbln(xf, en) + TG_PROBE, scalblnf(xf, en));
    xf = 0.3f;
    ei = 1;
    tg_check_long("SRQ_LIBM_TGMATH_002: scalbn(float, int) + 2^-60",
                  scalbn(xf, ei) + TG_PROBE, scalbnf(xf, ei));
    xf = 0.3f;
    tg_check_long("SRQ_LIBM_TGMATH_002: tgamma(float) + 2^-60",
                  tgamma(xf) + TG_PROBE, tgammaf(xf));
    xf = 1.5f;
    tg_check_long("SRQ_LIBM_TGMATH_002: trunc(float) + 2^-60",
                  trunc(xf) + TG_PROBE, truncf(xf));
}

/*
 * Runs the checks of <tgmath.h> (see tgmath_test.h) and returns the number
 * of checks that failed.
 */
int32_t tgmath_test(void)
{
    tg_one();
    tg_one_atanh();
    tg_one_sinh();
    tg_one_cbrt();
    tg_one_lgamma();
    tg_exact();
    tg_exact_round();
    tg_exact_ilogb();
    tg_exact_llround();
    tg_exponent();
    tg_two();
    tg_two_hypot();
    tg_two_remainder();
    tg_mixed();
    tg_mixed_fmax();
    tg_mixed_fmod();
    tg_mixed_hypot();
    tg_mixed_pow();
    tg_mixed_remainder();
    tg_mixed_remquo();
    tg_types();
    return tg_fails;
}
