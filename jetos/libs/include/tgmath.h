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
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_TGMATH_H, so that an application may
 * use every other name.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The <tgmath.h> header of libm (jetos/libs/libm/docs, chapter "Type-generic
 * macros: <tgmath.h>"): for each function of <math.h> that has a parameter of
 * type double, except modf() and the Bessel functions, a macro of the same name
 * that calls the version of the function for float, double or long double. The
 * sizes of its arguments for those parameters choose the version, as in the
 * classification macros of <math.h>: the version for long double if one of them
 * is larger than a double, else the one for double if one is larger than a
 * float, else the one for float. An argument of an integer type counts by its
 * size: an int (the size of a float on x86_64 and arm64) calls the version for
 * float, a long or a long long (the size of a double) the version for double.
 * sizeof gives the sizes without evaluating the arguments, and only the call
 * evaluates them, once. A macro is a conditional expression with a call of each
 * version as an operand, so the value of a macro whose function returns a
 * floating type is a long double: the value that the version called returns,
 * converted exactly. Each branch casts the arguments to the type of its
 * version, so an argument should be an object or a constant: a composite
 * expression would be cast to a wider type in a branch that isn't taken (MISRA
 * C:2025 Rule 10.8), and one with side effects is not allowed in sizeof (Rule
 * 13.6).
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <tgmath.h> header of JetOS's own mathematical library (partitions are built
 * freestanding, without the system one), so it defines the standard names as
 * macros; the macros that choose the version have names reserved to the
 * implementation, so that they take no name of the application. Its include
 * guard is a name reserved for the implementation, so that an application may
 * use every other name.
 *
 * MISRA C:2025 Dir 4.9 deviation (this header): the type-generic macros can't
 * be functions, which have one type for each parameter.
 */
#ifndef _LIBJET_TGMATH_H
#define _LIBJET_TGMATH_H

#include <math.h>

/**
 * @macroname _TG_LDBL
 *
 * @description
 * 1 if the argument @p x of a type-generic macro is larger than a double, 0 if
 * not: the macro then calls the version of its function for long double.
 * @p{sizeof} gives the size without evaluating @p x.
 *
 * @params_macro
 * @row{x, @d{The argument of the macro.}}
 * @endtable
 */
#define _TG_LDBL(x) (sizeof(x) > sizeof(double))

/**
 * @macroname _TG_LDBL2
 *
 * @description
 * 1 if one of the arguments @p x and @p y of a type-generic macro is larger
 * than a double, 0 if not: the macro then calls the version of its function for
 * long double. @p{sizeof} gives the sizes without evaluating the arguments.
 *
 * @params_macro
 * @row{x, @d{The first argument of the macro.}}
 * @row{y, @d{The second argument of the macro.}}
 * @endtable
 */
#define _TG_LDBL2(x, y) (_TG_LDBL(x) || _TG_LDBL(y))

/**
 * @macroname _TG_LDBL3
 *
 * @description
 * 1 if one of the arguments @p x, @p y and @p z of a type-generic macro is
 * larger than a double, 0 if not: the macro then calls the version of its
 * function for long double. @p{sizeof} gives the sizes without evaluating the
 * arguments.
 *
 * @params_macro
 * @row{x, @d{The first argument of the macro.}}
 * @row{y, @d{The second argument of the macro.}}
 * @row{z, @d{The third argument of the macro.}}
 * @endtable
 */
#define _TG_LDBL3(x, y, z) (_TG_LDBL2(x, y) || _TG_LDBL(z))

/**
 * @macroname _TG_DBL
 *
 * @description
 * 1 if the argument @p x of a type-generic macro is larger than a float, 0 if
 * not: if it is not larger than a double either (@p{_TG_LDBL()} is 0), the
 * macro then calls the version of its function for double, else the one for
 * float. @p{sizeof} gives the size without evaluating @p x.
 *
 * @params_macro
 * @row{x, @d{The argument of the macro.}}
 * @endtable
 */
#define _TG_DBL(x) (sizeof(x) > sizeof(float))

/**
 * @macroname _TG_DBL2
 *
 * @description
 * 1 if one of the arguments @p x and @p y of a type-generic macro is larger
 * than a float, 0 if not: if none is larger than a double (@p{_TG_LDBL2()} is
 * 0), the macro then calls the version of its function for double, else the one
 * for float. @p{sizeof} gives the sizes without evaluating the arguments.
 *
 * @params_macro
 * @row{x, @d{The first argument of the macro.}}
 * @row{y, @d{The second argument of the macro.}}
 * @endtable
 */
