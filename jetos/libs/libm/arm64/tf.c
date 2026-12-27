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
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The functions that the compiler calls to compare two long doubles on arm64,
 * which has no instruction for binary128 numbers. Their names and the meaning
 * of the values that they return are those of the interface between the
 * compiler and its run-time library; the comparisons themselves are those of
 * Berkeley SoftFloat 3e (softfloat/f128.c).
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this file): the compiler
 * calls these functions by these names, which are reserved for the
 * implementation; libm is that implementation.
 */

/**
 * @file
 * The functions that the compiler calls for the comparisons of long double on
 * arm64: libm.
 */

#include <stdbool.h>
#include <stdint.h>

#include "softfloat/softfloat.h"

/**
 * @funcname __eqtf2
 *
 * @description
 * Compares two binary128 numbers for the operator == of long double, which
 * arm64 has no instruction for: the compiler compares the value returned with
 * 0. Only a signaling NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return 0 if @p a is equal to @p b (zeros are equal whatever their signs), 1
 * if it is not or if one of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TF___EQTF2_01}: If neither @p a nor @p b is a NaN and @p a
 *   is equal to @p b, @p{__eqtf2()} shall return 0 and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___EQTF2_01, LLRQ_LIBM_TF___EQTF2_02}
 * - @hlrid{HLRQ_LIBM_TF___EQTF2_02}: If neither @p a nor @p b is a NaN and @p a
 *   is not equal to @p b, @p{__eqtf2()} shall return 1 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___EQTF2_01, LLRQ_LIBM_TF___EQTF2_03}
 * - @hlrid{HLRQ_LIBM_TF___EQTF2_03}: If @p a or @p b is a NaN and neither is a
 *   signaling NaN, @p{__eqtf2()} shall return 1 and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___EQTF2_01, LLRQ_LIBM_TF___EQTF2_03}
 * - @hlrid{HLRQ_LIBM_TF___EQTF2_04}: If @p a or @p b is a signaling NaN,
 *   @p{__eqtf2()} shall return 1 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___EQTF2_01, LLRQ_LIBM_TF___EQTF2_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TF___EQTF2_01}: @p{__eqtf2()} shall call
 *   @p{__sf_f128_eq()} once with @p a and @p b.
 *   @traced_from{HLRQ_LIBM_TF___EQTF2_01, HLRQ_LIBM_TF___EQTF2_02,
 *     HLRQ_LIBM_TF___EQTF2_03, HLRQ_LIBM_TF___EQTF2_04}
 * - @llrid{LLRQ_LIBM_TF___EQTF2_02}: If @p{__sf_f128_eq()} returns true,
 *   @p{__eqtf2()} shall return 0.
 *   @traced_from{HLRQ_LIBM_TF___EQTF2_01}
 * - @llrid{LLRQ_LIBM_TF___EQTF2_03}: If @p{__sf_f128_eq()} returns false,
 *   @p{__eqtf2()} shall return 1.
 *   @traced_from{HLRQ_LIBM_TF___EQTF2_02, HLRQ_LIBM_TF___EQTF2_03,
 *     HLRQ_LIBM_TF___EQTF2_04}
 *
 * @design
 * 1. If @p{__sf_f128_eq(a, b)} is true: @llrref{LLRQ_LIBM_TF___EQTF2_01},
 *    @llrref{LLRQ_LIBM_TF___EQTF2_02}
 *    1. Return @p 0.
 * 2. Otherwise: @llrref{LLRQ_LIBM_TF___EQTF2_01},
 *    @llrref{LLRQ_LIBM_TF___EQTF2_03}
 *    1. Return @p 1.
 *
 * @calls
 * - `__sf_f128_eq()`
 */
