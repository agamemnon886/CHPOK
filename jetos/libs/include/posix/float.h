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
 * Modified by Kirill Brazhnikov, 2026-12-24: FLT_ROUNDS is the current rounding
 * direction, which clang can give, instead of 1.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The <float.h> of C17 (XBD <float.h>) for the kernel, the hypervisor, the
 * libraries and the partitions: the characteristics of the floating-point
 * types: binary32 for float, binary64 for double, and for long double the
 * 80-bit format of the x87 on x86_64 and binary128 on arm64. The kernel and the
 * hypervisor don't compute with them.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <float.h> header of the standard library (the kernel, the hypervisor, the
 * libraries and the partitions are built freestanding, without the system one
 * and without the compiler's own), so it defines the standard names, and its
 * include guard is a name reserved for the implementation, so that an
 * application may use every other name.
 *
 * MISRA C:2025 Dir 1.2 deviation (this header): the values are those that the
 * compiler defines by itself (__FLT_MAX__, ...), so that they agree with its
 * arithmetic.
 */
#ifndef _JETOS_FLOAT_H
#define _JETOS_FLOAT_H

/** @name The arithmetic
 *
 * What all the types have in common.
 * @{ */

/**
 * @macroname FLT_RADIX
 *
 * @description
 * The base of the exponent: 2.
 */
#define FLT_RADIX __FLT_RADIX__

/**
 * @macroname FLT_ROUNDS
 *
 * @description
 * The rounding of an addition, the current direction of the process: 0 toward
 * zero, 1 to nearest (with which every process starts), 2 upward and 3
 * downward. fesetround() of <fenv.h> changes it, so it isn't a constant
 * expression.
 */
#define FLT_ROUNDS (__builtin_flt_rounds())

/**
 * @macroname FLT_EVAL_METHOD
 *
 * @description
 * The format in which expressions are evaluated: 0, that of their type.
 */
#define FLT_EVAL_METHOD __FLT_EVAL_METHOD__

/**
 * @macroname DECIMAL_DIG
 *
 * @description
 * The number of decimal digits that identify a number of any floating-point
 * type: that of a @p{long double}, @p{LDBL_DECIMAL_DIG}.
 */
#define DECIMAL_DIG __DECIMAL_DIG__

/** @} */

/** @name Digits
 *
 * The precision of the types.
 * @{ */

/**
 * @macroname FLT_MANT_DIG
 *
 * @description
 * The number of bits of the significand of a @p{float}, its leading bit
 * included: 24.
 */
#define FLT_MANT_DIG __FLT_MANT_DIG__

/**
 * @macroname DBL_MANT_DIG
 *
 * @description
 * The number of bits of the significand of a @p{double}, its leading bit
 * included: 53.
 */
#define DBL_MANT_DIG __DBL_MANT_DIG__

/**
 * @macroname LDBL_MANT_DIG
 *
 * @description
 * The number of bits of the significand of a @p{long double}, its leading bit
 * included: 64 on x86_64 and 113 on arm64.
 */
#define LDBL_MANT_DIG __LDBL_MANT_DIG__

/**
 * @macroname FLT_DIG
 *
 * @description
 * The number of decimal digits that every number of so many digits keeps in a
 * @p{float}: 6.
 */
#define FLT_DIG __FLT_DIG__

/**
 * @macroname DBL_DIG
 *
 * @description
 * The number of decimal digits that every number of so many digits keeps in a
 * @p{double}: 15.
 */
#define DBL_DIG __DBL_DIG__

/**
 * @macroname LDBL_DIG
 *
 * @description
 * The number of decimal digits that every number of so many digits keeps in a
 * @p{long double}: 18 on x86_64 and 33 on arm64.
 */
#define LDBL_DIG __LDBL_DIG__

/**
 * @macroname FLT_DECIMAL_DIG
 *
 * @description
 * The number of decimal digits that identify a @p{float}: 9.
 */
#define FLT_DECIMAL_DIG __FLT_DECIMAL_DIG__

/**
 * @macroname DBL_DECIMAL_DIG
 *
 * @description
 * The number of decimal digits that identify a @p{double}: 17.
 */
#define DBL_DECIMAL_DIG __DBL_DECIMAL_DIG__

/**
 * @macroname LDBL_DECIMAL_DIG
 *
 * @description
 * The number of decimal digits that identify a @p{long double}: 21 on x86_64
 * and 36 on arm64.
 */
#define LDBL_DECIMAL_DIG __LDBL_DECIMAL_DIG__

/** @} */

/** @name Exponents
 *
 * The ranges of the exponents of the normal numbers.
 * @{ */

/**
 * @macroname FLT_MIN_EXP
 *
 * @description
 * The least exponent of a @p{float}: 2 raised to this power less 1 is its least
 * normal number: -125.
 */
#define FLT_MIN_EXP __FLT_MIN_EXP__

/**
 * @macroname DBL_MIN_EXP
 *
 * @description
 * The least exponent of a @p{double}: 2 raised to this power less 1 is its
 * least normal number: -1021.
 */
#define DBL_MIN_EXP __DBL_MIN_EXP__

/**
 * @macroname LDBL_MIN_EXP
 *
 * @description
 * The least exponent of a @p{long double}: 2 raised to this power less 1 is its
 * least normal number: -16381.
 */