#define _TG_DBL2(x, y) (_TG_DBL(x) || _TG_DBL(y))

/**
 * @macroname _TG_DBL3
 *
 * @description
 * 1 if one of the arguments @p x, @p y and @p z of a type-generic macro is
 * larger than a float, 0 if not: if none is larger than a double
 * (@p{_TG_LDBL3()} is 0), the macro then calls the version of its function for
 * double, else the one for float. @p{sizeof} gives the sizes without evaluating
 * the arguments.
 *
 * @params_macro
 * @row{x, @d{The first argument of the macro.}}
 * @row{y, @d{The second argument of the macro.}}
 * @row{z, @d{The third argument of the macro.}}
 * @endtable
 */
#define _TG_DBL3(x, y, z) (_TG_DBL2(x, y) || _TG_DBL(z))

/**
 * @macroname acos
 *
 * @description
 * The arc cosine of @p x, as a long double: the value of @p acosl() if @p x is
 * larger than a double, else of @p acos() if it is larger than a float, else of
 * @p acosf(). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define acos(x) (_TG_LDBL(x) ? \
    acosl((long double) (x)) : \
    (_TG_DBL(x) ? \
    acos((double) (x)) : \
    acosf((float) (x))))

/**
 * @macroname asin
 *
 * @description
 * The arc sine of @p x, as a long double: the value of @p asinl() if @p x is
 * larger than a double, else of @p asin() if it is larger than a float, else of
 * @p asinf(). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define asin(x) (_TG_LDBL(x) ? \
    asinl((long double) (x)) : \
    (_TG_DBL(x) ? \
    asin((double) (x)) : \
    asinf((float) (x))))

/**
 * @macroname atan
 *
 * @description
 * The arc tangent of @p x, as a long double: the value of @p atanl() if @p x is
 * larger than a double, else of @p atan() if it is larger than a float, else of
 * @p atanf(). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define atan(x) (_TG_LDBL(x) ? \
    atanl((long double) (x)) : \
    (_TG_DBL(x) ? \
    atan((double) (x)) : \
    atanf((float) (x))))

/**
 * @macroname acosh
 *
 * @description
 * The inverse hyperbolic cosine of @p x, as a long double: the value of
 * @p acoshl() if @p x is larger than a double, else of @p acosh() if it is
 * larger than a float, else of @p acoshf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define acosh(x) (_TG_LDBL(x) ? \
    acoshl((long double) (x)) : \
    (_TG_DBL(x) ? \
    acosh((double) (x)) : \
    acoshf((float) (x))))

/**
 * @macroname asinh
 *
 * @description
 * The inverse hyperbolic sine of @p x, as a long double: the value of
 * @p asinhl() if @p x is larger than a double, else of @p asinh() if it is
 * larger than a float, else of @p asinhf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define asinh(x) (_TG_LDBL(x) ? \
    asinhl((long double) (x)) : \
    (_TG_DBL(x) ? \
    asinh((double) (x)) : \
    asinhf((float) (x))))

/**
 * @macroname atanh
 *
 * @description
 * The inverse hyperbolic tangent of @p x, as a long double: the value of
 * @p atanhl() if @p x is larger than a double, else of @p atanh() if it is
 * larger than a float, else of @p atanhf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define atanh(x) (_TG_LDBL(x) ? \
    atanhl((long double) (x)) : \
    (_TG_DBL(x) ? \
    atanh((double) (x)) : \
    atanhf((float) (x))))

/**
 * @macroname cos
 *
 * @description
 * The cosine of @p x, as a long double: the value of @p cosl() if @p x is
 * larger than a double, else of @p cos() if it is larger than a float, else of
 * @p cosf(). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define cos(x) (_TG_LDBL(x) ? \
    cosl((long double) (x)) : \
    (_TG_DBL(x) ? \
    cos((double) (x)) : \
    cosf((float) (x))))

/**
 * @macroname sin
 *
 * @description
 * The sine of @p x, as a long double: the value of @p sinl() if @p x is larger
 * than a double, else of @p sin() if it is larger than a float, else of
 * @p sinf(). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define sin(x) (_TG_LDBL(x) ? \
    sinl((long double) (x)) : \
    (_TG_DBL(x) ? \
    sin((double) (x)) : \
    sinf((float) (x))))

/**
 * @macroname tan
 *
 * @description
 * The tangent of @p x, as a long double: the value of @p tanl() if @p x is
 * larger than a double, else of @p tan() if it is larger than a float, else of
 * @p tanf(). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define tan(x) (_TG_LDBL(x) ? \
    tanl((long double) (x)) : \
    (_TG_DBL(x) ? \
    tan((double) (x)) : \
    tanf((float) (x))))

/**
 * @macroname cosh
 *
 * @description
 * The hyperbolic cosine of @p x, as a long double: the value of @p coshl() if
 * @p x is larger than a double, else of @p cosh() if it is larger than a float,
 * else of @p coshf(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define cosh(x) (_TG_LDBL(x) ? \
    coshl((long double) (x)) : \
    (_TG_DBL(x) ? \
    cosh((double) (x)) : \
    coshf((float) (x))))

/**
 * @macroname sinh
 *
 * @description
 * The hyperbolic sine of @p x, as a long double: the value of @p sinhl() if
 * @p x is larger than a double, else of @p sinh() if it is larger than a float,
 * else of @p sinhf(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define sinh(x) (_TG_LDBL(x) ? \
    sinhl((long double) (x)) : \
    (_TG_DBL(x) ? \
    sinh((double) (x)) : \
    sinhf((float) (x))))

/**
 * @macroname tanh
 *
 * @description
 * The hyperbolic tangent of @p x, as a long double: the value of @p tanhl() if
 * @p x is larger than a double, else of @p tanh() if it is larger than a float,
 * else of @p tanhf(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define tanh(x) (_TG_LDBL(x) ? \
    tanhl((long double) (x)) : \
    (_TG_DBL(x) ? \
    tanh((double) (x)) : \
    tanhf((float) (x))))

/**
 * @macroname exp
 *
 * @description
 * The base e exponential of @p x, as a long double: the value of @p expl() if
 * @p x is larger than a double, else of @p exp() if it is larger than a float,
 * else of @p expf(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define exp(x) (_TG_LDBL(x) ? \
    expl((long double) (x)) : \
    (_TG_DBL(x) ? \
    exp((double) (x)) : \
    expf((float) (x))))

/**
 * @macroname log
 *
 * @description
 * The natural logarithm of @p x, as a long double: the value of @p logl() if
 * @p x is larger than a double, else of @p log() if it is larger than a float,
 * else of @p logf(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define log(x) (_TG_LDBL(x) ? \
    logl((long double) (x)) : \
    (_TG_DBL(x) ? \
    log((double) (x)) : \
    logf((float) (x))))

/**
 * @macroname pow
 *
 * @description
 * @p x raised to the power @p y, as a long double: the value of @p powl() if
 * @p x or @p y is larger than a double, else of @p pow() if one of them is
 * larger than a float, else of @p powf(). The sizes, which @p{sizeof} gives
 * without evaluating the arguments, choose the function; only the call
 * evaluates each argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define pow(x, y) (_TG_LDBL2(x, y) ? \
    powl((long double) (x), (long double) (y)) : \
    (_TG_DBL2(x, y) ? \
    pow((double) (x), (double) (y)) : \
    powf((float) (x), (float) (y))))

/**
 * @macroname sqrt
 *
 * @description
 * The square root of @p x, as a long double: the value of @p sqrtl() if @p x is
 * larger than a double, else of @p sqrt() if it is larger than a float, else of
 * @p sqrtf(). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define sqrt(x) (_TG_LDBL(x) ? \
    sqrtl((long double) (x)) : \
    (_TG_DBL(x) ? \
    sqrt((double) (x)) : \
    sqrtf((float) (x))))

/**
 * @macroname fabs
 *
 * @description
 * The absolute value of @p x, as a long double: the value of @p fabsl() if @p x
 * is larger than a double, else of @p fabs() if it is larger than a float, else
 * of @p fabsf(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define fabs(x) (_TG_LDBL(x) ? \
    fabsl((long double) (x)) : \
    (_TG_DBL(x) ? \
    fabs((double) (x)) : \
    fabsf((float) (x))))

/**
 * @macroname atan2
 *
 * @description
 * The arc tangent of @p y / @p x, in the quadrant of the point (@p x, @p y), as
 * a long double: the value of @p atan2l() if @p y or @p x is larger than a
 * double, else of @p atan2() if one of them is larger than a float, else of
 * @p atan2f(). The sizes, which @p{sizeof} gives without evaluating the
 * arguments, choose the function; only the call evaluates each argument, once.
 *
 * @params_macro
 * @row{y, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{x, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define atan2(y, x) (_TG_LDBL2(y, x) ? \
    atan2l((long double) (y), (long double) (x)) : \
    (_TG_DBL2(y, x) ? \
    atan2((double) (y), (double) (x)) : \
    atan2f((float) (y), (float) (x))))

/**
 * @macroname cbrt
 *
 * @description
 * The cube root of @p x, as a long double: the value of @p cbrtl() if @p x is
 * larger than a double, else of @p cbrt() if it is larger than a float, else of
 * @p cbrtf(). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define cbrt(x) (_TG_LDBL(x) ? \
    cbrtl((long double) (x)) : \
    (_TG_DBL(x) ? \
    cbrt((double) (x)) : \
    cbrtf((float) (x))))

/**
 * @macroname ceil
 *
 * @description
 * The smallest integral value not less than @p x, as a long double: the value
 * of @p ceill() if @p x is larger than a double, else of @p ceil() if it is
 * larger than a float, else of @p ceilf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define ceil(x) (_TG_LDBL(x) ? \
    ceill((long double) (x)) : \
    (_TG_DBL(x) ? \
    ceil((double) (x)) : \
    ceilf((float) (x))))

/**
 * @macroname copysign
 *
 * @description
 * The magnitude of @p x with the sign of @p y, as a long double: the value of
 * @p copysignl() if @p x or @p y is larger than a double, else of @p copysign()
 * if one of them is larger than a float, else of @p copysignf(). The sizes,
 * which @p{sizeof} gives without evaluating the arguments, choose the function;
 * only the call evaluates each argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define copysign(x, y) (_TG_LDBL2(x, y) ? \
    copysignl((long double) (x), (long double) (y)) : \
    (_TG_DBL2(x, y) ? \
    copysign((double) (x), (double) (y)) : \
    copysignf((float) (x), (float) (y))))

/**
 * @macroname erf
 *
 * @description
 * The error function of @p x, as a long double: the value of @p erfl() if @p x
 * is larger than a double, else of @p erf() if it is larger than a float, else
 * of @p erff(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define erf(x) (_TG_LDBL(x) ? \
    erfl((long double) (x)) : \
    (_TG_DBL(x) ? \
    erf((double) (x)) : \
    erff((float) (x))))

/**
 * @macroname erfc
 *
 * @description
 * The complementary error function of @p x, as a long double: the value of
 * @p erfcl() if @p x is larger than a double, else of @p erfc() if it is larger
 * than a float, else of @p erfcf(). The size, which @p{sizeof} gives without
 * evaluating @p x, chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define erfc(x) (_TG_LDBL(x) ? \
    erfcl((long double) (x)) : \
    (_TG_DBL(x) ? \
    erfc((double) (x)) : \
    erfcf((float) (x))))

/**
 * @macroname exp2
 *
 * @description
 * The base 2 exponential of @p x, as a long double: the value of @p exp2l() if
 * @p x is larger than a double, else of @p exp2() if it is larger than a float,
 * else of @p exp2f(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define exp2(x) (_TG_LDBL(x) ? \
    exp2l((long double) (x)) : \
    (_TG_DBL(x) ? \
    exp2((double) (x)) : \
    exp2f((float) (x))))

/**
 * @macroname expm1
 *
 * @description
 * The base e exponential of @p x, minus 1, as a long double: the value of
 * @p expm1l() if @p x is larger than a double, else of @p expm1() if it is
 * larger than a float, else of @p expm1f(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define expm1(x) (_TG_LDBL(x) ? \
    expm1l((long double) (x)) : \
    (_TG_DBL(x) ? \
    expm1((double) (x)) : \
    expm1f((float) (x))))

/**
 * @macroname fdim
 *
 * @description
 * The positive difference of @p x and @p y: @p x - @p y if @p x is greater than
 * @p y, else +0, as a long double: the value of @p fdiml() if @p x or @p y is
 * larger than a double, else of @p fdim() if one of them is larger than a
 * float, else of @p fdimf(). The sizes, which @p{sizeof} gives without
 * evaluating the arguments, choose the function; only the call evaluates each
 * argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define fdim(x, y) (_TG_LDBL2(x, y) ? \
    fdiml((long double) (x), (long double) (y)) : \
    (_TG_DBL2(x, y) ? \
    fdim((double) (x), (double) (y)) : \
    fdimf((float) (x), (float) (y))))

/**
 * @macroname floor
 *
 * @description
 * The largest integral value not greater than @p x, as a long double: the value
 * of @p floorl() if @p x is larger than a double, else of @p floor() if it is
 * larger than a float, else of @p floorf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define floor(x) (_TG_LDBL(x) ? \
    floorl((long double) (x)) : \
    (_TG_DBL(x) ? \
    floor((double) (x)) : \
    floorf((float) (x))))

/**
 * @macroname fma
 *
 * @description
 * @p x times @p y plus @p z, rounded once, as a long double: the value of
 * @p fmal() if @p x, @p y or @p z is larger than a double, else of @p fma() if
 * one of them is larger than a float, else of @p fmaf(). The sizes, which
 * @p{sizeof} gives without evaluating the arguments, choose the function; only
 * the call evaluates each argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{z, @d{The third argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define fma(x, y, z) (_TG_LDBL3(x, y, z) ? \
    fmal((long double) (x), (long double) (y), (long double) (z)) : \
    (_TG_DBL3(x, y, z) ? \
    fma((double) (x), (double) (y), (double) (z)) : \
    fmaf((float) (x), (float) (y), (float) (z))))

/**
 * @macroname fmax
 *
 * @description
 * The larger of @p x and @p y, as a long double: the value of @p fmaxl() if
 * @p x or @p y is larger than a double, else of @p fmax() if one of them is
 * larger than a float, else of @p fmaxf(). The sizes, which @p{sizeof} gives
 * without evaluating the arguments, choose the function; only the call
 * evaluates each argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define fmax(x, y) (_TG_LDBL2(x, y) ? \
    fmaxl((long double) (x), (long double) (y)) : \
    (_TG_DBL2(x, y) ? \
    fmax((double) (x), (double) (y)) : \
    fmaxf((float) (x), (float) (y))))

/**
 * @macroname fmin
 *
 * @description
 * The smaller of @p x and @p y, as a long double: the value of @p fminl() if
 * @p x or @p y is larger than a double, else of @p fmin() if one of them is
 * larger than a float, else of @p fminf(). The sizes, which @p{sizeof} gives
 * without evaluating the arguments, choose the function; only the call
 * evaluates each argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define fmin(x, y) (_TG_LDBL2(x, y) ? \
    fminl((long double) (x), (long double) (y)) : \
    (_TG_DBL2(x, y) ? \
    fmin((double) (x), (double) (y)) : \
    fminf((float) (x), (float) (y))))

/**
 * @macroname fmod
 *
 * @description
 * The remainder of @p x divided by @p y, with the sign of @p x, as a long
 * double: the value of @p fmodl() if @p x or @p y is larger than a double, else
 * of @p fmod() if one of them is larger than a float, else of @p fmodf(). The
 * sizes, which @p{sizeof} gives without evaluating the arguments, choose the
 * function; only the call evaluates each argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define fmod(x, y) (_TG_LDBL2(x, y) ? \
    fmodl((long double) (x), (long double) (y)) : \
    (_TG_DBL2(x, y) ? \
    fmod((double) (x), (double) (y)) : \
    fmodf((float) (x), (float) (y))))

/**
 * @macroname frexp
 *
 * @description
 * The fraction of @p x, in [1/2, 1), whose exponent is stored at @p e, as a
 * long double: the value of @p frexpl() if @p x is larger than a double, else
 * of @p frexp() if it is larger than a float, else of @p frexpf(). The size,
 * which @p{sizeof} gives without evaluating @p x, chooses the function; only
 * the call evaluates @p x, once. The argument @p e is passed to the function as
 * it is.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{e, @d{The address of an int, where the exponent of @p x is stored.}}
 * @endtable
 */
