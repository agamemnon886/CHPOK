/*
 *                               POK header
 *
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team
 *
 * Created by julien on Fri Jan 30 13:44:27 2009
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-06: renamed from libm.h to
 * math.h, the standard name; the header guard isn't a reserved identifier;
 * the declarations are no longer under POK_NEEDS_LIBMATH, which is always
 * defined, and the header no longer includes <types.h>, whose names it
 * doesn't use.
 * Modified by Kirill Brazhnikov, 2026-12-13: the header of POSIX.1-2024
 * (docs/SRQs/libm, chapters "Types, macros and constants: <math.h>" and
 * "Classification and comparison"): float_t and double_t, HUGE_VAL, HUGE_VALF,
 * HUGE_VALL, INFINITY, NAN, FP_ILOGB0, FP_ILOGBNAN, MATH_ERRNO, MATH_ERREXCEPT,
 * math_errhandling, the constants M_* of the XSI option and their long double
 * versions, the classification macros for float, double and long double through
 * the functions __fpclassifyf() ... __signbitl(), chosen by the size of the
 * argument, and the comparison macros. The names that POSIX doesn't have are
 * removed (struct exception, DOMAIN and the other types of matherr(),
 * matherr(), drem(), finite(), gamma(), gamma_r(), lgamma_r(), isinf() and
 * isnan() as functions, scalb(), significand(), the float Bessel functions, and
 * the float versions of these); y0(), y1() and yn() are declared, and the
 * Bessel functions and signgam are visible with the XSI option only.
 * Modified by Kirill Brazhnikov, 2026-12-18: erfc() and erfcf() are
 * declared (the library defines them). So are fmod() and fmodf(), and
 * nearbyint(), lrint(), llrint(), lround(), llround() and their float
 * versions.
 * Modified by Kirill Brazhnikov, 2026-12-19: remquo(), nan(), nexttoward(),
 * scalbln() and their float versions are declared (the library defines them),
 * and so are fdim(), fma(), fmax(), fmin() and theirs, and exp2(), tgamma() and
 * theirs. So are the long double versions of the functions that round to an
 * integral value and that manipulate the exponent or the bits of their
 * argument: ceill(), copysignl(), fabsl(), floorl(), frexpl(), ilogbl(),
 * ldexpl(), llrintl(), llroundl(), logbl(), lrintl(), lroundl(), modfl(),
 * nanl(), nearbyintl(), nextafterl(), nexttowardl(), rintl(), roundl(),
 * scalblnl(), scalbnl() and truncl(). So are cbrtl(), fdiml(), fmal(),
 * fmaxl(), fminl(), fmodl(), hypotl(), remainderl(), remquol() and sqrtl(),
 * and cosl(), sinl(), tanl(), acosl(), asinl(), atanl(), atan2l(), coshl(),
 * sinhl(), tanhl(), expl(), exp2l(), expm1l(), logl(), log10l(),
 * log1pl(), log2l() and powl().
 * Modified by Kirill Brazhnikov, 2026-12-20: acoshl(), asinhl() and atanhl()
 * are declared (the library defines them).
 * Modified by Kirill Brazhnikov, 2026-12-23: erfl(), erfcl(), lgammal() and
 * tgammal() are declared (the library defines them).
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the documents of the library.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_MATH_H, so that an application may
 * use every other name. The comparison macros but isunordered() call a function
 * of the library for a long double (__isgreaterl() ... __islessgreaterl()),
 * which raises no exception for a quiet NaN whatever the compiler. The comments
 * speak of the compiler, which is clang now, instead of GCC.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The <math.h> header of libm: its types, macros and constants and the
 * declarations of its functions (jetos/libs/libm/docs). The classification
 * macros call a function for each type, which the size of their argument
 * chooses. The comparison macros use the comparisons of the compiler, which
 * raise no exception for a NaN, or functions for a long double. The XSI names
 * (the constants M_*, the Bessel functions, signgam) are visible when the
 * application defines _XOPEN_SOURCE or neither _POSIX_C_SOURCE nor
 * _XOPEN_SOURCE.
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <math.h> header of JetOS's own mathematical library (partitions are built
 * freestanding, without the system one), so it declares and defines the
 * standard names; the functions that the classification macros call have names
 * reserved to the implementation, so that they take no name of the application.
 * Its include guard is a name reserved for the implementation, so that an
 * application may use every other name.
 *
 * MISRA C:2025 Dir 1.2 deviation (this header): HUGE_VAL, HUGE_VALF,
 * HUGE_VALL, INFINITY, NAN and the comparison macros are written with
 * the compiler's built-in functions (__builtin_huge_val(),
 * __builtin_isgreater(), ...): C has no other way to write an infinity or a NaN
 * as a constant expression, or to compare without raising the invalid
 * exception.
 */
