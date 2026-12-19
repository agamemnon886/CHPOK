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
 * Modified by Kirill Brazhnikov, 2026-12-17: the references of exp(),
 * expm1(), log(), log10(), log1p() and log2(), and of cbrt(), hypot(),
 * pow() and sqrt(); the two arguments of a function of two are y and x.
 *
 * Modified by Kirill Brazhnikov, 2026-12-18: the references of erf(),
 * erfc() and lgamma(), and of lgamma() at negative arguments, and those of
 * the Bessel functions with the bounds of their HLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: the references of exp2() and
 * tgamma(), and of tgamma() at negative arguments.
 */

/*
 * The reference values of the libm test, which tests/libm/gen_refs.py
 * writes into refs.c with mpmath: for each function, REF_COUNT arguments
 * and the exact result, each as the bits of its number.
 */

#ifndef REFS_H
#define REFS_H

#include <stdint.h>

/* The number of arguments of each function. */
#define REF_COUNT 40
/* The number of arguments of the Bessel functions in ref_bessel[]. */
#define REF_BESSEL_COUNT 320
/* The number of constants of ref_constants[]. */
#define REF_CONSTANTS 4
/* The places of pi, pi/2, pi/4 and 3*pi/4 in ref_constants[]. */
#define REF_PI 0
#define REF_PI_2 1
#define REF_PI_4 2
#define REF_PI3_4 3

/*
 * An argument of a double function and its result: y (the only argument
 * of a function of one argument, the first one of atan2()), x (0, or the
 * second argument of atan2()), and the exact result as hi, rounded to a
 * double, plus lo, the rest rounded to a double.
 */
typedef struct {
    uint64_t y;
    uint64_t x;
    uint64_t hi;
    uint64_t lo;
} ref_double_t;

/*
 * An argument of a float function and its result: y and x as in
 * ref_double_t, and the exact result rounded to a double.
 */
typedef struct {
    uint32_t y;
    uint32_t x;
    uint64_t exact;
} ref_float_t;

/*
 * An argument of a Bessel function: the function (its place in the table
 * of the test: j0, j1, jn, y0, y1, yn), the order n (that of the name for
 * the first four), the HLR that it checks and its bound in ulp, the
 * argument x, the quantity whose ulp is the unit of the bound (the
 * magnitude of the exact value, or the larger of it and sqrt(2/(pi*|x|))),
 * and the exact result as hi plus lo, as in ref_double_t.
 */
typedef struct {
    int32_t fn;
    int32_t n;
    int32_t hlr;
    int32_t bound;
    uint64_t x;
    uint64_t scale;
    uint64_t hi;
    uint64_t lo;
} ref_bessel_t;

/* A constant rounded to a double (d) and to a float (f). */
typedef struct {
    uint64_t d;
    uint32_t f;
} ref_constant_t;

extern const ref_double_t ref_sin[REF_COUNT];
extern const ref_float_t ref_sinf[REF_COUNT];
extern const ref_double_t ref_cos[REF_COUNT];
extern const ref_float_t ref_cosf[REF_COUNT];
extern const ref_double_t ref_tan[REF_COUNT];
extern const ref_float_t ref_tanf[REF_COUNT];
extern const ref_double_t ref_asin[REF_COUNT];
extern const ref_float_t ref_asinf[REF_COUNT];
extern const ref_double_t ref_acos[REF_COUNT];
extern const ref_float_t ref_acosf[REF_COUNT];
extern const ref_double_t ref_atan[REF_COUNT];
extern const ref_float_t ref_atanf[REF_COUNT];
extern const ref_double_t ref_atan2[REF_COUNT];
extern const ref_float_t ref_atan2f[REF_COUNT];
extern const ref_double_t ref_sinh[REF_COUNT];
extern const ref_float_t ref_sinhf[REF_COUNT];
extern const ref_double_t ref_cosh[REF_COUNT];
extern const ref_float_t ref_coshf[REF_COUNT];
extern const ref_double_t ref_tanh[REF_COUNT];
extern const ref_float_t ref_tanhf[REF_COUNT];
extern const ref_double_t ref_asinh[REF_COUNT];
extern const ref_float_t ref_asinhf[REF_COUNT];
extern const ref_double_t ref_acosh[REF_COUNT];
extern const ref_float_t ref_acoshf[REF_COUNT];
extern const ref_double_t ref_atanh[REF_COUNT];
extern const ref_float_t ref_atanhf[REF_COUNT];
extern const ref_double_t ref_exp[REF_COUNT];
extern const ref_float_t ref_expf[REF_COUNT];
extern const ref_double_t ref_expm1[REF_COUNT];
extern const ref_float_t ref_expm1f[REF_COUNT];
extern const ref_double_t ref_log[REF_COUNT];
extern const ref_float_t ref_logf[REF_COUNT];
extern const ref_double_t ref_log10[REF_COUNT];
extern const ref_float_t ref_log10f[REF_COUNT];
extern const ref_double_t ref_log1p[REF_COUNT];
extern const ref_float_t ref_log1pf[REF_COUNT];
extern const ref_double_t ref_log2[REF_COUNT];
extern const ref_float_t ref_log2f[REF_COUNT];
extern const ref_double_t ref_cbrt[REF_COUNT];
extern const ref_float_t ref_cbrtf[REF_COUNT];
extern const ref_double_t ref_hypot[REF_COUNT];
extern const ref_float_t ref_hypotf[REF_COUNT];
extern const ref_double_t ref_pow[REF_COUNT];
extern const ref_float_t ref_powf[REF_COUNT];
extern const ref_double_t ref_sqrt[REF_COUNT];
extern const ref_float_t ref_sqrtf[REF_COUNT];
extern const ref_double_t ref_erf[REF_COUNT];
extern const ref_float_t ref_erff[REF_COUNT];
extern const ref_double_t ref_erfc[REF_COUNT];
extern const ref_float_t ref_erfcf[REF_COUNT];
extern const ref_double_t ref_lgamma[REF_COUNT];
extern const ref_float_t ref_lgammaf[REF_COUNT];
/*
 * Negative arguments of lgamma() (y), with the largest of 1, the magnitude
 * of the result and the magnitude of lgamma() of -y, rounded to a double
 * (x): the bound of the error of its HLR for a negative argument.
 */
extern const ref_double_t ref_lgamma_neg[REF_COUNT];
/* The arguments of the Bessel functions, grouped by function and HLR. */
extern const ref_bessel_t ref_bessel[REF_BESSEL_COUNT];
extern const ref_double_t ref_exp2[REF_COUNT];
extern const ref_float_t ref_exp2f[REF_COUNT];
extern const ref_double_t ref_tgamma[REF_COUNT];
extern const ref_float_t ref_tgammaf[REF_COUNT];
/* Negative arguments of tgamma(), for its HLR at a negative argument. */
extern const ref_double_t ref_tgamma_neg[REF_COUNT];
extern const ref_constant_t ref_constants[REF_CONSTANTS];

#endif
