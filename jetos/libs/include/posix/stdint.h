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
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: a comment: the profile has
 * <signal.h> now.
 */

/*
 * The <stdint.h> of C17 (XBD <stdint.h>) for the kernel, the hypervisor, the
 * libraries and the partitions: the integer types of given sizes, their limits
 * and their constants.
 *
 * The types are the compiler's own for these sizes (__INT32_TYPE__, ...):
 * signed char, short, int and long on x86_64 and arm64. The fast types of 16
 * and 32 bits are of 64 bits on both, whatever the compiler would choose, since
 * the PRI and SCN macros of <inttypes.h> are for them.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <stdint.h> header of the standard library (the kernel, the hypervisor, the
 * libraries and the partitions are built freestanding, without the system one
 * and without the compiler's own), so it defines the standard names, and its
 * include guard is a name reserved for the implementation, so that an
 * application may use every other name.
 *
 * MISRA C:2025 Dir 1.2 deviation (this header): the types and the limits are
 * those that the compiler defines by itself (__INT32_TYPE__, __INT32_MAX__,
 * ...), so that they agree with its arithmetic, its built-in functions and its
 * checks of the formats of printf().
 *
 * MISRA C:2025 Rule 20.10 deviation (INT64_C() and the like): the suffix of an
 * integer constant can only be joined to it by the operator ##.
 *
 * MISRA C:2025 Rule 20.7 deviation (INT8_C() and the like): the parameter is
 * one constant, which the standard requires to be usable in a preprocessing
 * directive.
 */
#ifndef _JETOS_STDINT_H
#define _JETOS_STDINT_H

/**
 * @typename int8_t
 *
 * @description
 * A signed integer of exactly 8 bits.
 */
typedef __INT8_TYPE__ int8_t;

/**
 * @typename uint8_t
 *
 * @description
 * An unsigned integer of exactly 8 bits.
 */
typedef __UINT8_TYPE__ uint8_t;

/**
 * @typename int16_t
 *
 * @description
 * A signed integer of exactly 16 bits.
 */
typedef __INT16_TYPE__ int16_t;

/**
 * @typename uint16_t
 *
 * @description
 * An unsigned integer of exactly 16 bits.
 */
typedef __UINT16_TYPE__ uint16_t;

/**
 * @typename int32_t
 *
 * @description
 * A signed integer of exactly 32 bits.
 */
typedef __INT32_TYPE__ int32_t;

/**
 * @typename uint32_t
 *
 * @description
 * An unsigned integer of exactly 32 bits.
 */
typedef __UINT32_TYPE__ uint32_t;

/**
 * @typename int64_t
 *
 * @description
 * A signed integer of exactly 64 bits.
 */
typedef __INT64_TYPE__ int64_t;

/**
 * @typename uint64_t
 *
 * @description
 * An unsigned integer of exactly 64 bits.
 */
typedef __UINT64_TYPE__ uint64_t;

/**
 * @typename int_least8_t
 *
 * @description
 * The smallest signed integer of at least 8 bits: @p{int8_t}.
 */
typedef int8_t int_least8_t;

/**
 * @typename uint_least8_t
 *
 * @description
 * The smallest unsigned integer of at least 8 bits: @p{uint8_t}.
 */
typedef uint8_t uint_least8_t;

/**
 * @typename int_least16_t
 *
 * @description
 * The smallest signed integer of at least 16 bits: @p{int16_t}.
 */
typedef int16_t int_least16_t;

/**
 * @typename uint_least16_t
 *
 * @description
 * The smallest unsigned integer of at least 16 bits: @p{uint16_t}.
 */
typedef uint16_t uint_least16_t;

/**
 * @typename int_least32_t
 *
 * @description
 * The smallest signed integer of at least 32 bits: @p{int32_t}.
 */
typedef int32_t int_least32_t;

/**
 * @typename uint_least32_t
 *
 * @description
 * The smallest unsigned integer of at least 32 bits: @p{uint32_t}.
 */
typedef uint32_t uint_least32_t;