int32_t __eqtf2(float128_t a, float128_t b)
{
    if (__sf_f128_eq(a, b)) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @funcname __netf2
 *
 * @description
 * Compares two binary128 numbers for the operator != of long double, which
 * arm64 has no instruction for: the compiler compares the value returned with
 * 0. Only a signaling NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return 0 if @p a is equal to @p b (zeros are equal whatever their signs), 1
 * if it is not or if one of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TF___NETF2_01}: If neither @p a nor @p b is a NaN and @p a
 *   is equal to @p b, @p{__netf2()} shall return 0 and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___NETF2_01, LLRQ_LIBM_TF___NETF2_02}
 * - @hlrid{HLRQ_LIBM_TF___NETF2_02}: If neither @p a nor @p b is a NaN and @p a
 *   is not equal to @p b, @p{__netf2()} shall return 1 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___NETF2_01, LLRQ_LIBM_TF___NETF2_03}
 * - @hlrid{HLRQ_LIBM_TF___NETF2_03}: If @p a or @p b is a NaN and neither is a
 *   signaling NaN, @p{__netf2()} shall return 1 and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___NETF2_01, LLRQ_LIBM_TF___NETF2_03}
 * - @hlrid{HLRQ_LIBM_TF___NETF2_04}: If @p a or @p b is a signaling NaN,
 *   @p{__netf2()} shall return 1 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___NETF2_01, LLRQ_LIBM_TF___NETF2_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TF___NETF2_01}: @p{__netf2()} shall call
 *   @p{__sf_f128_eq()} once with @p a and @p b.
 *   @traced_from{HLRQ_LIBM_TF___NETF2_01, HLRQ_LIBM_TF___NETF2_02,
 *     HLRQ_LIBM_TF___NETF2_03, HLRQ_LIBM_TF___NETF2_04}
 * - @llrid{LLRQ_LIBM_TF___NETF2_02}: If @p{__sf_f128_eq()} returns true,
 *   @p{__netf2()} shall return 0.
 *   @traced_from{HLRQ_LIBM_TF___NETF2_01}
 * - @llrid{LLRQ_LIBM_TF___NETF2_03}: If @p{__sf_f128_eq()} returns false,
 *   @p{__netf2()} shall return 1.
 *   @traced_from{HLRQ_LIBM_TF___NETF2_02, HLRQ_LIBM_TF___NETF2_03,
 *     HLRQ_LIBM_TF___NETF2_04}
 *
 * @design
 * 1. If @p{__sf_f128_eq(a, b)} is true: @llrref{LLRQ_LIBM_TF___NETF2_01},
 *    @llrref{LLRQ_LIBM_TF___NETF2_02}
 *    1. Return @p 0.
 * 2. Otherwise: @llrref{LLRQ_LIBM_TF___NETF2_01},
 *    @llrref{LLRQ_LIBM_TF___NETF2_03}
 *    1. Return @p 1.
 *
 * @calls
 * - `__sf_f128_eq()`
 */
int32_t __netf2(float128_t a, float128_t b)
{
    if (__sf_f128_eq(a, b)) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @funcname __lttf2
 *
 * @description
 * Compares two binary128 numbers for the operator @p{<} of long double, which
 * arm64 has no instruction for: @p a is less than @p b if and only if the value
 * returned is less than 0. Any NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return -1 if @p a is less than @p b (zeros are equal whatever their signs),
 * 0 if it is not or if one of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TF___LTTF2_01}: If neither @p a nor @p b is a NaN and @p a
 *   is less than @p b, @p{__lttf2()} shall return -1 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___LTTF2_01, LLRQ_LIBM_TF___LTTF2_02}
 * - @hlrid{HLRQ_LIBM_TF___LTTF2_02}: If neither @p a nor @p b is a NaN and @p a
 *   is greater than or equal to @p b, @p{__lttf2()} shall return 0 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___LTTF2_01, LLRQ_LIBM_TF___LTTF2_03}
 * - @hlrid{HLRQ_LIBM_TF___LTTF2_03}: If @p a or @p b is a NaN, quiet or
 *   signaling, @p{__lttf2()} shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___LTTF2_01, LLRQ_LIBM_TF___LTTF2_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TF___LTTF2_01}: @p{__lttf2()} shall call
 *   @p{__sf_f128_lt()} once with @p a and @p b, in this order.
 *   @traced_from{HLRQ_LIBM_TF___LTTF2_01, HLRQ_LIBM_TF___LTTF2_02,
 *     HLRQ_LIBM_TF___LTTF2_03}
 * - @llrid{LLRQ_LIBM_TF___LTTF2_02}: If @p{__sf_f128_lt()} returns true,
 *   @p{__lttf2()} shall return -1.
 *   @traced_from{HLRQ_LIBM_TF___LTTF2_01}
 * - @llrid{LLRQ_LIBM_TF___LTTF2_03}: If @p{__sf_f128_lt()} returns false,
 *   @p{__lttf2()} shall return 0.
 *   @traced_from{HLRQ_LIBM_TF___LTTF2_02, HLRQ_LIBM_TF___LTTF2_03}
 *
 * @design
 * 1. If @p{__sf_f128_lt(a, b)} is true: @llrref{LLRQ_LIBM_TF___LTTF2_01},
 *    @llrref{LLRQ_LIBM_TF___LTTF2_02}
 *    1. Return @p -1.
 * 2. Otherwise: @llrref{LLRQ_LIBM_TF___LTTF2_01},
 *    @llrref{LLRQ_LIBM_TF___LTTF2_03}
 *    1. Return @p 0.
 *
 * @calls
 * - `__sf_f128_lt()`
 */
