/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice 
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/e_hypotl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as hypotl.c: the macros of the file are those of math_private.h:
 * GET_HIGH_WORD and SET_HIGH_WORD, which the file redefined, are
 * GET_LDBL_EXPSIGN and SET_LDBL_EXPSIGN, DESW and ESW are HYPOTL_DESW and
 * HYPOTL_ESW, and GET_LDBL_MAN is there; MANT_DIG and MAX_EXP are LDBL_MANT_DIG
 * and LDBL_MAX_EXP, the type man_t is ldbl_manl_t of
 * libpok/libm/<arch>/_fpmath.h, the unions are the typedef ieee_l2bits_t of
 * libpok/libm/fpmath.h and uint32_t replaces u_int32_t; for an infinity or a
 * NaN, w is the sum of the magnitudes of x and y, not their difference, so that
 * two infinities don't raise the invalid exception (as in e_hypot.c); the alias
 * of the binary128 name (__weak_reference), which libpok doesn't have, is left
 * out; the file and the function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * hypotl() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

/**
 * @funcname hypotl
 *
 * @description
 * Computes the square root of the sum of the squares of x and y without undue
 * overflow or underflow (C standard): if one argument is far greater than the
 * other, their sum; an infinity gives +infinity, also with a NaN; otherwise
 * both are scaled to the middle of the exponent range, the sum of the squares
 * is computed with the high and low parts of the arguments, so that it is
 * nearly exact, and its square root is scaled back.
 *
 * @params
 * @table
 * @row{x, long double, [in] The first argument.}
 * @row{y, long double, [in] The second argument.}
 * @endtable
 *
 * @return The square root of x squared plus y squared, +infinity, or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{a, long double, The argument of the greater exponent, then its
 *   magnitude, scaled}
 * @row{b, long double, The other argument, then its magnitude, scaled}
 * @row{t1, long double, The high part of @p a or of @p{a + a}, a scale factor}
 * @row{t2, long double, The low part of @p a or of @p{a + a}}
 * @row{y1, long double, The high part of @p b}
 * @row{y2, long double, The low part of @p b}
 * @row{w, long double, The result for an infinity or a NaN, @p{a - b}, then the
 *   unscaled result}
 * @row{j, int32_t, Used to swap @p ha and @p hb}
 * @row{k, int32_t, The power of 2 by which the result is scaled back}
 * @row{ha, int32_t, The exponent bits of @p a}
 * @row{hb, int32_t, The exponent bits of @p b}
 * @row{manh, ldbl_manl_t, The field manh of @p a or @p b (declared in two
 *   blocks)}
 * @row{manl, ldbl_manl_t, The field manl of @p a or @p b (declared in two
 *   blocks)}
 * @row{uv, ieee_l2bits_t, A number whose field manl is cleared (declared in two
 *   blocks)}
 * @row{high, uint32_t, The bits of the sign and the exponent of 1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_HYPOTL_HYPOTL_01}: If @p x and @p y are finite and the
 *   square root of the sum of their squares is not greater than the largest
 *   finite long double, @p hypotl() shall return that square root within 2 ulp
 *   of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_HYPOTL_HYPOTL_01, LLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_03, LLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_05, LLRQ_LIBM_HYPOTL_HYPOTL_09,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_10, LLRQ_LIBM_HYPOTL_HYPOTL_12,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_13, LLRQ_LIBM_HYPOTL_HYPOTL_14,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_15, LLRQ_LIBM_HYPOTL_HYPOTL_16,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_17, LLRQ_LIBM_HYPOTL_HYPOTL_18}
 * - @hlrid{HLRQ_LIBM_HYPOTL_HYPOTL_02}: If @p x or @p y is an infinity,
 *   @p hypotl() shall return +infinity, also if the other is a NaN.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_HYPOTL_HYPOTL_01, LLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_03, LLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_06, LLRQ_LIBM_HYPOTL_HYPOTL_07,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_08, LLRQ_LIBM_HYPOTL_HYPOTL_09}
 * - @hlrid{HLRQ_LIBM_HYPOTL_HYPOTL_03}: If @p x or @p y is a NaN and neither is
 *   an infinity, @p hypotl() shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_HYPOTL_HYPOTL_01, LLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_03, LLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_06, LLRQ_LIBM_HYPOTL_HYPOTL_09}
 * - @hlrid{HLRQ_LIBM_HYPOTL_HYPOTL_04}: If @p x and @p y are finite and the
 *   square root of the sum of their squares is greater than the largest finite
 *   long double, @p hypotl() shall return @p{HUGE_VALL} and raise
 *   @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_HYPOTL_HYPOTL_01, LLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_03, LLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_09, LLRQ_LIBM_HYPOTL_HYPOTL_10,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_14, LLRQ_LIBM_HYPOTL_HYPOTL_15,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_16, LLRQ_LIBM_HYPOTL_HYPOTL_17}
 * - @hlrid{HLRQ_LIBM_HYPOTL_HYPOTL_05}: If one of @p x and @p y is +0 or -0 and
 *   the other is finite, @p hypotl() shall return the magnitude of the other.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_HYPOTL_HYPOTL_01, LLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_03, LLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_05, LLRQ_LIBM_HYPOTL_HYPOTL_09,
 *     LLRQ_LIBM_HYPOTL_HYPOTL_11, LLRQ_LIBM_HYPOTL_HYPOTL_12}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_01}: @p hypotl() shall set @p ha and @p hb
 *   to the bits of the exponents of @p x and @p y (@p{GET_LDBL_EXPSIGN()}, then
 *   @p{& 0x7fff}).
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_03, HLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_05}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_02}: If @p hb is greater than @p ha,
 *   @p hypotl() shall set @p a to @p y and @p b to @p x and swap @p ha and
 *   @p hb, through @p j.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_03, HLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_05}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_03}: If @p hb is not greater than @p ha,
 *   @p hypotl() shall set @p a to @p x and @p b to @p y.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_03, HLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_05}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_04}: @p hypotl() shall then set @p a and
 *   @p b to the results of @p fabsl() called once with each of them.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_03, HLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_05}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_05}: If @p{ha - hb} is greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)}, @p hypotl() shall return @p{a + b}.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_05}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_06}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is at least
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (an argument is an infinity or a NaN),
 *   @p hypotl() shall set @p w to @p{fabsl(x + 0.0L) + fabsl(y + 0)} and, after
 *   LLR 07 and LLR 08, return @p w.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_02, HLRQ_LIBM_HYPOTL_HYPOTL_03}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_07}: If and only if @p{ha - hb} is not
 *   greater than @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is at least
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} and the fields manh and manl of @p a are
 *   @p{LDBL_NBIT} and 0 (@p a is an infinity), @p hypotl() shall set @p w to
 *   @p a.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_02}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_08}: If and only if @p{ha - hb} is not
 *   greater than @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is at least
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} and @p hb is at least
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} and the fields manh and manl of @p b are
 *   @p{LDBL_NBIT} and 0 (@p b is an infinity), @p hypotl() shall set @p w to
 *   @p b.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_02}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_09}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)}, @p hypotl() shall set @p k to 0.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_02,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_03, HLRQ_LIBM_HYPOTL_HYPOTL_04,
 *     HLRQ_LIBM_HYPOTL_HYPOTL_05}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_10}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is less than
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (neither argument is an infinity or a NaN, and
 *   their exponents differ by at most @p{LDBL_MANT_DIG + 7}) and @p ha is
 *   greater than @p{HYPOTL_ESW(LDBL_MAX_EXP / 2 - 12)}, @p hypotl() shall
 *   subtract @p{HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88)} from @p ha and @p hb, add
 *   @p{LDBL_MAX_EXP / 2 + 88} to @p k and set the bits of the sign and the
 *   exponent of @p a to @p ha and those of @p b to @p hb
 *   (@p{SET_LDBL_EXPSIGN()}).
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_04}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_11}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is less than
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (neither argument is an infinity or a NaN, and
 *   their exponents differ by at most @p{LDBL_MANT_DIG + 7}) and @p hb is less
 *   than @p{HYPOTL_ESW(-(LDBL_MAX_EXP / 2 - 12))} and @p hb is 0 and the fields
 *   manh and manl of @p b are 0 (@p b is zero), @p hypotl() shall return @p a.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_05}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_12}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is less than
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (neither argument is an infinity or a NaN, and
 *   their exponents differ by at most @p{LDBL_MANT_DIG + 7}) and @p hb is less
 *   than @p{HYPOTL_ESW(-(LDBL_MAX_EXP / 2 - 12))} and @p hb is 0 and the fields
 *   manh or manl of @p b are not 0 (@p b is subnormal), @p hypotl() shall set
 *   @p t1 to 2 raised to the power @p{LDBL_MAX_EXP - 2} (1 with its exponent
 *   bits set to @p{HYPOTL_ESW(LDBL_MAX_EXP - 2)}), multiply @p b and @p a by
 *   @p t1 and subtract @p{LDBL_MAX_EXP - 2} from @p k.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_05}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_13}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is less than
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (neither argument is an infinity or a NaN, and
 *   their exponents differ by at most @p{LDBL_MANT_DIG + 7}) and @p hb is less
 *   than @p{HYPOTL_ESW(-(LDBL_MAX_EXP / 2 - 12))} and @p hb is greater than 0,
 *   @p hypotl() shall add @p{HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88)} to @p ha and
 *   @p hb, subtract @p{LDBL_MAX_EXP / 2 + 88} from @p k and set the bits of the
 *   sign and the exponent of @p a to @p ha and those of @p b to @p hb.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_14}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is less than
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (neither argument is an infinity or a NaN, and
 *   their exponents differ by at most @p{LDBL_MANT_DIG + 7}) and @p b is not
 *   zero, @p hypotl() shall set @p w to @p{a - b}.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_04}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_15}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is less than
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (neither argument is an infinity or a NaN, and
 *   their exponents differ by at most @p{LDBL_MANT_DIG + 7}) and @p b is not
 *   zero and @p w is greater than @p b, @p hypotl() shall set @p t1 to @p a
 *   with the field manl cleared, @p t2 to @p{a - t1} and @p w to the result of
 *   @p sqrtl() called once with @p{t1 * t1 - (b * (-b) - t2 * (a + t1))}.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_04}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_16}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is less than
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (neither argument is an infinity or a NaN, and
 *   their exponents differ by at most @p{LDBL_MANT_DIG + 7}) and @p b is not
 *   zero and @p w is not greater than @p b, @p hypotl() shall set @p a to
 *   @p{a + a}, @p y1 to @p b with the field manl cleared, @p y2 to @p{b - y1},
 *   @p t1 to @p a with the field manl cleared, @p t2 to @p{a - t1} and @p w to
 *   the result of @p sqrtl() called once with @p{t1 * y1 - (w * (-w) - (t1 *
 *   y2 + t2 * b))}.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_04}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_17}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is less than
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (neither argument is an infinity or a NaN, and
 *   their exponents differ by at most @p{LDBL_MANT_DIG + 7}) and @p b is not
 *   zero and @p k is not 0, @p hypotl() shall set @p t1 to 2 raised to the
 *   power @p k (1 with @p{HYPOTL_DESW(k)} added to the bits of its sign and
 *   exponent) and return @p{t1 * w}.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01, HLRQ_LIBM_HYPOTL_HYPOTL_04}
 * - @llrid{LLRQ_LIBM_HYPOTL_HYPOTL_18}: If @p{ha - hb} is not greater than
 *   @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)} and @p ha is less than
 *   @p{HYPOTL_ESW(LDBL_MAX_EXP)} (neither argument is an infinity or a NaN, and
 *   their exponents differ by at most @p{LDBL_MANT_DIG + 7}) and @p b is not
 *   zero and @p k is 0, @p hypotl() shall return @p w.
 *   @traced_from{HLRQ_LIBM_HYPOTL_HYPOTL_01}
 *
 * @design
 * 1. Use the macro @p GET_LDBL_EXPSIGN() with the arguments @p ha and @p x.
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_01}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_02},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_03}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_04},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_05}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_06},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_07}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_08},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_09}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_11}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_13}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_14},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_15}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_16},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_17}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_18}
 * 2. Keep only the bits @p{0x7fff} of @p ha.
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_01}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_02},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_03}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_04},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_05}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_06},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_07}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_08},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_09}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_11}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_13}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_14},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_15}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_16},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_17}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_18}
 * 3. Use the macro @p GET_LDBL_EXPSIGN() with the arguments @p hb and @p y.
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_01}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_02},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_03}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_04},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_05}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_06},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_07}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_08},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_09}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_11}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_13}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_14},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_15}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_16},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_17}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_18}
 * 4. Keep only the bits @p{0x7fff} of @p hb.
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_01}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_02},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_03}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_04},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_05}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_06},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_07}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_08},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_09}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_11}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_13}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_14},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_15}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_16},
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_17}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_18}
 * 5. If @p hb is greater than @p ha: @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_02}
 *    1. Set @p a to @p y.
 *    2. Set @p b to @p x.
 *    3. Set @p j to @p ha.
 *    4. Set @p ha to @p hb.
 *    5. Set @p hb to @p j.
 * 6. Otherwise: @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_03}
 *    1. Set @p a to @p x.
 *    2. Set @p b to @p y.
 * 7. Call @p fabsl() with the argument @p a, and store the result in @p a.
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_04}
 * 8. Call @p fabsl() with the argument @p b, and store the result in @p b.
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_04}
 * 9. If @p{(ha - hb)} is greater than @p{HYPOTL_DESW(LDBL_MANT_DIG + 7)}:
 *    @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_05}
 *    1. Return @p{a + b}.
 * 10. Set @p k to @p 0. @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_09}
 * 11. If @p ha is greater than @p{HYPOTL_ESW(LDBL_MAX_EXP / 2 - 12)}:
 *     @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_06}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10}
 *     1. If @p ha is greater than or equal to @p{HYPOTL_ESW(LDBL_MAX_EXP)}:
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_06},
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_07},
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_08}
 *        1. Set @p w to @p{fabsl(x + 0.0L) + fabsl(y + 0)}.
 *           @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_06}
 *        2. Use the macro @p GET_LDBL_MAN() with the arguments @p manh, @p manl
 *           and @p a. @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_07}
 *        3. If @p manh is equal to @p{LDBL_NBIT} and @p manl is equal to @p 0:
 *           @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_07}
 *           1. Set @p w to @p a.
 *        4. Use the macro @p GET_LDBL_MAN() with the arguments @p manh, @p manl
 *           and @p b. @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_08}
 *        5. If @p hb is greater than or equal to @p{HYPOTL_ESW(LDBL_MAX_EXP)},
 *           @p manh is equal to @p{LDBL_NBIT} and @p manl is equal to @p 0:
 *           @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_08}
 *           1. Set @p w to @p b.
 *        6. Return @p w. @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_06}
 *     2. Subtract @p{HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88)} from @p ha.
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10}
 *     3. Subtract @p{HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88)} from @p hb.
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10}
 *     4. Add @p{LDBL_MAX_EXP / 2 + 88} to @p k.
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10}
 *     5. Use the macro @p SET_LDBL_EXPSIGN() with the arguments @p a and @p ha.
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10}
 *     6. Use the macro @p SET_LDBL_EXPSIGN() with the arguments @p b and @p hb.
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_10}
 * 12. If @p hb is less than @p{HYPOTL_ESW(-(LDBL_MAX_EXP / 2 - 12))}:
 *     @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_11}, @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12},
 *     @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_13}
 *     1. If @p hb is less than or equal to @p 0:
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_11},
 *        @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12}
 *        1. Use the macro @p GET_LDBL_MAN() with the arguments @p manh, @p manl
 *           and @p b.
 *        2. If @p{(manh | manl)} is equal to @p 0:
 *           @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_11}
 *           1. Return @p a.
 *        3. Set @p t1 to @p 1. @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12}
 *        4. Use the macro @p SET_LDBL_EXPSIGN() with the arguments @p t1 and
 *           @p{HYPOTL_ESW(LDBL_MAX_EXP - 2)}.
 *           @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12}
 *        5. Multiply @p b by @p t1. @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12}
 *        6. Multiply @p a by @p t1. @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12}
 *        7. Subtract @p{LDBL_MAX_EXP - 2} from @p k.
 *           @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_12}
 *     2. Otherwise: @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_13}
 *        1. Add @p{HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88)} to @p ha.
 *        2. Add @p{HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88)} to @p hb.
 *        3. Subtract @p{LDBL_MAX_EXP / 2 + 88} from @p k.
 *        4. Use the macro @p SET_LDBL_EXPSIGN() with the arguments @p a and
 *           @p ha.
 *        5. Use the macro @p SET_LDBL_EXPSIGN() with the arguments @p b and
 *           @p hb.
 * 13. Set @p w to @p{a - b}. @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_14}
 * 14. If @p w is greater than @p b: @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_15}
 *     1. Set @p t1 to @p a.
 *     2. Set @p{uv.e} to @p t1.
 *     3. Set @p{uv.bits.manl} to @p 0.
 *     4. Set @p t1 to @p{uv.e}.
 *     5. Set @p t2 to @p{a - t1}.
 *     6. Call @p sqrtl() with the argument @p{t1 * t1 - (b * (-b) - t2 * (a +
 *        t1))}, and store the result in @p w.
 * 15. Otherwise: @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_16}
 *     1. Set @p a to @p{a + a}.
 *     2. Set @p y1 to @p b.
 *     3. Set @p{uv.e} to @p y1.
 *     4. Set @p{uv.bits.manl} to @p 0.
 *     5. Set @p y1 to @p{uv.e}.
 *     6. Set @p y2 to @p{b - y1}.
 *     7. Set @p t1 to @p a.
 *     8. Set @p{uv.e} to @p t1.
 *     9. Set @p{uv.bits.manl} to @p 0.
 *     10. Set @p t1 to @p{uv.e}.
 *     11. Set @p t2 to @p{a - t1}.
 *     12. Call @p sqrtl() with the argument @p{t1 * y1 - (w * (-w) - (t1 * y2 +
 *         t2 * b))}, and store the result in @p w.
 * 16. If @p k is not equal to @p 0: @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_17}
 *     1. Set @p t1 to @p{1.0}.
 *     2. Use the macro @p GET_LDBL_EXPSIGN() with the arguments @p high and
 *        @p t1.
 *     3. Use the macro @p SET_LDBL_EXPSIGN() with the arguments @p t1 and
 *        @p{high + HYPOTL_DESW(k)}.
 *     4. Return @p{t1 * w}.
 * 17. Otherwise: @llrref{LLRQ_LIBM_HYPOTL_HYPOTL_18}
 *     1. Return @p w.
 *
 * @calls
 * - fabsl()
 * - sqrtl()
 */