#define frexp(x, e) (_TG_LDBL(x) ? \
    frexpl((long double) (x), (e)) : \
    (_TG_DBL(x) ? \
    frexp((double) (x), (e)) : \
    frexpf((float) (x), (e))))

/**
 * @macroname hypot
 *
 * @description
 * The square root of the sum of the squares of @p x and @p y, as a long double:
 * the value of @p hypotl() if @p x or @p y is larger than a double, else of
 * @p hypot() if one of them is larger than a float, else of @p hypotf(). The
 * sizes, which @p{sizeof} gives without evaluating the arguments, choose the
 * function; only the call evaluates each argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define hypot(x, y) (_TG_LDBL2(x, y) ? \
    hypotl((long double) (x), (long double) (y)) : \
    (_TG_DBL2(x, y) ? \
    hypot((double) (x), (double) (y)) : \
    hypotf((float) (x), (float) (y))))

/**
 * @macroname ilogb
 *
 * @description
 * The exponent of @p x, as an int: the value of @p ilogbl() if @p x is larger
 * than a double, else of @p ilogb() if it is larger than a float, else of
 * @p ilogbf(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define ilogb(x) (_TG_LDBL(x) ? \
    ilogbl((long double) (x)) : \
    (_TG_DBL(x) ? \
    ilogb((double) (x)) : \
    ilogbf((float) (x))))

/**
 * @macroname ldexp
 *
 * @description
 * @p x times 2 raised to the power @p e, as a long double: the value of
 * @p ldexpl() if @p x is larger than a double, else of @p ldexp() if it is
 * larger than a float, else of @p ldexpf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once. The argument @p e is passed to the function as it is.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{e, @d{The exponent, an int.}}
 * @endtable
 */