/**
 * @typename int_least64_t
 *
 * @description
 * The smallest signed integer of at least 64 bits: @p{int64_t}.
 */
typedef int64_t int_least64_t;

/**
 * @typename uint_least64_t
 *
 * @description
 * The smallest unsigned integer of at least 64 bits: @p{uint64_t}.
 */
typedef uint64_t uint_least64_t;

/**
 * @typename int_fast8_t
 *
 * @description
 * A fast signed integer of at least 8 bits: @p{int8_t}.
 */
typedef int8_t int_fast8_t;

/**
 * @typename uint_fast8_t
 *
 * @description
 * A fast unsigned integer of at least 8 bits: @p{uint8_t}.
 */
typedef uint8_t uint_fast8_t;

/**
 * @typename int_fast16_t
 *
 * @description
 * A fast signed integer of at least 16 bits: @p{int64_t}, the size of a
 * register.
 */
typedef int64_t int_fast16_t;

/**
 * @typename uint_fast16_t
 *
 * @description
 * A fast unsigned integer of at least 16 bits: @p{uint64_t}, the size of a
 * register.
 */
typedef uint64_t uint_fast16_t;

/**
 * @typename int_fast32_t
 *
 * @description
 * A fast signed integer of at least 32 bits: @p{int64_t}, the size of a
 * register.
 */
typedef int64_t int_fast32_t;

/**
 * @typename uint_fast32_t
 *
 * @description
 * A fast unsigned integer of at least 32 bits: @p{uint64_t}, the size of a
 * register.
 */
typedef uint64_t uint_fast32_t;

/**
 * @typename int_fast64_t
 *
 * @description
 * A fast signed integer of at least 64 bits: @p{int64_t}.
 */
typedef int64_t int_fast64_t;

/**
 * @typename uint_fast64_t
 *
 * @description
 * A fast unsigned integer of at least 64 bits: @p{uint64_t}.
 */
typedef uint64_t uint_fast64_t;

/**
 * @typename intptr_t
 *
 * @description
 * A signed integer that can hold a pointer to @p{void}, of 64 bits.
 */
typedef __INTPTR_TYPE__ intptr_t;

/**
 * @typename uintptr_t
 *
 * @description
 * An unsigned integer that can hold a pointer to @p{void}, of 64 bits.
 */
typedef __UINTPTR_TYPE__ uintptr_t;

/**
 * @typename intmax_t
 *
 * @description
 * The largest signed integer type, of 64 bits.
 */
typedef __INTMAX_TYPE__ intmax_t;

/**
 * @typename uintmax_t
 *
 * @description
 * The largest unsigned integer type, of 64 bits.
 */
typedef __UINTMAX_TYPE__ uintmax_t;

/** @name Limits of the integers of an exact size
 *
 * The least value of an unsigned integer is 0.
 * @{ */

/**
 * @macroname INT8_MIN
 *
 * @description
 * The least value of an @p{int8_t}.
 */
#define INT8_MIN (-INT8_MAX - 1)

/**
 * @macroname INT8_MAX
 *
 * @description
 * The greatest value of an @p{int8_t}.
 */
#define INT8_MAX __INT8_MAX__

/**
 * @macroname UINT8_MAX
 *
 * @description
 * The greatest value of a @p{uint8_t}; the least is 0.
 */
#define UINT8_MAX __UINT8_MAX__

/**
 * @macroname INT16_MIN
 *
 * @description
 * The least value of an @p{int16_t}.
 */
#define INT16_MIN (-INT16_MAX - 1)

/**
 * @macroname INT16_MAX
 *
 * @description
 * The greatest value of an @p{int16_t}.
 */
#define INT16_MAX __INT16_MAX__

/**
 * @macroname UINT16_MAX
 *
 * @description
 * The greatest value of a @p{uint16_t}; the least is 0.
 */
#define UINT16_MAX __UINT16_MAX__

/**
 * @macroname INT32_MIN
 *
 * @description
 * The least value of an @p{int32_t}.
 */