int32_t __lttf2(float128_t a, float128_t b)
{
    if (__sf_f128_lt(a, b)) {
        return -1;
    } else {
        return 0;
    }
}

/**
 * @funcname __letf2
 *
 * @description
 * Compares two binary128 numbers for the operator @p{<=} of long double, which
 * arm64 has no instruction for: @p a is less than or equal to @p b if and only
 * if the value returned is less than or equal to 0. Any NaN is an invalid
 * operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return 0 if @p a is less than or equal to @p b (zeros are equal whatever
 * their signs), 1 if it is not or if one of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TF___LETF2_01}: If neither @p a nor @p b is a NaN and @p a
 *   is less than or equal to @p b, @p{__letf2()} shall return 0 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___LETF2_01, LLRQ_LIBM_TF___LETF2_02}
 * - @hlrid{HLRQ_LIBM_TF___LETF2_02}: If neither @p a nor @p b is a NaN and @p a
 *   is greater than @p b, @p{__letf2()} shall return 1 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___LETF2_01, LLRQ_LIBM_TF___LETF2_03}
 * - @hlrid{HLRQ_LIBM_TF___LETF2_03}: If @p a or @p b is a NaN, quiet or
 *   signaling, @p{__letf2()} shall return 1 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___LETF2_01, LLRQ_LIBM_TF___LETF2_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TF___LETF2_01}: @p{__letf2()} shall call
 *   @p{__sf_f128_le()} once with @p a and @p b, in this order.
 *   @traced_from{HLRQ_LIBM_TF___LETF2_01, HLRQ_LIBM_TF___LETF2_02,
 *     HLRQ_LIBM_TF___LETF2_03}
 * - @llrid{LLRQ_LIBM_TF___LETF2_02}: If @p{__sf_f128_le()} returns true,
 *   @p{__letf2()} shall return 0.
 *   @traced_from{HLRQ_LIBM_TF___LETF2_01}
 * - @llrid{LLRQ_LIBM_TF___LETF2_03}: If @p{__sf_f128_le()} returns false,
 *   @p{__letf2()} shall return 1.
 *   @traced_from{HLRQ_LIBM_TF___LETF2_02, HLRQ_LIBM_TF___LETF2_03}
 *
 * @design
 * 1. If @p{__sf_f128_le(a, b)} is true: @llrref{LLRQ_LIBM_TF___LETF2_01},
 *    @llrref{LLRQ_LIBM_TF___LETF2_02}
 *    1. Return @p 0.
 * 2. Otherwise: @llrref{LLRQ_LIBM_TF___LETF2_01},
 *    @llrref{LLRQ_LIBM_TF___LETF2_03}
 *    1. Return @p 1.
 *
 * @calls
 * - `__sf_f128_le()`
 */