#define ldexp(x, e) (_TG_LDBL(x) ? \
    ldexpl((long double) (x), (e)) : \
    (_TG_DBL(x) ? \
    ldexp((double) (x), (e)) : \
    ldexpf((float) (x), (e))))

/**
 * @macroname lgamma
 *
 * @description
 * The natural logarithm of the absolute value of the gamma function of @p x,
 * whose sign is stored in @p{signgam}, as a long double: the value of
 * @p lgammal() if @p x is larger than a double, else of @p lgamma() if it is
 * larger than a float, else of @p lgammaf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define lgamma(x) (_TG_LDBL(x) ? \
    lgammal((long double) (x)) : \
    (_TG_DBL(x) ? \
    lgamma((double) (x)) : \
    lgammaf((float) (x))))

/**
 * @macroname llrint
 *
 * @description
 * @p x rounded to an integer in the current rounding direction, as a long long:
 * the value of @p llrintl() if @p x is larger than a double, else of
 * @p llrint() if it is larger than a float, else of @p llrintf(). The size,
 * which @p{sizeof} gives without evaluating @p x, chooses the function; only
 * the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define llrint(x) (_TG_LDBL(x) ? \
    llrintl((long double) (x)) : \
    (_TG_DBL(x) ? \
    llrint((double) (x)) : \
    llrintf((float) (x))))

/**
 * @macroname llround
 *
 * @description
 * @p x rounded to the nearest integer, halfway cases away from 0, as a long
 * long: the value of @p llroundl() if @p x is larger than a double, else of
 * @p llround() if it is larger than a float, else of @p llroundf(). The size,
 * which @p{sizeof} gives without evaluating @p x, chooses the function; only
 * the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define llround(x) (_TG_LDBL(x) ? \
    llroundl((long double) (x)) : \
    (_TG_DBL(x) ? \
    llround((double) (x)) : \
    llroundf((float) (x))))

/**
 * @macroname log10
 *
 * @description
 * The base 10 logarithm of @p x, as a long double: the value of @p log10l() if
 * @p x is larger than a double, else of @p log10() if it is larger than a
 * float, else of @p log10f(). The size, which @p{sizeof} gives without
 * evaluating @p x, chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define log10(x) (_TG_LDBL(x) ? \
    log10l((long double) (x)) : \
    (_TG_DBL(x) ? \
    log10((double) (x)) : \
    log10f((float) (x))))

/**
 * @macroname log1p
 *
 * @description
 * The natural logarithm of 1 plus @p x, as a long double: the value of
 * @p log1pl() if @p x is larger than a double, else of @p log1p() if it is
 * larger than a float, else of @p log1pf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define log1p(x) (_TG_LDBL(x) ? \
    log1pl((long double) (x)) : \
    (_TG_DBL(x) ? \
    log1p((double) (x)) : \
    log1pf((float) (x))))

/**
 * @macroname log2
 *
 * @description
 * The base 2 logarithm of @p x, as a long double: the value of @p log2l() if
 * @p x is larger than a double, else of @p log2() if it is larger than a float,
 * else of @p log2f(). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define log2(x) (_TG_LDBL(x) ? \
    log2l((long double) (x)) : \
    (_TG_DBL(x) ? \
    log2((double) (x)) : \
    log2f((float) (x))))

/**
 * @macroname logb
 *
 * @description
 * The exponent of @p x, as a long double: the value of @p logbl() if @p x is
 * larger than a double, else of @p logb() if it is larger than a float, else of
 * @p logbf(). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define logb(x) (_TG_LDBL(x) ? \
    logbl((long double) (x)) : \
    (_TG_DBL(x) ? \
    logb((double) (x)) : \
    logbf((float) (x))))

/**
 * @macroname lrint
 *
 * @description
 * @p x rounded to an integer in the current rounding direction, as a long: the
 * value of @p lrintl() if @p x is larger than a double, else of @p lrint() if
 * it is larger than a float, else of @p lrintf(). The size, which @p{sizeof}
 * gives without evaluating @p x, chooses the function; only the call evaluates
 * @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define lrint(x) (_TG_LDBL(x) ? \
    lrintl((long double) (x)) : \
    (_TG_DBL(x) ? \
    lrint((double) (x)) : \
    lrintf((float) (x))))

/**
 * @macroname lround
 *
 * @description
 * @p x rounded to the nearest integer, halfway cases away from 0, as a long:
 * the value of @p lroundl() if @p x is larger than a double, else of
 * @p lround() if it is larger than a float, else of @p lroundf(). The size,
 * which @p{sizeof} gives without evaluating @p x, chooses the function; only
 * the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define lround(x) (_TG_LDBL(x) ? \
    lroundl((long double) (x)) : \
    (_TG_DBL(x) ? \
    lround((double) (x)) : \
    lroundf((float) (x))))

/**
 * @macroname nearbyint
 *
 * @description
 * @p x rounded to an integral value in the current rounding direction, without
 * the inexact exception, as a long double: the value of @p nearbyintl() if @p x
 * is larger than a double, else of @p nearbyint() if it is larger than a float,
 * else of @p nearbyintf(). The size, which @p{sizeof} gives without evaluating
 * @p x, chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define nearbyint(x) (_TG_LDBL(x) ? \
    nearbyintl((long double) (x)) : \
    (_TG_DBL(x) ? \
    nearbyint((double) (x)) : \
    nearbyintf((float) (x))))

/**
 * @macroname nextafter
 *
 * @description
 * The next number after @p x in the direction of @p y, as a long double: the
 * value of @p nextafterl() if @p x or @p y is larger than a double, else of
 * @p nextafter() if one of them is larger than a float, else of
 * @p nextafterf(). The sizes, which @p{sizeof} gives without evaluating the
 * arguments, choose the function; only the call evaluates each argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define nextafter(x, y) (_TG_LDBL2(x, y) ? \
    nextafterl((long double) (x), (long double) (y)) : \
    (_TG_DBL2(x, y) ? \
    nextafter((double) (x), (double) (y)) : \
    nextafterf((float) (x), (float) (y))))

/**
 * @macroname nexttoward
 *
 * @description
 * The next number after @p x in the direction of @p y, as a long double: the
 * value of @p nexttowardl() if @p x is larger than a double, else of
 * @p nexttoward() if it is larger than a float, else of @p nexttowardf(). The
 * size, which @p{sizeof} gives without evaluating @p x, chooses the function;
 * only the call evaluates @p x, once. The argument @p y is passed to the
 * function as it is.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The long double in whose direction the next number is taken.}}
 * @endtable
 */