#ifndef _LIBJET_MATH_H
#define _LIBJET_MATH_H

/**
 * @typename float_t
 *
 * @description
 * The type in which the library evaluates expressions of type float: float,
 * since the compiler evaluates float and double in their own types
 * (@p{FLT_EVAL_METHOD} is 0) on x86_64 and arm64.
 */
typedef float float_t;

/**
 * @typename double_t
 *
 * @description
 * The type in which the library evaluates expressions of type double:
 * double (@p{FLT_EVAL_METHOD} is 0).
 */
typedef double double_t;

/**
 * @macroname HUGE_VAL
 *
 * @description
 * The positive double that the functions return when their result overflows: a
 * positive infinity.
 */
#define HUGE_VAL (__builtin_huge_val())

/**
 * @macroname HUGE_VALF
 *
 * @description
 * The positive float that the functions return when their result overflows: a
 * positive infinity.
 */
#define HUGE_VALF (__builtin_huge_valf())

/**
 * @macroname HUGE_VALL
 *
 * @description
 * The positive long double that the functions return when their result
 * overflows: a positive infinity.
 */
#define HUGE_VALL (__builtin_huge_vall())

/**
 * @macroname INFINITY
 *
 * @description
 * A positive infinity, a constant expression of type float.
 */
#define INFINITY (__builtin_inff())

/**
 * @macroname NAN
 *
 * @description
 * A quiet NaN, a constant expression of type float (with its sign bit clear).
 */
#define NAN (__builtin_nanf(""))

/**
 * @name Classes of floating-point numbers
 * The distinct values that fpclassify() returns for each class of number.
 * @{
 */

/**
 * @macroname FP_NAN
 *
 * @description
 * fpclassify(): a NaN.
 */
#define FP_NAN 1

/**
 * @macroname FP_INFINITE
 *
 * @description
 * fpclassify(): an infinity.
 */
#define FP_INFINITE 2

/**
 * @macroname FP_NORMAL
 *
 * @description
 * fpclassify(): a normal number.
 */
#define FP_NORMAL 3

/**
 * @macroname FP_SUBNORMAL
 *
 * @description
 * fpclassify(): a subnormal number.
 */
#define FP_SUBNORMAL 4

/**
 * @macroname FP_ZERO
 *
 * @description
 * fpclassify(): a zero.
 */
#define FP_ZERO 5

/** @} */

/**
 * @macroname FP_ILOGB0
 *
 * @description
 * The value that ilogb() returns for a zero: -@p{INT_MAX} (written with the
 * compiler's @p{__INT_MAX__}, so that the header doesn't include <limits.h>).
 */
#define FP_ILOGB0 (-__INT_MAX__)

/**
 * @macroname FP_ILOGBNAN
 *
 * @description
 * The value that ilogb() returns for a NaN: @p{INT_MAX}.
 */
#define FP_ILOGBNAN __INT_MAX__

/**
 * @macroname MATH_ERRNO
 *
 * @description
 * The bit of @p{math_errhandling} that tells that the functions store an error
 * number in errno: 1.
 */
#define MATH_ERRNO 1

