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
 * Modified by Kirill Brazhnikov, 2026-12-24: the conversions to integers call
 * the functions of the library directly: some of the numbers don't fit in the
 * type, and the conversion operator of C is then undefined (the checks of clang
 * with SANITIZE=1 stopped there); if and else instead of the conditional
 * operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the comments name the files by
 * their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * Checks of the arithmetic of long double on arm64 for the libm test
 * (partition P1): the operators +, -, * and /, for which the compiler calls
 * __addtf3(), __subtf3(), __multf3() and __divtf3() of libm
 * (jetos/libs/libm/arm64/softfloat/f128.c), at the operands of
 * tf_refs.c. Each check compares every bit of the result, the exceptions raised
 * and the rounding direction left behind with the references, and names the HLR
 * of the function that the case verifies. Then the operators ==, !=, <, <=, >
 * and >= and the macro isunordered(), for which the compiler calls __eqtf2(),
 * __netf2(), __lttf2(), __letf2(), __gttf2(), __getf2() and __unordtf2()
 * (jetos/libs/libm/arm64/tf.c), at the pairs of operands of tf_refs.c: each
 * check compares the answer and the exceptions raised. Last, the conversions
 * from and to float, double and the signed and unsigned integers of 32 and 64
 * bits, for which the compiler calls __extendsftf2() ... __floatunditf()
 * (jetos/libs/libm/arm64/softfloat/conv.c), at the operands of tf_refs.c, with
 * the same comparisons as the operators. The conversions to the integers call
 * the functions directly, as some of the numbers don't fit in the type: C
 * leaves the conversion operator undefined then.
 *
 * MISRA C:2025 Rule 21.12 deviation (this file): the test sets the rounding
 * direction and reads the exception flags with libm's <fenv.h>.
 *
 * MISRA C:2025 Rule 19.2 deviation (this file): the test gives and reads the
 * bits of the numbers through a union; memcpy() between the two types would
 * violate Rule 21.15.
 */

#include <fenv.h>
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "tf_refs.h"
#include "tf_test.h"

#if LDBL_MANT_DIG == TF_MANT_DIG
/*
 * MISRA C:2025 Rule 8.5 and Rule 21.2 deviation: these functions of the
 * library, whose reserved names the compiler gives, have no header for the
 * partitions: only the code that the compiler makes calls them.
 */
int32_t __fixtfsi(long double a);
int64_t __fixtfdi(long double a);
uint32_t __fixunstfsi(long double a);
uint64_t __fixunstfdi(long double a);


/* A long double and its bits, the lower 64 first in memory. */
typedef union {
    long double number;
    uint64_t words[2];
} tf_number_t;

/* A float and its bits, a double and its bits. */
typedef union {
    float number;
    uint32_t bits;
} tf_float_t;

typedef union {
    double number;
    uint64_t bits;
} tf_double_t;

/* Returns the long double whose bits are bits. */
static long double tf_number(const tf_bits_t *bits)
{
    tf_number_t u;

    u.words[0] = bits->lo;
    u.words[1] = bits->hi;
    return u.number;
}

/* Tells whether the bits of number are bits. */
static bool tf_same(long double number, const tf_bits_t *bits)
{
    tf_number_t u;

    u.number = number;
    return (u.words[0] == bits->lo) && (u.words[1] == bits->hi);
}

/* Returns the result of the operation op on a and b. */
static long double tf_compute(int32_t op, long double a, long double b)
{
    long double result;

    switch (op) {
    case TF_ADD:
        result = a + b;
        break;
    case TF_SUB:
        result = a - b;
        break;
    case TF_MUL:
        result = a * b;
        break;
    default:
        result = a / b;
        break;
    }
    return result;
}

/* The result of a check, as it is printed. */
static const char *verdict(bool ok)
{
    if (ok) {
        return "PASS";
    } else {
        return "FAIL";
    }
}