#define INT32_MIN (-INT32_MAX - 1)

/**
 * @macroname INT32_MAX
 *
 * @description
 * The greatest value of an @p{int32_t}.
 */
#define INT32_MAX __INT32_MAX__

/**
 * @macroname UINT32_MAX
 *
 * @description
 * The greatest value of a @p{uint32_t}; the least is 0.
 */
#define UINT32_MAX __UINT32_MAX__

/**
 * @macroname INT64_MIN
 *
 * @description
 * The least value of an @p{int64_t}.
 */
#define INT64_MIN (-INT64_MAX - 1)

/**
 * @macroname INT64_MAX
 *
 * @description
 * The greatest value of an @p{int64_t}.
 */
#define INT64_MAX __INT64_MAX__

/**
 * @macroname UINT64_MAX
 *
 * @description
 * The greatest value of a @p{uint64_t}; the least is 0.
 */
#define UINT64_MAX __UINT64_MAX__

/** @} */

/** @name Limits of the smallest integers of at least a size
 *
 * The least value of an unsigned integer is 0.
 * @{ */

/**
 * @macroname INT_LEAST8_MIN
 *
 * @description
 * The least value of an @p{int_least8_t}.
 */
#define INT_LEAST8_MIN (-INT_LEAST8_MAX - 1)

/**
 * @macroname INT_LEAST8_MAX
 *
 * @description
 * The greatest value of an @p{int_least8_t}.
 */
#define INT_LEAST8_MAX INT8_MAX

/**
 * @macroname UINT_LEAST8_MAX
 *
 * @description
 * The greatest value of a @p{uint_least8_t}; the least is 0.
 */
#define UINT_LEAST8_MAX UINT8_MAX

/**
 * @macroname INT_LEAST16_MIN
 *
 * @description
 * The least value of an @p{int_least16_t}.
 */
#define INT_LEAST16_MIN (-INT_LEAST16_MAX - 1)

/**
 * @macroname INT_LEAST16_MAX
 *
 * @description
 * The greatest value of an @p{int_least16_t}.
 */
#define INT_LEAST16_MAX INT16_MAX

/**
 * @macroname UINT_LEAST16_MAX
 *
 * @description
 * The greatest value of a @p{uint_least16_t}; the least is 0.
 */
#define UINT_LEAST16_MAX UINT16_MAX

/**
 * @macroname INT_LEAST32_MIN
 *
 * @description
 * The least value of an @p{int_least32_t}.
 */
#define INT_LEAST32_MIN (-INT_LEAST32_MAX - 1)

/**
 * @macroname INT_LEAST32_MAX
 *
 * @description
 * The greatest value of an @p{int_least32_t}.
 */
#define INT_LEAST32_MAX INT32_MAX

/**
 * @macroname UINT_LEAST32_MAX
 *
 * @description
 * The greatest value of a @p{uint_least32_t}; the least is 0.
 */
#define UINT_LEAST32_MAX UINT32_MAX

/**
 * @macroname INT_LEAST64_MIN
 *
 * @description
 * The least value of an @p{int_least64_t}.
 */
#define INT_LEAST64_MIN (-INT_LEAST64_MAX - 1)

/**
 * @macroname INT_LEAST64_MAX
 *
 * @description
 * The greatest value of an @p{int_least64_t}.
 */
#define INT_LEAST64_MAX INT64_MAX

/**
 * @macroname UINT_LEAST64_MAX
 *
 * @description
 * The greatest value of a @p{uint_least64_t}; the least is 0.
 */
#define UINT_LEAST64_MAX UINT64_MAX

/** @} */

/** @name Limits of the fast integers of at least a size
 *
 * The least value of an unsigned integer is 0.
 * @{ */

/**
 * @macroname INT_FAST8_MIN
 *
 * @description
 * The least value of an @p{int_fast8_t}.
 */
#define INT_FAST8_MIN (-INT_FAST8_MAX - 1)

/**
 * @macroname INT_FAST8_MAX
 *
 * @description
 * The greatest value of an @p{int_fast8_t}.
 */