/**
 * @macroname MATH_ERREXCEPT
 *
 * @description
 * The bit of @p{math_errhandling} that tells that the functions raise the
 * floating-point exceptions: 2.
 */
#define MATH_ERREXCEPT 2

/**
 * @macroname math_errhandling
 *
 * @description
 * How the functions report their errors: @p{MATH_ERREXCEPT}, they raise the
 * invalid, divide-by-zero, overflow and underflow exceptions and leave errno as
 * it is.
 */
#define math_errhandling MATH_ERREXCEPT

#if defined(_XOPEN_SOURCE) || !defined(_POSIX_C_SOURCE)

/**
 * @name Mathematical constants
 * The constants of the XSI option, as double and as long double (the names
 * that end with l): each value has more significant digits than its type
 * holds and rounds to the nearest value of the type, on x86_64 (a long
 * double of 64 significant bits) and on arm64 (113 bits).
 * @{
 */

/**
 * @macroname M_E
 *
 * @description
 * The value of e, the base of the natural logarithms, as a double.
 */
#define M_E 2.71828182845904523536

/**
 * @macroname M_EGAMMA
 *
 * @description
 * The value of the Euler-Mascheroni constant, as a double.
 */
#define M_EGAMMA 0.577215664901532860607

/**
 * @macroname M_LOG2E
 *
 * @description
 * The value of the logarithm of e to base 2, as a double.
 */
#define M_LOG2E 1.44269504088896340736

/**
 * @macroname M_LOG10E
 *
 * @description
 * The value of the logarithm of e to base 10, as a double.
 */
#define M_LOG10E 0.434294481903251827651

/**
 * @macroname M_LN2
 *
 * @description
 * The value of the natural logarithm of 2, as a double.
 */
#define M_LN2 0.693147180559945309417

/**
 * @macroname M_LN10
 *
 * @description
 * The value of the natural logarithm of 10, as a double.
 */
#define M_LN10 2.30258509299404568402

/**
 * @macroname M_PHI
 *
 * @description
 * The value of the golden ratio, (1 + sqrt(5)) / 2, as a double.
 */
#define M_PHI 1.61803398874989484820

/**
 * @macroname M_PI
 *
 * @description
 * The value of pi, as a double.
 */
#define M_PI 3.14159265358979323846

/**
 * @macroname M_PI_2
 *
 * @description
 * The value of pi / 2, as a double.
 */
#define M_PI_2 1.57079632679489661923

/**
 * @macroname M_PI_4
 *
 * @description
 * The value of pi / 4, as a double.
 */
#define M_PI_4 0.785398163397448309616

/**
 * @macroname M_1_PI
 *
 * @description
 * The value of 1 / pi, as a double.
 */
#define M_1_PI 0.318309886183790671538

/**
 * @macroname M_1_SQRTPI
 *
 * @description
 * The value of 1 / sqrt(pi), as a double.
 */
#define M_1_SQRTPI 0.564189583547756286948

/**
 * @macroname M_2_PI
 *
 * @description
 * The value of 2 / pi, as a double.
 */
#define M_2_PI 0.636619772367581343076

/**
 * @macroname M_2_SQRTPI
 *
 * @description
 * The value of 2 / sqrt(pi), as a double.
 */
#define M_2_SQRTPI 1.12837916709551257390

/**
 * @macroname M_SQRT2
 *
 * @description
 * The value of sqrt(2), as a double.
 */
#define M_SQRT2 1.41421356237309504880

/**
 * @macroname M_SQRT3
 *
 * @description
 * The value of sqrt(3), as a double.
 */
#define M_SQRT3 1.73205080756887729353

/**
 * @macroname M_SQRT1_2
 *
 * @description
 * The value of 1 / sqrt(2), as a double.
 */
#define M_SQRT1_2 0.707106781186547524401

/**
 * @macroname M_SQRT1_3
 *
 * @description
 * The value of 1 / sqrt(3), as a double.
 */
#define M_SQRT1_3 0.577350269189625764509

/**
 * @macroname M_El
 *
 * @description
 * The value of e, the base of the natural logarithms, as a long double.
 */
