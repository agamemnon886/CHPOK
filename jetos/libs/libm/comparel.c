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
 * The comparisons of two long doubles without an exception for a quiet NaN, for
 * the macros isgreater(), isgreaterequal(), isless(), islessequal() and
 * islessgreater() of <math.h>. Each function first tests whether its arguments
 * are unordered, and compares them only if they are not: where long double is
 * compared by functions (binary128 on arm64), not every compiler has a built-in
 * comparison that raises no exception.
 */

/**
 * @file
 * @p{__isgreaterl()}, @p{__isgreaterequall()}, @p{__islessl()},
 * @p{__islessequall()} and @p{__islessgreaterl()} of libm, which the comparison
 * macros of <math.h> call for a long double.
 */

#include <math.h>

/**
 * @funcname __isgreaterl
 *
 * @description
 * Tells whether a long double, @p x, is greater than another, @p y, without
 * raising the invalid floating-point exception for a quiet NaN. The macro
 * isgreater() of <math.h> calls it if one of its arguments is a long double.
 *
 * @params
 * @table
 * @row{x, long double, [in] The first number.}
 * @row{y, long double, [in] The second number.}
 * @endtable
 *
 * @return 1 if @p x is greater than @p y, 0 if it is not or if one of them is a
 * NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISGREATERL_01}: If neither @p x nor @p y is a
 *   NaN and @p x is greater than @p y, @p{__isgreaterl()} shall return 1 and
 *   raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISGREATERL_02}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISGREATERL_02}: If neither @p x nor @p y is a
 *   NaN and @p x is not greater than @p y, @p{__isgreaterl()} shall return 0
 *   and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISGREATERL_03}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISGREATERL_03}: If @p x or @p y is a NaN and
 *   neither is a signaling NaN, @p{__isgreaterl()} shall return 0 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISGREATERL_01}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISGREATERL_04}: If @p x or @p y is a signaling
 *   NaN, @p{__isgreaterl()} shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISGREATERL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COMPAREL___ISGREATERL_01}: If @p{isunordered(x, y)} is not
 *   0, @p{__isgreaterl()} shall return 0 without evaluating @p{x > y}, so that
 *   the only exception is that of @p{isunordered(x, y)}: @p{FE_INVALID} for a
 *   signaling NaN.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISGREATERL_03,
 *     HLRQ_LIBM_COMPAREL___ISGREATERL_04}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISGREATERL_02}: If @p{isunordered(x, y)} is 0
 *   and @p{x > y} is true, @p{__isgreaterl()} shall return 1.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISGREATERL_01}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISGREATERL_03}: If @p{isunordered(x, y)} is 0
 *   and @p{x > y} is false, @p{__isgreaterl()} shall return 0.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISGREATERL_02}
 *
 * @design
 * 1. Set @p result to 0. @llrref{LLRQ_LIBM_COMPAREL___ISGREATERL_01}
 * 2. If @p{isunordered(x, y)} is equal to 0:
 *    @llrref{LLRQ_LIBM_COMPAREL___ISGREATERL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISGREATERL_03}
 *    1. If @p{x > y} is true: @llrref{LLRQ_LIBM_COMPAREL___ISGREATERL_02}
 *       1. Set @p result to 1.
 *    2. Otherwise: @llrref{LLRQ_LIBM_COMPAREL___ISGREATERL_03}
 *       1. Set @p result to 0.
 * 3. Return @p result. @llrref{LLRQ_LIBM_COMPAREL___ISGREATERL_01},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISGREATERL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISGREATERL_03}
 *
 * @calls
 * None.
 */
int __isgreaterl(long double x, long double y)
{
    int result = 0;

    if (isunordered(x, y) == 0) {
        if (x > y) {
            result = 1;
        } else {
            result = 0;
        }
    }
    return result;
}