#define INT_FAST8_MAX INT8_MAX

/**
 * @macroname UINT_FAST8_MAX
 *
 * @description
 * The greatest value of a @p{uint_fast8_t}; the least is 0.
 */
#define UINT_FAST8_MAX UINT8_MAX

/**
 * @macroname INT_FAST16_MIN
 *
 * @description
 * The least value of an @p{int_fast16_t}.
 */
#define INT_FAST16_MIN (-INT_FAST16_MAX - 1)

/**
 * @macroname INT_FAST16_MAX
 *
 * @description
 * The greatest value of an @p{int_fast16_t}.
 */
#define INT_FAST16_MAX INT64_MAX

/**
 * @macroname UINT_FAST16_MAX
 *
 * @description
 * The greatest value of a @p{uint_fast16_t}; the least is 0.
 */
#define UINT_FAST16_MAX UINT64_MAX

/**
 * @macroname INT_FAST32_MIN
 *
 * @description
 * The least value of an @p{int_fast32_t}.
 */
#define INT_FAST32_MIN (-INT_FAST32_MAX - 1)

/**
 * @macroname INT_FAST32_MAX
 *
 * @description
 * The greatest value of an @p{int_fast32_t}.
 */
#define INT_FAST32_MAX INT64_MAX

/**
 * @macroname UINT_FAST32_MAX
 *
 * @description
 * The greatest value of a @p{uint_fast32_t}; the least is 0.
 */
#define UINT_FAST32_MAX UINT64_MAX

/**
 * @macroname INT_FAST64_MIN
 *
 * @description
 * The least value of an @p{int_fast64_t}.
 */
#define INT_FAST64_MIN (-INT_FAST64_MAX - 1)

/**
 * @macroname INT_FAST64_MAX
 *
 * @description
 * The greatest value of an @p{int_fast64_t}.
 */
#define INT_FAST64_MAX INT64_MAX

/**
 * @macroname UINT_FAST64_MAX
 *
 * @description
 * The greatest value of a @p{uint_fast64_t}; the least is 0.
 */
#define UINT_FAST64_MAX UINT64_MAX

/** @} */

/** @name Limits of the integers for pointers and of the largest integers
 *
 * The least value of an unsigned integer is 0.
 * @{ */

/**
 * @macroname INTPTR_MIN
 *
 * @description
 * The least value of an @p{intptr_t}.
 */
#define INTPTR_MIN (-INTPTR_MAX - 1)

/**
 * @macroname INTPTR_MAX
 *
 * @description
 * The greatest value of an @p{intptr_t}.
 */
#define INTPTR_MAX __INTPTR_MAX__

/**
 * @macroname UINTPTR_MAX
 *
 * @description
 * The greatest value of a @p{uintptr_t}; the least is 0.
 */
#define UINTPTR_MAX __UINTPTR_MAX__

/**
 * @macroname INTMAX_MIN
 *
 * @description
 * The least value of an @p{intmax_t}.
 */
#define INTMAX_MIN (-INTMAX_MAX - 1)

/**
 * @macroname INTMAX_MAX
 *
 * @description
 * The greatest value of an @p{intmax_t}.
 */
#define INTMAX_MAX __INTMAX_MAX__

/**
 * @macroname UINTMAX_MAX
 *
 * @description
 * The greatest value of a @p{uintmax_t}; the least is 0.
 */
#define UINTMAX_MAX __UINTMAX_MAX__

/** @} */

/** @name Limits of the integer types of other headers
 *
 * The types that other headers of C define, or the compiler.
 * @{ */

/**
 * @macroname PTRDIFF_MIN
 *
 * @description
 * The least value of a @p{ptrdiff_t} (<stddef.h>).
 */
#define PTRDIFF_MIN (-PTRDIFF_MAX - 1)

/**
 * @macroname PTRDIFF_MAX
 *
 * @description
 * The greatest value of a @p{ptrdiff_t}.
 */
#define PTRDIFF_MAX __PTRDIFF_MAX__