#define M_El 2.7182818284590452353602874713526624978L

/**
 * @macroname M_EGAMMAl
 *
 * @description
 * The value of the Euler-Mascheroni constant, as a long double.
 */
#define M_EGAMMAl 0.57721566490153286060651209008240243104L

/**
 * @macroname M_LOG2El
 *
 * @description
 * The value of the logarithm of e to base 2, as a long double.
 */
#define M_LOG2El 1.4426950408889634073599246810018921374L

/**
 * @macroname M_LOG10El
 *
 * @description
 * The value of the logarithm of e to base 10, as a long double.
 */
#define M_LOG10El 0.43429448190325182765112891891660508229L

/**
 * @macroname M_LN2l
 *
 * @description
 * The value of the natural logarithm of 2, as a long double.
 */
#define M_LN2l 0.69314718055994530941723212145817656808L

/**
 * @macroname M_LN10l
 *
 * @description
 * The value of the natural logarithm of 10, as a long double.
 */
#define M_LN10l 2.3025850929940456840179914546843642076L

/**
 * @macroname M_PHIl
 *
 * @description
 * The value of the golden ratio, (1 + sqrt(5)) / 2, as a long double.
 */
#define M_PHIl 1.6180339887498948482045868343656381177L

/**
 * @macroname M_PIl
 *
 * @description
 * The value of pi, as a long double.
 */
#define M_PIl 3.1415926535897932384626433832795028842L

/**
 * @macroname M_PI_2l
 *
 * @description
 * The value of pi / 2, as a long double.
 */
#define M_PI_2l 1.5707963267948966192313216916397514421L

/**
 * @macroname M_PI_4l
 *
 * @description
 * The value of pi / 4, as a long double.
 */
#define M_PI_4l 0.78539816339744830961566084581987572105L

/**
 * @macroname M_1_PIl
 *
 * @description
 * The value of 1 / pi, as a long double.
 */
#define M_1_PIl 0.31830988618379067153776752674502872407L

/**
 * @macroname M_1_SQRTPIl
 *
 * @description
 * The value of 1 / sqrt(pi), as a long double.
 */
#define M_1_SQRTPIl 0.56418958354775628694807945156077258584L

/**
 * @macroname M_2_PIl
 *
 * @description
 * The value of 2 / pi, as a long double.
 */
#define M_2_PIl 0.63661977236758134307553505349005744814L

/**
 * @macroname M_2_SQRTPIl
 *
 * @description
 * The value of 2 / sqrt(pi), as a long double.
 */
#define M_2_SQRTPIl 1.1283791670955125738961589031215451717L

/**
 * @macroname M_SQRT2l
 *
 * @description
 * The value of sqrt(2), as a long double.
 */
#define M_SQRT2l 1.4142135623730950488016887242096980786L

/**
 * @macroname M_SQRT3l
 *
 * @description
 * The value of sqrt(3), as a long double.
 */
#define M_SQRT3l 1.7320508075688772935274463415058723669L

/**
 * @macroname M_SQRT1_2l
 *
 * @description
 * The value of 1 / sqrt(2), as a long double.
 */
#define M_SQRT1_2l 0.70710678118654752440084436210484903928L

/**
 * @macroname M_SQRT1_3l
 *
 * @description
 * The value of 1 / sqrt(3), as a long double.
 */
#define M_SQRT1_3l 0.57735026918962576450914878050195745565L

/** @} */

#endif

