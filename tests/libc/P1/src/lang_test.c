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
 * Modified by Kirill Brazhnikov, 2026-12-24: FLT_ROUNDS, which isn't a constant
 * expression any more, is checked apart from the table of the constants; if and
 * else instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the comments name the files by
 * their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * Checks of the headers of C that jetos/libs/include/posix has for the kernel,
 * the hypervisor, the libraries and the partitions, for the libc test
 * (partition P1): <float.h>, <iso646.h>, <stdalign.h>, <stdarg.h>, <stdbool.h>,
 * <stddef.h>, <stdint.h> and <stdnoreturn.h>. Each check is named after the
 * requirement that it verifies. They are in a file of their own because
 * <iso646.h> makes macros of words such as and and not.
 *
 * MISRA C:2025 Rule 17.1 deviation (this file): the test checks <stdarg.h>, so
 * it has a function with a variable number of arguments.
 *
 * MISRA C:2025 Rule 20.10 deviation (LANG_TEXT()): the operator # gives the
 * text that noreturn stands for, since no function of the project is declared
 * with it.
 *
 * MISRA C:2025 Rule 10.5 deviation (lang_others()): the test converts an
 * integer to a bool and back, to check the value that it gives.
 */

#include <float.h>
#include <inttypes.h>
#include <iso646.h>
#include <stdalign.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdnoreturn.h>
#include <string.h>
#include "lang_test.h"

/* The characteristics of long double that differ between the formats. */
#if defined(__x86_64__)
#define LANG_MANT_DIG 64
#define LANG_DIG 18
#define LANG_DECIMAL_DIG 21
#else
#define LANG_MANT_DIG 113
#define LANG_DIG 33
#define LANG_DECIMAL_DIG 36
#endif

/* The macros that have to work in a preprocessing directive do. */
#if (FLT_RADIX == 2) && (LDBL_MANT_DIG >= DBL_MANT_DIG) && true && !false && \
    (INT64_MIN < 0) && (UINT64_MAX > UINT32_MAX) && (INT8_C(5) == 5) && \
    (UINTMAX_C(7) == 7) && (SIZE_MAX > 0) && (__alignas_is_defined == 1)
#define LANG_IN_DIRECTIVES true
#else
#define LANG_IN_DIRECTIVES false
#endif

/* The text of a macro after its expansion, as a string. */
#define LANG_TEXT(name) LANG_TEXT_OF(name)
#define LANG_TEXT_OF(text) #text

/* The alignment of the object that <stdalign.h> aligns. */
#define LANG_ALIGNMENT 64U

/* A structure for offsetof(). */
typedef struct {
    char first;
    int64_t second;
    char third[3];
    int32_t fourth;
} lang_offsets_t;

/* Prints the result of the check name and returns 1 if it failed, else 0. */
static int32_t lang_check(const char *name, bool ok)
{
    if (ok) {
        (void) printf("TEST %s: PASS\n", name);
        return 0;
    } else {
        (void) printf("TEST %s: FAIL\n", name);
        return 1;
    }
}