#define nexttoward(x, y) (_TG_LDBL(x) ? \
    nexttowardl((long double) (x), (y)) : \
    (_TG_DBL(x) ? \
    nexttoward((double) (x), (y)) : \
    nexttowardf((float) (x), (y))))

/**
 * @macroname remainder
 *
 * @description
 * @p x minus @p y times the integer nearest to @p x / @p y, as a long double:
 * the value of @p remainderl() if @p x or @p y is larger than a double, else of
 * @p remainder() if one of them is larger than a float, else of
 * @p remainderf(). The sizes, which @p{sizeof} gives without evaluating the
 * arguments, choose the function; only the call evaluates each argument, once.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define remainder(x, y) (_TG_LDBL2(x, y) ? \
    remainderl((long double) (x), (long double) (y)) : \
    (_TG_DBL2(x, y) ? \
    remainder((double) (x), (double) (y)) : \
    remainderf((float) (x), (float) (y))))

/**
 * @macroname remquo
 *
 * @description
 * @p x minus @p y times the integer nearest to @p x / @p y, with the sign and
 * the low bits of that integer stored at @p quo, as a long double: the value of
 * @p remquol() if @p x or @p y is larger than a double, else of @p remquo() if
 * one of them is larger than a float, else of @p remquof(). The sizes, which
 * @p{sizeof} gives without evaluating the arguments, choose the function; only
 * the call evaluates each argument, once. The argument @p quo is passed to the
 * function as it is.
 *
 * @params_macro
 * @row{x, @d{The first argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second argument, of a real floating or integer type, without
 *   side effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{quo, @d{The address of an int, where the sign and the low bits of the
 *   quotient are stored.}}
 * @endtable
 */