long double
hypotl(long double x, long double y)
{
	long double a = x,b = y,t1,t2,y1,y2,w;
	int32_t j,k,ha,hb;

	GET_LDBL_EXPSIGN(ha,x);
	ha &= 0x7fff;
	GET_LDBL_EXPSIGN(hb,y);
	hb &= 0x7fff;
	if(hb > ha) {a = y;b = x;j = ha; ha = hb;hb = j;} else {a = x;b = y;}
	a = fabsl(a);
	b = fabsl(b);
	if((ha - hb) > HYPOTL_DESW(LDBL_MANT_DIG + 7)) {return a + b;}
	/* x/y > 2**(MANT_DIG+7) */
	k = 0;
	/* a>2**(MAX_EXP/2-12) */
	if(ha > HYPOTL_ESW(LDBL_MAX_EXP / 2 - 12)) {
	   if(ha >= HYPOTL_ESW(LDBL_MAX_EXP)) {	/* Inf or NaN */
	       ldbl_manl_t manh, manl;
	       /* Use original arg order iff result is NaN; quieten sNaNs. */
	       w = fabsl(x + 0.0L) + fabsl(y + 0);
	       GET_LDBL_MAN(manh,manl,a);
	       if (manh == LDBL_NBIT && manl == 0) {
		   w = a;
	       }
	       GET_LDBL_MAN(manh,manl,b);
	       if (hb >= HYPOTL_ESW(LDBL_MAX_EXP) && manh == LDBL_NBIT &&
		   manl == 0) {
		   w = b;
	       }
	       return w;
	   }
	   /* scale a and b by 2**-(MAX_EXP/2+88) */
	   ha -= HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88);
	   hb -= HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88);
	   k += LDBL_MAX_EXP / 2 + 88;
	   SET_LDBL_EXPSIGN(a,ha);
	   SET_LDBL_EXPSIGN(b,hb);
	}
	if(hb < HYPOTL_ESW(-(LDBL_MAX_EXP / 2 - 12))) {
	    /* b < 2**-(MAX_EXP/2-12) */
	    if(hb <= 0) {		/* subnormal b or 0 */
	        ldbl_manl_t manh, manl;
		GET_LDBL_MAN(manh,manl,b);
		if((manh | manl) == 0) {
		    return a;
		}
		t1 = 1;
		/* t1=2^(MAX_EXP-2) */
		SET_LDBL_EXPSIGN(t1,HYPOTL_ESW(LDBL_MAX_EXP - 2));
		b *= t1;
		a *= t1;
		k -= LDBL_MAX_EXP - 2;
	    } else {		/* scale a and b by 2^(MAX_EXP/2+88) */
		ha += HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88);
		hb += HYPOTL_DESW(LDBL_MAX_EXP / 2 + 88);
		k -= LDBL_MAX_EXP / 2 + 88;
		SET_LDBL_EXPSIGN(a,ha);
		SET_LDBL_EXPSIGN(b,hb);
	    }
	}
    /* medium size a and b */
	w = a - b;
	if (w > b) {
	    t1 = a;
	    ieee_l2bits_t uv;
	    uv.e = t1; uv.bits.manl = 0; t1 = uv.e;
	    t2 = a - t1;
	    w = sqrtl(t1 * t1 - (b * (-b) - t2 * (a + t1)));
	} else {
	    a = a + a;
	    y1 = b;
	    ieee_l2bits_t uv;
	    uv.e = y1; uv.bits.manl = 0; y1 = uv.e;
	    y2 = b - y1;
	    t1 = a;
	    uv.e = t1; uv.bits.manl = 0; t1 = uv.e;
	    t2 = a - t1;
	    w = sqrtl(t1 * y1 - (w * (-w) - (t1 * y2 + t2 * b)));
	}
	if(k != 0) {
	    uint32_t high;
	    t1 = 1.0;
	    GET_LDBL_EXPSIGN(high,t1);
	    SET_LDBL_EXPSIGN(t1,high + HYPOTL_DESW(k));
	    return t1 * w;
	} else {
	    return w;
	}
}