/* The integer types: their sizes and whether they are unsigned. */
static int32_t lang_types(void)
{
    static const struct {
        const char *name;
        size_t size;
        size_t want_size;
        bool is_unsigned;
        bool want_unsigned;
    } types[] = {
        { "SRQ_LIBC_LANG_008: int8_t", sizeof(int8_t), 1U,
          ((int8_t) -1) > (int8_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint8_t", sizeof(uint8_t), 1U,
          ((uint8_t) -1) > (uint8_t) 0, true },
        { "SRQ_LIBC_LANG_008: int_least8_t", sizeof(int_least8_t), 1U,
          ((int_least8_t) -1) > (int_least8_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint_least8_t", sizeof(uint_least8_t), 1U,
          ((uint_least8_t) -1) > (uint_least8_t) 0, true },
        { "SRQ_LIBC_LANG_008: int_fast8_t", sizeof(int_fast8_t), 1U,
          ((int_fast8_t) -1) > (int_fast8_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint_fast8_t", sizeof(uint_fast8_t), 1U,
          ((uint_fast8_t) -1) > (uint_fast8_t) 0, true },
        { "SRQ_LIBC_LANG_008: int16_t", sizeof(int16_t), 2U,
          ((int16_t) -1) > (int16_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint16_t", sizeof(uint16_t), 2U,
          ((uint16_t) -1) > (uint16_t) 0, true },
        { "SRQ_LIBC_LANG_008: int_least16_t", sizeof(int_least16_t), 2U,
          ((int_least16_t) -1) > (int_least16_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint_least16_t", sizeof(uint_least16_t), 2U,
          ((uint_least16_t) -1) > (uint_least16_t) 0, true },
        { "SRQ_LIBC_LANG_009: int_fast16_t", sizeof(int_fast16_t), 8U,
          ((int_fast16_t) -1) > (int_fast16_t) 0, false },
        { "SRQ_LIBC_LANG_009: uint_fast16_t", sizeof(uint_fast16_t), 8U,
          ((uint_fast16_t) -1) > (uint_fast16_t) 0, true },
        { "SRQ_LIBC_LANG_008: int32_t", sizeof(int32_t), 4U,
          ((int32_t) -1) > (int32_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint32_t", sizeof(uint32_t), 4U,
          ((uint32_t) -1) > (uint32_t) 0, true },
        { "SRQ_LIBC_LANG_008: int_least32_t", sizeof(int_least32_t), 4U,
          ((int_least32_t) -1) > (int_least32_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint_least32_t", sizeof(uint_least32_t), 4U,
          ((uint_least32_t) -1) > (uint_least32_t) 0, true },
        { "SRQ_LIBC_LANG_009: int_fast32_t", sizeof(int_fast32_t), 8U,
          ((int_fast32_t) -1) > (int_fast32_t) 0, false },
        { "SRQ_LIBC_LANG_009: uint_fast32_t", sizeof(uint_fast32_t), 8U,
          ((uint_fast32_t) -1) > (uint_fast32_t) 0, true },
        { "SRQ_LIBC_LANG_008: int64_t", sizeof(int64_t), 8U,
          ((int64_t) -1) > (int64_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint64_t", sizeof(uint64_t), 8U,
          ((uint64_t) -1) > (uint64_t) 0, true },
        { "SRQ_LIBC_LANG_008: int_least64_t", sizeof(int_least64_t), 8U,
          ((int_least64_t) -1) > (int_least64_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint_least64_t", sizeof(uint_least64_t), 8U,
          ((uint_least64_t) -1) > (uint_least64_t) 0, true },
        { "SRQ_LIBC_LANG_008: int_fast64_t", sizeof(int_fast64_t), 8U,
          ((int_fast64_t) -1) > (int_fast64_t) 0, false },
        { "SRQ_LIBC_LANG_008: uint_fast64_t", sizeof(uint_fast64_t), 8U,
          ((uint_fast64_t) -1) > (uint_fast64_t) 0, true },
        { "SRQ_LIBC_LANG_008: intptr_t", sizeof(intptr_t), 8U,
          ((intptr_t) -1) > (intptr_t) 0, false },
        { "SRQ_LIBC_LANG_008: uintptr_t", sizeof(uintptr_t), 8U,
          ((uintptr_t) -1) > (uintptr_t) 0, true },
        { "SRQ_LIBC_LANG_008: intmax_t", sizeof(intmax_t), 8U,
          ((intmax_t) -1) > (intmax_t) 0, false },
        { "SRQ_LIBC_LANG_008: uintmax_t", sizeof(uintmax_t), 8U,
          ((uintmax_t) -1) > (uintmax_t) 0, true },
        { "SRQ_LIBC_LANG_007: ptrdiff_t", sizeof(ptrdiff_t), 8U,
          ((ptrdiff_t) -1) > (ptrdiff_t) 0, false },
        { "SRQ_LIBC_LANG_007: size_t", sizeof(size_t), 8U,
          ((size_t) -1) > (size_t) 0, true }
    };
    int32_t failures = 0;
    size_t i;

    for (i = 0U; i < (sizeof(types) / sizeof(types[0])); i++) {
        failures += lang_check(types[i].name,
                               (types[i].size == types[i].want_size) &&
                               (types[i].is_unsigned ==
                                types[i].want_unsigned));
    }
    return failures;
}

/* The limits and the constants of <stdint.h>, as integers of 64 bits. */
static int32_t lang_limits(void)
{
    static const struct {
        const char *name;
        uint64_t got;
        uint64_t want;
    } limits[] = {
        { "SRQ_LIBC_LANG_008: INT8_MIN", (uint64_t) INT8_MIN,
          0xffffffffffffff80U },
        { "SRQ_LIBC_LANG_008: INT8_MAX", (uint64_t) INT8_MAX,
          0x7fU },
        { "SRQ_LIBC_LANG_008: UINT8_MAX", (uint64_t) UINT8_MAX,
          0xffU },
        { "SRQ_LIBC_LANG_008: INT_LEAST8_MIN", (uint64_t) INT_LEAST8_MIN,
          0xffffffffffffff80U },
        { "SRQ_LIBC_LANG_008: INT_LEAST8_MAX", (uint64_t) INT_LEAST8_MAX,
          0x7fU },
        { "SRQ_LIBC_LANG_008: UINT_LEAST8_MAX", (uint64_t) UINT_LEAST8_MAX,
          0xffU },
        { "SRQ_LIBC_LANG_008: INT_FAST8_MIN", (uint64_t) INT_FAST8_MIN,
          0xffffffffffffff80U },
        { "SRQ_LIBC_LANG_008: INT_FAST8_MAX", (uint64_t) INT_FAST8_MAX,
          0x7fU },
        { "SRQ_LIBC_LANG_008: UINT_FAST8_MAX", (uint64_t) UINT_FAST8_MAX,
          0xffU },
        { "SRQ_LIBC_LANG_008: INT16_MIN", (uint64_t) INT16_MIN,
          0xffffffffffff8000U },
        { "SRQ_LIBC_LANG_008: INT16_MAX", (uint64_t) INT16_MAX,
          0x7fffU },
        { "SRQ_LIBC_LANG_008: UINT16_MAX", (uint64_t) UINT16_MAX,
          0xffffU },
        { "SRQ_LIBC_LANG_008: INT_LEAST16_MIN", (uint64_t) INT_LEAST16_MIN,
          0xffffffffffff8000U },
        { "SRQ_LIBC_LANG_008: INT_LEAST16_MAX", (uint64_t) INT_LEAST16_MAX,
          0x7fffU },
        { "SRQ_LIBC_LANG_008: UINT_LEAST16_MAX", (uint64_t) UINT_LEAST16_MAX,
          0xffffU },
        { "SRQ_LIBC_LANG_009: INT_FAST16_MIN", (uint64_t) INT_FAST16_MIN,
          0x8000000000000000U },
        { "SRQ_LIBC_LANG_009: INT_FAST16_MAX", (uint64_t) INT_FAST16_MAX,
          0x7fffffffffffffffU },
        { "SRQ_LIBC_LANG_009: UINT_FAST16_MAX", (uint64_t) UINT_FAST16_MAX,
          0xffffffffffffffffU },
        { "SRQ_LIBC_LANG_008: INT32_MIN", (uint64_t) INT32_MIN,
          0xffffffff80000000U },
        { "SRQ_LIBC_LANG_008: INT32_MAX", (uint64_t) INT32_MAX,
          0x7fffffffU },
        { "SRQ_LIBC_LANG_008: UINT32_MAX", (uint64_t) UINT32_MAX,
          0xffffffffU },
        { "SRQ_LIBC_LANG_008: INT_LEAST32_MIN", (uint64_t) INT_LEAST32_MIN,
          0xffffffff80000000U },
        { "SRQ_LIBC_LANG_008: INT_LEAST32_MAX", (uint64_t) INT_LEAST32_MAX,
          0x7fffffffU },
        { "SRQ_LIBC_LANG_008: UINT_LEAST32_MAX", (uint64_t) UINT_LEAST32_MAX,
          0xffffffffU },
        { "SRQ_LIBC_LANG_009: INT_FAST32_MIN", (uint64_t) INT_FAST32_MIN,
          0x8000000000000000U },
        { "SRQ_LIBC_LANG_009: INT_FAST32_MAX", (uint64_t) INT_FAST32_MAX,
          0x7fffffffffffffffU },
        { "SRQ_LIBC_LANG_009: UINT_FAST32_MAX", (uint64_t) UINT_FAST32_MAX,
          0xffffffffffffffffU },
        { "SRQ_LIBC_LANG_008: INT64_MIN", (uint64_t) INT64_MIN,
          0x8000000000000000U },
        { "SRQ_LIBC_LANG_008: INT64_MAX", (uint64_t) INT64_MAX,
          0x7fffffffffffffffU },
        { "SRQ_LIBC_LANG_008: UINT64_MAX", (uint64_t) UINT64_MAX,
          0xffffffffffffffffU },
        { "SRQ_LIBC_LANG_008: INT_LEAST64_MIN", (uint64_t) INT_LEAST64_MIN,
          0x8000000000000000U },
        { "SRQ_LIBC_LANG_008: INT_LEAST64_MAX", (uint64_t) INT_LEAST64_MAX,
          0x7fffffffffffffffU },
        { "SRQ_LIBC_LANG_008: UINT_LEAST64_MAX", (uint64_t) UINT_LEAST64_MAX,
          0xffffffffffffffffU },
        { "SRQ_LIBC_LANG_008: INT_FAST64_MIN", (uint64_t) INT_FAST64_MIN,
          0x8000000000000000U },
        { "SRQ_LIBC_LANG_008: INT_FAST64_MAX", (uint64_t) INT_FAST64_MAX,
          0x7fffffffffffffffU },
        { "SRQ_LIBC_LANG_008: UINT_FAST64_MAX", (uint64_t) UINT_FAST64_MAX,
          0xffffffffffffffffU },
        { "SRQ_LIBC_LANG_008: INTPTR_MIN", (uint64_t) INTPTR_MIN,
          0x8000000000000000U },
        { "SRQ_LIBC_LANG_008: INTPTR_MAX", (uint64_t) INTPTR_MAX,
          0x7fffffffffffffffU },
        { "SRQ_LIBC_LANG_008: UINTPTR_MAX", (uint64_t) UINTPTR_MAX,
          0xffffffffffffffffU },
        { "SRQ_LIBC_LANG_008: INTMAX_MIN", (uint64_t) INTMAX_MIN,
          0x8000000000000000U },
        { "SRQ_LIBC_LANG_008: INTMAX_MAX", (uint64_t) INTMAX_MAX,
          0x7fffffffffffffffU },
        { "SRQ_LIBC_LANG_008: UINTMAX_MAX", (uint64_t) UINTMAX_MAX,
          0xffffffffffffffffU },
        { "SRQ_LIBC_LANG_008: PTRDIFF_MIN", (uint64_t) PTRDIFF_MIN,
          0x8000000000000000U },
        { "SRQ_LIBC_LANG_008: PTRDIFF_MAX", (uint64_t) PTRDIFF_MAX,
          0x7fffffffffffffffU },
        { "SRQ_LIBC_LANG_008: SIZE_MAX", (uint64_t) SIZE_MAX,
          0xffffffffffffffffU },
        { "SRQ_LIBC_LANG_008: SIG_ATOMIC_MIN", (uint64_t) SIG_ATOMIC_MIN,
          0xffffffff80000000U },
        { "SRQ_LIBC_LANG_008: SIG_ATOMIC_MAX", (uint64_t) SIG_ATOMIC_MAX,
          0x7fffffffU },
        { "SRQ_LIBC_LANG_008: INT8_C()",
          (uint64_t) -INT8_C(128), 0xffffffffffffff80U },
        { "SRQ_LIBC_LANG_008: UINT8_C()",
          (uint64_t) UINT8_C(255), 0xffU },
        { "SRQ_LIBC_LANG_008: INT16_C()",
          (uint64_t) -INT16_C(32768), 0xffffffffffff8000U },
        { "SRQ_LIBC_LANG_008: UINT16_C()",
          (uint64_t) UINT16_C(65535), 0xffffU },
        { "SRQ_LIBC_LANG_008: INT32_C()",
          (uint64_t) -INT32_C(2147483647), 0xffffffff80000001U },
        { "SRQ_LIBC_LANG_008: UINT32_C()",
          (uint64_t) UINT32_C(4294967295), 0xffffffffU },
        { "SRQ_LIBC_LANG_008: INT64_C()",
          (uint64_t) -INT64_C(9223372036854775807), 0x8000000000000001U },
        { "SRQ_LIBC_LANG_008: UINT64_C()",
          (uint64_t) UINT64_C(18446744073709551615), 0xffffffffffffffffU },
        { "SRQ_LIBC_LANG_008: INTMAX_C()",
          (uint64_t) -INTMAX_C(9223372036854775807), 0x8000000000000001U },
        { "SRQ_LIBC_LANG_008: UINTMAX_C()",
          (uint64_t) UINTMAX_C(18446744073709551615), 0xffffffffffffffffU }
    };
    int64_t wchar_min = INT32_MIN;
    int32_t failures = 0;
    size_t i;

    for (i = 0U; i < (sizeof(limits) / sizeof(limits[0])); i++) {
        failures += lang_check(limits[i].name,
                               limits[i].got == limits[i].want);
    }
    if ((wchar_t) -1 > (wchar_t) 0) {
        /* wchar_t is unsigned. */
        wchar_min = 0;
    }
    failures += lang_check("SRQ_LIBC_LANG_008: WCHAR_MIN, WCHAR_MAX",
                           ((int64_t) WCHAR_MIN == wchar_min) &&
                           (((int64_t) WCHAR_MAX - (int64_t) WCHAR_MIN) ==
                            (int64_t) UINT32_MAX));
    failures += lang_check("SRQ_LIBC_LANG_008: WINT_MIN, WINT_MAX",
                           (sizeof(WINT_MAX) == sizeof(int32_t)) &&
                           (((int64_t) WINT_MAX - (int64_t) WINT_MIN) ==
                            (int64_t) UINT32_MAX));
    failures += lang_check("SRQ_LIBC_LANG_008: the sizes of the constants",
                           (sizeof(INT32_C(1)) == sizeof(int32_t)) &&
                           (sizeof(UINT32_C(1)) == sizeof(uint32_t)) &&
                           (sizeof(INT64_C(1)) == sizeof(int64_t)) &&
                           (sizeof(UINT64_C(1)) == sizeof(uint64_t)));
    return failures;
}

/* The macros whose values are of type int. */
static int32_t lang_values(void)
{
    static const struct {
        const char *name;
        int32_t got;
        int32_t want;
    } values[] = {
        { "SRQ_LIBC_LANG_006: true", true, 1 },
        { "SRQ_LIBC_LANG_006: false", false, 0 },
        { "SRQ_LIBC_LANG_006: __bool_true_false_are_defined",
          __bool_true_false_are_defined, 1 },
        { "SRQ_LIBC_LANG_004: __alignas_is_defined", __alignas_is_defined, 1 },
        { "SRQ_LIBC_LANG_004: __alignof_is_defined", __alignof_is_defined, 1 },
        { "SRQ_LIBC_LANG_001: FLT_RADIX", FLT_RADIX, 2 },
        { "SRQ_LIBC_LANG_001: FLT_EVAL_METHOD", FLT_EVAL_METHOD, 0 },
        { "SRQ_LIBC_LANG_001: FLT_MANT_DIG", FLT_MANT_DIG, 24 },
        { "SRQ_LIBC_LANG_001: DBL_MANT_DIG", DBL_MANT_DIG, 53 },
        { "SRQ_LIBC_LANG_001: LDBL_MANT_DIG", LDBL_MANT_DIG, LANG_MANT_DIG },
        { "SRQ_LIBC_LANG_001: FLT_DIG", FLT_DIG, 6 },
        { "SRQ_LIBC_LANG_001: DBL_DIG", DBL_DIG, 15 },
        { "SRQ_LIBC_LANG_001: LDBL_DIG", LDBL_DIG, LANG_DIG },
        { "SRQ_LIBC_LANG_001: FLT_DECIMAL_DIG", FLT_DECIMAL_DIG, 9 },
        { "SRQ_LIBC_LANG_001: DBL_DECIMAL_DIG", DBL_DECIMAL_DIG, 17 },
        { "SRQ_LIBC_LANG_001: LDBL_DECIMAL_DIG", LDBL_DECIMAL_DIG,
          LANG_DECIMAL_DIG },
        { "SRQ_LIBC_LANG_001: FLT_MIN_EXP", FLT_MIN_EXP, -125 },
        { "SRQ_LIBC_LANG_001: DBL_MIN_EXP", DBL_MIN_EXP, -1021 },
        { "SRQ_LIBC_LANG_001: LDBL_MIN_EXP", LDBL_MIN_EXP, -16381 },
        { "SRQ_LIBC_LANG_001: FLT_MAX_EXP", FLT_MAX_EXP, 128 },
        { "SRQ_LIBC_LANG_001: DBL_MAX_EXP", DBL_MAX_EXP, 1024 },
        { "SRQ_LIBC_LANG_001: LDBL_MAX_EXP", LDBL_MAX_EXP, 16384 },
        { "SRQ_LIBC_LANG_001: FLT_MIN_10_EXP", FLT_MIN_10_EXP, -37 },
        { "SRQ_LIBC_LANG_001: DBL_MIN_10_EXP", DBL_MIN_10_EXP, -307 },
        { "SRQ_LIBC_LANG_001: LDBL_MIN_10_EXP", LDBL_MIN_10_EXP, -4931 },
        { "SRQ_LIBC_LANG_001: FLT_MAX_10_EXP", FLT_MAX_10_EXP, 38 },
        { "SRQ_LIBC_LANG_001: DBL_MAX_10_EXP", DBL_MAX_10_EXP, 308 },
        { "SRQ_LIBC_LANG_001: LDBL_MAX_10_EXP", LDBL_MAX_10_EXP, 4932 },
        { "SRQ_LIBC_LANG_001: FLT_HAS_SUBNORM", FLT_HAS_SUBNORM, 1 },
        { "SRQ_LIBC_LANG_001: DBL_HAS_SUBNORM", DBL_HAS_SUBNORM, 1 },
        { "SRQ_LIBC_LANG_001: LDBL_HAS_SUBNORM", LDBL_HAS_SUBNORM, 1 },
        { "SRQ_LIBC_LANG_001: DECIMAL_DIG", DECIMAL_DIG, LANG_DECIMAL_DIG }
    };
    int32_t failures = 0;
    size_t i;

    for (i = 0U; i < (sizeof(values) / sizeof(values[0])); i++) {
        failures += lang_check(values[i].name,
                               values[i].got == values[i].want);
    }
    failures += lang_check("SRQ_LIBC_LANG_002: FLT_ROUNDS", FLT_ROUNDS == 1);
    return failures;
}

/*
 * The limits of the floating-point types: each is the last number with its
 * property. The operands are volatile, so that the program computes.
 */
static int32_t lang_floats(void)
{
    static const volatile float f_max = FLT_MAX;
    static const volatile float f_min = FLT_MIN;
    static const volatile float f_least = FLT_TRUE_MIN;
    static const volatile float f_epsilon = FLT_EPSILON;
    static const volatile double d_max = DBL_MAX;
    static const volatile double d_min = DBL_MIN;
    static const volatile double d_least = DBL_TRUE_MIN;
    static const volatile double d_epsilon = DBL_EPSILON;
    static const volatile long double l_max = LDBL_MAX;
    static const volatile long double l_min = LDBL_MIN;
    static const volatile long double l_least = LDBL_TRUE_MIN;
    static const volatile long double l_epsilon = LDBL_EPSILON;
    int32_t failures = 0;

    /* The next number above the greatest one is an infinity. */
    failures += lang_check("SRQ_LIBC_LANG_001: FLT_MAX",
                           ((f_max * (1.0F + f_epsilon)) > f_max) &&
                           ((f_max * (1.0F + f_epsilon)) == (f_max * 2.0F)));
    failures += lang_check("SRQ_LIBC_LANG_001: DBL_MAX",
                           ((d_max * (1.0 + d_epsilon)) > d_max) &&
                           ((d_max * (1.0 + d_epsilon)) == (d_max * 2.0)));
    failures += lang_check("SRQ_LIBC_LANG_001: LDBL_MAX",
                           ((l_max * (1.0L + l_epsilon)) > l_max) &&
                           ((l_max * (1.0L + l_epsilon)) == (l_max * 2.0L)));
    /* The least normal number is as many times the least one as 1 epsilon. */
    failures += lang_check("SRQ_LIBC_LANG_001: FLT_MIN",
                           (f_min * f_epsilon) == f_least);
    failures += lang_check("SRQ_LIBC_LANG_001: DBL_MIN",
                           (d_min * d_epsilon) == d_least);
    failures += lang_check("SRQ_LIBC_LANG_001: LDBL_MIN",
                           (l_min * l_epsilon) == l_least);
    /* Half of the least positive number is 0. */
    failures += lang_check("SRQ_LIBC_LANG_001: FLT_TRUE_MIN",
                           (f_least > 0.0F) && ((f_least / 2.0F) == 0.0F));
    failures += lang_check("SRQ_LIBC_LANG_001: DBL_TRUE_MIN",
                           (d_least > 0.0) && ((d_least / 2.0) == 0.0));
    failures += lang_check("SRQ_LIBC_LANG_001: LDBL_TRUE_MIN",
                           (l_least > 0.0L) && ((l_least / 2.0L) == 0.0L));
    /* Half of epsilon added to 1 is rounded off. */
    failures += lang_check("SRQ_LIBC_LANG_001: FLT_EPSILON",
                           ((1.0F + f_epsilon) > 1.0F) &&
                           ((1.0F + (f_epsilon / 2.0F)) == 1.0F));
    failures += lang_check("SRQ_LIBC_LANG_001: DBL_EPSILON",
                           ((1.0 + d_epsilon) > 1.0) &&
                           ((1.0 + (d_epsilon / 2.0)) == 1.0));
    failures += lang_check("SRQ_LIBC_LANG_001: LDBL_EPSILON",
                           ((1.0L + l_epsilon) > 1.0L) &&
                           ((1.0L + (l_epsilon / 2.0L)) == 1.0L));
    return failures;
}

/* The names of the operators of <iso646.h>. */
static int32_t lang_operators(void)
{
    const uint32_t a = 6U;
    const uint32_t b = 3U;
    uint32_t x = a;
    int32_t failures = 0;

    failures += lang_check("SRQ_LIBC_LANG_003: and, or, not, not_eq",
                           ((a > b) and (b > 0U)) and not ((a < b) or (b > a))
                           and (a not_eq b));
    failures += lang_check("SRQ_LIBC_LANG_003: bitand, bitor, xor, compl",
                           ((a bitand b) == 2U) and ((a bitor b) == 7U) and
                           ((a xor b) == 5U) and
                           ((compl a) == 0xfffffff9U));
    x and_eq b;
    failures += lang_check("SRQ_LIBC_LANG_003: and_eq", x == 2U);
    x or_eq 4U;
    failures += lang_check("SRQ_LIBC_LANG_003: or_eq", x == 6U);
    x xor_eq b;
    failures += lang_check("SRQ_LIBC_LANG_003: xor_eq", x == 5U);
    return failures;
}

/*
 * Returns the sum of its count variable arguments of type int, each taken
 * twice: from the list and from a copy that is made after the first one.
 */
static int64_t lang_sum(int32_t count, ...)
{
    va_list list;
    va_list copy;
    int64_t sum;
    int32_t i;

    va_start(list, count);
    sum = (int64_t) va_arg(list, int) * 2;
    va_copy(copy, list);
    for (i = 1; i < count; i++) {
        sum += (int64_t) va_arg(list, int);
    }
    va_end(list);
    for (i = 1; i < count; i++) {
        sum += (int64_t) va_arg(copy, int);
    }
    va_end(copy);
    return sum;
}

/* The other types and macros. */
static int32_t lang_others(void)
{
    static alignas(LANG_ALIGNMENT) char aligned = 'x';
    /* An object with static storage and no initializer: a null pointer. */
    static const void *null;
    const bool converted = (bool) 0x100;
    char text[sizeof("-9223372036854775808")];
    int_fast16_t fast16 = 0;
    uint_fast32_t fast32 = 0U;
    int32_t failures = 0;

    failures += lang_check("SRQ_LIBC_LANG_004: alignas",
                           ((uintptr_t) &aligned % LANG_ALIGNMENT) == 0U);
    failures += lang_check("SRQ_LIBC_LANG_004: alignof",
                           (alignof(char) == 1U) &&
                           (alignof(int64_t) == sizeof(int64_t)));
    /* Ten arguments: some are in registers and some on the stack. */
    failures += lang_check("SRQ_LIBC_LANG_005: va_start() ... va_end()",
                           lang_sum(10, 1, -2, 3, -4, 5, -6, 7, -8, 9, 100) ==
                           210);
    failures += lang_check("SRQ_LIBC_LANG_006: bool",
                           (sizeof(bool) == 1U) && converted &&
                           (((uint8_t) converted) == 1U));
    failures += lang_check("SRQ_LIBC_LANG_007: NULL",
                           (null == NULL) &&
                           (sizeof(NULL) == sizeof(void *)));
    failures += lang_check("SRQ_LIBC_LANG_007: offsetof()",
                           (offsetof(lang_offsets_t, first) == 0U) &&
                           (offsetof(lang_offsets_t, second) == 8U) &&
                           (offsetof(lang_offsets_t, third) == 16U) &&
                           (offsetof(lang_offsets_t, fourth) == 20U));
    failures += lang_check("SRQ_LIBC_LANG_007: wchar_t, max_align_t",
                           (sizeof(wchar_t) == sizeof(int32_t)) &&
                           (sizeof(L'x') == sizeof(wchar_t)) &&
                           (alignof(max_align_t) == alignof(long double)) &&
                           (alignof(max_align_t) == 16U));
    failures += lang_check("SRQ_LIBC_LANG_008: in directives",
                           LANG_IN_DIRECTIVES);
    /* <inttypes.h> converts the fast types whole. */
    (void) snprintf(text, sizeof(text), "%" PRIdFAST16, INT_FAST16_MIN);
    failures += lang_check("SRQ_LIBC_LANG_009: PRIdFAST16",
                           strcmp(text, "-9223372036854775808") == 0);
    failures += lang_check("SRQ_LIBC_LANG_009: SCNdFAST16, SCNxFAST32",
                           (sscanf("-9223372036854775807 fedcba9876543210",
                                   "%" SCNdFAST16 " %" SCNxFAST32, &fast16,
                                   &fast32) == 2) &&
                           (fast16 == INT64_C(-9223372036854775807)) &&
                           (fast32 == UINT64_C(0xfedcba9876543210)));
    failures += lang_check("SRQ_LIBC_LANG_010: noreturn",
                           strcmp(LANG_TEXT(noreturn), "_Noreturn") == 0);
    return failures;
}

int32_t lang_test(void)
{
    int32_t failures = 0;

    failures += lang_types();
    failures += lang_limits();
    failures += lang_values();
    failures += lang_floats();
    failures += lang_operators();
    failures += lang_others();
    return failures;
}