/**
 * @macroname SIG_ATOMIC_MIN
 *
 * @description
 * The least value of an integer that is accessed as a whole even when an
 * interrupt comes, an @p{int} (the type @p{sig_atomic_t} of <signal.h>).
 */
#define SIG_ATOMIC_MIN (-SIG_ATOMIC_MAX - 1)

/**
 * @macroname SIG_ATOMIC_MAX
 *
 * @description
 * The greatest value of such an integer.
 */
#define SIG_ATOMIC_MAX __SIG_ATOMIC_MAX__

/**
 * @macroname SIZE_MAX
 *
 * @description
 * The greatest value of a @p{size_t} (<stddef.h>); the least is 0.
 */
#define SIZE_MAX __SIZE_MAX__

/**
 * @macroname WCHAR_MIN
 *
 * @description
 * The least value of a @p{wchar_t} (<stddef.h>).
 */
#define WCHAR_MIN __WCHAR_MIN__

/**
 * @macroname WCHAR_MAX
 *
 * @description
 * The greatest value of a @p{wchar_t}.
 */
#define WCHAR_MAX __WCHAR_MAX__

/**
 * @macroname WINT_MIN
 *
 * @description
 * The least value of the type of the argument of the conversion @p{%%lc} of
 * printf() (the type @p{wint_t} of <wchar.h>, which the profile doesn't have):
 * that of the type that the compiler checks the argument against.
 */
#define WINT_MIN __WINT_MIN__

/**
 * @macroname WINT_MAX
 *
 * @description
 * The greatest value of that type.
 */
#define WINT_MAX __WINT_MAX__

/** @} */

/** @name Integer constants
 *
 * Constants of the types of at least a size, for expressions and preprocessing
 * directives.
 * @{ */

/**
 * @macroname INT8_C
 *
 * @description
 * An integer constant of the type of an @p{int_least8_t} in an expression: @p
 * value as it is, an @p{int}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define INT8_C(value) value

/**
 * @macroname UINT8_C
 *
 * @description
 * An integer constant of the type of a @p{uint_least8_t} in an expression: @p
 * value as it is, an @p{int}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define UINT8_C(value) value

/**
 * @macroname INT16_C
 *
 * @description
 * An integer constant of the type of an @p{int_least16_t} in an expression: @p
 * value as it is, an @p{int}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define INT16_C(value) value

/**
 * @macroname UINT16_C
 *
 * @description
 * An integer constant of the type of a @p{uint_least16_t} in an expression: @p
 * value as it is, an @p{int}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define UINT16_C(value) value

/**
 * @macroname INT32_C
 *
 * @description
 * An integer constant of the type of an @p{int_least32_t} in an expression: @p
 * value as it is, an @p{int}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define INT32_C(value) value

/**
 * @macroname UINT32_C
 *
 * @description
 * An integer constant of the type of a @p{uint_least32_t} in an expression: @p
 * value with the suffix @p{U}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define UINT32_C(value) value ## U

/**
 * @macroname INT64_C
 *
 * @description
 * An integer constant of the type of an @p{int_least64_t} in an expression: @p
 * value with the suffix @p{L}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define INT64_C(value) value ## L

/**
 * @macroname UINT64_C
 *
 * @description
 * An integer constant of the type of a @p{uint_least64_t} in an expression: @p
 * value with the suffix @p{UL}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define UINT64_C(value) value ## UL

/**
 * @macroname INTMAX_C
 *
 * @description
 * An integer constant of type @p{intmax_t}: @p value with the suffix @p{L}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define INTMAX_C(value) value ## L

/**
 * @macroname UINTMAX_C
 *
 * @description
 * An integer constant of type @p{uintmax_t}: @p value with the suffix @p{UL}.
 *
 * @params_macro
 * @row{value, @d{The value: a decimal, octal or hexadecimal constant without a
 *   suffix.}}
 * @endtable
 */
#define UINTMAX_C(value) value ## UL

/** @} */

#endif /* _JETOS_STDINT_H */