/**
 * @macroname fpclassify
 *
 * @description
 * The class of the number @p x: @p{FP_NAN}, @p{FP_INFINITE}, @p{FP_NORMAL},
 * @p{FP_SUBNORMAL} or @p{FP_ZERO}: the value of @p{__fpclassifyf()} for a
 * number of the size of a float, @p{__fpclassifyd()} for one of the size of a
 * double and @p{__fpclassifyl()} for any other (a long double, larger than a
 * double on x86_64 and arm64). The size, which @p{sizeof} gives without
 * evaluating @p x, chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The number, of a real floating type, without side effects (MISRA
 *   C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define fpclassify(x) ((sizeof(x) == sizeof(float)) ? \
    __fpclassifyf((float) (x)) : \
    ((sizeof(x) == sizeof(double)) ? \
    __fpclassifyd((double) (x)) : \
    __fpclassifyl((long double) (x))))

/**
 * @macroname isfinite
 *
 * @description
 * Non-zero if the number @p x is finite (a zero, a subnormal or a normal
 * number), 0 if not: the value of @p{__isfinitef()} for a number of the size of
 * a float, @p{__isfinite()} for one of the size of a double and
 * @p{__isfinitel()} for any other (a long double, larger than a double on
 * x86_64 and arm64). The size, which @p{sizeof} gives without evaluating @p x,
 * chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The number, of a real floating type, without side effects (MISRA
 *   C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define isfinite(x) ((sizeof(x) == sizeof(float)) ? \
    __isfinitef((float) (x)) : \
    ((sizeof(x) == sizeof(double)) ? \
    __isfinite((double) (x)) : \
    __isfinitel((long double) (x))))

/**
 * @macroname isinf
 *
 * @description
 * Non-zero if the number @p x is an infinity, 0 if not: the value of
 * @p{__isinff()} for a number of the size of a float, @p{__isinf()} for one of
 * the size of a double and @p{__isinfl()} for any other (a long double, larger
 * than a double on x86_64 and arm64). The size, which @p{sizeof} gives without
 * evaluating @p x, chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The number, of a real floating type, without side effects (MISRA
 *   C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define isinf(x) ((sizeof(x) == sizeof(float)) ? \
    __isinff((float) (x)) : \
    ((sizeof(x) == sizeof(double)) ? \
    __isinf((double) (x)) : \
    __isinfl((long double) (x))))

/**
 * @macroname isnan
 *
 * @description
 * Non-zero if the number @p x is a NaN, 0 if not: the value of @p{__isnanf()}
 * for a number of the size of a float, @p{__isnan()} for one of the size of a
 * double and @p{__isnanl()} for any other (a long double, larger than a double
 * on x86_64 and arm64). The size, which @p{sizeof} gives without evaluating
 * @p x, chooses the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The number, of a real floating type, without side effects (MISRA
 *   C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define isnan(x) ((sizeof(x) == sizeof(float)) ? \
    __isnanf((float) (x)) : \
    ((sizeof(x) == sizeof(double)) ? \
    __isnan((double) (x)) : \
    __isnanl((long double) (x))))

/**
 * @macroname isnormal
 *
 * @description
 * Non-zero if the number @p x is a normal number, 0 if not: the value of
 * @p{__isnormalf()} for a number of the size of a float, @p{__isnormal()} for
 * one of the size of a double and @p{__isnormall()} for any other (a long
 * double, larger than a double on x86_64 and arm64). The size, which @p{sizeof}
 * gives without evaluating @p x, chooses the function; only the call evaluates
 * @p x, once.
 *
 * @params_macro
 * @row{x, @d{The number, of a real floating type, without side effects (MISRA
 *   C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define isnormal(x) ((sizeof(x) == sizeof(float)) ? \
    __isnormalf((float) (x)) : \
    ((sizeof(x) == sizeof(double)) ? \
    __isnormal((double) (x)) : \
    __isnormall((long double) (x))))

/**
 * @macroname signbit
 *
 * @description
 * Non-zero if the sign of the number @p x is negative (zeros and NaNs
 * included), 0 if not: the value of @p{__signbitf()} for a number of the size
 * of a float, @p{__signbit()} for one of the size of a double and
 * @p{__signbitl()} for any other (a long double, larger than a double on x86_64
 * and arm64). The size, which @p{sizeof} gives without evaluating @p x, chooses
 * the function; only the call evaluates @p x, once.
 *
 * @params_macro
 * @row{x, @d{The number, of a real floating type, without side effects (MISRA
 *   C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @endtable
 */