int32_t __letf2(float128_t a, float128_t b)
{
    if (__sf_f128_le(a, b)) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @funcname __gttf2
 *
 * @description
 * Compares two binary128 numbers for the operator @p{>} of long double, which
 * arm64 has no instruction for: @p a is greater than @p b if and only if the
 * value returned is greater than 0. Any NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return 1 if @p a is greater than @p b (zeros are equal whatever their
 * signs), 0 if it is not or if one of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TF___GTTF2_01}: If neither @p a nor @p b is a NaN and @p a
 *   is greater than @p b, @p{__gttf2()} shall return 1 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___GTTF2_01, LLRQ_LIBM_TF___GTTF2_02}
 * - @hlrid{HLRQ_LIBM_TF___GTTF2_02}: If neither @p a nor @p b is a NaN and @p a
 *   is less than or equal to @p b, @p{__gttf2()} shall return 0 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___GTTF2_01, LLRQ_LIBM_TF___GTTF2_03}
 * - @hlrid{HLRQ_LIBM_TF___GTTF2_03}: If @p a or @p b is a NaN, quiet or
 *   signaling, @p{__gttf2()} shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___GTTF2_01, LLRQ_LIBM_TF___GTTF2_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TF___GTTF2_01}: @p{__gttf2()} shall call
 *   @p{__sf_f128_lt()} once with @p b and @p a, in this order.
 *   @traced_from{HLRQ_LIBM_TF___GTTF2_01, HLRQ_LIBM_TF___GTTF2_02,
 *     HLRQ_LIBM_TF___GTTF2_03}
 * - @llrid{LLRQ_LIBM_TF___GTTF2_02}: If @p{__sf_f128_lt()} returns true,
 *   @p{__gttf2()} shall return 1.
 *   @traced_from{HLRQ_LIBM_TF___GTTF2_01}
 * - @llrid{LLRQ_LIBM_TF___GTTF2_03}: If @p{__sf_f128_lt()} returns false,
 *   @p{__gttf2()} shall return 0.
 *   @traced_from{HLRQ_LIBM_TF___GTTF2_02, HLRQ_LIBM_TF___GTTF2_03}
 *
 * @design
 * 1. If @p{__sf_f128_lt(b, a)} is true: @llrref{LLRQ_LIBM_TF___GTTF2_01},
 *    @llrref{LLRQ_LIBM_TF___GTTF2_02}
 *    1. Return @p 1.
 * 2. Otherwise: @llrref{LLRQ_LIBM_TF___GTTF2_01},
 *    @llrref{LLRQ_LIBM_TF___GTTF2_03}
 *    1. Return @p 0.
 *
 * @calls
 * - `__sf_f128_lt()`
 */
int32_t __gttf2(float128_t a, float128_t b)
{
    if (__sf_f128_lt(b, a)) {
        return 1;
    } else {
        return 0;
    }
}

/**
 * @funcname __getf2
 *
 * @description
 * Compares two binary128 numbers for the operator @p{>=} of long double, which
 * arm64 has no instruction for: @p a is greater than or equal to @p b if and
 * only if the value returned is greater than or equal to 0. Any NaN is an
 * invalid operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return 0 if @p a is greater than or equal to @p b (zeros are equal whatever
 * their signs), -1 if it is not or if one of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TF___GETF2_01}: If neither @p a nor @p b is a NaN and @p a
 *   is greater than or equal to @p b, @p{__getf2()} shall return 0 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___GETF2_01, LLRQ_LIBM_TF___GETF2_02}
 * - @hlrid{HLRQ_LIBM_TF___GETF2_02}: If neither @p a nor @p b is a NaN and @p a
 *   is less than @p b, @p{__getf2()} shall return -1 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___GETF2_01, LLRQ_LIBM_TF___GETF2_03}
 * - @hlrid{HLRQ_LIBM_TF___GETF2_03}: If @p a or @p b is a NaN, quiet or
 *   signaling, @p{__getf2()} shall return -1 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___GETF2_01, LLRQ_LIBM_TF___GETF2_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TF___GETF2_01}: @p{__getf2()} shall call
 *   @p{__sf_f128_le()} once with @p b and @p a, in this order.
 *   @traced_from{HLRQ_LIBM_TF___GETF2_01, HLRQ_LIBM_TF___GETF2_02,
 *     HLRQ_LIBM_TF___GETF2_03}
 * - @llrid{LLRQ_LIBM_TF___GETF2_02}: If @p{__sf_f128_le()} returns true,
 *   @p{__getf2()} shall return 0.
 *   @traced_from{HLRQ_LIBM_TF___GETF2_01}
 * - @llrid{LLRQ_LIBM_TF___GETF2_03}: If @p{__sf_f128_le()} returns false,
 *   @p{__getf2()} shall return -1.
 *   @traced_from{HLRQ_LIBM_TF___GETF2_02, HLRQ_LIBM_TF___GETF2_03}
 *
 * @design
 * 1. If @p{__sf_f128_le(b, a)} is true: @llrref{LLRQ_LIBM_TF___GETF2_01},
 *    @llrref{LLRQ_LIBM_TF___GETF2_02}
 *    1. Return @p 0.
 * 2. Otherwise: @llrref{LLRQ_LIBM_TF___GETF2_01},
 *    @llrref{LLRQ_LIBM_TF___GETF2_03}
 *    1. Return @p -1.
 *
 * @calls
 * - `__sf_f128_le()`
 */