#define remquo(x, y, quo) (_TG_LDBL2(x, y) ? \
    remquol((long double) (x), (long double) (y), (quo)) : \
    (_TG_DBL2(x, y) ? \
    remquo((double) (x), (double) (y), (quo)) : \
    remquof((float) (x), (float) (y), (quo))))

/**
 * @macroname rint
 *
 * @description
 * @p x rounded to an integral value in the current rounding direction, as a
 * long double: the value of @p rintl() if @p x is larger than a double, else of
 * @p rint() if it is larger than a float, else of @p rintf(). The size, which
 * @p{sizeof} gives without evaluating @p x, chooses the function; only the call
 * evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define rint(x) (_TG_LDBL(x) ? \
    rintl((long double) (x)) : \
    (_TG_DBL(x) ? \
    rint((double) (x)) : \
    rintf((float) (x))))

/**
 * @macroname round
 *
 * @description
 * @p x rounded to the nearest integral value, halfway cases away from 0, as a
 * long double: the value of @p roundl() if @p x is larger than a double, else
 * of @p round() if it is larger than a float, else of @p roundf(). The size,
 * which @p{sizeof} gives without evaluating @p x, chooses the function; only
 * the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define round(x) (_TG_LDBL(x) ? \
    roundl((long double) (x)) : \
    (_TG_DBL(x) ? \
    round((double) (x)) : \
    roundf((float) (x))))

/**
 * @macroname scalbln
 *
 * @description
 * @p x times 2 raised to the power @p n, as a long double: the value of
 * @p scalblnl() if @p x is larger than a double, else of @p scalbln() if it is
 * larger than a float, else of @p scalblnf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once. The argument @p n is passed to the function as it is.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{n, @d{The exponent, a long.}}
 * @endtable
 */