#define signbit(x) ((sizeof(x) == sizeof(float)) ? \
    __signbitf((float) (x)) : \
    ((sizeof(x) == sizeof(double)) ? \
    __signbit((double) (x)) : \
    __signbitl((long double) (x))))

/**
 * @macroname isgreater
 *
 * @description
 * 1 or 0: whether @p x is greater than @p y (0 if one of them is a NaN),
 * without raising the invalid floating-point exception for a NaN: the value of
 * @p{__isgreaterl()} if the size of one of them is that of a long double,
 * larger than a double on x86_64 and arm64, and the compiler's
 * @p{__builtin_isgreater()} if not. The sizes, which @p{sizeof} gives without
 * evaluating the arguments, choose; the arguments are evaluated once.
 *
 * @params_macro
 * @row{x, @d{The first number, of any real floating type, without side effects
 *   (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second number, as @p{x}.}}
 * @endtable
 */
#define isgreater(x, y) (((sizeof(x) == sizeof(long double)) || \
    (sizeof(y) == sizeof(long double))) ? \
    __isgreaterl((long double) (x), (long double) (y)) : \
    __builtin_isgreater((x), (y)))

/**
 * @macroname isgreaterequal
 *
 * @description
 * 1 or 0: whether @p x is greater than or equal to @p y (0 if one of them is a
 * NaN), without raising the invalid floating-point exception for a NaN: the
 * value of @p{__isgreaterequall()} if the size of one of them is that of a long
 * double, larger than a double on x86_64 and arm64, and the compiler's
 * @p{__builtin_isgreaterequal()} if not. The sizes, which @p{sizeof} gives
 * without evaluating the arguments, choose; the arguments are evaluated once.
 *
 * @params_macro
 * @row{x, @d{The first number, of any real floating type, without side effects
 *   (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second number, as @p{x}.}}
 * @endtable
 */
#define isgreaterequal(x, y) (((sizeof(x) == sizeof(long double)) || \
    (sizeof(y) == sizeof(long double))) ? \
    __isgreaterequall((long double) (x), (long double) (y)) : \
    __builtin_isgreaterequal((x), (y)))

/**
 * @macroname isless
 *
 * @description
 * 1 or 0: whether @p x is less than @p y (0 if one of them is a NaN), without
 * raising the invalid floating-point exception for a NaN: the value of
 * @p{__islessl()} if the size of one of them is that of a long double, larger
 * than a double on x86_64 and arm64, and the compiler's @p{__builtin_isless()}
 * if not. The sizes, which @p{sizeof} gives without evaluating the arguments,
 * choose; the arguments are evaluated once.
 *
 * @params_macro
 * @row{x, @d{The first number, of any real floating type, without side effects
 *   (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second number, as @p{x}.}}
 * @endtable
 */
#define isless(x, y) (((sizeof(x) == sizeof(long double)) || \
    (sizeof(y) == sizeof(long double))) ? \
    __islessl((long double) (x), (long double) (y)) : \
    __builtin_isless((x), (y)))

/**
 * @macroname islessequal
 *
 * @description
 * 1 or 0: whether @p x is less than or equal to @p y (0 if one of them is a
 * NaN), without raising the invalid floating-point exception for a NaN: the
 * value of @p{__islessequall()} if the size of one of them is that of a long
 * double, larger than a double on x86_64 and arm64, and the compiler's
 * @p{__builtin_islessequal()} if not. The sizes, which @p{sizeof} gives without
 * evaluating the arguments, choose; the arguments are evaluated once.
 *
 * @params_macro
 * @row{x, @d{The first number, of any real floating type, without side effects
 *   (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second number, as @p{x}.}}
 * @endtable
 */
#define islessequal(x, y) (((sizeof(x) == sizeof(long double)) || \
    (sizeof(y) == sizeof(long double))) ? \
    __islessequall((long double) (x), (long double) (y)) : \
    __builtin_islessequal((x), (y)))