/**
 * @funcname __isgreaterequall
 *
 * @description
 * Tells whether a long double, @p x, is greater than or equal to another, @p y,
 * without raising the invalid floating-point exception for a quiet NaN. The
 * macro isgreaterequal() of <math.h> calls it if one of its arguments is a long
 * double.
 *
 * @params
 * @table
 * @row{x, long double, [in] The first number.}
 * @row{y, long double, [in] The second number.}
 * @endtable
 *
 * @return 1 if @p x is greater than or equal to @p y, 0 if it is not or if one
 * of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISGREATEREQUALL_01}: If neither @p x nor @p y
 *   is a NaN and @p x is greater than or equal to @p y, @p{__isgreaterequall()}
 *   shall return 1 and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_02}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISGREATEREQUALL_02}: If neither @p x nor @p y
 *   is a NaN and @p x is not greater than or equal to @p y,
 *   @p{__isgreaterequall()} shall return 0 and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_03}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISGREATEREQUALL_03}: If @p x or @p y is a NaN
 *   and neither is a signaling NaN, @p{__isgreaterequall()} shall return 0 and
 *   raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_01}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISGREATEREQUALL_04}: If @p x or @p y is a
 *   signaling NaN, @p{__isgreaterequall()} shall return 0 and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_01}: If @p{isunordered(x, y)}
 *   is not 0, @p{__isgreaterequall()} shall return 0 without evaluating
 *   @p{x >= y}, so that the only exception is that of @p{isunordered(x, y)}:
 *   @p{FE_INVALID} for a signaling NaN.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISGREATEREQUALL_03,
 *     HLRQ_LIBM_COMPAREL___ISGREATEREQUALL_04}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_02}: If @p{isunordered(x, y)}
 *   is 0 and @p{x >= y} is true, @p{__isgreaterequall()} shall return 1.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISGREATEREQUALL_01}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_03}: If @p{isunordered(x, y)}
 *   is 0 and @p{x >= y} is false, @p{__isgreaterequall()} shall return 0.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISGREATEREQUALL_02}
 *
 * @design
 * 1. Set @p result to 0. @llrref{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_01}
 * 2. If @p{isunordered(x, y)} is equal to 0:
 *    @llrref{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_03}
 *    1. If @p{x >= y} is true: @llrref{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_02}
 *       1. Set @p result to 1.
 *    2. Otherwise: @llrref{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_03}
 *       1. Set @p result to 0.
 * 3. Return @p result. @llrref{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_01},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISGREATEREQUALL_03}
 *
 * @calls
 * None.
 */
int __isgreaterequall(long double x, long double y)
{
    int result = 0;

    if (isunordered(x, y) == 0) {
        if (x >= y) {
            result = 1;
        } else {
            result = 0;
        }
    }
    return result;
}

/**
 * @funcname __islessl
 *
 * @description
 * Tells whether a long double, @p x, is less than another, @p y, without
 * raising the invalid floating-point exception for a quiet NaN. The macro
 * isless() of <math.h> calls it if one of its arguments is a long double.
 *
 * @params
 * @table
 * @row{x, long double, [in] The first number.}
 * @row{y, long double, [in] The second number.}
 * @endtable
 *
 * @return 1 if @p x is less than @p y, 0 if it is not or if one of them is a
 * NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSL_01}: If neither @p x nor @p y is a NaN
 *   and @p x is less than @p y, @p{__islessl()} shall return 1 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSL_02}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSL_02}: If neither @p x nor @p y is a NaN
 *   and @p x is not less than @p y, @p{__islessl()} shall return 0 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSL_03}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSL_03}: If @p x or @p y is a NaN and
 *   neither is a signaling NaN, @p{__islessl()} shall return 0 and raise no
 *   floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSL_01}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSL_04}: If @p x or @p y is a signaling
 *   NaN, @p{__islessl()} shall return 0 and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COMPAREL___ISLESSL_01}: If @p{isunordered(x, y)} is not 0,
 *   @p{__islessl()} shall return 0 without evaluating @p{x < y}, so that the
 *   only exception is that of @p{isunordered(x, y)}: @p{FE_INVALID} for a
 *   signaling NaN.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISLESSL_03,
 *     HLRQ_LIBM_COMPAREL___ISLESSL_04}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISLESSL_02}: If @p{isunordered(x, y)} is 0 and
 *   @p{x < y} is true, @p{__islessl()} shall return 1.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISLESSL_01}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISLESSL_03}: If @p{isunordered(x, y)} is 0 and
 *   @p{x < y} is false, @p{__islessl()} shall return 0.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISLESSL_02}
 *
 * @design
 * 1. Set @p result to 0. @llrref{LLRQ_LIBM_COMPAREL___ISLESSL_01}
 * 2. If @p{isunordered(x, y)} is equal to 0:
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSL_03}
 *    1. If @p{x < y} is true: @llrref{LLRQ_LIBM_COMPAREL___ISLESSL_02}
 *       1. Set @p result to 1.
 *    2. Otherwise: @llrref{LLRQ_LIBM_COMPAREL___ISLESSL_03}
 *       1. Set @p result to 0.
 * 3. Return @p result. @llrref{LLRQ_LIBM_COMPAREL___ISLESSL_01},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSL_03}
 *
 * @calls
 * None.
 */
int __islessl(long double x, long double y)
{
    int result = 0;

    if (isunordered(x, y) == 0) {
        if (x < y) {
            result = 1;
        } else {
            result = 0;
        }
    }
    return result;
}