#define LDBL_MIN_EXP __LDBL_MIN_EXP__

/**
 * @macroname FLT_MAX_EXP
 *
 * @description
 * The greatest exponent of a @p{float}: 2 raised to this power less 1 is
 * finite: 128.
 */
#define FLT_MAX_EXP __FLT_MAX_EXP__

/**
 * @macroname DBL_MAX_EXP
 *
 * @description
 * The greatest exponent of a @p{double}: 2 raised to this power less 1 is
 * finite: 1024.
 */
#define DBL_MAX_EXP __DBL_MAX_EXP__

/**
 * @macroname LDBL_MAX_EXP
 *
 * @description
 * The greatest exponent of a @p{long double}: 2 raised to this power less 1 is
 * finite: 16384.
 */
#define LDBL_MAX_EXP __LDBL_MAX_EXP__

/**
 * @macroname FLT_MIN_10_EXP
 *
 * @description
 * The least power of 10 that is a normal number in a @p{float}: -37.
 */
#define FLT_MIN_10_EXP __FLT_MIN_10_EXP__

/**
 * @macroname DBL_MIN_10_EXP
 *
 * @description
 * The least power of 10 that is a normal number in a @p{double}: -307.
 */
#define DBL_MIN_10_EXP __DBL_MIN_10_EXP__

/**
 * @macroname LDBL_MIN_10_EXP
 *
 * @description
 * The least power of 10 that is a normal number in a @p{long double}: -4931.
 */
#define LDBL_MIN_10_EXP __LDBL_MIN_10_EXP__

/**
 * @macroname FLT_MAX_10_EXP
 *
 * @description
 * The greatest power of 10 that is finite in a @p{float}: 38.
 */
#define FLT_MAX_10_EXP __FLT_MAX_10_EXP__

/**
 * @macroname DBL_MAX_10_EXP
 *
 * @description
 * The greatest power of 10 that is finite in a @p{double}: 308.
 */
#define DBL_MAX_10_EXP __DBL_MAX_10_EXP__

/**
 * @macroname LDBL_MAX_10_EXP
 *
 * @description
 * The greatest power of 10 that is finite in a @p{long double}: 4932.
 */
#define LDBL_MAX_10_EXP __LDBL_MAX_10_EXP__

/** @} */

/** @name Values
 *
 * The limits of the numbers of the types.
 * @{ */

/**
 * @macroname FLT_MAX
 *
 * @description
 * The greatest finite number of type @p{float}.
 */
#define FLT_MAX __FLT_MAX__

/**
 * @macroname DBL_MAX
 *
 * @description
 * The greatest finite number of type @p{double}.
 */
#define DBL_MAX __DBL_MAX__

/**
 * @macroname LDBL_MAX
 *
 * @description
 * The greatest finite number of type @p{long double}.
 */
#define LDBL_MAX __LDBL_MAX__

/**
 * @macroname FLT_MIN
 *
 * @description
 * The least positive normal number of type @p{float}.
 */
#define FLT_MIN __FLT_MIN__

/**
 * @macroname DBL_MIN
 *
 * @description
 * The least positive normal number of type @p{double}.
 */
#define DBL_MIN __DBL_MIN__

/**
 * @macroname LDBL_MIN
 *
 * @description
 * The least positive normal number of type @p{long double}.
 */
#define LDBL_MIN __LDBL_MIN__

/**
 * @macroname FLT_TRUE_MIN
 *
 * @description
 * The least positive number of type @p{float}, a subnormal one.
 */
#define FLT_TRUE_MIN __FLT_DENORM_MIN__

/**
 * @macroname DBL_TRUE_MIN
 *
 * @description
 * The least positive number of type @p{double}, a subnormal one.
 */
#define DBL_TRUE_MIN __DBL_DENORM_MIN__

/**
 * @macroname LDBL_TRUE_MIN
 *
 * @description
 * The least positive number of type @p{long double}, a subnormal one.
 */
#define LDBL_TRUE_MIN __LDBL_DENORM_MIN__

/**
 * @macroname FLT_EPSILON
 *
 * @description
 * The difference between 1 and the next greater number of type @p{float}.
 */
#define FLT_EPSILON __FLT_EPSILON__

/**
 * @macroname DBL_EPSILON
 *
 * @description
 * The difference between 1 and the next greater number of type @p{double}.
 */
#define DBL_EPSILON __DBL_EPSILON__

/**
 * @macroname LDBL_EPSILON
 *
 * @description
 * The difference between 1 and the next greater number of type @p{long double}.
 */
#define LDBL_EPSILON __LDBL_EPSILON__

/**
 * @macroname FLT_HAS_SUBNORM
 *
 * @description
 * 1: a @p{float} has subnormal numbers.
 */
#define FLT_HAS_SUBNORM __FLT_HAS_DENORM__

/**
 * @macroname DBL_HAS_SUBNORM
 *
 * @description
 * 1: a @p{double} has subnormal numbers.
 */
#define DBL_HAS_SUBNORM __DBL_HAS_DENORM__

/**
 * @macroname LDBL_HAS_SUBNORM
 *
 * @description
 * 1: a @p{long double} has subnormal numbers.
 */
#define LDBL_HAS_SUBNORM __LDBL_HAS_DENORM__

/** @} */

#endif /* _JETOS_FLOAT_H */
