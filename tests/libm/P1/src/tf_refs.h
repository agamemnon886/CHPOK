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
 * The references of the checks of the arithmetic, the comparisons and the
 * conversions of long double on arm64 (binary128), which
 * tests/libm/gen_tf_refs.py writes into tf_refs.c: only where long double is
 * binary128.
 */

#ifndef TF_REFS_H
#define TF_REFS_H

#include <stdint.h>

/* LDBL_MANT_DIG where long double is binary128 (arm64). */
#define TF_MANT_DIG 113

/* The number of the operations of tf_cases[]: gen_tf_refs.py checks it. */
#define TF_CASES 572U

/* The number of the pairs of tf_pairs[]: gen_tf_refs.py checks it. */
#define TF_PAIRS 65U

/* The number of the conversions of tf_conversions[]: checked likewise. */
#define TF_CONVERSIONS 886U

/* The operations. */
#define TF_ADD 0
#define TF_SUB 1
#define TF_MUL 2
#define TF_DIV 3

/* The comparisons. */
#define TF_EQ 0U
#define TF_NE 1U
#define TF_LT 2U
#define TF_LE 3U
#define TF_GT 4U
#define TF_GE 5U
#define TF_UNORDERED 6U
#define TF_COMPARISONS 7U

/* The conversions. */
#define TF_EXTENDSF 0
#define TF_EXTENDDF 1
#define TF_TRUNCSF 2
#define TF_TRUNCDF 3
#define TF_FIXSI 4
#define TF_FIXDI 5
#define TF_FIXUNSSI 6
#define TF_FIXUNSDI 7
#define TF_FLOATSI 8
#define TF_FLOATDI 9
#define TF_FLOATUNSSI 10
#define TF_FLOATUNSDI 11

/*
 * How a number compares with another: less, equal, greater, or unordered with
 * a quiet NaN and no signaling one, or with a signaling NaN.
 */
#define TF_LESS 0
#define TF_EQUAL 1
#define TF_GREATER 2
#define TF_QUIET 3
#define TF_SIGNALING 4
#define TF_RELATIONS 5

/* The bits of a binary128 number: its upper and its lower 64 bits. */
typedef struct {
    uint64_t hi;
    uint64_t lo;
} tf_bits_t;

/*
 * An operation: which one, the rounding direction, the number of the HLR of
 * its function that it verifies, its operands, the result and the
 * floating-point exceptions that it raises.
 */
typedef struct {
    int32_t op;
    int32_t direction;
    int32_t hlr;
    tf_bits_t a;
    tf_bits_t b;
    tf_bits_t result;
    int32_t exceptions;
} tf_case_t;

/* Two numbers to compare, and how the first compares with the second. */
typedef struct {
    int32_t relation;
    tf_bits_t a;
    tf_bits_t b;
} tf_pair_t;

/*
 * A conversion: which one, the rounding direction, the number of the HLR of its
 * function that it verifies, the bits of its operand and of the result (the
 * lower ones, if the type has fewer than 128) and the floating-point
 * exceptions that it raises.
 */
typedef struct {
    int32_t op;
    int32_t direction;
    int32_t hlr;
    tf_bits_t a;
    tf_bits_t result;
    int32_t exceptions;
} tf_conversion_t;

extern const tf_case_t tf_cases[TF_CASES];
extern const tf_pair_t tf_pairs[TF_PAIRS];
extern const tf_conversion_t tf_conversions[TF_CONVERSIONS];

#endif