/**
 * @funcname __islessequall
 *
 * @description
 * Tells whether a long double, @p x, is less than or equal to another, @p y,
 * without raising the invalid floating-point exception for a quiet NaN. The
 * macro islessequal() of <math.h> calls it if one of its arguments is a long
 * double.
 *
 * @params
 * @table
 * @row{x, long double, [in] The first number.}
 * @row{y, long double, [in] The second number.}
 * @endtable
 *
 * @return 1 if @p x is less than or equal to @p y, 0 if it is not or if one of
 * them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSEQUALL_01}: If neither @p x nor @p y is a
 *   NaN and @p x is less than or equal to @p y, @p{__islessequall()} shall
 *   return 1 and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_02}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSEQUALL_02}: If neither @p x nor @p y is a
 *   NaN and @p x is not less than or equal to @p y, @p{__islessequall()} shall
 *   return 0 and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_03}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSEQUALL_03}: If @p x or @p y is a NaN and
 *   neither is a signaling NaN, @p{__islessequall()} shall return 0 and raise
 *   no floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_01}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSEQUALL_04}: If @p x or @p y is a
 *   signaling NaN, @p{__islessequall()} shall return 0 and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_01}: If @p{isunordered(x, y)} is
 *   not 0, @p{__islessequall()} shall return 0 without evaluating @p{x <= y},
 *   so that the only exception is that of @p{isunordered(x, y)}: @p{FE_INVALID}
 *   for a signaling NaN.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISLESSEQUALL_03,
 *     HLRQ_LIBM_COMPAREL___ISLESSEQUALL_04}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_02}: If @p{isunordered(x, y)} is 0
 *   and @p{x <= y} is true, @p{__islessequall()} shall return 1.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISLESSEQUALL_01}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_03}: If @p{isunordered(x, y)} is 0
 *   and @p{x <= y} is false, @p{__islessequall()} shall return 0.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISLESSEQUALL_02}
 *
 * @design
 * 1. Set @p result to 0. @llrref{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_01}
 * 2. If @p{isunordered(x, y)} is equal to 0:
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_03}
 *    1. If @p{x <= y} is true: @llrref{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_02}
 *       1. Set @p result to 1.
 *    2. Otherwise: @llrref{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_03}
 *       1. Set @p result to 0.
 * 3. Return @p result. @llrref{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_01},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSEQUALL_03}
 *
 * @calls
 * None.
 */
int __islessequall(long double x, long double y)
{
    int result = 0;

    if (isunordered(x, y) == 0) {
        if (x <= y) {
            result = 1;
        } else {
            result = 0;
        }
    }
    return result;
}

/**
 * @funcname __islessgreaterl
 *
 * @description
 * Tells whether a long double, @p x, is less than or greater than another,
 * @p y, without raising the invalid floating-point exception for a quiet NaN.
 * The macro islessgreater() of <math.h> calls it if one of its arguments is a
 * long double.
 *
 * @params
 * @table
 * @row{x, long double, [in] The first number.}
 * @row{y, long double, [in] The second number.}
 * @endtable
 *
 * @return 1 if @p x is less than or greater than @p y, 0 if it is not or if one
 * of them is a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSGREATERL_01}: If neither @p x nor @p y is
 *   a NaN and @p x is less than or greater than @p y, @p{__islessgreaterl()}
 *   shall return 1 and raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_02}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSGREATERL_02}: If neither @p x nor @p y is
 *   a NaN and @p x is not less than or greater than @p y,
 *   @p{__islessgreaterl()} shall return 0 and raise no floating-point
 *   exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_03}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSGREATERL_03}: If @p x or @p y is a NaN
 *   and neither is a signaling NaN, @p{__islessgreaterl()} shall return 0 and
 *   raise no floating-point exception.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_01}
 * - @hlrid{HLRQ_LIBM_COMPAREL___ISLESSGREATERL_04}: If @p x or @p y is a
 *   signaling NaN, @p{__islessgreaterl()} shall return 0 and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_CLASS_007}
 *   @traces_to{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_01}: If @p{isunordered(x, y)} is
 *   not 0, @p{__islessgreaterl()} shall return 0 without evaluating @p{x != y},
 *   so that the only exception is that of @p{isunordered(x, y)}: @p{FE_INVALID}
 *   for a signaling NaN.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISLESSGREATERL_03,
 *     HLRQ_LIBM_COMPAREL___ISLESSGREATERL_04}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_02}: If @p{isunordered(x, y)} is
 *   0 and @p{x != y} is true, @p{__islessgreaterl()} shall return 1.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISLESSGREATERL_01}
 * - @llrid{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_03}: If @p{isunordered(x, y)} is
 *   0 and @p{x != y} is false, @p{__islessgreaterl()} shall return 0.
 *   @traced_from{HLRQ_LIBM_COMPAREL___ISLESSGREATERL_02}
 *
 * @design
 * 1. Set @p result to 0. @llrref{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_01}
 * 2. If @p{isunordered(x, y)} is equal to 0:
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_03}
 *    1. If @p{x != y} is true: @llrref{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_02}
 *       1. Set @p result to 1.
 *    2. Otherwise: @llrref{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_03}
 *       1. Set @p result to 0.
 * 3. Return @p result. @llrref{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_01},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_02},
 *    @llrref{LLRQ_LIBM_COMPAREL___ISLESSGREATERL_03}
 *
 * @calls
 * None.
 */
int __islessgreaterl(long double x, long double y)
{
    int result = 0;

    if (isunordered(x, y) == 0) {
        if (x != y) {
            result = 1;
        } else {
            result = 0;
        }
    }
    return result;
}