#define scalbln(x, n) (_TG_LDBL(x) ? \
    scalblnl((long double) (x), (n)) : \
    (_TG_DBL(x) ? \
    scalbln((double) (x), (n)) : \
    scalblnf((float) (x), (n))))

/**
 * @macroname scalbn
 *
 * @description
 * @p x times 2 raised to the power @p n, as a long double: the value of
 * @p scalbnl() if @p x is larger than a double, else of @p scalbn() if it is
 * larger than a float, else of @p scalbnf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once. The argument @p n is passed to the function as it is.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{n, @d{The exponent, an int.}}
 * @endtable
 */
#define scalbn(x, n) (_TG_LDBL(x) ? \
    scalbnl((long double) (x), (n)) : \
    (_TG_DBL(x) ? \
    scalbn((double) (x), (n)) : \
    scalbnf((float) (x), (n))))

/**
 * @macroname tgamma
 *
 * @description
 * The gamma function of @p x, as a long double: the value of @p tgammal() if
 * @p x is larger than a double, else of @p tgamma() if it is larger than a
 * float, else of @p tgammaf(). The size, which @p{sizeof} gives without
 * evaluating @p x, chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define tgamma(x) (_TG_LDBL(x) ? \
    tgammal((long double) (x)) : \
    (_TG_DBL(x) ? \
    tgamma((double) (x)) : \
    tgammaf((float) (x))))

/**
 * @macroname trunc
 *
 * @description
 * @p x rounded toward 0 to an integral value, as a long double: the value of
 * @p truncl() if @p x is larger than a double, else of @p trunc() if it is
 * larger than a float, else of @p truncf(). The size, which @p{sizeof} gives
 * without evaluating @p x, chooses the function; only the call evaluates @p x,
 * once.
 *
 * @params_macro
 * @row{x, @d{The argument, of a real floating or integer type, without side
 *   effects (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define trunc(x) (_TG_LDBL(x) ? \
    truncl((long double) (x)) : \
    (_TG_DBL(x) ? \
    trunc((double) (x)) : \
    truncf((float) (x))))

#endif /* _LIBJET_TGMATH_H */