int32_t __getf2(float128_t a, float128_t b)
{
    if (__sf_f128_le(b, a)) {
        return 0;
    } else {
        return -1;
    }
}

/**
 * @funcname __unordtf2
 *
 * @description
 * Tells whether two binary128 numbers are unordered, that is whether one of
 * them is a NaN, for the macro isunordered() of <math.h> and for the
 * comparisons that the compiler makes with it. A number is a NaN if and only if
 * it is not equal to itself. Only a signaling NaN is an invalid operation.
 *
 * @params
 * @table
 * @row{a, float128_t, [in] The first number.}
 * @row{b, float128_t, [in] The second number.}
 * @endtable
 *
 * @return 1 if @p a or @p b is a NaN, 0 if neither is.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{a_ordered, const bool, Whether @p a is not a NaN}
 * @row{b_ordered, const bool, Whether @p b is not a NaN}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TF___UNORDTF2_01}: If neither @p a nor @p b is a NaN,
 *   @p{__unordtf2()} shall return 0 and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___UNORDTF2_01, LLRQ_LIBM_TF___UNORDTF2_02}
 * - @hlrid{HLRQ_LIBM_TF___UNORDTF2_02}: If @p a or @p b is a NaN and neither is
 *   a signaling NaN, @p{__unordtf2()} shall return 1 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___UNORDTF2_01, LLRQ_LIBM_TF___UNORDTF2_03}
 * - @hlrid{HLRQ_LIBM_TF___UNORDTF2_03}: If @p a or @p b is a signaling NaN,
 *   @p{__unordtf2()} shall return 1 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_TF___UNORDTF2_01, LLRQ_LIBM_TF___UNORDTF2_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TF___UNORDTF2_01}: @p{__unordtf2()} shall call
 *   @p{__sf_f128_eq()} twice, once with @p a as both arguments and then once
 *   with @p b as both arguments, whatever the first call returns.
 *   @traced_from{HLRQ_LIBM_TF___UNORDTF2_01, HLRQ_LIBM_TF___UNORDTF2_02,
 *     HLRQ_LIBM_TF___UNORDTF2_03}
 * - @llrid{LLRQ_LIBM_TF___UNORDTF2_02}: If both calls of @p{__sf_f128_eq()}
 *   return true, @p{__unordtf2()} shall return 0.
 *   @traced_from{HLRQ_LIBM_TF___UNORDTF2_01}
 * - @llrid{LLRQ_LIBM_TF___UNORDTF2_03}: If a call of @p{__sf_f128_eq()} returns
 *   false, @p{__unordtf2()} shall return 1.
 *   @traced_from{HLRQ_LIBM_TF___UNORDTF2_02, HLRQ_LIBM_TF___UNORDTF2_03}
 *
 * @design
 * 1. Call @p{__sf_f128_eq()} with the arguments @p a and @p a, and store the
 *    result in @p a_ordered. @llrref{LLRQ_LIBM_TF___UNORDTF2_01}
 * 2. Call @p{__sf_f128_eq()} with the arguments @p b and @p b, and store the
 *    result in @p b_ordered. @llrref{LLRQ_LIBM_TF___UNORDTF2_01}
 * 3. If @p a_ordered and @p b_ordered are true:
 *    @llrref{LLRQ_LIBM_TF___UNORDTF2_02}
 *    1. Return @p 0.
 * 4. Otherwise: @llrref{LLRQ_LIBM_TF___UNORDTF2_03}
 *    1. Return @p 1.
 *
 * @calls
 * - `__sf_f128_eq()`
 */
int32_t __unordtf2(float128_t a, float128_t b)
{
    const bool a_ordered = __sf_f128_eq(a, a);
    const bool b_ordered = __sf_f128_eq(b, b);

    if (a_ordered && b_ordered) {
        return 0;
    } else {
        return 1;
    }
}