/**
 * @macroname islessgreater
 *
 * @description
 * 1 or 0: whether @p x is less than or greater than @p y (0 if one of them is a
 * NaN), without raising the invalid floating-point exception for a NaN: the
 * value of @p{__islessgreaterl()} if the size of one of them is that of a long
 * double, larger than a double on x86_64 and arm64, and the compiler's
 * @p{__builtin_islessgreater()} if not. The sizes, which @p{sizeof} gives
 * without evaluating the arguments, choose; the arguments are evaluated once.
 *
 * @params_macro
 * @row{x, @d{The first number, of any real floating type, without side effects
 *   (MISRA C:2025 Rule 13.6: it is the operand of @p{sizeof}).}}
 * @row{y, @d{The second number, as @p{x}.}}
 * @endtable
 */
#define islessgreater(x, y) (((sizeof(x) == sizeof(long double)) || \
    (sizeof(y) == sizeof(long double))) ? \
    __islessgreaterl((long double) (x), (long double) (y)) : \
    __builtin_islessgreater((x), (y)))

/**
 * @macroname isunordered
 *
 * @description
 * 1 or 0: whether @p x and @p y are unordered (one of them is a NaN), without
 * raising the invalid floating-point exception for a NaN (the compiler's
 * @p{__builtin_isunordered()}).
 *
 * @params_macro
 * @row{x, @d{The first number, of any real floating type.}}
 * @row{y, @d{The second number, of any real floating type.}}
 * @endtable
 */
#define isunordered(x, y) __builtin_isunordered((x), (y))

/** @prototypes */
int __fpclassifyf(float x);
int __fpclassifyd(double x);
int __fpclassifyl(long double e);
int __isfinitef(float f);
int __isfinite(double d);
int __isfinitel(long double e);
int __isinff(float f);
int __isinf(double d);
int __isinfl(long double e);
int __isnanf(float f);
int __isnan(double d);
int __isnanl(long double e);
int __isnormalf(float f);
int __isnormal(double d);
int __isnormall(long double e);
int __signbitf(float f);
int __signbit(double d);
int __signbitl(long double e);
int __isgreaterl(long double x, long double y);
int __isgreaterequall(long double x, long double y);
int __islessl(long double x, long double y);
int __islessequall(long double x, long double y);
int __islessgreaterl(long double x, long double y);