/* Checks the case c, the number index of tf_cases[]: true if it passes. */
static bool tf_check(const tf_case_t *c, uint32_t index)
{
    /* The functions, in the names of their HLRs, by operation. */
    static const char *const names[] = {
        "ADDTF3", "SUBTF3", "MULTF3", "DIVTF3"
    };
    const long double a = tf_number(&c->a);
    const long double b = tf_number(&c->b);
    long double result;
    int32_t raised;
    int32_t direction;
    bool ok;

    (void) fesetround(c->direction);
    (void) feclearexcept(FE_ALL_EXCEPT);
    result = tf_compute(c->op, a, b);
    raised = fetestexcept(FE_ALL_EXCEPT);
    direction = fegetround();
    (void) fesetround(FE_TONEAREST);
    (void) feclearexcept(FE_ALL_EXCEPT);

    ok = tf_same(result, &c->result) && (raised == c->exceptions) &&
        (direction == c->direction);
    (void) printf("TEST HLRQ_LIBM_F128___%s_%02d: case %u: %s\n",
                  names[c->op], (int) c->hlr, (unsigned int) index,
                  verdict(ok));
    return ok;
}

/*
 * What a comparison gives for each relation of its operands: the answer, the
 * exceptions, and the number of the HLR of its function that this verifies.
 */
typedef struct {
    const char *name;
    int32_t answers[TF_RELATIONS];
    int32_t exceptions[TF_RELATIONS];
    int32_t hlrs[TF_RELATIONS];
} tf_comparison_t;

/* Returns the answer of the comparison number op of a and b: 1 or 0. */
static int32_t tf_compare(uint32_t op, long double a, long double b)
{
    bool answer;

    switch (op) {
    case TF_EQ:
        answer = (a == b);
        break;
    case TF_NE:
        answer = (a != b);
        break;
    case TF_LT:
        answer = (a < b);
        break;
    case TF_LE:
        answer = (a <= b);
        break;
    case TF_GT:
        answer = (a > b);
        break;
    case TF_GE:
        answer = (a >= b);
        break;
    default:
        answer = (isunordered(a, b) != 0);
        break;
    }
    if (answer) {
        return 1;
    } else {
        return 0;
    }
}

/*
 * Checks every comparison of the pair p, the number index of tf_pairs[], and
 * returns the number of checks that failed.
 */
static int32_t tf_check_pair(const tf_pair_t *p, uint32_t index)
{
    /* The comparisons, by number. */
    static const tf_comparison_t comparisons[TF_COMPARISONS] = {
        { "EQTF2", { 0, 1, 0, 0, 0 }, { 0, 0, 0, 0, FE_INVALID },
          { 2, 1, 2, 3, 4 } },
        { "NETF2", { 1, 0, 1, 1, 1 }, { 0, 0, 0, 0, FE_INVALID },
          { 2, 1, 2, 3, 4 } },
        { "LTTF2", { 1, 0, 0, 0, 0 }, { 0, 0, 0, FE_INVALID, FE_INVALID },
          { 1, 2, 2, 3, 3 } },
        { "LETF2", { 1, 1, 0, 0, 0 }, { 0, 0, 0, FE_INVALID, FE_INVALID },
          { 1, 1, 2, 3, 3 } },
        { "GTTF2", { 0, 0, 1, 0, 0 }, { 0, 0, 0, FE_INVALID, FE_INVALID },
          { 2, 2, 1, 3, 3 } },
        { "GETF2", { 0, 1, 1, 0, 0 }, { 0, 0, 0, FE_INVALID, FE_INVALID },
          { 2, 1, 1, 3, 3 } },
        { "UNORDTF2", { 0, 0, 0, 1, 1 }, { 0, 0, 0, 0, FE_INVALID },
          { 1, 1, 1, 2, 3 } }
    };
    const long double a = tf_number(&p->a);
    const long double b = tf_number(&p->b);
    int32_t failures = 0;
    uint32_t op;

    for (op = 0U; op < TF_COMPARISONS; op++) {
        const tf_comparison_t *const c = &comparisons[op];
        int32_t answer;
        int32_t raised;
        bool ok;

        (void) feclearexcept(FE_ALL_EXCEPT);
        answer = tf_compare(op, a, b);
        raised = fetestexcept(FE_ALL_EXCEPT);
        (void) feclearexcept(FE_ALL_EXCEPT);

        ok = (answer == c->answers[p->relation]) &&
            (raised == c->exceptions[p->relation]);
        (void) printf("TEST HLRQ_LIBM_TF___%s_%02d: pair %u: %s\n", c->name,
                      (int) c->hlrs[p->relation], (unsigned int) index,
                      verdict(ok));
        if (!ok) {
            failures++;
        }
    }
    return failures;
}

/* Returns the bits of number. */
static tf_bits_t tf_bits(long double number)
{
    tf_number_t u;
    tf_bits_t bits;

    u.number = number;
    bits.hi = u.words[1];
    bits.lo = u.words[0];
    return bits;
}

/*
 * Returns the bits of the result of the conversion op from long double of the
 * number whose bits are a: the upper 64 are 0.
 */
static tf_bits_t tf_convert_from(int32_t op, const tf_bits_t *a)
{
    const long double number = tf_number(a);
    tf_bits_t result = { 0U, 0U };
    tf_float_t f;
    tf_double_t d;

    switch (op) {
    case TF_TRUNCSF:
        f.number = (float) number;
        result.lo = f.bits;
        break;
    case TF_TRUNCDF:
        d.number = (double) number;
        result.lo = d.bits;
        break;
    case TF_FIXSI:
        result.lo = (uint32_t) __fixtfsi(number);
        break;
    case TF_FIXDI:
        result.lo = (uint64_t) __fixtfdi(number);
        break;
    case TF_FIXUNSSI:
        result.lo = __fixunstfsi(number);
        break;
    default:
        result.lo = __fixunstfdi(number);
        break;
    }
    return result;
}

/*
 * Returns the bits of the result of the conversion op to long double of the
 * number whose bits are the lower ones of a.
 */
static tf_bits_t tf_convert_to(int32_t op, const tf_bits_t *a)
{
    long double result;
    tf_float_t f;
    tf_double_t d;

    switch (op) {
    case TF_EXTENDSF:
        f.bits = (uint32_t) a->lo;
        result = (long double) f.number;
        break;
    case TF_EXTENDDF:
        d.bits = a->lo;
        result = (long double) d.number;
        break;
    case TF_FLOATSI:
        result = (long double) (int32_t) (uint32_t) a->lo;
        break;
    case TF_FLOATDI:
        result = (long double) (int64_t) a->lo;
        break;
    case TF_FLOATUNSSI:
        result = (long double) (uint32_t) a->lo;
        break;
    default:
        result = (long double) a->lo;
        break;
    }
    return tf_bits(result);
}

/* Checks the conversion c, the number index of tf_conversions[]. */
static bool tf_check_conversion(const tf_conversion_t *c, uint32_t index)
{
    /* The functions, in the names of their HLRs, by conversion. */
    static const char *const names[] = {
        "EXTENDSFTF2", "EXTENDDFTF2", "TRUNCTFSF2", "TRUNCTFDF2",
        "FIXTFSI", "FIXTFDI", "FIXUNSTFSI", "FIXUNSTFDI",
        "FLOATSITF", "FLOATDITF", "FLOATUNSITF", "FLOATUNDITF"
    };
    const bool from = (c->op >= TF_TRUNCSF) && (c->op <= TF_FIXUNSDI);
    tf_bits_t result;
    int32_t raised;
    int32_t direction;
    bool ok;

    (void) fesetround(c->direction);
    (void) feclearexcept(FE_ALL_EXCEPT);
    if (from) {
        result = tf_convert_from(c->op, &c->a);
    } else {
        result = tf_convert_to(c->op, &c->a);
    }
    raised = fetestexcept(FE_ALL_EXCEPT);
    direction = fegetround();
    (void) fesetround(FE_TONEAREST);
    (void) feclearexcept(FE_ALL_EXCEPT);

    ok = (result.hi == c->result.hi) && (result.lo == c->result.lo) &&
        (raised == c->exceptions) && (direction == c->direction);
    (void) printf("TEST HLRQ_LIBM_CONV___%s_%02d: conversion %u: %s\n",
                  names[c->op], (int) c->hlr, (unsigned int) index,
                  verdict(ok));
    return ok;
}

int32_t tf_test(void)
{
    int32_t failures = 0;
    uint32_t i;

    for (i = 0U; i < TF_CASES; i++) {
        if (!tf_check(&tf_cases[i], i)) {
            failures++;
        }
    }
    for (i = 0U; i < TF_PAIRS; i++) {
        failures += tf_check_pair(&tf_pairs[i], i);
    }
    for (i = 0U; i < TF_CONVERSIONS; i++) {
        if (!tf_check_conversion(&tf_conversions[i], i)) {
            failures++;
        }
    }
    return failures;
}

#else

int32_t tf_test(void)
{
    return 0;
}

#endif