double   acos(double x);
float    acosf(float x);
long double acosl(long double x);
double   acosh(double x);
float    acoshf(float x);
long double acoshl(long double x);
double   asin(double x);
float    asinf(float x);
long double asinl(long double x);
double   asinh(double x);
float    asinhf(float x);
long double asinhl(long double x);
double   atan(double x);
float    atanf(float x);
long double atanl(long double x);
double   atan2(double y, double x);
float    atan2f(float y, float x);
long double atan2l(long double y, long double x);
double   atanh(double x);
float    atanhf(float x);
long double atanhl(long double x);
double   cbrt(double x);
float    cbrtf(float x);
long double cbrtl(long double x);
double   ceil(double x);
float    ceilf(float x);
long double ceill(long double x);
double   copysign(double x, double y);
float    copysignf(float x, float y);
long double copysignl(long double x, long double y);
double   cos(double x);
float    cosf(float x);
long double cosl(long double x);
double   cosh(double x);
float    coshf(float x);
long double coshl(long double x);
double   erf(double x);
float    erff(float x);
long double erfl(long double x);
double   erfc(double x);
float    erfcf(float x);
long double erfcl(long double x);
double   exp(double x);
float    expf(float x);
long double expl(long double x);
double   exp2(double x);
float    exp2f(float x);
long double exp2l(long double x);
double   expm1(double x);
float    expm1f(float x);
long double expm1l(long double x);
double   fabs(double x);
float    fabsf(float x);
long double fabsl(long double x);
double   fdim(double x, double y);
float    fdimf(float x, float y);
long double fdiml(long double x, long double y);
double   floor(double x);
float    floorf(float x);
long double floorl(long double x);
double   fma(double x, double y, double z);
float    fmaf(float x, float y, float z);
long double fmal(long double x, long double y, long double z);
double   fmax(double x, double y);
float    fmaxf(float x, float y);
long double fmaxl(long double x, long double y);
double   fmin(double x, double y);
float    fminf(float x, float y);
long double fminl(long double x, long double y);
double   fmod(double x, double y);
float    fmodf(float x, float y);
long double fmodl(long double x, long double y);
double   frexp(double x, int *eptr);
float    frexpf(float x, int *eptr);
long double frexpl(long double x, int *ex);
double   hypot(double x, double y);
float    hypotf(float x, float y);
long double hypotl(long double x, long double y);
int      ilogb(double x);
int      ilogbf(float x);
int      ilogbl(long double x);
double   ldexp(double value, int exp0);
float    ldexpf(float value, int exp0);
long double ldexpl(long double x, int n);
double   lgamma(double x);
float    lgammaf(float x);
long double lgammal(long double x);
long long llrint(double x);
long long llrintf(float x);
long long llrintl(long double x);
long long llround(double x);
long long llroundf(float x);
long long llroundl(long double x);
double   log(double x);
float    logf(float x);
long double logl(long double x);
double   log10(double x);
float    log10f(float x);
long double log10l(long double x);
double   log2(double x);
float    log2f(float x);
long double log2l(long double x);
double   logb(double x);
float    logbf(float x);
long double logbl(long double x);
double   log1p(double x);
float    log1pf(float x);
long double log1pl(long double x);
long     lrint(double x);
long     lrintf(float x);
long     lrintl(long double x);
long     lround(double x);
long     lroundf(float x);
long     lroundl(long double x);
float    modff(float x, float *iptr);
double   modf(double x, double *iptr);
long double modfl(long double x, long double *iptr);
double   nan(const char *tagp);
float    nanf(const char *tagp);
long double nanl(const char *tagp);
double   nearbyint(double x);
float    nearbyintf(float x);
long double nearbyintl(long double x);
double   nextafter(double x, double y);
float    nextafterf(float x, float y);
long double nextafterl(long double x, long double y);
double   nexttoward(double x, long double y);
float    nexttowardf(float x, long double y);
long double nexttowardl(long double x, long double y);
double   pow(double x, double y);
float    powf(float x, float y);
long double powl(long double x, long double y);
double   remainder(double x, double y);
float    remainderf(float x, float y);
long double remainderl(long double x, long double y);
double   remquo(double x, double y, int *quo);
float    remquof(float x, float y, int *quo);
long double remquol(long double x, long double y, int *quo);
double   rint(double x);
float    rintf(float x);
long double rintl(long double x);
double   round(double x);
float    roundf(float x);
long double roundl(long double x);
double   scalbln(double x, long n);
float    scalblnf(float x, long n);
long double scalblnl(long double x, long n);
double   scalbn(double x, int n);
float    scalbnf(float x, int n);
long double scalbnl(long double x, int n);
double   sin(double x);
float    sinf(float x);
long double sinl(long double x);
double   sinh(double x);
float    sinhf(float x);
long double sinhl(long double x);
double   sqrt(double x);
float    sqrtf(float x);
long double sqrtl(long double x);
double   tan(double x);
float    tanf(float x);
long double tanl(long double x);
double   tanh(double x);
float    tanhf(float x);
long double tanhl(long double x);
double   tgamma(double x);
float    tgammaf(float x);
long double tgammal(long double x);
double   trunc(double x);
float    truncf(float x);
long double truncl(long double x);
/** @endprototypes */

#if defined(_XOPEN_SOURCE) || !defined(_POSIX_C_SOURCE)
/** @prototypes */
double   j0(double x);
double   j1(double x);
double   jn(int n, double x);
double   y0(double x);
double   y1(double x);
double   yn(int n, double x);

extern int signgam;
/** @endprototypes */
#endif

#endif /* _LIBJET_MATH_H */
